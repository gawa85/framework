/*
 * Ejemplo 19 - Entidades, busqueda por zona y tiempo fijo (estilo estrategia)
 *  - 150 unidades como ENTIDADES con etiqueta "unidad" y valores con nombre
 *    ("destino_x", "destino_y").
 *  - Arrastrar con el boton izquierdo: selecciona con un recuadro
 *    (fw_entity_query_rect, rapido aunque haya miles: grilla espacial).
 *  - Boton derecho: las seleccionadas van al lugar en formacion y se
 *    separan entre ellas (fw_entity_query_radius).
 *  - La logica corre a 30 pasos fijos por segundo (fw_set_fixed_step):
 *    la partida es la misma en cualquier PC; el dibujo se suaviza con
 *    fw_entity_render_x/y.
 *  - Mouse en el borde o flechas: mover la camara. F1: depuracion.
 * Novedades: fw_entity_*, fw_set_fixed_step, fw_fixed_update, fw_fixed_delta.
 */
#include <fw/fw.h>
#include <math.h>
#include <stdio.h>

#define MUNDO_W 1600
#define MUNDO_H 1000
#define UNIDADES 150
#define LADO 8

static void mover_unidad(FwEntity e, float dt)
{
    float x = fw_entity_x(e), y = fw_entity_y(e);
    /* ir hacia el destino */
    float tx = fw_entity_get(e, "destino_x"), ty = fw_entity_get(e, "destino_y");
    float d = fw_distance(x, y, tx, ty);
    if (d > 1) {
        float paso = fminf(70 * dt, d);
        x += (tx - x) / d * paso;
        y += (ty - y) / d * paso;
    }
    /* separarse de las vecinas (sin esto se apilan todas en un punto) */
    int n = fw_entity_query_radius(x + LADO / 2, y + LADO / 2, LADO + 1, "unidad");
    for (int i = 0; i < n; i++) {
        FwEntity o = fw_entity_query_result(i);
        if (o == e) continue;
        float ox = fw_entity_x(o), oy = fw_entity_y(o);
        float dd = fw_distance(x, y, ox, oy);
        if (dd < 0.01f) { x += fw_random_float(-1, 1); continue; }
        float empuje = (LADO + 1 - dd) * 0.25f;
        if (empuje > 0) { x += (x - ox) / dd * empuje; y += (y - oy) / dd * empuje; }
    }
    fw_entity_set_position(e, fw_clamp(x, 0, MUNDO_W - LADO), fw_clamp(y, 0, MUNDO_H - LADO));
}

int main(void)
{
    if (!fw_init("19 - Entidades y tiempo fijo", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX);
    fw_set_clear_color(fw_rgb(34, 52, 36));
    fw_set_fixed_step(30);                         /* la logica: 30 pasos por segundo */
    fw_entity_set_cell_size(32);

    for (int i = 0; i < UNIDADES; i++) {
        FwEntity u = fw_entity_create(fw_random_float(100, 500), fw_random_float(100, 400), LADO, LADO);
        fw_entity_add_tag(u, "unidad");
        fw_entity_set(u, "destino_x", fw_entity_x(u));
        fw_entity_set(u, "destino_y", fw_entity_y(u));
    }

    float cam_x = 300, cam_y = 250;
    fw_camera_set_bounds(0, 0, MUNDO_W, MUNDO_H);
    float sel_x = 0, sel_y = 0;
    bool arrastrando = false;
    char texto[96];

    while (fw_frame()) {
        /* Camara: flechas o mouse en el borde (en tiempo real, no en pasos) */
        float vel = 300 * fw_delta(), mx = fw_mouse_x(), my = fw_mouse_y();
        if (fw_is_key_down(FW_KEY_LEFT)  || mx < 6)   cam_x -= vel;
        if (fw_is_key_down(FW_KEY_RIGHT) || mx > 474) cam_x += vel;
        if (fw_is_key_down(FW_KEY_UP)    || my < 6)   cam_y -= vel;
        if (fw_is_key_down(FW_KEY_DOWN)  || my > 264) cam_y += vel;
        cam_x = fw_clamp(cam_x, 240, MUNDO_W - 240);
        cam_y = fw_clamp(cam_y, 135, MUNDO_H - 135);
        fw_camera_set(cam_x, cam_y, 1, 0);
        float wx = fw_screen_to_world_x(mx, my), wy = fw_screen_to_world_y(mx, my);

        /* Seleccion con recuadro */
        if (fw_was_mouse_pressed(FW_MOUSE_LEFT)) { arrastrando = true; sel_x = wx; sel_y = wy; }
        if (arrastrando && fw_was_mouse_released(FW_MOUSE_LEFT)) {
            arrastrando = false;
            for (FwEntity e = fw_entity_next(0, "seleccionada"); e; e = fw_entity_next(e, "seleccionada"))
                fw_entity_remove_tag(e, "seleccionada");
            int n = fw_entity_query_rect(sel_x, sel_y, wx - sel_x, wy - sel_y, "unidad");
            for (int i = 0; i < n; i++) fw_entity_add_tag(fw_entity_query_result(i), "seleccionada");
        }

        /* Orden: ir al lugar, en formacion cuadrada */
        if (fw_was_mouse_pressed(FW_MOUSE_RIGHT)) {
            int total = fw_entity_count("seleccionada"), lado = (int)ceilf(sqrtf((float)total)), i = 0;
            for (FwEntity e = fw_entity_next(0, "seleccionada"); e; e = fw_entity_next(e, "seleccionada"), i++) {
                fw_entity_set(e, "destino_x", wx + (float)(i % lado - lado / 2) * (LADO + 3));
                fw_entity_set(e, "destino_y", wy + (float)(i / lado - lado / 2) * (LADO + 3));
            }
        }

        /* Logica en pasos fijos: 0, 1 o varios por frame */
        while (fw_fixed_update())
            for (FwEntity e = fw_entity_next(0, "unidad"); e; e = fw_entity_next(e, "unidad"))
                mover_unidad(e, fw_fixed_delta());

        /* Dibujo suavizado */
        for (FwEntity e = fw_entity_next(0, "unidad"); e; e = fw_entity_next(e, "unidad")) {
            float x = fw_entity_render_x(e), y = fw_entity_render_y(e);
            fw_fill_rect(x, y, LADO, LADO, fw_rgb(90, 170, 240));
            if (fw_entity_has_tag(e, "seleccionada")) fw_draw_rect(x - 1, y - 1, LADO + 2, LADO + 2, fw_rgb(120, 255, 120));
        }
        if (arrastrando) fw_draw_rect(fminf(sel_x, wx), fminf(sel_y, wy), fabsf(wx - sel_x), fabsf(wy - sel_y), fw_rgb(120, 255, 120));
        fw_draw_rect(0, 0, MUNDO_W, MUNDO_H, fw_rgb(80, 110, 80));

        fw_camera_reset();
        snprintf(texto, sizeof texto, "Seleccionadas %d/%d   paso %lld", fw_entity_count("seleccionada"),
                 fw_entity_count("unidad"), (long long)fw_fixed_tick());
        fw_draw_debug_text(texto, 4, 4, FW_WHITE);
        fw_draw_debug_text("Izq: seleccionar  Der: mover  Borde: camara  F1", 4, 260, fw_rgb(200, 220, 200));
        if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
    }

    fw_shutdown();
    return 0;
}
