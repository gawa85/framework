/* fw_pack.c - Paquetes de recursos (fw_pack.h) y la lectura de archivos del motor.
 *
 * Formato (numeros en little endian):
 *   "FWPACK01"  u32 cantidad  u32 bytes_del_indice
 *   indice: por archivo  u16 largo_ruta  ruta  u64 desde  u64 tamano
 *   datos
 * Al montar se lee solo el indice; cada archivo se lee cuando se pide
 * (read_range del backend), asi un paquete grande no ocupa memoria.
 *
 * fw__file_load es la puerta unica: todos los modulos que leen un archivo
 * pasan por aca (primero los paquetes, despues el disco). */
#include "fw_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_PACKS 64
#define MAGIC     "FWPACK01"
#define NAME_LEN  1024

typedef struct {
    char     *name;            /* ruta normalizada: "assets/heroe.png" */
    uint64_t  offset, size;
} Entry;

typedef struct {
    char    path[NAME_LEN];    /* el paquete, o la carpeta (sin "/" al final) */
    Entry  *entries;
    char   *names;             /* todas las rutas juntas (un solo malloc) */
    int32_t count;
    int32_t priority, order;   /* gana la prioridad mas alta; si empatan, el ultimo montado */
    bool    folder;            /* carpeta suelta: sus archivos tapan a los del juego */
} Pack;

static struct {
    Pack    packs[MAX_PACKS];  /* de menor a mayor prioridad */
    int32_t count;
    int32_t next_order;
} PK;

typedef struct { const Pack *pack; const Entry *entry; } Hit;   /* entry NULL: carpeta */

#define B (fw__ctx.backend)

static void free_pack(Pack *p)
{
    free(p->entries);
    free(p->names);
    memset(p, 0, sizeof *p);
}

static void list_clear(void);
static bool pk_init(void) { memset(&PK, 0, sizeof PK); return true; }
static void pk_shutdown(void) { for (int i = 0; i < PK.count; i++) free_pack(&PK.packs[i]); PK.count = 0; list_clear(); }
static void pk_debug_text(char *out, size_t size)
{
    snprintf(out, size, "paquetes: %d montados, %d archivos", (int)PK.count, (int)fw_pack_files());
}

const FwSubsystem fw__pack_subsystem = {
    .name = "pack",
    .init = pk_init,
    .shutdown = pk_shutdown,
    .debug_text = pk_debug_text,
};

/* "./assets\\heroe.png" -> "assets/heroe.png" */
static void normalize(const char *in, char *out, size_t size)
{
    while (in[0] == '.' && (in[1] == '/' || in[1] == '\\')) in += 2;
    size_t n = 0;
    for (; *in && n + 1 < size; in++) {
        char c = *in == '\\' ? '/' : *in;
        if (c == '/' && n > 0 && out[n - 1] == '/') continue;     /* "a//b" */
        out[n++] = c;
    }
    out[n] = 0;
}

static uint32_t rd32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
static uint64_t rd64(const uint8_t *p) { return rd32(p) | (uint64_t)rd32(p + 4) << 32; }
static void wr32(uint8_t *p, uint32_t v) { for (int i = 0; i < 4; i++) p[i] = (uint8_t)(v >> (8 * i)); }
static void wr64(uint8_t *p, uint64_t v) { wr32(p, (uint32_t)v); wr32(p + 4, (uint32_t)(v >> 32)); }

static bool read_at(const char *path, uint64_t offset, void *out, size_t size)
{
    if (!B->platform->read_range) { fw__set_error("fw_pack: este backend no lee paquetes"); return false; }
    return B->platform->read_range(B->self, path, offset, out, size);
}

/* Desde la fuente de mayor prioridad: el primero que tenga el archivo */
static bool find(const char *path, Hit *hit)
{
    if (!path || !*path || PK.count == 0) return false;
    char name[NAME_LEN], full[NAME_LEN * 2];
    normalize(path, name, sizeof name);
    for (int32_t p = PK.count - 1; p >= 0; p--) {
        const Pack *pack = &PK.packs[p];
        if (pack->folder) {
            snprintf(full, sizeof full, "%s/%s", pack->path, name);
            if (B->platform->file_exists && B->platform->file_exists(B->self, full)) {
                if (hit) { hit->pack = pack; hit->entry = NULL; }
                return true;
            }
            continue;
        }
        for (int32_t i = 0; i < pack->count; i++)
            if (strcmp(pack->entries[i].name, name) == 0) {
                if (hit) { hit->pack = pack; hit->entry = &pack->entries[i]; }
                return true;
            }
    }
    return false;
}

