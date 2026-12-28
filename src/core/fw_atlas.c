/* fw_atlas.c - Atlas de texturas (fw_atlas.h).
 * Acomoda las imagenes en estantes (de la mas alta a la mas baja), las
 * copia a una textura destino grande con la placa de video y convierte cada
 * handle en un pedazo de esa pagina (fw_texture.c). */
#include "fw_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_PENDING 1024
#define MAX_PAGES   32
#define PAD         2          /* pixeles libres entre imagenes: sin sangrado al filtrar */

#define B (fw__ctx.backend)

typedef struct { FwTexture tex; int32_t w, h, x, y, page; } Item;

static struct {
    bool      open;
    int32_t   size;
    FwTexture pending[MAX_PENDING];
    int32_t   npending;
    FwTexture pages[MAX_PAGES];
    int32_t   npages;
} AT;

static bool at_init(void) { memset(&AT, 0, sizeof AT); return true; }

static void at_debug_text(char *out, size_t size)
{
    snprintf(out, size, "atlas: %d paginas", (int)AT.npages);
}

const FwSubsystem fw__atlas_subsystem = {
    .name = "atlas",
    .init = at_init,
    .debug_text = at_debug_text,
};

FW_API void FW_CALL fw_atlas_begin(int32_t page_size)
{
    FW_CHECK_INIT_VOID();
    if (AT.open) fw__logf(FW_LOG_WARN, "fw_atlas_begin: el atlas anterior no se cerro (se descarta)");
    AT.open = true;
    AT.size = page_size > 0 ? page_size : 1024;
    AT.npending = 0;
}

FW_API FwTexture FW_CALL fw_atlas_add_texture(FwTexture tex)
{
    FW_CHECK_INIT(FW_NONE);
    if (!AT.open) { fw__set_error("fw_atlas_add_texture: falta fw_atlas_begin"); return tex; }
    if (!fw_texture_is_valid(tex)) { fw__set_error("fw_atlas_add_texture: textura invalida (%u)", (unsigned)tex); return FW_NONE; }
    if (fw_texture_page(tex) != tex) return tex;                    /* ya esta en un atlas */
    for (int32_t i = 0; i < AT.npending; i++) if (AT.pending[i] == tex) return tex;
    if (AT.npending == MAX_PENDING) { fw__set_error("fw_atlas_add: maximo %d imagenes por atlas", MAX_PENDING); return tex; }
    AT.pending[AT.npending++] = tex;
    return tex;
}

FW_API FwTexture FW_CALL fw_atlas_add(const char *path)
{
    FW_CHECK_INIT(FW_NONE);
    FwTexture tex = fw_texture_load(path);
    return tex ? fw_atlas_add_texture(tex) : FW_NONE;
}

static int by_height(const void *a, const void *b)
{
    const Item *x = a, *y = b;
    if (x->h != y->h) return y->h - x->h;
    return y->w - x->w;
}

/* Estantes: se llena una fila de izquierda a derecha; la fila mide lo que la
 * imagen mas alta que tiene. Cuando no entra mas, pagina nueva. */
static int32_t pack(Item *items, int32_t n)
{
    int32_t page = 0, x = PAD, y = PAD, row_h = 0, used = 0;
    for (int32_t i = 0; i < n; i++) {
        Item *it = &items[i];
        if (it->w + 2 * PAD > AT.size || it->h + 2 * PAD > AT.size) { it->page = -1; continue; }
        if (x + it->w + PAD > AT.size) { x = PAD; y += row_h + PAD; row_h = 0; }
        if (y + it->h + PAD > AT.size) { page++; x = PAD; y = PAD; row_h = 0; }
        it->page = page; it->x = x; it->y = y;
        x += it->w + PAD;
        if (it->h > row_h) row_h = it->h;
        used = page + 1;
    }
    return used;
}

FW_API int32_t FW_CALL fw_atlas_end(void)
{
    FW_CHECK_INIT(0);
    if (!AT.open) { fw__set_error("fw_atlas_end: falta fw_atlas_begin"); return 0; }
    AT.open = false;
    int32_t n = AT.npending;
    if (!n) return 0;
    Item *items = calloc((size_t)n, sizeof *items);
    if (!items) { fw__set_error("fw_atlas_end: sin memoria"); return 0; }
    for (int32_t i = 0; i < n; i++) {
        items[i].tex = AT.pending[i];
        items[i].w = fw_texture_width(AT.pending[i]);
        items[i].h = fw_texture_height(AT.pending[i]);
    }
    qsort(items, (size_t)n, sizeof *items, by_height);
    int32_t pages = pack(items, n);
    if (AT.npages + pages > MAX_PAGES) {
        fw__set_error("fw_atlas_end: demasiadas paginas (max %d)", MAX_PAGES);
        free(items);
        return 0;
    }
    FW_BEFORE_DRAW();
    int32_t made = 0;
    for (int32_t p = 0; p < pages; p++) {
        FwTexture page = fw_texture_create(AT.size, AT.size);
        if (!page) break;
        void *dst_native = fw__texture_native(page);
        B->render->set_target(B->self, dst_native);
        B->render->set_blend(B->self, FW_BLEND_NONE);
        B->render->clear(B->self, FW_RGBA(0, 0, 0, 0));
        for (int32_t i = 0; i < n; i++) {
            Item *it = &items[i];
            if (it->page != p) continue;
            void *src_native = fw__texture_native(it->tex);
            float src[4] = { 0, 0, (float)it->w, (float)it->h };
            float dst[4] = { (float)it->x, (float)it->y, (float)it->w, (float)it->h };
            B->render->texture_blend(B->self, src_native, FW_BLEND_NONE);   /* copia exacta, con su alfa */
            B->render->texture_draw(B->self, src_native, src, dst, 0, 0, 0, FW_FLIP_NONE, FW_WHITE);
        }
        B->render->set_target(B->self, fw__screen_target());
        B->render->set_blend(B->self, fw__blend_mode());
        for (int32_t i = 0; i < n; i++)
            if (items[i].page == p) fw__texture_make_region(items[i].tex, page, items[i].x, items[i].y);
        AT.pages[AT.npages++] = page;
        made++;
    }
    for (int32_t i = 0; i < n; i++)
        if (items[i].page < 0) fw__logf(FW_LOG_WARN, "fw_atlas: una imagen de %dx%d no entra en la pagina de %d: queda suelta",
                                        (int)items[i].w, (int)items[i].h, (int)AT.size);
    free(items);
    AT.npending = 0;
    return made;
}

FW_API int32_t FW_CALL fw_atlas_page_count(void)
{
    FW_CHECK_INIT(0);
    int32_t w = 0;                                   /* las liberadas no cuentan */
    for (int32_t i = 0; i < AT.npages; i++) if (fw_texture_is_valid(AT.pages[i])) AT.pages[w++] = AT.pages[i];
    AT.npages = w;
    return AT.npages;
}

FW_API FwTexture FW_CALL fw_atlas_page(int32_t index)
{
    FW_CHECK_INIT(FW_NONE);
    int32_t n = fw_atlas_page_count();
    return index >= 0 && index < n ? AT.pages[index] : FW_NONE;
}
