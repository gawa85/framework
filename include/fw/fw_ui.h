/*
 * fw_ui.h - Interfaz: paneles, botones, casillas, deslizadores, opciones y texto.
 *
 * Modo inmediato: cada frame se "dibuja y pregunta" en la misma llamada, sin
 * crear objetos ni callbacks. El valor entra y sale (no hay punteros), asi
 * funciona igual desde C, Python y Pascal:
 *
 *   fw_ui_begin("Opciones", -1, -1, 180);           // -1 = centrado
 *   volumen = fw_ui_slider("Volumen", volumen, 0, 1);
 *   pantalla = fw_ui_checkbox("Pantalla completa", pantalla);
 *   dificultad = fw_ui_choice("Dificultad", dificultad, "Facil|Normal|Dificil");
 *   nombre = fw_ui_text("Nombre", nombre, 16);
 *   fw_ui_columns(2);
 *   if (fw_ui_button("Aceptar")) ...
 *   if (fw_ui_button("Volver")) ...
 *   fw_ui_end();
 *
 * Se maneja con mouse, teclado o joystick: las acciones "ui_arriba",
 * "ui_abajo", "ui_izquierda", "ui_derecha" y "ui_aceptar" (fw_action.h) vienen
 * asignadas a flechas, Enter/Espacio y la cruceta/A; se pueden reasignar.
 * Se dibuja en coordenadas de pantalla aunque haya camara.
 */
#ifndef FW_UI_H
#define FW_UI_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

#define FW_UI_COLOR_PANEL  0   /* fondo de los paneles        */
#define FW_UI_COLOR_TEXT   1
#define FW_UI_COLOR_WIDGET 2   /* fondo de botones y campos   */
#define FW_UI_COLOR_HOVER  3   /* mouse encima                */
#define FW_UI_COLOR_ACCENT 4   /* relleno de deslizador, tilde */
#define FW_UI_COLOR_FOCUS  5   /* borde del elegido con teclado/joystick */
#define FW_UI_COLOR_COUNT  6

/* Aspecto */
FW_API void FW_CALL fw_ui_set_font(FwFont font);               /* 0 = letra de depuracion */
FW_API void FW_CALL fw_ui_set_color(int32_t slot, FwColor color);

/* Paneles y acomodo */
FW_API void FW_CALL fw_ui_begin(const char *title, float x, float y, float width);  /* x/y -1 = centrado */
FW_API void FW_CALL fw_ui_end(void);
FW_API void FW_CALL fw_ui_columns(int32_t count);   /* los proximos 'count' controles van lado a lado */
FW_API void FW_CALL fw_ui_space(float pixels);

/* Controles */
FW_API void        FW_CALL fw_ui_label(const char *text);
FW_API void        FW_CALL fw_ui_separator(void);
FW_API void        FW_CALL fw_ui_progress(float value);                      /* barra 0..1 */
FW_API FwBool      FW_CALL fw_ui_button(const char *text);                   /* true al apretarlo */
FW_API FwBool      FW_CALL fw_ui_checkbox(const char *text, FwBool value);
FW_API float       FW_CALL fw_ui_slider(const char *text, float value, float min, float max);
FW_API int32_t     FW_CALL fw_ui_choice(const char *text, int32_t index, const char *options);  /* "A|B|C" */
FW_API const char *FW_CALL fw_ui_text(const char *label, const char *value, int32_t max_chars);

/* Estado */
FW_API FwBool  FW_CALL fw_ui_is_hovered(void);    /* mouse sobre la interfaz: el juego no deberia usar el clic */
FW_API FwBool  FW_CALL fw_ui_is_editing(void);    /* escribiendo en un campo de texto */
FW_API int32_t FW_CALL fw_ui_focus(void);         /* indice del control elegido (-1 ninguno) */
FW_API void    FW_CALL fw_ui_set_focus(int32_t index);

FW_EXTERN_C_END
#endif /* FW_UI_H */