/* En orden de prioridad (si empata, despues de los que ya estaban) */
static bool insert_source(Pack *pack, int32_t priority)
{
    if (PK.count == MAX_PACKS) { fw__set_error("fw_pack: mas de %d paquetes o carpetas", MAX_PACKS); return false; }
    pack->priority = priority;
    pack->order = PK.next_order++;
    int32_t at = PK.count;
    while (at > 0 && PK.packs[at - 1].priority > priority) at--;
    memmove(&PK.packs[at + 1], &PK.packs[at], (size_t)(PK.count - at) * sizeof PK.packs[0]);
    PK.packs[at] = *pack;
    PK.count++;
    return true;
}

/* Lee el indice de un paquete (sin montarlo) */
static bool read_index(const char *pack_path, Pack *out, const char *fn)
{
    uint8_t head[16];
    memset(out, 0, sizeof *out);
    if (!read_at(pack_path, 0, head, sizeof head)) return false;
    if (memcmp(head, MAGIC, 8) != 0) { fw__set_error("%s: '%s' no es un paquete", fn, pack_path); return false; }
    uint32_t count = rd32(head + 8), bytes = rd32(head + 12);
    if (count > 1000000 || bytes > 256u * 1024 * 1024) { fw__set_error("%s: '%s' esta roto", fn, pack_path); return false; }
    uint8_t *index = malloc(bytes ? bytes : 1);
    Pack pack;
    memset(&pack, 0, sizeof pack);
    pack.entries = calloc(count ? count : 1, sizeof *pack.entries);
    pack.names = malloc(bytes + 1);
    bool ok = index && pack.entries && pack.names && read_at(pack_path, 16, index, bytes);
    size_t at = 0, name_at = 0;
    for (uint32_t i = 0; ok && i < count; i++) {
        if (at + 2 > bytes) { ok = false; break; }
        uint32_t len = index[at] | index[at + 1] << 8;
        if (at + 2 + len + 16 > bytes) { ok = false; break; }
        memcpy(pack.names + name_at, index + at + 2, len);
        pack.names[name_at + len] = 0;                      /* el largo + 16 deja lugar para el 0 */
        pack.entries[i].name = (char *)(uintptr_t)name_at;  /* se arregla abajo (el buffer no se mueve) */
        pack.entries[i].offset = rd64(index + at + 2 + len);
        pack.entries[i].size = rd64(index + at + 2 + len + 8);
        name_at += len + 1;
        at += 2 + len + 16;
    }
    free(index);
    if (!ok) {
        free_pack(&pack);
        fw__set_error("%s: '%s' esta roto o no se pudo leer", fn, pack_path);
        return false;
    }
    for (uint32_t i = 0; i < count; i++) pack.entries[i].name = pack.names + (uintptr_t)pack.entries[i].name;
    pack.count = (int32_t)count;
    snprintf(pack.path, sizeof pack.path, "%s", pack_path);
    *out = pack;
    return true;
}

FW_API FwBool FW_CALL fw_pack_mount_priority(const char *pack_path, int32_t priority)
{
    FW_CHECK_INIT(FW_FALSE);
    if (!pack_path || !*pack_path || strlen(pack_path) >= NAME_LEN) { fw__set_error("fw_pack_mount: ruta invalida"); return FW_FALSE; }
    fw_pack_unmount(pack_path);                              /* montarlo de nuevo: lo relee */
    Pack pack;
    if (!read_index(pack_path, &pack, "fw_pack_mount")) return FW_FALSE;
    if (!insert_source(&pack, priority)) { free_pack(&pack); return FW_FALSE; }
    return FW_TRUE;
}

FW_API FwBool FW_CALL fw_pack_mount(const char *pack_path) { return fw_pack_mount_priority(pack_path, 0); }

FW_API FwBool FW_CALL fw_pack_mount_folder(const char *folder, int32_t priority)
{
    FW_CHECK_INIT(FW_FALSE);
    if (!folder || !*folder || strlen(folder) >= NAME_LEN) { fw__set_error("fw_pack_mount_folder: ruta invalida"); return FW_FALSE; }
    Pack pack;
    memset(&pack, 0, sizeof pack);
    normalize(folder, pack.path, sizeof pack.path);
    size_t n = strlen(pack.path);
    while (n > 1 && pack.path[n - 1] == '/') pack.path[--n] = 0;
    fw_pack_unmount(pack.path);
    pack.folder = true;
    return insert_source(&pack, priority) ? FW_TRUE : FW_FALSE;
}

