/*
 * Ejemplo 20 - Datos (JSON) y orden por profundidad
 *  - El mundo (arboles, casas, monedas) sale de assets/mundo.json: se edita
 *    a mano y R lo recarga sin cerrar el juego (contenido por datos).
 *  - F5 guarda la partida y F9 la carga (posicion, monedas, tiempo) en un
 *    .json en la carpeta del usuario.
 *  - Caminando entre los arboles, el personaje pasa por delante o por detras
 *    segun donde tiene los pies: fw_sort_depth(y de los pies).
 * Novedades: fw_data_* y fw_sort_begin / fw_sort_depth / fw_sort_end.
 */
#include <fw/fw.h>
#include <stdio.h>

#define MAX_MONEDAS 32

static FwData mundo;
static bool juntada[MAX_MONEDAS];

static FwColor color_de(const char *nombre)
{
    if (nombre[0] == 'r') return fw_rgb(170, 70, 60);
    if (nombre[0] == 'a') return fw_rgb(70, 100, 170);
    return fw_rgb(150, 150, 150);
}

static void dibujar_arbol(float x, float y)
{
    fw_fill_rect(x - 2, y - 14, 4, 14, fw_rgb(100, 70, 40));
    fw_fill_circle(x, y - 22, 12, fw_rgb(40, 120, 60));
    fw_fill_circle(x - 4, y - 25, 6, fw_rgb(60, 150, 80));
}

