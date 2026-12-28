/* fw_script.c - Lua embebido: cargar, recargar, llamar, variables y mensajes.
 * Las funciones fw_* que ve Lua estan en fw_script_api.c (generado). */
#include "fw_internal.h"
#include "lua.h"
#include "lauxlib.h"
#include "lualib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

void fw__script_open_api(lua_State *L);       /* fw_script_api.c */

#define MAX_PUSH 16
#define MAX_MSG  256
#define TEXT_CAP 1024

static struct {
    lua_State *L;
    char    path[512];
    long long mtime;
    bool    watch, reloaded;
    float   watch_t;
    int32_t npush;                           /* argumentos ya apilados para la proxima llamada */
    double  res_num;
    char    res_text[TEXT_CAP], get_text[TEXT_CAP];
    char   *msg[MAX_MSG]; int32_t msg_head, msg_n;
    char   *cur_msg;
} S;

static long long file_mtime(const char *path)
{
    struct stat st;
    return stat(path, &st) == 0 ? (long long)st.st_mtime : -1;
}

/* ---- funciones que Lua ve ademas de fw_* ---- */
static int l_print(lua_State *L)                 /* print -> log de fw */
{
    int n = lua_gettop(L);                       /* antes de buffinit, que apila lo suyo */
    luaL_Buffer b;
    luaL_buffinit(L, &b);
    for (int i = 1; i <= n; i++) {
        if (i > 1) luaL_addchar(&b, '\t');
        luaL_tolstring(L, i, NULL);
        luaL_addvalue(&b);
    }
    luaL_pushresult(&b);
    fw__logf(FW_LOG_INFO, "[lua] %s", lua_tostring(L, -1));
    return 0;
}

static int l_emit(lua_State *L)                  /* fw_emit("texto") -> fw_script_poll */
{
    const char *t = luaL_checkstring(L, 1);
    if (S.msg_n == MAX_MSG) return 0;
    char *c = malloc(strlen(t) + 1);
    if (!c) return 0;
    strcpy(c, t);
    S.msg[(S.msg_head + S.msg_n++) % MAX_MSG] = c;
    return 0;
}

static void open_libs(lua_State *L)
{
    static const luaL_Reg libs[] = {
        { LUA_GNAME, luaopen_base }, { LUA_LOADLIBNAME, luaopen_package }, { LUA_COLIBNAME, luaopen_coroutine },
        { LUA_TABLIBNAME, luaopen_table }, { LUA_STRLIBNAME, luaopen_string }, { LUA_MATHLIBNAME, luaopen_math },
        { LUA_UTF8LIBNAME, luaopen_utf8 }, { LUA_OSLIBNAME, luaopen_os }, { NULL, NULL },
    };
    for (const luaL_Reg *l = libs; l->func; l++) { luaL_requiref(L, l->name, l->func, 1); lua_pop(L, 1); }
    /* os: solo lo que no toca el sistema */
    lua_getglobal(L, "os");
    lua_newtable(L);
    static const char *keep[] = { "clock", "time", "date", "difftime" };
    for (int i = 0; i < 4; i++) { lua_getfield(L, -2, keep[i]); lua_setfield(L, -2, keep[i]); }
    lua_setglobal(L, "os");
    lua_pop(L, 1);
    /* sin cargar codigo binario ni DLL */
    lua_pushnil(L); lua_setglobal(L, "dofile");
    lua_pushnil(L); lua_setglobal(L, "loadfile");
    lua_getglobal(L, "package");
    lua_pushstring(L, ""); lua_setfield(L, -2, "cpath");
    lua_pop(L, 1);
    lua_register(L, "print", l_print);
    lua_register(L, "fw_emit", l_emit);
}

static lua_State *state(void)
{
    if (!S.L) {
        S.L = luaL_newstate();
        if (S.L) { open_libs(S.L); fw__script_open_api(S.L); }
    }
    return S.L;
}

static void drop_pushed(void) { if (S.npush && S.L) lua_pop(S.L, S.npush); S.npush = 0; }

static int traceback(lua_State *L)
{
    luaL_traceback(L, L, lua_tostring(L, 1), 1);
    return 1;
}

/* Corre lo que esta arriba de la pila (funcion + nargs argumentos) */
static bool protected_call(lua_State *L, int nargs, int nres, const char *what)
{
    int base = lua_gettop(L) - nargs;
    lua_pushcfunction(L, traceback);
    lua_insert(L, base);
    int r = lua_pcall(L, nargs, nres, base);
    lua_remove(L, base);
    if (r == LUA_OK) return true;
    fw__set_error("%s: %s", what, lua_tostring(L, -1));
    lua_pop(L, 1);
    return false;
}

static void set_package_path(lua_State *L, const char *file)
{
    char dir[512];
    snprintf(dir, sizeof dir, "%s", file);
    char *slash = NULL;
    for (char *p = dir; *p; p++) if (*p == '/' || *p == '\\') slash = p;
    if (slash) slash[1] = '\0'; else dir[0] = '\0';
    lua_getglobal(L, "package");
    lua_pushfstring(L, "%s?.lua;%s?/init.lua", dir, dir);
    lua_setfield(L, -2, "path");
    lua_pop(L, 1);
}

