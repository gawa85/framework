/* fw_bidi.c - Texto bidireccional (arabe, hebreo mezclados con latin y numeros).
 *
 * Una version simplificada del algoritmo bidi de Unicode (UAX #9) sin
 * incrustaciones explicitas: clasifica cada letra (fuerte L o R, numero,
 * neutra), resuelve numeros y neutras por su contexto, da niveles y ordena
 * los tramos de un renglon como se ven (regla L2). Cada tramo se dibuja con
 * su direccion: HarfBuzz (en el backend) une las letras arabes y da vuelta
 * los glifos de los tramos RTL. Es logica pura: no toca el backend. */
#include "fw_internal.h"
#include <string.h>

enum { CL_L, CL_R, CL_EN, CL_AN, CL_N, CL_NSM };

/* Lee un codepoint UTF-8; *len = bytes que ocupa (1 si es invalido). */
static uint32_t utf8_next(const char *s, int32_t *len)
{
    const unsigned char *p = (const unsigned char *)s;
    if (p[0] < 0x80) { *len = 1; return p[0]; }
    if ((p[0] & 0xE0) == 0xC0 && (p[1] & 0xC0) == 0x80) { *len = 2; return ((p[0] & 31u) << 6) | (p[1] & 63u); }
    if ((p[0] & 0xF0) == 0xE0 && (p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80) {
        *len = 3;
        return ((p[0] & 15u) << 12) | ((p[1] & 63u) << 6) | (p[2] & 63u);
    }
    if ((p[0] & 0xF8) == 0xF0 && (p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80 && (p[3] & 0xC0) == 0x80) {
        *len = 4;
        return ((p[0] & 7u) << 18) | ((p[1] & 63u) << 12) | ((p[2] & 63u) << 6) | (p[3] & 63u);
    }
    *len = 1;
    return 0xFFFD;
}

static int classify(uint32_t c)
{
    if (c >= '0' && c <= '9') return CL_EN;
    if (c < 0x80) return ((c | 32) >= 'a' && (c | 32) <= 'z') ? CL_L : CL_N;
    if ((c >= 0x0591 && c <= 0x05BD) || c == 0x05BF || c == 0x05C1 || c == 0x05C2 || c == 0x05C4 ||
        c == 0x05C5 || c == 0x05C7 || (c >= 0x0610 && c <= 0x061A) || (c >= 0x064B && c <= 0x065F) ||
        c == 0x0670 || (c >= 0x06D6 && c <= 0x06ED) || (c >= 0x0300 && c <= 0x036F))
        return CL_NSM;                                       /* marcas: van con la letra de antes */
    if ((c >= 0x0660 && c <= 0x0669) || (c >= 0x06F0 && c <= 0x06F9)) return CL_AN;
    if ((c >= 0x0590 && c <= 0x08FF) || (c >= 0xFB1D && c <= 0xFDFF) || (c >= 0xFE70 && c <= 0xFEFF) ||
        (c >= 0x10800 && c <= 0x10FFF) || (c >= 0x1E800 && c <= 0x1EFFF))
        return CL_R;
    if (c < 0xC0 || (c >= 0x2000 && c <= 0x206F) || (c >= 0x2190 && c <= 0x2BFF) || (c >= 0x3000 && c <= 0x303F) ||
        (c >= 0xFF00 && c <= 0xFF0F) || (c >= 0xFF1A && c <= 0xFF20) || c == 0xFFFD)
        return CL_N;                                         /* espacios, signos, flechas */
    return CL_L;                                             /* el resto de las letras (latin, CJK...) */
}

static uint32_t script_of(uint32_t c)
{
    if ((c >= 0x0590 && c <= 0x05FF) || (c >= 0xFB1D && c <= 0xFB4F))
        return ((uint32_t)'H' << 24) | ((uint32_t)'e' << 16) | ((uint32_t)'b' << 8) | 'r';
    if ((c >= 0x0700 && c <= 0x074F))
        return ((uint32_t)'S' << 24) | ((uint32_t)'y' << 16) | ((uint32_t)'r' << 8) | 'c';
    return ((uint32_t)'A' << 24) | ((uint32_t)'r' << 16) | ((uint32_t)'a' << 8) | 'b';
}

int32_t fw__bidi_has_rtl(const char *text)
{
    for (const char *p = text; p && *p;) {
        int32_t n;
        uint32_t c = utf8_next(p, &n);
        int cl = classify(c);
        if (cl == CL_R || cl == CL_AN) return 1;
        p += n;
    }
    return 0;
}

FW_API int32_t FW_CALL fw_text_direction(const char *text)
{
    for (const char *p = text; p && *p;) {
        int32_t n;
        int cl = classify(utf8_next(p, &n));
        if (cl == CL_L) return FW_TEXT_LTR;
        if (cl == CL_R) return FW_TEXT_RTL;
        p += n;
    }
    return FW_TEXT_LTR;
}

#define MAX_CHARS 1024

int32_t fw__bidi_runs(const char *text, int32_t dir, FwBidiRun *runs, int32_t max_runs)
{
    static int8_t   cls[MAX_CHARS];
    static int32_t  pos[MAX_CHARS + 1];
    static uint8_t  lvl[MAX_CHARS];
    static uint32_t cps[MAX_CHARS];
    int32_t count = 0, bytes = 0;
    if (!text || max_runs <= 0) return 0;
    while (text[bytes] && count < MAX_CHARS) {
        int32_t n;
        cps[count] = utf8_next(text + bytes, &n);
        cls[count] = (int8_t)classify(cps[count]);
        pos[count] = bytes;
        bytes += n;
        count++;
    }
    pos[count] = bytes;
    if (!count) return 0;
    int para = dir == FW_TEXT_RTL ? 1 : dir == FW_TEXT_LTR ? 0 : (fw_text_direction(text) == FW_TEXT_RTL);

    /* W1: las marcas toman la clase de la letra anterior */
    for (int32_t i = 0; i < count; i++)
        if (cls[i] == CL_NSM) cls[i] = (int8_t)(i ? cls[i - 1] : (para ? CL_R : CL_L));
    /* W4: "1.5", "3,000", "12:30" o "1/2" son un solo numero */
    for (int32_t i = 1; i + 1 < count; i++)
        if (cls[i] == CL_N && cls[i - 1] == CL_EN && cls[i + 1] == CL_EN &&
            (cps[i] == '.' || cps[i] == ',' || cps[i] == ':' || cps[i] == '/'))
            cls[i] = CL_EN;
    /* W7: un numero despues de letras latinas es latino */
    int last_strong = para ? CL_R : CL_L;
    for (int32_t i = 0; i < count; i++) {
        if (cls[i] == CL_L || cls[i] == CL_R) last_strong = cls[i];
        else if (cls[i] == CL_EN && last_strong == CL_L) cls[i] = CL_L;
    }
    /* N1/N2: las neutras entre dos iguales toman esa direccion; si no, la del parrafo */
    for (int32_t i = 0; i < count;) {
        if (cls[i] != CL_N) { i++; continue; }
        int32_t j = i;
        while (j < count && cls[j] == CL_N) j++;
        int before = i ? (cls[i - 1] == CL_L ? CL_L : CL_R) : (para ? CL_R : CL_L);
        int after = j < count ? (cls[j] == CL_L ? CL_L : CL_R) : (para ? CL_R : CL_L);
        int8_t take = (int8_t)(before == after ? before : (para ? CL_R : CL_L));
        for (int32_t k = i; k < j; k++) cls[k] = take;
        i = j;
    }
    /* I1/I2: niveles */
    for (int32_t i = 0; i < count; i++) {
        if (para == 0) lvl[i] = (uint8_t)(cls[i] == CL_L ? 0 : cls[i] == CL_R ? 1 : 2);
        else lvl[i] = (uint8_t)(cls[i] == CL_R ? 1 : 2);
    }
    /* L1: los espacios del final quedan con el nivel del parrafo */
    for (int32_t i = count - 1; i >= 0 && (cps[i] == ' ' || cps[i] == '\t'); i--) lvl[i] = (uint8_t)para;

    /* tramos en orden logico */
    int32_t n = 0;
    for (int32_t i = 0; i < count;) {
        int32_t j = i + 1;
        while (j < count && lvl[j] == lvl[i] && (n < max_runs - 1)) j++;
        if (n == max_runs - 1) j = count;                    /* sin lugar: el resto en uno */
        FwBidiRun *r = &runs[n++];
        r->start = pos[i];
        r->len = pos[j] - pos[i];
        r->level = lvl[i];
        r->script = 0;
        if (lvl[i] & 1)
            for (int32_t k = i; k < j; k++)
                if (classify(cps[k]) == CL_R) { r->script = script_of(cps[k]); break; }
        i = j;
    }
    /* L2: de nivel mas alto al 1, dar vuelta cada seguidilla con nivel >= ese */
    int top = 0;
    for (int32_t i = 0; i < n; i++) if (runs[i].level > top) top = runs[i].level;
    for (int l = top; l >= 1; l--)
        for (int32_t i = 0; i < n;) {
            if (runs[i].level < l) { i++; continue; }
            int32_t j = i;
            while (j < n && runs[j].level >= l) j++;
            for (int32_t a = i, b = j - 1; a < b; a++, b--) {
                FwBidiRun t = runs[a];
                runs[a] = runs[b];
                runs[b] = t;
            }
            i = j;
        }
    return n;
}

static uint32_t mirror(uint32_t c)
{
    switch (c) {
    case '(': return ')';
    case ')': return '(';
    case '[': return ']';
    case ']': return '[';
    case '{': return '}';
    case '}': return '{';
    case '<': return '>';
    case '>': return '<';
    case 0xAB: return 0xBB;
    case 0xBB: return 0xAB;
    default: return c;
    }
}

static int32_t put_utf8(char *out, int32_t at, int32_t cap, uint32_t c)
{
    char b[4];
    int32_t n;
    if (c < 0x80) { b[0] = (char)c; n = 1; }
    else if (c < 0x800) { b[0] = (char)(0xC0 | (c >> 6)); b[1] = (char)(0x80 | (c & 63)); n = 2; }
    else if (c < 0x10000) {
        b[0] = (char)(0xE0 | (c >> 12)); b[1] = (char)(0x80 | ((c >> 6) & 63)); b[2] = (char)(0x80 | (c & 63)); n = 3;
    } else {
        b[0] = (char)(0xF0 | (c >> 18)); b[1] = (char)(0x80 | ((c >> 12) & 63));
        b[2] = (char)(0x80 | ((c >> 6) & 63)); b[3] = (char)(0x80 | (c & 63)); n = 4;
    }
    if (at + n >= cap) return at;
    memcpy(out + at, b, (size_t)n);
    return at + n;
}

FW_API const char *FW_CALL fw_text_visual(const char *text, int32_t dir)
{
    static char out[MAX_CHARS * 4 + 1];
    static FwBidiRun runs[256];
    out[0] = '\0';
    if (!text) return out;
    int32_t n = fw__bidi_runs(text, dir, runs, 256), at = 0;
    for (int32_t r = 0; r < n; r++) {
        const char *s = text + runs[r].start;
        if (!(runs[r].level & 1)) {
            for (int32_t k = 0; k < runs[r].len && at < (int32_t)sizeof out - 1; k++) out[at++] = s[k];
            continue;
        }
        uint32_t cps[MAX_CHARS];                             /* del final al principio, con espejos */
        int32_t m = 0;
        for (int32_t k = 0; k < runs[r].len && m < MAX_CHARS;) {
            int32_t len;
            cps[m++] = utf8_next(s + k, &len);
            k += len;
        }
        while (m > 0) at = put_utf8(out, at, (int32_t)sizeof out, mirror(cps[--m]));
    }
    out[at] = '\0';
    return out;
}
