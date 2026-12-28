/* fw_tilemap.c - Carga de mapas .tmx de Tiled (CSV) y dibujo con recorte. */
#include "fw_internal.h"
#include "fw_handles.h"
#include "fw_tile_shape.h"
#include "fw_tilemap_map.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static FwPool g_pool;
static double g_clock_ms;            /* reloj de las animaciones (respeta la escala de tiempo) */
static void iso_apply(const struct Map *m);

static void destroy_map(void *item)
{
    Map *m = item;
    for (int32_t i = 0; i < m->nts; i++) fw_texture_free(m->ts[i].tex);
    for (int32_t i = 0; i < m->nlayers; i++) free(m->layers[i].gids);
    free(m->layers);
    free(m->objects);
    free(m->props);
    free(m->anims);
    free(m->shapes);
    free(m);
}

void fw__tilemap_destroy(Map *m) { destroy_map(m); }

FwTilemap fw__tilemap_add(Map *m)
{
    FwTilemap h = fw__pool_add(&g_pool, m);
    if (!h) { destroy_map(m); fw__set_error("tilemap: sin memoria"); return FW_NONE; }
    if (m->iso) iso_apply(m);
    return h;
}

void fw__tilemap_set_prop(Map *m, int32_t kind, int32_t owner, const char *name, const char *value)
{
    Prop *np = realloc(m->props, (size_t)(m->nprops + 1) * sizeof *np);
    if (!np) return;
    m->props = np;
    Prop *pr = &m->props[m->nprops++];
    memset(pr, 0, sizeof *pr);
    pr->kind = kind; pr->owner = owner;
    snprintf(pr->name, sizeof pr->name, "%s", name ? name : "");
    snprintf(pr->value, sizeof pr->value, "%s", value ? value : "");
}

static bool tm_init(void) { fw__pool_init(&g_pool); g_clock_ms = 0; return true; }
static void tm_begin_frame(void) { g_clock_ms += (double)fw_delta() * 1000.0; }
static void tm_shutdown(void) { fw__pool_clear(&g_pool, destroy_map); }

static void tm_debug_text(char *out, size_t size) { snprintf(out, size, "mapas de Tiled: %u", (unsigned)fw__pool_live_count(&g_pool)); }

const FwSubsystem fw__tilemap_subsystem = {
    .name = "tilemap",
    .init = tm_init,
    .shutdown = tm_shutdown,
    .begin_frame = tm_begin_frame,
    .debug_text = tm_debug_text,
};

/* ==== Mini lector XML (lo justo para TMX/TSX) ============================== */
typedef struct { const char *name, *attrs, *end; size_t name_len; bool closing, self_closing; } Tag;

/* Siguiente etiqueta desde *p; salta comentarios y <? ?>. false al final. */
static bool next_tag(const char **p, Tag *t)
{
    for (;;) {
        const char *s = strchr(*p, '<');
        if (!s) return false;
        if (!strncmp(s, "<!--", 4)) { const char *e = strstr(s, "-->"); if (!e) return false; *p = e + 3; continue; }
        if (s[1] == '?' || s[1] == '!') { const char *e = strchr(s, '>'); if (!e) return false; *p = e + 1; continue; }
        const char *e = strchr(s, '>');
        if (!e) return false;
        t->closing = s[1] == '/';
        t->name = s + 1 + t->closing;
        t->name_len = strcspn(t->name, " \t\r\n/>");
        t->attrs = t->name + t->name_len;
        t->end = e;
        t->self_closing = e[-1] == '/';
        *p = e + 1;
        return true;
    }
}

static bool tag_is(const Tag *t, const char *name) { return strlen(name) == t->name_len && !strncmp(t->name, name, t->name_len); }

/* Valor de un atributo (sin decodificar entidades salvo &amp;). */
static bool attr(const Tag *t, const char *name, char *out, size_t size)
{
    size_t n = strlen(name);
    for (const char *p = t->attrs; p + n < t->end; p++) {
        if (strncmp(p, name, n)) continue;           /* busqueda acotada a la etiqueta */
        if ((p[-1] == ' ' || p[-1] == '\t' || p[-1] == '\n' || p[-1] == '\r') && p[n] == '=' && (p[n + 1] == '"' || p[n + 1] == '\'')) {
            char q = p[n + 1];
            const char *v = p + n + 2, *e = strchr(v, q);
            if (!e || e > t->end) return false;
            size_t k = 0;
            for (const char *c = v; c < e && k + 1 < size; c++) {
                if (!strncmp(c, "&amp;", 5)) { out[k++] = '&'; c += 4; }
                else out[k++] = *c;
            }
            out[k] = '\0';
            return true;
        }
    }
    return false;
}

static int32_t attr_int(const Tag *t, const char *name, int32_t def)
{
    char b[32];
    return attr(t, name, b, sizeof b) ? (int32_t)strtol(b, NULL, 10) : def;
}