static bool load_file(const char *path)
{
    lua_State *L = state();
    if (!L) { fw__set_error("fw_script: sin memoria para Lua"); return false; }
    drop_pushed();
    set_package_path(L, path);
    int status;
    if (fw__file_in_pack(path)) {                          /* del paquete */
        size_t size = 0;
        char *code = fw__file_load(path, &size);
        char name[600];
        snprintf(name, sizeof name, "@%s", path);
        status = code ? luaL_loadbufferx(L, code, size, name, "t") : LUA_ERRFILE;
        if (!code) lua_pushstring(L, fw_last_error());
        fw__file_free(code);
    } else {
        status = luaL_loadfilex(L, path, "t");             /* solo texto: nada de bytecode */
    }
    if (status != LUA_OK) {
        fw__set_error("fw_script_load: %s", lua_tostring(L, -1));
        lua_pop(L, 1);
        return false;
    }
    return protected_call(L, 0, 0, "fw_script_load");
}

/* ---- subsistema: recarga en caliente ---- */
static bool script_init(void) { memset(&S, 0, sizeof S); return true; }

static void clear_msgs(void)
{
    while (S.msg_n) { free(S.msg[S.msg_head]); S.msg_head = (S.msg_head + 1) % MAX_MSG; S.msg_n--; }
    free(S.cur_msg); S.cur_msg = NULL;
}

static void script_shutdown(void)
{
    if (S.L) lua_close(S.L);
    clear_msgs();
    memset(&S, 0, sizeof S);
}

static void script_begin_frame(void)
{
    S.reloaded = false;
    if (!S.watch || !S.path[0] || (S.watch_t -= fw_delta()) > 0) return;
    S.watch_t = 0.25f;                                         /* 4 veces por segundo alcanza */
    long long m = file_mtime(S.path);
    if (m < 0 || m == S.mtime) return;
    S.mtime = m;
    fw__logf(FW_LOG_INFO, "fw_script: recargando %s", S.path);
    load_file(S.path);                                         /* si falla, sigue lo anterior */
    S.reloaded = true;
}

static void script_debug_text(char *out, size_t size)
{
    snprintf(out, size, "lua: %s, %d KB", S.path[0] ? S.path : (S.L ? "(codigo)" : "apagado"),
             S.L ? lua_gc(S.L, LUA_GCCOUNT, 0) : 0);
}

const FwSubsystem fw__script_subsystem = {
    .name = "script",
    .init = script_init,
    .shutdown = script_shutdown,
    .begin_frame = script_begin_frame,
    .debug_text = script_debug_text,
};

/* ---- API ---- */
FW_API FwBool FW_CALL fw_script_load(const char *path)
{
    FW_CHECK_INIT(FW_FALSE);
    if (!path || !*path) { fw__set_error("fw_script_load: falta el archivo"); return FW_FALSE; }
    snprintf(S.path, sizeof S.path, "%s", path);
    S.mtime = file_mtime(path);
    return load_file(path);
}

FW_API FwBool FW_CALL fw_script_run(const char *code)
{
    FW_CHECK_INIT(FW_FALSE);
    lua_State *L = state();
    if (!L || !code) return FW_FALSE;
    drop_pushed();
    if (luaL_loadbufferx(L, code, strlen(code), "=codigo", "t") != LUA_OK) {
        fw__set_error("fw_script_run: %s", lua_tostring(L, -1));
        lua_pop(L, 1);
        return FW_FALSE;
    }
    return protected_call(L, 0, 0, "fw_script_run");
}

FW_API void   FW_CALL fw_script_watch(FwBool enabled) { FW_CHECK_INIT_VOID(); S.watch = enabled != 0; S.watch_t = 0; }
FW_API FwBool FW_CALL fw_script_reloaded(void) { FW_CHECK_INIT(FW_FALSE); return S.reloaded; }

FW_API void FW_CALL fw_script_reset(void)
{
    FW_CHECK_INIT_VOID();
    if (S.L) lua_close(S.L);
    S.L = NULL; S.npush = 0; S.path[0] = '\0';
    clear_msgs();
}

FW_API void FW_CALL fw_script_push_number(double v)
{
    FW_CHECK_INIT_VOID();
    if (!state() || S.npush == MAX_PUSH) return;
    if (v == (double)(lua_Integer)v) lua_pushinteger(S.L, (lua_Integer)v);   /* 42 y no 42.0 */
    else lua_pushnumber(S.L, v);
    S.npush++;
}
FW_API void FW_CALL fw_script_push_text(const char *t)
{
    FW_CHECK_INIT_VOID();
    if (!state() || S.npush == MAX_PUSH) return;
    lua_pushstring(S.L, t ? t : ""); S.npush++;
}
FW_API void FW_CALL fw_script_push_bool(FwBool v)
{
    FW_CHECK_INIT_VOID();
    if (!state() || S.npush == MAX_PUSH) return;
    lua_pushboolean(S.L, v != 0); S.npush++;
}

