/* fw_subtitles.c - Subtitulos y carteles de sonidos (fw_subtitles.h).
 * Un dialogo a la vez (el nuevo reemplaza al anterior) y hasta MAX_CAPTIONS
 * carteles de sonidos. El tiempo corre con fw_delta: en pausa no se van. */
#include "fw_internal.h"
#include <stdio.h>
#include <string.h>

#define MAX_TEXT      256
#define MAX_CAPTIONS  3
#define MAX_SOUNDS    128
#define DEBUG_GLYPH   8

typedef struct { char text[MAX_TEXT]; char speaker[48]; float left; } Line;
typedef struct { FwSound sound; char text[64]; } Caption;

static struct {
    Line    talk;
    Line    cap[MAX_CAPTIONS];
    Caption sounds[MAX_SOUNDS];
    int32_t nsounds;
    bool    enabled, captions, drawn;
    FwFont  font;
    FwColor text, speaker, back;
    float   margin;
    char    shown[MAX_CAPTIONS + 1][MAX_TEXT + 64];
    int32_t nshown;
} SB;

static bool sb_init(void)
{
    memset(&SB, 0, sizeof SB);
    SB.enabled = true;
    SB.text = FW_RGBA(240, 240, 240, 255);
    SB.speaker = FW_RGBA(250, 210, 110, 255);
    SB.back = FW_RGBA(0, 0, 0, 170);
    SB.margin = 12;
    return true;
}

static void sb_shutdown(void) { memset(&SB, 0, sizeof SB); }

static void tick(Line *l, float dt)
{
    if (l->left <= 0) return;
    l->left -= dt;
    if (l->left < 0) l->left = 0;
}

static void sb_begin_frame(void)
{
    float dt = fw_delta();
    tick(&SB.talk, dt);
    for (int i = 0; i < MAX_CAPTIONS; i++) tick(&SB.cap[i], dt);
    SB.drawn = false;
}

/* lo que se ve, de arriba a abajo: carteles y, abajo de todo, el dialogo */
static void collect(void)
{
    SB.nshown = 0;
    if (SB.captions)
        for (int i = 0; i < MAX_CAPTIONS; i++)
            if (SB.cap[i].left > 0) snprintf(SB.shown[SB.nshown++], sizeof SB.shown[0], "%s", SB.cap[i].text);
    if (SB.enabled && SB.talk.left > 0) {
        if (SB.talk.speaker[0]) snprintf(SB.shown[SB.nshown++], sizeof SB.shown[0], "%s: %s", SB.talk.speaker, SB.talk.text);
        else snprintf(SB.shown[SB.nshown++], sizeof SB.shown[0], "%s", SB.talk.text);
    }
}

static int32_t width_of(const char *s, int32_t n)
{
    char piece[MAX_TEXT + 64];
    if (n > (int32_t)sizeof piece - 1) n = (int32_t)sizeof piece - 1;
    memcpy(piece, s, (size_t)n);
    piece[n] = 0;
    if (SB.font) return fw_text_width(SB.font, piece);
    int32_t chars = 0;
    for (const char *p = piece; *p; p++) if (((unsigned char)*p & 0xC0) != 0x80) chars++;
    return chars * DEBUG_GLYPH;
}

static void draw_piece(const char *s, int32_t n, float x, float y, FwColor c)
{
    char piece[MAX_TEXT + 64];
    if (n > (int32_t)sizeof piece - 1) n = (int32_t)sizeof piece - 1;
    memcpy(piece, s, (size_t)n);
    piece[n] = 0;
    if (SB.font) fw_draw_text(SB.font, piece, x, y, c);
    else fw_draw_debug_text(piece, x, y, c);
}

/* corta en renglones de hasta max_w (entre palabras); devuelve cuantos y donde empiezan */
static int32_t wrap(const char *s, float max_w, int32_t *start, int32_t *len, int32_t cap)
{
    int32_t n = 0, total = (int32_t)strlen(s), pos = 0;
    while (pos < total && n < cap) {
        int32_t end = pos, last_space = -1;
        while (end < total) {
            int32_t next = end + 1;
            while (next < total && ((unsigned char)s[next] & 0xC0) == 0x80) next++;
            if (s[end] == ' ') last_space = end;
            if (width_of(s + pos, next - pos) > max_w && end > pos) break;
            end = next;
        }
        if (end < total && last_space > pos) end = last_space;
        start[n] = pos;
        len[n] = end - pos;
        n++;
        pos = end;
        while (pos < total && s[pos] == ' ') pos++;
    }
    return n;
}

FW_API void FW_CALL fw_subtitles_draw(void)
{
    FW_CHECK_INIT_VOID();
    SB.drawn = true;
    collect();
    if (!SB.nshown) return;
    float sw = (float)fw_screen_width(), sh = (float)fw_screen_height();
    float line_h = SB.font ? (float)fw_text_line_height(SB.font) : DEBUG_GLYPH + 2;
    float y = sh - SB.margin;
    for (int32_t k = SB.nshown - 1; k >= 0; k--) {             /* de abajo para arriba */
        const char *s = SB.shown[k];
        bool talk = SB.enabled && SB.talk.left > 0 && k == SB.nshown - 1;
        int32_t starts[8], lens[8];
        int32_t rows = wrap(s, sw * 0.9f, starts, lens, 8);
        int32_t speaker_len = talk && SB.talk.speaker[0] ? (int32_t)strlen(SB.talk.speaker) + 1 : 0;
        for (int32_t r = rows - 1; r >= 0; r--) {
            y -= line_h + 2;
            float w = (float)width_of(s + starts[r], lens[r]);
            float x = (float)(int32_t)((sw - w) / 2);
            fw_fill_rect(x - 3, y - 2, w + 6, line_h + 3, SB.back);
            int32_t own = r == 0 ? speaker_len : 0;            /* el nombre, de otro color */
            if (own > lens[r]) own = lens[r];
            if (own) draw_piece(s + starts[r], own, x, y, SB.speaker);
            float x2 = x + (own ? (float)width_of(s + starts[r], own) : 0);
            draw_piece(s + starts[r] + own, lens[r] - own, x2, y, SB.text);
        }
        y -= 2;
    }
}