static float attr_float(const Tag *t, const char *name, float def)
{
    char b[32];
    return attr(t, name, b, sizeof b) ? strtof(b, NULL) : def;
}

static char *read_text(const char *path)
{
    size_t size = 0;
    void *data = fw__file_load(path, &size);
    if (!data) return NULL;
    char *s = malloc(size + 1);
    if (s) {                     /* XML 1.0 (2.11): CRLF y CR sueltos se leen como LF */
        const char *in = data;
        size_t n = 0;
        for (size_t i = 0; i < size; i++) {
            if (in[i] == '\r') { s[n++] = '\n'; if (i + 1 < size && in[i + 1] == '\n') i++; }
            else s[n++] = in[i];
        }
        s[n] = '\0';
    }
    fw__file_free(data);
    return s;
}

static void dir_of(const char *path, char *out, size_t size)   /* out >= 512 */
{
    snprintf(out, size, "%s", path);
    char *a = strrchr(out, '/'), *b = strrchr(out, '\\');
    char *s = a > b ? a : b;
    if (s) s[1] = '\0'; else out[0] = '\0';
}

static bool set_shape(Map *m, uint32_t gid, int32_t shape)
{
    if (gid == 0 || gid > 0x00FFFFFFu || !fw__tile_shape(shape)) return false;
    if (gid >= m->nshapes) {
        uint32_t n = gid + 64;
        uint8_t *s = realloc(m->shapes, n);
        if (!s) return false;
        memset(s + m->nshapes, 0, n - m->nshapes);
        m->shapes = s; m->nshapes = n;
    }
    m->shapes[gid] = (uint8_t)shape;
    return true;
}

/* <property name=".." value=".."/> (o con el texto adentro, para varios renglones) */
static void add_prop(Map *m, const char **p, const Tag *t, int32_t kind, int32_t owner)
{
    if (kind == OWN_NONE) return;
    Prop *np = realloc(m->props, (size_t)(m->nprops + 1) * sizeof *np);
    if (!np) return;
    m->props = np;
    Prop *pr = &m->props[m->nprops];
    memset(pr, 0, sizeof *pr);
    pr->kind = kind; pr->owner = owner;
    if (!attr(t, "name", pr->name, sizeof pr->name)) return;
    if (!attr(t, "value", pr->value, sizeof pr->value) && !t->self_closing) {
        const char *e = strchr(*p, '<');
        size_t n = e ? (size_t)(e - *p) : 0;
        if (n >= sizeof pr->value) n = sizeof pr->value - 1;
        memcpy(pr->value, *p, n);
        pr->value[n] = '\0';
    }
    m->nprops++;
    if (kind == OWN_TILE && (!strcmp(pr->name, "shape") || !strcmp(pr->name, "forma"))) {
        int32_t s = fw__tile_shape_parse(pr->value);
        if (s < 0) {
            char msg[256];
            snprintf(msg, sizeof msg, "tilemap: forma de tile desconocida '%s' (gid %d)", pr->value, (int)owner);
            fw_log(FW_LOG_WARN, msg);
        }
        else set_shape(m, (uint32_t)owner, s);
    }
}

static const char *find_prop(const Map *m, int32_t kind, int32_t owner, const char *name)
{
    if (!name) return "";
    for (int32_t i = 0; i < m->nprops; i++)
        if (m->props[i].kind == kind && m->props[i].owner == owner && !strcmp(m->props[i].name, name)) return m->props[i].value;
    return "";
}

static void add_frame(Map *m, uint32_t gid, uint32_t frame_gid, int32_t ms)
{
    Anim *a = NULL;
    for (int32_t i = 0; i < m->nanims; i++) if (m->anims[i].gid == gid) a = &m->anims[i];
    if (!a) {
        Anim *na = realloc(m->anims, (size_t)(m->nanims + 1) * sizeof *na);
        if (!na) return;
        m->anims = na;
        a = &m->anims[m->nanims++];
        memset(a, 0, sizeof *a);
        a->gid = gid;
    }
    if (a->n == MAX_FRAMES) return;
    if (ms < 1) ms = 1;
    a->frame[a->n] = frame_gid; a->ms[a->n] = ms;
    a->n++; a->total += ms;
}

/* gid animado -> el cuadro que toca ahora */
static uint32_t anim_frame(const Map *m, uint32_t gid)
{
    for (int32_t i = 0; i < m->nanims; i++) {
        const Anim *a = &m->anims[i];
        if (a->gid != gid || a->total <= 0) continue;
        int32_t t = (int32_t)fmod(g_clock_ms, (double)a->total);
        for (int32_t k = 0; k < a->n; k++) { if (t < a->ms[k]) return a->frame[k]; t -= a->ms[k]; }
        return a->frame[a->n - 1];
    }
    return gid;
}