int main(void)
{
    if (!fw_init("20 - Datos y profundidad", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX);
    fw_set_clear_color(fw_rgb(90, 140, 70));

    mundo = fw_data_load("assets/mundo.json");
    if (!mundo) { printf("%s\n", fw_last_error()); fw_shutdown(); return 1; }
    char partida[600], mensaje[128] = "";
    snprintf(partida, sizeof partida, "%spartida.json", fw_save_path("fw-ejemplos", "20_datos"));
    float x = (float)fw_data_get_number(mundo, "inicio.x", 100), y = (float)fw_data_get_number(mundo, "inicio.y", 100);
    float tiempo = 0, aviso = 0;
    char camino[64];

    fw_action_bind_key("izq", FW_KEY_LEFT);  fw_action_bind_key("izq", FW_KEY_A);
    fw_action_bind_key("der", FW_KEY_RIGHT); fw_action_bind_key("der", FW_KEY_D);
    fw_action_bind_key("arr", FW_KEY_UP);    fw_action_bind_key("arr", FW_KEY_W);
    fw_action_bind_key("aba", FW_KEY_DOWN);  fw_action_bind_key("aba", FW_KEY_S);
    fw_camera_set_bounds(0, 0, 640, 360);

    while (fw_frame()) {
        float dt = fw_delta();
        tiempo += dt; aviso -= dt;
        x = fw_clamp(x + fw_action_axis("izq", "der") * 80 * dt, 5, 635);
        y = fw_clamp(y + fw_action_axis("arr", "aba") * 80 * dt, 16, 355);
        int total = fw_data_count(mundo, "monedas");
        if (total > MAX_MONEDAS) total = MAX_MONEDAS;
        for (int i = 0; i < total; i++) {
            snprintf(camino, sizeof camino, "monedas[%d].x", i);
            float mx = (float)fw_data_get_number(mundo, camino, 0);
            snprintf(camino, sizeof camino, "monedas[%d].y", i);
            float my = (float)fw_data_get_number(mundo, camino, 0);
            if (!juntada[i] && fw_distance(x, y, mx, my) < 10) juntada[i] = true;
        }

        /* Guardar: un objeto JSON armado con caminos */
        if (fw_was_key_pressed(FW_KEY_F5)) {
            FwData p = fw_data_create();
            fw_data_set_number(p, "jugador.x", x);
            fw_data_set_number(p, "jugador.y", y);
            fw_data_set_number(p, "tiempo", tiempo);
            fw_data_set_list(p, "monedas_juntadas");
            for (int i = 0; i < total; i++) if (juntada[i]) fw_data_set_number(p, "monedas_juntadas[]", i);
            snprintf(mensaje, sizeof mensaje, fw_data_save(p, partida) ? "Partida guardada" : "No se pudo guardar");
            fw_data_free(p);
            aviso = 2;
        }
        /* Cargar */
        if (fw_was_key_pressed(FW_KEY_F9)) {
            FwData p = fw_data_load(partida);
            if (p) {
                x = (float)fw_data_get_number(p, "jugador.x", x);
                y = (float)fw_data_get_number(p, "jugador.y", y);
                tiempo = (float)fw_data_get_number(p, "tiempo", 0);
                for (int i = 0; i < MAX_MONEDAS; i++) juntada[i] = false;
                for (int i = 0; i < fw_data_count(p, "monedas_juntadas"); i++) {
                    snprintf(camino, sizeof camino, "monedas_juntadas[%d]", i);
                    int k = (int)fw_data_get_number(p, camino, -1);
                    if (k >= 0 && k < MAX_MONEDAS) juntada[k] = true;
                }
                fw_data_free(p);
                snprintf(mensaje, sizeof mensaje, "Partida cargada");
            } else {
                snprintf(mensaje, sizeof mensaje, "Todavia no hay partida guardada");
            }
            aviso = 2;
        }
        /* Recargar el contenido */
        if (fw_was_key_pressed(FW_KEY_R)) {
            FwData nuevo = fw_data_load("assets/mundo.json");
            if (nuevo) { fw_data_free(mundo); mundo = nuevo; snprintf(mensaje, sizeof mensaje, "mundo.json recargado"); }
            else snprintf(mensaje, sizeof mensaje, "%.100s", fw_last_error());
            aviso = 3;
        }

        fw_camera_follow(x, y, 6);
        fw_sort_begin();                              /* todo lo de aca se ordena por profundidad */
        for (int i = 0; i < fw_data_count(mundo, "casas"); i++) {
            snprintf(camino, sizeof camino, "casas[%d]", i);
            char k[80];
            #define CASA(campo) (snprintf(k, sizeof k, "%s.%s", camino, campo), (float)fw_data_get_number(mundo, k, 0))
            float cx = CASA("x"), cy = CASA("y"), cw = CASA("w"), ch = CASA("h");
            snprintf(k, sizeof k, "%s.color", camino);
            fw_sort_depth(cy + ch);                   /* la base de la casa */
            fw_fill_rect(cx, cy, cw, ch, color_de(fw_data_get_text(mundo, k, "")));
            fw_fill_triangle(cx - 4, cy, cx + cw / 2, cy - 18, cx + cw + 4, cy, fw_rgb(90, 50, 40));
            fw_fill_rect(cx + cw / 2 - 5, cy + ch - 14, 10, 14, fw_rgb(60, 40, 30));
        }
        for (int i = 0; i < fw_data_count(mundo, "arboles"); i++) {
            snprintf(camino, sizeof camino, "arboles[%d].x", i);
            float ax = (float)fw_data_get_number(mundo, camino, 0);
            snprintf(camino, sizeof camino, "arboles[%d].y", i);
            float ay = (float)fw_data_get_number(mundo, camino, 0);
            fw_sort_depth(ay);                        /* los pies del arbol */
            dibujar_arbol(ax, ay);
        }
        for (int i = 0; i < total; i++) {
            if (juntada[i]) continue;
            snprintf(camino, sizeof camino, "monedas[%d].x", i);
            float mx = (float)fw_data_get_number(mundo, camino, 0);
            snprintf(camino, sizeof camino, "monedas[%d].y", i);
            float my = (float)fw_data_get_number(mundo, camino, 0);
            fw_sort_depth(my);
            fw_fill_circle(mx, my - 3, 3, fw_rgb(250, 210, 60));
        }
        fw_sort_depth(y);                             /* los pies del personaje */
        fw_fill_rect(x - 5, y - 14, 10, 14, fw_rgb(60, 80, 200));
        fw_fill_circle(x, y - 17, 4, fw_rgb(240, 200, 160));
        fw_sort_end();

        fw_camera_reset();
        int n = 0;
        for (int i = 0; i < total; i++) n += juntada[i];
        char hud[96];
        snprintf(hud, sizeof hud, "Monedas %d/%d   %.0f s", n, total, tiempo);
        fw_draw_debug_text(hud, 4, 4, FW_WHITE);
        fw_draw_debug_text("F5 guardar  F9 cargar  R recargar mundo", 4, 170, fw_rgb(230, 240, 220));
        if (aviso > 0) fw_draw_debug_text(mensaje, 4, 16, FW_YELLOW);
        if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
    }

    fw_shutdown();
    return 0;
}
