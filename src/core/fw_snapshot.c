/* fw_snapshot.c - Pruebas visuales (fw_snapshot.h).
 * Lee lo dibujado del backend (read_pixels), la referencia con image_decode
 * (por fw__file_load: sirve desde un paquete) y compara pixel a pixel. */
#include "fw_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define B (fw__ctx.backend)

static struct { int32_t x, y, w, h, max_delta; } D;

static bool supported(const char *fn)
{
    if (B->render->read_pixels && B->render->image_decode && B->render->image_save) return true;
    fw__set_error("%s: el backend no puede leer la pantalla", fn);
    return false;
}

FW_API FwBool FW_CALL fw_snapshot_save(const char *path)
{
    FW_CHECK_INIT(FW_FALSE);
    if (!path || !*path) { fw__set_error("fw_snapshot_save: ruta vacia"); return FW_FALSE; }
    if (!supported(__func__)) return FW_FALSE;
    int32_t w, h;
    uint32_t *px = B->render->read_pixels(B->self, &w, &h);
    if (!px) return FW_FALSE;
    FwBool ok = B->render->image_save(B->self, path, px, w, h);
    free(px);
    return ok;
}

static int32_t channel_delta(uint32_t a, uint32_t b)
{
    int32_t m = 0;
    for (int s = 8; s < 32; s += 8) {                       /* R, G y B (el alfa no cuenta) */
        int32_t d = (int32_t)((a >> s) & 255) - (int32_t)((b >> s) & 255);
        if (d < 0) d = -d;
        if (d > m) m = d;
    }
    return m;
}

FW_API int32_t FW_CALL fw_snapshot_compare(const char *ref_path, int32_t tolerance, const char *diff_path)
{
    FW_CHECK_INIT(-1);
    memset(&D, 0, sizeof D);
    if (!ref_path || !*ref_path) { fw__set_error("fw_snapshot_compare: ruta vacia"); return -1; }
    if (!supported(__func__)) return -1;
    size_t size = 0;
    void *bytes = fw__file_load(ref_path, &size);
    if (!bytes) { fw__set_error("fw_snapshot_compare: no se pudo leer '%s'", ref_path); return -1; }
    int32_t rw, rh, w, h;
    uint32_t *ref = B->render->image_decode(B->self, bytes, (int32_t)size, &rw, &rh);
    fw__file_free(bytes);
    if (!ref) return -1;
    uint32_t *cur = B->render->read_pixels(B->self, &w, &h);
    if (!cur) { free(ref); return -1; }
    if (w != rw || h != rh) {
        fw__set_error("fw_snapshot_compare: la referencia es de %dx%d y la pantalla de %dx%d", (int)rw, (int)rh,
                      (int)w, (int)h);
        free(ref);
        free(cur);
        return -1;
    }
    int32_t count = 0, x0 = w, y0 = h, x1 = -1, y1 = -1;
    for (int32_t y = 0; y < h; y++)
        for (int32_t x = 0; x < w; x++) {
            size_t i = (size_t)y * (size_t)w + (size_t)x;
            int32_t d = channel_delta(cur[i], ref[i]);
            if (d > D.max_delta) D.max_delta = d;
            bool differs = d > tolerance;
            if (differs) {
                count++;
                if (x < x0) x0 = x;
                if (y < y0) y0 = y;
                if (x > x1) x1 = x;
                if (y > y1) y1 = y;
            }
            if (diff_path && *diff_path) {                  /* la imagen de diferencias, en el lugar */
                uint32_t c = cur[i];
                uint32_t gray = (((c >> 24) & 255) + ((c >> 16) & 255) + ((c >> 8) & 255)) / 9 + 20;
                ref[i] = differs ? 0xFF00FFFFu : (gray << 24) | (gray << 16) | (gray << 8) | 255u;
            }
        }
    if (count) { D.x = x0; D.y = y0; D.w = x1 - x0 + 1; D.h = y1 - y0 + 1; }
    if (diff_path && *diff_path && !B->render->image_save(B->self, diff_path, ref, w, h)) count = -1;
    free(ref);
    free(cur);
    return count;
}

FW_API int32_t FW_CALL fw_snapshot_diff_x(void)     { FW_CHECK_INIT(0); return D.x; }
FW_API int32_t FW_CALL fw_snapshot_diff_y(void)     { FW_CHECK_INIT(0); return D.y; }
FW_API int32_t FW_CALL fw_snapshot_diff_w(void)     { FW_CHECK_INIT(0); return D.w; }
FW_API int32_t FW_CALL fw_snapshot_diff_h(void)     { FW_CHECK_INIT(0); return D.h; }
FW_API int32_t FW_CALL fw_snapshot_max_delta(void)  { FW_CHECK_INIT(0); return D.max_delta; }

/* Al llegar a FW_MAX_FRAMES (fw_core.c): FW_COMPARE / FW_SCREENSHOT */
void fw__snapshot_at_exit(const char *screenshot)
{
    const char *ref = getenv("FW_COMPARE");
    if (ref && *ref) {
        const char *tol = getenv("FW_COMPARE_TOLERANCE");
        const char *diff = getenv("FW_COMPARE_DIFF");
        char diff_path[600];
        if (diff && *diff) snprintf(diff_path, sizeof diff_path, "%s", diff);
        else snprintf(diff_path, sizeof diff_path, "%s.diff.png", ref);
        int32_t n = fw_snapshot_compare(ref, tol ? atoi(tol) : 0, diff_path);
        if (n == 0) { printf("FW_COMPARE %s: IGUAL\n", ref); remove(diff_path); }
        else if (n > 0) printf("FW_COMPARE %s: DISTINTO %d pixeles (max %d) en %d,%d %dx%d -> %s\n", ref, (int)n,
                               (int)D.max_delta, (int)D.x, (int)D.y, (int)D.w, (int)D.h, diff_path);
        else printf("FW_COMPARE %s: ERROR %s\n", ref, fw_last_error());
        fflush(stdout);
    }
    if (!screenshot || !*screenshot) return;
    size_t n = strlen(screenshot);
    if (n > 4 && strcmp(screenshot + n - 4, ".png") == 0 && B->render->read_pixels) fw_snapshot_save(screenshot);
    else fw_save_screenshot(screenshot);
}
