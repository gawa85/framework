/* fw_speech.c - Lectura en voz alta (fw_speech.h).
 * La voz la da el backend (FwSpeechApi; SAPI en Windows). Se abre recien
 * cuando hace falta, porque cargarla tarda. Los otros modulos avisan con
 * fw__speech_focus (fw_ui), fw__speech_line (subtitulos y dialogos). */
#include "fw_internal.h"
#include <stdio.h>
#include <string.h>

#define B (fw__ctx.backend)
#define SPK (B ? B->speech : NULL)

static struct {
    bool    enabled, opened, failed;
    int32_t what, rate, voice;
    float   volume;
    char    last[512];
    char    focus[256];
} SP;

static bool sp_init(void)
{
    memset(&SP, 0, sizeof SP);
    SP.what = FW_SPEECH_ALL;
    SP.volume = 1;
    SP.voice = -1;
    return true;
}

static void sp_shutdown(void)
{
    if (SP.opened && SPK) SPK->close(B->self);
    memset(&SP, 0, sizeof SP);
}

const FwSubsystem fw__speech_subsystem = {
    .name = "speech",
    .init = sp_init,
    .shutdown = sp_shutdown,
};

static bool ready(void)
{
    if (SP.opened) return true;
    if (SP.failed || !SPK) return false;
    if (!SPK->open(B->self)) { SP.failed = true; return false; }
    SP.opened = true;
    SPK->set_rate(B->self, SP.rate);
    SPK->set_volume(B->self, (int32_t)(SP.volume * 100 + 0.5f));
    if (SP.voice >= 0) SPK->set_voice(B->self, SP.voice);
    return true;
}

static void say(const char *text, bool interrupt)
{
    if (!text || !*text) return;
    snprintf(SP.last, sizeof SP.last, "%s", text);
    if (fw_replay_is_active()) return;                       /* repeticion: en silencio */
    if (ready()) SPK->say(B->self, text, interrupt);
}

/* ---- Lo que avisan los otros modulos ------------------------------------------ */
void fw__speech_focus(const char *text)
{
    if (!SP.enabled || !(SP.what & FW_SPEECH_UI) || !text) return;
    if (!strcmp(SP.focus, text)) return;                     /* ya se dijo */
    snprintf(SP.focus, sizeof SP.focus, "%s", text);
    say(text, true);
}

void fw__speech_line(int32_t kind, const char *speaker, const char *text)
{
    if (!SP.enabled || !(SP.what & kind) || !text || !*text) return;
    char line[512];
    if (speaker && *speaker) snprintf(line, sizeof line, "%s: %s", speaker, text);
    else snprintf(line, sizeof line, "%s", text);
    say(line, kind == FW_SPEECH_DIALOG);
}

/* ---- API -------------------------------------------------------------------------- */
FW_API FwBool FW_CALL fw_speech_available(void) { FW_CHECK_INIT(FW_FALSE); return ready(); }

FW_API void FW_CALL fw_speech_set_enabled(FwBool on)
{
    FW_CHECK_INIT_VOID();
    SP.enabled = on != 0;
    SP.focus[0] = 0;
    if (!SP.enabled && SP.opened && SPK) SPK->stop(B->self);
}

FW_API FwBool  FW_CALL fw_speech_enabled(void) { FW_CHECK_INIT(FW_FALSE); return SP.enabled; }
FW_API void    FW_CALL fw_speech_set_auto(int32_t what) { FW_CHECK_INIT_VOID(); SP.what = what & FW_SPEECH_ALL; }
FW_API int32_t FW_CALL fw_speech_auto(void) { FW_CHECK_INIT(0); return SP.what; }

FW_API void FW_CALL fw_speech_say(const char *text)     { FW_CHECK_INIT_VOID(); say(text, false); }
FW_API void FW_CALL fw_speech_say_now(const char *text) { FW_CHECK_INIT_VOID(); say(text, true); }

FW_API void FW_CALL fw_speech_stop(void)
{
    FW_CHECK_INIT_VOID();
    if (SP.opened && SPK) SPK->stop(B->self);
}

FW_API FwBool FW_CALL fw_speech_speaking(void)
{
    FW_CHECK_INIT(FW_FALSE);
    return SP.opened && SPK && SPK->speaking(B->self);
}

FW_API const char *FW_CALL fw_speech_last(void) { FW_CHECK_INIT(""); return SP.last; }

FW_API void FW_CALL fw_speech_set_rate(int32_t rate)
{
    FW_CHECK_INIT_VOID();
    SP.rate = rate < -10 ? -10 : rate > 10 ? 10 : rate;
    if (SP.opened) SPK->set_rate(B->self, SP.rate);
}

FW_API void FW_CALL fw_speech_set_volume(float v)
{
    FW_CHECK_INIT_VOID();
    SP.volume = v < 0 ? 0 : v > 1 ? 1 : v;
    if (SP.opened) SPK->set_volume(B->self, (int32_t)(SP.volume * 100 + 0.5f));
}

FW_API int32_t FW_CALL fw_speech_voice_count(void) { FW_CHECK_INIT(0); return ready() ? SPK->voice_count(B->self) : 0; }

FW_API const char *FW_CALL fw_speech_voice_name(int32_t i)
{
    FW_CHECK_INIT("");
    return ready() ? SPK->voice_name(B->self, i) : "";
}

FW_API const char *FW_CALL fw_speech_voice_language(int32_t i)
{
    FW_CHECK_INIT("");
    return ready() ? SPK->voice_language(B->self, i) : "";
}

FW_API FwBool FW_CALL fw_speech_set_voice(int32_t i)
{
    FW_CHECK_INIT(FW_FALSE);
    if (!ready() || !SPK->set_voice(B->self, i)) { fw__set_error("fw_speech_set_voice: no hay una voz %d", (int)i); return FW_FALSE; }
    SP.voice = i;
    return FW_TRUE;
}

FW_API FwBool FW_CALL fw_speech_set_language(const char *code)
{
    FW_CHECK_INIT(FW_FALSE);
    if (!code || !ready()) return FW_FALSE;
    int32_t n = SPK->voice_count(B->self);
    for (int32_t i = 0; i < n; i++)
        if (!strncmp(SPK->voice_language(B->self, i), code, 2)) return fw_speech_set_voice(i);
    fw__set_error("fw_speech_set_language: no hay voces en '%s'", code);
    return FW_FALSE;
}

FW_API int32_t FW_CALL fw_speech_voice(void) { FW_CHECK_INIT(-1); return SP.voice; }
