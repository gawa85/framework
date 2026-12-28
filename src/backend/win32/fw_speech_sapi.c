/* fw_speech_sapi.c - Voz de Windows (SAPI 5) para el backend SDL3.
 * COM desde C: ISpVoice habla de fondo (SPF_ASYNC). Las voces salen de la
 * categoria de voces del registro; el idioma, del atributo "Language" (LCID
 * en hexadecimal). Un solo estado: hay una sola voz por proceso. */
#ifdef _WIN32
#define COBJMACROS
#include <windows.h>
#include <sapi.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "backend/fw_backend.h"

#define MAX_VOICES 32

static const GUID k_clsid_voice = { 0x96749377, 0x3391, 0x11D2, { 0x9E, 0xE3, 0x00, 0xC0, 0x4F, 0x79, 0x73, 0x96 } };
static const GUID k_iid_voice = { 0x6C44DF74, 0x72B9, 0x4992, { 0xA1, 0xEC, 0xEF, 0x99, 0x6E, 0x04, 0x22, 0xD4 } };
static const GUID k_clsid_category = { 0xA910187F, 0x0C7A, 0x45AC, { 0x92, 0xCC, 0x59, 0xED, 0xAF, 0xB7, 0x7B, 0x53 } };
static const GUID k_iid_category = { 0x2D3D3845, 0x39AF, 0x4850, { 0xBB, 0xF9, 0x40, 0xB4, 0x97, 0x80, 0x01, 0x1D } };

static struct {
    ISpVoice       *voice;
    bool            com_mine;
    ISpObjectToken *tokens[MAX_VOICES];
    char            names[MAX_VOICES][96];
    char            langs[MAX_VOICES][8];
    int32_t         nvoices;
} V;

static void to_utf8(const wchar_t *w, char *out, int cap)
{
    if (!WideCharToMultiByte(CP_UTF8, 0, w, -1, out, cap, NULL, NULL)) out[0] = 0;
}

static const char *language_of(const wchar_t *lcid_hex)
{
    unsigned long lcid = wcstoul(lcid_hex, NULL, 16);       /* "80a;c0a": el primero */
    switch (lcid & 0x3FF) {
    case 0x0A: return "es";
    case 0x09: return "en";
    case 0x16: return "pt";
    case 0x0C: return "fr";
    case 0x07: return "de";
    case 0x10: return "it";
    case 0x11: return "ja";
    case 0x04: return "zh";
    default:   return "";
    }
}

static void list_voices(void)
{
    ISpObjectTokenCategory *cat = NULL;
    IEnumSpObjectTokens *list = NULL;
    if (FAILED(CoCreateInstance(&k_clsid_category, NULL, CLSCTX_ALL, &k_iid_category, (void **)&cat))) return;
    if (SUCCEEDED(ISpObjectTokenCategory_SetId(cat, SPCAT_VOICES, FALSE)) &&
        SUCCEEDED(ISpObjectTokenCategory_EnumTokens(cat, NULL, NULL, &list))) {
        ISpObjectToken *t;
        while (V.nvoices < MAX_VOICES && IEnumSpObjectTokens_Next(list, 1, &t, NULL) == S_OK) {
            WCHAR *text = NULL;
            V.names[V.nvoices][0] = 0;
            V.langs[V.nvoices][0] = 0;
            if (SUCCEEDED(ISpObjectToken_GetStringValue(t, NULL, &text)) && text) {
                to_utf8(text, V.names[V.nvoices], sizeof V.names[0]);
                CoTaskMemFree(text);
            }
            ISpDataKey *attr = NULL;
            if (SUCCEEDED(ISpObjectToken_OpenKey(t, L"Attributes", &attr))) {
                WCHAR *lang = NULL;
                if (SUCCEEDED(ISpDataKey_GetStringValue(attr, L"Language", &lang)) && lang) {
                    snprintf(V.langs[V.nvoices], sizeof V.langs[0], "%s", language_of(lang));
                    CoTaskMemFree(lang);
                }
                ISpDataKey_Release(attr);
            }
            V.tokens[V.nvoices++] = t;
        }
        IEnumSpObjectTokens_Release(list);
    }
    ISpObjectTokenCategory_Release(cat);
}

