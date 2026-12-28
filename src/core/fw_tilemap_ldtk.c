/* fw_tilemap_ldtk.c - Niveles de LDtk como FwTilemap (fw_tilemap.h).
 * Lee el JSON con FwData y arma el mismo Map que el lector de Tiled. LDtk
 * guarda las capas de arriba hacia abajo: aca se recorren al reves. Un
 * auto-layer puede apilar varios tiles en la misma casilla: los que no
 * entran van a capas "<nombre>_2", "_3"... que se dibujan encima. */
#include "fw_tilemap_map.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_STACK 8

typedef struct { int32_t uid; uint32_t firstgid; int32_t index; } TsRef;

typedef struct {
    FwData  d;
    char    root[96];               /* donde esta el nivel: "levels[3]" o "" (archivo aparte) */
    char    dir[512];
    const char *path;
    TsRef   ref[MAX_TILESETS];
    int32_t nref;
    uint32_t next_gid;
} Ctx;

static void dir_of(const char *path, char *out, size_t size)
{
    snprintf(out, size, "%s", path);
    char *a = strrchr(out, '/'), *b = strrchr(out, '\\');
    char *s = a > b ? a : b;
    if (s) s[1] = '\0'; else out[0] = '\0';
}

static double num(FwData d, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
static double num(FwData d, const char *fmt, ...)
{
    char p[256];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(p, sizeof p, fmt, ap);
    va_end(ap);
    return fw_data_get_number(d, p, 0);
}

/* Un valor de LDtk como texto: numero, texto, si/no, lista "a,b", punto "cx,cy" */
static void value_text(FwData d, const char *path, char *out, size_t size)
{
    char p[300];
    out[0] = '\0';
    switch (fw_data_type(d, path)) {
    case FW_DATA_NUMBER: snprintf(out, size, "%g", fw_data_get_number(d, path, 0)); break;
    case FW_DATA_TEXT:   snprintf(out, size, "%s", fw_data_get_text(d, path, "")); break;
    case FW_DATA_BOOL:   snprintf(out, size, "%s", fw_data_get_bool(d, path, FW_FALSE) ? "true" : "false"); break;
    case FW_DATA_LIST: {
        size_t n = 0;
        for (int32_t i = 0; i < fw_data_count(d, path) && n + 1 < size; i++) {
            char item[96];
            snprintf(p, sizeof p, "%s[%d]", path, (int)i);
            value_text(d, p, item, sizeof item);
            n += (size_t)snprintf(out + n, size - n, "%s%s", i ? "," : "", item);
        }
        break;
    }
    case FW_DATA_OBJECT:
        snprintf(p, sizeof p, "%s.cx", path);
        if (fw_data_has(d, p)) {
            char q[300];
            snprintf(q, sizeof q, "%s.cy", path);
            snprintf(out, size, "%g,%g", fw_data_get_number(d, p, 0), fw_data_get_number(d, q, 0));
        }
        break;
    default: break;
    }
}

static void fields_to_props(Ctx *x, Map *m, const char *list, int32_t kind, int32_t owner)
{
    char p[300], name[64], value[192];
    for (int32_t i = 0; i < fw_data_count(x->d, list); i++) {
        snprintf(p, sizeof p, "%s[%d].__identifier", list, (int)i);
        snprintf(name, sizeof name, "%s", fw_data_get_text(x->d, p, ""));
        snprintf(p, sizeof p, "%s[%d].__value", list, (int)i);
        value_text(x->d, p, value, sizeof value);
        if (name[0]) fw__tilemap_set_prop(m, kind, owner, name, value);
    }
}

/* El tileset de LDtk con ese uid, cargado una vez; devuelve su firstgid */
static uint32_t tileset_gid(Ctx *x, Map *m, int32_t uid)
{
    for (int32_t i = 0; i < x->nref; i++) if (x->ref[i].uid == uid) return x->ref[i].firstgid;
    if (m->nts == MAX_TILESETS || x->nref == MAX_TILESETS) return 0;
    char p[200];
    int32_t n = fw_data_count(x->d, "defs.tilesets");
    for (int32_t i = 0; i < n; i++) {
        if ((int32_t)num(x->d, "defs.tilesets[%d].uid", (int)i) != uid) continue;
        snprintf(p, sizeof p, "defs.tilesets[%d].relPath", (int)i);
        const char *rel = fw_data_get_text(x->d, p, "");
        if (!rel[0]) return 0;                              /* iconos internos de LDtk */
        char full[800];
        snprintf(full, sizeof full, "%s%s", x->dir, rel);
        Tileset *ts = &m->ts[m->nts];
        memset(ts, 0, sizeof *ts);
        ts->tex = fw_texture_load(full);
        if (!ts->tex) { fw__set_error("ldtk %s: no se pudo cargar '%s'", x->path, full); return 0; }
        int32_t grid = (int32_t)num(x->d, "defs.tilesets[%d].tileGridSize", (int)i);
        ts->tw = ts->th = grid > 0 ? grid : 16;
        ts->spacing = (int32_t)num(x->d, "defs.tilesets[%d].spacing", (int)i);
        ts->margin = (int32_t)num(x->d, "defs.tilesets[%d].padding", (int)i);
        ts->columns = (fw_texture_width(ts->tex) - 2 * ts->margin + ts->spacing) / (ts->tw + ts->spacing);
        int32_t rows = (fw_texture_height(ts->tex) - 2 * ts->margin + ts->spacing) / (ts->th + ts->spacing);
        ts->firstgid = x->next_gid;
        x->next_gid += (uint32_t)(ts->columns * rows) + 1;
        x->ref[x->nref++] = (TsRef){ uid, ts->firstgid, m->nts };
        m->nts++;
        return ts->firstgid;
    }
    return 0;
}

static Layer *new_layer(Map *m, const char *name, bool data_only, float opacity)
{
    Layer *l = realloc(m->layers, (size_t)(m->nlayers + 1) * sizeof *l);
    if (!l) return NULL;
    m->layers = l;
    Layer *cur = &m->layers[m->nlayers++];
    memset(cur, 0, sizeof *cur);
    snprintf(cur->name, sizeof cur->name, "%s", name);
    cur->visible = true;
    cur->data_only = data_only;
    cur->opacity = opacity;
    cur->gids = calloc((size_t)m->cols * (size_t)m->rows, sizeof *cur->gids);
    if (!cur->gids) { m->nlayers--; return NULL; }
    return cur;
}

/* Tiles de una capa (gridTiles o autoLayerTiles), apilando los que caen juntos */
static bool tiles_layer(Ctx *x, Map *m, const char *lp, const char *list, const char *name, float opacity)
{
    char p[300];
    snprintf(p, sizeof p, "%s.%s", lp, list);
    int32_t n = fw_data_count(x->d, p);
    if (!n) return true;
    snprintf(p, sizeof p, "%s.__tilesetDefUid", lp);
    uint32_t first = tileset_gid(x, m, (int32_t)fw_data_get_number(x->d, p, -1));
    if (!first) return fw_last_error()[0] == '\0';
    int32_t base = m->nlayers, used = 0;
    for (int32_t i = 0; i < n; i++) {
        int32_t px = (int32_t)num(x->d, "%s.%s[%d].px[0]", lp, list, (int)i);
        int32_t py = (int32_t)num(x->d, "%s.%s[%d].px[1]", lp, list, (int)i);
        int32_t t = (int32_t)num(x->d, "%s.%s[%d].t", lp, list, (int)i);
        int32_t f = (int32_t)num(x->d, "%s.%s[%d].f", lp, list, (int)i);
        int32_t c = px / m->tw, r = py / m->th;
        if (c < 0 || r < 0 || c >= m->cols || r >= m->rows || t < 0) continue;
        uint32_t gid = (first + (uint32_t)t) | ((f & 1) ? FLIP_H : 0) | ((f & 2) ? FLIP_V : 0);
        int32_t k = 0;
        while (k < used && m->layers[base + k].gids[r * m->cols + c]) k++;
        if (k == MAX_STACK) continue;
        if (k == used) {                                   /* hace falta otra capa encima */
            char lname[64];
            if (k == 0) snprintf(lname, sizeof lname, "%s", name);
            else snprintf(lname, sizeof lname, "%.50s_%d", name, (int)(k + 1));
            if (!new_layer(m, lname, false, opacity)) { fw__set_error("ldtk: sin memoria"); return false; }
            used++;
        }
        m->layers[base + k].gids[r * m->cols + c] = gid;
    }
    return true;
}

static void entities(Ctx *x, Map *m, const char *lp)
{
    char p[300];
    snprintf(p, sizeof p, "%s.entityInstances", lp);
    int32_t n = fw_data_count(x->d, p);
    for (int32_t i = 0; i < n; i++) {
        Object *o = realloc(m->objects, (size_t)(m->nobjects + 1) * sizeof *o);
        if (!o) return;
        m->objects = o;
        Object *ob = &m->objects[m->nobjects++];
        memset(ob, 0, sizeof *ob);
        snprintf(p, sizeof p, "%s.entityInstances[%d].__identifier", lp, (int)i);
        snprintf(ob->name, sizeof ob->name, "%s", fw_data_get_text(x->d, p, ""));
        snprintf(ob->type, sizeof ob->type, "%s", ob->name);
        ob->w = (float)num(x->d, "%s.entityInstances[%d].width", lp, (int)i);
        ob->h = (float)num(x->d, "%s.entityInstances[%d].height", lp, (int)i);
        float px = (float)num(x->d, "%s.entityInstances[%d].px[0]", lp, (int)i);
        float py = (float)num(x->d, "%s.entityInstances[%d].px[1]", lp, (int)i);
        float ax = (float)num(x->d, "%s.entityInstances[%d].__pivot[0]", lp, (int)i);
        float ay = (float)num(x->d, "%s.entityInstances[%d].__pivot[1]", lp, (int)i);
        ob->x = px - ax * ob->w;                           /* LDtk da el pivote; Tiled, la esquina */
        ob->y = py - ay * ob->h;
        snprintf(p, sizeof p, "%s.entityInstances[%d].fieldInstances", lp, (int)i);
        fields_to_props(x, m, p, OWN_OBJECT, m->nobjects - 1);
        snprintf(p, sizeof p, "%s.entityInstances[%d].iid", lp, (int)i);
        if (fw_data_has(x->d, p)) fw__tilemap_set_prop(m, OWN_OBJECT, m->nobjects - 1, "iid", fw_data_get_text(x->d, p, ""));
    }
}

static bool layers(Ctx *x, Map *m)
{
    char lp[340], p[300], name[64], type[32];
    snprintf(p, sizeof p, "%s%slayerInstances", x->root, x->root[0] ? "." : "");
    int32_t n = fw_data_count(x->d, p);
    for (int32_t i = n - 1; i >= 0; i--) {                 /* LDtk: la primera es la de arriba */
        snprintf(lp, sizeof lp, "%s[%d]", p, (int)i);
        char q[400];
        snprintf(q, sizeof q, "%s.__identifier", lp);
        snprintf(name, sizeof name, "%s", fw_data_get_text(x->d, q, "capa"));
        snprintf(q, sizeof q, "%s.__type", lp);
        snprintf(type, sizeof type, "%s", fw_data_get_text(x->d, q, ""));
        snprintf(q, sizeof q, "%s.__opacity", lp);
        float opacity = (float)fw_data_get_number(x->d, q, 1);
        snprintf(q, sizeof q, "%s.visible", lp);
        bool visible = fw_data_get_bool(x->d, q, FW_TRUE) != 0;
        int32_t first_layer = m->nlayers;
        if (!strcmp(type, "Entities")) { entities(x, m, lp); continue; }
        if (!strcmp(type, "IntGrid")) {
            char tname[64];
            snprintf(tname, sizeof tname, "%.56s_tiles", name);
            if (!tiles_layer(x, m, lp, "autoLayerTiles", tname, opacity)) return false;
            Layer *l = new_layer(m, name, true, 1);
            if (!l) { fw__set_error("ldtk: sin memoria"); return false; }
            snprintf(q, sizeof q, "%s.intGridCsv", lp);
            int32_t cells = fw_data_count(x->d, q);
            for (int32_t k = 0; k < cells && k < m->cols * m->rows; k++)
                l->gids[k] = (uint32_t)num(x->d, "%s.intGridCsv[%d]", lp, (int)k);
        } else if (!strcmp(type, "Tiles")) {
            if (!tiles_layer(x, m, lp, "gridTiles", name, opacity)) return false;
        } else if (!strcmp(type, "AutoLayer")) {
            if (!tiles_layer(x, m, lp, "autoLayerTiles", name, opacity)) return false;
        }
        for (int32_t k = first_layer; k < m->nlayers; k++)
            if (!visible && !m->layers[k].data_only) m->layers[k].visible = false;
    }
    return true;
}

static int32_t find_level(FwData d, const char *level)
{
    int32_t n = fw_data_count(d, "levels");
    if (!level || !*level) return n > 0 ? 0 : -1;
    char p[64];
    for (int32_t i = 0; i < n; i++) {
        snprintf(p, sizeof p, "levels[%d].identifier", (int)i);
        if (!strcmp(fw_data_get_text(d, p, ""), level)) return i;
    }
    return -1;
}

FW_API FwTilemap FW_CALL fw_tilemap_load_ldtk(const char *path, const char *level)
{
    FW_CHECK_INIT(FW_NONE);
    if (!path || !*path) { fw__set_error("fw_tilemap_load_ldtk: ruta vacia"); return FW_NONE; }
    Ctx x;
    memset(&x, 0, sizeof x);
    x.path = path;
    x.next_gid = 1;
    dir_of(path, x.dir, sizeof x.dir);
    x.d = fw_data_load(path);
    if (!x.d) { fw__set_error("fw_tilemap_load_ldtk: no se pudo leer '%s'", path); return FW_NONE; }
    int32_t li = find_level(x.d, level);
    if (li < 0) {
        fw__set_error("fw_tilemap_load_ldtk: '%s' no tiene el nivel '%s'", path, level ? level : "");
        fw_data_free(x.d);
        return FW_NONE;
    }
    Map *m = calloc(1, sizeof *m);
    if (!m) { fw_data_free(x.d); fw__set_error("fw_tilemap_load_ldtk: sin memoria"); return FW_NONE; }
    char lv[64], p[200];
    snprintf(lv, sizeof lv, "levels[%d]", (int)li);
    snprintf(p, sizeof p, "%s.layerInstances[0].__gridSize", lv);
    int32_t grid = (int32_t)fw_data_get_number(x.d, p, 16);
    m->tw = m->th = grid > 0 ? grid : 16;
    m->cols = (int32_t)num(x.d, "%s.pxWid", lv) / m->tw;
    m->rows = (int32_t)num(x.d, "%s.pxHei", lv) / m->th;
    snprintf(p, sizeof p, "%s.identifier", lv);
    fw__tilemap_set_prop(m, OWN_MAP, 0, "identifier", fw_data_get_text(x.d, p, ""));
    char v[64];
    snprintf(v, sizeof v, "%g", num(x.d, "%s.worldX", lv));
    fw__tilemap_set_prop(m, OWN_MAP, 0, "worldX", v);
    snprintf(v, sizeof v, "%g", num(x.d, "%s.worldY", lv));
    fw__tilemap_set_prop(m, OWN_MAP, 0, "worldY", v);
    snprintf(p, sizeof p, "%s.__bgColor", lv);
    fw__tilemap_set_prop(m, OWN_MAP, 0, "bgColor", fw_data_get_text(x.d, p, ""));
    snprintf(p, sizeof p, "%s.fieldInstances", lv);
    fields_to_props(&x, m, p, OWN_MAP, 0);

    /* "Guardar niveles aparte": las capas estan en otro archivo */
    snprintf(p, sizeof p, "%s.externalRelPath", lv);
    const char *ext = fw_data_get_text(x.d, p, "");
    FwData project = x.d;
    if (ext[0]) {
        char full[800];
        snprintf(full, sizeof full, "%s%s", x.dir, ext);
        FwData level_data = fw_data_load(full);
        if (!level_data) {
            fw__set_error("fw_tilemap_load_ldtk: no se pudo leer '%s'", full);
            fw__tilemap_destroy(m);
            fw_data_free(project);
            return FW_NONE;
        }
        snprintf(p, sizeof p, "layerInstances[0].__gridSize");
        grid = (int32_t)fw_data_get_number(level_data, p, (double)m->tw);
        m->tw = m->th = grid;
        m->cols = (int32_t)fw_data_get_number(level_data, "pxWid", 0) / m->tw;
        m->rows = (int32_t)fw_data_get_number(level_data, "pxHei", 0) / m->th;
        fw_data_copy(project, "__nivel", level_data, "");          /* mismo FwData: los tilesets estan aca */
        fw_data_free(level_data);
        snprintf(x.root, sizeof x.root, "__nivel");
    } else {
        snprintf(x.root, sizeof x.root, "%s", lv);
    }
    if (m->cols <= 0 || m->rows <= 0) {
        fw__set_error("fw_tilemap_load_ldtk: el nivel no tiene tamano");
        fw__tilemap_destroy(m);
        fw_data_free(project);
        return FW_NONE;
    }
    fw_clear_error();
    bool ok = layers(&x, m);
    fw_data_free(project);
    if (!ok) { fw__tilemap_destroy(m); return FW_NONE; }
    return fw__tilemap_add(m);
}
