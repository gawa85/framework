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

/* Imagenes nine-slice para el fondo (en lugar del color plano) */
#define FW_UI_IMAGE_PANEL  0   /* paneles y ventanas          */
#define FW_UI_IMAGE_WIDGET 1   /* botones, casillas...        */
#define FW_UI_IMAGE_HOVER  2   /* boton con el mouse encima o apretado */
#define FW_UI_IMAGE_COUNT  3

/* Aspecto */
FW_API void FW_CALL fw_ui_set_font(FwFont font);               /* 0 = letra de depuracion */
FW_API void FW_CALL fw_ui_set_color(int32_t slot, FwColor color);
/* Region de 'tex' con marco de 'border' px; tex = FW_NONE vuelve al color plano. */
FW_API void FW_CALL fw_ui_set_image(int32_t slot, FwTexture tex, float src_x, float src_y,
                                    float src_w, float src_h, float border);

/* Paneles y acomodo */
FW_API void FW_CALL fw_ui_begin(const char *title, float x, float y, float width);  /* x/y -1 = centrado */
FW_API void FW_CALL fw_ui_end(void);
FW_API void FW_CALL fw_ui_columns(int32_t count);   /* los proximos 'count' controles van lado a lado */
FW_API float FW_CALL fw_ui_row_height(void);        /* alto de una fila con la letra de ahora */
FW_API void FW_CALL fw_ui_space(float pixels);

/* Ventanas: se arrastran por el titulo y tienen boton de cerrar. x/y son la
 * posicion inicial (-1 = centrada); despues se recuerda donde la dejaron.
 * Devuelve FW_FALSE el frame en que la cierran (y ahi no se llama a fw_ui_end):
 *   if (abierta && !fw_ui_window_begin("Inventario", 20, 20, 200)) abierta = false;
 *   else if (abierta) { ...controles...; fw_ui_end(); }
 * Si se superponen, la que se dibuja despues queda arriba y recibe el click. */
FW_API FwBool FW_CALL fw_ui_window_begin(const char *title, float x, float y, float width);

/* Zona con scroll: lo que va entre begin y end se recorta a 'height' px y
 * se mueve con la rueda o la barra. Sigue al foco del teclado/joystick. */
FW_API void FW_CALL fw_ui_scroll_begin(float height);
FW_API void FW_CALL fw_ui_scroll_end(void);
FW_API void FW_CALL fw_ui_scroll_to_bottom(void);     /* entre begin y end: ir al final (registros, chat) */

/* Controles */
FW_API void        FW_CALL fw_ui_label(const char *text);
FW_API void        FW_CALL fw_ui_separator(void);
FW_API void        FW_CALL fw_ui_progress(float value);                      /* barra 0..1 */
FW_API FwBool      FW_CALL fw_ui_button(const char *text);                   /* true al apretarlo */
FW_API FwBool      FW_CALL fw_ui_checkbox(const char *text, FwBool value);
FW_API float       FW_CALL fw_ui_slider(const char *text, float value, float min, float max);
FW_API int32_t     FW_CALL fw_ui_choice(const char *text, int32_t index, const char *options);  /* "A|B|C" */
FW_API const char *FW_CALL fw_ui_text(const char *label, const char *value, int32_t max_chars);
/* Texto largo: se corta en renglones al ancho del panel (respeta los '\n'). */
FW_API void        FW_CALL fw_ui_paragraph(const char *text);
/* Imagen (region de textura). w/h <= 0 = tamano de la region (o proporcional). */
FW_API void        FW_CALL fw_ui_image(FwTexture tex, float src_x, float src_y, float src_w, float src_h, float w, float h);
/* Boton con icono (y texto opcional). */
FW_API FwBool      FW_CALL fw_ui_button_image(FwTexture tex, float src_x, float src_y, float src_w, float src_h, const char *text);
/* Lista con scroll: "Uno|Dos|Tres", 'rows' renglones visibles. Devuelve el
 * elegido (-1 ninguno). Mouse, rueda, barra, y arriba/abajo con teclado. */
FW_API int32_t     FW_CALL fw_ui_list(int32_t selected, const char *items, int32_t rows);

/* Carteles de ayuda */
FW_API void FW_CALL fw_ui_tooltip(const char *text);   /* del ultimo control, con demora */
FW_API void FW_CALL fw_tooltip(const char *text);      /* junto al mouse, este frame (desde cualquier lado) */

/* Estado */
FW_API FwBool  FW_CALL fw_ui_is_hovered(void);    /* mouse sobre la interfaz: el juego no deberia usar el clic */
FW_API FwBool  FW_CALL fw_ui_is_editing(void);    /* escribiendo en un campo de texto */
FW_API int32_t FW_CALL fw_ui_focus(void);         /* indice del control elegido (-1 ninguno) */
FW_API void    FW_CALL fw_ui_set_focus(int32_t index);

FW_EXTERN_C_END
#endif /* FW_UI_H */
