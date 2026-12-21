/*
 * fw_ui_skin.h - INTERNO. Como se ve la interfaz.
 * SOLID: fw_ui.c decide QUE pasa (foco, clics, valores, acomodo) y le pide a
 * un FwUiSkin que lo dibuje. Otro aspecto (texturas, 9-slice...) es otra
 * tabla de funciones, sin tocar la logica.
 */
#ifndef FW_UI_SKIN_H
#define FW_UI_SKIN_H
#include "fw_internal.h"

typedef struct FwUiStyle {
    FwColor color[FW_UI_COLOR_COUNT];
    FwFont  font;
    float   pad, gap;
} FwUiStyle;

typedef struct FwUiRect { float x, y, w, h; } FwUiRect;
typedef struct FwUiLook { bool hot, focus, active; } FwUiLook;   /* estado visual de un control */

typedef struct FwUiSkin {
    void (*panel)(const FwUiStyle *s, FwUiRect r, const char *title);
    void (*label)(const FwUiStyle *s, FwUiRect r, const char *text);
    void (*separator)(const FwUiStyle *s, FwUiRect r);
    void (*progress)(const FwUiStyle *s, FwUiRect r, float t);
    void (*button)(const FwUiStyle *s, FwUiRect r, const char *text, FwUiLook l);
    void (*checkbox)(const FwUiStyle *s, FwUiRect r, const char *text, bool on, FwUiLook l);
    void (*slider)(const FwUiStyle *s, FwUiRect r, const char *text, float t, const char *value, FwUiLook l);
    void (*choice)(const FwUiStyle *s, FwUiRect r, const char *text, const char *option, FwUiLook l);
    void (*text_field)(const FwUiStyle *s, FwUiRect r, const char *label, const char *text, bool editing, FwUiLook l);
} FwUiSkin;

extern const FwUiSkin fw__ui_default_skin;

/* Texto con la fuente del estilo (o la de depuracion si no hay) */
float fw__ui_text_w(const FwUiStyle *s, const char *text);
float fw__ui_text_h(const FwUiStyle *s);
void  fw__ui_text(const FwUiStyle *s, const char *text, float x, float y, FwColor c);

#endif /* FW_UI_SKIN_H */
