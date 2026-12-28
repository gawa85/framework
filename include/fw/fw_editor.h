/*
 * fw_editor.h - Editor de niveles dentro del juego.
 *
 * Abre un FwGrid para pintarlo con el mouse mientras el juego corre: el
 * juego sigue dibujando su mapa como siempre y el editor pone encima la
 * paleta, la grilla y el cursor. Guarda en el mismo texto que lee
 * fw_grid_load, asi el nivel editado es el archivo del juego.
 *
 *   fw_editor_add_brush('.', "pasto");          // la paleta: valor y nombre
 *   fw_editor_add_brush('~', "agua");
 *   fw_editor_set_tilesets(suelo, objetos);       // para ver las muestras (0 = colores)
 *   ...
 *   if (fw_was_key_pressed(FW_KEY_F2)) {
 *       if (fw_editor_active()) fw_editor_close();
 *       else fw_editor_open(mapa, "assets/nivel1.txt");
 *   }
 *   if (fw_editor_active()) fw_editor_update();   // el editor maneja mouse, teclas y camara
 *   else jugar();
 *   dibujar_mapa();
 *   fw_editor_draw();                             // arriba de todo (si esta abierto)
 *
 * Herramientas: B lapiz, R rectangulo, F balde (relleno). Click izquierdo
 * pinta; click derecho toma el valor de la casilla (gotero). 1..9 elige el
 * pincel. Ctrl+Z deshacer, Ctrl+Y rehacer, Ctrl+S guardar, G ver la
 * grilla. WASD o el boton del medio mueven la camara; la rueda acerca.
 * Mientras esta abierto el editor es duenio de la camara.
 */
#ifndef FW_EDITOR_H
#define FW_EDITOR_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

#define FW_EDITOR_PENCIL 0
#define FW_EDITOR_RECT   1
#define FW_EDITOR_FILL   2

FW_API FwBool  FW_CALL fw_editor_open(FwGrid grid, const char *path);   /* path "" = no se guarda */
FW_API void    FW_CALL fw_editor_close(void);
FW_API FwBool  FW_CALL fw_editor_active(void);
FW_API void    FW_CALL fw_editor_add_brush(int32_t value, const char *name);
FW_API void    FW_CALL fw_editor_clear_brushes(void);
FW_API void    FW_CALL fw_editor_set_tilesets(FwTileset ground, FwTileset objects);

FW_API void    FW_CALL fw_editor_update(void);
FW_API void    FW_CALL fw_editor_draw(void);

FW_API void    FW_CALL fw_editor_set_tool(int32_t tool);
FW_API int32_t FW_CALL fw_editor_tool(void);
FW_API void    FW_CALL fw_editor_set_brush(int32_t index);
FW_API int32_t FW_CALL fw_editor_brush(void);
FW_API FwBool  FW_CALL fw_editor_undo(void);
FW_API FwBool  FW_CALL fw_editor_redo(void);
FW_API int32_t FW_CALL fw_editor_undo_count(void);
FW_API FwBool  FW_CALL fw_editor_save(void);
FW_API FwBool  FW_CALL fw_editor_changed(void);       /* cambios sin guardar */
FW_API int32_t FW_CALL fw_editor_hover_col(void);     /* casilla bajo el mouse (-1 afuera) */
FW_API int32_t FW_CALL fw_editor_hover_row(void);

FW_EXTERN_C_END
#endif /* FW_EDITOR_H */