/* Lee los atributos de <tileset>, su <image> y sus <tile> (propiedades,
 * animaciones) desde *p (tsx o embebido), hasta </tileset>. */
static bool parse_tileset(Map *m, const char **p, const Tag *ts_tag, const char *dir, Tileset *ts, const char *file)
{
    ts->tw = attr_int(ts_tag, "tilewidth", 0);
    ts->th = attr_int(ts_tag, "tileheight", 0);
    ts->columns = attr_int(ts_tag, "columns", 0);
    ts->spacing = attr_int(ts_tag, "spacing", 0);
    ts->margin = attr_int(ts_tag, "margin", 0);
    Tag t;
    int32_t tile = -1;                                  /* <tile id> abierto */
    while (next_tag(p, &t)) {
        if (tag_is(&t, "tileset") && t.closing) break;
        if (tag_is(&t, "tile")) { tile = t.closing || t.self_closing ? -1 : attr_int(&t, "id", -1); continue; }
        if (t.closing) continue;
        if (tag_is(&t, "image") && tile < 0 && !ts->tex) {
            char src[256], full[800];
            if (!attr(&t, "source", src, sizeof src)) break;
            snprintf(full, sizeof full, "%s%s", dir, src);
            ts->tex = fw_texture_load(full);
            if (!ts->tex) { fw__set_error("tilemap %s: no se pudo cargar la imagen '%s'", file, full); return false; }
            if (ts->columns <= 0 && ts->tw > 0)
                ts->columns = (fw_texture_width(ts->tex) - 2 * ts->margin + ts->spacing) / (ts->tw + ts->spacing);
        } else if (tag_is(&t, "property") && tile >= 0) {
            add_prop(m, p, &t, OWN_TILE, (int32_t)ts->firstgid + tile);
        } else if (tag_is(&t, "frame") && tile >= 0) {
            add_frame(m, ts->firstgid + (uint32_t)tile, ts->firstgid + (uint32_t)attr_int(&t, "tileid", 0), attr_int(&t, "duration", 100));
        }
    }
    if (ts->tex) return true;
    fw__set_error("tilemap %s: tileset sin imagen (se necesita un tileset de UNA imagen)", file);
    return false;
}

static bool parse_csv(const char **p, uint32_t *gids, int32_t count, const char *file)
{
    const char *s = *p;
    for (int32_t i = 0; i < count; i++) {
        while (*s && (*s == ',' || *s == ' ' || *s == '\n' || *s == '\r' || *s == '\t')) s++;
        if (*s < '0' || *s > '9') { fw__set_error("tilemap %s: datos CSV incompletos", file); return false; }
        gids[i] = (uint32_t)strtoul(s, (char **)&s, 10);
    }
    *p = s;
    return true;
}