/* Un archivo de un paquete sin montarlo (el mod.json de un mod empaquetado) */
void *fw__pack_read(const char *pack_path, const char *name, size_t *size)
{
    *size = 0;
    Pack pack;
    if (!read_index(pack_path, &pack, "fw_pack")) return NULL;
    void *data = NULL;
    for (int32_t i = 0; i < pack.count; i++) {
        if (strcmp(pack.entries[i].name, name) != 0) continue;
        data = malloc(pack.entries[i].size ? (size_t)pack.entries[i].size : 1);
        if (data && !read_at(pack_path, pack.entries[i].offset, data, (size_t)pack.entries[i].size)) {
            free(data);
            data = NULL;
        }
        if (data) *size = (size_t)pack.entries[i].size;
        break;
    }
    free_pack(&pack);
    return data;
}

FW_API void FW_CALL fw_pack_unmount(const char *pack_path)
{
    FW_CHECK_INIT_VOID();
    char norm[NAME_LEN];
    if (pack_path) normalize(pack_path, norm, sizeof norm);
    for (int32_t i = 0; pack_path && i < PK.count; i++) {
        bool same = strcmp(PK.packs[i].path, pack_path) == 0;
        if (PK.packs[i].folder) {
            size_t n = strlen(norm);
            while (n > 1 && norm[n - 1] == '/') norm[--n] = 0;
            same = same || strcmp(PK.packs[i].path, norm) == 0;
        }
        if (!same) continue;
        free_pack(&PK.packs[i]);
        memmove(&PK.packs[i], &PK.packs[i + 1], (size_t)(PK.count - i - 1) * sizeof PK.packs[0]);
        PK.count--;
        return;
    }
}

FW_API void FW_CALL fw_pack_unmount_all(void) { FW_CHECK_INIT_VOID(); pk_shutdown(); }
FW_API int32_t FW_CALL fw_pack_count(void) { FW_CHECK_INIT(0); return PK.count; }

FW_API int32_t FW_CALL fw_pack_files(void)
{
    FW_CHECK_INIT(0);
    int32_t n = 0;
    for (int32_t i = 0; i < PK.count; i++) n += PK.packs[i].count;
    return n;
}

FW_API FwBool FW_CALL fw_pack_has(const char *path) { FW_CHECK_INIT(FW_FALSE); return find(path, NULL); }

FW_API const char *FW_CALL fw_pack_source(const char *path)
{
    FW_CHECK_INIT("");
    Hit hit;
    return find(path, &hit) ? hit.pack->path : "";
}

/* ---- Listar: lo que hay con un prefijo, sumando disco, paquetes y carpetas ---- */

static struct { char **names; int32_t count, cap; } LS;

static void list_clear(void)
{
    for (int32_t i = 0; i < LS.count; i++) free(LS.names[i]);
    free(LS.names);
    memset(&LS, 0, sizeof LS);
}

static void list_add(const char *name)
{
    for (int32_t i = 0; i < LS.count; i++) if (strcmp(LS.names[i], name) == 0) return;
    if (LS.count == LS.cap) {
        int32_t cap = LS.cap ? LS.cap * 2 : 32;
        char **n = realloc(LS.names, (size_t)cap * sizeof *n);
        if (!n) return;
        LS.names = n;
        LS.cap = cap;
    }
    size_t len = strlen(name);
    LS.names[LS.count] = malloc(len + 1);
    if (LS.names[LS.count]) memcpy(LS.names[LS.count++], name, len + 1);
}

typedef struct { const char *root; const char *prefix; char dir[NAME_LEN]; } ListCtx;

static void list_dir_rec(const char *root, const char *prefix, const char *rel);

static void on_list(void *ud, const char *name, FwBool is_dir)
{
    ListCtx *c = ud;
    char rel[NAME_LEN];
    if (snprintf(rel, sizeof rel, "%s%s%s", c->dir, c->dir[0] ? "/" : "", name) >= (int)sizeof rel) return;
    if (is_dir) { list_dir_rec(c->root, c->prefix, rel); return; }
    if (strncmp(rel, c->prefix, strlen(c->prefix)) == 0) list_add(rel);
}

