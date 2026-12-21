/* fw_files.c - Rutas y archivos de texto (para guardar records, opciones...). */
#include "fw_internal.h"
#include <stdlib.h>
#include <string.h>

static char  g_base[1024], g_save[1024];
static char *g_text;                       /* ultimo fw_file_read_text */

static bool files_init(void) { g_base[0] = g_save[0] = '\0'; g_text = NULL; return true; }
static void files_shutdown(void) { free(g_text); g_text = NULL; }

const FwSubsystem fw__files_subsystem = {
    .name = "files",
    .init = files_init,
    .shutdown = files_shutdown,
};

#define B (fw__ctx.backend)

FW_API const char *FW_CALL fw_base_path(void)
{
    FW_CHECK_INIT("");
    if (!B->platform->base_path(B->self, g_base, sizeof g_base)) g_base[0] = '\0';
    return g_base;
}

FW_API const char *FW_CALL fw_save_path(const char *org, const char *app)
{
    FW_CHECK_INIT("");
    if (!org || !*org || !app || !*app) {
        fw__set_error("fw_save_path: org y app no pueden estar vacios");
        return "";
    }
    if (!B->platform->pref_path(B->self, org, app, g_save, sizeof g_save)) g_save[0] = '\0';
    return g_save;
}

FW_API FwBool FW_CALL fw_file_exists(const char *path)
{
    FW_CHECK_INIT(FW_FALSE);
    return path && *path && B->platform->file_exists(B->self, path);
}

FW_API const char *FW_CALL fw_file_read_text(const char *path)
{
    FW_CHECK_INIT("");
    free(g_text);
    g_text = NULL;
    if (!path || !*path) { fw__set_error("fw_file_read_text: ruta vacia"); return ""; }
    size_t size = 0;
    void *data = B->platform->load_file(B->self, path, &size);
    if (!data) return "";
    g_text = malloc(size + 1);
    if (g_text) {
        memcpy(g_text, data, size);
        g_text[size] = '\0';
    }
    B->platform->free_file(B->self, data);
    return g_text ? g_text : "";
}

FW_API FwBool FW_CALL fw_file_write_text(const char *path, const char *text)
{
    FW_CHECK_INIT(FW_FALSE);
    if (!path || !*path) { fw__set_error("fw_file_write_text: ruta vacia"); return FW_FALSE; }
    if (!text) text = "";
    return B->platform->save_file(B->self, path, text, strlen(text));
}