static bool load_into(Map *m, const char *path, char *xml)
{
    char dir[512], buf[256];   /* rutas: dir (512) + nombre (256) */
    dir_of(path, dir, sizeof dir);
    const char *p = xml;
    Tag t;
    bool in_objects = false;
    Layer *cur = NULL;
    int32_t own = OWN_NONE, owner = 0;                   /* de quien son las <property> */

    while (next_tag(&p, &t)) {
        if (t.closing) {
            if (tag_is(&t, "objectgroup")) in_objects = false;
            if (tag_is(&t, "layer")) cur = NULL;
            if (tag_is(&t, "layer") || tag_is(&t, "object") || tag_is(&t, "objectgroup")) own = OWN_NONE;
            continue;
        }
        if (tag_is(&t, "property")) { add_prop(m, &p, &t, own, owner); continue; }
        if (tag_is(&t, "map")) {
            own = OWN_MAP; owner = 0;
            if (attr(&t, "orientation", buf, sizeof buf) && strcmp(buf, "orthogonal")) {
                if (!strcmp(buf, "isometric")) m->iso = true;
                else { fw__set_error("tilemap %s: solo mapas ortogonales o isometricos (este es '%s')", path, buf); return false; }
            }
            if (attr_int(&t, "infinite", 0)) { fw__set_error("tilemap %s: los mapas infinitos no estan soportados", path); return false; }
            m->cols = attr_int(&t, "width", 0); m->rows = attr_int(&t, "height", 0);
            m->tw = attr_int(&t, "tilewidth", 0); m->th = attr_int(&t, "tileheight", 0);
            if (m->cols <= 0 || m->rows <= 0 || m->tw <= 0 || m->th <= 0) { fw__set_error("tilemap %s: tamano invalido", path); return false; }
        } else if (tag_is(&t, "tileset")) {
            if (m->nts == MAX_TILESETS) { fw__set_error("tilemap %s: demasiados tilesets", path); return false; }
            Tileset *ts = &m->ts[m->nts];
            memset(ts, 0, sizeof *ts);
            ts->firstgid = (uint32_t)attr_int(&t, "firstgid", 1);
            if (attr(&t, "source", buf, sizeof buf)) {             /* externo .tsx */
                char full[800], tdir[800];
                snprintf(full, sizeof full, "%s%s", dir, buf);
                char *tsx = read_text(full);
                if (!tsx) { fw__set_error("tilemap %s: no se pudo leer '%s'", path, full); return false; }
                dir_of(full, tdir, sizeof tdir);
                const char *q = tsx;
                Tag tt;
                bool ok = false;
                while (next_tag(&q, &tt)) if (tag_is(&tt, "tileset") && !tt.closing) { ok = parse_tileset(m, &q, &tt, tdir, ts, full); break; }
                free(tsx);
                if (!ok) { if (!fw_last_error()[0]) fw__set_error("tilemap %s: tileset invalido", full); return false; }
            } else if (!t.self_closing) {
                if (!parse_tileset(m, &p, &t, dir, ts, path)) return false;
            }
            m->nts++;
            own = OWN_NONE;
        } else if (tag_is(&t, "layer")) {
            Layer *l = realloc(m->layers, (size_t)(m->nlayers + 1) * sizeof *l);
            if (!l) { fw__set_error("tilemap: sin memoria"); return false; }
            m->layers = l;
            cur = &m->layers[m->nlayers++];
            memset(cur, 0, sizeof *cur);
            attr(&t, "name", cur->name, sizeof cur->name);
            cur->visible = attr_int(&t, "visible", 1) != 0;
            cur->opacity = attr_float(&t, "opacity", 1);
            own = OWN_LAYER; owner = m->nlayers - 1;
            cur->gids = calloc((size_t)m->cols * (size_t)m->rows, sizeof *cur->gids);
            if (!cur->gids) { fw__set_error("tilemap: sin memoria"); return false; }
        } else if (tag_is(&t, "data") && cur) {
            if (!attr(&t, "encoding", buf, sizeof buf) || strcmp(buf, "csv")) {
                fw__set_error("tilemap %s: la capa '%s' no esta en CSV (en Tiled: Mapa > Propiedades > Formato de capa: CSV)", path, cur->name);
                return false;
            }
            if (attr(&t, "compression", buf, sizeof buf)) { fw__set_error("tilemap %s: capas comprimidas no soportadas", path); return false; }
            if (!parse_csv(&p, cur->gids, m->cols * m->rows, path)) return false;
        } else if (tag_is(&t, "objectgroup")) {
            in_objects = !t.self_closing;
            own = OWN_NONE;
        } else if (tag_is(&t, "object") && in_objects) {
            Object *o = realloc(m->objects, (size_t)(m->nobjects + 1) * sizeof *o);
            if (!o) { fw__set_error("tilemap: sin memoria"); return false; }
            m->objects = o;
            Object *ob = &m->objects[m->nobjects++];
            memset(ob, 0, sizeof *ob);
            attr(&t, "name", ob->name, sizeof ob->name);
            if (!attr(&t, "type", ob->type, sizeof ob->type)) attr(&t, "class", ob->type, sizeof ob->type);
            ob->x = attr_float(&t, "x", 0); ob->y = attr_float(&t, "y", 0);
            ob->w = attr_float(&t, "width", 0); ob->h = attr_float(&t, "height", 0);
            if (attr_int(&t, "gid", 0)) ob->y -= ob->h;   /* objetos-tile: Tiled guarda la y de abajo */
            own = t.self_closing ? OWN_NONE : OWN_OBJECT; owner = m->nobjects - 1;
        }
    }
    if (m->cols <= 0) { fw__set_error("tilemap %s: no es un archivo .tmx", path); return false; }
    return true;
}

FW_API FwTilemap FW_CALL fw_tilemap_load(const char *path)
{
    FW_CHECK_INIT(FW_NONE);
    if (!path || !*path) { fw__set_error("fw_tilemap_load: ruta vacia"); return FW_NONE; }
    char *xml = read_text(path);
    if (!xml) { fw__set_error("fw_tilemap_load: no se pudo leer '%s'", path); return FW_NONE; }
    Map *m = calloc(1, sizeof *m);
    if (!m) { free(xml); fw__set_error("fw_tilemap_load: sin memoria"); return FW_NONE; }
    fw_clear_error();
    bool ok = load_into(m, path, xml);
    free(xml);
    if (!ok) { destroy_map(m); return FW_NONE; }
    FwTilemap h = fw__pool_add(&g_pool, m);
    if (!h) { destroy_map(m); fw__set_error("fw_tilemap_load: sin memoria"); return FW_NONE; }
    if (m->iso) iso_apply(m);       /* fw_iso_* queda alineado con el mapa */
    return h;
}

