/*
 * fw_data.h - Datos estructurados (JSON): partidas guardadas y contenido del juego.
 *
 * Se lee y escribe con "caminos" de texto; lo que no existe se crea solo:
 *
 *   FwData p = fw_data_create();
 *   fw_data_set_text(p, "jugador.nombre", "Ana");
 *   fw_data_set_number(p, "jugador.x", 120);
 *   fw_data_set_number(p, "monedas[]", 3);            // [] = agregar al final
 *   fw_data_save(p, "partida.json");
 *
 *   FwData d = fw_data_load("partida.json");
 *   float x = fw_data_get_number(d, "jugador.x", 0);  // 0 si no esta
 *   for (int i = 0; i < fw_data_count(d, "monedas"); i++) ...  // "monedas[2]"
 *   fw_data_get_number(d, "cuadros[3].duracion", 0);  // en un objeto, [3] = la clave numero 3
 *                                                     // (sirve si la clave tiene puntos)
 *
 * Contenido del juego (unidades, objetos, niveles) en archivos .json que se
 * pueden editar a mano o con cualquier herramienta, sin recompilar.
 */
#ifndef FW_DATA_H
#define FW_DATA_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

#define FW_DATA_NONE   0   /* el camino no existe */
#define FW_DATA_NULL   1
#define FW_DATA_BOOL   2
#define FW_DATA_NUMBER 3
#define FW_DATA_TEXT   4
#define FW_DATA_LIST   5
#define FW_DATA_OBJECT 6

FW_API FwData      FW_CALL fw_data_create(void);
FW_API FwData      FW_CALL fw_data_load(const char *path);       /* 0 si falla (fw_last_error dice la linea) */
FW_API FwData      FW_CALL fw_data_parse(const char *json_text);
FW_API FwBool      FW_CALL fw_data_save(FwData data, const char *path);
FW_API const char *FW_CALL fw_data_to_text(FwData data);        /* JSON con sangria */
FW_API void        FW_CALL fw_data_free(FwData data);

FW_API void   FW_CALL fw_data_set_number(FwData data, const char *path, double value);
FW_API void   FW_CALL fw_data_set_text(FwData data, const char *path, const char *value);
FW_API void   FW_CALL fw_data_set_bool(FwData data, const char *path, FwBool value);
FW_API void   FW_CALL fw_data_set_list(FwData data, const char *path);     /* lista vacia (reemplaza) */
FW_API void   FW_CALL fw_data_set_object(FwData data, const char *path);   /* objeto vacio (reemplaza) */
FW_API void   FW_CALL fw_data_remove(FwData data, const char *path);
/* Copia lo de from_path (de otro FwData o del mismo) a to_path; "" = todo */
FW_API FwBool FW_CALL fw_data_copy(FwData to, const char *to_path, FwData from, const char *from_path);

FW_API double      FW_CALL fw_data_get_number(FwData data, const char *path, double default_value);
FW_API const char *FW_CALL fw_data_get_text(FwData data, const char *path, const char *default_value);
FW_API FwBool      FW_CALL fw_data_get_bool(FwData data, const char *path, FwBool default_value);
FW_API FwBool      FW_CALL fw_data_has(FwData data, const char *path);
FW_API int32_t     FW_CALL fw_data_type(FwData data, const char *path);
FW_API int32_t     FW_CALL fw_data_count(FwData data, const char *path);     /* elementos de lista o claves de objeto */
FW_API const char *FW_CALL fw_data_key(FwData data, const char *path, int32_t index);   /* nombre de la clave i */

FW_EXTERN_C_END
#endif /* FW_DATA_H */