static void sb_end_frame(void) { if (!SB.drawn) fw_subtitles_draw(); }

const FwSubsystem fw__subtitles_subsystem = {
    .name = "subtitles",
    .init = sb_init,
    .shutdown = sb_shutdown,
    .begin_frame = sb_begin_frame,
    .end_frame = sb_end_frame,
};

static float duration(const char *text) { return 1.5f + 0.06f * (float)strlen(text); }

FW_API void FW_CALL fw_subtitle_show(const char *speaker, const char *text, float seconds)
{
    FW_CHECK_INIT_VOID();
    if (!text || !*text) { SB.talk.left = 0; return; }
    snprintf(SB.talk.text, sizeof SB.talk.text, "%s", text);
    snprintf(SB.talk.speaker, sizeof SB.talk.speaker, "%s", speaker ? speaker : "");
    SB.talk.left = seconds > 0 ? seconds : duration(text);
    fw__speech_line(FW_SPEECH_SUBTITLES, speaker, text);
}

FW_API void FW_CALL fw_subtitle_clear(void)
{
    FW_CHECK_INIT_VOID();
    SB.talk.left = 0;
    for (int i = 0; i < MAX_CAPTIONS; i++) SB.cap[i].left = 0;
}

FW_API void   FW_CALL fw_subtitles_set_enabled(FwBool on) { FW_CHECK_INIT_VOID(); SB.enabled = on != 0; }
FW_API FwBool FW_CALL fw_subtitles_enabled(void) { FW_CHECK_INIT(FW_FALSE); return SB.enabled; }
FW_API void   FW_CALL fw_subtitles_set_captions(FwBool on) { FW_CHECK_INIT_VOID(); SB.captions = on != 0; }
FW_API FwBool FW_CALL fw_subtitles_captions(void) { FW_CHECK_INIT(FW_FALSE); return SB.captions; }
FW_API void   FW_CALL fw_subtitles_set_font(FwFont font) { FW_CHECK_INIT_VOID(); SB.font = font; }
FW_API void   FW_CALL fw_subtitles_set_margin(float bottom) { FW_CHECK_INIT_VOID(); SB.margin = bottom < 0 ? 0 : bottom; }

FW_API void FW_CALL fw_subtitles_set_colors(FwColor text, FwColor speaker, FwColor background)
{
    FW_CHECK_INIT_VOID();
    SB.text = text;
    SB.speaker = speaker;
    SB.back = background;
}

FW_API void FW_CALL fw_sound_set_caption(FwSound sound, const char *text)
{
    FW_CHECK_INIT_VOID();
    int32_t i = 0;
    while (i < SB.nsounds && SB.sounds[i].sound != sound) i++;
    if (!text || !*text) {                                /* sacarlo */
        if (i < SB.nsounds) SB.sounds[i] = SB.sounds[--SB.nsounds];
        return;
    }
    if (i == SB.nsounds) {
        if (SB.nsounds == MAX_SOUNDS) { fw__set_error("fw_sound_set_caption: hasta %d sonidos con cartel", MAX_SOUNDS); return; }
        SB.nsounds++;
    }
    SB.sounds[i].sound = sound;
    snprintf(SB.sounds[i].text, sizeof SB.sounds[i].text, "%s", text);
}

void fw__subtitles_sound_played(FwSound sound, float pan)
{
    if (!SB.captions) return;
    const char *what = NULL;
    for (int32_t i = 0; i < SB.nsounds && !what; i++) if (SB.sounds[i].sound == sound) what = SB.sounds[i].text;
    if (!what) return;
    char text[MAX_TEXT];
    if (pan < -0.25f) snprintf(text, sizeof text, "< %s", what);
    else if (pan > 0.25f) snprintf(text, sizeof text, "%s >", what);
    else snprintf(text, sizeof text, "%s", what);
    int slot = -1;
    for (int i = 0; i < MAX_CAPTIONS && slot < 0; i++)    /* el mismo: se renueva */
        if (SB.cap[i].left > 0 && !strcmp(SB.cap[i].text, text)) slot = i;
    for (int i = 0; i < MAX_CAPTIONS && slot < 0; i++)
        if (SB.cap[i].left <= 0) slot = i;
    if (slot < 0) {                                       /* todos ocupados: el que menos le queda */
        slot = 0;
        for (int i = 1; i < MAX_CAPTIONS; i++) if (SB.cap[i].left < SB.cap[slot].left) slot = i;
    }
    snprintf(SB.cap[slot].text, sizeof SB.cap[slot].text, "%s", text);
    SB.cap[slot].left = 2.0f;
}

FW_API int32_t FW_CALL fw_subtitles_count(void) { FW_CHECK_INIT(0); collect(); return SB.nshown; }

FW_API const char *FW_CALL fw_subtitles_line(int32_t i)
{
    FW_CHECK_INIT("");
    collect();
    return i >= 0 && i < SB.nshown ? SB.shown[i] : "";
}