FW_API void FW_CALL fw_tilemap_free(FwTilemap h)
{
    FW_CHECK_INIT_VOID();
    Map *m = fw__pool_remove(&g_pool, h);
    if (m) destroy_map(m);
}

static Map *get(FwTilemap h, const char *fn)
{
    if (!fw__ctx.initialized) { fw__set_error("%s: fw no esta iniciado", fn); return NULL; }
    Map *m = fw__pool_get(&g_pool, h);
    if (!m) fw__set_error("%s: mapa invalido (%u)", fn, (unsigned)h);
    return m;
}

/* Para fw_physics: tile crudo (sin flags), 0 si no hay o esta fuera. */
bool fw__tilemap_dims(FwTilemap h, int32_t *cols, int32_t *rows, int32_t *tw, int32_t *th)
{
    Map *m = fw__ctx.initialized ? fw__pool_get(&g_pool, h) : NULL;
    if (!m) return false;
    *cols = m->cols; *rows = m->rows; *tw = m->tw; *th = m->th;
    return true;
}

uint32_t fw__tilemap_gid(FwTilemap h, int32_t layer, int32_t col, int32_t row)
{
    Map *m = fw__pool_get(&g_pool, h);
    if (!m || layer < 0 || layer >= m->nlayers || col < 0 || row < 0 || col >= m->cols || row >= m->rows) return 0;
    return m->layers[layer].gids[row * m->cols + col] & GID_MASK;
}

int32_t fw__tilemap_shape_at(FwTilemap h, int32_t layer, int32_t col, int32_t row, int32_t def)
{
    Map *m = fw__pool_get(&g_pool, h);
    uint32_t gid = m ? fw__tilemap_gid(h, layer, col, row) : 0;
    if (!gid) return -1;
    int32_t s = gid < m->nshapes ? m->shapes[gid] : FW_TILE_NORMAL;
    return s == FW_TILE_NORMAL ? def : s;
}

/* Isometrico: el rombo del mapa entra en un rectangulo que empieza en (0,0);
 * la casilla (0,0) tiene su vertice de arriba en (filas * ancho/2, 0). */
static void iso_apply(const Map *m)
{
    fw_iso_setup(m->tw, m->th);
    fw_iso_set_origin((float)(m->rows * m->tw) * 0.5f, 0);
}

FW_API int32_t FW_CALL fw_tilemap_width(FwTilemap h)
{
    Map *m = get(h, "fw_tilemap_width");
    return !m ? 0 : m->iso ? (m->cols + m->rows) * m->tw / 2 : m->cols * m->tw;
}

FW_API int32_t FW_CALL fw_tilemap_height(FwTilemap h)
{
    Map *m = get(h, "fw_tilemap_height");
    return !m ? 0 : m->iso ? (m->cols + m->rows) * m->th / 2 : m->rows * m->th;
}

FW_API FwBool FW_CALL fw_tilemap_is_isometric(FwTilemap h) { Map *m = get(h, "fw_tilemap_is_isometric"); return m && m->iso; }
FW_API int32_t FW_CALL fw_tilemap_cols(FwTilemap h)        { Map *m = get(h, "fw_tilemap_cols");   return m ? m->cols : 0; }
FW_API int32_t FW_CALL fw_tilemap_rows(FwTilemap h)        { Map *m = get(h, "fw_tilemap_rows");   return m ? m->rows : 0; }
FW_API int32_t FW_CALL fw_tilemap_tile_width(FwTilemap h)  { Map *m = get(h, "fw_tilemap_tile_width");  return m ? m->tw : 0; }
FW_API int32_t FW_CALL fw_tilemap_tile_height(FwTilemap h) { Map *m = get(h, "fw_tilemap_tile_height"); return m ? m->th : 0; }
FW_API int32_t FW_CALL fw_tilemap_layer_count(FwTilemap h) { Map *m = get(h, "fw_tilemap_layer_count"); return m ? m->nlayers : 0; }

FW_API int32_t FW_CALL fw_tilemap_layer_find(FwTilemap h, const char *name)
{
    Map *m = get(h, "fw_tilemap_layer_find");
    if (!m || !name) return -1;
    for (int32_t i = 0; i < m->nlayers; i++) if (!strcmp(m->layers[i].name, name)) return i;
    return -1;
}

FW_API const char *FW_CALL fw_tilemap_layer_name(FwTilemap h, int32_t layer)
{
    Map *m = get(h, "fw_tilemap_layer_name");
    return m && layer >= 0 && layer < m->nlayers ? m->layers[layer].name : "";
}

FW_API void FW_CALL fw_tilemap_layer_set_visible(FwTilemap h, int32_t layer, FwBool visible)
{
    Map *m = get(h, "fw_tilemap_layer_set_visible");
    if (m && layer >= 0 && layer < m->nlayers) m->layers[layer].visible = visible != 0;
}

