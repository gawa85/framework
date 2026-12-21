/*
 * fw_ui_skin.h - INTERNO. Como se ve la interfaz.
 * SOLID: fw_ui.c decide QUE pasa (foco, clics, valores, acomodo) y le pide a
 * un FwUiSkin que lo dibuje. Otro aspecto (texturas, 9-slice...) es otra
 * tabla de funciones, sin tocar la logica.
 */
#ifndef FW_UI_SKIN_H
#define FW_UI_SKIN_H
#include "fw_internal.h"

typedef struct FwUiImage { FwTexture tex; float sx, sy, sw, sh, border; } FwUiImage;   /* nine-slice */

typedef struct FwUiStyle {
    FwColor   color[FW_UI_COLOR_COUNT];
    FwUiImage image[FW_UI_IMAGE_COUNT];   /* tex 0 = color plano */
    FwFont    font;
    float     pad, gap;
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
    void (*paragraph)(const FwUiStyle *s, FwUiRect r, const char *text);
    void (*image)(const FwUiStyle *s, FwUiRect r, FwTexture tex, float sx, float sy, float sw, float sh);
    void (*button_image)(const FwUiStyle *s, FwUiRect r, FwTexture tex, float sx, float sy, float sw, float sh, const char *text, FwUiLook l);
    void (*list_box)(const FwUiStyle *s, FwUiRect r, FwUiLook l);
    void (*list_row)(const FwUiStyle *s, FwUiRect r, const char *text, bool selected, bool hot);
    void (*scroll_box)(const FwUiStyle *s, FwUiRect r);
    void (*scrollbar)(const FwUiStyle *s, FwUiRect track, FwUiRect thumb, bool active);
    void (*close_button)(const FwUiStyle *s, FwUiRect r, FwUiLook l);
    void (*tooltip)(const FwUiStyle *s, FwUiRect r, const char *text, float wrap);
} FwUiSkin;

extern const FwUiSkin fw__ui_default_skin;

/* Texto con la fuente del estilo (o la de depuracion si no hay) */
/* Margen extra dentro de los paneles para no pisar el marco de la imagen */
static inline float fw__ui_inset(const FwUiStyle *s)
{
    float b = s->image[FW_UI_IMAGE_PANEL].tex ? s->image[FW_UI_IMAGE_PANEL].border - s->pad : 0;
    return b > 0 ? b : 0;
}
float fw__ui_text_w(const FwUiStyle *s, const char *text);
float fw__ui_text_h(const FwUiStyle *s);
void  fw__ui_text(const FwUiStyle *s, const char *text, float x, float y, FwColor c);

#endif /* FW_UI_SKIN_H */
