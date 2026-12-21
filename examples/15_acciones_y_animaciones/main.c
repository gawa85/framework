/*
 * Ejemplo 15 - Acciones, animaciones con nombre, ayudas de salto y depuracion
 * Demo de cuatro piezas del motor sobre el nivel del ejemplo 13:
 *  - ACCIONES: el codigo pregunta por "saltar" o "derecha", no por teclas;
 *    cada accion junta teclado, joystick y stick. C cambia la tecla de saltar.
 *  - ANIMACIONES con nombre: "quieto", "caminar", "aire".
 *  - AYUDAS DE SALTO: coyote (saltar apenas dejaste el borde), buffer (un
 *    salto apretado justo antes de caer no se pierde) y salto corto al soltar.
 *  - F1: panel de depuracion (cajas de colision y estado de cada modulo).
 * Novedades: fw_action_*, fw_anim_*, fw_body_set_jump_assist / fw_body_jump /
 * fw_body_cut_jump, fw_debug_*.
 */
#include <fw/fw.h>
#include <stdio.h>

int main(void)
{
    if (!fw_init("15 - Acciones y animaciones", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX);
    fw_set_clear_color(fw_rgb(120, 180, 230));

    FwTilemap mapa = fw_tilemap_load("assets/nivel.tmx");
    FwTexture hoja = fw_texture_load("assets/heroe.png");          /* 4 cuadros 16x24 */
    if (!mapa || !hoja) {
        printf("Faltan archivos: %s\n", fw_last_error());
        fw_shutdown();
        return 1;
    }

    /* 1) Acciones: se definen una vez */
    fw_action_bind_key("izquierda", FW_KEY_LEFT);
    fw_action_bind_key("izquierda", FW_KEY_A);
    fw_action_bind_pad("izquierda", FW_PAD_DPAD_LEFT);
    fw_action_bind_axis("izquierda", FW_AXIS_LEFT_X, -1);
    fw_action_bind_key("derecha", FW_KEY_RIGHT);
    fw_action_bind_key("derecha", FW_KEY_D);
    fw_action_bind_pad("derecha", FW_PAD_DPAD_RIGHT);
    fw_action_bind_axis("derecha", FW_AXIS_LEFT_X, +1);
    fw_action_bind_key("saltar", FW_KEY_SPACE);
    fw_action_bind_pad("saltar", FW_PAD_A);

    /* 2) Animaciones con nombre */
    FwAnimator heroe = fw_anim_create(hoja, 16, 24);
    fw_anim_add(heroe, "quieto", 0, 1, 1, FW_TRUE);
    fw_anim_add(heroe, "caminar", 0, 4, 10, FW_TRUE);
    fw_anim_add(heroe, "aire", 1, 1, 1, FW_TRUE);

    /* 3) Cuerpo con ayudas de salto */
    int ini = fw_tilemap_object_find(mapa, "inicio");
    FwBody yo = fw_body_create(fw_tilemap_object_x(mapa, ini), fw_tilemap_object_y(mapa, ini), 10, 20);
    fw_body_set_gravity(yo, 900, 400);
    fw_body_set_tilemap(yo, mapa, fw_tilemap_layer_find(mapa, "suelo"), fw_tilemap_layer_find(mapa, "plataformas"));
    fw_body_set_jump_assist(yo, 0.1f, 0.12f);
    fw_camera_set_bounds(0, 0, (float)fw_tilemap_width(mapa), (float)fw_tilemap_height(mapa));

    int flip = FW_FLIP_NONE, esperando_tecla = 0;

    while (fw_frame()) {
        /* Cambiar la tecla de saltar: la proxima que se apriete */
        if (esperando_tecla) {
            int k = fw_last_key_pressed();
            if (k != FW_KEY_UNKNOWN && k != FW_KEY_C) {
                fw_action_clear("saltar");
                fw_action_bind_key("saltar", k);
                fw_action_bind_pad("saltar", FW_PAD_A);
                esperando_tecla = 0;
            }
        } else if (fw_was_key_pressed(FW_KEY_C)) {
            esperando_tecla = 1;
        }

        /* Moverse y saltar: solo acciones */
        float mover = fw_action_axis("izquierda", "derecha");
        fw_body_set_velocity_x(yo, mover * 110);
        if (mover < 0) flip = FW_FLIP_H;
        if (mover > 0) flip = FW_FLIP_NONE;
        if (fw_action_pressed("saltar")) fw_body_jump(yo, 330);
        if (fw_action_released("saltar")) fw_body_cut_jump(yo, 0.45f);
        if (fw_body_y(yo) > fw_tilemap_height(mapa))
            fw_body_set_position(yo, fw_tilemap_object_x(mapa, ini), fw_tilemap_object_y(mapa, ini));

        /* Animacion segun el estado (no reinicia si no cambia) */
        if (!fw_body_on_floor(yo)) fw_anim_play(heroe, "aire");
        else fw_anim_play(heroe, mover != 0 ? "caminar" : "quieto");

        fw_camera_follow(fw_body_x(yo) + 5, fw_body_y(yo) + 10, 8);
        fw_tilemap_draw(mapa);
        fw_anim_draw(heroe, fw_body_x(yo) - 3, fw_body_y(yo) - 4, flip);

        fw_camera_reset();
        fw_fill_rect(0, 166, 320, 14, fw_rgba(0, 0, 0, 140));
        fw_draw_debug_text(esperando_tecla ? "Apreta la nueva tecla de SALTAR..."
                                           : "F1: depuracion   C: tecla de saltar", 4, 169, FW_WHITE);
        if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
    }

    fw_shutdown();
    return 0;
}