FW_API int32_t FW_CALL fw_tilemap_get(FwTilemap h, int32_t layer, int32_t col, int32_t row)
{
    return get(h, "fw_tilemap_get") ? (int32_t)fw__tilemap_gid(h, layer, col, row) : 0;
}

FW_API void FW_CALL fw_tilemap_set(FwTilemap h, int32_t layer, int32_t col, int32_t row, int32_t gid)
{
    Map *m = get(h, "fw_tilemap_set");
    if (m && layer >= 0 && layer < m->nlayers && col >= 0 && row >= 0 && col < m->cols && row < m->rows)
        m->layers[layer].gids[row * m->cols + col] = (uint32_t)gid;
}

FW_API int32_t FW_CALL fw_tilemap_get_at(FwTilemap h, int32_t layer, float wx, float wy)
{
    Map *m = get(h, "fw_tilemap_get_at");
    if (!m) return 0;
    if (m->iso) {
        iso_apply(m);
        return (int32_t)fw__tilemap_gid(h, layer, (int32_t)floorf(fw_iso_col_at(wx, wy)), (int32_t)floorf(fw_iso_row_at(wx, wy)));
    }
    return (int32_t)fw__tilemap_gid(h, layer, (int32_t)floorf(wx / (float)m->tw), (int32_t)floorf(wy / (float)m->th));
}

/* ==== Dibujo ============================================================== */
static const Tileset *tileset_of(const Map *m, uint32_t gid)
{
    const Tileset *ts = NULL;
    for (int32_t i = 0; i < m->nts; i++)
        if (m->ts[i].firstgid <= gid && (!ts || m->ts[i].firstgid > ts->firstgid)) ts = &m->ts[i];
    return ts && ts->tex && ts->columns > 0 ? ts : NULL;
}

/* Isometrico: los tiles van a la cola de fw_iso. floor = siempre detras;
 * si no, se ordenan con los personajes (arboles, paredes...). */
static void draw_layer_iso(Map *m, int32_t li, bool floor)
{
    const Layer *l = &m->layers[li];
    iso_apply(m);
    float x0, y0, x1, y1;
    fw__view_rect(&x0, &y0, &x1, &y1);
    int32_t extra = 1;                                    /* tiles mas altos que la celda */
    for (int32_t i = 0; i < m->nts; i++) if (m->ts[i].th / m->th + 1 > extra) extra = m->ts[i].th / m->th + 1;
    y1 += (float)(extra * m->th);
    float cx[4] = { x0, x1, x0, x1 }, cy[4] = { y0, y0, y1, y1 };
    float cmin = 1e30f, cmax = -1e30f, rmin = 1e30f, rmax = -1e30f;
    for (int i = 0; i < 4; i++) {
        float c = fw_iso_col_at(cx[i], cy[i]), r = fw_iso_row_at(cx[i], cy[i]);
        if (c < cmin) cmin = c;
        if (c > cmax) cmax = c;
        if (r < rmin) rmin = r;
        if (r > rmax) rmax = r;
    }
    int32_t c0 = (int32_t)floorf(cmin) - 1, c1 = (int32_t)ceilf(cmax) + 1;
    int32_t r0 = (int32_t)floorf(rmin) - 1, r1 = (int32_t)ceilf(rmax) + 1;
    if (c0 < 0) c0 = 0;
    if (r0 < 0) r0 = 0;
    if (c1 >= m->cols) c1 = m->cols - 1;
    if (r1 >= m->rows) r1 = m->rows - 1;
    for (int32_t r = r0; r <= r1; r++)
        for (int32_t c = c0; c <= c1; c++) {
            uint32_t raw = l->gids[r * m->cols + c], gid = raw & GID_MASK;
            if (!gid) continue;
            if (m->nanims) gid = anim_frame(m, gid);
            const Tileset *ts = tileset_of(m, gid);
            if (!ts) continue;
            int32_t local = (int32_t)(gid - ts->firstgid);
            float sx = (float)(ts->margin + (local % ts->columns) * (ts->tw + ts->spacing));
            float sy = (float)(ts->margin + (local / ts->columns) * (ts->th + ts->spacing));
            int32_t flip = ((raw & FLIP_H) ? FW_FLIP_H : 0) | ((raw & FLIP_V) ? FW_FLIP_V : 0);
            /* como Tiled: imagen apoyada abajo-izquierda del rombo de la celda */
            float x = fw_iso_to_world_x((float)c, (float)r, 0) - (float)m->tw * 0.5f;
            float y = fw_iso_to_world_y((float)c, (float)r, 0) + (float)m->th - (float)ts->th;
            fw__iso_queue_region(ts->tex, sx, sy, (float)ts->tw, (float)ts->th, x, y, flip, (float)(c + r + 1), floor);
        }
}