/* Deja en la pila el valor de "a.b.c" (o nil) */
static void get_path(lua_State *L, const char *name)
{
    lua_pushglobaltable(L);
    const char *p = name;
    while (1) {
        const char *dot = strchr(p, '.');
        size_t len = dot ? (size_t)(dot - p) : strlen(p);
        if (!lua_istable(L, -1)) { lua_pop(L, 1); lua_pushnil(L); return; }
        lua_pushlstring(L, p, len);
        lua_gettable(L, -2);
        lua_remove(L, -2);
        if (!dot) return;
        p = dot + 1;
    }
}

static void result_from_top(lua_State *L)
{
    S.res_num = lua_isboolean(L, -1) ? lua_toboolean(L, -1) : lua_tonumber(L, -1);
    const char *t = lua_isstring(L, -1) ? lua_tostring(L, -1) : lua_isboolean(L, -1) ? (lua_toboolean(L, -1) ? "true" : "false") : "";
    snprintf(S.res_text, sizeof S.res_text, "%s", t);
}

FW_API FwBool FW_CALL fw_script_call(const char *function)
{
    FW_CHECK_INIT(FW_FALSE);
    S.res_num = 0; S.res_text[0] = '\0';
    lua_State *L = state();
    int n = S.npush;
    S.npush = 0;
    if (!L || !function) return FW_FALSE;
    get_path(L, function);
    if (!lua_isfunction(L, -1)) {
        lua_pop(L, 1 + n);
        fw__set_error("fw_script_call: no hay funcion '%s'", function);
        return FW_FALSE;
    }
    lua_insert(L, -1 - n);
    if (!protected_call(L, n, 1, function)) return FW_FALSE;
    result_from_top(L);
    lua_pop(L, 1);
    return FW_TRUE;
}

FW_API double      FW_CALL fw_script_result_number(void) { FW_CHECK_INIT(0); return S.res_num; }
FW_API const char *FW_CALL fw_script_result_text(void) { FW_CHECK_INIT(""); return S.res_text; }

FW_API FwBool FW_CALL fw_script_has(const char *name)
{
    FW_CHECK_INIT(FW_FALSE);
    if (!state() || !name) return FW_FALSE;
    get_path(S.L, name);
    bool r = !lua_isnil(S.L, -1);
    lua_pop(S.L, 1);
    return r;
}

/* Asigna lo que esta arriba de la pila a "a.b.c" (crea las tablas que falten) */
static void set_path(lua_State *L, const char *name)
{
    lua_pushglobaltable(L);
    const char *p = name, *dot;
    while ((dot = strchr(p, '.')) != NULL) {
        lua_pushlstring(L, p, (size_t)(dot - p));
        lua_gettable(L, -2);
        if (!lua_istable(L, -1)) {
            lua_pop(L, 1);
            lua_newtable(L);
            lua_pushlstring(L, p, (size_t)(dot - p));
            lua_pushvalue(L, -2);
            lua_settable(L, -4);
        }
        lua_remove(L, -2);
        p = dot + 1;
    }
    lua_pushvalue(L, -2);              /* el valor */
    lua_setfield(L, -2, p);
    lua_pop(L, 2);                     /* tabla y valor */
}

FW_API void FW_CALL fw_script_set_number(const char *name, double value)
{
    FW_CHECK_INIT_VOID();
    if (!state() || !name) return;
    if (value == (double)(lua_Integer)value) lua_pushinteger(S.L, (lua_Integer)value);
    else lua_pushnumber(S.L, value);
    set_path(S.L, name);
}

FW_API void FW_CALL fw_script_set_text(const char *name, const char *text)
{
    FW_CHECK_INIT_VOID();
    if (!state() || !name) return;
    lua_pushstring(S.L, text ? text : "");
    set_path(S.L, name);
}

FW_API double FW_CALL fw_script_get_number(const char *name, double fallback)
{
    FW_CHECK_INIT(fallback);
    if (!state() || !name) return fallback;
    get_path(S.L, name);
    double r = lua_isboolean(S.L, -1) ? lua_toboolean(S.L, -1) : lua_isnumber(S.L, -1) ? lua_tonumber(S.L, -1) : fallback;
    lua_pop(S.L, 1);
    return r;
}

FW_API const char *FW_CALL fw_script_get_text(const char *name)
{
    FW_CHECK_INIT("");
    S.get_text[0] = '\0';
    if (!state() || !name) return S.get_text;
    get_path(S.L, name);
    if (lua_isstring(S.L, -1)) snprintf(S.get_text, sizeof S.get_text, "%s", lua_tostring(S.L, -1));
    lua_pop(S.L, 1);
    return S.get_text;
}

FW_API FwBool FW_CALL fw_script_poll(void)
{
    FW_CHECK_INIT(FW_FALSE);
    free(S.cur_msg); S.cur_msg = NULL;
    if (!S.msg_n) return FW_FALSE;
    S.cur_msg = S.msg[S.msg_head];
    S.msg_head = (S.msg_head + 1) % MAX_MSG;
    S.msg_n--;
    return FW_TRUE;
}

FW_API const char *FW_CALL fw_script_message(void) { FW_CHECK_INIT(""); return S.cur_msg ? S.cur_msg : ""; }
