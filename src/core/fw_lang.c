/* fw_lang.c - Textos por idioma (fw_lang.h).
 * Todo vive en un FwData: { "es": {...}, "en": {...} }. Buscar una clave es
 * leer "<idioma>.<clave>" (los puntos de la clave bajan por los objetos). */
#include "fw_internal.h"
#include "fw_expr.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LANGS 16
#define RING      8
#define TEXT_LEN  1024

static struct {
    FwData  texts;
    char    codes[MAX_LANGS][16];
    int32_t count;
    char    current[16], fallback[16];
    char    ring[RING][TEXT_LEN];
    int32_t next;
    int32_t missing;
    char    system[16];
} LG;

static bool lang_init(void) { memset(&LG, 0, sizeof LG); return true; }
static void lang_shutdown(void) { if (LG.texts) fw_data_free(LG.texts); memset(&LG, 0, sizeof LG); }
static void lang_debug_text(char *out, size_t size)
{
    snprintf(out, size, "idioma: '%s', %d cargados, %d claves faltan", LG.current, (int)LG.count, (int)LG.missing);
}

const FwSubsystem fw__lang_subsystem = {
    .name = "lang",
    .init = lang_init,
    .shutdown = lang_shutdown,
    .debug_text = lang_debug_text,
};

static char *slot(void)
{
    char *s = LG.ring[LG.next];
    LG.next = (LG.next + 1) % RING;
    return s;
}

static int find_code(const char *code)
{
    for (int32_t i = 0; i < LG.count; i++) if (strcmp(LG.codes[i], code) == 0) return i;
    return -1;
}

/* Copia hoja por hoja: los objetos se mezclan en vez de reemplazarse */
static void merge(FwData data, const char *path)
{
    if (fw_data_type(data, path) != FW_DATA_OBJECT) {
        fw_data_copy(LG.texts, path, data, path);
        return;
    }
    if (fw_data_type(LG.texts, path) != FW_DATA_OBJECT) fw_data_set_object(LG.texts, path);
    int32_t keys = fw_data_count(data, path);
    for (int32_t k = 0; k < keys; k++) {
        char child[256];
        snprintf(child, sizeof child, "%s.%s", path, fw_data_key(data, path, k));
        merge(data, child);
    }
}

FW_API FwBool FW_CALL fw_lang_load_data(FwData data)
{
    FW_CHECK_INIT(FW_FALSE);
    if (fw_data_type(data, "") != FW_DATA_OBJECT) {
        fw__set_error("fw_lang_load_data: se esperaba un objeto con un idioma por clave");
        return FW_FALSE;
    }
    if (!LG.texts) LG.texts = fw_data_create();
    int32_t n = fw_data_count(data, "");
    for (int32_t i = 0; i < n; i++) {
        const char *code = fw_data_key(data, "", i);
        if (!code || !*code || strlen(code) >= sizeof LG.codes[0] || strchr(code, '.')) continue;
        if (fw_data_type(data, code) != FW_DATA_OBJECT) continue;
        if (find_code(code) < 0) {
            if (LG.count == MAX_LANGS) { fw__set_error("fw_lang_load_data: mas de %d idiomas", MAX_LANGS); return FW_FALSE; }
            snprintf(LG.codes[LG.count++], sizeof LG.codes[0], "%s", code);
            fw_data_set_object(LG.texts, code);
        }
        merge(data, code);                      /* un segundo archivo agrega o pisa */
    }
    if (!LG.current[0] && LG.count) snprintf(LG.current, sizeof LG.current, "%s", LG.codes[0]);
    if (!LG.fallback[0] && LG.count) snprintf(LG.fallback, sizeof LG.fallback, "%s", LG.codes[0]);
    return FW_TRUE;
}

FW_API FwBool FW_CALL fw_lang_load(const char *path)
{
    FW_CHECK_INIT(FW_FALSE);
    FwData d = fw_data_load(path);
    if (!d) return FW_FALSE;
    FwBool ok = fw_lang_load_data(d);
    fw_data_free(d);
    return ok;
}

FW_API FwBool FW_CALL fw_lang_set(const char *code)
{
    FW_CHECK_INIT(FW_FALSE);
    if (!code || find_code(code) < 0) return FW_FALSE;
    snprintf(LG.current, sizeof LG.current, "%s", code);
    return FW_TRUE;
}

FW_API const char *FW_CALL fw_lang_current(void) { FW_CHECK_INIT(""); return LG.current; }

FW_API void FW_CALL fw_lang_set_fallback(const char *code)
{
    FW_CHECK_INIT_VOID();
    snprintf(LG.fallback, sizeof LG.fallback, "%s", code ? code : "");
}

FW_API int32_t FW_CALL fw_lang_count(void) { FW_CHECK_INIT(0); return LG.count; }

FW_API const char *FW_CALL fw_lang_code(int32_t index)
{
    FW_CHECK_INIT("");
    return index >= 0 && index < LG.count ? LG.codes[index] : "";
}