static void draw_layer(Map *m, int32_t li)
{
    if (m->layers[li].data_only) return;               /* valores (LDtk IntGrid): no hay que dibujar */
    if (m->iso) { draw_layer_iso(m, li, true); return; }
    const Layer *l = &m->layers[li];
    FwColor tint = l->opacity < 1 ? FW_RGBA(255, 255, 255, (uint8_t)(l->opacity * 255.0f)) : FW_WHITE;
    float x0, y0, x1, y1;
    fw__view_rect(&x0, &y0, &x1, &y1);
    /* margen de un tile extra: tiles mas altos que la celda (arboles...) */
    int32_t c0 = (int32_t)floorf(x0 / (float)m->tw) - 1, c1 = (int32_t)floorf(x1 / (float)m->tw) + 1;
    int32_t r0 = (int32_t)floorf(y0 / (float)m->th) - 1, r1 = (int32_t)floorf(y1 / (float)m->th) + 2;
    if (c0 < 0) c0 = 0;
    if (r0 < 0) r0 = 0;
    if (c1 >= m->cols) c1 = m->cols - 1;
    if (r1 >= m->rows) r1 = m->rows - 1;
    for (int32_t r = r0; r <= r1; r++)
        for (int32_t c = c0; c <= c1; c++) {
            uint32_t raw = l->gids[r * m->cols + c], gid = raw & GID_MASK;
            if (!gid) continue;
            if (m->nanims) gid = anim_frame(m, gid);
            const Tileset *ts = NULL;
            for (int32_t i = 0; i < m->nts; i++)
                if (m->ts[i].firstgid <= gid && (!ts || m->ts[i].firstgid > ts->firstgid)) ts = &m->ts[i];
            if (!ts || !ts->tex || ts->columns <= 0) continue;
            int32_t local = (int32_t)(gid - ts->firstgid);
            float sx = (float)(ts->margin + (local % ts->columns) * (ts->tw + ts->spacing));
            float sy = (float)(ts->margin + (local / ts->columns) * (ts->th + ts->spacing));
            int32_t flip = ((raw & FLIP_H) ? FW_FLIP_H : 0) | ((raw & FLIP_V) ? FW_FLIP_V : 0);
            /* como Tiled: el tile se apoya en la esquina inferior izquierda de la celda */
            fw_draw_texture_ex(ts->tex, sx, sy, (float)ts->tw, (float)ts->th,
                               (float)(c * m->tw), (float)((r + 1) * m->th - ts->th), (float)ts->tw, (float)ts->th,
                               0, 0, 0, flip, tint);
        }
}

FW_API void FW_CALL fw_tilemap_draw_layer(FwTilemap h, int32_t layer)
{
    Map *m = get(h, "fw_tilemap_draw_layer");
    if (m && layer >= 0 && layer < m->nlayers) draw_layer(m, layer);
}

FW_API void FW_CALL fw_tilemap_draw(FwTilemap h)
{
    Map *m = get(h, "fw_tilemap_draw");
    if (!m) return;
    bool first = true;
    for (int32_t i = 0; i < m->nlayers; i++) {
        if (!m->layers[i].visible || m->layers[i].data_only) continue;
        if (m->iso && !first) draw_layer_iso(m, i, false);   /* iso: la 1a capa es piso, el resto se ordena */
        else draw_layer(m, i);
        first = false;
    }
}

FW_API void FW_CALL fw_tilemap_draw_layer_sorted(FwTilemap h, int32_t layer)
{
    Map *m = get(h, "fw_tilemap_draw_layer_sorted");
    if (!m || layer < 0 || layer >= m->nlayers) return;
    if (m->iso) draw_layer_iso(m, layer, false);
    else draw_layer(m, layer);
}

FW_API FwGrid FW_CALL fw_tilemap_layer_to_grid(FwTilemap h, int32_t layer)
{
    Map *m = get(h, "fw_tilemap_layer_to_grid");
    if (!m || layer < 0 || layer >= m->nlayers) { fw__set_error("fw_tilemap_layer_to_grid: capa invalida"); return FW_NONE; }
    FwGrid g = fw_grid_create(m->cols, m->rows, '.');
    if (!g) return FW_NONE;
    const Layer *l = &m->layers[layer];
    for (int32_t r = 0; r < m->rows; r++)
        for (int32_t c = 0; c < m->cols; c++) {
            uint32_t v = l->gids[r * m->cols + c] & GID_MASK;
            if (!v) continue;
            if (l->data_only) fw_grid_set(g, c, r, v < 10 ? (int32_t)('0' + v) : '#');   /* IntGrid 1 -> '1' */
            else fw_grid_set(g, c, r, '#');
        }
    return g;
}