/* rel: carpeta relativa a root; se listan las rutas relativas a root */
static void list_dir_rec(const char *root, const char *prefix, const char *rel)
{
    ListCtx c = { root, prefix, "" };
    snprintf(c.dir, sizeof c.dir, "%s", rel);
    char full[NAME_LEN * 2];
    if (root[0]) snprintf(full, sizeof full, "%s/%s", root, rel);
    else snprintf(full, sizeof full, "%s", rel);
    if (!B->platform->list_dir) return;
    if (B->platform->dir_exists && !B->platform->dir_exists(B->self, full)) return;   /* la fuente no la tiene */
    B->platform->list_dir(B->self, full, on_list, &c);
}

static int compare_names(const void *a, const void *b) { return strcmp(*(char *const *)a, *(char *const *)b); }

FW_API int32_t FW_CALL fw_pack_list(const char *prefix)
{
    FW_CHECK_INIT(0);
    list_clear();
    char pre[NAME_LEN], dir[NAME_LEN];
    normalize(prefix ? prefix : "", pre, sizeof pre);
    snprintf(dir, sizeof dir, "%s", pre);                  /* la carpeta del prefijo: "niveles/" -> "niveles" */
    char *slash = strrchr(dir, '/');
    if (slash) *slash = 0; else dir[0] = 0;
    if (dir[0]) list_dir_rec("", pre, dir);                 /* el disco */
    for (int32_t p = 0; p < PK.count; p++) {
        const Pack *pack = &PK.packs[p];
        if (pack->folder) { if (dir[0]) list_dir_rec(pack->path, pre, dir); continue; }
        for (int32_t i = 0; i < pack->count; i++)
            if (strncmp(pack->entries[i].name, pre, strlen(pre)) == 0) list_add(pack->entries[i].name);
    }
    if (LS.count > 1) qsort(LS.names, (size_t)LS.count, sizeof *LS.names, compare_names);
    return LS.count;
}

FW_API const char *FW_CALL fw_pack_list_name(int32_t index)
{
    FW_CHECK_INIT("");
    return index >= 0 && index < LS.count ? LS.names[index] : "";
}

/* ---- La lectura de archivos del motor ---- */

bool fw__file_in_pack(const char *path) { return find(path, NULL); }

/* Primero las fuentes montadas (paquetes y carpetas, por prioridad), despues el disco */
void *fw__file_load(const char *path, size_t *size)
{
    *size = 0;
    Hit hit;
    char full[NAME_LEN * 2];
    if (find(path, &hit)) {
        if (!hit.pack->folder) {
            const Entry *e = hit.entry;
            void *data = malloc(e->size ? (size_t)e->size : 1);
            if (!data) { fw__set_error("'%s': sin memoria", path); return NULL; }
            if (!read_at(hit.pack->path, e->offset, data, (size_t)e->size)) { free(data); return NULL; }
            *size = (size_t)e->size;
            return data;
        }
        char name[NAME_LEN];                                   /* de una carpeta montada */
        normalize(path, name, sizeof name);
        snprintf(full, sizeof full, "%s/%s", hit.pack->path, name);
        path = full;
    }
    size_t n = 0;
    void *disk = B->platform->load_file(B->self, path, &n);
    if (!disk) return NULL;
    void *data = malloc(n ? n : 1);                          /* siempre se libera con free() */
    if (data) memcpy(data, disk, n);
    B->platform->free_file(B->self, disk);
    if (!data) { fw__set_error("'%s': sin memoria", path); return NULL; }
    *size = n;
    return data;
}

void fw__file_free(void *data) { free(data); }

/* ---- Armar un paquete ---- */

typedef struct {
    char  **paths;
    int32_t count, cap;
    bool    failed;
    const char *skip;          /* el paquete mismo, si esta adentro de la carpeta */
} Collect;

static void collect_dir(Collect *c, const char *dir);

typedef struct { Collect *c; const char *dir; } DirCtx;

static void on_entry(void *ud, const char *name, FwBool is_dir)
{
    DirCtx *d = ud;
    char full[NAME_LEN];
    if (snprintf(full, sizeof full, "%s/%s", d->dir, name) >= (int)sizeof full) { d->c->failed = true; return; }
    if (is_dir) { collect_dir(d->c, full); return; }
    char a[NAME_LEN], b[NAME_LEN];
    normalize(full, a, sizeof a);
    normalize(d->c->skip, b, sizeof b);
    if (strcmp(a, b) == 0) return;
    Collect *c = d->c;
    if (c->count == c->cap) {
        int32_t cap = c->cap ? c->cap * 2 : 64;
        char **grown = realloc(c->paths, (size_t)cap * sizeof *grown);
        if (!grown) { c->failed = true; return; }
        c->paths = grown;
        c->cap = cap;
    }
    c->paths[c->count] = malloc(strlen(a) + 1);
    if (!c->paths[c->count]) { c->failed = true; return; }
    strcpy(c->paths[c->count++], a);
}