FW_API const char *FW_CALL fw_lang_name(int32_t index)
{
    FW_CHECK_INIT("");
    if (index < 0 || index >= LG.count) return "";
    char path[40];
    snprintf(path, sizeof path, "%s._name", LG.codes[index]);
    const char *name = fw_data_get_text(LG.texts, path, LG.codes[index]);
    char *out = slot();
    snprintf(out, TEXT_LEN, "%s", name);
    return out;
}

FW_API const char *FW_CALL fw_lang_system(void)
{
    FW_CHECK_INIT("");
    const FwPlatformApi *p = fw__ctx.backend->platform;
    LG.system[0] = 0;
    if (p->locale && p->locale(fw__ctx.backend->self, LG.system, sizeof LG.system)) {
        char *cut = strpbrk(LG.system, "_-");      /* "es_AR" -> "es" */
        if (cut) *cut = 0;
    }
    return LG.system;
}

FW_API void FW_CALL fw_lang_clear(void)
{
    FW_CHECK_INIT_VOID();
    if (LG.texts) fw_data_free(LG.texts);
    LG.texts = FW_NONE;
    LG.count = 0;
    LG.current[0] = LG.fallback[0] = 0;
    LG.missing = 0;
}

/* El texto de una clave en un idioma, o NULL */
static const char *in_lang(const char *lang, const char *key, const char *suffix)
{
    if (!LG.texts || !lang[0] || !key || !*key) return NULL;
    char path[256];
    snprintf(path, sizeof path, "%s.%s%s", lang, key, suffix);
    return fw_data_type(LG.texts, path) == FW_DATA_TEXT ? fw_data_get_text(LG.texts, path, "") : NULL;
}

/* En el idioma elegido; si no esta, en el de respaldo */
static const char *lookup(const char *key)
{
    const char *t = in_lang(LG.current, key, "");
    return t ? t : in_lang(LG.fallback, key, "");
}

/* El plural se resuelve dentro de cada idioma: "zero" solo si ese idioma lo tiene */
static const char *plural(const char *lang, const char *key, int32_t n)
{
    const char *t = n == 0 ? in_lang(lang, key, ".zero") : NULL;
    if (!t) t = in_lang(lang, key, n == 1 ? ".one" : ".other");
    if (!t) t = in_lang(lang, key, "");
    return t;
}

static const char *or_missing(const char *key, const char *found)
{
    if (found) return found;
    LG.missing++;
    return key ? key : "";
}

/* {nombre} -> valor; n (si no es NULL) reemplaza {n} */
static const char *fill(const char *text, FwData vars, const char *n)
{
    char *out = slot();
    size_t used = 0;
    for (const char *c = text; *c && used + 1 < TEXT_LEN; ) {
        const char *close = *c == '{' ? strchr(c, '}') : NULL;
        if (close && close - c - 1 > 0 && close - c - 1 < 64) {
            char name[64], value[160] = "";
            memcpy(name, c + 1, (size_t)(close - c - 1));
            name[close - c - 1] = 0;
            if (n && strcmp(name, "n") == 0) snprintf(value, sizeof value, "%s", n);
            else if (vars) fw__expr_format(vars, name, value, sizeof value);
            else snprintf(value, sizeof value, "{%s}", name);
            size_t len = strlen(value);
            if (used + len >= TEXT_LEN) len = TEXT_LEN - 1 - used;
            memcpy(out + used, value, len);
            used += len;
            c = close + 1;
        } else {
            out[used++] = *c++;
        }
    }
    out[used] = 0;
    return out;
}

FW_API const char *FW_CALL fw_tr(const char *key)
{
    FW_CHECK_INIT("");
    return or_missing(key, lookup(key));
}

FW_API const char *FW_CALL fw_tr_count(const char *key, int32_t n)
{
    FW_CHECK_INIT("");
    char number[16];
    const char *text = plural(LG.current, key, n);
    if (!text) text = plural(LG.fallback, key, n);
    snprintf(number, sizeof number, "%d", (int)n);
    return fill(or_missing(key, text), FW_NONE, number);
}

FW_API const char *FW_CALL fw_tr_vars(const char *key, FwData vars)
{
    FW_CHECK_INIT("");
    return fill(or_missing(key, lookup(key)), vars, NULL);
}

FW_API FwBool FW_CALL fw_tr_has(const char *key) { FW_CHECK_INIT(FW_FALSE); return lookup(key) != NULL; }
FW_API int32_t FW_CALL fw_lang_missing(void) { FW_CHECK_INIT(0); return LG.missing; }

FW_API int32_t FW_CALL fw_utf8_length(const char *text)
{
    int32_t n = 0;
    for (const unsigned char *c = (const unsigned char *)(text ? text : ""); *c; c++)
        if ((*c & 0xC0) != 0x80) n++;               /* los bytes de continuacion no cuentan */
    return n;
}
