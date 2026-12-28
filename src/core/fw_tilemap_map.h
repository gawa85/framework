/* fw_tilemap_map.h - (interno) Un mapa de tiles cargado, sea de Tiled
 * (fw_tilemap.c) o de LDtk (fw_tilemap_ldtk.c). Los dos lectores arman el
 * mismo Map; dibujo, capas, objetos y propiedades son uno solo. */
#ifndef FW_TILEMAP_MAP_H
#define FW_TILEMAP_MAP_H
#include "fw_internal.h"

#define MAX_TILESETS 16
#define FLIP_H   0x80000000u
#define FLIP_V   0x40000000u
#define FLIP_D   0x20000000u
#define GID_MASK 0x1FFFFFFFu

typedef struct { uint32_t firstgid; int32_t tw, th, columns, spacing, margin; FwTexture tex; } Tileset;
typedef struct {
    char      name[64];
    uint32_t *gids;
    bool      visible;
    bool      data_only;     /* LDtk IntGrid: valores, no tiles (no se dibuja) */
    float     opacity;       /* 0..1 */
} Layer;
typedef struct { char name[64], type[64]; float x, y, w, h; } Object;

/* Propiedades propias: de quien son (mapa, capa, objeto o tile) */
enum { OWN_NONE = -1, OWN_MAP, OWN_LAYER, OWN_OBJECT, OWN_TILE };
typedef struct { int32_t kind, owner; char name[48], value[192]; } Prop;

#define MAX_FRAMES 32
typedef struct { uint32_t gid; int32_t n, total; uint32_t frame[MAX_FRAMES]; int32_t ms[MAX_FRAMES]; } Anim;

typedef struct Map {
    int32_t cols, rows, tw, th;
    bool    iso;                     /* orientation="isometric" */
    Tileset ts[MAX_TILESETS];
    int32_t nts;
    Layer  *layers;  int32_t nlayers;
    Object *objects; int32_t nobjects;
    Prop   *props;   int32_t nprops;
    Anim   *anims;   int32_t nanims;
    uint8_t *shapes; uint32_t nshapes;   /* forma por gid (0 = segun la capa) */
} Map;

void      fw__tilemap_destroy(Map *m);
FwTilemap fw__tilemap_add(Map *m);                 /* lo registra (si falla, lo destruye) */
void      fw__tilemap_set_prop(Map *m, int32_t kind, int32_t owner, const char *name, const char *value);

#endif