static FwBool s_open(void *self)
{
    (void)self;
    if (V.voice) return FW_TRUE;
    HRESULT hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    V.com_mine = hr == S_OK || hr == S_FALSE;                 /* RPC_E_CHANGED_MODE: ya estaba, sirve igual */
    if (FAILED(CoCreateInstance(&k_clsid_voice, NULL, CLSCTX_ALL, &k_iid_voice, (void **)&V.voice))) {
        V.voice = NULL;
        if (V.com_mine) CoUninitialize();
        V.com_mine = false;
        return FW_FALSE;
    }
    list_voices();
    return FW_TRUE;
}

static void s_close(void *self)
{
    (void)self;
    if (!V.voice) return;
    ISpVoice_Speak(V.voice, NULL, SPF_PURGEBEFORESPEAK, NULL);
    for (int32_t i = 0; i < V.nvoices; i++) ISpObjectToken_Release(V.tokens[i]);
    ISpVoice_Release(V.voice);
    if (V.com_mine) CoUninitialize();
    memset(&V, 0, sizeof V);
}

static FwBool s_say(void *self, const char *text, FwBool interrupt)
{
    (void)self;
    if (!V.voice || !text) return FW_FALSE;
    int n = MultiByteToWideChar(CP_UTF8, 0, text, -1, NULL, 0);
    if (n <= 0) return FW_FALSE;
    WCHAR *w = HeapAlloc(GetProcessHeap(), 0, (size_t)n * sizeof *w);
    if (!w) return FW_FALSE;
    MultiByteToWideChar(CP_UTF8, 0, text, -1, w, n);
    DWORD flags = SPF_ASYNC | SPF_IS_NOT_XML | (interrupt ? SPF_PURGEBEFORESPEAK : 0);
    HRESULT hr = ISpVoice_Speak(V.voice, w, flags, NULL);
    HeapFree(GetProcessHeap(), 0, w);
    return SUCCEEDED(hr);
}

static void s_stop(void *self)
{
    (void)self;
    if (V.voice) ISpVoice_Speak(V.voice, NULL, SPF_ASYNC | SPF_PURGEBEFORESPEAK, NULL);
}

static FwBool s_speaking(void *self)
{
    (void)self;
    SPVOICESTATUS st;
    if (!V.voice || FAILED(ISpVoice_GetStatus(V.voice, &st, NULL))) return FW_FALSE;
    return st.dwRunningState == SPRS_IS_SPEAKING;
}

static void s_rate(void *self, int32_t r) { (void)self; if (V.voice) ISpVoice_SetRate(V.voice, r); }
static void s_volume(void *self, int32_t v) { (void)self; if (V.voice) ISpVoice_SetVolume(V.voice, (USHORT)v); }
static int32_t s_count(void *self) { (void)self; return V.nvoices; }
static const char *s_name(void *self, int32_t i) { (void)self; return i >= 0 && i < V.nvoices ? V.names[i] : ""; }
static const char *s_lang(void *self, int32_t i) { (void)self; return i >= 0 && i < V.nvoices ? V.langs[i] : ""; }

static FwBool s_set_voice(void *self, int32_t i)
{
    (void)self;
    if (!V.voice || i < 0 || i >= V.nvoices) return FW_FALSE;
    return SUCCEEDED(ISpVoice_SetVoice(V.voice, V.tokens[i]));
}

static const FwSpeechApi k_sapi = {
    s_open, s_close, s_say, s_stop, s_speaking, s_rate, s_volume, s_count, s_name, s_lang, s_set_voice
};

const FwSpeechApi *fw__speech_sapi(void) { return &k_sapi; }
#endif
