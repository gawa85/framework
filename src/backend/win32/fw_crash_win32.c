/* fw_crash_win32.c - Cuelgues en Windows para la caja negra (FwCrashApi).
 * SetUnhandledExceptionFilter y SIGABRT para las caidas; un hilo vigilante
 * para cuando el juego deja de responder. La pila se recorre con dbghelp
 * (StackWalk64): modulo + desplazamiento, el nombre si el modulo lo exporta,
 * y la direccion que entiende addr2line (base preferida del modulo + RVA). */
#ifdef _WIN32
#include <windows.h>
#include <dbghelp.h>
#include <signal.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "backend/fw_backend.h"

static struct {
    FwCrashFn fn;
    void     *ud;
    LPTOP_LEVEL_EXCEPTION_FILTER before;
    bool      installed, inside;
    char      stack[8192];
    char      reason[256];
    /* vigilante */
    HANDLE    thread, main_thread;
    volatile LONG kicks;
    volatile LONG stop;
    double    seconds;
    FwCrashFn watch_fn;
    void     *watch_ud;
    CRITICAL_SECTION sym_lock;
    bool      sym_ready;
} C;

static void sym_init(void)
{
    if (C.sym_ready) return;
    InitializeCriticalSection(&C.sym_lock);
    SymSetOptions(SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS);
    SymInitialize(GetCurrentProcess(), NULL, TRUE);
    C.sym_ready = true;
}

static int append(char *out, int at, int cap, const char *fmt, ...)
{
    if (at >= cap - 1) return at;
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(out + at, (size_t)(cap - at), fmt, ap);
    va_end(ap);
    if (n < 0) return at;
    return at + n >= cap ? cap - 1 : at + n;
}

/* La base preferida del modulo, leida del archivo (en memoria Windows la
 * cambia por la real): addr2line trabaja con la del archivo. */
static DWORD64 preferred_base(const char *path, DWORD64 fallback)
{
    HANDLE f = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL,
                           OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) return fallback;
    static unsigned char head[4096];
    DWORD got = 0;
    DWORD64 base = fallback;
    if (ReadFile(f, head, sizeof head, &got, NULL) && got >= sizeof(IMAGE_DOS_HEADER)) {
        IMAGE_DOS_HEADER *dos = (IMAGE_DOS_HEADER *)head;
        if (dos->e_magic == IMAGE_DOS_SIGNATURE && dos->e_lfanew > 0 &&
            (DWORD)dos->e_lfanew + sizeof(IMAGE_NT_HEADERS) <= got) {
            IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(head + dos->e_lfanew);
            if (nt->Signature == IMAGE_NT_SIGNATURE) base = nt->OptionalHeader.ImageBase;
        }
    }
    CloseHandle(f);
    return base;
}

/* Una linea por llamada: "fw.dll+0x1234  fw_frame+0x20   (addr2line: 0x...)" */
static int walk(CONTEXT *ctx, HANDLE thread, char *out, int cap, int skip)
{
    sym_init();
    EnterCriticalSection(&C.sym_lock);
    HANDLE proc = GetCurrentProcess();
    STACKFRAME64 f;
    memset(&f, 0, sizeof f);
    DWORD machine;
#if defined(_M_X64) || defined(__x86_64__)
    machine = IMAGE_FILE_MACHINE_AMD64;
    f.AddrPC.Offset = ctx->Rip; f.AddrFrame.Offset = ctx->Rbp; f.AddrStack.Offset = ctx->Rsp;
#else
    machine = IMAGE_FILE_MACHINE_I386;
    f.AddrPC.Offset = ctx->Eip; f.AddrFrame.Offset = ctx->Ebp; f.AddrStack.Offset = ctx->Esp;
#endif
    f.AddrPC.Mode = f.AddrFrame.Mode = f.AddrStack.Mode = AddrModeFlat;
    int at = 0;
    out[0] = 0;
    for (int depth = 0, shown = 0; depth < 48 + skip; depth++) {
        if (!StackWalk64(machine, proc, thread, &f, ctx, NULL, SymFunctionTableAccess64, SymGetModuleBase64, NULL)) break;
        DWORD64 pc = f.AddrPC.Offset;
        if (!pc) break;
        if (depth < skip) continue;                              /* los marcos de la caja negra */
        DWORD64 base = SymGetModuleBase64(proc, pc);
        char full[MAX_PATH] = "", module[MAX_PATH] = "?";
        if (base && GetModuleFileNameA((HMODULE)(uintptr_t)base, full, sizeof full)) {
            const char *slash = strrchr(full, '\\');
            snprintf(module, sizeof module, "%s", slash ? slash + 1 : full);
        }
        char symbuf[sizeof(SYMBOL_INFO) + 256];
        SYMBOL_INFO *sym = (SYMBOL_INFO *)symbuf;
        memset(symbuf, 0, sizeof symbuf);
        sym->SizeOfStruct = sizeof(SYMBOL_INFO);
        sym->MaxNameLen = 255;
        DWORD64 disp = 0;
        char name[300] = "";
        /* sin simbolos de depuracion solo hay los exportados: lejos del nombre no es esa funcion */
        if (SymFromAddr(proc, pc, &disp, sym) && disp < 0x2000)
            snprintf(name, sizeof name, "%s+0x%llx", sym->Name, (unsigned long long)disp);
        DWORD64 vma = pc;
        if (base) vma = preferred_base(full, base) + (pc - base);   /* para addr2line */
        at = append(out, at, cap, "  %2d  %s+0x%llx  %s  (addr2line -f -e %s 0x%llx)\n", shown++, module,
                    (unsigned long long)(pc - base), name, module, (unsigned long long)vma);
    }
    LeaveCriticalSection(&C.sym_lock);
    return at;
}