/* ==== Objetos ============================================================= */
static Object *obj(FwTilemap h, int32_t i, const char *fn)
{
    Map *m = get(h, fn);
    if (!m) return NULL;
    if (i < 0 || i >= m->nobjects) { fw__set_error("%s: no hay objeto %d", fn, (int)i); return NULL; }
    return &m->objects[i];
}

FW_API int32_t FW_CALL fw_tilemap_object_count(FwTilemap h) { Map *m = get(h, "fw_tilemap_object_count"); return m ? m->nobjects : 0; }

FW_API int32_t FW_CALL fw_tilemap_object_find(FwTilemap h, const char *name)
{
    Map *m = get(h, "fw_tilemap_object_find");
    if (!m || !name) return -1;
    for (int32_t i = 0; i < m->nobjects; i++) if (!strcmp(m->objects[i].name, name)) return i;
    return -1;
}

FW_API const char *FW_CALL fw_tilemap_object_name(FwTilemap h, int32_t i) { Object *o = obj(h, i, "fw_tilemap_object_name"); return o ? o->name : ""; }
FW_API const char *FW_CALL fw_tilemap_object_type(FwTilemap h, int32_t i) { Object *o = obj(h, i, "fw_tilemap_object_type"); return o ? o->type : ""; }
FW_API float FW_CALL fw_tilemap_object_x(FwTilemap h, int32_t i) { Object *o = obj(h, i, "fw_tilemap_object_x"); return o ? o->x : 0; }
FW_API float FW_CALL fw_tilemap_object_y(FwTilemap h, int32_t i) { Object *o = obj(h, i, "fw_tilemap_object_y"); return o ? o->y : 0; }
FW_API float FW_CALL fw_tilemap_object_w(FwTilemap h, int32_t i) { Object *o = obj(h, i, "fw_tilemap_object_w"); return o ? o->w : 0; }
FW_API float FW_CALL fw_tilemap_object_h(FwTilemap h, int32_t i) { Object *o = obj(h, i, "fw_tilemap_object_h"); return o ? o->h : 0; }

/* Casilla del objeto. En mapas isometricos Tiled guarda x,y en "pixeles de
 * alto de tile" a lo largo de cada eje: col = x / alto, fila = y / alto. */
FW_API float FW_CALL fw_tilemap_object_col(FwTilemap h, int32_t i)
{
    Map *m = get(h, "fw_tilemap_object_col");
    Object *o = obj(h, i, "fw_tilemap_object_col");
    return o ? o->x / (float)(m->iso ? m->th : m->tw) : 0;
}

FW_API float FW_CALL fw_tilemap_object_row(FwTilemap h, int32_t i)
{
    Map *m = get(h, "fw_tilemap_object_row");
    Object *o = obj(h, i, "fw_tilemap_object_row");
    return o ? o->y / (float)m->th : 0;
}

/* ==== Propiedades, animaciones y formas =================================== */
FW_API const char *FW_CALL fw_tilemap_property(FwTilemap h, const char *name)
{
    Map *m = get(h, "fw_tilemap_property");
    return m ? find_prop(m, OWN_MAP, 0, name) : "";
}

FW_API const char *FW_CALL fw_tilemap_layer_property(FwTilemap h, int32_t layer, const char *name)
{
    Map *m = get(h, "fw_tilemap_layer_property");
    return m ? find_prop(m, OWN_LAYER, layer, name) : "";
}

FW_API const char *FW_CALL fw_tilemap_object_property(FwTilemap h, int32_t index, const char *name)
{
    Map *m = get(h, "fw_tilemap_object_property");
    return m ? find_prop(m, OWN_OBJECT, index, name) : "";
}

FW_API const char *FW_CALL fw_tilemap_tile_property(FwTilemap h, int32_t gid, const char *name)
{
    Map *m = get(h, "fw_tilemap_tile_property");
    return m ? find_prop(m, OWN_TILE, gid & (int32_t)GID_MASK, name) : "";
}

FW_API int32_t FW_CALL fw_tilemap_tile_frame(FwTilemap h, int32_t gid)
{
    Map *m = get(h, "fw_tilemap_tile_frame");
    return m && gid > 0 ? (int32_t)anim_frame(m, (uint32_t)gid & GID_MASK) : gid;
}

FW_API void FW_CALL fw_tilemap_set_tile_shape(FwTilemap h, int32_t gid, int32_t shape)
{
    Map *m = get(h, "fw_tilemap_set_tile_shape");
    if (m && !set_shape(m, (uint32_t)gid, shape)) fw__set_error("fw_tilemap_set_tile_shape: gid %d o forma %d invalidos", (int)gid, (int)shape);
}

FW_API int32_t FW_CALL fw_tilemap_tile_shape(FwTilemap h, int32_t gid)
{
    Map *m = get(h, "fw_tilemap_tile_shape");
    return m && gid > 0 && (uint32_t)gid < m->nshapes ? m->shapes[gid] : FW_TILE_NORMAL;
}