static void collect_dir(Collect *c, const char *dir)
{
    DirCtx d = { c, dir };
    if (!B->platform->list_dir(B->self, dir, on_entry, &d)) c->failed = true;
}

static int compare_paths(const void *a, const void *b) { return strcmp(*(char *const *)a, *(char *const *)b); }

static int32_t build(const char *folder, const char *pack_path, bool relative);

FW_API int32_t FW_CALL fw_pack_build(const char *folder, const char *pack_path)
{
    FW_CHECK_INIT(-1);
    return build(folder, pack_path, false);
}

FW_API int32_t FW_CALL fw_pack_build_mod(const char *folder, const char *pack_path)
{
    FW_CHECK_INIT(-1);
    return build(folder, pack_path, true);
}

/* relative: las rutas adentro sin la carpeta ("mods/rojo/assets/a.png" -> "assets/a.png") */
static int32_t build(const char *folder, const char *pack_path, bool relative)
{
    if (!folder || !*folder || !pack_path || !*pack_path) { fw__set_error("fw_pack_build: ruta vacia"); return -1; }
    if (!B->platform->list_dir) { fw__set_error("fw_pack_build: este backend no lista carpetas"); return -1; }
    char root[NAME_LEN];
    normalize(folder, root, sizeof root);
    size_t rl = strlen(root);
    if (rl > 1 && root[rl - 1] == '/') root[rl - 1] = 0;
    Collect c = { 0 };
    c.skip = pack_path;
    collect_dir(&c, root);
    int32_t result = -1;
    uint8_t *blob = NULL;
    void **datas = calloc(c.count ? (size_t)c.count : 1, sizeof *datas);
    size_t *sizes = calloc(c.count ? (size_t)c.count : 1, sizeof *sizes);
    if (c.failed || !datas || !sizes) goto done;
    qsort(c.paths, (size_t)c.count, sizeof *c.paths, compare_paths);   /* siempre el mismo orden */
    size_t index_bytes = 0, data_bytes = 0;
    for (int32_t i = 0; i < c.count; i++) {
        size_t len = strlen(c.paths[i]) - (relative ? strlen(root) + 1 : 0);
        if (len > 65535) { fw__set_error("fw_pack_build: ruta muy larga"); goto done; }
        size_t n = 0;
        void *disk = B->platform->load_file(B->self, c.paths[i], &n);
        if (!disk) goto done;
        datas[i] = malloc(n ? n : 1);
        if (!datas[i]) { B->platform->free_file(B->self, disk); goto done; }
        memcpy(datas[i], disk, n);
        B->platform->free_file(B->self, disk);
        sizes[i] = n;
        index_bytes += 2 + len + 16;
        data_bytes += n;
    }
    size_t total = 16 + index_bytes + data_bytes;
    blob = malloc(total);
    if (!blob) { fw__set_error("fw_pack_build: sin memoria"); goto done; }
    memcpy(blob, MAGIC, 8);
    wr32(blob + 8, (uint32_t)c.count);
    wr32(blob + 12, (uint32_t)index_bytes);
    size_t at = 16, data_at = 16 + index_bytes;
    size_t skip = relative ? strlen(root) + 1 : 0;
    for (int32_t i = 0; i < c.count; i++) {
        size_t len = strlen(c.paths[i] + skip);
        blob[at] = (uint8_t)len;
        blob[at + 1] = (uint8_t)(len >> 8);
        memcpy(blob + at + 2, c.paths[i] + skip, len);
        wr64(blob + at + 2 + len, data_at);
        wr64(blob + at + 2 + len + 8, sizes[i]);
        memcpy(blob + data_at, datas[i], sizes[i]);
        at += 2 + len + 16;
        data_at += sizes[i];
    }
    if (B->platform->save_file(B->self, pack_path, blob, total)) result = c.count;
done:
    if (result < 0 && c.failed && !fw_last_error()[0]) fw__set_error("fw_pack_build: no se pudo leer '%s'", folder);
    for (int32_t i = 0; i < c.count; i++) { free(c.paths[i]); if (datas) free(datas[i]); }
    free(c.paths);
    free(datas);
    free(sizes);
    free(blob);
    return result;
}