static const char *code_name(DWORD code)
{
    switch (code) {
    case EXCEPTION_ACCESS_VIOLATION:      return "acceso invalido a memoria";
    case EXCEPTION_STACK_OVERFLOW:        return "se lleno la pila (recursion sin fin?)";
    case EXCEPTION_INT_DIVIDE_BY_ZERO:    return "division entera por cero";
    case EXCEPTION_ILLEGAL_INSTRUCTION:   return "instruccion invalida";
    case EXCEPTION_ARRAY_BOUNDS_EXCEEDED: return "fuera de los limites de un arreglo";
    case EXCEPTION_IN_PAGE_ERROR:         return "no se pudo leer una pagina de memoria";
    case EXCEPTION_PRIV_INSTRUCTION:      return "instruccion privilegiada";
    default:                              return "excepcion";
    }
}

static LONG WINAPI on_exception(EXCEPTION_POINTERS *ep)
{
    if (C.fn && !C.inside) {
        C.inside = true;
        EXCEPTION_RECORD *er = ep->ExceptionRecord;
        if (er->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && er->NumberParameters >= 2)
            snprintf(C.reason, sizeof C.reason, "%s (0x%08lx) al %s 0x%llx", code_name(er->ExceptionCode),
                     (unsigned long)er->ExceptionCode, er->ExceptionInformation[0] == 1 ? "escribir" :
                     er->ExceptionInformation[0] == 8 ? "ejecutar" : "leer",
                     (unsigned long long)er->ExceptionInformation[1]);
        else
            snprintf(C.reason, sizeof C.reason, "%s (0x%08lx)", code_name(er->ExceptionCode), (unsigned long)er->ExceptionCode);
        CONTEXT ctx = *ep->ContextRecord;
        walk(&ctx, GetCurrentThread(), C.stack, sizeof C.stack, 0);
        C.fn(C.ud, C.reason, C.stack);
    }
    return C.before ? C.before(ep) : EXCEPTION_CONTINUE_SEARCH;
}

static void on_abort(int sig)
{
    (void)sig;
    if (C.fn && !C.inside) {
        C.inside = true;
        CONTEXT ctx;
        RtlCaptureContext(&ctx);
        walk(&ctx, GetCurrentThread(), C.stack, sizeof C.stack, 1);
        C.fn(C.ud, "abort (un assert que fallo o un error fatal)", C.stack);
    }
    signal(SIGABRT, SIG_DFL);
    abort();
}

static void c_install(void *self, FwCrashFn fn, void *ud)
{
    (void)self;
    C.fn = fn;
    C.ud = ud;
    C.inside = false;
    if (C.installed) return;
    sym_init();
    C.before = SetUnhandledExceptionFilter(on_exception);
    signal(SIGABRT, on_abort);
    C.installed = true;
}

static void c_uninstall(void *self)
{
    (void)self;
    if (!C.installed) return;
    SetUnhandledExceptionFilter(C.before);
    signal(SIGABRT, SIG_DFL);
    C.installed = false;
    C.fn = NULL;
}

/* ---- Vigilante ------------------------------------------------------------------ */
static DWORD WINAPI watch_loop(LPVOID arg)
{
    (void)arg;
    LONG last = C.kicks;
    DWORD quiet = 0;
    bool reported = false;
    while (!C.stop) {
        Sleep(100);
        LONG now = C.kicks;
        if (now != last) { last = now; quiet = 0; reported = false; continue; }
        quiet += 100;
        if (reported || quiet < (DWORD)(C.seconds * 1000)) continue;
        reported = true;                                       /* uno por cuelgue */
        static char stack[8192];
        stack[0] = 0;
        if (SuspendThread(C.main_thread) != (DWORD)-1) {
            CONTEXT ctx;
            memset(&ctx, 0, sizeof ctx);
            ctx.ContextFlags = CONTEXT_FULL;
            if (GetThreadContext(C.main_thread, &ctx)) walk(&ctx, C.main_thread, stack, sizeof stack, 0);
            ResumeThread(C.main_thread);
        }
        char reason[96];
        snprintf(reason, sizeof reason, "el juego no responde (%.1f s sin terminar un frame)", quiet / 1000.0);
        if (C.watch_fn) C.watch_fn(C.watch_ud, reason, stack);
    }
    return 0;
}

static FwBool c_watch_start(void *self, double seconds, FwCrashFn fn, void *ud)
{
    (void)self;
    if (C.thread) return FW_TRUE;
    sym_init();
    if (!DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &C.main_thread,
                         THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION, FALSE, 0))
        return FW_FALSE;
    C.seconds = seconds;
    C.watch_fn = fn;
    C.watch_ud = ud;
    C.stop = 0;
    C.thread = CreateThread(NULL, 0, watch_loop, NULL, 0, NULL);
    if (!C.thread) { CloseHandle(C.main_thread); C.main_thread = NULL; return FW_FALSE; }
    return FW_TRUE;
}

static void c_watch_kick(void *self) { (void)self; InterlockedIncrement(&C.kicks); }

static void c_watch_stop(void *self)
{
    (void)self;
    if (!C.thread) return;
    C.stop = 1;
    WaitForSingleObject(C.thread, INFINITE);
    CloseHandle(C.thread);
    CloseHandle(C.main_thread);
    C.thread = C.main_thread = NULL;
}

static int32_t c_stack_here(void *self, char *out, int32_t cap)
{
    (void)self;
    CONTEXT ctx;
    RtlCaptureContext(&ctx);
    return walk(&ctx, GetCurrentThread(), out, cap, 1);
}

static const FwCrashApi k_crash = {
    c_install, c_uninstall, c_watch_start, c_watch_kick, c_watch_stop, c_stack_here
};

const FwCrashApi *fw__crash_win32(void) { return &k_crash; }
#endif
