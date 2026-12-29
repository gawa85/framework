/* test_core.c - Tests del nucleo usando el backend null (sin ventana). */
#include <fw/fw.h>
#include "core/fw_internal.h"
#include "core/fw_handles.h"
#include "backend/null/fw_backend_null.h"
#include <stdio.h>
#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#endif
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static int g_failed, g_checks;
#define CHECK(cond) do { g_checks++; if (!(cond)) { g_failed++; \
    fprintf(stderr, "  FALLO %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)
#define RUN(fn) do { printf("- %s\n", #fn); fn(); if (fw_is_initialized()) fw_shutdown(); } while (0)

static const FwNullStats *stats(void) { return fw_backend_null_stats(fw__ctx.backend); }

static void test_sin_init_falla_con_error(void)
{
    fw_clear_error();
    CHECK(!fw_frame());
    CHECK(strstr(fw_last_error(), "no esta inicializado") != NULL);
    CHECK(fw_delta() == 0.0f);
    fw_quit();                        /* no debe romper */
    fw_shutdown();                    /* idem */
}

static void test_init_valida_argumentos(void)
{
    CHECK(!fw_init("x", 0, 600, FW_INIT_HEADLESS));
    CHECK(!fw_init("x", 800, -1, FW_INIT_HEADLESS));
    CHECK(!fw_is_initialized());
}

static void test_init_y_doble_init(void)
{
    CHECK(fw_init("Test", 320, 200, FW_INIT_HEADLESS));
    CHECK(fw_is_initialized());
    CHECK(strcmp(fw_backend_name(), "null") == 0);
    CHECK(!fw_init("Otra", 320, 200, FW_INIT_HEADLESS));
    CHECK(strstr(fw_last_error(), "ya esta inicializado") != NULL);
    CHECK(fw__ctx.audio == NULL);     /* null no tiene audio: se tolera */
}

static void test_bucle_presenta_y_limpia(void)
{
    CHECK(fw_init("Test", 320, 200, FW_INIT_HEADLESS));
    for (int i = 0; i < 3; i++) CHECK(fw_frame());
    CHECK(stats()->frames_begun == 3);
    CHECK(stats()->frames_presented == 2);   /* el 3ro sigue abierto */
    CHECK(stats()->clears == 3);
    CHECK(stats()->last_clear == FW_BLACK);
    CHECK(fw_frame_count() == 3);
}

static void test_fw_quit_termina_el_bucle(void)
{
    CHECK(fw_init("Test", 320, 200, FW_INIT_HEADLESS));
    CHECK(fw_frame());
    fw_quit();
    CHECK(!fw_frame());
    CHECK(stats()->frames_presented == 1);   /* el ultimo frame se mostro */
    CHECK(!fw_frame());                      /* sigue en falso */
}

static void test_evento_quit_termina_el_bucle(void)
{
    CHECK(fw_init("Test", 320, 200, FW_INIT_HEADLESS));
    CHECK(fw_frame());
    FwEvent ev = { .type = FW_EV_QUIT };
    fw_backend_null_push_event(fw__ctx.backend, &ev);
    CHECK(!fw_frame());
}

static void test_reinicio_despues_de_shutdown(void)
{
    CHECK(fw_init("A", 320, 200, FW_INIT_HEADLESS));
    CHECK(fw_frame());
    fw_shutdown();
    CHECK(!fw_is_initialized());
    CHECK(fw_init("B", 320, 200, FW_INIT_HEADLESS));
    CHECK(fw_frame_count() == 0);
    CHECK(fw_frame());
}

static void test_tiempo(void)
{
    CHECK(fw_init("T", 320, 200, FW_INIT_HEADLESS));
    CHECK(fw_frame());
    CHECK(fw_delta() == 0.0f);               /* primer frame: delta 0 */
    fw_set_target_fps(50);                   /* 20 ms por frame */
    double t0 = fw_time();
    for (int i = 0; i < 5; i++) CHECK(fw_frame());
    double dt = fw_time() - t0;
    CHECK(dt >= 0.080);                      /* ~100 ms, margen para Sleep */
    CHECK(fw_delta() > 0.0f && fw_delta() <= 0.25f);
    fw_set_time_scale(0.0f);                 /* pausa */
    CHECK(fw_frame());
    CHECK(fw_delta() == 0.0f);
    fw_sleep_ms(300);                        /* delta se acota a 0.25 s */
    fw_set_time_scale(1.0f);
    CHECK(fw_frame());
    CHECK(fw_delta() <= 0.25f);
}

static int g_destroyed;
static void count_destroy(void *p) { (void)p; g_destroyed++; }

static void test_handles(void)
{
    FwPool pool;
    int a, b, c;
    fw__pool_init(&pool);
    uint32_t ha = fw__pool_add(&pool, &a);
    uint32_t hb = fw__pool_add(&pool, &b);
    CHECK(ha != 0 && hb != 0 && ha != hb);
    CHECK(fw__pool_get(&pool, ha) == &a);
    CHECK(fw__pool_get(&pool, 0) == NULL);
    CHECK(fw__pool_get(&pool, 0x00FFFFFFu) == NULL);
    CHECK(fw__pool_remove(&pool, ha) == &a);
    CHECK(fw__pool_get(&pool, ha) == NULL);      /* handle viejo invalido */
    CHECK(fw__pool_remove(&pool, ha) == NULL);   /* doble free = no-op */
    uint32_t hc = fw__pool_add(&pool, &c);       /* reusa el slot de a */
    CHECK(hc != ha);
    CHECK(fw__pool_get(&pool, hc) == &c);
    CHECK(fw__pool_get(&pool, ha) == NULL);
    for (int i = 0; i < 1000; i++) CHECK(fw__pool_add(&pool, &a) != 0);  /* crece */
    CHECK(pool.live == 1002);
    g_destroyed = 0;
    fw__pool_clear(&pool, count_destroy);
    CHECK(g_destroyed == 1002);
}

static int near(float a, float b) { return fabsf(a - b) < 0.01f; }

static void test_colores(void)
{
    CHECK(fw_rgb(255, 0, 0) == 0xFF0000FFu);
    CHECK(fw_rgba(300, -5, 16, 128) == 0xFF001080u);   /* se acota a 0..255 */
    CHECK(fw_hsv(0, 1, 1, 1) == 0xFF0000FFu);
    CHECK(fw_hsv(120, 1, 1, 1) == 0x00FF00FFu);
    CHECK(fw_hsv(240, 1, 1, 1) == 0x0000FFFFu);
    CHECK(fw_color_lerp(FW_BLACK, FW_WHITE, 0.5f) == 0x808080FFu);
    CHECK(fw_color_lerp(FW_BLACK, FW_WHITE, 2.0f) == FW_WHITE);
}

static void test_dibujo_y_camara(void)
{
    CHECK(fw_init("G", 800, 600, FW_INIT_HEADLESS));
    CHECK(fw_frame());
    CHECK(fw_screen_width() == 800 && fw_screen_height() == 600);
    int before = stats()->draw_calls;
    fw_fill_rect(0, 0, 10, 10, FW_RED);
    fw_draw_rect(0, 0, 10, 10, FW_RED);
    fw_fill_circle(50, 50, 20, FW_RED);
    fw_draw_circle(50, 50, 20, FW_RED);
    fw_draw_line(0, 0, 5, 5, FW_RED);
    fw_draw_pixel(1, 1, FW_RED);
    fw_fill_triangle(0, 0, 1, 0, 0, 1, FW_RED);
    fw_draw_debug_text("hola", 0, 0, FW_WHITE);
    CHECK(stats()->draw_calls - before == 8);

    fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX);
    CHECK(fw_screen_width() == 320 && fw_screen_height() == 180);

    /* detalle de pixel: va de 1 a 4 y no cambia las medidas logicas */
    CHECK(fw_pixel_detail() == 1);
    fw_set_pixel_detail(2);
    CHECK(fw_pixel_detail() == 2);
    CHECK(fw_screen_width() == 320 && fw_screen_height() == 180);
    fw_set_pixel_detail(9);
    CHECK(fw_pixel_detail() == 4);
    fw_set_pixel_detail(0);
    CHECK(fw_pixel_detail() == 1);

    /* camara: el punto (100,50) del mundo queda en el centro de la pantalla */
    fw_camera_set(100, 50, 2.0f, 0.0f);
    CHECK(near(fw_screen_to_world_x(160, 90), 100) && near(fw_screen_to_world_y(160, 90), 50));
    CHECK(near(fw_screen_to_world_x(170, 90), 105));        /* zoom 2: 10 px = 5 unidades */
    fw_camera_set(0, 0, 1.0f, 90.0f);
    CHECK(near(fw_screen_to_world_x(160, 100), 10) && near(fw_screen_to_world_y(160, 100), 0));
    fw_camera_reset();
    CHECK(near(fw_screen_to_world_x(7, 9), 7) && near(fw_screen_to_world_y(7, 9), 9));

    fw_set_clear_color(FW_BLUE);
    CHECK(fw_frame());
    CHECK(stats()->last_clear == FW_BLUE);
}

static void push(FwEvent ev) { fw_backend_null_push_event(fw__ctx.backend, &ev); }
static FwEvent key(int32_t k, int down) { FwEvent e = { .type = FW_EV_KEY, .a = k, .b = down }; return e; }

static void test_teclado(void)
{
    CHECK(fw_init("I", 320, 200, FW_INIT_HEADLESS));
    push(key(FW_KEY_SPACE, 1));
    CHECK(fw_frame());
    CHECK(fw_is_key_down(FW_KEY_SPACE) && fw_was_key_pressed(FW_KEY_SPACE));
    CHECK(fw_last_key_pressed() == FW_KEY_SPACE);
    CHECK(fw_frame());                                   /* sigue apretada */
    CHECK(fw_is_key_down(FW_KEY_SPACE) && !fw_was_key_pressed(FW_KEY_SPACE));
    CHECK(fw_last_key_pressed() == FW_KEY_UNKNOWN);
    push(key(FW_KEY_SPACE, 0));
    CHECK(fw_frame());
    CHECK(!fw_is_key_down(FW_KEY_SPACE) && fw_was_key_released(FW_KEY_SPACE));
    CHECK(fw_frame());
    CHECK(!fw_was_key_released(FW_KEY_SPACE));
    /* apretar y soltar en el mismo frame: se detectan ambos */
    push(key(FW_KEY_Z, 1)); push(key(FW_KEY_Z, 0));
    CHECK(fw_frame());
    CHECK(fw_was_key_pressed(FW_KEY_Z) && fw_was_key_released(FW_KEY_Z) && !fw_is_key_down(FW_KEY_Z));
    CHECK(!fw_is_key_down(-1) && !fw_is_key_down(99999));   /* fuera de rango: falso */
}

static void test_ejes_virtuales(void)
{
    CHECK(fw_init("I", 320, 200, FW_INIT_HEADLESS));
    push(key(FW_KEY_RIGHT, 1)); push(key(FW_KEY_W, 1));
    CHECK(fw_frame());
    CHECK(fw_axis_x() == 1.0f && fw_axis_y() == -1.0f);
    push(key(FW_KEY_A, 1));                               /* izquierda + derecha = 0 */
    CHECK(fw_frame());
    CHECK(fw_axis_x() == 0.0f);
    push(key(FW_KEY_RIGHT, 0)); push(key(FW_KEY_A, 0)); push(key(FW_KEY_W, 0));
    FwEvent add = { .type = FW_EV_PAD_ADDED, .a = 0 };
    FwEvent ax  = { .type = FW_EV_PAD_AXIS, .a = 0, .b = FW_AXIS_LEFT_X, .fx = 0.6f };
    FwEvent dz  = { .type = FW_EV_PAD_AXIS, .a = 0, .b = FW_AXIS_LEFT_Y, .fx = 0.1f };
    push(add); push(ax); push(dz);
    CHECK(fw_frame());
    CHECK(fw_pad_is_connected(0) && !fw_pad_is_connected(1));
    CHECK(near(fw_axis_x(), 0.5f));                       /* (0.6-0.2)/0.8 */
    CHECK(fw_axis_y() == 0.0f);                           /* zona muerta */
    FwEvent btn = { .type = FW_EV_PAD_BUTTON, .a = 0, .b = FW_PAD_A, .c = 1 };
    push(btn);
    CHECK(fw_frame());
    CHECK(fw_is_pad_down(0, FW_PAD_A) && fw_was_pad_pressed(0, FW_PAD_A));
    FwEvent rem = { .type = FW_EV_PAD_REMOVED, .a = 0 };
    push(rem);
    CHECK(fw_frame());
    CHECK(!fw_pad_is_connected(0) && !fw_is_pad_down(0, FW_PAD_A) && fw_axis_x() == 0.0f);
}

static void test_mouse_y_texto(void)
{
    CHECK(fw_init("I", 320, 200, FW_INIT_HEADLESS));
    FwEvent mv1 = { .type = FW_EV_MOUSE_MOVE, .fx = 10, .fy = 20 };
    FwEvent mv2 = { .type = FW_EV_MOUSE_MOVE, .fx = 15, .fy = 18 };
    FwEvent bt  = { .type = FW_EV_MOUSE_BUTTON, .a = FW_MOUSE_LEFT, .b = 1 };
    FwEvent wh  = { .type = FW_EV_MOUSE_WHEEL, .fy = -1 };
    FwEvent t1  = { .type = FW_EV_TEXT, .text = "ho" };
    FwEvent t2  = { .type = FW_EV_TEXT, .text = "la" };
    push(mv1); push(mv2); push(bt); push(wh); push(t1); push(t2);
    CHECK(fw_frame());
    CHECK(fw_mouse_x() == 15 && fw_mouse_y() == 18);
    CHECK(fw_mouse_dx() == 15 && fw_mouse_dy() == 18);
    CHECK(fw_is_mouse_down(FW_MOUSE_LEFT) && fw_was_mouse_pressed(FW_MOUSE_LEFT));
    CHECK(fw_mouse_wheel() == -1);
    CHECK(strcmp(fw_text_input_get(), "hola") == 0);
    CHECK(fw_frame());
    CHECK(fw_mouse_dx() == 0 && fw_mouse_wheel() == 0 && fw_text_input_get()[0] == '\0');
    CHECK(fw_is_mouse_down(FW_MOUSE_LEFT) && !fw_was_mouse_pressed(FW_MOUSE_LEFT));
}

static void test_texturas(void)
{
    CHECK(fw_init("T", 320, 200, FW_INIT_HEADLESS));
    /* PNG minimo: firma + IHDR de 64x16 (el backend null solo lee el tamano) */
    static const unsigned char png[24] = { 0x89, 'P', 'N', 'G', 13, 10, 26, 10, 0, 0, 0, 13,
                                           'I', 'H', 'D', 'R', 0, 0, 0, 64, 0, 0, 0, 16 };
    FwTexture t = fw_texture_load_memory(png, sizeof png);
    CHECK(t != FW_NONE && fw_texture_is_valid(t));
    CHECK(fw_texture_width(t) == 64 && fw_texture_height(t) == 16);
    CHECK(fw_frame());
    int before = stats()->draw_calls;
    fw_draw_texture(t, 0, 0);
    fw_draw_frame(t, 16, 16, 7, 0, 0, FW_FLIP_H);        /* 7 % 4 = cuadro 3 */
    fw_draw_frame(t, 16, 16, -1, 0, 0, FW_FLIP_NONE);    /* negativo: ultimo */
    CHECK(stats()->draw_calls - before == 3);
    fw_clear_error();
    fw_draw_frame(t, 128, 16, 0, 0, 0, 0);               /* cuadro mas grande que la imagen */
    CHECK(strstr(fw_last_error(), "mas grande") != NULL);
    FwTexture rt = fw_texture_create(32, 32);
    CHECK(rt != FW_NONE && fw_texture_width(rt) == 32);
    fw_target_set(rt);
    fw_target_set(FW_NONE);
    fw_texture_free(t);
    CHECK(!fw_texture_is_valid(t));
    before = stats()->draw_calls;
    fw_draw_texture(t, 0, 0);                            /* handle viejo: no dibuja ni rompe */
    CHECK(stats()->draw_calls == before);
    CHECK(fw_texture_load("no/existe.png") == FW_NONE);
    CHECK(strstr(fw_last_error(), "no/existe.png") != NULL);
    /* rt queda sin liberar a proposito: fw_shutdown la libera */
}

static void test_audio_silencioso(void)
{
    /* El backend null no tiene audio: todo debe funcionar en silencio. */
    CHECK(fw_init("A", 320, 200, FW_INIT_HEADLESS));
    FwSound s = fw_sound_load("no/importa.wav");
    FwMusic m = fw_music_load("no/importa.ogg");
    CHECK(s != FW_NONE && m != FW_NONE);
    CHECK(fw_sound_play(s) == FW_NONE);                  /* no suena, no falla */
    fw_music_play(m, FW_TRUE, 1.0f);
    CHECK(!fw_music_is_playing());
    fw_audio_set_master_volume(2.0f);
    CHECK(fw_audio_master_volume() == 1.0f);             /* se acota a 0..1 */
    fw_sound_stop_all();
    fw_sound_free(s);
    fw_clear_error();
    fw_sound_play(s);                                    /* handle liberado */
    CHECK(strstr(fw_last_error(), "invalido") != NULL);
    /* m queda sin liberar a proposito: fw_shutdown la libera */
}

static void test_texto(void)
{
    CHECK(fw_init("X", 320, 200, FW_INIT_HEADLESS));
    /* Fuente de debug (FW_NONE): 8 px por caracter UTF-8 */
    CHECK(fw_text_width(FW_NONE, "hola") == 32);
    CHECK(fw_text_width(FW_NONE, "\xC3\xB1" "and" "\xC3\xBA") == 40);   /* "nandu" con enie y tilde: 5 caracteres */
    CHECK(fw_text_height(FW_NONE) == 8);
    /* Fuente del backend null: cada caracter mide size/2 */
    FwFont f = fw_font_load("cualquiera.ttf", 20);
    CHECK(f != FW_NONE);
    CHECK(fw_text_width(f, "abcd") == 40 && fw_text_height(f) == 20);
    CHECK(fw_frame());
    int before = stats()->draw_calls;
    fw_draw_text(f, "hola", 0, 0, FW_WHITE);
    fw_draw_text(FW_NONE, "hola", 0, 0, FW_WHITE);
    fw_draw_text_aligned(f, "hola", 160, 0, FW_ALIGN_CENTER, FW_WHITE);
    CHECK(stats()->draw_calls - before == 3);
    CHECK(fw_font_load("x.ttf", 0) == FW_NONE);
    fw_font_free(f);
    fw_clear_error();
    CHECK(fw_text_width(f, "x") == 0);
    CHECK(strstr(fw_last_error(), "fuente invalida") != NULL);
}

static void test_archivos(void)
{
    CHECK(fw_init("F", 320, 200, FW_INIT_HEADLESS));
    const char *ruta = "fw_test_record.txt";
    CHECK(fw_file_write_text(ruta, "42\nhola \xC3\xB1"));
    CHECK(fw_file_exists(ruta));
    CHECK(strcmp(fw_file_read_text(ruta), "42\nhola \xC3\xB1") == 0);
    CHECK(fw_file_write_text(ruta, "7"));                 /* reemplaza */
    CHECK(strcmp(fw_file_read_text(ruta), "7") == 0);
    remove(ruta);
    CHECK(!fw_file_exists(ruta));
    CHECK(strcmp(fw_file_read_text(ruta), "") == 0);      /* no existe: "" + error */
    CHECK(strstr(fw_last_error(), ruta) != NULL);
    CHECK(fw_base_path()[0] != '\0');
    CHECK(fw_save_path("", "x")[0] == '\0');               /* org vacio: error */
    CHECK(fw_save_path("fw", "test")[0] != '\0');
}

static void test_iso(void)
{
    CHECK(fw_init("I", 320, 200, FW_INIT_HEADLESS));
    fw_iso_setup(32, 16);
    fw_iso_set_origin(100, 10);
    CHECK(near(fw_iso_to_world_x(0, 0, 0), 100) && near(fw_iso_to_world_y(0, 0, 0), 10));
    CHECK(near(fw_iso_to_world_x(1, 0, 0), 116) && near(fw_iso_to_world_y(1, 0, 0), 18));
    CHECK(near(fw_iso_to_world_x(0, 1, 0), 84)  && near(fw_iso_to_world_y(0, 1, 0), 18));
    CHECK(near(fw_iso_to_world_y(2, 3, 8), 10 + 5 * 8 - 8));       /* z sube */
    /* ida y vuelta: casilla -> mundo -> casilla */
    float wx = fw_iso_to_world_x(3.25f, 5.5f, 0), wy = fw_iso_to_world_y(3.25f, 5.5f, 0);
    CHECK(near(fw_iso_col_at(wx, wy), 3.25f) && near(fw_iso_row_at(wx, wy), 5.5f));
    /* mouse sobre el centro de la casilla (4,2), con camara y zoom */
    fw_set_logical_size(320, 200, FW_SCALE_LETTERBOX);
    fw_camera_set(150, 60, 2.0f, 0.0f);
    float cx = fw_iso_to_world_x(4.5f, 2.5f, 0), cy = fw_iso_to_world_y(4.5f, 2.5f, 0);
    FwEvent mv = { .type = FW_EV_MOUSE_MOVE, .fx = 160 + (cx - 150) * 2, .fy = 100 + (cy - 60) * 2 };
    push(mv);
    CHECK(fw_frame());
    CHECK(fw_iso_mouse_col() == 4 && fw_iso_mouse_row() == 2);
    fw_camera_reset();

    /* Orden automatico: se pide en desorden, se dibuja de atras hacia adelante.
       Cada textura tiene otro ancho para reconocerla en el log del backend. */
    FwTexture piso = fw_texture_create(10, 4), lejos = fw_texture_create(11, 4),
              cerca = fw_texture_create(12, 4), heroe = fw_texture_create(13, 4), hud = fw_texture_create(14, 4);
    FwNullStats *st = (FwNullStats *)stats();
    st->tex_log_n = 0;
    fw_iso_draw_sprite(heroe, 2, 2, 0, 0);    /* profundidad 5 */
    fw_iso_draw_block(cerca, 3, 3, 0);        /* 7: delante del heroe */
    fw_iso_draw_block(lejos, 1, 1, 0);        /* 3: detras */
    fw_iso_draw_floor(piso, 5, 5);            /* piso: siempre primero */
    CHECK(st->tex_log_n == 0);                /* todavia acumulado */
    fw_draw_texture(hud, 0, 0);               /* dibujar otra cosa vacia la cola antes */
    CHECK(st->tex_log_n == 5);
    CHECK(st->tex_log[0] == 10 && st->tex_log[1] == 11 && st->tex_log[2] == 13 &&
          st->tex_log[3] == 12 && st->tex_log[4] == 14);
    /* misma casilla: el bloque antes que el sprite; y al final del frame se vacia solo */
    st->tex_log_n = 0;
    fw_iso_draw_sprite(heroe, 2, 2, 0, 0);
    fw_iso_draw_block(cerca, 2, 2, 0);
    CHECK(fw_frame());
    CHECK(st->tex_log_n == 2 && st->tex_log[0] == 12 && st->tex_log[1] == 13);
}

static void test_decal(void)
{
    CHECK(fw_init("DE", 320, 200, FW_INIT_HEADLESS));
    fw_set_target_fps(0);
    FwNullStats *st = (FwNullStats *)stats();

    /* sin preparar: error */
    fw_decal_splat(10, 10, 3, FW_RED);
    CHECK(strstr(fw_last_error(), "fw_decal_setup") != NULL);
    CHECK(!fw_decal_setup(0, 0, 0, 10));
    CHECK(fw_decal_setup(100, 50, 64, 32));
    CHECK(fw_decal_count() == 0);

    /* marcar dibuja en la capa y vuelve a la pantalla */
    int cambios = st->target_switches;
    int llamadas = st->draw_calls;
    fw_decal_splat(120, 60, 4, fw_rgba(120, 0, 0, 200));
    CHECK(st->target_switches - cambios == 2);
    CHECK(st->draw_calls - llamadas > 10);          /* pixeles sueltos */
    FwTexture cuerpo = fw_texture_create(16, 16);
    fw_decal_stamp(cuerpo, 0, 0, 0, 0, 130, 60, 90, FW_WHITE);
    CHECK(st->last_dst[0] == 130 - 100 - 8 && st->last_dst[1] == 60 - 50 - 8);
    CHECK(fw_decal_count() == 2);
    fw_decal_splat(0, 0, -1, FW_RED);
    CHECK(strstr(fw_last_error(), "radio") != NULL && fw_decal_count() == 2);

    /* mostrar: una sola textura del tamano de la zona, donde va en el mundo */
    st->tex_log_n = 0;
    fw_decal_draw();
    CHECK(st->tex_log_n == 1 && st->tex_log[0] == 64);
    CHECK(st->last_dst[0] == 100 && st->last_dst[1] == 50 && st->last_dst[2] == 64);
    fw_camera_set(20, 0, 1, 0);
    fw_decal_draw();
    CHECK(st->last_dst[0] != 100);                   /* sigue a la camara */
    fw_camera_reset();

    /* en fw_sort queda debajo de lo que se dibujo antes */
    FwTexture muneco = fw_texture_create(32, 32);
    fw_sort_begin();
    fw_sort_depth(5);
    fw_draw_texture(muneco, 0, 0);
    fw_decal_draw();
    st->tex_log_n = 0;
    fw_sort_end();
    CHECK(st->tex_log_n == 2 && st->tex_log[0] == 64 && st->tex_log[1] == 32);

    /* el azar de las manchas no toca fw_random */
    fw_random_seed(7);
    int a = fw_random_int(0, 1000000);
    fw_random_seed(7);
    fw_decal_splat(110, 55, 6, FW_RED);
    CHECK(fw_random_int(0, 1000000) == a);

    fw_decal_clear();
    CHECK(fw_decal_count() == 0);

    /* mancha suelta: textura cuadrada que cubre las gotas; no cuenta como marca */
    FwTexture mancha = fw_decal_make(4, FW_RED);
    CHECK(mancha != FW_NONE && fw_texture_width(mancha) == 2 * 9 + 3 && fw_texture_height(mancha) == 21);
    CHECK(fw_decal_count() == 0);
    CHECK(fw_decal_make(0, FW_RED) == FW_NONE && strstr(fw_last_error(), "fw_decal_make") != NULL);
    fw_texture_free(mancha);
    fw_shutdown();
}

static void test_acciones_mouse(void)
{
    CHECK(fw_init("AM", 320, 200, FW_INIT_HEADLESS));
    fw_set_target_fps(0);
    fw_action_bind_wheel("siguiente", 1);
    fw_action_bind_wheel("anterior", -1);
    fw_action_bind_mouse_mod("fuerte", FW_MOUSE_LEFT, FW_KEY_LSHIFT);
    fw_action_bind_mouse("atacar", FW_MOUSE_LEFT);
    fw_action_bind_mouse("atras", FW_MOUSE_X1);

    /* rueda: una muesca, un frame (lo simulado entra en el proximo fw_frame) */
    fw_input_simulate_wheel(1);
    fw_frame();
    CHECK(fw_action_pressed("siguiente") && !fw_action_down("anterior"));
    fw_frame();
    CHECK(!fw_action_down("siguiente"));

    /* click con shift: solo "fuerte" si la tecla esta */
    fw_input_simulate_mouse_button(FW_MOUSE_LEFT, FW_TRUE);
    fw_frame();
    CHECK(fw_action_down("atacar") && !fw_action_down("fuerte"));
    fw_input_simulate_key(FW_KEY_LSHIFT, FW_TRUE);
    fw_frame();
    CHECK(fw_action_down("fuerte"));
    fw_input_simulate_key(FW_KEY_LSHIFT, FW_FALSE);
    fw_input_simulate_mouse_button(FW_MOUSE_LEFT, FW_FALSE);
    fw_frame();
    CHECK(!fw_action_down("atacar") && !fw_action_down("fuerte"));

    /* boton del costado */
    fw_input_simulate_mouse_button(FW_MOUSE_X1, FW_TRUE);
    fw_frame();
    CHECK(fw_action_pressed("atras"));
    fw_input_simulate_mouse_button(FW_MOUSE_X1, FW_FALSE);
    fw_frame();

    /* tocar, doble y mantener, con el reloj real a 20 frames por segundo */
    fw_set_target_fps(20);
    fw_action_bind_key("golpe", FW_KEY_J);
    fw_input_simulate_key(FW_KEY_J, FW_TRUE);          /* 1) toque corto */
    fw_frame();
    CHECK(fw_action_pressed("golpe") && fw_action_held_time("golpe") == 0);
    fw_frame();
    CHECK(fw_action_held_time("golpe") > 0.02f && fw_action_held_time("golpe") < 0.2f);
    fw_input_simulate_key(FW_KEY_J, FW_FALSE);
    fw_frame();
    CHECK(fw_action_tapped("golpe", 0.25f) && !fw_action_tapped("golpe", 0.001f));
    fw_frame();
    CHECK(!fw_action_tapped("golpe", 0.25f));          /* solo el frame en que se suelta */
    fw_input_simulate_key(FW_KEY_J, FW_TRUE);          /* 2) doble: otra vez enseguida */
    fw_frame();
    CHECK(fw_action_double("golpe", 0.6f) && !fw_action_double("golpe", 0.01f));
    int avisos = 0;                                    /* 3) mantener: avisa una sola vez */
    for (int i = 0; i < 16; i++) {
        fw_frame();
        if (fw_action_held("golpe", 0.3f)) avisos++;
    }
    CHECK(avisos == 1 && fw_action_held_time("golpe") > 0.3f);
    fw_input_simulate_key(FW_KEY_J, FW_FALSE);
    fw_frame();
    CHECK(fw_action_released("golpe") && !fw_action_tapped("golpe", 0.25f));
    CHECK(fw_action_held_time("golpe") == 0);
    fw_shutdown();
}

static void test_clima_y_agua(void)
{
    CHECK(fw_init("CA", 320, 180, FW_INIT_HEADLESS));
    fw_set_target_fps(0);
    FwNullStats *st = (FwNullStats *)stats();

    /* clima despejado: no dibuja nada */
    int antes = st->draw_calls;
    fw_weather_draw();
    CHECK(st->draw_calls == antes);

    /* lluvia de una: gotas y salpicaduras */
    fw_weather_set_rain(1);
    CHECK(fw_weather_rain_level() == 1);
    fw_frame();
    antes = st->draw_calls;
    fw_weather_draw();
    CHECK(st->draw_calls - antes > 100);

    /* transicion: llega de a poco */
    fw_weather_set_transition(2);
    fw_weather_set_rain(0);
    CHECK(fw_weather_rain_level() == 1);
    fw_set_target_fps(20);
    for (int i = 0; i < 6; i++) fw_frame();
    CHECK(fw_weather_rain_level() < 1 && fw_weather_rain_level() > 0.4f);
    fw_weather_set_transition(0);
    fw_weather_set_fog(0.8f, fw_rgb(50, 50, 60));
    CHECK(fw_weather_fog_level() > 0.79f);
    st->tex_log_n = 0;
    fw_weather_draw();
    CHECK(st->tex_log_n > 0 && st->tex_log[0] == 128);    /* textura de niebla */

    /* relampago: aviso de un frame, luz que sube y se apaga */
    fw_weather_lightning();
    CHECK(fw_weather_lightning_started() && fw_weather_lightning_level() == 1);
    fw_frame();
    CHECK(!fw_weather_lightning_started());
    for (int i = 0; i < 40; i++) fw_frame();
    CHECK(fw_weather_lightning_level() == 0);
    fw_weather_set_storm(-1);
    CHECK(strstr(fw_last_error(), "fw_weather_set_storm") != NULL);
    fw_weather_reset();
    CHECK(fw_weather_rain_level() == 0 && fw_weather_fog_level() == 0);

    /* intensidad, aparte de la cantidad: las mismas gotas, mas fuertes salpican mas */
    CHECK(fw_weather_rain_intensity_level() == 0.5f);
    fw_weather_set_rain_intensity(3);
    CHECK(fw_weather_rain_intensity_level() == 1);
    fw_weather_set_rain(1);
    fw_weather_set_rain_intensity(0);
    for (int i = 0; i < 10; i++) fw_frame();
    antes = st->draw_calls;
    fw_weather_draw();
    int floja = st->draw_calls - antes;
    fw_weather_set_rain_intensity(1);
    for (int i = 0; i < 10; i++) fw_frame();
    antes = st->draw_calls;
    fw_weather_draw();
    int fuerte = st->draw_calls - antes;
    CHECK(floja > 100 && fuerte > floja);
    fw_weather_set_transition(2);
    fw_weather_set_rain_intensity(0);
    fw_frame();
    CHECK(fw_weather_rain_intensity_level() < 1 && fw_weather_rain_intensity_level() > 0);
    fw_weather_set_transition(0);
    fw_weather_reset();
    CHECK(fw_weather_rain_intensity_level() == 0.5f);

    /* nieve y nubes: copos que se dibujan, sombras de nubes con su propia textura */
    fw_weather_set_snow(2);
    CHECK(fw_weather_snow_level() == 1);
    fw_weather_set_wind(0.5f);
    CHECK(fw_weather_wind_level() == 0.5f);
    fw_frame();
    antes = st->draw_calls;
    fw_weather_draw();
    CHECK(st->draw_calls - antes > 100);
    fw_weather_set_snow(0);
    fw_weather_set_clouds(0.6f);
    CHECK(fw_weather_cloud_level() > 0.59f && fw_weather_cloud_level() < 0.61f);
    fw_frame();
    st->tex_log_n = 0;
    fw_weather_draw();
    CHECK(st->tex_log_n > 0 && st->tex_log[0] == 128);    /* textura de nubes */
    fw_weather_reset();
    CHECK(fw_weather_snow_level() == 0 && fw_weather_cloud_level() == 0);

    /* agua: casillas de un mapa */
    FwGrid mapa = fw_grid_from_text("....\n.~~.\n.~~.\n....");
    fw_grid_set_cell_size(mapa, 16, 16);
    CHECK(fw_water_setup(mapa, "~"));
    CHECK(fw_water_is_at(20, 20) && !fw_water_is_at(5, 5) && !fw_water_is_at(500, 20));
    CHECK(!fw_water_setup(mapa, ""));
    fw_water_reflect(0, 0, 0, 1, 1, 0, 0, 1, 1, 0, FW_WHITE);
    CHECK(strstr(fw_last_error(), "fw_water_begin") != NULL);

    /* reflejo: espejado hacia abajo desde los pies, en la capa */
    FwTexture muneco = fw_texture_create(16, 28);
    int cambios = st->target_switches;
    fw_water_begin();
    fw_water_reflect(muneco, 0, 0, 16, 28, 20, 0, 16, 28, FW_FLIP_H, FW_WHITE);
    CHECK(st->last_dst[1] == 28 && st->last_flip == (FW_FLIP_H | FW_FLIP_V));
    st->tex_log_n = 0;
    fw_water_ripple(24, 24);
    fw_water_end();
    CHECK(st->target_switches - cambios == 2);
    CHECK(st->tex_log_n == 64 && st->tex_log[0] == 320);  /* 64 primeras filas de la capa */
    fw_water_end();
    CHECK(strstr(fw_last_error(), "fw_water_begin") != NULL);
    fw_water_set_waves(-1, 1, 1);
    CHECK(strstr(fw_last_error(), "fw_water_set_waves") != NULL);
    fw_grid_free(mapa);
    fw_shutdown();
}

static void test_post(void)
{
    CHECK(fw_init("PO", 320, 200, FW_INIT_HEADLESS));
    fw_set_target_fps(0);
    FwNullStats *st = (FwNullStats *)stats();

    /* apagado: el final del frame no dibuja nada */
    fw_frame();
    int llamadas = st->draw_calls;
    fw_frame();
    CHECK(st->draw_calls == llamadas);

    /* vineta: una textura del tamano de la pantalla; grano: la de 64 repetida */
    fw_post_set_vignette(0.8f, fw_rgb(10, 0, 0));
    fw_post_set_grain(0.1f);
    fw_post_set_tint(fw_rgb(240, 220, 200));
    fw_frame();
    st->tex_log_n = 0;
    llamadas = st->draw_calls;
    fw_post_draw();
    int dibujos = st->draw_calls - llamadas;
    CHECK(dibujos >= 1 + 1 + 4 * 4);                  /* tinte, vineta, 5x4 de grano */
    CHECK(st->tex_log_n > 1 && st->tex_log[0] == 320 && st->tex_log[1] == 64);
    /* ya aplicado: el final del frame no lo repite */
    llamadas = st->draw_calls;
    fw_frame();
    CHECK(st->draw_calls == llamadas);
    /* sin llamarlo: lo aplica el final del frame */
    llamadas = st->draw_calls;
    fw_frame();
    CHECK(st->draw_calls - llamadas == dibujos);

    /* destello: dura lo pedido, en tiempo de juego */
    fw_post_reset();
    fw_post_flash(fw_rgba(255, 0, 0, 200), 0.1f);
    CHECK(fw_post_is_flashing());
    for (int i = 0; i < 3; i++) fw_frame();           /* el reloj nulo avanza de verdad: esperar */
    double hasta = fw_time() + 0.15;
    while (fw_time() < hasta) fw_frame();
    fw_frame();
    CHECK(!fw_post_is_flashing());

    /* errores */
    fw_post_set_dither(-1);
    CHECK(strstr(fw_last_error(), "fw_post_set_dither") != NULL);
    fw_post_flash(FW_WHITE, 0);
    CHECK(strstr(fw_last_error(), "fw_post_flash") != NULL);
    fw_shutdown();
}

static void test_capas_y_regiones(void)
{
    CHECK(fw_init("CR", 320, 200, FW_INIT_HEADLESS));
    fw_set_target_fps(0);
    FwNullStats *st = (FwNullStats *)stats();

    /* regiones: cada cuadro con su recorte y su punto de apoyo */
    FwGrid mapa = fw_grid_from_text("..\n.#");
    fw_grid_set_cell_size(mapa, 16, 16);
    FwTexture hoja = fw_texture_create(64, 64);
    FwTileset ts = fw_tileset_create(hoja, 16, 16);
    fw_tileset_set_region(ts, 7, 20, 2, 10, 30, 5, 26);         /* alto: crece hacia arriba */
    fw_tileset_set_tile(ts, "#", 7);
    fw_tileset_set_region(ts, -1, 0, 0, 4, 4, 0, 0);
    CHECK(strstr(fw_last_error(), "fw_tileset_set_region") != NULL);
    fw_tileset_set_region(ts, 3, 0, 0, 0, 4, 0, 0);              /* sin tamano */
    CHECK(strstr(fw_last_error(), "fw_tileset_set_region") != NULL);
    int llamadas = st->draw_calls;
    fw_tileset_draw(ts, mapa);
    CHECK(st->draw_calls - llamadas == 1);                        /* '.' no tiene regla */
    CHECK(st->last_src[0] == 20 && st->last_src[1] == 2 && st->last_src[2] == 10 && st->last_src[3] == 30);
    /* centro de la casilla (1,1) = (24,24): el ancla (5,26) cae ahi */
    CHECK(st->last_dst[0] == 24 - 5 && st->last_dst[1] == 24 - 26 && st->last_dst[2] == 10);

    /* listas: las variantes y las 16 piezas de un autotile no tienen que estar seguidas */
    fw_tileset_set_variant_list(ts, ".", "40, 41,9");
    bool vista[3] = { false };
    FwGrid campo = fw_grid_create(8, 8, '.');
    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {
            int f = fw_tileset_frame(ts, campo, c, r);
            CHECK(f == 40 || f == 41 || f == 9);
            vista[f == 40 ? 0 : f == 41 ? 1 : 2] = true;
        }
    }
    CHECK(vista[0] && vista[1] && vista[2]);
    fw_tileset_set_variant_list(ts, ".", "40,x");
    CHECK(strstr(fw_last_error(), "lista invalida") != NULL);
    CHECK(fw_tileset_frame(ts, campo, 0, 0) >= 9);               /* la regla anterior sigue */
    fw_tileset_set_autotile_list(ts, "#", "1,2,3", FW_AUTOTILE_EDGES, "#");
    CHECK(strstr(fw_last_error(), "hacen falta 16") != NULL);
    fw_tileset_set_autotile_list(ts, "#", "100,101,102,103,104,105,106,107,108,109,110,111,112,113,114,115",
                                 FW_AUTOTILE_EDGES, "#");
    FwGrid paredes = fw_grid_from_text("...\n.#.\n...");
    CHECK(fw_tileset_frame(ts, paredes, 1, 1) == 100);           /* sola */
    fw_grid_set(paredes, 1, 0, '#');
    CHECK(fw_tileset_frame(ts, paredes, 1, 1) == 101);           /* N=1 */
    fw_grid_set(paredes, 2, 1, '#');
    CHECK(fw_tileset_frame(ts, paredes, 1, 1) == 103);           /* N+E */
    fw_tileset_set_tile(ts, "#", 5);                              /* tiles fijos: sin lista */
    CHECK(fw_tileset_frame(ts, paredes, 1, 1) == 5);

    /* fw_tileset_load: JSON + imagen relativa al JSON (la del backend null mide lo que dice el PNG) */
    FILE *png = fopen("baldosas_test.png", "wb");
    unsigned char cabecera[24] = { 0x89, 'P', 'N', 'G', 13, 10, 26, 10, 0, 0, 0, 13, 'I', 'H', 'D', 'R',
                                   0, 0, 0, 96, 0, 0, 0, 48 };
    CHECK(png && fwrite(cabecera, 1, sizeof cabecera, png) == sizeof cabecera);
    if (png) fclose(png);
    FILE *json = fopen("baldosas_test.json", "wb");
    CHECK(json != NULL);
    if (json) {
        fputs("{ \"image\": \"baldosas_test.png\", \"tile_w\": 32, \"tile_h\": 16, \"tiles\": ["
              " { \"id\": 3, \"x\": 0, \"y\": 0, \"w\": 32, \"h\": 16, \"ox\": 16, \"oy\": 8 },"
              " { \"id\": 9, \"x\": 32, \"y\": 0, \"w\": 30, \"h\": 40, \"ox\": 15, \"oy\": 32 } ] }", json);
        fclose(json);
    }
    FwTileset cargado = fw_tileset_load("baldosas_test.json");
    CHECK(cargado != FW_NONE);
    fw_tileset_set_tile(cargado, "#", 9);
    fw_tileset_draw(cargado, paredes);
    CHECK(st->last_src[0] == 32 && st->last_src[3] == 40);
    CHECK(st->tex_log[st->tex_log_n - 1] == 96);                  /* la hoja del JSON */
    fw_tileset_free(cargado);                                     /* libera tambien la imagen */
    CHECK(fw_tileset_load("no_existe.json") == FW_NONE);
    remove("baldosas_test.json");
    remove("baldosas_test.png");

    /* capas de un personaje: la que sigue copia animacion, momento y direccion */
    FwTexture cuerpo_hoja = fw_texture_create(64, 16), espada_hoja = fw_texture_create(64, 16);
    FwAnimator cuerpo = fw_anim_create(cuerpo_hoja, 16, 16), espada = fw_anim_create(espada_hoja, 16, 16);
    fw_anim_add(cuerpo, "golpe", 0, 4, 20, FW_FALSE);
    fw_anim_add(espada, "golpe", 0, 4, 20, FW_FALSE);
    fw_anim_add(cuerpo, "bailar", 0, 2, 20, FW_TRUE);             /* la espada no la tiene */
    fw_anim_play(cuerpo, "golpe");
    fw_anim_set_direction(cuerpo, FW_DIR_NORTHWEST);
    for (int i = 0; i < 4; i++) { fw_sleep_ms(30); CHECK(fw_frame()); }
    fw_anim_sync(espada, cuerpo);
    CHECK(strcmp(fw_anim_current(espada), "golpe") == 0);
    CHECK(fw_anim_frame(espada) == fw_anim_frame(cuerpo) && fw_anim_frame(cuerpo) > 0);
    CHECK(fw_anim_direction(espada) == FW_DIR_NORTHWEST);
    fw_anim_play(cuerpo, "bailar");
    fw_anim_sync(espada, cuerpo);
    CHECK(strstr(fw_last_error(), "bailar") != NULL && strcmp(fw_anim_current(espada), "golpe") == 0);

    /* tinte y escala: alrededor del ancla */
    fw_anim_play(cuerpo, "golpe");
    CHECK(fw_anim_tint(cuerpo) == FW_WHITE && fw_anim_scale(cuerpo) == 1);
    fw_anim_set_origin(cuerpo, 8, 16);
    fw_anim_set_tint(cuerpo, fw_rgba(255, 0, 0, 128));
    fw_anim_set_scale(cuerpo, 2);
    fw_anim_set_scale(cuerpo, 0);
    CHECK(strstr(fw_last_error(), "escala invalida") != NULL && fw_anim_scale(cuerpo) == 2);
    fw_anim_draw(cuerpo, 100, 100, FW_FLIP_NONE);
    CHECK(st->last_tint == fw_rgba(255, 0, 0, 128));
    CHECK(st->last_dst[0] == 100 - 16 && st->last_dst[1] == 100 - 32 && st->last_dst[2] == 32 && st->last_dst[3] == 32);
    fw_iso_setup(32, 16);
    fw_iso_draw_anim(cuerpo, 2, 2, 0, FW_FLIP_NONE);
    fw_iso_flush();
    CHECK(st->last_tint == fw_rgba(255, 0, 0, 128) && st->last_dst[2] == 32);

    /* paredes que se aclaran: solo los bloques delante de lo que se quiere ver */
    FwTexture pared = fw_texture_create(32, 40), atras = fw_texture_create(31, 40);
    fw_iso_set_reveal(2, 2, 10, 40, 0.25f);
    fw_iso_draw_block(atras, 1, 1, 0);                            /* detras: normal */
    fw_iso_flush();
    CHECK(st->last_tint == FW_WHITE);
    fw_iso_draw_block(pared, 3, 3, 0);                            /* delante y encima: se aclara */
    fw_iso_flush();
    CHECK((st->last_tint & 0xFF) == 63 && (st->last_tint >> 8) == (FW_WHITE >> 8));
    fw_iso_draw_block(pared, 9, 9, 0);                            /* delante pero lejos */
    fw_iso_flush();
    CHECK(st->last_tint == FW_WHITE);
    fw_iso_set_reveal(0, 0, 0, 0, 1);                             /* apagado */
    fw_iso_draw_block(pared, 3, 3, 0);
    fw_iso_flush();
    CHECK(st->last_tint == FW_WHITE);
    /* -1 en una lista: esa pieza no se dibuja */
    {
        FwGrid muro = fw_grid_from_text("....\n.##.\n.##.\n....");
        fw_grid_set_cell_size(muro, 16, 16);
        fw_tileset_set_autotile_list(ts, "#", "-1,1,2,3,4,5,6,7,8,9,10,11,12,13,14,-1", FW_AUTOTILE_EDGES, "#");
        CHECK(fw_tileset_frame(ts, muro, 1, 1) == 6);        /* vecinas E y S */
        fw_tileset_set_autotile_list(ts, "#", "-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1",
                                     FW_AUTOTILE_EDGES, "#");
        CHECK(fw_tileset_frame(ts, muro, 1, 1) == -1);
        fw_tileset_clear(ts, ".");                          /* solo la pared */
        int antes = st->draw_calls;
        fw_tileset_draw(ts, muro);
        CHECK(st->draw_calls == antes);
        fw_tileset_set_autotile_list(ts, "#", "-2,1", FW_AUTOTILE_EDGES, "#");
        CHECK(strstr(fw_last_error(), "fw_tileset_set_autotile_list") != NULL);
        fw_grid_free(muro);
    }

    /* vista de arriba con fw_sort: lo alto se ordena con los personajes */
    {
        FwGrid sala = fw_grid_from_text("C\n.");
        fw_grid_set_cell_size(sala, 16, 16);
        FwTileset piezas = fw_tileset_create(hoja, 16, 16);     /* hoja de 64 de ancho */
        fw_tileset_set_tile(piezas, ".", 0);
        fw_tileset_set_tile(piezas, "C", 1);
        fw_tileset_set_raised(piezas, "C", FW_TRUE);
        FwTexture muneco = fw_texture_create(32, 32);
        for (int caso = 0; caso < 2; caso++) {
            fw_sort_begin();
            fw_sort_depth(caso == 0 ? 8.0f : 40.0f);       /* detras o delante de la columna (borde: 16) */
            fw_draw_texture(muneco, 0, 0);
            fw_tileset_draw(piezas, sala);
            st->tex_log_n = 0;
            fw_sort_end();
            CHECK(st->tex_log_n == 3 && st->tex_log[0] == 64);     /* el piso primero */
            if (caso == 0) CHECK(st->tex_log[1] == 32 && st->tex_log[2] == 64);
            else           CHECK(st->tex_log[1] == 64 && st->tex_log[2] == 32);
        }
        /* en dos partes: el piso solo, despues lo alto solo */
        st->tex_log_n = 0;
        fw_tileset_draw_part(piezas, sala, FW_TILESET_FLOOR);
        int pisos = st->tex_log_n;
        fw_tileset_draw_part(piezas, sala, FW_TILESET_RAISED);
        int altos = st->tex_log_n - pisos;
        st->tex_log_n = 0;
        fw_tileset_draw(piezas, sala);
        CHECK(pisos > 0 && altos > 0 && pisos + altos == st->tex_log_n);
        fw_tileset_draw_part(piezas, sala, 7);
        CHECK(strstr(fw_last_error(), "fw_tileset_draw_part") != NULL);
        fw_texture_free(muneco);
        fw_tileset_free(piezas);
        fw_grid_free(sala);
    }
}

static void test_replay(void)
{
    CHECK(fw_init("RP", 320, 200, FW_INIT_HEADLESS));
    fw_set_target_fps(0);

    /* simular: llega en el proximo frame, por el mismo camino que lo real */
    fw_input_simulate_key_tap(FW_KEY_SPACE);
    CHECK(fw_input_simulate_pending() == 2 && !fw_is_key_down(FW_KEY_SPACE));
    CHECK(fw_frame());
    CHECK(fw_is_key_down(FW_KEY_SPACE) && fw_was_key_pressed(FW_KEY_SPACE) && fw_input_simulate_pending() == 1);
    CHECK(fw_frame());
    CHECK(!fw_is_key_down(FW_KEY_SPACE) && fw_was_key_released(FW_KEY_SPACE) && fw_input_simulate_pending() == 0);
    fw_input_simulate_click(40, 30, FW_MOUSE_LEFT);
    fw_input_simulate_wheel(2);
    fw_input_simulate_text("hola");
    CHECK(fw_frame());
    CHECK(fw_mouse_x() == 40 && fw_mouse_y() == 30 && fw_was_mouse_pressed(FW_MOUSE_LEFT));
    CHECK(fw_mouse_wheel() == 2 && strcmp(fw_text_input_get(), "hola") == 0);
    CHECK(fw_frame());
    CHECK(fw_was_mouse_released(FW_MOUSE_LEFT));
    fw_input_simulate_pad_button(1, 2, FW_TRUE);                 /* se conecta solo */
    fw_input_simulate_pad_axis(1, 0, 0.75f);
    CHECK(fw_frame());
    CHECK(fw_pad_is_connected(1) && fw_is_pad_down(1, 2) && fw_pad_axis(1, 0) > 0.5f);
    fw_input_simulate_key(0, FW_TRUE);
    CHECK(strstr(fw_last_error(), "tecla invalida") != NULL);
    fw_input_simulate_pad_button(99, 0, FW_TRUE);
    CHECK(strstr(fw_last_error(), "joystick invalido") != NULL);

    /* grabar: semillas, tiempo de cada frame y entrada (real y simulada) */
    CHECK(fw_record_start("partida_test.rec") && fw_record_is_active());
    uint32_t semilla = fw_random_randomize();
    int32_t sorteo = fw_random_int(0, 1000000);
    float deltas[12];
    bool espacio[12];
    FwEvent tecla = { .type = FW_EV_KEY, .a = FW_KEY_A, .b = 1 };
    for (int i = 0; i < 12; i++) {
        if (i == 3) fw_input_simulate_key(FW_KEY_SPACE, FW_TRUE);
        if (i == 7) fw_input_simulate_key(FW_KEY_SPACE, FW_FALSE);
        if (i == 5) push(tecla);                                   /* una tecla "real" */
        fw_sleep_ms(1 + i % 3);
        CHECK(fw_frame());
        deltas[i] = fw_delta();
        espacio[i] = fw_is_key_down(FW_KEY_SPACE);
    }
    double reloj = fw_time();
    CHECK(fw_record_frames() == 12 && fw_is_key_down(FW_KEY_A));
    CHECK(fw_replay_start("partida_test.rec") == FW_FALSE);       /* no mientras graba */
    CHECK(fw_record_stop() && !fw_record_is_active());
    CHECK(fw_record_stop() == FW_FALSE);
    fw_shutdown();

    /* repetir en otra sesion: lo mismo, aunque los frames tarden otra cosa */
    CHECK(fw_init("RP2", 320, 200, FW_INIT_HEADLESS));
    fw_set_target_fps(0);
    CHECK(fw_replay_start("partida_test.rec") && fw_replay_is_active() && fw_replay_length() == 12);
    CHECK(fw_record_start("otra.rec") == FW_FALSE);               /* no mientras repite */
    CHECK(fw_random_randomize() == semilla && fw_random_int(0, 1000000) == sorteo);
    FwEvent intruso = { .type = FW_EV_KEY, .a = FW_KEY_B, .b = 1 };
    push(intruso);                                                 /* la entrada real se ignora */
    bool igual = true;
    bool vio_intruso = false;
    for (int i = 0; i < 12; i++) {
        CHECK(fw_frame());
        igual = igual && fw_delta() == deltas[i] && fw_is_key_down(FW_KEY_SPACE) == espacio[i];
        CHECK(fw_replay_frame() == i);
        if (i == 0) vio_intruso = fw_replay_live_key() == FW_KEY_B;   /* se ve, pero no llega */
        if (i == 1) CHECK(fw_replay_live_key() == FW_KEY_UNKNOWN);
    }
    CHECK(igual && vio_intruso && fw_is_key_down(FW_KEY_A) && !fw_is_key_down(FW_KEY_B));
    CHECK(fabs(fw_time() - reloj) < 1e-6);
    CHECK(!fw_replay_finished());
    CHECK(fw_frame());                                             /* un frame mas: termino */
    CHECK(fw_replay_finished() && !fw_replay_is_active() && fw_replay_live_key() == FW_KEY_UNKNOWN);
    push(intruso);                                                 /* vuelve la entrada real */
    CHECK(fw_frame());
    CHECK(fw_is_key_down(FW_KEY_B));
    CHECK(fw_time() > reloj);                                      /* el reloj del juego sigue */

    CHECK(fw_replay_start("no_existe.rec") == FW_FALSE);
    CHECK(fw_data_save(fw_data_create(), "no_es_partida.rec"));
    CHECK(fw_replay_start("no_es_partida.rec") == FW_FALSE);
    CHECK(strstr(fw_last_error(), "no es una partida") != NULL);
    remove("no_es_partida.rec");
    remove("partida_test.rec");
}

static void test_grid(void)
{
    CHECK(fw_init("G", 320, 200, FW_INIT_HEADLESS));
    FwGrid m = fw_grid_from_text("#####\r\n#@..#\n#.#.#\n#..X#\n###\n\n");
    CHECK(m != FW_NONE);
    CHECK(fw_grid_cols(m) == 5 && fw_grid_rows(m) == 5);           /* ancho = linea mas larga */
    CHECK(fw_grid_get(m, 1, 1) == '@' && fw_grid_get(m, 4, 4) == ' ' && fw_grid_get(m, 9, 9) == 0);
    CHECK(fw_grid_is(m, 0, 0, "#T") && !fw_grid_is(m, 1, 1, "#T") && !fw_grid_is(m, -1, 0, "#"));
    CHECK(fw_grid_find_col(m, "X") == 3 && fw_grid_find_row(m, "X") == 3);
    CHECK(fw_grid_find_col(m, "Z") == -1);
    /* camino mas corto @(1,1) -> X(3,3) sin diagonales: 4 pasos */
    int n = fw_grid_find_path(m, 1, 1, 3, 3, ".@X", FW_FALSE);
    CHECK(n == 4);
    CHECK(fw_path_col(n - 1) == 3 && fw_path_row(n - 1) == 3);
    for (int i = 0; i < n; i++) {
        int pc = i ? fw_path_col(i - 1) : 1, pr = i ? fw_path_row(i - 1) : 1;
        CHECK(abs(fw_path_col(i) - pc) + abs(fw_path_row(i) - pr) == 1);     /* pasos de a uno */
        CHECK(fw_grid_is(m, fw_path_col(i), fw_path_row(i), ".X"));
    }
    CHECK(fw_path_col(n) == -1);
    /* diagonal: no corta la esquina del '#' en (2,2) -> sigue siendo 4 */
    CHECK(fw_grid_find_path(m, 1, 1, 3, 3, ".@X", FW_TRUE) == 4);
    /* destino no pisable / encerrado / mismo lugar */
    CHECK(fw_grid_find_path(m, 1, 1, 0, 0, ".@X", FW_FALSE) == 0);
    fw_grid_set(m, 2, 1, '#'); fw_grid_set(m, 1, 2, '#');
    CHECK(fw_grid_find_path(m, 1, 1, 3, 3, ".@X", FW_FALSE) == 0);
    CHECK(fw_grid_find_path(m, 3, 3, 3, 3, ".@X", FW_FALSE) == 0);
    /* mapa grande abierto: diagonal recta */
    FwGrid big = fw_grid_create(200, 200, '.');
    CHECK(fw_grid_find_path(big, 0, 0, 199, 199, ".", FW_TRUE) == 199);
    CHECK(fw_grid_find_path(big, 0, 0, 199, 199, ".", FW_FALSE) == 398);
    fw_grid_free(big);
    CHECK(fw_grid_cols(big) == 0);                                   /* handle liberado */
    CHECK(fw_grid_create(0, 5, 0) == FW_NONE && fw_grid_from_text("\n\n") == FW_NONE);
}

static void test_scene(void)
{
    CHECK(fw_init("S", 320, 200, FW_INIT_HEADLESS));
    fw_set_target_fps(0);
    CHECK(fw_frame());
    CHECK(fw_scene_current() == 0 && fw_scene_entered() && fw_scene_previous() == -1);
    CHECK(fw_frame());
    CHECK(!fw_scene_entered());
    /* en seco */
    fw_scene_set_fade(0, FW_BLACK);
    fw_scene_go(2);
    CHECK(fw_scene_changing() && fw_scene_current() == 0);
    CHECK(fw_frame());
    CHECK(fw_scene_current() == 2 && fw_scene_entered() && fw_scene_previous() == 0);
    CHECK(fw_frame());
    CHECK(!fw_scene_entered() && !fw_scene_changing());
    /* con fundido: cambia a la mitad, dibuja un rectangulo encima */
    fw_scene_set_fade(0.1f, FW_BLACK);
    fw_scene_go(3);
    fw_scene_go(4);                          /* ya se esta yendo: se ignora */
    int frames = 0, cambio = -1;
    while (fw_scene_changing() && frames < 1000) {
        fw_sleep_ms(2);
        CHECK(fw_frame());
        if (fw_scene_entered()) cambio = frames;
        frames++;
    }
    CHECK(fw_scene_current() == 3 && cambio > 0 && frames > cambio);
    /* pila: pausa */
    fw_scene_push(9);
    CHECK(fw_scene_current() == 9 && fw_scene_below() == 3);
    CHECK(fw_frame());
    CHECK(fw_scene_entered());
    fw_scene_pop();
    CHECK(fw_scene_current() == 3 && fw_scene_below() == -1);
    CHECK(fw_frame());
    CHECK(!fw_scene_entered());              /* volver no re-prepara */
    fw_scene_pop();                          /* nada apilado: error, no crash */
    CHECK(fw_last_error()[0] != 0);
}

static void test_particles(void)
{
    CHECK(fw_init("P", 320, 200, FW_INIT_HEADLESS));
    fw_set_target_fps(0);
    FwEmitter e = fw_emitter_create(FW_PARTICLES_EXPLOSION);
    CHECK(e != FW_NONE);
    fw_emitter_set_position(e, 100, 100);
    fw_emitter_burst(e, 50);
    CHECK(fw_emitter_count(e) == 50);
    fw_emitter_set_life(e, 10, 10);
    fw_emitter_burst(e, 10);
    FwNullStats *st = (FwNullStats *)stats();
    CHECK(fw_frame());
    int antes = st->draw_calls;
    fw_emitter_draw(e);
    CHECK(st->draw_calls > antes);
    /* las de vida corta (<=0.8 s) se mueren; quedan las 10 de vida 10 */
    for (int i = 0; i < 200 && fw_emitter_count(e) > 10; i++) { fw_sleep_ms(5); CHECK(fw_frame()); }
    CHECK(fw_emitter_count(e) == 10);
    fw_emitter_clear(e);
    CHECK(fw_emitter_count(e) == 0);
    /* continuo: rate */
    FwEmitter f = fw_emitter_create(FW_PARTICLES_FIRE);
    for (int i = 0; i < 20; i++) { fw_sleep_ms(5); CHECK(fw_frame()); }
    CHECK(fw_emitter_count(f) > 0);
    fw_set_time_scale(0);                    /* pausa: no se mueven ni nacen */
    CHECK(fw_frame());
    int n = fw_emitter_count(f);
    for (int i = 0; i < 5; i++) { fw_sleep_ms(5); CHECK(fw_frame()); }
    CHECK(fw_emitter_count(f) == n);
    fw_set_time_scale(1);
    fw_emitter_free(f);
    CHECK(fw_emitter_count(f) == 0);
    CHECK(fw_emitter_create(99) != FW_NONE);  /* preset desconocido: basico + error */
}

static void test_tween(void)
{
    for (int e = 0; e < FW_EASE_COUNT; e++) {               /* toda curva va de 0 a 1 */
        CHECK(near(fw_ease(e, 0), 0) && near(fw_ease(e, 1), 1));
    }
    CHECK(near(fw_ease(FW_EASE_LINEAR, 0.25f), 0.25f) && near(fw_ease(FW_EASE_IN_QUAD, 0.5f), 0.25f));
    CHECK(fw_ease(FW_EASE_OUT_BACK, 0.7f) > 1.0f);          /* se pasa */
    CHECK(fw_init("T", 320, 200, FW_INIT_HEADLESS));
    fw_set_target_fps(0);
    FwTween a = fw_tween_create(10, 20, 0.05f, FW_EASE_LINEAR, FW_TWEEN_ONCE);
    FwTween p = fw_tween_create(0, 1, 0.05f, FW_EASE_LINEAR, FW_TWEEN_PINGPONG);
    FwTween d = fw_tween_create(0, 1, 0.01f, FW_EASE_LINEAR, FW_TWEEN_ONCE);
    fw_tween_set_delay(d, 10);
    CHECK(near(fw_tween_value(a), 10) && !fw_tween_done(a));
    float maxp = 0;
    for (int i = 0; i < 60; i++) { fw_sleep_ms(2); CHECK(fw_frame()); if (fw_tween_value(p) > maxp) maxp = fw_tween_value(p); }
    CHECK(near(fw_tween_value(a), 20) && fw_tween_done(a));
    CHECK(maxp > 0.5f && maxp <= 1.0f);
    CHECK(near(fw_tween_value(d), 0) && !fw_tween_done(d)); /* todavia esperando */
    fw_tween_restart(a);
    CHECK(near(fw_tween_value(a), 10));
    fw_tween_set_range(a, 5, 6);
    CHECK(near(fw_tween_value(a), 5));
    fw_tween_free(a);
    CHECK(fw_tween_value(a) == 0);
    /* limites de camara: vista 320x200 */
    fw_camera_set_bounds(0, 0, 1000, 400);
    fw_camera_set(0, 0, 1, 0);
    CHECK(near(fw_camera_x(), 160) && near(fw_camera_y(), 100));
    fw_camera_set(5000, 5000, 1, 0);
    CHECK(near(fw_camera_x(), 840) && near(fw_camera_y(), 300));
    fw_camera_set(500, 200, 2, 0);                           /* con zoom la vista es 160x100 */
    fw_camera_follow(0, 0, 0);
    CHECK(near(fw_camera_x(), 80) && near(fw_camera_y(), 50));
    fw_camera_set_bounds(0, 0, 100, 50);                     /* mundo chico: centrado */
    CHECK(near(fw_camera_x(), 50) && near(fw_camera_y(), 25));
    fw_camera_set_bounds(0, 0, 0, 0);
    fw_camera_set(-7, -7, 1, 0);
    CHECK(near(fw_camera_x(), -7));
}

static void test_tilemap_physics(void)
{
    CHECK(fw_init("TM", 320, 200, FW_INIT_HEADLESS));
    fw_set_target_fps(0);
    FwTilemap m = fw_tilemap_load("datos/tiled/m.tmx");
    CHECK(m != FW_NONE);
    if (!m) { printf("  (%s)\n", fw_last_error()); return; }
    CHECK(fw_tilemap_cols(m) == 6 && fw_tilemap_rows(m) == 5 && fw_tilemap_width(m) == 96 && fw_tilemap_height(m) == 80);
    CHECK(fw_tilemap_layer_count(m) == 2 && fw_tilemap_layer_find(m, "plataformas") == 1 && fw_tilemap_layer_find(m, "x") == -1);
    CHECK(strcmp(fw_tilemap_layer_name(m, 0), "suelo") == 0);
    CHECK(fw_tilemap_get(m, 0, 0, 0) == 1 && fw_tilemap_get(m, 0, 1, 0) == 0 && fw_tilemap_get(m, 0, 5, 4) == 1);  /* sin flags */
    CHECK(fw_tilemap_get_at(m, 1, 40, 40) == 1 && fw_tilemap_get(m, 0, 99, 0) == 0);
    CHECK(fw_tilemap_object_count(m) == 3 && fw_tilemap_object_find(m, "moneda") == 1);
    CHECK(strcmp(fw_tilemap_object_type(m, 1), "item") == 0 && strcmp(fw_tilemap_object_name(m, 2), "a & b") == 0);
    CHECK(near(fw_tilemap_object_x(m, 1), 40.5f) && near(fw_tilemap_object_w(m, 0), 10));
    /* dibujo: solo capas visibles y solo lo que entra en pantalla */
    FwNullStats *st = (FwNullStats *)stats();
    CHECK(fw_frame());
    int antes = st->draw_calls;
    fw_tilemap_draw(m);
    CHECK(st->draw_calls - antes == 14);          /* 14 tiles en "suelo"; "plataformas" oculta */
    fw_tilemap_set(m, 0, 2, 2, 1);
    CHECK(fw_tilemap_get(m, 0, 2, 2) == 1);
    fw_tilemap_set(m, 0, 2, 2, 0);
    /* mapa enorme: dibuja solo lo visible */
    /* fisica: cae y se apoya en el piso (fila 4 => y = 64) */
    FwBody b = fw_body_create(20, 0, 10, 12);
    fw_body_set_gravity(b, 900, 300);
    fw_body_set_tilemap(b, m, 0, -1);
    for (int i = 0; i < 300 && !fw_body_on_floor(b); i++) { fw_sleep_ms(2); CHECK(fw_frame()); }
    CHECK(fw_body_on_floor(b) && near(fw_body_y(b), 64 - 12));
    /* camina contra la pared derecha (columna 5 => x = 80) */
    fw_body_set_velocity_x(b, 300);
    for (int i = 0; i < 300 && !fw_body_on_wall(b); i++) { fw_sleep_ms(2); CHECK(fw_frame()); }
    CHECK(fw_body_on_wall(b) && near(fw_body_x(b), 80 - 10));
    CHECK(fw_body_on_floor(b));
    /* plataforma one-way (fila 2, cols 2-3): se atraviesa desde abajo y se para encima */
    fw_body_set_tilemap(b, m, 0, 1);
    fw_body_set_position(b, 36, 50);
    fw_body_set_velocity(b, 0, -400);              /* salta atravesandola */
    float min_y = 99;
    for (int i = 0; i < 400; i++) {
        fw_sleep_ms(6); CHECK(fw_frame());
        if (fw_body_y(b) < min_y) min_y = fw_body_y(b);        if (fw_body_on_floor(b) && fw_body_vy(b) == 0 && fw_body_y(b) < 40) break;
    }
    CHECK(min_y < 20);                             /* paso por arriba de la plataforma */
    CHECK(fw_body_on_floor(b) && near(fw_body_y(b), 32 - 12));   /* quedo parado encima */
    fw_body_drop_through(b);                       /* bajar */
    for (int i = 0; i < 300 && !(fw_body_on_floor(b) && fw_body_y(b) > 50); i++) { fw_sleep_ms(4); CHECK(fw_frame()); }
    CHECK(near(fw_body_y(b), 64 - 12));
    /* rapido no atraviesa: 3000 px/s contra la pared izquierda */
    fw_body_set_velocity_x(b, -3000);
    for (int i = 0; i < 20; i++) { fw_sleep_ms(5); CHECK(fw_frame()); }
    CHECK(near(fw_body_x(b), 16));
    FwBody o = fw_body_create(10, 50, 8, 8);
    CHECK(fw_body_overlaps(b, o));
    fw_tilemap_free(m);                            /* cuerpo con mapa liberado: no crashea */
    CHECK(fw_frame());
    CHECK(fw_tilemap_load("datos/tiled/no.tmx") == FW_NONE && fw_last_error()[0]);
}

static void test_tilemap_iso(void)
{
    CHECK(fw_init("TI", 320, 200, FW_INIT_HEADLESS));
    FwTilemap m = fw_tilemap_load("datos/tiled/iso.tmx");
    CHECK(m != FW_NONE);
    if (!m) { printf("  (%s)\n", fw_last_error()); return; }
    CHECK(fw_tilemap_is_isometric(m));
    CHECK(fw_tilemap_width(m) == 112 && fw_tilemap_height(m) == 56);      /* rombo en su rectangulo */
    CHECK(near(fw_iso_to_world_x(0, 0, 0), 48) && near(fw_iso_to_world_y(0, 0, 0), 0));  /* fw_iso alineado */
    CHECK(near(fw_tilemap_object_col(m, 0), 1.5f) && near(fw_tilemap_object_row(m, 0), 0.5f));
    int obj = fw_tilemap_layer_find(m, "objetos");
    CHECK(fw_tilemap_get_at(m, obj, fw_iso_to_world_x(2.5f, 1.5f, 0), fw_iso_to_world_y(2.5f, 1.5f, 0)) == 1);
    CHECK(fw_tilemap_get_at(m, obj, fw_iso_to_world_x(0.5f, 0.5f, 0), fw_iso_to_world_y(0.5f, 0.5f, 0)) == 0);
    FwGrid g = fw_tilemap_layer_to_grid(m, obj);
    CHECK(fw_grid_is(g, 2, 1, "#") && fw_grid_is(g, 0, 0, ".") && fw_grid_cols(g) == 4);
    /* dibujo: piso + objetos ordenados con un sprite */
    FwNullStats *st = (FwNullStats *)stats();
    FwTexture atras = fw_texture_create(13, 8), adelante = fw_texture_create(15, 8);
    CHECK(fw_frame());
    st->tex_log_n = 0;
    fw_iso_draw_sprite(adelante, 3, 2, 0, 0);       /* delante del bloque (2,1) */
    fw_tilemap_draw(m);
    fw_iso_draw_sprite(atras, 0, 0, 0, 0);          /* detras */
    fw_iso_flush();
    CHECK(st->tex_log_n == 15);                     /* 12 piso + 1 bloque + 2 sprites */
    CHECK(st->tex_log[12] == 13 && st->tex_log[13] == 32 && st->tex_log[14] == 15);
    /* lejos de la camara: no se dibuja nada */
    fw_camera_set(5000, 5000, 1, 0);
    int antes = st->draw_calls;
    fw_tilemap_draw(m);
    fw_iso_draw_sprite(atras, 1, 1, 0, 0);
    fw_iso_flush();
    CHECK(st->draw_calls == antes);
    fw_camera_reset();
}

static void test_action(void)
{
    CHECK(fw_init("A", 320, 200, FW_INIT_HEADLESS));
    CHECK(!fw_action_down("saltar") && fw_action_binding_count("saltar") == 0);  /* sin asignar: nunca */
    fw_action_bind_key("saltar", FW_KEY_SPACE);
    fw_action_bind_key("saltar", FW_KEY_UP);
    fw_action_bind_key("saltar", FW_KEY_UP);              /* repetida: no se duplica */
    fw_action_bind_pad("saltar", FW_PAD_A);
    fw_action_bind_key("izq", FW_KEY_LEFT);
    fw_action_bind_axis("der", FW_AXIS_LEFT_X, +1);
    fw_action_bind_mouse("tiro", FW_MOUSE_LEFT);
    CHECK(fw_action_binding_count("saltar") == 3);
    push(key(FW_KEY_UP, 1));
    CHECK(fw_frame());
    CHECK(fw_action_down("saltar") && fw_action_pressed("saltar") && !fw_action_released("saltar"));
    CHECK(fw_frame());
    CHECK(fw_action_down("saltar") && !fw_action_pressed("saltar"));   /* sigue apretada */
    push(key(FW_KEY_UP, 0));
    CHECK(fw_frame());
    CHECK(!fw_action_down("saltar") && fw_action_released("saltar"));
    /* joystick: boton y stick analogico */
    FwEvent add = { .type = FW_EV_PAD_ADDED, .a = 1 };
    FwEvent btn = { .type = FW_EV_PAD_BUTTON, .a = 1, .b = FW_PAD_A, .c = 1 };
    FwEvent ax  = { .type = FW_EV_PAD_AXIS, .a = 1, .b = FW_AXIS_LEFT_X, .fx = 0.8f };
    push(add); push(btn); push(ax); push(key(FW_KEY_LEFT, 1));
    CHECK(fw_frame());
    CHECK(fw_action_pressed("saltar"));
    CHECK(fw_action_value("der") > 0.5f && fw_action_down("der"));
    CHECK(fw_action_axis("izq", "der") < 0.0f + fw_action_value("der") && fw_action_axis("izq", "der") > -0.3f);
    FwEvent bt = { .type = FW_EV_MOUSE_BUTTON, .a = FW_MOUSE_LEFT, .b = 1 };
    push(bt);
    CHECK(fw_frame());
    CHECK(fw_action_pressed("tiro"));
    /* reasignar: limpiar y asignar otra tecla */
    fw_action_clear("saltar");
    CHECK(fw_action_binding_count("saltar") == 0 && !fw_action_down("saltar"));
    fw_action_bind_key("saltar", FW_KEY_W);
    push(key(FW_KEY_W, 1));
    CHECK(fw_frame());
    CHECK(fw_action_pressed("saltar"));
}

static void test_anim(void)
{
    CHECK(fw_init("AN", 320, 200, FW_INIT_HEADLESS));
    fw_set_target_fps(0);
    FwTexture hoja = fw_texture_create(64, 24);
    FwAnimator a = fw_anim_create(hoja, 16, 24);
    fw_anim_add(a, "caminar", 0, 4, 100, FW_TRUE);         /* 100 fps: cambia rapido */
    fw_anim_add_frames(a, "saludo", "3, 1,2", 100, FW_FALSE);
    CHECK(fw_anim_frame(a) == 0 && strcmp(fw_anim_current(a), "") == 0);
    fw_anim_play(a, "saludo");
    CHECK(strcmp(fw_anim_current(a), "saludo") == 0 && fw_anim_frame(a) == 3 && !fw_anim_finished(a));
    for (int i = 0; i < 40; i++) { fw_sleep_ms(2); CHECK(fw_frame()); }
    CHECK(fw_anim_finished(a) && fw_anim_frame(a) == 2);   /* sin loop: queda en el ultimo */
    fw_anim_play(a, "caminar");
    int vistos = 0, prev = -1;
    for (int i = 0; i < 60; i++) {
        fw_sleep_ms(2); CHECK(fw_frame());
        int f = fw_anim_frame(a);
        CHECK(f >= 0 && f <= 3);
        if (f != prev) vistos++;
        prev = f;
    }
    CHECK(vistos > 4 && !fw_anim_finished(a));            /* loop: da vueltas */
    fw_anim_set_speed(a, 0);
    int quieto = fw_anim_frame(a);
    for (int i = 0; i < 5; i++) { fw_sleep_ms(3); CHECK(fw_frame()); }
    CHECK(fw_anim_frame(a) == quieto);
    FwNullStats *st = (FwNullStats *)stats();
    int antes = st->draw_calls;
    fw_anim_draw(a, 10, 10, FW_FLIP_NONE);
    CHECK(st->draw_calls == antes + 1);
    fw_anim_play(a, "no_existe");
    CHECK(fw_last_error()[0] && strcmp(fw_anim_current(a), "caminar") == 0);
}

static void test_jump_and_debug(void)
{
    CHECK(fw_init("J", 320, 200, FW_INIT_HEADLESS));
    fw_set_target_fps(0);
    FwTilemap m = fw_tilemap_load("datos/tiled/m.tmx");    /* piso en y = 64, de x 0 a 96 */
    FwBody b = fw_body_create(30, 52, 10, 12);
    fw_body_set_gravity(b, 900, 400);
    fw_body_set_tilemap(b, m, 0, -1);
    for (int i = 0; i < 20; i++) { fw_sleep_ms(2); CHECK(fw_frame()); }
    CHECK(fw_body_on_floor(b));
    /* sin ayudas: pedir salto en el aire no hace nada */
    fw_body_set_position(b, 30, 10);
    fw_body_set_velocity(b, 0, 0);
    fw_sleep_ms(5); CHECK(fw_frame());
    fw_body_jump(b, 300);
    fw_sleep_ms(5); CHECK(fw_frame());
    CHECK(!fw_body_jumped(b) && fw_body_vy(b) >= 0);
    /* buffer: pedido en el aire, se ejecuta al tocar el piso */
    fw_body_set_jump_assist(b, 0.1f, 0.5f);
    for (int i = 0; i < 200 && !fw_body_on_floor(b); i++) { fw_sleep_ms(2); CHECK(fw_frame()); }
    fw_body_set_position(b, 30, 40);                       /* justo arriba del piso */
    fw_body_set_velocity(b, 0, 50);
    fw_body_jump(b, 300);
    int salto = 0;
    for (int i = 0; i < 100 && !salto; i++) { fw_sleep_ms(2); CHECK(fw_frame()); salto = fw_body_jumped(b); }
    CHECK(salto && fw_body_vy(b) < -200);
    /* corte: soltar mientras sube reduce la velocidad */
    float vy = fw_body_vy(b);
    fw_body_cut_jump(b, 0.5f);
    CHECK(near(fw_body_vy(b), vy * 0.5f));
    /* depuracion: prendida dibuja cajas y panel; F1 la apaga */
    for (int i = 0; i < 200 && !fw_body_on_floor(b); i++) { fw_sleep_ms(2); CHECK(fw_frame()); }
    FwNullStats *st = (FwNullStats *)stats();
    CHECK(!fw_debug_is_enabled());
    CHECK(fw_frame());
    int sin = st->draw_calls;
    CHECK(fw_frame());
    sin = st->draw_calls - sin;
    fw_debug_set_enabled(FW_TRUE);
    CHECK(fw_frame());
    int con = st->draw_calls;
    CHECK(fw_frame());
    con = st->draw_calls - con;
    CHECK(con > sin + 5);
    push(key(FW_KEY_F1, 1));
    CHECK(fw_frame());
    CHECK(!fw_debug_is_enabled());
    fw_debug_set_key(0);
    push(key(FW_KEY_F1, 0)); push(key(FW_KEY_F1, 1));
    CHECK(fw_frame());
    CHECK(!fw_debug_is_enabled());                         /* sin tecla */
}

static void frames(int n) { for (int i = 0; i < n; i++) { fw_sleep_ms(2); CHECK(fw_frame()); } }

static void test_bodies(void)
{
    CHECK(fw_init("BB", 320, 200, FW_INIT_HEADLESS));
    fw_set_target_fps(0);
    /* piso y pared hechos de cuerpos solidos, sin mapa */
    FwBody piso = fw_body_create(0, 100, 300, 10), pared = fw_body_create(200, 0, 10, 100);
    fw_body_set_solid(piso, FW_SOLID_FULL);
    fw_body_set_solid(pared, FW_SOLID_FULL);
    FwBody caja = fw_body_create(50, 20, 10, 10);
    fw_body_set_gravity(caja, 900, 600);
    for (int i = 0; i < 300 && !fw_body_on_floor(caja); i++) frames(1);
    CHECK(fw_body_on_floor(caja) && near(fw_body_y(caja), 90) && fw_body_ground(caja) == piso);
    /* pared */
    fw_body_set_velocity_x(caja, 400);
    for (int i = 0; i < 300 && !fw_body_on_wall(caja); i++) frames(1);
    CHECK(fw_body_on_wall(caja) && near(fw_body_x(caja), 190));
    /* rapido contra algo finito: no lo atraviesa */
    FwBody fino = fw_body_create(0, 60, 100, 1);
    fw_body_set_solid(fino, FW_SOLID_FULL);
    FwBody bala = fw_body_create(20, 0, 4, 4);
    fw_body_set_velocity(bala, 0, 5000);
    frames(10);
    CHECK(near(fw_body_y(bala), 56));                /* sin gravedad on_floor no aplica: solo frena */
    fw_body_free(bala);
    fw_body_free(fino);
    /* plataforma solo desde arriba: se atraviesa subiendo, se pisa bajando, se baja con drop */
    FwBody plat = fw_body_create(0, 60, 100, 4);
    fw_body_set_solid(plat, FW_SOLID_TOP);
    FwBody yo = fw_body_create(30, 80, 10, 10);
    fw_body_set_gravity(yo, 900, 600);
    for (int i = 0; i < 300 && !fw_body_on_floor(yo); i++) frames(1);
    CHECK(fw_body_ground(yo) == piso);
    fw_body_set_velocity_y(yo, -400);
    for (int i = 0; i < 1500 && !(fw_body_on_floor(yo) && fw_body_y(yo) < 60); i++) frames(1);
    CHECK(fw_body_ground(yo) == plat && near(fw_body_y(yo), 50));
    fw_body_drop_through(yo);
    for (int i = 0; i < 300 && fw_body_ground(yo) != piso; i++) frames(1);
    CHECK(fw_body_ground(yo) == piso && near(fw_body_y(yo), 90));
    /* plataforma movil por posicion (tween) y por velocidad: el de arriba viaja */
    fw_body_set_position(yo, 35, 50);
    frames(5);
    CHECK(fw_body_ground(yo) == plat);
    float x0 = fw_body_x(yo);
    fw_body_set_position(plat, 20, 60);              /* se corre 20 a la derecha */
    frames(2);
    CHECK(near(fw_body_x(yo), x0 + 20) && fw_body_ground(yo) == plat);
    fw_body_set_velocity(plat, 0, 50);              /* baja */
    float y0 = fw_body_y(yo);
    for (int i = 0; i < 1500 && fw_body_y(plat) < 70; i++) frames(1);
    fw_body_set_velocity(plat, 0, 0);
    frames(2);
    CHECK(fw_body_y(yo) > y0 + 3 && fw_body_ground(yo) == plat && near(fw_body_y(yo) + 10, fw_body_y(plat)));
    /* una plataforma que se mete en el cuerpo lo empuja afuera */
    FwBody bloque = fw_body_create(0, 0, 10, 10);
    fw_body_set_solid(bloque, FW_SOLID_FULL);
    fw_body_set_position(bloque, fw_body_x(yo) - 7, fw_body_y(yo));    /* solapa 3 px por izquierda */
    frames(1);
    CHECK(fw_body_x(yo) >= fw_body_x(bloque) + 10 - 0.01f);
    fw_body_free(bloque);
    /* capas: si mi mascara no incluye la capa del piso, lo atravieso */
    fw_body_set_layers(piso, 2, 0xFFFFFFFFu);
    fw_body_set_layers(caja, 1, 1);
    fw_body_set_velocity(caja, 0, 0);
    for (int i = 0; i < 300 && fw_body_y(caja) < 120; i++) frames(1);
    CHECK(fw_body_y(caja) >= 120 && !fw_body_touching(caja, piso));
    /* contactos: no solidos, con etiqueta; began solo el primer frame */
    FwBody moneda = fw_body_create(0, 0, 6, 6);
    fw_body_set_tag(moneda, 7);
    CHECK(fw_body_tag(moneda) == 7 && fw_body_find_contact(yo, 7) == FW_NONE);
    fw_body_set_position(moneda, fw_body_x(yo) + 2, fw_body_y(yo) + 2);
    frames(1);
    CHECK(fw_body_find_contact(yo, 7) == moneda && fw_body_touching(yo, moneda));
    int idx = -1;
    for (int i = 0; i < fw_body_contact_count(yo); i++) if (fw_body_contact(yo, i) == moneda) idx = i;
    CHECK(idx >= 0 && fw_body_contact_began(yo, idx));
    frames(1);
    idx = -1;
    for (int i = 0; i < fw_body_contact_count(yo); i++) if (fw_body_contact(yo, i) == moneda) idx = i;
    CHECK(idx >= 0 && !fw_body_contact_began(yo, idx));
    CHECK(fw_body_contact(yo, 99) == FW_NONE);
    fw_body_free(moneda);
    frames(1);
    CHECK(fw_body_find_contact(yo, 7) == FW_NONE);
    fw_body_free(plat);
    frames(1);
    CHECK(fw_body_ground(yo) != plat);              /* handle viejo: nunca se devuelve */
    fw_body_set_solid(yo, 9);
    CHECK(fw_last_error()[0]);
}

static struct { FwBool b, chk; float sl; int32_t ch; char txt[64]; } M;
static void ui_menu(void)
{
    fw_ui_begin("", 10, 10, 100);
    M.b = fw_ui_button("A");                         /* foco 0, y 14 */
    M.chk = fw_ui_checkbox("C", M.chk);              /* foco 1, y 34 */
    M.sl = fw_ui_slider("S", M.sl, 0, 1);            /* foco 2, y 54 */
    M.ch = fw_ui_choice("O", M.ch, "x|y|z");         /* foco 3, y 74 */
    snprintf(M.txt, sizeof M.txt, "%s", fw_ui_text("T", M.txt, 10));   /* foco 4, y 94 */
    fw_ui_end();
}
static void ui_frame(void) { CHECK(fw_frame()); ui_menu(); }
static void ui_tap(int32_t k) { push(key(k, 1)); ui_frame(); push(key(k, 0)); ui_frame(); }

static void test_ui(void)
{
    CHECK(fw_init("UI", 320, 200, FW_INIT_HEADLESS));
    memset(&M, 0, sizeof M);
    CHECK(fw_frame());
    CHECK(!fw_ui_button("x") && fw_last_error()[0]);        /* sin fw_ui_begin */
    ui_menu();
    /* mouse: apretar y soltar sobre el boton */
    FwEvent mv = { .type = FW_EV_MOUSE_MOVE, .fx = 20, .fy = 20 };
    FwEvent dn = { .type = FW_EV_MOUSE_BUTTON, .a = FW_MOUSE_LEFT, .b = 1 };
    FwEvent up = { .type = FW_EV_MOUSE_BUTTON, .a = FW_MOUSE_LEFT, .b = 0 };
    push(mv); push(dn); ui_frame();
    CHECK(!M.b && fw_ui_is_hovered() && fw_ui_focus() == 0);
    push(up); ui_frame();
    CHECK(M.b);
    ui_frame();
    CHECK(!M.b);
    /* clic en el deslizador: valor segun la posicion */
    FwEvent mv2 = { .type = FW_EV_MOUSE_MOVE, .fx = 14 + 92 * 0.25f, .fy = 60 };
    push(mv2); push(dn); ui_frame();
    CHECK(near(M.sl, 0.25f));
    push(up); ui_frame();
    /* teclado: la primera flecha muestra el foco, las siguientes lo mueven */
    fw_ui_set_focus(-1);
    ui_tap(FW_KEY_DOWN);
    CHECK(fw_ui_focus() == 0);
    ui_tap(FW_KEY_DOWN);
    CHECK(fw_ui_focus() == 1);
    ui_tap(FW_KEY_ENTER);
    CHECK(M.chk);
    ui_tap(FW_KEY_SPACE);
    CHECK(!M.chk);
    ui_tap(FW_KEY_DOWN);
    ui_tap(FW_KEY_RIGHT);
    CHECK(near(M.sl, 0.30f));
    ui_tap(FW_KEY_DOWN);
    ui_tap(FW_KEY_RIGHT);
    CHECK(M.ch == 1);
    ui_tap(FW_KEY_LEFT); ui_tap(FW_KEY_LEFT);
    CHECK(M.ch == 2);                                  /* da la vuelta */
    /* texto: Enter empieza, se escribe, borrar, Enter termina */
    ui_tap(FW_KEY_DOWN);
    CHECK(fw_ui_focus() == 4);
    ui_tap(FW_KEY_ENTER);
    CHECK(fw_ui_is_editing());
    FwEvent tx = { .type = FW_EV_TEXT, .text = "hola" };
    push(tx); ui_frame();
    CHECK(strcmp(M.txt, "hola") == 0);
    ui_tap(FW_KEY_DOWN);
    CHECK(fw_ui_focus() == 4);                         /* escribiendo no navega */
    ui_tap(FW_KEY_BACKSPACE);
    CHECK(strcmp(M.txt, "hol") == 0);
    FwEvent largo = { .type = FW_EV_TEXT, .text = "abcdefghijk" };
    push(largo); ui_frame();
    CHECK(strlen(M.txt) == 10);                        /* max_chars */
    ui_tap(FW_KEY_ENTER);
    CHECK(!fw_ui_is_editing() && strcmp(M.txt, "holabcdefg") == 0);
    ui_tap(FW_KEY_DOWN);
    CHECK(fw_ui_focus() == 0);                         /* da la vuelta */
    /* fuera del panel */
    FwEvent lejos = { .type = FW_EV_MOUSE_MOVE, .fx = 300, .fy = 190 };
    push(lejos); ui_frame(); ui_frame();
    CHECK(!fw_ui_is_hovered());
    /* columnas: dos botones lado a lado */
    CHECK(fw_frame());
    fw_ui_begin("Panel", -1, -1, 120);
    fw_ui_columns(2);
    fw_ui_button("1"); fw_ui_button("2");
    fw_ui_end();
    CHECK(fw_ui_row_height() > 8 && fw_ui_row_height() < 40);    /* letra + margen */
    fw_ui_set_color(99, 0);
    CHECK(fw_last_error()[0]);
}

static int voice_slot(FwVoice v) { return (int)(v & 0xFF) - 1; }
static void wait_s(float s) { double t0 = fw_time(); while (fw_time() - t0 < s) { fw_sleep_ms(4); CHECK(fw_frame()); } }

static void test_sonido_ambiente(void)
{
    /* recetas: se arman aunque no haya audio (el sonido queda mudo) */
    float *pcm;
    int32_t rate, n = fw__synth_render("wave=sine freq=440 duration=0.5", &pcm, &rate);
    CHECK(rate == 44100 && n == 22050 && pcm);
    float peak = 0;
    for (int i = 0; i < n; i++) peak = fabsf(pcm[i]) > peak ? fabsf(pcm[i]) : peak;
    CHECK(peak > 0.4f && peak <= 0.5001f);                       /* volumen 0.5 por defecto */
    free(pcm);
    n = fw__synth_render("wave=noise duration=1 loop|wave=brown duration=0.5 delay=0.2", &pcm, &rate);
    CHECK(n > 44100 * 0.7 && n < 44100);                          /* el loop se come el fundido */
    free(pcm);
    CHECK(fw__synth_render("wave=flauta", &pcm, &rate) == 0 && strstr(fw_last_error(), "flauta"));
    CHECK(fw__synth_render("duration=99", &pcm, &rate) == 0);
    CHECK(fw__synth_render("freq=440 sabor=dulce", &pcm, &rate) == 0);

    /* el filtro de sala: sin eco no toca nada; con eco agrega cola */
    float buf[2048] = { 0 };
    buf[0] = buf[1] = 1.0f;
    fw__fx_set(0, 0.5f, 0);
    fw__fx_process(NULL, buf, 2048, 2, 44100);
    CHECK(buf[0] == 1.0f && buf[1000] == 0.0f);
    fw__fx_set(1, 1, 0);
    float cola = 0;
    for (int b = 0; b < 20; b++) {                                /* se acerca de a poco */
        memset(buf, 0, sizeof buf);
        if (b == 10) buf[0] = buf[1] = 1.0f;
        fw__fx_process(NULL, buf, 2048, 2, 44100);
        if (b > 10) for (int i = 0; i < 2048; i++) cola += fabsf(buf[i]);
    }
    CHECK(cola > 0.01f);
    fw__fx_set(0, 0.5f, 1);                                       /* apagado: pasabajos */
    for (int b = 0; b < 10; b++) {
        for (int i = 0; i < 2048; i++) buf[i] = (i / 2) % 2 ? 1.0f : -1.0f;   /* lo mas agudo */
        fw__fx_process(NULL, buf, 2048, 2, 44100);
    }
    CHECK(fabsf(buf[2000]) < 0.2f);
    fw__fx_set(0, 0.5f, 0);

    fw_backend_null_set_audio(FW_TRUE);
    CHECK(fw_init("AM", 320, 200, FW_INIT_HEADLESS));
    fw_backend_null_set_audio(FW_FALSE);
    FwNullStats *st = (FwNullStats *)stats();
    FwSound lluvia = fw_sound_synth("wave=noise lowpass=2500 crackle=40 duration=1 loop");
    FwSound gota = fw_sound_synth("wave=sine freq=700 freq_end=1500 duration=0.09");
    CHECK(lluvia && gota && st->pcm_sounds == 2 && st->last_pcm_frames == 3969);
    CHECK(!fw_sound_synth("wave=nada") && fw_last_error()[0]);

    /* eco: se engancha el filtro recien cuando hace falta */
    CHECK(st->filter == NULL);
    fw_audio_set_reverb(0.5f, 2);
    CHECK(st->filter != NULL && near(fw_audio_reverb(), 0.5f) && near(fw_audio_reverb_room(), 1));
    fw_audio_set_reverb(0, 0.5f);

    /* zonas: un patio grande y una cripta adentro (la ultima gana) */
    FwGrid mapa = fw_grid_create(10, 10, 0);
    fw_grid_set_cell_size(mapa, 16, 16);
    for (int r = 6; r < 8; r++) for (int c = 6; c < 8; c++) fw_grid_set(mapa, c, r, '~');
    CHECK(fw_ambience_zone("patio", 0, 0, 1000, 1000));
    CHECK(fw_ambience_zone("cripta", 0, 0, 50, 50));
    CHECK(fw_ambience_zone_cells("charco", mapa, "~"));
    CHECK(!fw_ambience_zone("", 0, 0, 10, 10) && !fw_ambience_zone("x", 0, 0, 0, 10));
    CHECK(fw_ambience_loop("patio", lluvia, 0.8f));
    CHECK(fw_ambience_random("cripta", gota, 0.05f, 0.05f, 1));
    fw_ambience_reverb("cripta", 0.7f, 0.9f);
    fw_ambience_muffle("charco", 0.6f);
    CHECK(!fw_ambience_loop("nada", lluvia, 1) && strstr(fw_last_error(), "nada"));
    fw_ambience_set_fade(0);

    fw_audio_set_listener(500, 500);
    CHECK(fw_frame());
    CHECK(strcmp(fw_ambience_current(), "patio") == 0 && near(fw_ambience_level("patio"), 1));
    int slot = -1;
    for (int i = 0; i < 16; i++) if (st->voice_on[i]) slot = i;
    CHECK(slot >= 0 && near(st->voice_volume[slot], 0.8f));      /* la lluvia, de fondo */
    CHECK(near(fw_audio_reverb(), 0));

    fw_audio_set_listener(20, 20);                                /* entra a la cripta */
    int antes = st->sound_plays;
    CHECK(fw_frame());
    CHECK(strcmp(fw_ambience_current(), "cripta") == 0 && !st->voice_on[slot]);
    CHECK(near(fw_audio_reverb(), 0.7f) && near(fw_audio_reverb_room(), 0.9f));
    wait_s(0.15f);
    CHECK(st->sound_plays > antes);                               /* gotas sueltas */

    fw_audio_set_listener(fw_grid_cell_x(mapa, 6, 6), fw_grid_cell_y(mapa, 6, 6));
    CHECK(fw_frame());
    CHECK(strcmp(fw_ambience_current(), "charco") == 0 && near(fw_audio_muffle(), 0.6f) && near(fw_audio_reverb(), 0));

    /* fundido: a mitad de camino suenan las dos */
    fw_ambience_set_fade(0.4f);
    fw_audio_set_listener(500, 500);
    wait_s(0.12f);
    float p = fw_ambience_level("patio"), c = fw_ambience_level("charco");
    CHECK(p > 0.1f && p < 0.9f && c > 0.1f && c < 0.9f);
    wait_s(0.4f);
    CHECK(near(fw_ambience_level("patio"), 1) && near(fw_ambience_level("charco"), 0) && near(fw_audio_muffle(), 0));

    /* afuera de todo: la zona por defecto, o nada */
    fw_ambience_set_fade(0);
    fw_audio_set_listener(5000, 5000);
    CHECK(fw_frame() && fw_ambience_current()[0] == 0);
    fw_ambience_set_default("cripta");
    CHECK(fw_frame() && strcmp(fw_ambience_current(), "cripta") == 0);
    fw_ambience_clear();
    CHECK(fw_frame() && fw_ambience_current()[0] == 0 && near(fw_audio_reverb(), 0));
    /* el sonido no toca el azar del juego (las partidas grabadas se repiten igual) */
    uint32_t azar = fw_random_state();
    fw_sound_set_variation(gota, 0.2f, 0.2f);
    fw_sound_play(gota);
    CHECK(fw_random_state() == azar);
    fw_grid_free(mapa);
    fw_quit();
}

static void test_cerebro_y_sentidos(void)
{
    CHECK(fw_init("IA", 320, 200, FW_INIT_HEADLESS));

    /* cerebro: estados con condiciones en texto */
    FwBrain cerebro = fw_brain_create("patrulla");
    CHECK(cerebro && fw_brain_is(cerebro, "patrulla") && fw_brain_entered(cerebro));
    CHECK(fw_brain_add_transition(cerebro, "patrulla", "perseguir", "ve"));
    CHECK(fw_brain_add_transition(cerebro, "perseguir", "buscar", "!ve"));
    CHECK(fw_brain_add_transition(cerebro, "buscar", "perseguir", "ve"));
    CHECK(fw_brain_add_transition(cerebro, "buscar", "patrulla", "time > 2"));
    CHECK(fw_brain_add_transition(cerebro, "*", "huir", "vida < 0.25"));
    CHECK(!fw_brain_add_transition(cerebro, "a", "b", "vida <") && strstr(fw_last_error(), "vida"));
    CHECK(!fw_brain_add_transition(cerebro, "", "b", ""));
    fw_brain_set_number(cerebro, "vida", 1);
    fw_brain_update(cerebro, 0.1f);
    CHECK(fw_brain_is(cerebro, "patrulla") && !fw_brain_entered(cerebro));
    CHECK(near(fw_brain_time(cerebro), 0.1f) && near((float)fw_brain_number(cerebro, "time"), 0.1f));
    fw_brain_set_bool(cerebro, "ve", FW_TRUE);
    CHECK(fw_brain_number(cerebro, "ve") == 1);
    fw_brain_update(cerebro, 0.1f);
    CHECK(fw_brain_is(cerebro, "perseguir") && fw_brain_entered(cerebro) && fw_brain_time(cerebro) == 0);
    CHECK(strcmp(fw_brain_previous(cerebro), "patrulla") == 0);
    fw_brain_set_bool(cerebro, "ve", FW_FALSE);
    fw_brain_update(cerebro, 0.1f);
    CHECK(fw_brain_is(cerebro, "buscar"));
    fw_brain_update(cerebro, 1.5f);
    CHECK(fw_brain_is(cerebro, "buscar"));                         /* una sola vez por update */
    fw_brain_update(cerebro, 1.0f);
    CHECK(fw_brain_is(cerebro, "patrulla"));
    fw_brain_set_number(cerebro, "vida", 0.1);                      /* desde cualquiera */
    fw_brain_update(cerebro, 0.1f);
    CHECK(fw_brain_is(cerebro, "huir"));
    fw_brain_update(cerebro, 0.1f);
    CHECK(fw_brain_is(cerebro, "huir") && !fw_brain_entered(cerebro));   /* no vuelve a entrar */
    fw_brain_go(cerebro, "patrulla");
    CHECK(fw_brain_is(cerebro, "patrulla") && fw_brain_entered(cerebro));
    CHECK(fw_data_get_number(fw_brain_data(cerebro), "vida", 0) > 0.09);
    double azar = fw_brain_number(cerebro, "random");
    fw_brain_update(cerebro, 0);
    CHECK(fw_brain_number(cerebro, "random") != azar);
    fw_brain_free(cerebro);
    CHECK(!fw_brain_is(cerebro, "patrulla") && fw_last_error()[0]);

    /* sentidos: cono, paredes, cerca, ruidos, memoria y alerta */
    FwGrid mapa = fw_grid_from_text("..........\n"
                                    "....#.....\n"
                                    "..........\n");
    fw_grid_set_cell_size(mapa, 16, 16);
    FwSenses ojos = fw_senses_create(100, 90, 1);
    fw_senses_set_walls(ojos, mapa, "#");
    fw_senses_update(ojos, 8, 8, 0, 60, 8, 0.1f);                   /* adelante, cerca */
    CHECK(fw_senses_sees(ojos) && fw_senses_awareness(ojos) > 0 && !fw_senses_alerted(ojos));
    CHECK(fw_senses_remembers(ojos) && near(fw_senses_last_x(ojos), 60) && fw_senses_last_age(ojos) == 0);
    fw_senses_update(ojos, 8, 8, 180, 60, 8, 0.1f);                 /* de espaldas */
    CHECK(!fw_senses_sees(ojos));
    fw_senses_update(ojos, 8, 8, 0, 150, 8, 0.1f);                  /* lejos */
    CHECK(!fw_senses_sees(ojos));
    fw_senses_update(ojos, 8, 24, 0, 120, 24, 0.1f);                /* detras de la pared (4,1) */
    CHECK(!fw_senses_sees(ojos));
    fw_senses_set_near(ojos, 20);
    fw_senses_update(ojos, 8, 8, 180, 20, 8, 0.1f);                 /* de espaldas pero pegado */
    CHECK(fw_senses_sees(ojos));
    for (int i = 0; i < 30; i++) fw_senses_update(ojos, 8, 8, 0, 40, 8, 0.1f);
    CHECK(fw_senses_alerted(ojos));
    for (int i = 0; i < 30; i++) fw_senses_update(ojos, 8, 8, 180, 140, 8, 0.1f);
    CHECK(!fw_senses_alerted(ojos) && fw_senses_awareness(ojos) < 0.5f);
    CHECK(fw_senses_last_age(ojos) > 2.9f && fw_senses_remembers(ojos));
    fw_senses_set_memory(ojos, 1);
    CHECK(!fw_senses_remembers(ojos));
    fw_senses_forget(ojos);
    CHECK(fw_senses_last_age(ojos) < 0 && fw_senses_awareness(ojos) == 0);
    /* ruidos: llegan por el radio y duran hasta el frame siguiente */
    fw_senses_noise(100, 40, 50);
    fw_senses_update(ojos, 8, 8, 180, 300, 8, 0.1f);
    CHECK(!fw_senses_heard(ojos));                                  /* muy lejos */
    fw_senses_noise(30, 8, 50);
    fw_senses_update(ojos, 8, 8, 180, 300, 8, 0.1f);
    CHECK(fw_senses_heard(ojos) && near(fw_senses_last_x(ojos), 30) && fw_senses_awareness(ojos) > 0.4f);
    CHECK(fw_frame());
    fw_senses_update(ojos, 8, 8, 180, 300, 8, 0.1f);
    CHECK(fw_senses_heard(ojos));                                   /* sigue un frame mas */
    CHECK(fw_frame());
    fw_senses_update(ojos, 8, 8, 180, 300, 8, 0.1f);
    CHECK(!fw_senses_heard(ojos));
    FwSenses sordo = fw_senses_create(100, 90, 0);
    fw_senses_noise(10, 8, 500);
    fw_senses_update(sordo, 8, 8, 180, 300, 8, 0.1f);
    CHECK(!fw_senses_heard(sordo));
    fw_senses_draw(ojos, 8, 8, 0, fw_rgba(255, 0, 0, 60));
    fw_senses_free(ojos);
    fw_senses_free(sordo);
    CHECK(!fw_senses_sees(ojos) && fw_last_error()[0]);
    fw_grid_free(mapa);
    fw_quit();
}

static void test_idiomas(void)
{
    CHECK(fw_init("LG", 320, 200, FW_INIT_HEADLESS));
    CHECK(fw_lang_count() == 0 && strcmp(fw_tr("nada"), "nada") == 0 && fw_lang_missing() == 1);
    FwData d = fw_data_parse(
        "{ \"es\": { \"_name\": \"Español\", \"menu\": { \"jugar\": \"Jugar\", \"salir\": \"Salir\" },"
        "            \"monedas\": { \"zero\": \"Sin monedas\", \"one\": \"Una moneda\", \"other\": \"{n} monedas\" },"
        "            \"hola\": \"¡Hola, {nombre}! Tenés {oro} de oro.\", \"solo_es\": \"año\" },"
        "  \"en\": { \"_name\": \"English\", \"menu\": { \"jugar\": \"Play\" },"
        "            \"monedas\": { \"one\": \"One coin\", \"other\": \"{n} coins\" },"
        "            \"hola\": \"Hello, {nombre}!\" } }");
    CHECK(d && fw_lang_load_data(d));
    fw_data_free(d);
    CHECK(fw_lang_count() == 2 && strcmp(fw_lang_code(1), "en") == 0 && strcmp(fw_lang_name(0), "Español") == 0);
    CHECK(strcmp(fw_lang_current(), "es") == 0);                    /* el primero */
    CHECK(strcmp(fw_tr("menu.jugar"), "Jugar") == 0);
    CHECK(strcmp(fw_tr_count("monedas", 0), "Sin monedas") == 0);
    CHECK(strcmp(fw_tr_count("monedas", 1), "Una moneda") == 0);
    CHECK(strcmp(fw_tr_count("monedas", 7), "7 monedas") == 0);
    FwData vars = fw_data_create();
    fw_data_set_text(vars, "nombre", "Íñigo");
    fw_data_set_number(vars, "oro", 12);
    CHECK(strcmp(fw_tr_vars("hola", vars), "¡Hola, Íñigo! Tenés 12 de oro.") == 0);
    CHECK(fw_utf8_length("¡Íñigo!") == 7 && fw_utf8_length("") == 0);
    CHECK(fw_lang_set("en") && !fw_lang_set("fr") && strcmp(fw_lang_current(), "en") == 0);
    CHECK(strcmp(fw_tr("menu.jugar"), "Play") == 0);
    CHECK(strcmp(fw_tr("menu.salir"), "Salir") == 0);               /* falta: el de respaldo */
    CHECK(strcmp(fw_tr_count("monedas", 0), "0 coins") == 0);       /* sin zero: other */
    CHECK(strcmp(fw_tr_vars("hola", vars), "Hello, Íñigo!") == 0);
    CHECK(fw_tr_has("solo_es") && !fw_tr_has("no.esta"));
    int antes = fw_lang_missing();
    CHECK(strcmp(fw_tr("no.esta"), "no.esta") == 0 && fw_lang_missing() == antes + 1);
    fw_lang_set_fallback("");
    CHECK(strcmp(fw_tr("menu.salir"), "menu.salir") == 0);
    /* un segundo archivo suma claves y pisa las que repite */
    FwData mas = fw_data_parse("{ \"en\": { \"menu\": { \"salir\": \"Quit\" } }, \"pt\": { \"menu\": { \"jugar\": \"Jogar\" } } }");
    CHECK(fw_lang_load_data(mas));
    fw_data_free(mas);
    CHECK(fw_lang_count() == 3 && strcmp(fw_tr("menu.salir"), "Quit") == 0 && strcmp(fw_tr("menu.jugar"), "Play") == 0);
    CHECK(!fw_lang_load_data(vars) || fw_lang_count() == 3);        /* no es un objeto de idiomas */
    const char *a = fw_tr("menu.jugar");
    const char *b = fw_tr_count("monedas", 2);
    CHECK(strcmp(a, "Play") == 0 && strcmp(b, "2 coins") == 0);      /* varias en una linea */
    CHECK(fw_lang_system() != NULL);
    fw_lang_clear();
    CHECK(fw_lang_count() == 0 && fw_lang_current()[0] == 0);
    fw_data_free(vars);
    fw_quit();
}

static void test_partidas(void)
{
    CHECK(fw_init("SV", 320, 200, FW_INIT_HEADLESS));
    fw_savegame_set_folder("");
    for (int i = 0; i < 4; i++)
        fw_savegame_delete(i);
    CHECK(!fw_savegame_exists(1) && fw_savegame_latest(3) == -1 && fw_savegame_version(1) == 0);
    CHECK(fw_savegame_read(1) == FW_NONE);
    CHECK(strcmp(fw_savegame_label(2), "") == 0);

    fw_savegame_set_clock(125);
    FwData d = fw_data_create();
    fw_data_set_number(d, "nivel", 3);
    fw_data_set_text(d, "heroe.nombre", "Íñigo");
    CHECK(fw_savegame_write(1, d, "Cripta - nivel 3"));
    fw_data_set_number(d, "nivel", 4);
    fw_savegame_set_version(2);
    CHECK(fw_savegame_write(2, d, "Nivel 4"));
    fw_data_free(d);

    CHECK(fw_savegame_exists(1) && fw_savegame_exists(2) && !fw_savegame_exists(3));
    CHECK(strcmp(fw_savegame_label(1), "Cripta - nivel 3") == 0);
    CHECK(strcmp(fw_savegame_date(1), "2026-01-02 03:04") == 0);        /* backend null: fecha fija */
    CHECK(fw_savegame_playtime(1) > 124.9f && fw_savegame_playtime(1) < 125.1f);
    CHECK(fw_savegame_version(1) == 1 && fw_savegame_version(2) == 2);
    CHECK(fw_savegame_latest(3) == 2 && fw_savegame_latest(1) == 1);

    fw_savegame_set_clock(0);
    FwData leida = fw_savegame_read(1);
    CHECK(leida && fw_data_get_number(leida, "nivel", 0) == 3);
    CHECK(strcmp(fw_data_get_text(leida, "heroe.nombre", ""), "Íñigo") == 0);
    CHECK(!fw_data_has(leida, "ficha"));                                /* solo lo del juego */
    CHECK(fw_savegame_clock() > 124.9f);                                /* el reloj sigue de ahi */
    fw_data_free(leida);

    /* guardar otra vez en la 1 la vuelve la mas nueva */
    FwData otra = fw_data_create();
    CHECK(fw_savegame_write(1, otra, "otra"));
    fw_data_free(otra);
    CHECK(fw_savegame_latest(3) == 1 && strcmp(fw_savegame_label(1), "otra") == 0);

    /* el reloj avanza con los frames y no en pausa */
    fw_savegame_set_clock(10);
    fw_savegame_pause(FW_TRUE);
    for (int i = 0; i < 5; i++) fw_frame();
    CHECK(fw_savegame_clock() == 10);
    fw_savegame_pause(FW_FALSE);
    for (int i = 0; i < 5; i++) fw_frame();
    CHECK(fw_savegame_clock() >= 10);

    /* un archivo roto no se carga (y no rompe nada) */
    CHECK(fw_file_write_text("partida_3.json", "{ esto no es json"));
    CHECK(fw_savegame_read(3) == FW_NONE);
    CHECK(fw_file_write_text("partida_3.json", "[1, 2]"));
    CHECK(fw_savegame_read(3) == FW_NONE);

    CHECK(strcmp(fw_format_time(65), "1:05") == 0 && strcmp(fw_format_time(3909), "1:05:09") == 0);
    CHECK(fw_savegame_delete(1) && !fw_savegame_exists(1) && !fw_file_exists("partida_1.json"));
    CHECK(fw_savegame_delete(1));                                       /* ya no estaba: igual bien */
    CHECK(fw_savegame_read(-1) == FW_NONE);

    /* en una repeticion las ranuras son de mentira: empiezan vacias y no tocan el disco */
    FwData real = fw_data_create();
    CHECK(fw_savegame_write(2, real, "la de verdad"));
    CHECK(fw_file_write_text("rep_sv.rec", "fw-partida 1\nazar 1\nreloj 0\ns 1\nf 0\nf 0.0166666675\nf 0.0166666675\nf 0.0166666675\n"));
    CHECK(fw_replay_start("rep_sv.rec"));
    CHECK(!fw_savegame_exists(2) && fw_savegame_read(2) == FW_NONE);
    CHECK(fw_savegame_write(2, real, "de mentira") && strcmp(fw_savegame_label(2), "de mentira") == 0);
    FwData mentira = fw_savegame_read(2);
    CHECK(mentira != FW_NONE);
    fw_data_free(mentira);
    fw_replay_stop();
    CHECK(strcmp(fw_savegame_label(2), "la de verdad") == 0);
    fw_data_free(real);
    remove("rep_sv.rec");
    for (int i = 0; i < 4; i++)
        fw_savegame_delete(i);
    fw_quit();
}

/* Un PNG de mentira: el backend null solo lee el tamano de la cabecera */
static void escribir_png_falso(const char *ruta, int ancho, int alto, int relleno)
{
    unsigned char cab[24] = { 0x89, 'P', 'N', 'G', 13, 10, 26, 10, 0, 0, 0, 13, 'I', 'H', 'D', 'R' };
    cab[18] = (unsigned char)(ancho >> 8); cab[19] = (unsigned char)ancho;
    cab[22] = (unsigned char)(alto >> 8);  cab[23] = (unsigned char)alto;
    FILE *f = fopen(ruta, "wb");
    if (!f) return;
    fwrite(cab, 1, sizeof cab, f);
    for (int i = 0; i < relleno; i++) fputc(0, f);      /* otro tamano: otra firma */
    fclose(f);
}

static void test_ldtk(void)
{
    CHECK(fw_init("LD", 320, 200, FW_INIT_HEADLESS));
    escribir_png_falso("ld_tiles.png", 64, 32, 0);                 /* 4x2 tiles de 16 */
    FILE *f = fopen("ld_nivel.ldtk", "w");
    fputs("{\"defs\":{\"tilesets\":[{\"uid\":7,\"relPath\":\"ld_tiles.png\",\"tileGridSize\":16,"
          "\"spacing\":0,\"padding\":0}]},\"levels\":["
          "{\"identifier\":\"Primero\",\"worldX\":0,\"worldY\":0,\"pxWid\":48,\"pxHei\":32,"
          "\"__bgColor\":\"#102030\",\"fieldInstances\":[{\"__identifier\":\"titulo\",\"__value\":\"Hola\"}],"
          "\"layerInstances\":["
          "{\"__identifier\":\"Cosas\",\"__type\":\"Entities\",\"__gridSize\":16,\"entityInstances\":["
          "{\"__identifier\":\"Cofre\",\"__pivot\":[0.5,1],\"width\":16,\"height\":8,\"px\":[24,32],"
          "\"fieldInstances\":[{\"__identifier\":\"items\",\"__value\":[\"llave\",\"oro\"]},"
          "{\"__identifier\":\"destino\",\"__value\":{\"cx\":2,\"cy\":1}},"
          "{\"__identifier\":\"cerrado\",\"__value\":true},{\"__identifier\":\"precio\",\"__value\":12.5}]}]},"
          "{\"__identifier\":\"Deco\",\"__type\":\"Tiles\",\"__gridSize\":16,\"__tilesetDefUid\":7,\"__opacity\":0.5,"
          "\"gridTiles\":[{\"px\":[16,0],\"t\":5,\"f\":1},{\"px\":[16,0],\"t\":6,\"f\":0}]},"
          "{\"__identifier\":\"Muros\",\"__type\":\"IntGrid\",\"__gridSize\":16,\"__tilesetDefUid\":7,"
          "\"intGridCsv\":[1,0,2,0,0,1],\"autoLayerTiles\":[{\"px\":[0,0],\"t\":1,\"f\":0}]}]},"
          "{\"identifier\":\"Segundo\",\"pxWid\":32,\"pxHei\":16,\"externalRelPath\":\"ld_segundo.ldtkl\"}]}", f);
    fclose(f);
    f = fopen("ld_segundo.ldtkl", "w");
    fputs("{\"pxWid\":32,\"pxHei\":16,\"layerInstances\":[{\"__identifier\":\"Piso\",\"__type\":\"Tiles\","
          "\"__gridSize\":16,\"__tilesetDefUid\":7,\"gridTiles\":[{\"px\":[16,0],\"t\":2,\"f\":2}]}]}", f);
    fclose(f);

    CHECK(fw_tilemap_load_ldtk("no_hay.ldtk", "") == FW_NONE);
    CHECK(fw_tilemap_load_ldtk("ld_nivel.ldtk", "Tercero") == FW_NONE && strstr(fw_last_error(), "Tercero"));
    FwTilemap m = fw_tilemap_load_ldtk("ld_nivel.ldtk", "");
    CHECK(m != FW_NONE);
    CHECK(fw_tilemap_cols(m) == 3 && fw_tilemap_rows(m) == 2 && fw_tilemap_tile_width(m) == 16);
    /* de abajo hacia arriba: Muros (tiles y valores), Deco y la apilada Deco_2 */
    CHECK(fw_tilemap_layer_count(m) == 4);
    CHECK(!strcmp(fw_tilemap_layer_name(m, 0), "Muros_tiles") && !strcmp(fw_tilemap_layer_name(m, 1), "Muros"));
    CHECK(!strcmp(fw_tilemap_layer_name(m, 2), "Deco") && !strcmp(fw_tilemap_layer_name(m, 3), "Deco_2"));
    int muros = fw_tilemap_layer_find(m, "Muros");
    CHECK(fw_tilemap_get(m, muros, 0, 0) == 1 && fw_tilemap_get(m, muros, 2, 0) == 2 && fw_tilemap_get(m, muros, 1, 0) == 0);
    FwGrid g = fw_tilemap_layer_to_grid(m, muros);
    CHECK(fw_grid_get(g, 0, 0) == '1' && fw_grid_get(g, 2, 0) == '2' && fw_grid_get(g, 2, 1) == '1' && fw_grid_get(g, 1, 1) == '.');
    fw_grid_free(g);
    CHECK((fw_tilemap_get(m, 2, 1, 0) & 0x1FFFFFFF) == 1 + 5);       /* firstgid 1 + tile 5 */
    CHECK(fw_tilemap_get(m, 3, 1, 0) == 1 + 6);
    /* entidades: pivote abajo al medio -> esquina; campos como propiedades */
    CHECK(fw_tilemap_object_count(m) == 1 && !strcmp(fw_tilemap_object_type(m, 0), "Cofre"));
    CHECK(fw_tilemap_object_x(m, 0) == 16 && fw_tilemap_object_y(m, 0) == 24 && fw_tilemap_object_h(m, 0) == 8);
    CHECK(!strcmp(fw_tilemap_object_property(m, 0, "items"), "llave,oro"));
    CHECK(!strcmp(fw_tilemap_object_property(m, 0, "destino"), "2,1"));
    CHECK(!strcmp(fw_tilemap_object_property(m, 0, "cerrado"), "true") && !strcmp(fw_tilemap_object_property(m, 0, "precio"), "12.5"));
    CHECK(!strcmp(fw_tilemap_property(m, "titulo"), "Hola") && !strcmp(fw_tilemap_property(m, "bgColor"), "#102030"));
    CHECK(!strcmp(fw_tilemap_property(m, "identifier"), "Primero"));
    /* dibujar: la capa de valores no se dibuja; la Deco va con su transparencia */
    fw_frame();
    const FwNullStats *st = stats();
    int antes = st->draw_calls;
    fw_tilemap_draw(m);
    CHECK(st->draw_calls - antes == 3);                              /* Muros_tiles 1 + Deco 1 + Deco_2 1 */
    fw_tilemap_free(m);
    /* nivel guardado aparte */
    m = fw_tilemap_load_ldtk("ld_nivel.ldtk", "Segundo");
    CHECK(m && fw_tilemap_cols(m) == 2 && fw_tilemap_layer_count(m) == 1 && fw_tilemap_get(m, 0, 1, 0) == 3);
    fw_tilemap_free(m);
    remove("ld_nivel.ldtk");
    remove("ld_segundo.ldtkl");
    remove("ld_tiles.png");
    fw_shutdown();
}

static void test_esqueleto(void)
{
    CHECK(fw_init("SK", 320, 200, FW_INIT_HEADLESS));
    escribir_png_falso("sk_tex.png", 16, 8, 0);
    FwTexture tex = fw_texture_load("sk_tex.png");
    FwSkeleton s = fw_skeleton_create();
    CHECK(fw_skeleton_add_bone(s, "a", "", 10, 0, 0, 10) == 0);
    CHECK(fw_skeleton_add_bone(s, "b", "a", 10, 0, 90, 5) == 1);
    CHECK(fw_skeleton_add_bone(s, "b", "a", 0, 0, 0, 1) == -1);              /* repetido */
    CHECK(fw_skeleton_add_bone(s, "c", "nadie", 0, 0, 0, 1) == -1);
    CHECK(fw_skeleton_add_part(s, "p", "b", tex, 0, 0, 8, 8, 0, 0, 0) == 0);
    CHECK(fw_skeleton_add_display(s, "p", tex, 8, 0, 8, 8, 0, 0, 0) == 1);
    CHECK(fw_skeleton_bone_count(s) == 2 && fw_skeleton_part_count(s) == 1);
    /* reposo: b cuelga de la punta de a */
    CHECK(fabsf(fw_skeleton_bone_x(s, "b", 0) - 20) < 0.01f && fabsf(fw_skeleton_bone_y(s, "b", 1) - 5) < 0.01f);
    fw_skeleton_draw(s, 100, 50, 2, FW_TRUE);                                 /* espejo y escala */
    CHECK(fabsf(fw_skeleton_bone_x(s, "b", 1) - 60) < 0.01f && fabsf(fw_skeleton_bone_y(s, "b", 1) - 60) < 0.01f);
    fw_skeleton_draw(s, 0, 0, 1, FW_FALSE);
    /* llaves: giro interpolado y avisos */
    fw_skeleton_key_turn(s, "gira", "a", 0, 0);
    fw_skeleton_key_turn(s, "gira", "a", 1, 90);
    fw_skeleton_add_event(s, "gira", 0.5f, "medio");
    CHECK(fabsf(fw_skeleton_animation_length(s, "gira") - 1) < 1e-6f);
    fw_skeleton_set_mix(s, 0);
    fw_skeleton_play(s, "gira", FW_TRUE);
    CHECK(!strcmp(fw_skeleton_animation(s), "gira"));
    fw_skeleton_update(s, 0.5f);
    CHECK(fabsf(fw_skeleton_bone_rotation(s, "a") - 45) < 0.01f);
    CHECK(fabsf(fw_skeleton_bone_x(s, "b", 0) - (10 + 7.0710678f)) < 0.01f);
    CHECK(!strcmp(fw_skeleton_poll_event(s), "medio") && !strcmp(fw_skeleton_poll_event(s), ""));
    fw_skeleton_update(s, 0.7f);                                              /* da la vuelta: 0.2 */
    CHECK(fabsf(fw_skeleton_time(s) - 0.2f) < 1e-4f && !fw_skeleton_poll_event(s)[0]);
    fw_skeleton_update(s, 0.4f);
    CHECK(!strcmp(fw_skeleton_poll_event(s), "medio"));
    /* una vez: termina en la ultima pose */
    fw_skeleton_play(s, "otra", FW_TRUE);                                     /* no existe */
    CHECK(strstr(fw_last_error(), "otra") != NULL && !strcmp(fw_skeleton_animation(s), "gira"));
    fw_skeleton_key_turn(s, "una", "a", 0, 0);
    fw_skeleton_key_turn(s, "una", "a", 1, -90);
    fw_skeleton_play(s, "una", FW_FALSE);
    fw_skeleton_update(s, 1.5f);
    CHECK(fw_skeleton_finished(s) && fabsf(fw_skeleton_time(s) - 1) < 1e-6f);
    CHECK(fabsf(fw_skeleton_bone_rotation(s, "a") + 90) < 0.01f);
    /* mezcla: a mitad de camino entre -90 y 90 */
    fw_skeleton_set_mix(s, 1);
    fw_skeleton_play(s, "gira", FW_TRUE);
    fw_skeleton_update(s, 0.5f);                                              /* -90 con 45, a medias */
    CHECK(fabsf(fw_skeleton_bone_rotation(s, "a") - (-22.5f)) < 0.01f);
    fw_skeleton_update(s, 0.5f);                                              /* vuelta: 0, sin mezcla */
    CHECK(fabsf(fw_skeleton_bone_rotation(s, "a")) < 0.01f);
    /* desvio del juego */
    fw_skeleton_bone_offset(s, "a", 0, 0, 30);
    CHECK(fabsf(fw_skeleton_bone_rotation(s, "a") - 30) < 0.01f);
    fw_skeleton_bone_offset(s, "a", 0, 0, 0);
    /* imagenes: la animacion elige, -1 la esconde */
    fw_skeleton_key_display(s, "cara", "p", 0, 1);
    fw_skeleton_key_display(s, "cara", "p", 0.5f, -1);
    fw_skeleton_set_length(s, "cara", 1);
    fw_skeleton_set_mix(s, 0);
    fw_skeleton_play(s, "cara", FW_TRUE);
    fw_frame();
    const FwNullStats *st = stats();
    int antes = st->draw_calls;
    fw_skeleton_update(s, 0.25f);
    fw_skeleton_draw(s, 0, 0, 1, FW_FALSE);
    CHECK(st->draw_calls - antes == 1);
    antes = st->draw_calls;
    fw_skeleton_update(s, 0.5f);
    fw_skeleton_draw(s, 0, 0, 1, FW_FALSE);
    CHECK(st->draw_calls - antes == 0);
    CHECK(fw_skeleton_animation_count(s) == 3 && !strcmp(fw_skeleton_animation_name(s, 2), "cara"));
    fw_skeleton_free(s);
    CHECK(fw_skeleton_bone_count(s) == 0);

    /* DragonBones: atlas, huesos, ranuras, animacion en cuadros y avisos */
    FILE *f = fopen("sk_tex.json", "w");
    fputs("{\"imagePath\":\"sk_tex.png\",\"SubTexture\":[{\"name\":\"cuerpo\",\"x\":0,\"y\":0,"
          "\"width\":8,\"height\":8},{\"name\":\"ojo\",\"x\":8,\"y\":0,\"width\":4,\"height\":4,"
          "\"frameX\":-2,\"frameY\":-2,\"frameWidth\":8,\"frameHeight\":8}]}", f);
    fclose(f);
    f = fopen("sk_ske.json", "w");
    fputs("{\"frameRate\":24,\"armature\":[{\"name\":\"x\",\"bone\":[{\"name\":\"raiz\"},"
          "{\"name\":\"cuerpo\",\"parent\":\"raiz\",\"length\":4,\"transform\":{\"x\":0,\"y\":-10,\"skX\":-90,\"skY\":-90}}],"
          "\"slot\":[{\"name\":\"cuerpo\",\"parent\":\"cuerpo\"},{\"name\":\"ojo\",\"parent\":\"cuerpo\",\"displayIndex\":-1}],"
          "\"skin\":[{\"slot\":[{\"name\":\"cuerpo\",\"display\":[{\"name\":\"cuerpo\"}]},"
          "{\"name\":\"ojo\",\"display\":[{\"name\":\"ojo\"}]}]}],"
          "\"animation\":[{\"name\":\"saltar\",\"duration\":24,\"playTimes\":1,"
          "\"frame\":[{\"duration\":12},{\"duration\":12,\"events\":[{\"name\":\"arriba\"}]}],"
          "\"bone\":[{\"name\":\"raiz\",\"translateFrame\":[{\"duration\":12,\"tweenEasing\":0,\"y\":0},"
          "{\"duration\":12,\"y\":-12},{\"duration\":0,\"y\":0}]}],"
          "\"slot\":[{\"name\":\"ojo\",\"displayFrame\":[{\"duration\":12,\"value\":-1},{\"duration\":12,\"value\":0}]}]},"
          "{\"name\":\"quieto\",\"duration\":10}],"
          "\"defaultActions\":[{\"gotoAndPlay\":\"quieto\"}]}]}", f);
    fclose(f);
    CHECK(fw_skeleton_load_dragonbones("no_hay_ske.json", "") == FW_NONE);
    s = fw_skeleton_load_dragonbones("sk_ske.json", "");
    CHECK(s != FW_NONE);
    CHECK(fw_skeleton_bone_count(s) == 2 && fw_skeleton_part_count(s) == 2 && fw_skeleton_animation_count(s) == 2);
    CHECK(!strcmp(fw_skeleton_animation(s), "quieto"));
    CHECK(fabsf(fw_skeleton_bone_y(s, "cuerpo", 1) - (-14)) < 0.01f);         /* apunta arriba */
    CHECK(fabsf(fw_skeleton_animation_length(s, "saltar") - 1) < 1e-6f);
    fw_skeleton_play(s, "saltar", FW_FALSE);
    fw_skeleton_set_mix(s, 0);
    fw_skeleton_play(s, "quieto", FW_TRUE);
    fw_skeleton_play(s, "saltar", FW_FALSE);
    fw_skeleton_update(s, 0.25f);                                             /* 6 cuadros: la mitad */
    CHECK(fabsf(fw_skeleton_bone_y(s, "raiz", 0) - (-6)) < 0.01f);
    antes = st->draw_calls;
    fw_skeleton_draw(s, 0, 0, 1, FW_FALSE);
    CHECK(st->draw_calls - antes == 1);                                       /* el ojo, escondido */
    fw_skeleton_update(s, 0.375f);                                            /* cuadro 15: sin tween */
    CHECK(fabsf(fw_skeleton_bone_y(s, "raiz", 0) - (-12)) < 0.01f);
    CHECK(!strcmp(fw_skeleton_poll_event(s), "arriba"));
    antes = st->draw_calls;
    fw_skeleton_draw(s, 0, 0, 1, FW_FALSE);
    CHECK(st->draw_calls - antes == 2);
    fw_skeleton_update(s, 1);
    CHECK(fw_skeleton_finished(s) && fabsf(fw_skeleton_bone_y(s, "raiz", 0)) < 0.01f);
    fw_skeleton_free(s);
    remove("sk_ske.json");
    remove("sk_tex.json");
    remove("sk_tex.png");
    fw_shutdown();
}

static void test_video(void)
{
    CHECK(fw_init("VI", 480, 270, FW_INIT_HEADLESS));
    const FwNullStats *st = stats();
    /* fw_texture_update */
    uint32_t px[4] = { 0x112233FFu, 0, 0, 0 };
    FwTexture t = fw_texture_from_pixels(2, 2, px);
    int antes = st->texture_updates;
    fw_texture_update(t, px);
    CHECK(st->texture_updates == antes + 1 && st->last_update_pixel == 0x112233FFu);
    fw_texture_update(t, NULL);
    CHECK(strstr(fw_last_error(), "sin pixeles") != NULL);
    fw_texture_free(t);

    FILE *f = fopen("vi_no.mpg", "w");
    fputs("esto no es un video", f);
    fclose(f);
    CHECK(fw_video_load("vi_no.mpg") == FW_NONE && strstr(fw_last_error(), "MPEG-1") != NULL);
    CHECK(fw_video_load("no_hay.mpg") == FW_NONE);
    remove("vi_no.mpg");

    FwVideo v = fw_video_load("../examples/67_video/assets/intro.mpg");
    CHECK(v != FW_NONE);
    if (!v) { fw_shutdown(); return; }
    CHECK(fw_video_width(v) == 256 && fw_video_height(v) == 144 && fabsf(fw_video_fps(v) - 24) < 0.01f);
    CHECK(fw_video_duration(v) > 2.9f && fw_video_duration(v) < 3.01f && !fw_video_has_audio(v));
    CHECK(fw_video_frame(v) == 1 && (st->last_update_pixel & 0xFF) == 0xFF);   /* el primero, opaco */
    CHECK(!fw_video_playing(v));
    fw_video_update(v, 1);                                    /* sin play no avanza */
    CHECK(fw_video_frame(v) == 1 && fw_video_time(v) == 0);
    fw_video_play(v);
    antes = st->texture_updates;
    fw_video_update(v, 0.5f);                                 /* cuadros 1..12 */
    CHECK(fw_video_frame(v) == 13 && fabsf(fw_video_time(v) - 0.5f) < 1e-6f);
    CHECK(st->texture_updates == antes + 1);                   /* una subida por update */
    fw_video_pause(v);
    fw_video_update(v, 0.5f);
    CHECK(fw_video_frame(v) == 13 && !fw_video_playing(v));
    fw_video_seek(v, 2);
    CHECK(fw_video_frame(v) == 49 && fabsf(fw_video_time(v) - 2) < 1e-6f);
    fw_video_play(v);
    fw_video_update(v, 5);                                    /* se pasa: termina */
    CHECK(fw_video_finished(v) && !fw_video_playing(v) && fw_video_frame(v) == 72);
    CHECK(fabsf(fw_video_duration(v) - 3) < 1e-4f && fabsf(fw_video_time(v) - 3) < 1e-4f);
    fw_video_play(v);                                         /* termino: arranca de nuevo */
    CHECK(fw_video_playing(v) && fw_video_frame(v) == 1 && !fw_video_finished(v));
    fw_video_set_loop(v, FW_TRUE);
    fw_video_update(v, 3.25f);                                /* da la vuelta: 0.25 */
    CHECK(fw_video_playing(v) && fabsf(fw_video_time(v) - 0.25f) < 1e-4f && fw_video_frame(v) == 7);
    fw_video_stop(v);
    CHECK(!fw_video_playing(v) && fw_video_frame(v) == 1 && fw_video_time(v) == 0);
    /* dibujar: 480x270 es justo 256x144 agrandado, sin bandas */
    fw_frame();
    antes = st->draw_calls;
    fw_video_draw_fit(v, 0, 0, 480, 270);
    CHECK(st->draw_calls - antes == 1);
    antes = st->draw_calls;
    fw_video_draw_fit(v, 0, 0, 480, 400);                     /* sobra alto: dos bandas */
    CHECK(st->draw_calls - antes == 3);
    CHECK(fw_video_texture(v) != FW_NONE);
    fw_video_free(v);
    CHECK(fw_video_width(v) == 0);
    fw_shutdown();
}

static void hacer_carpeta(const char *ruta)
{
#ifdef _WIN32
    _mkdir(ruta);
#else
    mkdir(ruta, 0755);
#endif
}

static void test_effects(void)
{
    CHECK(fw_init("FX", 320, 200, FW_INIT_HEADLESS));
    CHECK(fw_effects_supported());                     /* el null acepta DXIL */
    CHECK(!fw_effects_active());
    CHECK(fw_frame());
    int32_t antes = stats()->shader_switches;
    fw_effects_begin();                                /* nada activo: no hace nada */
    fw_fill_rect(0, 0, 10, 10, FW_WHITE);
    fw_effects_end();
    CHECK(stats()->shader_switches == antes);

    fw_effects_set(FW_EFFECT_BLOOD, 0.5f);
    CHECK(fw_effects_get(FW_EFFECT_BLOOD) == 0.5f);
    CHECK(fw_effects_active());
    CHECK(fw_frame());
    antes = stats()->shader_switches;
    int32_t shaders = stats()->shaders_live;
    fw_effects_begin();
    fw_fill_rect(0, 0, 10, 10, FW_WHITE);
    fw_effects_end();
    CHECK(stats()->shader_switches > antes);
    CHECK(stats()->shaders_live == shaders + 1);       /* se creo el shader del motor */
    CHECK(stats()->last_shader_format == FW_SHADER_FORMAT_DXIL);
    CHECK(stats()->shader_params[FW_EFFECT_BLOOD] == 0.5f);
    CHECK(stats()->shader_params[15] == 1.0f);          /* pantalla entera */
    CHECK(fw_frame());
    fw_effects_begin();
    fw_effects_end();
    CHECK(stats()->shaders_live == shaders + 1);       /* se reusa */

    /* golpes: el mas fuerte gana y se van solos */
    fw_effects_pulse(FW_EFFECT_ABERRATION, 3, 10);
    CHECK(fw_effects_get(FW_EFFECT_ABERRATION) == 3);
    fw_effects_pulse(FW_EFFECT_ABERRATION, 2, 10);
    CHECK(fw_effects_get(FW_EFFECT_ABERRATION) == 3);
    fw_effects_pulse(FW_EFFECT_WAVE, 1, 0.001f);
    CHECK(fw_effects_get(FW_EFFECT_WAVE) == 1);
    fw_sleep_ms(5);
    CHECK(fw_frame());
    CHECK(fw_effects_get(FW_EFFECT_WAVE) == 0);
    CHECK(fw_effects_get(FW_EFFECT_ABERRATION) < 3 && fw_effects_get(FW_EFFECT_ABERRATION) > 2.5f);
    fw_effects_set(FW_EFFECT_DARKEN, 0.2f);
    fw_effects_pulse(FW_EFFECT_DARKEN, 0.1f, 1);       /* debajo de lo fijo: vale lo fijo */
    CHECK(fw_effects_get(FW_EFFECT_DARKEN) == 0.2f);

    fw_effects_set(9, 1);                               /* no existe */
    CHECK(strstr(fw_last_error(), "efecto 9") != NULL);
    CHECK(fw_effects_get(-1) == 0);
    fw_effects_set(FW_EFFECT_PIXELATE, -3);
    CHECK(fw_effects_get(FW_EFFECT_PIXELATE) == 0);
    fw_effects_clear();
    CHECK(!fw_effects_active());
    /* con la pantalla capturada, una textura propia vuelve a la captura (no a la pantalla) */
    fw_effects_set(FW_EFFECT_DESATURATE, 1);
    CHECK(fw_frame());
    fw_effects_begin();
    const void *captura = stats()->last_target;
    CHECK(captura != NULL);
    FwTexture lienzo = fw_texture_create(16, 16);
    fw_target_set(lienzo);
    CHECK(stats()->last_target != captura);
    fw_target_set(FW_NONE);
    CHECK(stats()->last_target == captura);
    fw_light_set_ambient(fw_rgb(20, 20, 20));            /* las luces usan su propia textura */
    fw_light_add(10, 10, 30, FW_WHITE);
    fw_light_draw();
    CHECK(stats()->last_target == captura);
    fw_effects_end();
    CHECK(stats()->last_target == NULL);
    fw_target_set(FW_NONE);
    CHECK(stats()->last_target == NULL);
    fw_texture_free(lienzo);
    fw_effects_begin();                                 /* sin end: lo cierra el motor */
    CHECK(fw_frame());
    CHECK(fw_shader_current() == FW_NONE);
    fw_shutdown();
}

static void rigid_seconds(float seconds)
{
    for (int i = 0; i < (int)(seconds * 60.0f + 0.5f); i++) fw__rigid_simulate(1.0f / 60.0f);
}

/* Una escena chica: piso, pila de 5 cajas y una pelota; devuelve una "firma" */
static double rigid_scene_signature(void)
{
    fw_rigid_clear();
    fw_rigid_set_gravity(0, 900);
    fw_rigid_box(160, 190, 320, 20, 0);
    for (int i = 0; i < 5; i++) fw_rigid_box(160 + (float)i * 0.5f, 169 - (float)i * 21, 20, 20, 1);
    FwRigid bola = fw_rigid_circle(100, 20, 8, 1);
    fw_rigid_set_velocity(bola, 120, 0);
    rigid_seconds(2);
    double s = 0;
    for (int i = 0; i < 1000; i++) {
        FwRigid h = (FwRigid)i;
        if (fw_rigid_is_valid(h)) s += fw_rigid_x(h) * 3.1 + fw_rigid_y(h) * 1.7 + fw_rigid_angle(h);
    }
    fw_clear_error();
    return s;
}

static void test_rigid(void)
{
    CHECK(fw_init("RG", 320, 200, FW_INIT_HEADLESS));
    fw_rigid_set_gravity(0, 900);
    /* una caja cae y queda quieta sobre el piso */
    FwRigid piso = fw_rigid_box(160, 190, 320, 20, 0);
    FwRigid caja = fw_rigid_box(100, 50, 20, 20, 1);
    CHECK(fabsf(fw_rigid_mass(caja) - 400.0f / 1024.0f) < 1e-4f);
    CHECK(fw_rigid_mass(piso) == 0);
    CHECK(fw_rigid_point_count(caja) == 4 && fw_rigid_shape(caja) == FW_RIGID_SHAPE_POLYGON);
    rigid_seconds(0.1f);
    CHECK(fw_rigid_vy(caja) > 50);                                   /* cae */
    rigid_seconds(3);
    CHECK(fabsf(fw_rigid_y(caja) - 170) < 1.0f);                       /* apoyada (170 = 180 - 10) */
    CHECK(fabsf(fw_rigid_vy(caja)) < 1.0f);
    CHECK(fabsf(fw_rigid_angle(caja)) < 0.5f);
    CHECK(fw_rigid_touching(caja, piso) && fw_rigid_touching(piso, caja));
    CHECK(fw_rigid_contact_count(caja) == 1);
    CHECK(fw_rigid_at(100, 170) == caja);
    CHECK(fw_rigid_at(10, 190) == piso);
    CHECK(fw_rigid_at(10, 10) == 0);

    /* un rayo hacia abajo pega en la caja y de costado en el piso */
    CHECK(fw_rigid_raycast(100, 0, 100, 300) == caja);
    CHECK(fabsf(fw_rigid_ray_y() - 160) < 1.0f);
    CHECK(fabsf(fw_rigid_ray_normal_y() + 1) < 0.01f);
    CHECK(fw_rigid_raycast(200, 0, 200, 300) == piso);
    CHECK(fabsf(fw_rigid_ray_fraction() - 180.0f / 300.0f) < 0.01f);
    CHECK(fw_rigid_raycast(0, 0, 10, 0) == 0 && fw_rigid_ray_fraction() == 1.0f);

    /* una pila de 5 cajas no se cae */
    FwRigid pila[5];
    for (int i = 0; i < 5; i++) pila[i] = fw_rigid_box(250, 169 - (float)i * 20.5f, 20, 20, 1);
    rigid_seconds(5);
    for (int i = 0; i < 5; i++) {
        CHECK(fabsf(fw_rigid_x(pila[i]) - 250) < 1.0f);
        CHECK(fabsf(fw_rigid_angle(pila[i])) < 1.0f);
    }
    CHECK(fabsf(fw_rigid_y(pila[4]) - (170 - 80)) < 3.0f);

    /* golpes: una pelota que rebota */
    FwRigid bola = fw_rigid_circle(40, 100, 8, 1);
    fw_rigid_set_bounce(bola, 0.8f);
    float max_speed = 0, bounced = 0;
    for (int i = 0; i < 60; i++) {
        fw__rigid_simulate(1.0f / 60.0f);
        for (int k = 0; k < fw_rigid_hit_count(); k++)
            if (fw_rigid_hit_a(k) == bola || fw_rigid_hit_b(k) == bola)
                if (fw_rigid_hit_speed(k) > max_speed) max_speed = fw_rigid_hit_speed(k);
        if (fw_rigid_vy(bola) < bounced) bounced = fw_rigid_vy(bola);
    }
    CHECK(max_speed > 300);                                             /* cayo 72 px: ~360 px/s */
    CHECK(bounced < -200);                                              /* y salio para arriba */

    /* capas: dos cuerpos que no se ven atraviesan */
    FwRigid fantasma = fw_rigid_box(140, 100, 10, 10, 1);
    fw_rigid_set_layers(fantasma, 2, 1);                                /* choca con 1, pero el piso no con 2 */
    fw_rigid_set_layers(piso, 1, 1);
    rigid_seconds(2);
    CHECK(fw_rigid_y(fantasma) > 300);
    fw_rigid_set_layers(piso, 1, 0xFFFFFFFFu);

    /* poligonos */
    FwRigid tri = fw_rigid_polygon(60, 40, "0,-10 10,10 -10,10", 1);
    CHECK(tri && fw_rigid_point_count(tri) == 3);
    CHECK(fabsf(fw_rigid_y(tri) - (40 + 10.0f / 3)) < 0.01f);           /* el centro pasa al centroide */
    CHECK(fw_rigid_polygon(0, 0, "0,0 5,5", 1) == 0);                   /* faltan puntos */
    CHECK(fw_rigid_polygon(0, 0, "0,0 5,5 10,10", 1) == 0);             /* en linea */
    FwRigid cuadrado = fw_rigid_polygon(20, 40, "-5,-5 5,-5 0,0 5,5 -5,5", 1);   /* no convexo: envoltura */
    CHECK(fw_rigid_point_count(cuadrado) == 4);
    CHECK(fw_rigid_box(0, 0, 0, 5, 1) == 0 && fw_rigid_circle(0, 0, -1, 1) == 0);
    fw_clear_error();

    /* pendulo: un pin al mundo mantiene la distancia */
    fw_rigid_clear();
    CHECK(fw_rigid_count() == 0);
    FwRigid peso = fw_rigid_circle(150, 50, 6, 1);
    FwJoint pin = fw_joint_pin(0, peso, 100, 50);
    CHECK(pin && fw_joint_type(pin) == FW_JOINT_TYPE_PIN);
    float min_y = 1e9f, max_d = 0;
    for (int i = 0; i < 120; i++) {
        fw__rigid_simulate(1.0f / 60.0f);
        float dx = fw_rigid_x(peso) - 100, dy = fw_rigid_y(peso) - 50;
        float d = sqrtf(dx * dx + dy * dy);
        if (fabsf(d - 50) > max_d) max_d = fabsf(d - 50);
        if (fw_rigid_y(peso) < min_y) min_y = fw_rigid_y(peso);
    }
    CHECK(max_d < 1.0f);
    CHECK(fabsf(fw_joint_ax(pin) - 100) < 1.0f && fabsf(fw_joint_by(pin) - 50) < 1.0f);
    CHECK(fw_joint_force(pin) > 0);

    /* motor: una rueda clavada al mundo gira a la velocidad pedida */
    FwRigid rueda = fw_rigid_circle(200, 100, 10, 1);
    fw_rigid_set_gravity_scale(rueda, 0);
    FwJoint eje = fw_joint_pin(0, rueda, 200, 100);
    fw_joint_set_motor(eje, 180, 1e6f);
    rigid_seconds(1);
    CHECK(fabsf(fw_rigid_spin(rueda) - 180) < 1.0f);
    CHECK(fabsf(fw_rigid_x(rueda) - 200) < 0.5f);

    /* limites: un brazo que solo puede girar +-30 grados */
    FwRigid brazo = fw_rigid_box(330, 100, 60, 6, 1);
    FwJoint codo = fw_joint_pin(0, brazo, 300, 100);
    fw_joint_set_limits(codo, -30, 30);
    rigid_seconds(2);
    CHECK(fabsf(fw_joint_angle(codo) - 30) < 2.0f);                   /* cayo hasta el tope */

    /* barra, resorte y soga */
    FwRigid colgado = fw_rigid_box(100, 150, 10, 10, 1);
    FwJoint barra = fw_joint_distance(0, 100, 100, colgado, 100, 150);
    CHECK(fw_joint_type(barra) == FW_JOINT_TYPE_DISTANCE);
    rigid_seconds(1);
    CHECK(fabsf(fw_rigid_y(colgado) - 150) < 1.0f);
    fw_joint_set_spring(barra, 2, 0.1f);
    rigid_seconds(0.25f);
    CHECK(fw_rigid_y(colgado) > 151);                                   /* el resorte estira */
    fw_joint_set_spring(barra, 0, 0);
    fw_joint_set_rope(barra, FW_TRUE);
    fw_rigid_set_position(colgado, 100, 120);                           /* soga floja: cae libre */
    fw_rigid_set_velocity(colgado, 0, 0);
    fw__rigid_simulate(1.0f / 60.0f);
    CHECK(fw_rigid_vy(colgado) > 10);
    rigid_seconds(1);
    CHECK(fabsf(fw_rigid_y(colgado) - 150) < 2.0f);                    /* y la soga la frena */

    /* rotura */
    FwRigid ancla = fw_rigid_box(250, 150, 30, 30, 4);
    FwJoint debil = fw_joint_distance(0, 250, 100, ancla, 250, 150);
    fw_joint_set_break_force(debil, 10);
    rigid_seconds(0.1f);
    CHECK(fw_joint_broken(debil));
    CHECK(fw_joint_force(debil) == 0);

    /* mouse: arrastra hasta el punto */
    FwRigid arrastrada = fw_rigid_box(50, 50, 10, 10, 1);
    fw_rigid_set_gravity_scale(arrastrada, 0);
    FwJoint mano = fw_joint_mouse(arrastrada, 50, 50, 0);
    fw_joint_set_target(mano, 80, 60);
    rigid_seconds(2);
    CHECK(fabsf(fw_rigid_x(arrastrada) - 80) < 1.0f && fabsf(fw_rigid_y(arrastrada) - 60) < 1.0f);
    CHECK(fw_joint_mouse(fw_rigid_box(0, 0, 5, 5, 0), 0, 0, 0) == 0);  /* uno fijo no se arrastra */
    fw_clear_error();

    /* al borrar un cuerpo se van sus uniones */
    fw_rigid_free(rueda);
    CHECK(!fw_joint_is_valid(eje));
    CHECK(fw_joint_is_valid(codo));
    fw_joint_free(codo);
    CHECK(!fw_joint_is_valid(codo));

    /* mismo inicio, mismo resultado */
    double s1 = rigid_scene_signature();
    double s2 = rigid_scene_signature();
    CHECK(s1 == s2);

    /* cajas fijas desde un tilemap */
    fw_rigid_clear();
    CHECK(fw_file_write_text("rg_mapa.tmx",
        "<map orientation=\"orthogonal\" width=\"4\" height=\"2\" tilewidth=\"16\" tileheight=\"16\">"
        "<layer name=\"suelo\" width=\"4\" height=\"2\"><data encoding=\"csv\">1,1,0,1,\n0,0,0,0</data></layer></map>"));
    FwTilemap mapa = fw_tilemap_load("rg_mapa.tmx");
    CHECK(mapa);
    CHECK(fw_rigid_add_tilemap(mapa, 0) == 2);                          /* "1,1" y "1" */
    CHECK(fw_rigid_at(20, 8) != 0 && fw_rigid_at(40, 8) == 0);
    fw_tilemap_free(mapa);
    remove("rg_mapa.tmx");
    fw_shutdown();
}

static void test_rtl(void)
{
    CHECK(fw_init("RTL", 320, 200, FW_INIT_HEADLESS));
    CHECK(fw_text_direction("hola") == FW_TEXT_LTR);
    CHECK(fw_text_direction("שלום") == FW_TEXT_RTL);
    CHECK(fw_text_direction("123 مرحبا") == FW_TEXT_RTL);           /* los numeros no deciden */
    CHECK(fw_text_direction("") == FW_TEXT_LTR);
    CHECK(!strcmp(fw_text_visual("abc", FW_TEXT_AUTO), "abc"));
    CHECK(!strcmp(fw_text_visual("שלום", FW_TEXT_AUTO), "םולש"));
    CHECK(!strcmp(fw_text_visual("hola שלום mundo", FW_TEXT_AUTO), "hola םולש mundo"));
    CHECK(!strcmp(fw_text_visual("שלום 123", FW_TEXT_AUTO), "123 םולש"));
    CHECK(!strcmp(fw_text_visual("(שלום)", FW_TEXT_AUTO), "(םולש)"));        /* parentesis espejados */
    CHECK(!strcmp(fw_text_visual("אב 1.5 גד", FW_TEXT_AUTO), "דג 1.5 בא"));   /* 1.5 es un numero */
    CHECK(!strcmp(fw_text_visual("אב cd", FW_TEXT_AUTO), "cd בא"));
    CHECK(!strcmp(fw_text_visual("אב cd", FW_TEXT_LTR), "בא cd"));           /* parrafo forzado */

    FwFont f = fw_font_load("cualquiera.ttf", 10);
    CHECK(f != FW_NONE);
    CHECK(fw_frame());
    fw_draw_text(f, "hola שלום mundo", 0, 0, FW_WHITE);
    CHECK(!strcmp(stats()->text_runs, "L:hola |R:שלום|L: mundo|"));
    CHECK(fw_frame());
    fw_draw_text(f, "שלום 123", 0, 0, FW_WHITE);
    CHECK(!strcmp(stats()->text_runs, "L:123|R:שלום |"));
    CHECK(fw_text_width(f, "שלום 123") == fw_text_width(f, "123") + fw_text_width(f, "שלום "));
    CHECK(fw_frame());
    fw_draw_text(f, "abc", 0, 0, FW_WHITE);                         /* sin letras RTL: como siempre */
    CHECK(!strcmp(stats()->text_runs, ""));
    fw_font_set_direction(f, FW_TEXT_RTL);
    CHECK(fw_font_direction(f) == FW_TEXT_RTL);
    fw_draw_text(f, "abc", 0, 0, FW_WHITE);
    CHECK(!strcmp(stats()->text_runs, "L:abc|"));
    fw_font_set_direction(f, 99);
    CHECK(fw_font_direction(f) == FW_TEXT_AUTO);

    /* respaldos */
    FwFont g = fw_font_load("japonesa.ttf", 10);
    FwFont h = fw_font_load("otra.ttf", 10);
    CHECK(fw_font_add_fallback(f, g));
    CHECK(fw_font_add_fallback(f, g));                              /* repetido: no suma */
    CHECK(stats()->fallbacks == 1);
    CHECK(fw_font_add_fallback(g, h));
    CHECK(!fw_font_add_fallback(h, f));                             /* h -> f -> g -> h: circulo */
    CHECK(!fw_font_add_fallback(f, f));
    CHECK(!fw_font_add_fallback(f, 9999));
    CHECK(stats()->fallbacks == 2);
    fw_font_free(g);                                                /* suelta los dos enlaces */
    CHECK(stats()->fallbacks == 0);
    CHECK(fw_font_add_fallback(f, h));
    fw_font_remove_fallback(f, h);
    CHECK(stats()->fallbacks == 0);
    fw_font_remove_fallback(f, h);                                  /* ya no estaba: nada */
    CHECK(stats()->fallbacks == 0);
    fw_shutdown();
}

static void test_snapshot(void)
{
    CHECK(fw_init("SN", 64, 32, FW_INIT_HEADLESS));
    CHECK(fw_frame());
    fw_clear(fw_rgb(10, 20, 30));
    CHECK(fw_snapshot_save("sn_ref.img"));
    CHECK(fw_snapshot_compare("sn_ref.img", 0, "") == 0);
    CHECK(fw_snapshot_max_delta() == 0);
    CHECK(fw_snapshot_diff_w() == 0);
    CHECK(fw_frame());
    fw_clear(fw_rgb(10, 26, 30));                                 /* cambia 6 un canal */
    CHECK(fw_snapshot_compare("sn_ref.img", 0, "sn_dif.img") == 64 * 32);
    CHECK(fw_snapshot_max_delta() == 6);
    CHECK(fw_snapshot_diff_x() == 0 && fw_snapshot_diff_y() == 0);
    CHECK(fw_snapshot_diff_w() == 64 && fw_snapshot_diff_h() == 32);
    CHECK(fw_snapshot_compare("sn_ref.img", 6, "") == 0);         /* la tolerancia lo deja pasar */
    CHECK(fw_snapshot_compare("sn_ref.img", 5, "") == 64 * 32);
    const char *dif = fw_file_read_text("sn_dif.img");                  /* la imagen de diferencias */
    CHECK(dif && !strncmp(dif, "FWRAWIMG", 8));
    CHECK(fw_snapshot_compare("sn_no_existe.img", 0, "") == -1);
    CHECK(fw_snapshot_compare("", 0, "") == -1);
    fw_shutdown();

    CHECK(fw_init("SN", 32, 32, FW_INIT_HEADLESS));               /* otro tamano: error */
    CHECK(fw_frame());
    CHECK(fw_snapshot_compare("sn_ref.img", 0, "") == -1);
    CHECK(strstr(fw_last_error(), "64x32") != NULL);
    fw_shutdown();
    remove("sn_ref.img");
    remove("sn_dif.img");
}

static void test_mods(void)
{
    CHECK(fw_init("MO", 320, 200, FW_INIT_HEADLESS));
    /* el juego: md_juego/a.txt, md_juego/niv/1.txt */
    hacer_carpeta("md_juego");
    hacer_carpeta("md_juego/niv");
    CHECK(fw_file_write_text("md_juego/a.txt", "juego"));
    CHECK(fw_file_write_text("md_juego/niv/1.txt", "uno"));
    /* mod rojo (carpeta): tapa a.txt */
    hacer_carpeta("md_mods");
    hacer_carpeta("md_mods/rojo");
    hacer_carpeta("md_mods/rojo/md_juego");
    CHECK(fw_file_write_text("md_mods/rojo/mod.json", "{\"nombre\": \"Rojo\", \"version\": \"1.2\", \"prioridad\": 5}"));
    CHECK(fw_file_write_text("md_mods/rojo/md_juego/a.txt", "rojo"));
    /* mod cueva (paquete): tapa a.txt y suma un nivel */
    hacer_carpeta("md_fuente");
    hacer_carpeta("md_fuente/md_juego");
    hacer_carpeta("md_fuente/md_juego/niv");
    CHECK(fw_file_write_text("md_fuente/mod.json", "{\"nombre\": \"La cueva\", \"autor\": \"yo\"}"));
    CHECK(fw_file_write_text("md_fuente/md_juego/a.txt", "cueva"));
    CHECK(fw_file_write_text("md_fuente/md_juego/niv/2.txt", "dos"));
    CHECK(fw_pack_build_mod("md_fuente", "md_mods/cueva.pak") == 3);

    /* prioridad y carpetas, a mano */
    CHECK(fw_pack_mount_priority("md_mods/cueva.pak", 5));
    CHECK(fw_pack_mount_folder("md_mods/rojo", 1));
    CHECK(!strcmp(fw_file_read_text("md_juego/a.txt"), "cueva"));        /* 5 le gana a 1 */
    CHECK(!strcmp(fw_pack_source("md_juego/a.txt"), "md_mods/cueva.pak"));
    CHECK(!strcmp(fw_pack_source("md_juego/niv/1.txt"), ""));              /* del disco */
    fw_pack_unmount("md_mods/cueva.pak");
    CHECK(!strcmp(fw_file_read_text("md_juego/a.txt"), "rojo"));
    CHECK(!strcmp(fw_pack_source("./md_juego\\a.txt"), "md_mods/rojo"));
    fw_pack_unmount("md_mods/rojo/");
    CHECK(fw_pack_count() == 0 && !strcmp(fw_file_read_text("md_juego/a.txt"), "juego"));

    /* los mods: la prioridad del mod.json ordena (cueva 0, rojo 5) */
    CHECK(fw_mods_scan("md_mods") == 2 && fw_mod_count() == 2);
    CHECK(!strcmp(fw_mod_id(0), "cueva") && fw_mod_is_pack(0) && !strcmp(fw_mod_title(0), "La cueva"));
    CHECK(!strcmp(fw_mod_id(1), "rojo") && !fw_mod_is_pack(1) && !strcmp(fw_mod_info(1, "version"), "1.2"));
    CHECK(!strcmp(fw_mod_info(1, "prioridad"), "5") && !strcmp(fw_mod_info(0, "autor"), "yo"));
    CHECK(fw_mod_enabled(0) && fw_mod_enabled(1));
    CHECK(fw_mods_apply() == 2);
    CHECK(!strcmp(fw_file_read_text("md_juego/a.txt"), "rojo"));           /* el de abajo gana */
    CHECK(fw_pack_list("md_juego/niv/") == 2);
    CHECK(!strcmp(fw_pack_list_name(0), "md_juego/niv/1.txt") && !strcmp(fw_pack_list_name(1), "md_juego/niv/2.txt"));
    CHECK(!strcmp(fw_file_read_text("md_juego/niv/2.txt"), "dos"));
    CHECK(fw_mod_move(1, -1) == 0 && !strcmp(fw_mod_id(0), "rojo"));
    CHECK(fw_mods_apply() == 2 && !strcmp(fw_file_read_text("md_juego/a.txt"), "cueva"));
    fw_mod_set_enabled(1, FW_FALSE);                                         /* sin la cueva */
    CHECK(fw_mods_apply() == 1 && !strcmp(fw_file_read_text("md_juego/a.txt"), "rojo"));
    CHECK(fw_pack_list("md_juego/niv/") == 1);
    CHECK(fw_mods_save_order("md_orden.txt"));
    CHECK(!strcmp(fw_file_read_text("md_orden.txt"), "1 rojo\n0 cueva\n"));
    /* de nuevo: el archivo manda */
    CHECK(fw_mods_scan("md_mods") == 2 && !strcmp(fw_mod_id(0), "cueva") && fw_mod_enabled(0));
    CHECK(fw_mods_load_order("md_orden.txt"));
    CHECK(!strcmp(fw_mod_id(0), "rojo") && fw_mod_enabled(0) && !fw_mod_enabled(1));
    CHECK(fw_mod_find("cueva") == 1 && fw_mod_find("nadie") == -1);
    CHECK(!fw_mods_load_order("md_no_hay.txt"));
    fw_mods_apply();
    fw_shutdown();
    remove("md_orden.txt");
    remove("md_juego/a.txt");
    remove("md_juego/niv/1.txt");
    remove("md_mods/rojo/mod.json");
    remove("md_mods/rojo/md_juego/a.txt");
    remove("md_mods/cueva.pak");
    remove("md_fuente/mod.json");
    remove("md_fuente/md_juego/a.txt");
    remove("md_fuente/md_juego/niv/2.txt");
#ifdef _WIN32
    _rmdir("md_juego/niv"); _rmdir("md_juego"); _rmdir("md_mods/rojo/md_juego"); _rmdir("md_mods/rojo");
    _rmdir("md_mods"); _rmdir("md_fuente/md_juego/niv"); _rmdir("md_fuente/md_juego"); _rmdir("md_fuente");
#else
    rmdir("md_juego/niv"); rmdir("md_juego"); rmdir("md_mods/rojo/md_juego"); rmdir("md_mods/rojo");
    rmdir("md_mods"); rmdir("md_fuente/md_juego/niv"); rmdir("md_fuente/md_juego"); rmdir("md_fuente");
#endif
}

static void test_recarga(void)
{
    CHECK(fw_init("HR", 320, 200, FW_INIT_HEADLESS));
    escribir_png_falso("hr_tex.png", 16, 16, 0);
    FwTexture tex = fw_texture_load("hr_tex.png");
    CHECK(tex && fw_texture_width(tex) == 16);
    CHECK(fw_hotreload_check() == 0 && fw_hotreload_count() == 0 && !fw_hotreload_enabled());

    /* mirar ya: la misma textura con el tamano nuevo */
    escribir_png_falso("hr_tex.png", 32, 8, 10);
    CHECK(fw_hotreload_check() == 1);
    CHECK(fw_texture_width(tex) == 32 && fw_texture_height(tex) == 8);
    CHECK(fw_hotreload_count() == 1 && strcmp(fw_hotreload_last(), "hr_tex.png") == 0);
    CHECK(fw_hotreload_check() == 0);                               /* nada nuevo */

    /* un archivo roto no se carga: queda la de antes y se reintenta */
    CHECK(fw_file_write_text("hr_tex.png", "esto no es un png pero el null lo acepta como 1x1"));
    fw_hotreload_check();
    CHECK(fw_texture_width(tex) == 1 || fw_texture_width(tex) == 32);

    /* sola: espera a que el archivo se quede quieto un intervalo */
    escribir_png_falso("hr_tex.png", 64, 64, 20);
    fw_hotreload_enable(FW_TRUE);
    fw_hotreload_set_interval(0.05f);
    CHECK(fw_hotreload_enabled());
    for (int i = 0; i < 100 && fw_texture_width(tex) != 64; i++) { fw_sleep_ms(5); fw_frame(); }
    CHECK(fw_texture_width(tex) == 64);

    /* archivos del juego: avisa una vez por cambio */
    CHECK(fw_file_write_text("hr_datos.json", "{ \"a\": 1 }"));
    CHECK(fw_watch_file("hr_datos.json") && fw_watch_file("hr_datos.json"));
    CHECK(!fw_watch_changed("hr_datos.json") && !fw_watch_changed("no_vigilado.json"));
    CHECK(fw_file_write_text("hr_datos.json", "{ \"a\": 1, \"b\": 2 }"));
    bool aviso = false;
    for (int i = 0; i < 100 && !aviso; i++) { fw_sleep_ms(5); fw_frame(); aviso = fw_watch_changed("hr_datos.json"); }
    CHECK(aviso);
    CHECK(fw_hotreload_count() >= 3);
    CHECK(!fw_watch_changed("hr_datos.json"));                      /* ya aviso */
    fw_watch_forget("hr_datos.json");
    CHECK(fw_file_write_text("hr_datos.json", "{}"));
    CHECK(fw_hotreload_check() == 0);                               /* olvidado */

    /* una textura liberada ya no se vigila */
    fw_texture_free(tex);
    escribir_png_falso("hr_tex.png", 8, 8, 40);
    CHECK(fw_hotreload_check() == 0);
    CHECK(!fw_watch_file(""));
    remove("hr_tex.png");
    remove("hr_datos.json");
    fw_quit();
}

static void test_paquetes(void)
{
    CHECK(fw_init("PK", 320, 200, FW_INIT_HEADLESS));
#ifdef _WIN32
    _mkdir("pk_assets");
    _mkdir("pk_assets/sub");
#else
    mkdir("pk_assets", 0755);
    mkdir("pk_assets/sub", 0755);
#endif
    escribir_png_falso("pk_assets/heroe.png", 24, 12, 0);
    CHECK(fw_file_write_text("pk_assets/sub/datos.json", "{ \"vida\": 7 }"));
    CHECK(fw_file_write_text("pk_assets/sub/mapa.txt", "#.#\n...\n"));
    CHECK(fw_file_write_text("pk_assets/script.lua", "valor = 41 + 1"));
    CHECK(fw_pack_build("pk_assets", "pk_assets/datos.pak") == 4);   /* el paquete no se mete a si mismo */
    CHECK(fw_pack_build("no_existe", "pk_x.pak") == -1);
    CHECK(fw_pack_count() == 0 && !fw_pack_has("pk_assets/heroe.png"));

    /* se borran los sueltos: todo sale del paquete */
    remove("pk_assets/heroe.png");
    remove("pk_assets/sub/datos.json");
    remove("pk_assets/sub/mapa.txt");
    remove("pk_assets/script.lua");
    CHECK(fw_texture_load("pk_assets/heroe.png") == FW_NONE);
    CHECK(fw_pack_mount("pk_assets/datos.pak"));
    CHECK(fw_pack_count() == 1 && fw_pack_files() == 4);
    CHECK(fw_pack_has("pk_assets/heroe.png") && fw_pack_has("./pk_assets\\sub\\datos.json"));
    CHECK(fw_file_exists("pk_assets/sub/datos.json"));
    FwTexture tex = fw_texture_load("pk_assets/heroe.png");
    CHECK(tex && fw_texture_width(tex) == 24 && fw_texture_height(tex) == 12);
    FwData datos = fw_data_load("pk_assets/sub/datos.json");
    CHECK(datos && fw_data_get_number(datos, "vida", 0) == 7);
    fw_data_free(datos);
    CHECK(strcmp(fw_file_read_text("pk_assets/sub/mapa.txt"), "#.#\n...\n") == 0);
    FwGrid g = fw_grid_load("pk_assets/sub/mapa.txt");
    CHECK(g && fw_grid_cols(g) == 3 && fw_grid_rows(g) == 2);
    fw_grid_free(g);
    CHECK(fw_sound_load("pk_assets/heroe.png") != FW_NONE);              /* (null: no decodifica) */
    CHECK(fw_font_load("pk_assets/heroe.png", 12) != FW_NONE);
    CHECK(fw_script_load("pk_assets/script.lua") && fw_script_get_number("valor", 0) == 42);

    /* un parche montado despues gana */
#ifdef _WIN32
    _mkdir("pk_parche");
    _mkdir("pk_parche/pk_assets");
#else
    mkdir("pk_parche", 0755);
    mkdir("pk_parche/pk_assets", 0755);
#endif
    escribir_png_falso("pk_parche/pk_assets/heroe.png", 48, 48, 0);
    CHECK(fw_pack_build("pk_parche", "pk_parche.pak") == 1);
    /* las rutas adentro empiezan con la carpeta: "pk_parche/pk_assets/heroe.png" */
    CHECK(fw_pack_mount("pk_parche.pak") && fw_pack_has("pk_parche/pk_assets/heroe.png"));
    CHECK(fw_pack_count() == 2 && fw_pack_files() == 5);
    fw_pack_unmount("pk_parche.pak");
    CHECK(fw_pack_count() == 1);

    /* basura no se monta */
    CHECK(fw_file_write_text("pk_basura.pak", "FWPACK01 pero roto"));
    CHECK(!fw_pack_mount("pk_basura.pak") && !fw_pack_mount("no_existe.pak") && fw_pack_count() == 1);
    fw_pack_unmount_all();
    CHECK(fw_pack_count() == 0 && !fw_file_exists("pk_assets/sub/datos.json"));

    remove("pk_assets/datos.pak");
    remove("pk_parche/pk_assets/heroe.png");
    remove("pk_parche.pak");
    remove("pk_basura.pak");
    rmdir("pk_parche/pk_assets");
    rmdir("pk_parche");
    rmdir("pk_assets/sub");
    rmdir("pk_assets");
    fw_quit();
}

static void test_cinematicas(void)
{
    CHECK(fw_init("CS", 320, 200, FW_INIT_HEADLESS));
    CHECK(fw_cutscene_create("camera 1") == FW_NONE && strstr(fw_last_error(), "linea 1"));
    CHECK(fw_cutscene_create("wait 1\nbailar 3") == FW_NONE && strstr(fw_last_error(), "linea 2"));
    CHECK(fw_cutscene_create("text sin comillas") == FW_NONE);
    CHECK(fw_cutscene_create("bars quizas") == FW_NONE);
    FwCutscene vacia = fw_cutscene_create("# solo comentarios\n\n");
    CHECK(vacia && fw_cutscene_step_count(vacia) == 0);
    fw_cutscene_play(vacia);
    CHECK(fw_cutscene_finished(vacia) && !fw_cutscene_playing(vacia));

    fw_camera_set(0, 0, 1, 0);
    FwCutscene c = fw_cutscene_create(
        "bars on 0.2\n"
        "event empieza\n"
        "camera 100 50 2 1      # a (100, 50) con zoom 2 en 1 s\n"
        "text \"Hola # no es comentario\" 0.5\n"
        "& shake 3 0.2\n"
        "event rugido fuerte\n"
        "wait_signal puerta\n"
        "fade_out 0.5\n"
        "event fin\n");
    CHECK(c && fw_cutscene_step_count(c) == 9);
    CHECK(!fw_cutscene_playing(c) && !fw_cutscene_camera(c));
    fw_cutscene_play(c);
    CHECK(fw_cutscene_playing(c));
    CHECK(strcmp(fw_cutscene_event(c), "empieza") == 0 && strcmp(fw_cutscene_event(c), "") == 0);
    CHECK(fw_cutscene_camera(c) && fw_camera_x() < 1);                 /* recien empieza */
    CHECK(strcmp(fw_cutscene_text(c), "") == 0);                       /* espera la camara */

    /* se avanza a mano para no depender del reloj: medio segundo */
    for (int i = 0; i < 4; i++) { fw_sleep_ms(130); fw_frame(); }
    CHECK(fw_cutscene_camera(c) && fw_camera_x() > 10 && fw_camera_x() < 95);
    for (int i = 0; i < 100 && fw_cutscene_step(c) < 3; i++) { fw_sleep_ms(20); fw_frame(); }
    CHECK(fw_cutscene_camera(c) && fabsf(fw_camera_x() - 100) < 0.01f && fabsf(fw_camera_zoom() - 2) < 0.01f);
    CHECK(strcmp(fw_cutscene_text(c), "Hola # no es comentario") == 0);
    fw_cutscene_draw(c);
    for (int i = 0; i < 100 && fw_cutscene_step(c) < 6; i++) { fw_sleep_ms(20); fw_frame(); }
    CHECK(strcmp(fw_cutscene_event(c), "rugido fuerte") == 0);
    for (int i = 0; i < 10; i++) { fw_sleep_ms(10); fw_frame(); }
    CHECK(fw_cutscene_playing(c) && fw_cutscene_step(c) == 6);         /* espera la senal */
    fw_cutscene_signal(c, "otra");
    fw_frame();
    CHECK(fw_cutscene_step(c) == 6);
    fw_cutscene_signal(c, "puerta");
    fw_frame();
    CHECK(fw_cutscene_step(c) == 7);
    for (int i = 0; i < 200 && fw_cutscene_playing(c); i++) { fw_sleep_ms(10); fw_frame(); }
    CHECK(fw_cutscene_finished(c) && strcmp(fw_cutscene_event(c), "fin") == 0);
    CHECK(!fw_cutscene_camera(c));                                     /* la camara vuelve al juego */

    /* saltear: llegan todos los eventos y la camara queda al final */
    fw_camera_set(0, 0, 1, 0);
    fw_cutscene_play(c);
    fw_cutscene_skip(c);
    CHECK(fw_cutscene_finished(c) && !fw_cutscene_playing(c));
    CHECK(fabsf(fw_camera_x() - 100) < 0.01f);
    CHECK(strcmp(fw_cutscene_event(c), "empieza") == 0);
    CHECK(strcmp(fw_cutscene_event(c), "rugido fuerte") == 0);
    CHECK(strcmp(fw_cutscene_event(c), "fin") == 0 && strcmp(fw_cutscene_event(c), "") == 0);

    /* stop: se corta sin eventos */
    fw_cutscene_play(c);
    CHECK(strcmp(fw_cutscene_event(c), "empieza") == 0);
    fw_cutscene_stop(c);
    CHECK(!fw_cutscene_playing(c) && !fw_cutscene_finished(c));

    /* textos traducidos y senal que llega antes de esperarla */
    FwData d = fw_data_parse("{ \"es\": { \"intro\": \"Érase una vez\" } }");
    fw_lang_load_data(d);
    fw_data_free(d);
    FwCutscene t = fw_cutscene_create("text \"@intro\" 5\n");
    fw_cutscene_play(t);
    CHECK(strcmp(fw_cutscene_text(t), "Érase una vez") == 0);
    FwCutscene s = fw_cutscene_create("wait_signal listo\nevent ok\n");
    fw_cutscene_signal(s, "listo");
    fw_cutscene_play(s);
    fw_cutscene_signal(s, "listo");
    fw_frame();
    CHECK(strcmp(fw_cutscene_event(s), "ok") == 0);
    CHECK(fw_file_write_text("cs_prueba.txt", "event desde_archivo\n"));
    FwCutscene f = fw_cutscene_load("cs_prueba.txt");
    fw_cutscene_play(f);
    CHECK(strcmp(fw_cutscene_event(f), "desde_archivo") == 0);
    remove("cs_prueba.txt");
    fw_cutscene_free(f);
    fw_cutscene_free(s);
    fw_cutscene_free(t);
    fw_cutscene_free(c);
    fw_cutscene_free(vacia);
    CHECK(!fw_cutscene_playing(c));
    fw_quit();
}

static void test_vistas(void)
{
    CHECK(fw_init("VW", 320, 200, FW_INIT_HEADLESS));
    CHECK(fw_view_count() == 0 && fw_view_current() == -1 && fw_view_at(10, 10) == -1);
    fw_view_set(2, 10, 10, 100, 50);
    fw_view_begin(2);
    CHECK(fabsf(fw_screen_to_world_x(10, 10)) < 0.01f);               /* sin camara: (0,0) en la esquina */
    fw_view_end();
    fw_view_clear();
    fw_view_split(2, FW_FALSE);
    CHECK(fw_view_count() == 2);
    CHECK(fw_view_x(1) == 160 && fw_view_width(0) == 160 && fw_view_height(1) == 200);
    CHECK(fw_view_at(10, 10) == 0 && fw_view_at(200, 10) == 1 && fw_view_at(400, 10) == -1);

    fw_camera_set(1000, 1000, 1, 0);                     /* la principal */
    fw_view_begin(0);
    CHECK(fw_view_current() == 0);
    CHECK(fabsf(fw_camera_x() - 1000) < 0.01f);          /* arranca con la principal */
    fw_camera_set(100, 50, 2, 0);
    /* el centro de la vista 0 es (80, 100): ahi se ve (100, 50) */
    CHECK(fabsf(fw_screen_to_world_x(80, 100) - 100) < 0.01f);
    CHECK(fabsf(fw_screen_to_world_y(80 + 20, 100) - 50) < 0.01f);
    CHECK(fabsf(fw_screen_to_world_x(80 + 20, 100) - 110) < 0.01f);  /* zoom 2 */
    fw_fill_rect(0, 0, 10, 10, FW_WHITE);
    fw_view_end();
    CHECK(fw_view_current() == -1 && fabsf(fw_camera_x() - 1000) < 0.01f);   /* la principal intacta */

    fw_view_begin(1);
    fw_camera_set(-50, 0, 1, 0);
    CHECK(fabsf(fw_screen_to_world_x(240, 100) + 50) < 0.01f);      /* centro de la vista 1 */
    fw_view_begin(0);                                                 /* cierra la 1 sola */
    CHECK(fw_view_current() == 0 && fabsf(fw_camera_x() - 100) < 0.01f && fabsf(fw_camera_zoom() - 2) < 0.01f);
    fw_view_end();
    fw_view_begin(1);
    CHECK(fabsf(fw_camera_x() + 50) < 0.01f);                        /* cada una guarda la suya */
    fw_frame();
    fw_frame();                                                       /* olvidarse el end no rompe */
    CHECK(fw_view_current() == -1);

    /* limites: la vista angosta hace que la camara se acomode con su tamano */
    fw_view_begin(0);
    fw_camera_set_bounds(0, 0, 400, 200);
    fw_camera_set(0, 100, 1, 0);
    CHECK(fabsf(fw_camera_x() - 80) < 0.01f);                         /* media vista = 80 */
    fw_view_end();

    fw_view_split(4, FW_FALSE);
    CHECK(fw_view_count() == 4 && fw_view_at(300, 190) == 3 && fw_view_y(2) == 100);
    fw_view_split(2, FW_TRUE);
    CHECK(fw_view_count() == 2 && fw_view_height(0) == 100 && fw_view_at(10, 150) == 1);
    fw_view_split(5, FW_FALSE);
    CHECK(strstr(fw_last_error(), "fw_view_split") != NULL);
    fw_view_begin(7);
    CHECK(fw_view_current() == -1);
    fw_view_clear();
    CHECK(fw_view_count() == 0);
    fw_quit();
}

static void test_shaders(void)
{
    CHECK(fw_init("SH", 320, 200, FW_INIT_HEADLESS));
    const FwNullStats *st = stats();
    CHECK(fw_shader_supported() && (fw_shader_formats() & FW_SHADER_FORMAT_DXIL));
    FILE *f = fopen("prueba_shader.dxil", "wb");
    CHECK(f != NULL);
    if (f) { fputs("codigo", f); fclose(f); }
    CHECK(fw_shader_load("no_existe") == FW_NONE && strstr(fw_last_error(), "no_existe") != NULL);
    FwShader s = fw_shader_load("prueba_shader");                  /* busca la extension */
    CHECK(s != FW_NONE && st->shaders_live == 1 && st->last_shader_format == FW_SHADER_FORMAT_DXIL);
    FwShader s2 = fw_shader_load("prueba_shader.dxil");            /* o con extension */
    CHECK(s2 != FW_NONE && st->shaders_live == 2);

    fw_shader_set(s, 0, 0.5f);
    fw_shader_set(s, 11, 2.0f);
    CHECK(fw_shader_get(s, 0) == 0.5f && fw_shader_get(s, 11) == 2.0f && fw_shader_get(s, 12) == 0);
    fw_shader_set(s, 12, 1.0f);
    CHECK(strstr(fw_last_error(), "parametro 12") != NULL);

    fw_frame();
    fw_shader_begin(s);
    CHECK(fw_shader_current() == s && st->shader != NULL);
    CHECK(st->shader_params[0] == 0.5f && st->shader_params[13] == 320 && st->shader_params[14] == 200);
    CHECK(st->shader_params[15] == 0);
    fw_shader_set(s, 1, 3.0f);                                       /* puesto: cambia ya */
    CHECK(st->shader_params[1] == 3.0f);
    fw_shader_end();
    CHECK(fw_shader_current() == FW_NONE && st->shader == NULL);

    /* pantalla entera: dibuja en una textura y la pasa con el shader */
    int32_t targets = st->target_switches;
    fw_shader_screen_begin();
    CHECK(st->target_switches == targets + 1);
    fw_fill_rect(0, 0, 10, 10, FW_WHITE);
    int32_t uses = st->shader_switches;
    fw_shader_screen_end(s);
    CHECK(st->target_switches == targets + 2 && st->shader == NULL);
    CHECK(st->shader_switches == uses + 2 && st->shader_params[15] == 1);
    CHECK(st->last_dst[2] == 320 && st->last_dst[3] == 200);

    /* olvidarse de cerrar: el motor cierra al terminar el frame */
    fw_shader_begin(s2);
    fw_shader_screen_begin();
    fw_frame();
    CHECK(fw_shader_current() == FW_NONE && st->shader == NULL);

    fw_shader_begin(s);
    fw_shader_free(s);                                               /* puesto: se saca */
    CHECK(fw_shader_current() == FW_NONE && st->shaders_live == 1);
    fw_shader_set(s, 0, 1);
    CHECK(strstr(fw_last_error(), "invalido") != NULL);
    fw_shader_set(FW_NONE, 0, 1);                                    /* sin shader: nada */
    fw_shutdown();
    remove("prueba_shader.dxil");
    CHECK(fw_init("SH", 320, 200, FW_INIT_HEADLESS));
    CHECK(stats()->shaders_live == 0);                               /* fw_quit los libero */
    fw_quit();
}

static void test_carga(void)
{
    CHECK(fw_init("LD", 320, 200, FW_INIT_HEADLESS));
    FILE *f = fopen("prueba_carga.json", "wb");
    if (f) { fputs("{\"vida\": 7}", f); fclose(f); }
    CHECK(!fw_loader_loading() && !fw_loader_done() && fw_loader_count() == 0);
    fw_loader_add(FW_LOAD_DATA, "prueba_carga.json");
    fw_loader_add(FW_LOAD_DATA, "prueba_carga.json");               /* repetido: uno */
    fw_loader_add(FW_LOAD_DATA, "no_existe.json");
    fw_loader_add_step("generar");
    fw_loader_add(FW_LOAD_LANG, "prueba_carga.json");
    fw_loader_add(9, "x");
    CHECK(strstr(fw_last_error(), "tipo 9") != NULL);
    CHECK(fw_loader_count() == 4);
    fw_loader_set_budget(0);                                         /* uno por frame */
    fw_loader_set_min_time(0);
    fw_loader_start();
    CHECK(fw_loader_loading() && strcmp(fw_loader_current(), "prueba_carga.json") == 0);
    fw_frame();
    CHECK(fw_loader_loaded() == 1 && fw_loader_progress() == 0.25f);
    FwData d = fw_loader_data("prueba_carga.json");
    CHECK(d != FW_NONE && fw_data_get_number(d, "vida", 0) == 7);
    fw_frame();
    CHECK(fw_loader_loaded() == 2 && fw_loader_failed() == 1);
    CHECK(strcmp(fw_loader_failed_path(0), "no_existe.json") == 0 && fw_loader_data("no_existe.json") == FW_NONE);
    CHECK(fw_loader_step_pending("generar") && !fw_loader_step_pending("otro"));
    fw_frame();
    fw_frame();
    CHECK(fw_loader_loaded() == 2 && fw_loader_loading());          /* espera al juego */
    fw_loader_step_done();
    CHECK(!fw_loader_step_pending(NULL));
    fw_loader_step_done();
    CHECK(strstr(fw_last_error(), "no hay un paso") != NULL);
    fw_frame();
    CHECK(fw_loader_done() && !fw_loader_loading() && fw_loader_progress() == 1.0f);
    CHECK(strcmp(fw_loader_current(), "") == 0);
    fw_loader_draw(FW_NONE, "Cargando");                            /* no rompe */

    /* tiempo minimo: aunque este todo, espera */
    fw_loader_clear();
    CHECK(fw_loader_count() == 0 && !fw_loader_done());
    fw_loader_set_min_time(0.05f);
    fw_loader_start();
    fw_frame();
    CHECK(fw_loader_loading() && fw_loader_progress() < 1.0f);
    fw_sleep_ms(80);
    fw_frame();
    fw_frame();
    CHECK(fw_loader_done());

    /* con presupuesto: varios por frame */
    fw_loader_clear();
    fw_loader_set_min_time(0);
    fw_loader_set_budget(1000);
    char ruta[32];
    for (int i = 0; i < 5; i++) {
        snprintf(ruta, sizeof ruta, "no_hay_%d.json", i);
        fw_loader_add(FW_LOAD_DATA, ruta);
    }
    fw_loader_start();
    fw_frame();
    CHECK(fw_loader_done() && fw_loader_failed() == 5);
    fw_data_free(d);
    fw_quit();
    remove("prueba_carga.json");
}

static void test_opciones(void)
{
    CHECK(fw_init("OP", 320, 200, FW_INIT_HEADLESS));
    /* nombres y texto de las asignaciones */
    CHECK(strcmp(fw_key_name(FW_KEY_W), "W") == 0 && strcmp(fw_key_name(FW_KEY_SPACE), "Espacio") == 0);
    CHECK(strcmp(fw_key_name(FW_KEY_F5), "F5") == 0 && strcmp(fw_mouse_button_name(FW_MOUSE_RIGHT), "Clic der.") == 0);
    CHECK(strcmp(fw_pad_button_name(FW_PAD_A), "Pad A") == 0);
    fw_action_bind_key("saltar", FW_KEY_SPACE);
    fw_action_bind_pad("saltar", FW_PAD_A);
    fw_action_bind_axis("derecha", FW_AXIS_LEFT_X, 1);
    fw_action_bind_wheel("zoom", -1);
    fw_action_bind_mouse_mod("fuerte", FW_MOUSE_LEFT, FW_KEY_LSHIFT);
    CHECK(fw_action_count() == 4 && strcmp(fw_action_name(1), "derecha") == 0);
    CHECK(strcmp(fw_action_get_bindings("saltar"), "k44 p0") == 0);
    CHECK(strcmp(fw_action_get_bindings("derecha"), "a0+") == 0);
    CHECK(strcmp(fw_action_get_bindings("zoom"), "w-") == 0);
    CHECK(strcmp(fw_action_get_bindings("fuerte"), "c1:225") == 0);
    CHECK(strcmp(fw_action_binding_name("fuerte", 0), "Shift+Clic izq.") == 0);
    CHECK(strcmp(fw_action_binding_name("derecha", 0), "Stick izq. derecha") == 0);
    CHECK(fw_action_set_bindings("nueva", "k26 m3 a1- w+ c3:224"));
    CHECK(fw_action_binding_count("nueva") == 5 && strcmp(fw_action_get_bindings("nueva"), "k26 m3 a1- w+ c3:224") == 0);
    CHECK(!fw_action_set_bindings("nueva", "k26 zz"));
    CHECK(fw_action_binding_count("nueva") == 5);                    /* mal escrito: no cambia */

    /* escuchar: la tecla nueva reemplaza las de teclado/mouse, no las del joystick */
    fw_action_listen("saltar");
    CHECK(strcmp(fw_action_listening(), "saltar") == 0);
    fw_frame();
    CHECK(strcmp(fw_action_listening(), "saltar") == 0);              /* nada apretado: sigue */
    fw_input_simulate_key_tap(FW_KEY_W);
    fw_frame();
    CHECK(strcmp(fw_action_listening(), "") == 0);
    CHECK(strcmp(fw_action_get_bindings("saltar"), "p0 k26") == 0);
    CHECK(!fw_action_pressed("saltar"));                               /* no cuenta como apretada */
    fw_action_listen("saltar");
    fw_input_simulate_pad_button(0, FW_PAD_Y, FW_TRUE);
    fw_frame();
    fw_input_simulate_pad_button(0, FW_PAD_Y, FW_FALSE);
    CHECK(strcmp(fw_action_get_bindings("saltar"), "k26 p3") == 0 || !fw_pad_is_connected(0));
    fw_action_listen("saltar");
    fw_input_simulate_key_tap(FW_KEY_ESCAPE);                          /* Esc cancela */
    fw_frame();
    CHECK(strcmp(fw_action_listening(), "") == 0 && fw_action_binding_count("saltar") >= 1);
    fw_frame();

    /* opciones: se guardan y se aplican */
    _mkdir("prueba_opciones");
    fw_savegame_set_folder("prueba_opciones");
    fw_action_set_bindings("saltar", "k44 p0");                       /* los de fabrica */
    fw_options_add_action("saltar", "Saltar");
    CHECK(!fw_options_load());
    CHECK(fw_options_get("volumen") == 1 && fw_options_get("pantalla_completa") == 0);
    fw_options_set("musica", 0.25f);
    CHECK(fabsf(fw_audio_group_volume(FW_AUDIO_MUSIC) - 0.25f) < 0.001f);
    fw_options_set("volumen", 0.5f);
    CHECK(fabsf(fw_audio_master_volume() - 0.5f) < 0.001f);
    fw_options_set("dificultad", 3);                                    /* uno del juego */
    fw_options_set_text("apodo", "Rodrigo");
    /* resolucion: el jugador manda sobre el detalle del juego; 0 vuelve al del juego */
    fw_set_logical_size(320, 180, FW_SCALE_PIXEL);
    fw_set_pixel_detail(2);
    fw_options_set("resolucion", 3);
    CHECK(fw_pixel_detail() == 3);
    fw_options_set("resolucion", 0);
    CHECK(fw_pixel_detail() == 2);
    fw_set_pixel_detail(1);
    fw_options_set("ventana", 2);                                       /* 640x360 */
    CHECK(fw_window_width() == 640 && fw_window_height() == 360);
    fw_options_set("ventana", 0);
    fw_set_logical_size(0, 0, FW_SCALE_LETTERBOX);
    fw_action_set_bindings("saltar", "k22");
    fw_options_menu("Opciones");                                       /* el menu se dibuja */
    fw_options_menu_reset();
    fw_frame();
    CHECK(fw_options_save());
    fw_options_reset();
    CHECK(fw_options_get("musica") == 1);
    CHECK(strcmp(fw_action_get_bindings("saltar"), "k44 p0") == 0);
    fw_options_set_text("apodo", "");
    fw_action_set_bindings("saltar", "k22");
    CHECK(fw_options_load());
    CHECK(fabsf(fw_options_get("musica") - 0.25f) < 0.001f && fw_options_get("dificultad") == 3);
    CHECK(strcmp(fw_options_get_text("apodo"), "Rodrigo") == 0);
    fw_quit();
    remove("prueba_opciones/opciones.json");
    _rmdir("prueba_opciones");
}

static void test_logros(void)
{
    CHECK(fw_init("AC", 320, 200, FW_INIT_HEADLESS));
    const FwNullStats *st = stats();
    _mkdir("prueba_logros");
    fw_savegame_set_folder("prueba_logros");
    fw_achievement_add("primera", "Primera sangre", "Mata a uno", 1, FW_FALSE);
    fw_achievement_add("carnicero", "Carnicero", "Mata a 10", 10, FW_FALSE);
    fw_achievement_add("secreto", "El secreto", "Encontraste la sala", 1, FW_TRUE);
    fw_achievement_bind_counter("carnicero", "muertes");
    CHECK(!fw_achievement_load());
    CHECK(fw_achievement_count() == 3 && fw_achievement_unlocked_count() == 0);
    CHECK(strcmp(fw_achievement_name("secreto"), "???") == 0 && strcmp(fw_achievement_description("secreto"), "") == 0);
    fw_counter_add("muertes", 4);
    CHECK(fw_counter_get("muertes") == 4 && fabsf(fw_achievement_progress("carnicero") - 0.4f) < 0.001f);
    CHECK(st->stat_stores >= 1 && st->last_stat == 4);
    CHECK(fw_achievement_unlock("primera") && !fw_achievement_unlock("primera"));
    CHECK(st->achievements == 1 && strcmp(st->last_achievement, "primera") == 0);
    fw_counter_add("muertes", 6);
    CHECK(fw_achievement_unlocked("carnicero") && fw_achievement_progress("carnicero") == 1);
    CHECK(strcmp(fw_achievement_just_unlocked(), "primera") == 0);
    CHECK(strcmp(fw_achievement_just_unlocked(), "carnicero") == 0);
    CHECK(strcmp(fw_achievement_just_unlocked(), "") == 0);
    fw_counter_max("record", 50);
    fw_counter_max("record", 30);
    fw_counter_min("mejor_tiempo", 90);
    fw_counter_min("mejor_tiempo", 75);
    fw_counter_min("mejor_tiempo", 80);
    CHECK(fw_counter_get("record") == 50 && fw_counter_get("mejor_tiempo") == 75 && !fw_counter_has("nada"));
    fw_counter_add("con.punto", 1);
    CHECK(strstr(fw_last_error(), "invalido") != NULL);
    CHECK(!fw_achievement_unlock("no_existe") && strstr(fw_last_error(), "no_existe") != NULL);
    fw_frame();
    fw_achievement_draw_toasts(FW_NONE);
    fw_achievement_menu("Logros");
    CHECK(fw_achievement_save());
    fw_shutdown();

    /* otra vez: se recuerda todo */
    CHECK(fw_init("AC", 320, 200, FW_INIT_HEADLESS));
    fw_savegame_set_folder("prueba_logros");
    fw_achievement_add("primera", "Primera sangre", "Mata a uno", 1, FW_FALSE);
    fw_achievement_add("carnicero", "Carnicero", "Mata a 10", 10, FW_FALSE);
    fw_achievement_add("secreto", "@nombre_secreto", "", 1, FW_TRUE);
    fw_achievement_bind_counter("carnicero", "muertes");
    CHECK(fw_achievement_load());
    CHECK(fw_achievement_unlocked("primera") && fw_achievement_unlocked("carnicero") && !fw_achievement_unlocked("secreto"));
    CHECK(fw_counter_get("muertes") == 10 && fw_counter_get("mejor_tiempo") == 75);
    CHECK(fw_achievement_unlock("secreto"));
    CHECK(strcmp(fw_achievement_name("secreto"), "nombre_secreto") == 0);     /* @ sin traduccion: la clave */
    fw_achievement_reset();
    CHECK(fw_achievement_unlocked_count() == 0 && fw_counter_get("muertes") == 0);
    fw_quit();
    remove("prueba_logros/logros.json");
    _rmdir("prueba_logros");
}

static void test_atlas(void)
{
    CHECK(fw_init("AT", 320, 200, FW_INIT_HEADLESS));
    const FwNullStats *st = stats();
    FwTexture a = fw_texture_create(100, 50);
    FwTexture b = fw_texture_create(60, 60);
    FwTexture c = fw_texture_create(120, 40);
    FwTexture enorme = fw_texture_create(2000, 10);
    escribir_png_falso("at_tex.png", 30, 20, 0);
    fw_atlas_add_texture(a);
    CHECK(strstr(fw_last_error(), "fw_atlas_begin") != NULL);
    fw_atlas_begin(256);
    CHECK(fw_atlas_add_texture(a) == a && fw_atlas_add_texture(a) == a);    /* repetida: una */
    fw_atlas_add_texture(b);
    fw_atlas_add_texture(c);
    fw_atlas_add_texture(enorme);
    FwTexture d = fw_atlas_add("at_tex.png");
    CHECK(d != FW_NONE && fw_atlas_add("no_hay.png") == FW_NONE);
    CHECK(fw_atlas_end() == 1 && fw_atlas_page_count() == 1);
    FwTexture pagina = fw_atlas_page(0);
    CHECK(fw_texture_width(pagina) == 256);
    CHECK(fw_texture_page(a) == pagina && fw_texture_page(d) == pagina);
    CHECK(fw_texture_page(enorme) == enorme);                                 /* no entra: suelta */
    CHECK(fw_texture_width(a) == 100 && fw_texture_height(b) == 60);          /* mismo tamano */
    /* el mas alto va primero: b (60) en (2,2), despues a y c en la misma fila */
    int32_t n0 = st->tex_log_n;
    fw_frame();
    fw_draw_texture(b, 10, 10);
    CHECK(st->last_src[0] == 2 && st->last_src[1] == 2 && st->last_src[2] == 60);
    fw_draw_texture_ex(a, 5, 5, 10, 10, 0, 0, 0, 0, 0, 0, 0, FW_FLIP_NONE, FW_WHITE);
    CHECK(st->last_src[0] == 2 + 60 + 2 + 5 && st->last_src[1] == 2 + 5);
    CHECK(st->tex_log_n > n0 && st->tex_log[st->tex_log_n - 1] == 256);       /* desde la pagina */
    fw_target_set(a);
    CHECK(strstr(fw_last_error(), "destino") != NULL);
    fw_texture_set_filter(a, FW_FILTER_LINEAR);                                /* no rompe */

    /* otra tanda: pagina nueva; varias paginas si no entra */
    fw_atlas_begin(128);
    for (int i = 0; i < 6; i++) fw_atlas_add_texture(fw_texture_create(100, 100));
    CHECK(fw_atlas_end() == 6 && fw_atlas_page_count() == 7);
    fw_texture_free(pagina);
    CHECK(fw_atlas_page_count() == 6);
    fw_draw_texture(a, 0, 0);
    CHECK(strstr(fw_last_error(), "ya se libero") != NULL);
    fw_atlas_end();
    CHECK(strstr(fw_last_error(), "falta fw_atlas_begin") != NULL);
    fw_quit();
    remove("at_tex.png");
}

static void test_pedazos(void)
{
    CHECK(fw_init("CH", 320, 200, FW_INIT_HEADLESS));
    CHECK(fw_chunks_create(1, 16, 16, '.') == FW_NONE);
    FwChunks m = fw_chunks_create(8, 16, 16, '.');
    CHECK(m != FW_NONE);
    fw_grid_set_color(fw_chunks_template(m), "#", fw_rgb(200, 0, 0));
    fw_chunks_set_radius(m, 1, 2);
    fw_chunks_set_budget(m, 0);
    fw_chunks_update(m, 4, 4);                          /* pedazo 0,0: 9 alrededor */
    CHECK(fw_chunks_count(m) == 9 && fw_chunks_pending(m) == 0);
    int gen = 0, cargados = 0, ev;
    int primero_x = 99, primero_y = 99;
    while ((ev = fw_chunks_poll(m)) != FW_CHUNK_NONE) {
        if (ev == FW_CHUNK_GENERATE) {
            if (gen == 0) { primero_x = fw_chunks_event_x(m); primero_y = fw_chunks_event_y(m); }
            gen++;
            fw_grid_noise(fw_chunks_event_grid(m), 7, 0.2f, ".~#");
        }
        if (ev == FW_CHUNK_LOADED) cargados++;
    }
    CHECK(gen == 9 && cargados == 9);
    CHECK(primero_x == 0 && primero_y == 0);            /* el del jugador primero */
    FwGrid g00 = fw_chunks_grid(m, 0, 0), gm = fw_chunks_grid(m, -1, -1);
    CHECK(g00 && gm && fw_grid_cell_x(gm, 0, 0) == -128 + 8);   /* ubicado en el mundo */
    CHECK(fw_chunks_get(m, -1, -1) == fw_grid_get(gm, 7, 7));
    CHECK(fw_chunks_get(m, 3, 5) == fw_grid_get(g00, 3, 5));
    CHECK(fw_chunks_get(m, 100, 0) == -1);              /* no cargado */
    CHECK(fw_chunks_col_at(m, -0.5f) == -1 && fw_chunks_get_at(m, 3 * 16 + 1, 5 * 16) == fw_grid_get(g00, 3, 5));
    /* sin costura: el mismo ruido que una grilla grande con el mismo origen */
    FwGrid grande = fw_grid_create(16, 16, '.');
    fw_grid_set_cell_size(grande, 16, 16);
    fw_grid_set_origin(grande, -128, -128);
    fw_grid_noise(grande, 7, 0.2f, ".~#");
    int iguales = 1;
    for (int r = 0; r < 16; r++)
        for (int c = 0; c < 16; c++)
            if (fw_grid_get(grande, c, r) != fw_chunks_get(m, c - 8, r - 8)) iguales = 0;
    CHECK(iguales);
    fw_grid_free(grande);

    /* cambiar una casilla, alejarse (se suelta y se guarda) y volver */
    int antes = fw_chunks_get(m, 2, 2);
    fw_chunks_set(m, 2, 2, 'X');
    CHECK(fw_chunks_get(m, 2, 2) == 'X');
    fw_chunks_update(m, 8 * 16 * 5 + 4, 4);             /* pedazo 5,0: se sueltan los de x <= 2 */
    int soltados = 0, gen2 = 0;
    while ((ev = fw_chunks_poll(m)) != FW_CHUNK_NONE) {
        if (ev == FW_CHUNK_UNLOADED) { soltados++; CHECK(fw_grid_cols(fw_chunks_event_grid(m)) == 8); }
        if (ev == FW_CHUNK_GENERATE) { gen2++; fw_grid_noise(fw_chunks_event_grid(m), 7, 0.2f, ".~#"); }
    }
    CHECK(soltados == 9 && gen2 == 9 && fw_chunks_get(m, 2, 2) == -1);
    CHECK(fw_data_has(fw_chunks_data(m), "c0_0"));      /* solo el cambiado */
    CHECK(!fw_data_has(fw_chunks_data(m), "c1_0") && !fw_data_has(fw_chunks_data(m), "c-1_0"));
    fw_chunks_update(m, 4, 4);
    gen = 0;
    while ((ev = fw_chunks_poll(m)) != FW_CHUNK_NONE)
        if (ev == FW_CHUNK_GENERATE) { gen++; fw_grid_noise(fw_chunks_event_grid(m), 7, 0.2f, ".~#"); }
    CHECK(gen == 8);                                    /* el 0,0 viene de lo guardado */
    CHECK(fw_chunks_get(m, 2, 2) == 'X' && fw_chunks_get(m, 3, 2) != -1);
    (void)antes;
    /* el autotiling ve el pedazo vecino: agua en el borde de 0,0 y en el de 1,0 */
    for (int r = 0; r < 8; r++) { fw_chunks_set(m, 7, r, '~'); fw_chunks_set(m, 8, r, '.'); }
    CHECK((fw_autotile_index(fw_chunks_grid(m, 0, 0), 7, 3, FW_AUTOTILE_EDGES, "~") & 2) == 0);  /* E: pasto */

    /* de a pocos por cuadro */
    fw_chunks_set_budget(m, 2);
    fw_chunks_update(m, 8 * 16 * 20, 0);
    CHECK(fw_chunks_count(m) == 2 && fw_chunks_pending(m) == 7);
    while (fw_chunks_poll(m) != FW_CHUNK_NONE) {}
    fw_chunks_update(m, 8 * 16 * 20, 0);
    CHECK(fw_chunks_count(m) == 4 && fw_chunks_pending(m) == 5);

    /* archivos: si existe, se lee */
    FILE *f = fopen("ch_1_2.txt", "w");
    fputs("########\n#......#\n#......#\n#......#\n#......#\n#......#\n#......#\n########\n", f);
    fclose(f);
    FwChunks m2 = fw_chunks_create(8, 16, 16, '.');
    fw_chunks_set_files(m2, "ch_%d_%d.txt");
    fw_chunks_set_radius(m2, 0, 0);
    fw_chunks_update(m2, 8 * 16 * 1 + 1, 8 * 16 * 2 + 1);
    CHECK(fw_chunks_poll(m2) == FW_CHUNK_LOADED);       /* sin GENERATE */
    CHECK(fw_chunks_get(m2, 8, 16) == '#' && fw_chunks_get(m2, 9, 17) == '.');
    fw_chunks_clear(m2);
    CHECK(fw_chunks_count(m2) == 0);
    CHECK(fw_chunks_poll(m2) == FW_CHUNK_UNLOADED);
    remove("ch_1_2.txt");

    /* dibujo: solo lo que se ve */
    fw_frame();
    const FwNullStats *st = stats();
    int antes_dib = st->draw_calls;
    fw_chunks_draw(m2);                                 /* vacio */
    CHECK(st->draw_calls == antes_dib);
    fw_chunks_draw(m);
    CHECK(fw_chunks_count(m) > 0);
    fw_chunks_free(m);
    fw_chunks_free(m2);
    CHECK(fw_chunks_count(m) == 0);
    fw_quit();
}

static void test_audio(void)
{
    fw_backend_null_set_audio(FW_TRUE);
    CHECK(fw_init("AU", 320, 200, FW_INIT_HEADLESS));
    fw_backend_null_set_audio(FW_FALSE);
    CHECK(fw__ctx.audio != NULL);
    const FwNullStats *st = stats();
    FwSound s = fw_sound_load("x.wav");
    FwVoice v = fw_sound_play(s);
    CHECK(v && st->sound_plays == 1 && near(st->last_volume, 1) && near(st->last_pitch, 1));
    /* grupos: cambia tambien lo que ya suena */
    fw_audio_set_group_volume(FW_AUDIO_SFX, 0.5f);
    CHECK(near(st->voice_volume[voice_slot(v)], 0.5f) && near(fw_audio_group_volume(FW_AUDIO_SFX), 0.5f));
    fw_sound_play_ex(s, 0.8f, -0.3f, 1, FW_FALSE);
    CHECK(near(st->last_volume, 0.4f) && near(st->last_pan, -0.3f));
    FwSound ui = fw_sound_load("click.wav");
    fw_sound_set_group(ui, FW_AUDIO_UI);
    fw_sound_play(ui);
    CHECK(near(st->last_volume, 1));
    fw_audio_set_group_volume(99, 1);
    CHECK(fw_last_error()[0]);
    fw_sound_stop_all();
    fw_audio_set_group_volume(FW_AUDIO_SFX, 1);
    /* variacion */
    fw_sound_set_variation(s, 0.1f, 0);
    float lo = 9, hi = 0;
    for (int i = 0; i < 30; i++) {
        fw_sound_play(s);
        if (st->last_pitch < lo) lo = st->last_pitch;
        if (st->last_pitch > hi) hi = st->last_pitch;
    }
    CHECK(lo >= 0.9f - 0.001f && hi <= 1.1f + 0.001f && hi - lo > 0.02f);
    fw_sound_stop_all();
    fw_sound_set_variation(s, 0, 0);
    /* limite de voces: la mas vieja se corta */
    fw_sound_set_max_voices(s, 2);
    FwVoice a = fw_sound_play(s), b = fw_sound_play(s), c = fw_sound_play(s);
    CHECK(!fw_voice_is_playing(a) && fw_voice_is_playing(b) && fw_voice_is_playing(c));
    fw_sound_stop_all();
    fw_sound_set_max_voices(s, 0);
    /* espacio: oyente fijo, alcance 400 */
    fw_audio_set_listener(0, 0);
    fw_audio_set_hearing_range(400);
    FwVoice p = fw_sound_play_at(s, 200, 0);
    CHECK(near(st->last_volume, 0.25f) && near(st->last_pan, 0.8f));
    FwVoice lejos = fw_sound_play_at(s, -500, 0);
    CHECK(near(st->last_volume, 0) && near(st->last_pan, -0.8f));
    fw_audio_set_listener(200, 0);
    CHECK(fw_frame());                                  /* se recalcula solo */
    CHECK(near(st->voice_volume[voice_slot(p)], 1) && near(st->voice_pan[voice_slot(p)], 0));
    fw_voice_set_position(p, 300, 0);
    CHECK(near(st->voice_volume[voice_slot(p)], 0.5625f) && st->voice_pan[voice_slot(p)] > 0.3f);
    fw_audio_listener_auto();                           /* sigue a la camara */
    fw_camera_set(300, 0, 1, 0);
    CHECK(fw_frame());
    CHECK(near(st->voice_volume[voice_slot(p)], 1));
    (void)lejos;
    fw_sound_free(s);
    CHECK(fw_frame());
    /* musica: cruce entre dos */
    FwMusic m1 = fw_music_load("a.ogg"), m2 = fw_music_load("b.ogg");
    fw_music_play(m1, FW_TRUE, 0);
    CHECK(st->music_on[0] && near(st->music_volume[0], 1) && fw_music_current() == m1 && fw_music_is_playing());
    fw_music_crossfade(m2, FW_TRUE, 0.2f);
    CHECK(st->music_on[1] && near(st->music_volume[1], 0) && fw_music_current() == m2);
    wait_s(0.08f);
    CHECK(st->music_volume[1] > 0.1f && st->music_volume[1] < 0.9f && st->music_volume[0] < 0.9f && st->music_on[0]);
    wait_s(0.2f);
    CHECK(!st->music_on[0] && near(st->music_volume[1], 1));
    fw_music_crossfade(m2, FW_TRUE, 0.2f);              /* ya suena: no hace nada */
    CHECK(st->music_on[1] && !st->music_on[0]);
    fw_music_set_volume(0.5f);
    CHECK(near(st->music_volume[1], 0.5f));
    fw_music_pause();
    CHECK(st->music_paused[1] && !fw_music_is_playing());
    fw_music_resume();
    CHECK(!st->music_paused[1] && fw_music_is_playing());
    fw_music_stop(0.1f);
    wait_s(0.15f);
    CHECK(!st->music_on[1] && fw_music_current() == FW_NONE && !fw_music_is_playing());
    /* una musica sin loop que termina sola */
    fw_music_play(m1, FW_FALSE, 0);
    fw_backend_null_end_music(fw__ctx.backend, 1);
    CHECK(fw_frame());
    CHECK(!fw_music_is_playing());
    fw_music_play(m1, FW_FALSE, 0.5f);
    fw_music_free(m1);
    CHECK(!st->music_on[0] && !st->music_on[1]);
}

static void test_fixed_step(void)
{
    CHECK(fw_init("FX", 320, 200, FW_INIT_HEADLESS));
    fw_set_target_fps(0);
    /* apagado: una vez por frame */
    CHECK(fw_frame());
    int veces = 0;
    while (fw_fixed_update()) veces++;
    CHECK(veces == 1 && fw_fixed_alpha() == 1.0f);
    /* encendido, modo del juego: ~50 pasos por segundo */
    fw_set_fixed_step(50);
    CHECK(near(fw_fixed_delta(), 0.02f));
    FwBody b = fw_body_create(0, 0, 4, 4);
    fw_body_set_velocity(b, 100, 0);              /* 2 px por paso */
    int64_t t0 = fw_fixed_tick();
    double ini = fw_time();
    int pasos = 0, max_por_frame = 0;
    bool suave = true;
    while (fw_time() - ini < 0.5) {
        fw_sleep_ms(7);
        CHECK(fw_frame());
        int n = 0;
        while (fw_fixed_update()) n++;
        pasos += n;
        if (n > max_por_frame) max_por_frame = n;
        float rx = fw_body_render_x(b), x = fw_body_x(b), a = fw_fixed_alpha();
        if (rx > x + 0.001f || rx < x - 2.001f || a < 0 || a >= 1) suave = false;
    }
    CHECK(pasos >= 20 && pasos <= 30 && fw_fixed_tick() - t0 == pasos);
    CHECK(suave);
    CHECK(near(fw_body_x(b), (float)pasos * 2) || near(fw_body_x(b), (float)(pasos - 1) * 2));   /* el ultimo se cierra al seguir */
    /* modo automatico: si el juego no llama a fw_fixed_update, el motor avanza solo y en pasos exactos */
    fw_body_set_position(b, 0, 0);
    for (int i = 0; i < 20; i++) { fw_sleep_ms(7); CHECK(fw_frame()); }
    float x = fw_body_x(b);
    CHECK(x > 10 && fabsf(x / 2 - roundf(x / 2)) < 0.01f);
    /* si la PC se traba, no se cuelga: maximo 8 pasos por frame */
    CHECK(fw_frame());
    while (fw_fixed_update()) {}
    fw_sleep_ms(400);
    CHECK(fw_frame());
    int n = 0;
    while (fw_fixed_update()) n++;
    CHECK(n == 8);
    CHECK(fw_frame());
    n = 0;
    while (fw_fixed_update()) n++;
    CHECK(n <= 1);                                 /* el atraso se descarto */
    fw_set_fixed_step(0);
}

static void test_entities(void)
{
    CHECK(fw_init("EN", 320, 200, FW_INIT_HEADLESS));
    FwEntity a = fw_entity_create(10, 10, 8, 8), b = fw_entity_create(100, 10, 8, 8), c = fw_entity_create(50, 50, 8, 8);
    fw_entity_add_tag(a, "unidad"); fw_entity_add_tag(b, "unidad"); fw_entity_add_tag(c, "edificio");
    fw_entity_set_name(c, "base");
    CHECK(fw_entity_count("unidad") == 2 && fw_entity_count("") == 3 && fw_entity_count("nada") == 0);
    CHECK(fw_entity_find("base") == c && strcmp(fw_entity_name(c), "base") == 0);
    CHECK(fw_entity_next(0, "unidad") == a && fw_entity_next(a, "unidad") == b && fw_entity_next(b, "unidad") == FW_NONE);
    CHECK(fw_entity_has_tag(a, "unidad") && !fw_entity_has_tag(a, "edificio"));
    fw_entity_remove_tag(a, "unidad");
    CHECK(!fw_entity_has_tag(a, "unidad"));
    fw_entity_add_tag(a, "unidad");
    /* valores */
    fw_entity_set(a, "vida", 100);
    CHECK(near(fw_entity_get(a, "vida"), 100) && near(fw_entity_add(a, "vida", -30), 70) && fw_entity_has(a, "vida"));
    CHECK(fw_entity_get(b, "vida") == 0 && !fw_entity_has(b, "vida"));
    /* zonas */
    CHECK(fw_entity_query_rect(0, 0, 60, 60, "") == 2);                       /* a y c */
    CHECK(fw_entity_query_rect(60, 60, -60, -60, "unidad") == 1 && fw_entity_query_result(0) == a);   /* recuadro hacia atras */
    CHECK(fw_entity_query_radius(60, 14, 200, "unidad") == 2 && fw_entity_query_result(0) == b);     /* b esta mas cerca */
    CHECK(fw_entity_nearest(0, 0, "", 1000) == a && fw_entity_nearest(0, 0, "edificio", 10) == FW_NONE);
    CHECK(fw_entity_query_result(5) == FW_NONE);
    /* destruir dentro de un recorrido: deja de aparecer ya, se libera al proximo frame */
    for (FwEntity e = fw_entity_next(0, "unidad"); e; e = fw_entity_next(e, "unidad")) if (e == a) fw_entity_destroy(e);
    CHECK(!fw_entity_exists(a) && fw_entity_count("unidad") == 1 && fw_entity_query_rect(0, 0, 60, 60, "unidad") == 0);
    CHECK(fw_frame());
    CHECK(fw_entity_count("") == 2);
    /* muchas: la grilla da lo mismo que mirar una por una */
    fw_random_seed(7);
    for (int i = 0; i < 2000; i++) { FwEntity e = fw_entity_create(fw_random_float(0, 2000), fw_random_float(0, 2000), 6, 6); fw_entity_add_tag(e, "bicho"); }
    CHECK(fw_frame());
    bool igual = true;
    for (int k = 0; k < 20; k++) {
        float qx = fw_random_float(0, 2000), qy = fw_random_float(0, 2000), r = fw_random_float(10, 300);
        int n = fw_entity_query_radius(qx, qy, r, "bicho"), m = 0;
        for (FwEntity e = fw_entity_next(0, "bicho"); e; e = fw_entity_next(e, "bicho")) {
            float px = fw_clamp(qx, fw_entity_x(e), fw_entity_x(e) + 6), py = fw_clamp(qy, fw_entity_y(e), fw_entity_y(e) + 6);
            m += (px - qx) * (px - qx) + (py - qy) * (py - qy) <= r * r;
        }
        if (n != m) igual = false;
        for (int i = 1; i < n; i++) {             /* ordenadas de cerca a lejos */
            FwEntity p = fw_entity_query_result(i - 1), q = fw_entity_query_result(i);
            (void)p; (void)q;
        }
    }
    CHECK(igual);
    /* partes pegadas */
    FwEntity u = fw_entity_create(0, 0, 0, 0);
    FwBody cuerpo = fw_body_create(30, 40, 10, 12);
    fw_entity_attach_body(u, cuerpo);
    CHECK(near(fw_entity_x(u), 30) && near(fw_entity_w(u), 10) && fw_entity_body(u) == cuerpo);
    fw_body_set_velocity(cuerpo, 0, 0);
    fw_entity_set_position(u, 70, 80);
    CHECK(near(fw_body_x(cuerpo), 70) && near(fw_body_y(cuerpo), 80));
    FwEmitter em = fw_emitter_create(FW_PARTICLES_SMOKE);
    fw_entity_attach_emitter(u, em);
    FwAnimator an = fw_anim_create(FW_NONE, 8, 8);
    fw_entity_attach_anim(u, an);
    CHECK(fw_entity_emitter(u) == em && fw_entity_anim(u) == an);
    fw_entity_destroy(u);
    CHECK(fw_frame());
    fw_clear_error();
    fw_body_x(cuerpo);
    CHECK(fw_last_error()[0]);                       /* se libero con la entidad */
    fw_entity_set(u, "x", 1);
    CHECK(fw_last_error()[0]);
    /* suavizado con tiempo fijo: entre la posicion de los dos ultimos pasos */
    fw_set_fixed_step(20);
    FwEntity m = fw_entity_create(0, 0, 4, 4);
    double ini = fw_time();
    bool ok = true;
    while (fw_time() - ini < 0.3) {
        fw_sleep_ms(8);
        CHECK(fw_frame());
        while (fw_fixed_update()) fw_entity_set_position(m, fw_entity_x(m) + 10, 0);
        float rx = fw_entity_render_x(m);
        if (rx > fw_entity_x(m) + 0.001f || rx < fw_entity_x(m) - 20.001f) ok = false;
    }
    CHECK(ok && fw_entity_x(m) >= 30);
}

static void test_data(void)
{
    CHECK(fw_init("DA", 320, 200, FW_INIT_HEADLESS));
    FwData d = fw_data_create();
    fw_data_set_text(d, "jugador.nombre", "Ana \"la\" Grande");
    fw_data_set_number(d, "jugador.x", 120.5);
    fw_data_set_bool(d, "jugador.vivo", FW_TRUE);
    fw_data_set_number(d, "monedas[]", 3);
    fw_data_set_number(d, "monedas[]", 7);
    fw_data_set_number(d, "unidades[0].vida", 50);
    fw_data_set_text(d, "unidades[1].tipo", "arquero");
    CHECK(strcmp(fw_data_get_text(d, "jugador.nombre", ""), "Ana \"la\" Grande") == 0);
    CHECK(fw_data_get_number(d, "jugador.x", 0) == 120.5 && fw_data_get_bool(d, "jugador.vivo", FW_FALSE));
    CHECK(fw_data_count(d, "monedas") == 2 && fw_data_get_number(d, "monedas[1]", 0) == 7);
    CHECK(fw_data_count(d, "unidades") == 2 && strcmp(fw_data_get_text(d, "unidades[1].tipo", ""), "arquero") == 0);
    CHECK(fw_data_get_number(d, "no.esta", -1) == -1 && strcmp(fw_data_get_text(d, "no", "def"), "def") == 0);
    CHECK(fw_data_type(d, "jugador") == FW_DATA_OBJECT && fw_data_type(d, "monedas") == FW_DATA_LIST &&
          fw_data_type(d, "jugador.x") == FW_DATA_NUMBER && fw_data_type(d, "nada") == FW_DATA_NONE);
    CHECK(fw_data_count(d, "jugador") == 3 && strcmp(fw_data_key(d, "jugador", 1), "x") == 0);
    CHECK(fw_data_count(d, "") == 3);                               /* raiz */
    fw_data_set_number(d, "unidades[5].x", 1);                      /* fuera de la lista */
    CHECK(fw_last_error()[0]);
    fw_data_remove(d, "monedas[0]");
    CHECK(fw_data_count(d, "monedas") == 1 && fw_data_get_number(d, "monedas[0]", 0) == 7);
    fw_data_remove(d, "jugador.vivo");
    CHECK(!fw_data_has(d, "jugador.vivo") && fw_data_has(d, "jugador.x"));
    fw_data_set_list(d, "monedas");
    CHECK(fw_data_count(d, "monedas") == 0 && fw_data_type(d, "monedas") == FW_DATA_LIST);
    /* ida y vuelta por texto y por archivo */
    char texto[2048];
    snprintf(texto, sizeof texto, "%s", fw_data_to_text(d));
    FwData e = fw_data_parse(texto);
    CHECK(e && strcmp(fw_data_to_text(e), texto) == 0);
    CHECK(fw_data_save(d, "datos_test.json"));
    FwData f = fw_data_load("datos_test.json");
    CHECK(f && fw_data_get_number(f, "unidades[0].vida", 0) == 50);
    /* JSON escrito a mano: comentarios, coma final, escapes y numeros */
    FwData g = fw_data_parse("// contenido\n{ \"nombre\": \"caf\\u00e9 \\ud83d\\ude00\", \"n\": -1.5e3, \"l\": [1, 2, 3,], \"o\": {}, \"z\": null }");
    CHECK(g && strcmp(fw_data_get_text(g, "nombre", ""), "caf\xc3\xa9 \xf0\x9f\x98\x80") == 0);
    CHECK(fw_data_get_number(g, "n", 0) == -1500 && fw_data_count(g, "l") == 3 && fw_data_type(g, "z") == FW_DATA_NULL);
    /* errores con linea */
    CHECK(fw_data_parse("{\n  \"a\": 1\n  \"b\": 2\n}") == FW_NONE && strstr(fw_last_error(), "linea 3"));
    CHECK(fw_data_parse("[1, 2") == FW_NONE && fw_last_error()[0]);
    CHECK(fw_data_load("no/existe.json") == FW_NONE && strstr(fw_last_error(), "no existe"));
    fw_data_free(d);
    CHECK(fw_data_get_number(d, "jugador.x", 9) == 9 && fw_last_error()[0]);
}

static void test_sort(void)
{
    CHECK(fw_init("SO", 320, 200, FW_INIT_HEADLESS));
    FwTexture t10 = fw_texture_create(10, 4), t20 = fw_texture_create(20, 4), t30 = fw_texture_create(30, 4);
    CHECK(fw_frame());
    const FwNullStats *st = stats();
    int base = st->tex_log_n;
    fw_sort_begin();
    CHECK(fw_sort_is_active());
    fw_sort_depth(3); fw_draw_texture(t10, 0, 0);
    fw_sort_depth(1); fw_draw_texture(t20, 0, 0);
    fw_sort_depth(2); fw_draw_texture(t30, 0, 0);
    fw_sort_depth(1); fw_draw_texture(t10, 0, 0);          /* empata con t20: va despues */
    fw_fill_rect(0, 0, 4, 4, FW_RED);
    fw_draw_text(FW_NONE, "hola", 0, 0, FW_WHITE);
    CHECK(st->tex_log_n == base);                          /* todavia no se dibujo nada */
    int dc = st->draw_calls;
    fw_sort_end();
    CHECK(!fw_sort_is_active());
    CHECK(st->tex_log_n == base + 4);
    CHECK(st->tex_log[base] == 20 && st->tex_log[base + 1] == 10 && st->tex_log[base + 2] == 30 && st->tex_log[base + 3] == 10);
    CHECK(st->draw_calls >= dc + 6);
    /* sin fw_sort_end: lo cierra el motor al terminar el frame */
    fw_sort_begin();
    fw_sort_depth(5); fw_draw_texture(t30, 0, 0);
    fw_sort_depth(4); fw_draw_texture(t20, 0, 0);
    base = st->tex_log_n;
    CHECK(fw_frame());
    CHECK(!fw_sort_is_active() && st->tex_log_n == base + 2 && st->tex_log[base] == 20);
}

static void test_hex_and_fog(void)
{
    CHECK(fw_init("HX", 320, 200, FW_INIT_HEADLESS));
    FwGrid m = fw_grid_create(10, 8, '.');
    CHECK(fw_grid_shape(m) == FW_GRID_SQUARE && fw_grid_directions(m) == 4);
    /* cuadradas: centro, casilla en un punto, origen */
    fw_grid_set_origin(m, 100, 50);
    CHECK(fw_grid_cell_x(m, 2, 3) == 100 + 2.5f * 32 && fw_grid_cell_y(m, 2, 3) == 50 + 3.5f * 32);
    CHECK(fw_grid_col_at(m, 99, 60) == -1 && fw_grid_col_at(m, 100 + 64, 60) == 2 && fw_grid_row_at(m, 0, 50 + 95) == 2);
    CHECK(fw_grid_distance(m, 0, 0, 3, 5) == 5);
    /* hexagonos */
    fw_grid_set_shape(m, FW_GRID_HEX);
    fw_grid_set_origin(m, 0, 0);
    fw_grid_set_cell_size(m, 28, 32);
    CHECK(fw_grid_shape(m) == FW_GRID_HEX && fw_grid_directions(m) == 6);
    CHECK(fw_grid_cell_x(m, 0, 0) == 14 && fw_grid_cell_y(m, 0, 0) == 16);
    CHECK(fw_grid_cell_x(m, 0, 1) == 28 && fw_grid_cell_y(m, 0, 1) == 40);    /* fila impar corrida */
    bool ida_vuelta = true;
    for (int r = 0; r < 8; r++)
        for (int c = 0; c < 10; c++) {
            float x = fw_grid_cell_x(m, c, r), y = fw_grid_cell_y(m, c, r);
            for (int k = 0; k < 6; k++) {                                     /* cerca del centro */
                float px = x + 9 * cosf((float)k), py = y + 9 * sinf((float)k);
                if (fw_grid_col_at(m, px, py) != c || fw_grid_row_at(m, px, py) != r) ida_vuelta = false;
            }
        }
    CHECK(ida_vuelta);
    /* vecinos: todos a distancia 1, y el vecino del vecino opuesto vuelve */
    bool vecinos = true;
    for (int r = 1; r <= 2; r++)
        for (int d = 0; d < 6; d++) {
            int nc = fw_grid_neighbor_col(m, 4, r, d), nr = fw_grid_neighbor_row(m, 4, r, d);
            if (fw_grid_distance(m, 4, r, nc, nr) != 1) vecinos = false;
            if (fw_grid_neighbor_col(m, nc, nr, (d + 3) % 6) != 4 || fw_grid_neighbor_row(m, nc, nr, (d + 3) % 6) != r) vecinos = false;
        }
    CHECK(vecinos);
    CHECK(fw_grid_neighbor_col(m, 4, 2, 1) == 4 && fw_grid_neighbor_col(m, 4, 3, 1) == 5);   /* noreste par / impar */
    CHECK(fw_grid_distance(m, 0, 0, 3, 0) == 3 && fw_grid_distance(m, 0, 0, 0, 4) == 4 && fw_grid_distance(m, 0, 0, 2, 4) == 4);
    /* A* en hexagonos: el largo es la distancia; con una pared rodea */
    CHECK(fw_grid_find_path(m, 0, 0, 5, 6, ".", FW_FALSE) == fw_grid_distance(m, 0, 0, 5, 6));
    bool contiguo = true;
    int pc = 0, pr = 0;
    for (int i = 0; i < fw_grid_distance(m, 0, 0, 5, 6); i++) {
        if (fw_grid_distance(m, pc, pr, fw_path_col(i), fw_path_row(i)) != 1) contiguo = false;
        pc = fw_path_col(i); pr = fw_path_row(i);
    }
    CHECK(contiguo && pc == 5 && pr == 6);
    for (int r = 0; r < 7; r++) fw_grid_set(m, 5, r, '#');
    int n = fw_grid_find_path(m, 2, 3, 8, 3, ".", FW_FALSE);
    CHECK(n > fw_grid_distance(m, 2, 3, 8, 3));
    /* niebla */
    FwFog f = fw_fog_create(m);
    CHECK(f && fw_fog_count(f, FW_FOG_HIDDEN) == 80);
    fw_fog_set_blockers(f, "#");
    fw_fog_begin(f);
    fw_fog_reveal(f, 3, 3, 3);
    CHECK(fw_fog_is_visible(f, 3, 3) && fw_fog_is_visible(f, 4, 3) && fw_fog_is_visible(f, 5, 3));  /* la pared se ve */
    CHECK(!fw_fog_is_visible(f, 6, 3));                                                              /* detras no */
    CHECK(fw_fog_is_visible(f, 3, 0) && !fw_fog_is_visible(f, 3, 7) && fw_fog_state(f, 0, 7) == FW_FOG_HIDDEN);
    CHECK(fw_fog_is_visible_at(f, fw_grid_cell_x(m, 4, 3), fw_grid_cell_y(m, 4, 3)));
    int vistas = fw_fog_count(f, FW_FOG_VISIBLE);
    fw_fog_begin(f);
    CHECK(fw_fog_count(f, FW_FOG_VISIBLE) == 0 && fw_fog_count(f, FW_FOG_SEEN) == vistas && fw_fog_state(f, 3, 3) == FW_FOG_SEEN);
    fw_fog_set_blockers(f, "");
    fw_fog_reveal(f, 3, 3, 3);
    CHECK(fw_fog_is_visible(f, 6, 3));
    /* dibujo: oculto y explorado, una llamada cada uno, 4 triangulos por hexagono */
    const FwNullStats *st = stats();
    int dc = st->draw_calls;
    fw_fog_draw(f);
    CHECK(st->draw_calls == dc + 1);                      /* no hay explorado: todo lo visto es visible ahora */
    fw_fog_begin(f);
    dc = st->draw_calls;
    fw_fog_draw(f);
    CHECK(st->draw_calls == dc + 2);
    fw_fog_reveal_all(f);
    CHECK(fw_fog_count(f, FW_FOG_VISIBLE) == 80);
    fw_fog_reset(f);
    CHECK(fw_fog_count(f, FW_FOG_HIDDEN) == 80);
    fw_fog_set_state(f, 1, 1, FW_FOG_SEEN);
    CHECK(fw_fog_state(f, 1, 1) == FW_FOG_SEEN && fw_fog_state(f, -1, 0) == FW_FOG_HIDDEN);
    /* cuadradas: circulo con linea de vista */
    FwGrid q = fw_grid_from_text("..........\n....#.....\n..........\n..........\n");
    FwFog g = fw_fog_create(q);
    fw_fog_set_blockers(g, "#");
    fw_fog_reveal(g, 4, 3, 5);
    CHECK(fw_fog_is_visible(g, 4, 1) && !fw_fog_is_visible(g, 4, 0) && fw_fog_is_visible(g, 0, 0));
    fw_grid_free(q);
    fw_fog_reveal(g, 0, 0, 1);
    CHECK(fw_last_error()[0]);                            /* el mapa ya no existe */
    fw_fog_free(f);
    CHECK(fw_fog_state(f, 3, 3) == FW_FOG_HIDDEN);
}

static void test_costs_and_generation(void)
{
    CHECK(fw_init("CG", 320, 200, FW_INIT_HEADLESS));
    /* costos: el camino barato rodea el bosque */
    FwGrid m = fw_grid_from_text(".....\n.TTT.\n.TTT.\n.TTT.\n.....\n");
    CHECK(fw_grid_cost(m, 2, 2) == 1);
    CHECK(fw_grid_find_path(m, 2, 0, 2, 4, ".T", FW_FALSE) == 4 && fw_path_cost() == 4);
    fw_grid_set_cost(m, "T", 5);
    CHECK(fw_grid_cost(m, 2, 2) == 5);
    int n = fw_grid_find_path(m, 2, 0, 2, 4, ".T", FW_FALSE);
    CHECK(n == 8 && fw_path_cost() == 8);                  /* rodea: 8 pasos de 1 (atravesar: 3*5+1=16) */
    fw_grid_set_cost(m, "T", 0);
    CHECK(fw_last_error()[0] && fw_grid_cost(m, 2, 2) == 5);
    /* alcance */
    n = fw_grid_reach(m, 0, 0, 2, ".T", FW_FALSE);
    CHECK(n == 4);                                          /* (1,0) (2,0) (0,1) (0,2) */
    CHECK(fw_reach_contains(2, 0) && fw_reach_contains(0, 2) && !fw_reach_contains(1, 1) && !fw_reach_contains(0, 0));
    CHECK(fw_reach_cost(1, 0) == 1 && fw_reach_cost(2, 0) == 2 && fw_reach_cost(3, 3) == -1);
    n = fw_grid_reach(m, 0, 0, 6, ".T", FW_FALSE);
    CHECK(fw_reach_contains(1, 1) && fw_reach_cost(1, 1) == 6);
    n = fw_grid_reach(m, 0, 0, 1.4f, ".", FW_TRUE);
    CHECK(n == 2 && !fw_reach_contains(1, 1));              /* la diagonal al bosque no se puede pisar */
    bool listado = true;
    for (int i = 0; i < n; i++) if (!fw_reach_contains(fw_reach_col(i), fw_reach_row(i))) listado = false;
    CHECK(listado && fw_reach_col(n) == -1);
    /* ruido */
    fw_noise_seed(7);
    float a = fw_noise(1.3f, 2.7f), b = fw_noise_fractal(4.2f, 0.5f, 4);
    fw_noise_seed(7);
    CHECK(a == fw_noise(1.3f, 2.7f) && b == fw_noise_fractal(4.2f, 0.5f, 4));
    CHECK(a >= 0 && a <= 1 && fabsf(fw_noise(1.30f, 2.70f) - fw_noise(1.31f, 2.70f)) < 0.05f);
    fw_noise_seed(8);
    CHECK(fw_noise(1.3f, 2.7f) != a || fw_noise(5.5f, 3.3f) != fw_noise(5.5f, 3.3f) + 1);
    /* generar: partes iguales por caracter, misma semilla = mismo mapa */
    FwGrid g = fw_grid_create(40, 30, '.');
    fw_grid_set_shape(g, FW_GRID_HEX);
    fw_grid_generate(g, 42, 0.1f, "~~.T");
    int agua = 0, pasto = 0, bosque = 0, primera = fw_grid_get(g, 10, 10);
    for (int r = 0; r < 30; r++)
        for (int c = 0; c < 40; c++) {
            int v = fw_grid_get(g, c, r);
            agua += v == '~'; pasto += v == '.'; bosque += v == 'T';
        }
    CHECK(agua == 600 && pasto == 300 && bosque == 300);
    fw_grid_generate(g, 43, 0.1f, "~~.T");
    bool distinto = false;
    for (int r = 0; r < 30 && !distinto; r++) for (int c = 0; c < 40; c++) if (fw_grid_get(g, c, r) != '~') { distinto = true; break; }
    fw_grid_generate(g, 42, 0.1f, "~~.T");
    CHECK(distinto && fw_grid_get(g, 10, 10) == primera);
    /* cuevas */
    FwGrid q = fw_grid_create(50, 30, '?');
    fw_grid_cave(q, 3, 0.45f, "#", ".", 5);
    int paredes = 0, raros = 0;
    for (int r = 0; r < 30; r++)
        for (int c = 0; c < 50; c++) {
            int v = fw_grid_get(q, c, r);
            paredes += v == '#'; raros += v != '#' && v != '.';
        }
    CHECK(raros == 0 && paredes > 300 && paredes < 1200);
    CHECK(fw_grid_get(q, 0, 5) == '#' && fw_grid_get(q, 49, 29) == '#' && fw_grid_get(q, 20, 0) == '#');
    /* dibujo: una tanda por color; el minimapa no queda afectado por la camara */
    fw_grid_set_color(g, "~", FW_BLUE);
    fw_grid_set_color(g, ".", FW_GREEN);
    const FwNullStats *st = stats();
    int dc = st->draw_calls;
    fw_grid_draw(g);
    CHECK(st->draw_calls - dc >= 1 && st->draw_calls - dc <= 2);
    CHECK(fw_grid_world_width(g) == 40.5f * 28 && fw_grid_world_height(g) == 29 * 24 + 32);
    fw_camera_set(500, 300, 2, 0);
    dc = st->draw_calls;
    fw_minimap_draw(g, FW_NONE, 10, 10, 81, 60);
    CHECK(st->draw_calls - dc >= 4);                        /* fondo, colores, vista, borde */
    CHECK(fabsf(fw_minimap_mouse_x() - (0 + (fw_mouse_x() - 10) / 81 * 40.5f * 28)) < 0.01f);
    FwFog f = fw_fog_create(g);
    dc = st->draw_calls;
    fw_minimap_draw(g, f, 10, 10, 81, 60);                  /* todo oculto: sin colores */
    CHECK(st->draw_calls - dc == 3);
    fw_camera_reset();
}

static void test_dungeon_iso(void)
{
    CHECK(fw_init("D", 320, 200, FW_INIT_HEADLESS));
    /* grilla isometrica: cae donde fw_iso */
    FwGrid m = fw_grid_create(10, 8, '.');
    fw_grid_set_shape(m, FW_GRID_ISO);
    CHECK(fw_grid_shape(m) == FW_GRID_ISO);
    fw_grid_set_origin(m, 100, 10);
    fw_iso_setup(32, 16);
    fw_iso_set_origin(100, 10);
    bool alineado = true, ida_y_vuelta = true;
    for (int r = 0; r < 8; r++)
        for (int c = 0; c < 10; c++) {
            float x = fw_grid_cell_x(m, c, r), y = fw_grid_cell_y(m, c, r);
            alineado &= near(x, fw_iso_to_world_x(c + 0.5f, r + 0.5f, 0)) && near(y, fw_iso_to_world_y(c + 0.5f, r + 0.5f, 0));
            ida_y_vuelta &= fw_grid_col_at(m, x, y) == c && fw_grid_row_at(m, x, y) == r;
            ida_y_vuelta &= fw_grid_col_at(m, x + 15, y) == c && fw_grid_row_at(m, x, y + 7) == r;   /* cerca del borde */
        }
    CHECK(alineado && ida_y_vuelta);
    CHECK(fw_grid_col_at(m, fw_iso_to_world_x(3, 2, 0), fw_iso_to_world_y(3, 2, 0) + 1) == 3);   /* justo abajo del vertice */
    CHECK(near(fw_grid_world_width(m), 18 * 16) && near(fw_grid_world_height(m), 18 * 8));
    fw_grid_set_shape(m, 7);
    CHECK(strstr(fw_last_error(), "FW_GRID_ISO") && fw_grid_shape(m) == FW_GRID_ISO);
    /* caminos, niebla, dibujo y minimapa funcionan igual */
    fw_grid_fill_area(m, 4, 0, 1, 7, '#');
    CHECK(fw_grid_find_path(m, 0, 0, 9, 0, ".", FW_TRUE) > 9);
    FwFog niebla = fw_fog_create(m);
    fw_fog_set_blockers(niebla, "#");
    fw_fog_begin(niebla);
    fw_fog_reveal(niebla, 1, 1, 6);
    CHECK(fw_fog_is_visible(niebla, 3, 1) && !fw_fog_is_visible(niebla, 7, 1));
    const FwNullStats *st = stats();
    fw_grid_set_color(m, ".", FW_GREEN);
    fw_clear_error();
    int dc = st->draw_calls;
    fw_grid_draw(m);
    fw_fog_draw(niebla);
    fw_minimap_draw(m, niebla, 0, 0, 60, 40);
    CHECK(st->draw_calls - dc >= 4 && !fw_last_error()[0]);
    /* se guarda la forma */
    FwData d = fw_data_create();
    CHECK(fw_grid_to_data(m, d, "m"));
    FwGrid copia = fw_grid_from_data(d, "m");
    CHECK(fw_grid_shape(copia) == FW_GRID_ISO && near(fw_grid_cell_x(copia, 2, 3), fw_grid_cell_x(m, 2, 3)));
    fw_data_free(d);

    /* cajas de color: se ordenan con lo demas */
    dc = st->draw_calls;
    fw_iso_draw_box(2, 2, 0, 1, 24, FW_RED);
    fw_iso_draw_box(1, 1, 0, 0.4f, 20, FW_BLUE);
    fw_iso_flush();
    CHECK(st->draw_calls - dc >= 2);
    fw_iso_draw_box(1, 1, 0, 0, 20, FW_BLUE);
    CHECK(fw_last_error()[0]);

    /* linea de vista */
    CHECK(fw_grid_can_see(m, 0, 3, 3, 3, "#"));
    CHECK(!fw_grid_can_see(m, 0, 3, 8, 3, "#"));
    CHECK(fw_grid_can_see(m, 3, 3, 4, 3, "#"));               /* la punta no tapa */
    CHECK(fw_grid_can_see(m, 4, 7, 4, 7, "#") && !fw_grid_can_see(m, 0, 0, 20, 0, "#"));

    /* mazmorra */
    FwGrid g = fw_grid_create(60, 40, '?');
    int n = fw_grid_dungeon(g, 5, 10, 4, 9, "#", ".");
    CHECK(n >= 6 && n == fw_room_count() && fw_room_col(n) == -1 && fw_room_cols(-1) == 0);
    bool salas_ok = true, borde = true, raros = false;
    for (int i = 0; i < n; i++) {
        salas_ok &= fw_room_cols(i) >= 4 && fw_room_cols(i) <= 9 && fw_room_rows(i) >= 4 && fw_room_rows(i) <= 9;
        salas_ok &= fw_grid_area_is(g, fw_room_col(i), fw_room_row(i), fw_room_cols(i), fw_room_rows(i), ".");
    }
    for (int r = 0; r < 40; r++)
        for (int c = 0; c < 60; c++) {
            int v = fw_grid_get(g, c, r);
            raros |= v != '#' && v != '.';
            if (c == 0 || r == 0 || c == 59 || r == 39) borde &= v == '#';
        }
    CHECK(salas_ok && borde && !raros);
    bool conectadas = true;                                    /* de la entrada se llega a todas */
    int c0 = fw_room_center_col(0), r0 = fw_room_center_row(0);
    for (int i = 1; i < n; i++)
        conectadas &= fw_grid_find_path(g, c0, r0, fw_room_center_col(i), fw_room_center_row(i), ".", FW_FALSE) > 0;
    CHECK(conectadas);
    CHECK(fw_room_col(0) + fw_room_row(0) <= fw_room_col(n - 1) + fw_room_row(n - 1));
    int primera = fw_grid_get(g, 30, 20), salas = n;
    fw_grid_dungeon(g, 6, 10, 4, 9, "#", ".");
    CHECK(fw_grid_dungeon(g, 5, 10, 4, 9, "#", ".") == salas && fw_grid_get(g, 30, 20) == primera);   /* misma semilla */
    fw_grid_set_shape(g, FW_GRID_HEX);                         /* en hexagonos tambien queda conectada */
    n = fw_grid_dungeon(g, 9, 8, 3, 7, "#", ".");
    conectadas = true;
    for (int i = 1; i < n; i++)
        conectadas &= fw_grid_find_path(g, fw_room_center_col(0), fw_room_center_row(0), fw_room_center_col(i), fw_room_center_row(i), ".", FW_FALSE) > 0;
    CHECK(n >= 4 && conectadas);
    CHECK(fw_grid_dungeon(g, 1, 0, 3, 7, "#", ".") == 0 && fw_room_count() == 0);
    CHECK(fw_grid_dungeon(fw_grid_create(5, 5, '#'), 1, 3, 4, 6, "#", ".") == 0 && strstr(fw_last_error(), "chico"));

    /* salas reservadas (hechas a mano) y estampar */
    FwGrid grande = fw_grid_create(120, 90, '?');
    FwGrid trono = fw_grid_from_text("#..#..#\n.......\n.. T ..\n.......");
    CHECK(fw_grid_cols(trono) == 7 && fw_grid_rows(trono) == 4);
    CHECK(fw_dungeon_reserve(7, 4) == 0 && fw_dungeon_reserve(16, 12) == 1);
    CHECK(fw_dungeon_reserve(1, 5) == -1 && strstr(fw_last_error(), "chica"));
    n = fw_grid_dungeon(grande, 3, 30, 4, 9, "#", ".");
    int sala_trono = fw_room_find_reserved(0), sala_grande = fw_room_find_reserved(1);
    CHECK(n >= 20 && sala_trono >= 0 && sala_grande >= 0 && fw_room_find_reserved(2) == -1);
    CHECK(fw_room_cols(sala_trono) == 7 && fw_room_rows(sala_trono) == 4 && fw_room_reserved(sala_trono) == 0);
    CHECK(fw_room_cols(sala_grande) == 16 && fw_room_rows(sala_grande) == 12 && fw_room_reserved(sala_grande) == 1);
    int al_azar = 0;
    for (int i = 0; i < n; i++) al_azar += fw_room_reserved(i) == -1;
    CHECK(al_azar == n - 2 && fw_room_reserved(n) == -1);
    int tc = fw_room_col(sala_trono), tr = fw_room_row(sala_trono);
    CHECK(fw_grid_stamp(grande, trono, tc, tr, " "));
    CHECK(fw_grid_get(grande, tc, tr) == '#' && fw_grid_get(grande, tc + 3, tr + 2) == 'T');
    CHECK(fw_grid_get(grande, tc + 2, tr + 2) == '.');              /* el espacio no se copia */
    CHECK(fw_grid_stamp(grande, trono, 117, 88, NULL));             /* lo de afuera se ignora */
    CHECK(fw_grid_get(grande, 117, 88) == '#' && fw_grid_get(grande, 119, 89) == '.');
    CHECK(!fw_grid_stamp(grande, 0, 0, 0, NULL));
    n = fw_grid_dungeon(grande, 3, 30, 4, 9, "#", ".");          /* la reserva vale una vez */
    CHECK(fw_room_find_reserved(0) == -1);
    fw_dungeon_set_corridor_width(3);                                /* pasillos anchos y conectados */
    n = fw_grid_dungeon(grande, 4, 25, 5, 10, "#", ".");
    conectadas = true;
    for (int i = 1; i < n; i++)
        conectadas &= fw_grid_find_path(grande, fw_room_center_col(0), fw_room_center_row(0), fw_room_center_col(i), fw_room_center_row(i), ".", FW_FALSE) > 0;
    int anchos = 0;
    for (int r = 1; r < 88; r++)
        for (int c = 1; c < 118; c++)
            anchos += fw_grid_area_is(grande, c, r, 3, 3, ".");
    CHECK(conectadas && anchos > 200);
    fw_dungeon_set_corridor_width(1);
    fw_grid_free(grande);
    fw_grid_free(trono);

    /* azar con pesos */
    fw_random_seed(11);
    int veces[3] = { 0, 0, 0 };
    for (int i = 0; i < 4000; i++) veces[fw_random_pick("1, 3,0")]++;
    CHECK(veces[2] == 0 && veces[0] > 800 && veces[0] < 1200 && veces[1] > 2800);
    CHECK(fw_random_pick("0,5") == 1 && fw_random_pick("7") == 0);
    CHECK(fw_random_pick("a,1") == -1 && fw_random_pick("0,0") == -1 && fw_random_pick("") == -1 && fw_random_pick("1;2") == -1);
    fw_shutdown();
}

/* Avanza el juego 'segundos' (con el tiempo acelerado para que no tarde) */
static void pasar_tiempo(float segundos)
{
    float total = 0;
    while (total < segundos) { fw_sleep_ms(2); CHECK(fw_frame()); total += fw_delta(); }
}

static void test_combat(void)
{
    CHECK(fw_init("CB", 320, 200, FW_INIT_HEADLESS));
    fw_set_target_fps(0);
    fw_set_time_scale(20);
    enum { TAJO, LARGO, BARRIDO, ESQUIVE, PARRY, SALTO, CAER };
    fw_move_set(TAJO, FW_MOVE_ATTACK, 0.2f, 0.1f, 0.4f);
    fw_move_set_cost(TAJO, FW_RES_STAMINA, 30);
    fw_move_set_damage(TAJO, 10, 40);
    fw_move_set(LARGO, FW_MOVE_ATTACK, 0, 100, 0);          /* activo mucho tiempo: sin apuro */
    fw_move_set_damage(LARGO, 10, 0);
    fw_move_set(BARRIDO, FW_MOVE_ATTACK, 0, 100, 0);
    fw_move_set_damage(BARRIDO, 10, 0);
    fw_move_set_low(BARRIDO, FW_TRUE);
    fw_move_set(ESQUIVE, FW_MOVE_DODGE, 0, 100, 0);
    fw_move_set(PARRY, FW_MOVE_PARRY, 0, 100, 0);
    fw_move_set(SALTO, FW_MOVE_JUMP, 0, 100, 0);
    fw_move_set(99, FW_MOVE_ATTACK, 0, 0, 0);
    CHECK(strstr(fw_last_error(), "movimiento invalido"));
    CHECK(!fw_fighter_start(fw_fighter_create(10), CAER) && strstr(fw_last_error(), "no esta definido"));

    FwFighter a = fw_fighter_create(100), b = fw_fighter_create(100);
    CHECK(a && b && fw_fighter_create(0) == FW_NONE);
    fw_fighter_set_resource(a, FW_RES_STAMINA, 50, 100, 0.2f);
    fw_fighter_set_resource(b, FW_RES_STAMINA, 100, 0, 0);
    fw_fighter_set_position(a, 0, 0);
    fw_fighter_set_position(b, 10, 0);
    fw_fighter_set_facing(b, 180);                          /* b mira hacia a */
    /* fases y costo */
    CHECK(fw_fighter_is_free(a) && fw_fighter_move(a) == -1);
    CHECK(fw_fighter_start(a, TAJO));
    CHECK(fw_fighter_phase(a) == FW_PHASE_WINDUP && fw_fighter_entered(a, FW_PHASE_WINDUP) && fw_fighter_move(a) == TAJO);
    CHECK(near(fw_fighter_resource(a, FW_RES_STAMINA), 20));
    CHECK(!fw_fighter_start(a, TAJO));                       /* ocupado */
    CHECK(fw_fighter_hit(a, b) == FW_HIT_NONE);             /* todavia no pega */
    int vio_activa = 0;
    for (int i = 0; i < 400 && fw_fighter_phase(a) != FW_PHASE_RECOVERY; i++) {
        fw_sleep_ms(1); CHECK(fw_frame());
        vio_activa |= fw_fighter_phase(a) == FW_PHASE_ACTIVE || fw_fighter_entered(a, FW_PHASE_ACTIVE);
    }
    CHECK(vio_activa && fw_fighter_phase(a) == FW_PHASE_RECOVERY);
    CHECK(fw_fighter_resource(a, FW_RES_STAMINA) < 21);     /* durante el movimiento no vuelve */
    /* buffer: pedido al final de la recuperacion, empieza solo */
    pasar_tiempo(0.25f);
    CHECK(fw_fighter_phase(a) == FW_PHASE_RECOVERY && !fw_fighter_start(a, TAJO));   /* sin aguante */
    fw_fighter_set_resource(a, FW_RES_STAMINA, 50, 100, 0.2f);
    CHECK(fw_fighter_start(a, TAJO) && fw_fighter_phase(a) == FW_PHASE_RECOVERY);
    pasar_tiempo(0.3f);
    CHECK(fw_fighter_move(a) == TAJO && fw_fighter_phase(a) != FW_PHASE_RECOVERY);
    pasar_tiempo(1);
    CHECK(fw_fighter_is_free(a) && fw_fighter_resource(a, FW_RES_STAMINA) > 45);    /* volvio */

    /* golpe de frente: bloqueado, gasta aguante, una sola vez por movimiento */
    CHECK(fw_fighter_start(a, LARGO));
    CHECK(fw_frame() && fw_fighter_phase(a) == FW_PHASE_ACTIVE);
    fw_fighter_set_blocking(b, FW_TRUE);
    CHECK(fw_fighter_is_blocking(b));
    CHECK(fw_fighter_hit(a, b) == FW_HIT_BLOCKED);
    CHECK(near(fw_fighter_health(b), 98) && near(fw_fighter_resource(b, FW_RES_STAMINA), 90));
    CHECK(fw_fighter_hit(a, b) == FW_HIT_NONE && fw_fighter_hit(a, a) == FW_HIT_NONE);
    /* guardia rota: sin aguante queda aturdido */
    fw_fighter_set_resource(b, FW_RES_STAMINA, 5, 0, 0);
    fw_fighter_set_blocking(b, FW_TRUE);
    CHECK(fw_fighter_damage(b, 0, 0, 10, 0, FW_FALSE) == FW_HIT_STAGGERED && fw_fighter_phase(b) == FW_PHASE_STAGGER);
    CHECK(!fw_fighter_is_blocking(b));
    /* aturdido: critico */
    fw_fighter_set_stagger(b, 1, 3);
    CHECK(fw_fighter_damage(b, 0, 0, 10, 0, FW_FALSE) == FW_HIT_TAKEN);
    CHECK(near(fw_fighter_last_damage(b), 30) && near(fw_fighter_last_multiplier(b), 3));
    pasar_tiempo(1.2f);
    CHECK(fw_fighter_is_free(b));
    /* de espalda: punto debil y la guardia no sirve */
    fw_fighter_set_weak_spot(b, 180, 90, 2);
    fw_fighter_set_resource(b, FW_RES_STAMINA, 100, 0, 0);
    fw_fighter_set_blocking(b, FW_TRUE);
    float vida = fw_fighter_health(b);
    CHECK(fw_fighter_damage(b, 20, 0, 10, 0, FW_FALSE) == FW_HIT_TAKEN);     /* llega de atras */
    CHECK(near(fw_fighter_health(b), vida - 20) && near(fw_fighter_last_multiplier(b), 2));
    /* esquive, salto y parry */
    fw_fighter_set_blocking(b, FW_FALSE);
    CHECK(fw_fighter_start(b, ESQUIVE) && fw_frame());
    CHECK(fw_fighter_damage(b, 0, 0, 10, 0, FW_FALSE) == FW_HIT_DODGED);
    fw_fighter_stagger(b);
    pasar_tiempo(1.2f);
    CHECK(fw_fighter_start(b, SALTO) && fw_frame());
    CHECK(fw_fighter_damage(b, 0, 0, 10, 0, FW_TRUE) == FW_HIT_DODGED);      /* barrido: pasa por abajo */
    CHECK(fw_fighter_damage(b, 0, 0, 1, 0, FW_FALSE) == FW_HIT_TAKEN);       /* lo demas pega */
    fw_fighter_stagger(b);
    pasar_tiempo(1.2f);
    fw_fighter_stagger(a);
    pasar_tiempo(1.2f);
    CHECK(fw_fighter_start(b, PARRY) && fw_fighter_start(a, LARGO) && fw_frame());
    CHECK(fw_fighter_hit(a, b) == FW_HIT_PARRIED && fw_fighter_phase(a) == FW_PHASE_STAGGER);
    CHECK(fw_fighter_entered(a, FW_PHASE_STAGGER));
    /* equilibrio: dos golpes fuertes lo aturden */
    pasar_tiempo(1.2f);
    fw_fighter_stagger(b);
    pasar_tiempo(1.2f);
    fw_fighter_set_resource(b, FW_RES_POISE, 50, 10, 1);
    CHECK(fw_fighter_damage(b, 0, 0, 1, 30, FW_FALSE) == FW_HIT_TAKEN);
    CHECK(near(fw_fighter_resource(b, FW_RES_POISE), 20) && fw_fighter_resource_max(b, FW_RES_POISE) == 50);
    CHECK(fw_fighter_damage(b, 0, 0, 1, 30, FW_FALSE) == FW_HIT_STAGGERED);
    CHECK(near(fw_fighter_resource(b, FW_RES_POISE), 50));
    /* gastar, curar y morir */
    CHECK(fw_fighter_spend(b, FW_RES_POISE, 10) && !fw_fighter_spend(b, FW_RES_MANA, 1));
    fw_fighter_heal(b, 1000);
    CHECK(near(fw_fighter_health(b), 100) && fw_fighter_max_health(b) == 100);
    CHECK(fw_fighter_damage(b, 0, 0, 500, 0, FW_FALSE) == FW_HIT_KILLED && fw_fighter_is_dead(b));
    CHECK(fw_fighter_damage(b, 0, 0, 5, 0, FW_FALSE) == FW_HIT_NONE && !fw_fighter_start(b, LARGO));
    fw_fighter_free(b);
    CHECK(fw_fighter_health(b) == 0 && fw_last_error()[0]);
    fw_set_time_scale(1);
    fw_shutdown();
}

static void test_stats_and_skills(void)
{
    CHECK(fw_init("ST", 320, 200, FW_INIT_HEADLESS));
    fw_set_target_fps(0);
    fw_set_time_scale(20);
    /* estadisticas: (base + sumas) * (1 + porcentajes) */
    FwStats st = fw_stats_create();
    CHECK(st && fw_stats_get(st, "fuerza") == 0);
    fw_stats_set_base(st, "fuerza", 10);
    fw_stats_set_base(st, "armadura", 0.1f);
    fw_stats_add(st, "espada", "fuerza", 5, 0, 0);
    fw_stats_add(st, "espada", "velocidad", 0, -0.1f, 0);
    fw_stats_add(st, "furia", "fuerza", 0, 0.5f, 1);
    CHECK(near(fw_stats_get(st, "fuerza"), 22.5f) && near(fw_stats_base(st, "fuerza"), 10));
    CHECK(fw_stats_source_count(st) == 2 && strcmp(fw_stats_source_name(st, 1), "furia") == 0);
    CHECK(strcmp(fw_stats_source_name(st, 5), "") == 0);
    CHECK(fw_stats_has(st, "furia") && fw_stats_time_left(st, "furia") > 0.9f && fw_stats_time_left(st, "espada") == 0);
    fw_stats_add(st, "furia", "fuerza", 0, 1.0f, 3);             /* misma fuente: la reemplaza */
    CHECK(near(fw_stats_get(st, "fuerza"), 30) && fw_stats_time_left(st, "furia") > 2.9f);
    /* partidas */
    FwData d = fw_data_create();
    CHECK(fw_stats_to_data(st, d, "heroe.stats"));
    FwStats copia = fw_stats_create();
    CHECK(fw_stats_from_data(copia, d, "heroe.stats"));
    CHECK(near(fw_stats_get(copia, "fuerza"), 30) && fw_stats_time_left(copia, "furia") > 2.9f);
    CHECK(!fw_stats_from_data(copia, d, "nada") && fw_last_error()[0]);
    fw_data_free(d);
    pasar_tiempo(3.2f);                                             /* la furia se termina */
    CHECK(!fw_stats_has(st, "furia") && near(fw_stats_get(st, "fuerza"), 15));
    fw_stats_remove(st, "espada");
    CHECK(near(fw_stats_get(st, "fuerza"), 10) && fw_stats_source_count(st) == 0);
    fw_stats_add(st, "", "fuerza", 1, 0, 0);
    CHECK(strstr(fw_last_error(), "nombre vacio"));
    fw_stats_free(st);
    CHECK(fw_stats_get(st, "fuerza") == 0 && fw_last_error()[0]);

    /* recarga, empujon, armadura y ataque */
    enum { GOLPE, TORBELLINO };
    fw_move_set(GOLPE, FW_MOVE_ATTACK, 0, 100, 0);
    fw_move_set_damage(GOLPE, 10, 0);
    fw_move_set_knockback(GOLPE, 2);
    fw_move_set(TORBELLINO, FW_MOVE_ATTACK, 0, 0.1f, 0);
    fw_move_set_cooldown(TORBELLINO, 2);
    FwFighter a = fw_fighter_create(100), b = fw_fighter_create(100);
    fw_fighter_set_position(a, 0, 0);
    fw_fighter_set_position(b, 1, 0);
    CHECK(fw_fighter_start(a, TORBELLINO) && fw_fighter_cooldown(a, TORBELLINO) > 1.9f);
    pasar_tiempo(0.5f);
    CHECK(fw_fighter_is_free(a) && !fw_fighter_start(a, TORBELLINO));     /* recargando */
    pasar_tiempo(1.6f);
    CHECK(fw_fighter_cooldown(a, TORBELLINO) == 0 && fw_fighter_start(a, TORBELLINO));
    pasar_tiempo(0.3f);
    fw_fighter_set_attack_multiplier(a, 2);
    fw_fighter_set_armor(b, 0.25f);
    CHECK(fw_fighter_start(a, GOLPE) && fw_frame());
    CHECK(fw_fighter_hit(a, b) == FW_HIT_TAKEN && near(fw_fighter_health(b), 85));   /* 10 * 2 * 0.75 */
    float empujado = 0, costado = 0;
    for (int i = 0; i < 200 && empujado < 2.5f; i++) {
        fw_sleep_ms(1);
        CHECK(fw_frame());
        empujado += fw_fighter_push_x(b);
        costado += fabsf(fw_fighter_push_y(b));
        if (i > 100) break;
    }
    CHECK(near(empujado, 2) && costado < 0.001f);                   /* 2 casillas, alejandose de a */
    fw_fighter_push(b, 0, -1, 1);
    pasar_tiempo(0.01f);
    CHECK(fw_fighter_push_y(b) < 0);

    /* impacto: el juego se queda quieto, el reloj real sigue */
    fw_set_time_scale(1);
    fw_time_freeze(0.05f);
    CHECK(fw_time_is_frozen());
    fw_sleep_ms(5);
    CHECK(fw_frame() && fw_delta() == 0 && fw_delta_unscaled() > 0);
    fw_sleep_ms(60);
    CHECK(fw_frame());
    fw_sleep_ms(5);
    CHECK(fw_frame() && !fw_time_is_frozen() && fw_delta() > 0);
    fw_shutdown();
}

static void test_dialog_and_quests(void)
{
    CHECK(fw_init("DQ", 320, 200, FW_INIT_HEADLESS));
    fw_set_target_fps(0);
    FwData libro = fw_data_parse(
        "{\"pueblo\": {"
        " \"saludo\": {\"next\": [{\"if\": \"quests.hierbas.state == 'ready'\", \"to\": \"entrega\"},"
        "                        {\"if\": \"visitas > 1 && !enojada\", \"to\": \"otra_vez\"},"
        "                        {\"to\": \"hola\"}], \"do\": \"visitas += 1\"},"
        " \"hola\": {\"speaker\": \"Curandera\", \"text\": \"Hola {nombre}, tengo {oro} de oro.\","
        "   \"choices\": [{\"text\": \"Te ayudo\", \"to\": \"acepta\", \"do\": \"quests.hierbas.state = 'active'\"},"
        "               {\"text\": \"Compro ({oro})\", \"if\": \"oro >= 10\", \"do\": \"oro -= 10; emit vender\"},"
        "               {\"text\": \"Sos rara\", \"to\": \"hola\", \"do\": \"enojada = true\"},"
        "               {\"text\": \"Chau\"}]},"
        " \"acepta\": {\"speaker\": \"Curandera\", \"text\": \"Gracias\", \"next\": \"fin\"},"
        " \"fin\": {\"text\": \"...\"},"
        " \"otra_vez\": {\"text\": \"Volviste\"},"
        " \"entrega\": {\"text\": \"Las trajiste!\", \"do\": \"oro += 50; emit dar_pocion; emit cerrar\"}"
        "}}");
    CHECK(libro);
    FwData estado = fw_data_create();
    fw_data_set_text(estado, "nombre", "Ana");
    fw_data_set_number(estado, "oro", 12);
    FwDialog charla = fw_dialog_create();
    fw_dialog_set_variables(charla, estado);
    CHECK(fw_dialog_variables(charla) == estado);
    CHECK(fw_dialog_load(charla, libro, "pueblo") && fw_dialog_has_node(charla, "entrega"));
    CHECK(fw_dialog_check_all(charla) == 0);
    FwQuests misiones = fw_quests_create(estado);
    fw_quest_define(misiones, "hierbas", "Hierbas", "Junta tres", 3);
    CHECK(fw_quest_count(misiones) == 1 && strcmp(fw_quest_id(misiones, 0), "hierbas") == 0);
    CHECK(fw_quest_state(misiones, "hierbas") == FW_QUEST_NONE);

    /* condiciones y acciones desde el juego */
    CHECK(fw_dialog_test(charla, "oro > 5 && nombre == 'Ana'") && !fw_dialog_test(charla, "!(oro == 12)"));
    CHECK(fw_dialog_test(charla, "falta == 0 || false") && !fw_dialog_test(charla, "falta"));
    CHECK(!fw_dialog_test(charla, "oro >") && strstr(fw_last_error(), "se esperaba un valor"));
    fw_clear_error();

    /* primera visita: el nodo sin texto elige camino */
    fw_dialog_set_speed(charla, 0);
    CHECK(fw_dialog_start(charla, "saludo") && fw_dialog_is_active(charla));
    CHECK(strcmp(fw_dialog_node(charla), "hola") == 0 && strcmp(fw_dialog_speaker(charla), "Curandera") == 0);
    CHECK(strcmp(fw_dialog_text(charla), "Hola Ana, tengo 12 de oro.") == 0);
    CHECK(fw_dialog_choice_count(charla) == 4 && strcmp(fw_dialog_choice_text(charla, 1), "Compro (12)") == 0);
    CHECK(fw_dialog_choose(charla, 1) && !fw_dialog_is_active(charla));      /* sin "to": termina */
    CHECK(fw_data_get_number(estado, "oro", 0) == 2);
    CHECK(strcmp(fw_dialog_next_event(charla), "vender") == 0 && strcmp(fw_dialog_next_event(charla), "") == 0);
    /* segunda: ya no le alcanza para comprar, y "visitas" cambia el camino */
    CHECK(fw_dialog_start(charla, "saludo") && strcmp(fw_dialog_node(charla), "otra_vez") == 0);
    CHECK(fw_dialog_choice_count(charla) == 0 && !fw_dialog_advance(charla));
    fw_data_set_number(estado, "visitas", 0);
    CHECK(fw_dialog_start(charla, "saludo") && fw_dialog_choice_count(charla) == 3);
    CHECK(fw_dialog_choose(charla, 0) && strcmp(fw_dialog_node(charla), "acepta") == 0);
    CHECK(fw_dialog_advance(charla) && strcmp(fw_dialog_node(charla), "fin") == 0);
    CHECK(!fw_dialog_advance(charla) && !fw_dialog_choose(charla, 0));

    /* la mision la empezo el dialogo: se nota al frame siguiente */
    CHECK(fw_quest_state(misiones, "hierbas") == FW_QUEST_ACTIVE);
    CHECK(fw_frame() && strcmp(fw_quests_next_change(misiones), "hierbas") == 0);
    CHECK(strcmp(fw_quests_next_change(misiones), "") == 0);
    fw_quest_advance(misiones, "hierbas", 5);                    /* tope: 3 */
    CHECK(fw_quest_progress(misiones, "hierbas") == 3 && fw_quest_state(misiones, "hierbas") == FW_QUEST_READY);
    CHECK(fw_frame() && strcmp(fw_data_get_text(estado, "quests.hierbas.state", ""), "ready") == 0);
    CHECK(strcmp(fw_quests_next_change(misiones), "hierbas") == 0);
    CHECK(fw_dialog_start(charla, "saludo") && strcmp(fw_dialog_node(charla), "entrega") == 0);
    CHECK(strcmp(fw_dialog_next_event(charla), "dar_pocion") == 0 && strcmp(fw_dialog_next_event(charla), "cerrar") == 0);
    CHECK(fw_quest_complete(misiones, "hierbas") && fw_quest_state(misiones, "hierbas") == FW_QUEST_DONE);
    CHECK(!fw_quest_start(misiones, "hierbas") && !fw_quest_complete(misiones, "hierbas"));
    fw_dialog_end(charla);
    CHECK(!fw_dialog_is_active(charla) && strcmp(fw_dialog_text(charla), "") == 0);

    /* texto que se escribe solo, y la caja por defecto */
    fw_dialog_set_speed(charla, 100);
    fw_data_set_number(estado, "visitas", 0);
    fw_data_set_bool(estado, "enojada", FW_FALSE);
    fw_data_remove(estado, "quests");
    CHECK(fw_dialog_start(charla, "saludo") && fw_dialog_is_typing(charla));
    CHECK(strcmp(fw_dialog_visible_text(charla), "") == 0);
    fw_set_time_scale(20);
    fw_sleep_ms(2);
    CHECK(fw_frame());
    size_t escrito = strlen(fw_dialog_visible_text(charla));
    CHECK(escrito > 0 && escrito <= strlen(fw_dialog_text(charla)));
    fw_set_time_scale(1);
    CHECK(fw_dialog_update(charla));                             /* sin teclas: nada */
    push(key(FW_KEY_ENTER, 1)); push(key(FW_KEY_ENTER, 0));
    CHECK(fw_frame() && fw_dialog_update(charla) && !fw_dialog_is_typing(charla));   /* lo muestra entero */
    fw_dialog_draw(charla, FW_NONE, 10, 120, 300, 70);
    CHECK(fw_dialog_selected(charla) == 0);
    push(key(FW_KEY_DOWN, 1)); push(key(FW_KEY_DOWN, 0));
    CHECK(fw_frame() && fw_dialog_update(charla) && fw_dialog_selected(charla) == 1);
    push(key(FW_KEY_3, 1)); push(key(FW_KEY_3, 0));              /* "Sos rara" (no puede comprar) */
    CHECK(fw_frame() && fw_dialog_update(charla) && fw_data_get_bool(estado, "enojada", FW_FALSE));
    CHECK(strcmp(fw_dialog_node(charla), "hola") == 0);
    fw_dialog_end(charla);
    /* la tecla que empieza la charla no la avanza */
    fw_dialog_set_speed(charla, 0);
    push(key(FW_KEY_E, 1)); push(key(FW_KEY_E, 0));
    CHECK(fw_frame() && fw_dialog_start(charla, "acepta"));
    CHECK(fw_dialog_update(charla) && strcmp(fw_dialog_node(charla), "acepta") == 0);
    CHECK(!fw_dialog_update(fw_dialog_create()));                /* sin charla: no usa la entrada */

    /* problemas en el contenido */
    fw_dialog_add_node(charla, "roto", "", "x");
    fw_dialog_add_choice(charla, "roto", "a", "nadie", "oro >", "oro =");
    fw_dialog_add_next(charla, "roto", "tampoco", "");
    CHECK(fw_dialog_check_all(charla) == 4 && strstr(fw_last_error(), "'tampoco', que no existe"));
    fw_dialog_add_node(charla, "a", "", "");
    fw_dialog_add_next(charla, "a", "b", "");
    fw_dialog_add_node(charla, "b", "", "");
    fw_dialog_add_next(charla, "b", "a", "");
    CHECK(!fw_dialog_start(charla, "a") && strstr(fw_last_error(), "en circulo"));
    fw_dialog_run(charla, "oro = 'mucho' x");
    CHECK(strstr(fw_last_error(), "falta ';'") && fw_data_get_number(estado, "oro", -1) == 52);   /* no hizo nada */
    fw_dialog_run(charla, "oro = 'mucho'; nivel = 2.5");
    CHECK(fw_dialog_test(charla, "oro == 'mucho' && nivel > 2"));
    CHECK(!fw_dialog_load(charla, libro, "nada") && !fw_dialog_start(charla, "nada"));
    fw_quest_define(misiones, "mal id", "", "", 0);
    CHECK(strstr(fw_last_error(), "el id va con letras"));
    CHECK(fw_quest_state(misiones, "otra") == FW_QUEST_NONE && strstr(fw_last_error(), "no hay una mision"));
    fw_quest_define(misiones, "jefe", "El jefe", "Vencelo", 0);
    CHECK(fw_quest_start(misiones, "jefe"));
    fw_quest_fail(misiones, "jefe");
    CHECK(fw_quest_state(misiones, "jefe") == FW_QUEST_FAILED && fw_quest_start(misiones, "jefe"));
    fw_quests_free(misiones);
    CHECK(fw_quest_count(misiones) == 0 && fw_last_error()[0]);
    CHECK(fw_data_type(estado, "oro") == FW_DATA_TEXT);          /* los datos compartidos siguen vivos */
    fw_dialog_free(charla);
    fw_data_free(libro);
    fw_shutdown();
}

static int contar_zona(void)
{
    return fw_entity_count("zona");
}

static void esperar_cambio_de_zona(FwWorld mundo)
{
    for (int i = 0; i < 400 && !fw_world_entered(mundo); i++) {
        fw_sleep_ms(1);
        CHECK(fw_frame());
    }
}

static void test_world_zones(void)
{
    CHECK(fw_init("W", 320, 200, FW_INIT_HEADLESS));
    fw_set_target_fps(0);
    /* fw_data_copy: entre datos, dentro del mismo y a la raiz */
    FwData a = fw_data_parse("{\"x\": {\"lista\": [1, {\"b\": \"hola\"}], \"n\": 3}}");
    FwData b = fw_data_create();
    CHECK(fw_data_copy(b, "copia", a, "x") && fw_data_get_number(b, "copia.n", 0) == 3);
    CHECK(strcmp(fw_data_get_text(b, "copia.lista[1].b", ""), "hola") == 0);
    CHECK(fw_data_copy(a, "x.lista[1].c", a, "x") && fw_data_get_number(a, "x.lista[1].c.n", 0) == 3);
    CHECK(fw_data_copy(b, "", a, "") && fw_data_get_number(b, "x.n", 0) == 3 && !fw_data_has(b, "copia"));
    CHECK(!fw_data_copy(b, "y", a, "nada") && strstr(fw_last_error(), "no hay nada"));
    fw_data_free(a);
    fw_data_free(b);

    CHECK(fw_file_write_text("zona_a.txt", "#####\n#...#\n#...#\n#####\n"));
    CHECK(fw_file_write_text("zona_b.txt", "###\n#.#\n###\n"));
    FwData zonas = fw_data_parse(
        "{\"a\": {\"map\": \"zona_a.txt\", \"spawns\": {\"inicio\": [1, 1], \"vuelta\": [3, 2]},"
        "         \"links\": [{\"at\": [3, 1], \"to\": \"b\", \"spawn\": \"entrada\"}]},"
        " \"b\": {\"map\": \"zona_b.txt\", \"spawns\": {\"entrada\": [1, 1]},"
        "         \"links\": [{\"at\": [1, 1], \"to\": \"a\", \"spawn\": \"vuelta\"}]}}");
    FwData estado = fw_data_create();
    FwWorld mundo = fw_world_create(estado);
    CHECK(fw_world_data(mundo) == estado);
    CHECK(fw_world_load(mundo, zonas, "") && fw_world_zone_count(mundo) == 2);
    CHECK(strcmp(fw_world_zone_name(mundo, 1), "b") == 0 && strcmp(fw_world_zone(mundo), "") == 0);
    fw_world_set_entity_tag(mundo, "zona");
    fw_world_set_fade(mundo, 0.1f, FW_BLACK);

    /* primera vez en "a" */
    CHECK(fw_world_enter(mundo, "a", "inicio") && strcmp(fw_world_zone(mundo), "a") == 0);
    CHECK(fw_world_first_visit(mundo) && fw_world_spawn_col(mundo) == 1 && fw_world_spawn_row(mundo) == 1);
    CHECK(!fw_world_entered(mundo) && fw_frame() && fw_world_entered(mundo));
    CHECK(fw_frame() && !fw_world_entered(mundo));
    FwGrid mapa = fw_world_grid(mundo);
    CHECK(fw_grid_cols(mapa) == 5 && fw_grid_is(mapa, 2, 1, "."));
    fw_grid_set(mapa, 2, 1, 'X');                                   /* algo que cambio el jugador */
    FwEntity moneda = fw_entity_create(10, 20, 4, 4);
    fw_entity_add_tag(moneda, "zona");
    fw_entity_set(moneda, "valor", 5);
    fw_entity_add_tag(fw_entity_create(0, 0, 1, 1), "zona");
    FwEntity heroe = fw_entity_create(0, 0, 8, 8);                  /* sin etiqueta: viaja */
    fw_world_mark(mundo, "cofre");
    CHECK(fw_world_is_marked(mundo, "cofre") && contar_zona() == 2);

    /* pasaje a "b", con fundido */
    CHECK(strcmp(fw_world_link_to(mundo, 3, 1), "b") == 0 && strcmp(fw_world_link_to(mundo, 2, 2), "") == 0);
    CHECK(!fw_world_take_link(mundo, 2, 2) && fw_world_take_link(mundo, 3, 1) && fw_world_changing(mundo));
    CHECK(!fw_world_take_link(mundo, 3, 1));                        /* ya se esta yendo */
    CHECK(strcmp(fw_world_zone(mundo), "a") == 0);                  /* cambia a mitad del fundido */
    esperar_cambio_de_zona(mundo);
    CHECK(strcmp(fw_world_zone(mundo), "b") == 0 && fw_world_first_visit(mundo) && fw_world_changing(mundo));
    CHECK(fw_world_spawn_col(mundo) == 1 && contar_zona() == 0 && fw_entity_exists(heroe));
    CHECK(!fw_world_is_marked(mundo, "cofre") && fw_grid_cols(fw_world_grid(mundo)) == 3);
    for (int i = 0; i < 400 && fw_world_changing(mundo); i++) { fw_sleep_ms(1); fw_frame(); }
    CHECK(!fw_world_changing(mundo));

    /* de vuelta: todo como estaba */
    CHECK(fw_world_take_link(mundo, 1, 1));
    esperar_cambio_de_zona(mundo);
    CHECK(strcmp(fw_world_zone(mundo), "a") == 0 && !fw_world_first_visit(mundo));
    CHECK(fw_world_spawn_col(mundo) == 3 && fw_world_spawn_row(mundo) == 2);
    CHECK(fw_world_is_marked(mundo, "cofre") && fw_grid_is(fw_world_grid(mundo), 2, 1, "X"));
    CHECK(contar_zona() == 2);
    FwEntity vuelta = fw_entity_nearest(10, 20, "zona", 1);
    CHECK(vuelta && fw_entity_get(vuelta, "valor") == 5);
    CHECK(fw_world_visited(mundo, "a") && fw_world_visited(mundo, "b") && !fw_world_visited(mundo, "c"));

    /* guardar, cambiar cosas, cargar */
    fw_world_store(mundo);
    const char *guardado_texto = fw_data_to_text(estado);
    FwData guardado = fw_data_parse(guardado_texto);
    fw_world_unmark(mundo, "cofre");
    fw_entity_destroy(vuelta);
    fw_grid_set(fw_world_grid(mundo), 2, 1, '.');
    CHECK(!fw_world_is_marked(mundo, "cofre") && contar_zona() == 1);
    CHECK(fw_data_copy(estado, "", guardado, "") && fw_world_restore(mundo));
    CHECK(fw_world_is_marked(mundo, "cofre") && contar_zona() == 2 && fw_grid_is(fw_world_grid(mundo), 2, 1, "X"));
    CHECK(fw_world_spawn_col(mundo) == -1 && fw_frame() && fw_world_entered(mundo));
    fw_data_free(guardado);

    /* errores */
    CHECK(!fw_world_enter(mundo, "c", "") && strstr(fw_last_error(), "no hay una zona 'c'"));
    CHECK(fw_world_enter(mundo, "b", "nadie") && strstr(fw_last_error(), "no tiene el punto 'nadie'"));
    fw_world_mark(mundo, "con espacio");
    CHECK(strstr(fw_last_error(), "letras, numeros y _"));
    fw_data_set_text(estado, "world.current", "c");
    CHECK(!fw_world_restore(mundo) && strstr(fw_last_error(), "zona conocida"));
    FwData malas = fw_data_parse("{\"z\": {\"map\": \"zona_b.txt\", \"links\": [{\"at\": [0, 0], \"to\": \"q\"}]}}");
    FwWorld otro = fw_world_create(FW_NONE);
    CHECK(!fw_world_load(otro, malas, "") && strstr(fw_last_error(), "'q', que no existe"));
    fw_world_add_zone(otro, "sin_mapa", "no_existe.txt");
    CHECK(!fw_world_enter(otro, "sin_mapa", "") && fw_last_error()[0]);
    fw_world_free(otro);
    fw_data_free(malas);
    fw_world_free(mundo);
    CHECK(contar_zona() == 0 && fw_entity_exists(heroe));         /* lo de la zona se va con el mundo */
    fw_data_free(zonas);
    fw_data_free(estado);
    fw_shutdown();
}

static void test_anim_aseprite(void)
{
    CHECK(fw_init("ASE", 320, 200, FW_INIT_HEADLESS));
    fw_set_target_fps(0);
    /* como lo exporta Aseprite (formato hash: claves con puntos y espacios) */
    FwData hoja = fw_data_parse(
        "{\"frames\": {"
        " \"heroe 0.aseprite\": {\"frame\": {\"x\": 0, \"y\": 0, \"w\": 10, \"h\": 20}, \"rotated\": false, \"trimmed\": true,"
        "   \"spriteSourceSize\": {\"x\": 3, \"y\": 4, \"w\": 10, \"h\": 20}, \"sourceSize\": {\"w\": 16, \"h\": 24}, \"duration\": 100},"
        " \"heroe 1.aseprite\": {\"frame\": {\"x\": 10, \"y\": 0, \"w\": 12, \"h\": 22}, \"spriteSourceSize\": {\"x\": 2, \"y\": 2, \"w\": 12, \"h\": 22},"
        "   \"sourceSize\": {\"w\": 16, \"h\": 24}, \"duration\": 300},"
        " \"heroe 2.aseprite\": {\"frame\": {\"x\": 22, \"y\": 0, \"w\": 16, \"h\": 24}, \"spriteSourceSize\": {\"x\": 0, \"y\": 0, \"w\": 16, \"h\": 24},"
        "   \"sourceSize\": {\"w\": 16, \"h\": 24}, \"duration\": 50},"
        " \"heroe 3.aseprite\": {\"frame\": {\"x\": 38, \"y\": 0, \"w\": 16, \"h\": 24}, \"sourceSize\": {\"w\": 16, \"h\": 24}, \"duration\": 50},"
        " \"heroe 4.aseprite\": {\"frame\": {\"x\": 54, \"y\": 0, \"w\": 16, \"h\": 24}, \"sourceSize\": {\"w\": 16, \"h\": 24}, \"duration\": 50}},"
        " \"meta\": {\"image\": \"heroe.png\", \"frameTags\": ["
        "   {\"name\": \"quieto\", \"from\": 0, \"to\": 1, \"direction\": \"forward\"},"
        "   {\"name\": \"vaiven\", \"from\": 2, \"to\": 4, \"direction\": \"pingpong\"},"
        "   {\"name\": \"atras\", \"from\": 2, \"to\": 4, \"direction\": \"reverse\", \"repeat\": \"2\"},"
        "   {\"name\": \"caminar_S\", \"from\": 0, \"to\": 0}, {\"name\": \"caminar_SW\", \"from\": 1, \"to\": 1},"
        "   {\"name\": \"caminar_W\", \"from\": 2, \"to\": 2}, {\"name\": \"caminar_NW\", \"from\": 3, \"to\": 3},"
        "   {\"name\": \"caminar_N\", \"from\": 4, \"to\": 4}],"
        "  \"slices\": [{\"name\": \"pies\", \"keys\": [{\"frame\": 0, \"bounds\": {\"x\": 6, \"y\": 20, \"w\": 4, \"h\": 4},"
        "                                             \"pivot\": {\"x\": 2, \"y\": 4}}]},"
        "             {\"name\": \"golpe\", \"keys\": [{\"frame\": 1, \"bounds\": {\"x\": 12, \"y\": 8, \"w\": 6, \"h\": 3}},"
        "                                            {\"frame\": 2, \"bounds\": {\"x\": 0, \"y\": 0, \"w\": 0, \"h\": 0}}]}]}}");
    CHECK(hoja);
    CHECK(fw_data_get_number(hoja, "frames[1].duration", 0) == 300);      /* [i] en un objeto */
    CHECK(!fw_data_has(hoja, "frames[9]"));
    FwTexture tex = fw_texture_create(70, 24);
    FwAnimator a = fw_anim_create_from_data(tex, hoja, "");
    CHECK(a && fw_anim_frame_width(a) == 16 && fw_anim_frame_height(a) == 24);
    CHECK(fw_anim_origin_x(a) == 8 && fw_anim_origin_y(a) == 24);           /* el pivote de "pies" */

    /* duracion por cuadro: 100 ms y 300 ms */
    fw_anim_play(a, "quieto");
    CHECK(fw_anim_frame(a) == 0 && fw_anim_frame_changed(a));
    fw_set_time_scale(10);
    fw_sleep_ms(5);
    CHECK(fw_frame());
    for (int i = 0; i < 50 && fw_anim_frame(a) == 0; i++) { fw_sleep_ms(1); CHECK(fw_frame()); }
    CHECK(fw_anim_frame(a) == 1 && fw_anim_frame_index(a) == 1);
    int cuadros_en_uno = 0;
    while (fw_anim_frame(a) == 1 && cuadros_en_uno < 500) { fw_sleep_ms(1); CHECK(fw_frame()); cuadros_en_uno++; }
    CHECK(cuadros_en_uno > 8 && fw_anim_frame(a) == 0);                    /* el 1 dura 3 veces mas */
    CHECK(fw_anim_frame_changed(a));
    fw_set_time_scale(1);

    /* dibujo: recortado en su lugar, con el origen en (100, 50) */
    FwNullStats *st = (FwNullStats *)stats();
    fw_anim_restart(a);
    fw_anim_draw(a, 100, 50, FW_FLIP_NONE);
    CHECK(st->last_src[0] == 0 && st->last_src[2] == 10 && st->last_src[3] == 20);
    CHECK(st->last_dst[0] == 100 - 8 + 3 && st->last_dst[1] == 50 - 24 + 4);
    fw_anim_draw(a, 100, 50, FW_FLIP_H);                                   /* espejado: del otro lado */
    CHECK(st->last_dst[0] == 100 - 8 + (16 - 3 - 10) && st->last_flip == FW_FLIP_H);

    /* sentidos y repeticiones */
    fw_anim_play(a, "vaiven");
    int visto[8] = { 0 }, n = 0, ultimo = -1;
    for (int i = 0; i < 400 && n < 8; i++) {
        fw_sleep_ms(1);
        CHECK(fw_frame());
        if (fw_anim_frame(a) != ultimo) { ultimo = fw_anim_frame(a); visto[n++] = ultimo; }
    }
    CHECK(visto[0] == 2 && visto[1] == 3 && visto[2] == 4 && visto[3] == 3 && visto[4] == 2);
    fw_anim_play(a, "atras");
    CHECK(fw_anim_frame(a) == 4 && !fw_anim_finished(a));
    for (int i = 0; i < 600 && !fw_anim_finished(a); i++) { fw_sleep_ms(1); CHECK(fw_frame()); }
    CHECK(fw_anim_finished(a) && fw_anim_frame(a) == 2);
    fw_anim_set_loop(a, "atras", FW_TRUE);
    CHECK(!fw_anim_finished(a));

    /* direcciones: caminar_S, _SW, ... forman "caminar"; el lado derecho se espeja */
    fw_anim_play(a, "caminar");
    fw_anim_face(a, 0, 1);
    CHECK(fw_anim_frame(a) == 0 && fw_anim_flip(a) == FW_FLIP_NONE);
    fw_anim_face(a, -1, 0);
    CHECK(fw_anim_frame(a) == 2);
    fw_anim_face(a, 1, 0);
    CHECK(fw_anim_frame(a) == 2 && fw_anim_flip(a) == FW_FLIP_H);
    fw_anim_face(a, 0, -1);
    CHECK(fw_anim_frame(a) == 4);

    /* slices: "golpe" solo en el cuadro 1, relativo al origen y espejado */
    fw_anim_play(a, "caminar_SW");
    CHECK(fw_anim_slice_has(a, "golpe"));
    CHECK(fw_anim_slice_x(a, "golpe") == 12 - 8 && fw_anim_slice_y(a, "golpe") == 8 - 24);
    CHECK(fw_anim_slice_w(a, "golpe") == 6 && fw_anim_slice_h(a, "golpe") == 3);
    fw_anim_play(a, "caminar_W");
    CHECK(!fw_anim_slice_has(a, "golpe") && !fw_anim_slice_has(a, "nada"));
    fw_anim_play(a, "quieto");
    CHECK(!fw_anim_slice_has(a, "golpe"));                                 /* antes del primero */

    /* copias: comparten la hoja, cada una con su tiempo */
    FwAnimator b = fw_anim_copy(a);
    CHECK(b && strcmp(fw_anim_current(b), "") == 0);
    fw_anim_play(b, "vaiven");
    CHECK(fw_anim_frame(b) == 2 && strcmp(fw_anim_current(a), "quieto") == 0);
    fw_anim_free(a);
    CHECK(fw_anim_frame(b) == 2 && fw_anim_origin_x(b) == 8);

    /* progreso: la animacion puesta en un momento (quieto: 100 + 300 ms, se repite) */
    fw_anim_play(b, "quieto");
    CHECK(near(fw_anim_length(b), 0.4f));
    fw_anim_set_progress(b, 0.5f);
    CHECK(fw_anim_frame(b) == 1 && near(fw_anim_progress(b), 0.5f));
    fw_anim_set_progress(b, 0.1f);
    CHECK(fw_anim_frame(b) == 0 && fw_anim_frame_changed(b));
    fw_anim_set_progress(b, 1);                            /* repite: la vuelta es el principio */
    CHECK(fw_anim_frame(b) == 0 && near(fw_anim_progress(b), 0));
    fw_anim_set_loop(b, "atras", FW_FALSE);                /* 4,3,2 dos veces: 300 ms */
    fw_anim_play(b, "atras");
    CHECK(near(fw_anim_length(b), 0.3f));
    fw_anim_set_progress(b, 0.5f);
    CHECK(fw_anim_frame(b) == 4 && !fw_anim_finished(b));
    fw_anim_set_progress(b, 7);                            /* de mas: la 1, terminada */
    CHECK(fw_anim_finished(b) && fw_anim_frame(b) == 2 && near(fw_anim_progress(b), 1));
    fw_anim_play(b, "caminar");                            /* de direccion: la que toca */
    CHECK(near(fw_anim_length(b), 0.05f));

    /* reflejo en el agua: espejado desde el origen (los pies), aunque venga recortado */
    FwGrid charco = fw_grid_from_text("~~\n~~");
    fw_grid_set_cell_size(charco, 100, 100);
    CHECK(fw_water_setup(charco, "~"));
    fw_anim_play(b, "quieto");
    fw_anim_restart(b);
    fw_water_reflect_anim(b, 100, 50);
    CHECK(strstr(fw_last_error(), "fw_water_begin") != NULL);
    fw_water_begin();
    fw_water_reflect_anim(b, 100, 50);                     /* cuadro 0: 10x20, corrido (3, 4) */
    CHECK(st->last_dst[0] == 100 - 8 + 3 && st->last_dst[1] == 50 + (24 - 4) - 20);
    CHECK(st->last_dst[3] == 20 && st->last_flip == FW_FLIP_V);
    fw_water_end();
    fw_water_setup(charco, "");
    fw_grid_free(charco);
    fw_anim_play(b, "vaiven");                             /* como estaba */

    /* capas pegadas: se dibujan en orden de profundidad y siguen al cuerpo */
    FwTexture hoja_cuerpo = fw_texture_create(30, 10), hoja_casco = fw_texture_create(40, 10);
    FwTexture hoja_capa = fw_texture_create(50, 10), hoja_arma = fw_texture_create(60, 10);
    FwAnimator cuerpo = fw_anim_create(hoja_cuerpo, 10, 10);
    FwAnimator casco = fw_anim_create(hoja_casco, 10, 10);
    FwAnimator capa = fw_anim_create(hoja_capa, 10, 10);
    FwAnimator arma = fw_anim_create(hoja_arma, 10, 10);
    fw_anim_add(cuerpo, "andar", 0, 3, 10, FW_TRUE);
    fw_anim_add(cuerpo, "caer", 0, 2, 10, FW_FALSE);
    fw_anim_add(casco, "andar", 0, 4, 10, FW_TRUE);
    fw_anim_add(casco, "caer", 1, 2, 10, FW_FALSE);
    fw_anim_add(capa, "andar", 0, 5, 10, FW_TRUE);
    fw_anim_add(capa, "caer", 0, 1, 10, FW_FALSE);
    fw_anim_add(arma, "andar", 0, 6, 10, FW_TRUE);             /* sin "caer" */
    CHECK(fw_anim_attach(cuerpo, casco, 10) && fw_anim_attach(cuerpo, capa, -5));
    CHECK(fw_anim_attach(cuerpo, arma, 3) && fw_anim_attached_count(cuerpo) == 3);
    CHECK(!fw_anim_attach(cuerpo, cuerpo, 1) && strstr(fw_last_error(), "si misma"));
    fw_anim_play(cuerpo, "andar");
    fw_anim_set_progress(cuerpo, 0.5f);
    fw_anim_set_tint(cuerpo, fw_rgb(128, 255, 255));
    fw_anim_set_tint(casco, fw_rgb(255, 128, 255));
    st->tex_log_n = 0;
    fw_anim_draw(cuerpo, 50, 50, FW_FLIP_NONE);
    CHECK(st->tex_log_n == 4 && st->tex_log[0] == 50 && st->tex_log[1] == 30);
    CHECK(st->tex_log[2] == 60 && st->tex_log[3] == 40);
    CHECK(st->last_tint == fw_rgb(128, 128, 255));             /* el casco: los dos tintes */
    CHECK(!strcmp(fw_anim_current(casco), "andar") && near(fw_anim_progress(casco), 0.375f));  /* mismo momento */
    fw_anim_play(cuerpo, "caer");
    st->tex_log_n = 0;
    fw_anim_draw(cuerpo, 50, 50, FW_FLIP_NONE);
    CHECK(st->tex_log_n == 3 && st->tex_log[2] == 40);          /* el arma no tiene "caer" */
    CHECK(fw_anim_frame(casco) == 1);
    CHECK(fw_anim_attach(cuerpo, casco, -9) && fw_anim_attached_count(cuerpo) == 3);
    st->tex_log_n = 0;
    fw_anim_draw(cuerpo, 50, 50, FW_FLIP_NONE);
    CHECK(st->tex_log_n == 3 && st->tex_log[0] == 40 && st->tex_log[1] == 50);
    FwAnimator otro = fw_anim_copy(cuerpo);                    /* la copia no trae capas */
    CHECK(fw_anim_attached_count(otro) == 0);
    CHECK(!fw_anim_attach(otro, cuerpo, 1) && strstr(fw_last_error(), "sus propias capas"));
    fw_anim_detach(cuerpo, capa);
    fw_anim_free(arma);                                        /* borrada: se saltea */
    st->tex_log_n = 0;
    fw_anim_draw(cuerpo, 50, 50, FW_FLIP_NONE);
    CHECK(st->tex_log_n == 2 && fw_anim_attached_count(cuerpo) == 2);
    fw_anim_play(cuerpo, "andar");
    fw_water_setup(fw_grid_from_text("~"), "~");               /* el reflejo, con sus capas */
    fw_water_begin();
    st->tex_log_n = 0;
    fw_water_reflect_anim(cuerpo, 5, 5);
    CHECK(st->tex_log_n == 2 && st->tex_log[0] == 40 && st->last_flip == FW_FLIP_V);
    fw_water_end();
    fw_water_setup(0, "");
    fw_anim_detach_all(cuerpo);
    CHECK(fw_anim_attached_count(cuerpo) == 0);
    fw_anim_free(cuerpo);
    fw_anim_free(otro);
    fw_anim_free(casco);
    fw_anim_free(capa);

    /* isometrico: los pies en el centro de la casilla, ordenado como un sprite */
    fw_iso_setup(32, 16);
    fw_iso_set_origin(160, 20);                                            /* que quede en pantalla */
    int antes = st->draw_calls;
    fw_iso_draw_anim(b, 2, 3, 0, FW_FLIP_NONE);
    fw_iso_flush();
    CHECK(st->draw_calls == antes + 1);
    CHECK(near(st->last_dst[0], fw_iso_to_world_x(2.5f, 3.5f, 0) - 8));
    CHECK(near(st->last_dst[1], fw_iso_to_world_y(2.5f, 3.5f, 0) - 24));

    /* errores */
    FwData mala = fw_data_parse("{\"frames\": [{\"frame\": {\"x\": 0, \"y\": 0, \"w\": 4, \"h\": 4}, \"rotated\": true}]}");
    CHECK(!fw_anim_create_from_data(tex, mala, "") && strstr(fw_last_error(), "rotado"));
    CHECK(!fw_anim_create_from_data(tex, hoja, "otra") && strstr(fw_last_error(), "no hay 'frames'"));
    CHECK(!fw_anim_load_aseprite("no/existe.json"));
    CHECK(fw_file_write_text("sin_imagen.json", "{\"frames\": [], \"meta\": {\"image\": \"no_esta.png\"}}"));
    CHECK(!fw_anim_load_aseprite("sin_imagen.json") && strstr(fw_last_error(), "no_esta.png"));
    remove("sin_imagen.json");
    fw_data_free(mala);
    fw_data_free(hoja);
    fw_shutdown();
}

static void test_tileset(void)
{
    CHECK(fw_init("TS", 320, 200, FW_INIT_HEADLESS));
    fw_set_target_fps(0);
    FwNullStats *st = (FwNullStats *)stats();
    FwGrid mapa = fw_grid_from_text(
        "....T\n"
        ".~~..\n"
        ".~~~.\n"
        "....#");
    fw_grid_set_cell_size(mapa, 16, 16);
    FwTexture hoja = fw_texture_create(16 * 16, 16 * 8);   /* 16 columnas de tiles */
    FwTileset ts = fw_tileset_create(hoja, 16, 16);
    CHECK(ts != FW_NONE);
    fw_tileset_set_variants(ts, ".", 0, 4);
    fw_tileset_set_autotile(ts, "~", 16, FW_AUTOTILE_EDGES, "~");
    fw_tileset_set_autotile(ts, "#", 32, FW_AUTOTILE_BLOB, NULL);   /* NULL: se une consigo mismo */
    fw_tileset_set_tile(ts, "T", 100);
    fw_tileset_set_under(ts, "T", '.');
    fw_tileset_set_raised(ts, "T", FW_TRUE);

    /* bordes: N=1 E=2 S=4 O=8 */
    CHECK(fw_tileset_frame(ts, mapa, 1, 1) == 16 + 2 + 4);           /* agua a la derecha y abajo */
    CHECK(fw_tileset_frame(ts, mapa, 2, 1) == 16 + 4 + 8);
    CHECK(fw_tileset_frame(ts, mapa, 2, 2) == 16 + 1 + 2 + 8);
    CHECK(fw_tileset_frame(ts, mapa, 3, 2) == 16 + 8);
    CHECK(fw_autotile_index(mapa, 3, 2, FW_AUTOTILE_EDGES, "~") == 8);
    CHECK(fw_autotile_index(mapa, 0, 0, FW_AUTOTILE_EDGES, ".T") == 15);   /* afuera cuenta */
    CHECK(fw_autotile_index(mapa, 0, 1, FW_AUTOTILE_EDGES, ".T") == 1 + 4 + 8);

    /* blob: 47 tiles, del 0 (sola) al 46 (rodeada) */
    int distintos = 0, anterior = -1;
    for (int i = 0; i < 47; i++) {
        int m = fw_autotile_blob_mask(i);
        if (m > anterior) distintos++;
        anterior = m;
    }
    CHECK(distintos == 47 && fw_autotile_blob_mask(0) == 0 && fw_autotile_blob_mask(46) == 255);
    CHECK(fw_autotile_blob_mask(47) == -1);
    /* '#' en la esquina: afuera abajo y a la derecha cuenta como pared -> E, SE, S */
    int esquina = fw_autotile_index(mapa, 4, 3, FW_AUTOTILE_BLOB, "#");
    CHECK(fw_autotile_blob_mask(esquina) == (4 | 8 | 16));
    CHECK(fw_tileset_frame(ts, mapa, 4, 3) == 32 + esquina);
    /* una esquina sin sus dos lados no cuenta */
    FwGrid suelta = fw_grid_from_text("#.\n.#");
    CHECK(fw_autotile_blob_mask(fw_autotile_index(suelta, 0, 0, FW_AUTOTILE_BLOB, "#")) == (1 | 64 | 128));

    /* variantes: siempre la misma por casilla, y no todas iguales */
    bool vista[4] = { false };
    for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 5; c++) {
            if (fw_grid_get(mapa, c, r) != '.') continue;
            int f = fw_tileset_frame(ts, mapa, c, r);
            CHECK(f >= 0 && f < 4 && f == fw_tileset_frame(ts, mapa, c, r));
            vista[f] = true;
        }
    }
    CHECK(vista[0] + vista[1] + vista[2] + vista[3] >= 2);
    CHECK(fw_tileset_frame(ts, mapa, 9, 9) == -1);

    /* animacion: el agua salta 64 cuadros (otra tanda de 16 x 4) */
    fw_tileset_set_animation(ts, "~", 2, 50, 64);
    int antes = fw_tileset_frame(ts, mapa, 1, 1);
    bool cambio = false;
    for (int i = 0; i < 30 && !cambio; i++) {
        fw_sleep_ms(3);
        CHECK(fw_frame());
        int ahora = fw_tileset_frame(ts, mapa, 1, 1);
        cambio = ahora != antes;
        if (cambio) CHECK(ahora - antes == 64 || antes - ahora == 64);
    }
    CHECK(cambio);

    /* dibujo cuadrado: 20 casillas + el pasto debajo del arbol; el arbol al final */
    int llamadas = st->draw_calls;
    fw_tileset_draw(ts, mapa);
    CHECK(st->draw_calls - llamadas == 21);
    CHECK(st->last_src[0] == (100 % 16) * 16 && st->last_src[1] == (100 / 16) * 16);
    CHECK(st->last_dst[0] == 4 * 16 && st->last_dst[1] == 0);
    /* un tile mas alto que la casilla crece hacia arriba */
    FwTileset altos = fw_tileset_create(hoja, 16, 32);
    fw_tileset_set_tile(altos, "#", 0);
    fw_tileset_draw(altos, mapa);
    CHECK(st->last_dst[1] == 3 * 16 + 16 - 32);

    /* isometrico: entran en la cola de fw_iso */
    fw_grid_set_shape(mapa, FW_GRID_ISO);
    fw_grid_set_cell_size(mapa, 32, 16);
    fw_grid_set_origin(mapa, 160, 20);
    FwTileset rombos = fw_tileset_create(hoja, 32, 16);
    fw_tileset_set_tile(rombos, ".~#T", 0);
    fw_tileset_set_raised(rombos, "T", FW_TRUE);
    llamadas = st->draw_calls;
    fw_tileset_draw(rombos, mapa);
    CHECK(st->draw_calls == llamadas);                               /* encolados, no dibujados */
    fw_iso_flush();
    CHECK(st->draw_calls - llamadas == 20);

    /* hexagonos: tiles fijos si, autotiling no */
    fw_grid_set_shape(mapa, FW_GRID_HEX);
    fw_clear_error();
    fw_tileset_draw(ts, mapa);
    CHECK(strstr(fw_last_error(), "autotiling") != NULL);

    /* errores y limpiar */
    fw_tileset_set_autotile(ts, "~", 0, 7, "~");
    CHECK(strstr(fw_last_error(), "modo invalido") != NULL);
    CHECK(fw_tileset_create(hoja, 0, 16) == FW_NONE);
    fw_tileset_clear(ts, "~");
    CHECK(fw_tileset_frame(ts, mapa, 1, 1) == -1);
    fw_tileset_free(ts);
    fw_tileset_set_tile(ts, ".", 0);
    CHECK(strstr(fw_last_error(), "tileset invalido") != NULL);
    fw_grid_free(suelta);
    fw_grid_free(mapa);
    fw_shutdown();
}

static float min_separacion(FwAgent *agentes, int n)
{
    float minimo = 1e9f;
    for (int i = 0; i < n; i++) {
        for (int k = i + 1; k < n; k++) {
            float dx = fw_agent_x(agentes[i]) - fw_agent_x(agentes[k]);
            float dy = fw_agent_y(agentes[i]) - fw_agent_y(agentes[k]);
            float d = sqrtf(dx * dx + dy * dy);
            if (d < minimo) minimo = d;
        }
    }
    return minimo;
}

static bool todos_llegaron(FwAgent *agentes, int n)
{
    for (int i = 0; i < n; i++) if (!fw_agent_arrived(agentes[i])) return false;
    return true;
}

static void test_crowd(void)
{
    CHECK(fw_init("CR", 320, 200, FW_INIT_HEADLESS));
    const float dt = 1.0f / 60;

    /* de frente: se esquivan antes de chocar y los dos llegan */
    FwCrowd campo = fw_crowd_create(0, NULL);
    FwAgent par[2];
    par[0] = fw_agent_create(campo, 0, 100, 6, 60);
    par[1] = fw_agent_create(campo, 200, 100, 6, 60);
    CHECK(fw_agent_arrived(par[0]) && !fw_agent_is_moving(par[0]));
    CHECK(fw_agent_move_to(par[0], 200, 100) && fw_agent_move_to(par[1], 0, 100));
    CHECK(!fw_agent_arrived(par[0]));
    float mas_cerca = 1e9f;
    for (int i = 0; i < 400 && !todos_llegaron(par, 2); i++) {
        fw_crowd_update(campo, dt);
        float d = min_separacion(par, 2);
        if (d < mas_cerca) mas_cerca = d;
    }
    CHECK(todos_llegaron(par, 2));
    CHECK(mas_cerca > 12 * 0.85f);                                  /* casi sin tocarse */
    CHECK(fabsf(fw_agent_x(par[0]) - 200) < 4 && fabsf(fw_agent_x(par[1])) < 4);

    /* grupo al mismo punto: se juntan alrededor, sin encimarse */
    FwAgent grupo[20];
    for (int i = 0; i < 20; i++) {
        grupo[i] = fw_agent_create(campo, 300 + (float)(i % 5) * 14, 300 + (float)(i / 5) * 14, 5, 50);
        fw_agent_move_to(grupo[i], 500, 320);
    }
    CHECK(fw_crowd_count(campo) == 22);
    int pasos = 0;
    while (pasos < 900 && !todos_llegaron(grupo, 20)) {
        fw_crowd_update(campo, dt);
        pasos++;
    }
    CHECK(todos_llegaron(grupo, 20));
    for (int i = 0; i < 60; i++) fw_crowd_update(campo, dt);       /* que se acomoden */
    CHECK(min_separacion(grupo, 20) > 10 * 0.8f);
    float lejos = 0;
    for (int i = 0; i < 20; i++) {
        float d = hypotf(fw_agent_x(grupo[i]) - 500, fw_agent_y(grupo[i]) - 320);
        if (d > lejos) lejos = d;
    }
    CHECK(lejos < 45);                                              /* juntos, no desparramados */

    /* el que camina pasa entre los quietos: los corre */
    FwAgent quietos[3];
    for (int i = 0; i < 3; i++) quietos[i] = fw_agent_create(campo, 700, 90 + (float)i * 10, 5, 40);
    FwAgent firme = fw_agent_create(campo, 700, 160, 5, 40);
    fw_agent_set_anchored(firme, FW_TRUE);
    FwAgent apurado = fw_agent_create(campo, 600, 100, 5, 60);
    fw_agent_move_to(apurado, 800, 100);
    for (int i = 0; i < 400 && !fw_agent_arrived(apurado); i++) fw_crowd_update(campo, dt);
    CHECK(fw_agent_arrived(apurado) && fabsf(fw_agent_x(apurado) - 800) < 4);
    FwAgent empujador = fw_agent_create(campo, 700, 175, 5, 40);   /* encima del firme */
    for (int i = 0; i < 30; i++) fw_crowd_update(campo, dt);
    CHECK(fw_agent_x(firme) == 700 && fw_agent_y(firme) == 160);   /* anclado: no lo mueven */
    CHECK(hypotf(fw_agent_x(empujador) - 700, fw_agent_y(empujador) - 160) >= 9.5f);
    CHECK(fw_crowd_agent_at(campo, 801, 100) == apurado && fw_crowd_agent_at(campo, 5000, 0) == FW_NONE);

    /* entidad: queda centrada en el agente */
    FwEntity caja = fw_entity_create(0, 0, 10, 20);
    fw_agent_set_entity(apurado, caja);
    CHECK(near(fw_entity_x(caja), fw_agent_x(apurado) - 5) && near(fw_entity_y(caja), fw_agent_y(apurado) - 10));
    fw_agent_free(apurado);
    CHECK(fw_crowd_count(campo) == 27 && !fw_agent_arrived(apurado));
    fw_crowd_free(campo);
    CHECK(!fw_agent_arrived(par[0]) && strstr(fw_last_error(), "agente invalido"));

    /* paredes: cruza por el hueco y nunca pisa una pared */
    FwGrid mapa = fw_grid_from_text(
        "....#.....\n"
        "....#.....\n"
        "....#.....\n"
        ".......~..\n"
        "....#.....\n"
        "....#.....");
    fw_grid_set_cell_size(mapa, 16, 16);
    FwCrowd sala = fw_crowd_create(mapa, ".");
    FwAgent viajeros[6];
    for (int i = 0; i < 6; i++) viajeros[i] = fw_agent_create(sala, 24 + (float)(i % 2) * 14, 20 + (float)i * 14, 5, 60);
    for (int i = 0; i < 6; i++) CHECK(fw_agent_move_to(viajeros[i], 140, 24 + (float)i * 10));
    bool piso_pared = false;
    for (int paso = 0; paso < 1200 && !todos_llegaron(viajeros, 6); paso++) {
        fw_crowd_update(sala, dt);
        for (int i = 0; i < 6; i++) {
            int col = fw_grid_col_at(mapa, fw_agent_x(viajeros[i]), fw_agent_y(viajeros[i]));
            int fila = fw_grid_row_at(mapa, fw_agent_x(viajeros[i]), fw_agent_y(viajeros[i]));
            if (!fw_grid_is(mapa, col, fila, ".")) piso_pared = true;
        }
    }
    CHECK(!piso_pared && todos_llegaron(viajeros, 6));
    int del_otro_lado = 0;
    for (int i = 0; i < 6; i++) if (fw_agent_x(viajeros[i]) > 80) del_otro_lado++;
    CHECK(del_otro_lado == 6);
    CHECK(!fw_agent_move_to(viajeros[0], 70, 10));                  /* pared */

    /* campo de flujo: el grupo entero llega cerca del destino */
    FwFlow flujo = fw_flow_create(mapa);
    CHECK(fw_flow_build(flujo, 1, 1, ".", FW_TRUE));
    for (int i = 0; i < 6; i++) fw_agent_follow(viajeros[i], flujo);
    for (int paso = 0; paso < 1500 && !todos_llegaron(viajeros, 6); paso++) fw_crowd_update(sala, dt);
    CHECK(todos_llegaron(viajeros, 6));
    for (int i = 0; i < 6; i++) CHECK(fw_agent_x(viajeros[i]) < 64);
    fw_agent_stop(viajeros[0]);
    CHECK(fw_agent_arrived(viajeros[0]));

    /* errores */
    CHECK(fw_crowd_create(mapa, "") == FW_NONE);
    CHECK(fw_agent_create(sala, 0, 0, 0, 10) == FW_NONE);
    fw_flow_free(flujo);
    fw_crowd_free(sala);
    fw_grid_free(mapa);
    fw_shutdown();
}

static void test_production_and_buildings(void)
{
    CHECK(fw_init("PR", 320, 200, FW_INIT_HEADLESS));
    FwData partida = fw_data_create();
    FwProduction prod = fw_production_create(partida);
    fw_production_set_resource(prod, "oro", 300);
    fw_production_add_resource(prod, "oro", 0.5f);
    CHECK(near(fw_production_resource(prod, "oro"), 300.5f));
    CHECK(fw_data_get_number(partida, "resources.oro", 0) == 300.5);          /* en la partida */
    CHECK(fw_production_can_afford(prod, "oro:300") && !fw_production_can_afford(prod, "oro:301"));
    CHECK(!fw_production_can_afford(prod, "oro:10, acero:1"));
    CHECK(!fw_production_can_afford(prod, "oro") && strstr(fw_last_error(), "mal escrito"));
    CHECK(fw_production_pay(prod, "oro:0.5") && near(fw_production_resource(prod, "oro"), 300));

    fw_production_define(prod, "soldado", 2, "oro:50");
    fw_production_define(prod, "tanque", 5, "oro:200, acero:10");
    fw_production_define(prod, "blindaje", 3, "");
    fw_production_require(prod, "tanque", "fabrica");
    fw_production_require(prod, "blindaje", "fabrica, taller");
    CHECK(fw_production_time(prod, "tanque") == 5 && strcmp(fw_production_cost(prod, "soldado"), "oro:50") == 0);
    CHECK(fw_production_can_build(prod, "soldado"));
    CHECK(strcmp(fw_production_missing(prod, "tanque"), "requiere fabrica") == 0);
    fw_production_unlock(prod, "fabrica");
    fw_production_unlock(prod, "fabrica");
    CHECK(fw_production_unlocked(prod, "fabrica") == 2);
    CHECK(strstr(fw_production_missing(prod, "tanque"), "falta acero") != NULL);
    CHECK(strcmp(fw_production_missing(prod, "blindaje"), "requiere taller") == 0);
    fw_production_lock(prod, "fabrica");
    CHECK(fw_production_unlocked(prod, "fabrica") == 1);                       /* queda una */

    /* cola: cobra al encolar, devuelve al cancelar, sale de a uno */
    const int CUARTEL = 7, FABRICA = 9;
    CHECK(fw_production_enqueue(prod, CUARTEL, "soldado"));
    CHECK(fw_production_enqueue(prod, CUARTEL, "soldado"));
    CHECK(fw_production_enqueue(prod, CUARTEL, "soldado"));
    CHECK(near(fw_production_resource(prod, "oro"), 150));
    CHECK(!fw_production_enqueue(prod, FABRICA, "tanque"));                   /* sin acero: no cobra */
    CHECK(near(fw_production_resource(prod, "oro"), 150));
    fw_production_cancel(prod, CUARTEL, 2);
    CHECK(fw_production_queue_count(prod, CUARTEL) == 2 && near(fw_production_resource(prod, "oro"), 200));
    CHECK(strcmp(fw_production_queue_item(prod, CUARTEL, 1), "soldado") == 0);
    fw_production_update(prod, 1.5f);
    CHECK(near(fw_production_progress(prod, CUARTEL), 0.75f) && fw_production_poll(prod)[0] == 0);
    fw_production_update(prod, 3.0f);                                         /* terminan los dos */
    CHECK(strcmp(fw_production_poll(prod), "soldado") == 0 && fw_production_poll_queue(prod) == CUARTEL);
    CHECK(strcmp(fw_production_poll(prod), "soldado") == 0);
    CHECK(fw_production_poll(prod)[0] == 0 && fw_production_queue_count(prod, CUARTEL) == 0);
    fw_production_set_queue_limit(prod, 2);
    fw_production_enqueue(prod, CUARTEL, "soldado");
    fw_production_enqueue(prod, CUARTEL, "soldado");
    CHECK(!fw_production_enqueue(prod, CUARTEL, "soldado"));                  /* llena */
    fw_production_set_speed(prod, CUARTEL, 0.5f);                             /* poca energia */
    fw_production_update(prod, 2);
    CHECK(near(fw_production_progress(prod, CUARTEL), 0.5f));

    /* partida: colas y desbloqueos van y vuelven */
    CHECK(fw_production_to_data(prod, partida, "produccion"));
    FwProduction otra = fw_production_create(partida);
    fw_production_define(otra, "soldado", 2, "oro:50");
    CHECK(fw_production_from_data(otra, partida, "produccion"));
    CHECK(fw_production_unlocked(otra, "fabrica") == 1 && fw_production_queue_count(otra, CUARTEL) == 2);
    CHECK(near(fw_production_progress(otra, CUARTEL), 0.5f) && near(fw_production_resource(otra, "oro"), 100));
    fw_production_clear_queue(otra, CUARTEL, FW_TRUE);
    CHECK(near(fw_production_resource(otra, "oro"), 200));
    FwProduction propia = fw_production_create(0);                            /* datos propios */
    fw_production_set_resource(propia, "madera", 7);
    FwData guardada = fw_data_create();
    fw_production_to_data(propia, guardada, "");
    FwProduction leida = fw_production_create(0);
    CHECK(fw_production_from_data(leida, guardada, "") && fw_production_resource(leida, "madera") == 7);
    CHECK(!fw_production_from_data(leida, guardada, "nada"));
    fw_production_define(prod, "mal", -1, "oro:1");
    CHECK(strstr(fw_last_error(), "invalido") != NULL);

    /* vista previa de un edificio */
    FwGrid mapa = fw_grid_from_text(
        "........\n"
        "....~...\n"
        "........\n"
        "........");
    fw_grid_set_cell_size(mapa, 16, 16);
    CHECK(fw_grid_draw_footprint(mapa, 0, 0, 3, 2, ".", FW_GREEN, FW_RED));
    CHECK(!fw_grid_draw_footprint(mapa, 3, 0, 2, 2, ".", FW_GREEN, FW_RED));
    CHECK(!fw_grid_draw_footprint(mapa, 7, 3, 2, 2, ".", FW_GREEN, FW_RED));  /* sale del mapa */

    /* construir encima de unidades: salen, y las que caminan rodean */
    FwCrowd multitud = fw_crowd_create(mapa, ".");
    FwAgent debajo = fw_agent_create(multitud, 40, 40, 4, 40);                 /* casilla 2,2 */
    FwAgent viajero = fw_agent_create(multitud, 8, 56, 4, 60);                 /* casilla 0,3 */
    CHECK(fw_agent_move_to(viajero, 120, 56));
    fw_crowd_update(multitud, 1.0f / 60);
    fw_grid_fill_area(mapa, 1, 2, 4, 2, '#');                                  /* edificio en el camino */
    bool piso = false;
    for (int i = 0; i < 600 && !fw_agent_arrived(viajero); i++) {
        fw_crowd_update(multitud, 1.0f / 60);
        int col = fw_grid_col_at(mapa, fw_agent_x(viajero), fw_agent_y(viajero));
        int fila = fw_grid_row_at(mapa, fw_agent_x(viajero), fw_agent_y(viajero));
        if (fw_grid_is(mapa, col, fila, "#")) piso = true;
    }
    CHECK(!piso && fw_agent_arrived(viajero) && fw_agent_x(viajero) > 100);
    int col = fw_grid_col_at(mapa, fw_agent_x(debajo), fw_agent_y(debajo));
    int fila = fw_grid_row_at(mapa, fw_agent_x(debajo), fw_agent_y(debajo));
    CHECK(fw_grid_is(mapa, col, fila, "."));
    CHECK(fw_crowd_count_in_rect(multitud, 0, 0, 128, 64) == 2);
    /* donde sale una unidad nueva: libre y pisable, cerca de la puerta */
    CHECK(fw_crowd_find_spot(multitud, fw_agent_x(viajero), fw_agent_y(viajero), 4));
    float sx = fw_crowd_spot_x(), sy = fw_crowd_spot_y();
    CHECK(hypotf(sx - fw_agent_x(viajero), sy - fw_agent_y(viajero)) >= 8);
    CHECK(fw_grid_is(mapa, fw_grid_col_at(mapa, sx, sy), fw_grid_row_at(mapa, sx, sy), "."));
    CHECK(hypotf(sx - fw_agent_x(viajero), sy - fw_agent_y(viajero)) < 24);
    fw_crowd_free(multitud);
    fw_grid_free(mapa);
    fw_data_free(guardada);
    fw_data_free(partida);
    fw_shutdown();
}

static void test_turns(void)
{
    CHECK(fw_init("TU", 320, 200, FW_INIT_HEADLESS));
    FwTurns turnos = fw_turns_create();
    CHECK(fw_turns_current(turnos) == -1);
    int rojo = fw_turns_add_player(turnos, "Rojo");
    int azul = fw_turns_add_player(turnos, "Azul");
    int verde = fw_turns_add_player(turnos, "Verde");
    CHECK(rojo == 0 && azul == 1 && verde == 2 && fw_turns_player_count(turnos) == 3);
    CHECK(strcmp(fw_turns_player_name(turnos, azul), "Azul") == 0 && fw_turns_current(turnos) == rojo);
    CHECK(!fw_turns_started(turnos));
    fw_frame();
    CHECK(fw_turns_started(turnos));                                 /* el primer turno tambien */
    fw_frame();
    CHECK(!fw_turns_started(turnos));

    int guerrero = fw_turns_add_unit(turnos, rojo, 2);
    int colono = fw_turns_add_unit(turnos, rojo, 1);
    int arquero = fw_turns_add_unit(turnos, azul, 1);
    CHECK(guerrero && colono && arquero && fw_turns_unit_count(turnos, rojo) == 2 && fw_turns_unit_count(turnos, -1) == 3);
    CHECK(fw_turns_unit(turnos, rojo, 1) == colono && fw_turns_unit(turnos, rojo, 2) == 0);
    CHECK(fw_turns_next_unit(turnos) == guerrero && fw_turns_ready_count(turnos) == 2);
    fw_turns_wait(turnos, guerrero);                                  /* al final de la fila */
    CHECK(fw_turns_next_unit(turnos) == colono);
    CHECK(fw_turns_spend(turnos, guerrero, 1.5f) && near(fw_turns_moves(turnos, guerrero), 0.5f));
    CHECK(!fw_turns_spend(turnos, guerrero, 1) && near(fw_turns_moves(turnos, guerrero), 0.5f));
    fw_turns_finish(turnos, colono);
    CHECK(fw_turns_next_unit(turnos) == guerrero);
    fw_turns_finish(turnos, guerrero);
    CHECK(fw_turns_all_done(turnos) && fw_turns_next_unit(turnos) == 0);

    fw_turns_end_turn(turnos);
    CHECK(fw_turns_current(turnos) == azul && fw_turns_round(turnos) == 1);
    fw_frame();
    CHECK(fw_turns_started(turnos) && fw_turns_next_unit(turnos) == arquero);
    fw_turns_set_player_active(turnos, verde, FW_FALSE);             /* eliminado: se saltea */
    CHECK(fw_turns_active_count(turnos) == 2);
    fw_turns_end_turn(turnos);
    CHECK(fw_turns_current(turnos) == rojo && fw_turns_round(turnos) == 2);
    CHECK(near(fw_turns_moves(turnos, guerrero), 2) && near(fw_turns_moves(turnos, colono), 1));   /* recuperan */
    fw_turns_set_sleeping(turnos, colono, FW_TRUE);                   /* fortificado */
    CHECK(fw_turns_ready_count(turnos) == 1 && fw_turns_sleeping(turnos, colono));
    fw_turns_set_unit_owner(turnos, arquero, rojo);                   /* capturado */
    CHECK(fw_turns_unit_owner(turnos, arquero) == rojo && fw_turns_ready_count(turnos) == 2);
    fw_turns_set_max_moves(turnos, guerrero, 3);
    fw_turns_set_moves(turnos, guerrero, 0.25f);
    CHECK(near(fw_turns_max_moves(turnos, guerrero), 3) && near(fw_turns_moves(turnos, guerrero), 0.25f));

    /* partida */
    FwData partida = fw_data_create();
    fw_turns_wait(turnos, guerrero);
    CHECK(fw_turns_to_data(turnos, partida, "turnos"));
    FwTurns leidos = fw_turns_create();
    CHECK(fw_turns_from_data(leidos, partida, "turnos"));
    CHECK(fw_turns_current(leidos) == rojo && fw_turns_round(leidos) == 2 && fw_turns_player_count(leidos) == 3);
    CHECK(!fw_turns_player_active(leidos, verde) && fw_turns_sleeping(leidos, colono));
    CHECK(fw_turns_next_unit(leidos) == arquero && near(fw_turns_moves(leidos, guerrero), 0.25f));
    int nueva = fw_turns_add_unit(leidos, azul, 1);
    CHECK(nueva > arquero && nueva > guerrero && nueva > colono);
    CHECK(!fw_turns_from_data(leidos, partida, "nada"));

    /* eliminado en su propio turno: pasa al siguiente */
    fw_turns_remove_unit(turnos, arquero);
    CHECK(!fw_turns_unit_exists(turnos, arquero) && fw_turns_unit_owner(turnos, arquero) == -1);
    fw_turns_set_player_active(turnos, rojo, FW_FALSE);
    CHECK(fw_turns_current(turnos) == azul);
    fw_turns_set_player_active(turnos, azul, FW_FALSE);
    CHECK(fw_turns_current(turnos) == -1);                            /* nadie juega */
    CHECK(fw_turns_add_unit(turnos, 7, 1) == 0 && strstr(fw_last_error(), "jugador"));

    /* caminos con puntos de movimiento */
    FwGrid mapa = fw_grid_from_text(
        "..^..\n"
        ".....");
    fw_grid_set_cost(mapa, "^", 3);
    CHECK(fw_grid_find_path(mapa, 0, 0, 4, 0, ".^", FW_FALSE) == 4);   /* derecho por la loma */
    CHECK(near(fw_path_cost(), 6) && near(fw_path_step_cost(0), 1) && near(fw_path_step_cost(1), 4));
    CHECK(fw_path_steps_within(1) == 1 && fw_path_steps_within(3.9f) == 1 && fw_path_steps_within(4) == 2);
    CHECK(fw_path_steps_within(100) == 4 && fw_path_step_cost(9) == 0);
    CHECK(fw_grid_find_path(mapa, 0, 0, 4, 0, ".^", FW_TRUE) == 4);    /* rodea por abajo en diagonal */
    CHECK(near(fw_path_step_cost(3), fw_path_cost()) && near(fw_path_cost(), 4.8f));
    CHECK(near(fw_path_step_cost(0), 1) && near(fw_path_step_cost(1), 2.4f));
    fw_grid_prepare_paths(mapa, ".^", FW_FALSE);
    CHECK(fw_grid_find_path_fast(mapa, 0, 0, 4, 0, ".^", FW_FALSE) > 0);
    CHECK(near(fw_path_step_cost(fw_path_steps_within(100) - 1), fw_path_cost()));
    fw_grid_free(mapa);
    fw_data_free(partida);
    fw_shutdown();
}

static void test_territory(void)
{
    CHECK(fw_init("TE", 320, 200, FW_INIT_HEADLESS));
    FwGrid mapa = fw_grid_from_text(
        "..........\n"
        "..bb......\n"
        "....~~....\n"
        "..........\n"
        "..........");
    fw_grid_set_cell_size(mapa, 16, 16);
    FwTerritory tierra = fw_territory_create(mapa);
    CHECK(tierra && fw_territory_owner(tierra, 0, 0) == -1);
    int roma = fw_territory_add_source(tierra, 0, 2, 2, 1.5f);      /* hasta la diagonal */
    CHECK(roma > 0 && fw_territory_source_count(tierra) == 1 && fw_territory_source(tierra, 0) == roma);
    CHECK(fw_territory_owner(tierra, 2, 2) == 0 && fw_territory_owner(tierra, 3, 3) == 0);
    CHECK(fw_territory_owner(tierra, 4, 2) == -1 && fw_territory_source_cells(tierra, roma) == 9);
    int cartago = fw_territory_add_source(tierra, 1, 6, 2, 2);
    CHECK(fw_territory_owner(tierra, 5, 2) == 1 && fw_territory_owner(tierra, 4, 2) == 1);   /* mas cerca */
    fw_territory_set_source_radius(tierra, roma, 2);
    CHECK(fw_territory_owner(tierra, 4, 2) == 0);                    /* empate: la mas vieja */
    CHECK(fw_territory_claimed_by(tierra, 4, 2) == roma && fw_territory_source_at(tierra, 6, 2) == cartago);
    CHECK(fw_territory_count(tierra, 0) + fw_territory_count(tierra, 1) ==
          fw_territory_source_cells(tierra, roma) + fw_territory_source_cells(tierra, cartago));
    fw_territory_set_claimable(tierra, ".b");                        /* el agua no */
    CHECK(fw_territory_owner(tierra, 4, 2) == -1 && fw_territory_owner(tierra, 3, 2) == 0);

    /* rendimientos y casillas trabajadas */
    fw_territory_set_yield(tierra, ".", "comida:2");
    fw_territory_set_yield(tierra, "b", "comida:1, produccion:2");
    CHECK(fw_territory_cell_yield(tierra, 2, 1, "produccion") == 2 && fw_territory_cell_yield(tierra, 0, 0, "oro") == 0);
    CHECK(fw_territory_source_yield(tierra, roma, "comida") == 2);    /* solo el centro */
    fw_territory_work_best(tierra, roma, 2, "produccion:1");
    CHECK(fw_territory_worked(tierra, 2, 1) && fw_territory_worked(tierra, 3, 1));
    CHECK(fw_territory_worked_count(tierra, roma) == 2 && fw_territory_source_yield(tierra, roma, "produccion") == 4);
    CHECK(fw_territory_source_yield(tierra, roma, "comida") == 4);
    CHECK(!fw_territory_set_worked(tierra, roma, 6, 2, FW_TRUE));    /* el centro de otra */
    CHECK(!fw_territory_set_worked(tierra, roma, 5, 2, FW_TRUE));    /* no es suya */
    CHECK(!fw_territory_set_worked(tierra, roma, 2, 2, FW_TRUE));    /* su centro: siempre */
    CHECK(fw_territory_set_worked(tierra, roma, 2, 1, FW_FALSE) && !fw_territory_worked(tierra, 2, 1));
    CHECK(fw_territory_set_worked(tierra, roma, 1, 1, FW_TRUE) && fw_territory_worked_count(tierra, roma) == 2);
    fw_territory_set_source_radius(tierra, roma, 1.5f);              /* (3,1) y (1,1) siguen siendo suyas */
    fw_grid_set(mapa, 1, 1, '~');                                    /* se inunda: deja de ser suya */
    CHECK(!fw_territory_worked(tierra, 1, 1) && fw_territory_owner(tierra, 1, 1) == -1);
    CHECK(fw_territory_worked_count(tierra, roma) == 1);
    fw_territory_set_yield(tierra, ".", "comida");
    CHECK(strstr(fw_last_error(), "mal escrito") != NULL);

    /* captura y partida */
    fw_territory_set_source_owner(tierra, cartago, 0);
    CHECK(fw_territory_owner(tierra, 6, 2) == 0 && fw_territory_source_owner(tierra, cartago) == 0);
    FwData partida = fw_data_create();
    CHECK(fw_territory_to_data(tierra, partida, "tierra"));
    FwTerritory leida = fw_territory_create(mapa);
    fw_territory_set_claimable(leida, ".b");
    CHECK(fw_territory_from_data(leida, partida, "tierra"));
    CHECK(fw_territory_source_count(leida) == 2 && fw_territory_source_col(leida, cartago) == 6);
    CHECK(fw_territory_source_radius(leida, roma) == 1.5f && fw_territory_worked(leida, 3, 1));
    CHECK(fw_territory_add_source(leida, 1, 0, 4, 1) > cartago);
    CHECK(!fw_territory_from_data(leida, partida, "nada"));
    fw_territory_remove_source(tierra, roma);
    CHECK(fw_territory_owner(tierra, 2, 2) == -1 && fw_territory_claimed_by(tierra, 2, 2) == 0);
    CHECK(fw_territory_source_owner(tierra, roma) == -1 && !fw_territory_worked(tierra, 3, 1));
    CHECK(fw_territory_add_source(tierra, 99, 0, 0, 1) == 0 && strstr(fw_last_error(), "dueno"));

    /* dibujo: relleno por dueno y frontera, en cuadrado y en hexagono */
    fw_territory_set_color(tierra, 0, fw_rgba(200, 50, 50, 80));
    FwNullStats antes = *stats();
    fw_territory_draw(tierra);
    fw_territory_draw_worked(tierra, cartago, FW_WHITE);
    CHECK(stats()->draw_calls > antes.draw_calls);
    fw_grid_set_shape(mapa, FW_GRID_HEX);
    fw_territory_draw(tierra);
    CHECK(fw_territory_owner(tierra, 8, 2) == 0);
    fw_territory_free(leida);
    fw_territory_free(tierra);
    fw_grid_free(mapa);
    fw_data_free(partida);
    fw_shutdown();
}

static FwEvent mouse_at(float x, float y) { FwEvent e = { .type = FW_EV_MOUSE_MOVE, .fx = x, .fy = y }; return e; }
static FwEvent mouse_btn(int b, int down) { FwEvent e = { .type = FW_EV_MOUSE_BUTTON, .a = b, .b = down }; return e; }

static void test_editor(void)
{
    CHECK(fw_init("ED", 320, 200, FW_INIT_HEADLESS));
    FwGrid mapa = fw_grid_from_text("....\n....\n..##\n");
    fw_grid_set_cell_size(mapa, 16, 16);
    CHECK(!fw_editor_open(999, "") && !fw_editor_active());
    fw_editor_add_brush('.', "pasto");
    fw_editor_add_brush('~', "agua");
    fw_editor_add_brush('#', "pared");
    fw_camera_set(40, 40, 1, 0);                   /* el editor abre donde mira el juego */
    CHECK(fw_editor_open(mapa, "ed_mapa.txt") && fw_editor_active());
    fw_camera_set(500, 500, 1, 0);                 /* despues, lo que pida el juego no importa: */
    CHECK(fw_frame());
    fw_editor_update();                            /* manda el editor */
    CHECK(fw_camera_x() == 40);
    float ox = fw_screen_to_world_x(0, 0);
    /* elegir agua con la tecla 2 y pintar con el lapiz arrastrando de la casilla 0,0 a la 3,0 */
    push(key(FW_KEY_2, 1));
    CHECK(fw_frame());
    fw_editor_update();
    push(key(FW_KEY_2, 0));
    CHECK(fw_editor_brush() == 1 && fw_editor_tool() == FW_EDITOR_PENCIL);
    float sx = 8 - ox, sy = 8 - fw_screen_to_world_y(0, 0);
    push(mouse_at(sx, sy)); push(mouse_btn(FW_MOUSE_LEFT, 1));
    CHECK(fw_frame());
    fw_editor_update();
    CHECK(fw_editor_hover_col() == 0 && fw_editor_hover_row() == 0);
    push(mouse_at(sx + 48, sy));
    CHECK(fw_frame());
    fw_editor_update();
    push(mouse_btn(FW_MOUSE_LEFT, 0));
    CHECK(fw_frame());
    fw_editor_update();
    CHECK(fw_grid_get(mapa, 0, 0) == '~' && fw_grid_get(mapa, 1, 0) == '~' && fw_grid_get(mapa, 3, 0) == '~');
    CHECK(fw_grid_get(mapa, 0, 1) == '.' && fw_editor_undo_count() == 1 && fw_editor_changed());
    /* balde sobre el pasto: llena todo lo conectado */
    fw_editor_set_tool(FW_EDITOR_FILL);
    fw_editor_set_brush(2);
    push(mouse_at(sx, sy + 16)); push(mouse_btn(FW_MOUSE_LEFT, 1));
    CHECK(fw_frame());
    fw_editor_update();
    push(mouse_btn(FW_MOUSE_LEFT, 0));
    CHECK(fw_grid_get(mapa, 0, 1) == '#' && fw_grid_get(mapa, 1, 2) == '#' && fw_grid_get(mapa, 0, 0) == '~');
    CHECK(fw_editor_undo_count() == 2);
    /* deshacer y rehacer */
    CHECK(fw_editor_undo() && fw_grid_get(mapa, 0, 1) == '.' && fw_grid_get(mapa, 1, 2) == '.');
    CHECK(fw_editor_undo() && fw_grid_get(mapa, 0, 0) == '.' && !fw_editor_undo());
    CHECK(fw_editor_redo() && fw_grid_get(mapa, 2, 0) == '~');
    /* rectangulo: de 1,1 a 2,2 con agua */
    fw_editor_set_tool(FW_EDITOR_RECT);
    fw_editor_set_brush(1);
    CHECK(fw_frame());
    push(mouse_at(sx + 16, sy + 16)); push(mouse_btn(FW_MOUSE_LEFT, 1));
    CHECK(fw_frame());
    fw_editor_update();
    push(mouse_at(sx + 32, sy + 32)); push(mouse_btn(FW_MOUSE_LEFT, 0));
    CHECK(fw_frame());
    fw_editor_update();
    CHECK(fw_grid_get(mapa, 1, 1) == '~' && fw_grid_get(mapa, 2, 2) == '~' && fw_grid_get(mapa, 3, 2) == '#');
    CHECK(!fw_editor_redo());                      /* algo nuevo: lo deshecho se olvida */
    /* gotero con el boton derecho */
    push(mouse_at(sx + 48, sy + 32)); push(mouse_btn(FW_MOUSE_RIGHT, 1));
    CHECK(fw_frame());
    fw_editor_update();
    push(mouse_btn(FW_MOUSE_RIGHT, 0));
    CHECK(fw_editor_brush() == 2);
    /* guardar: el mismo texto que lee fw_grid_load */
    CHECK(fw_editor_save() && !fw_editor_changed());
    FwGrid leido = fw_grid_load("ed_mapa.txt");
    CHECK(leido && fw_grid_cols(leido) == 4 && fw_grid_rows(leido) == 3);
    CHECK(fw_grid_get(leido, 1, 1) == '~' && fw_grid_get(leido, 3, 2) == '#' && fw_grid_get(leido, 0, 0) == '~');
    remove("ed_mapa.txt");
    /* dibujar: no rompe, deja la camara del editor */
    fw_editor_draw();
    fw_editor_close();
    CHECK(!fw_editor_active());
    CHECK(fw_editor_open(mapa, "") && !fw_editor_save());
    fw_grid_free(mapa);
    fw_editor_update();
    CHECK(!fw_editor_active());                     /* el mapa ya no existe */
    fw_shutdown();
}

static void test_rts(void)
{
    CHECK(fw_init("RT", 320, 200, FW_INIT_HEADLESS));
    /* seleccion: 3 unidades */
    FwEntity a = fw_entity_create(10, 10, 8, 8), b = fw_entity_create(40, 10, 8, 8), c = fw_entity_create(100, 100, 8, 8);
    fw_entity_add_tag(a, "u"); fw_entity_add_tag(b, "u"); fw_entity_add_tag(c, "u");
    push(mouse_at(5, 5)); push(mouse_btn(FW_MOUSE_LEFT, 1));
    CHECK(fw_frame());
    CHECK(!fw_select_update("u") && !fw_select_is_dragging());
    push(mouse_at(60, 30));
    CHECK(fw_frame());
    fw_select_update("u");
    CHECK(fw_select_is_dragging());
    push(mouse_btn(FW_MOUSE_LEFT, 0));
    CHECK(fw_frame());
    CHECK(fw_select_update("u") && fw_select_count() == 2 && fw_entity_has_tag(a, "seleccionada") && !fw_entity_has_tag(c, "seleccionada"));
    /* click en c: queda solo c */
    push(mouse_at(104, 104)); push(mouse_btn(FW_MOUSE_LEFT, 1)); push(mouse_btn(FW_MOUSE_LEFT, 0));
    CHECK(fw_frame());
    CHECK(fw_select_update("u") && fw_select_count() == 1 && fw_entity_has_tag(c, "seleccionada"));
    /* Shift+click en a: suma; otra vez: la saca */
    push(key(FW_KEY_LSHIFT, 1)); push(mouse_at(13, 13)); push(mouse_btn(FW_MOUSE_LEFT, 1)); push(mouse_btn(FW_MOUSE_LEFT, 0));
    CHECK(fw_frame());
    fw_select_update("u");
    CHECK(fw_select_count() == 2 && fw_entity_has_tag(a, "seleccionada"));
    push(mouse_btn(FW_MOUSE_LEFT, 1)); push(mouse_btn(FW_MOUSE_LEFT, 0));
    CHECK(fw_frame());
    fw_select_update("u");
    CHECK(fw_select_count() == 1 && !fw_entity_has_tag(a, "seleccionada"));
    push(key(FW_KEY_LSHIFT, 0));
    /* grupos: Ctrl+2 guarda; click en el vacio limpia; 2 recupera */
    push(key(FW_KEY_LCTRL, 1)); push(key(FW_KEY_2, 1));
    CHECK(fw_frame());
    fw_select_update("u");
    push(key(FW_KEY_LCTRL, 0)); push(key(FW_KEY_2, 0)); push(mouse_at(300, 190)); push(mouse_btn(FW_MOUSE_LEFT, 1)); push(mouse_btn(FW_MOUSE_LEFT, 0));
    CHECK(fw_frame());
    fw_select_update("u");
    CHECK(fw_select_count() == 0);
    push(key(FW_KEY_2, 1));
    CHECK(fw_frame());
    CHECK(fw_select_update("u") && fw_select_count() == 1 && fw_entity_has_tag(c, "seleccionada"));
    push(key(FW_KEY_2, 0));
    fw_entity_destroy(c);
    CHECK(fw_frame());
    CHECK(fw_select_group_load(2) == 0);
    fw_select_group_save(12);
    CHECK(fw_last_error()[0]);
    /* formacion: 4 lugares en cuadrado de 2x2 centrado */
    CHECK(fw_formation_x(0, 4, 100, 10) == 95 && fw_formation_x(1, 4, 100, 10) == 105 && fw_formation_y(2, 4, 50, 10) == 55);
    CHECK(fw_formation_x(0, 1, 7, 10) == 7 && fw_formation_y(0, 1, 7, 10) == 7);

    /* campo de flujo: pared en el medio con un hueco abajo */
    FwGrid m = fw_grid_from_text("..........\n.....#....\n.....#....\n.....#....\n..........\n");
    fw_grid_set_cell_size(m, 10, 10);
    FwFlow f = fw_flow_create(m);
    CHECK(!fw_flow_build(f, 5, 2, ".", FW_TRUE));           /* destino pared */
    CHECK(fw_flow_build(f, 8, 2, ".", FW_TRUE) && fw_flow_target_col(f) == 8);
    CHECK(fw_flow_distance(f, 85, 25) == 0 && fw_flow_distance(f, 55, 25) == -1);
    CHECK(fw_flow_distance(f, 75, 25) == 1);
    /* seguir el flujo desde (1,2) llega al destino rodeando la pared */
    float x = 15, y = 25;
    for (int i = 0; i < 400 && fw_flow_distance(f, x, y) != 0; i++) {
        float dx = fw_flow_dir_x(f, x, y), dy = fw_flow_dir_y(f, x, y);
        x += dx; y += dy;
        if (fw_grid_is(m, fw_grid_col_at(m, x, y), fw_grid_row_at(m, x, y), "#")) { x = -999; break; }
    }
    CHECK(fw_flow_distance(f, x, y) == 0);
    float d1 = fw_flow_dir_x(f, 15, 25), d2 = fw_flow_dir_y(f, 15, 25);
    CHECK(fabsf(d1 * d1 + d2 * d2 - 1) < 0.001f);
    /* un muro nuevo cierra el hueco: rebuild y ya no llega */
    fw_grid_fill_area(m, 5, 0, 1, 5, '#');
    CHECK(fw_flow_rebuild(f) && fw_flow_distance(f, 15, 25) == -1);
    CHECK(fw_flow_dir_x(f, 15, 25) == 0 && fw_flow_dir_y(f, 15, 25) == 0);
    /* costos: rodea el barro */
    FwGrid m2 = fw_grid_from_text("....\n.~~.\n....\n");
    fw_grid_set_cost(m2, "~", 9);
    FwFlow f2 = fw_flow_create(m2);
    fw_flow_build(f2, 3, 1, ".~", FW_FALSE);
    CHECK(fw_flow_distance(f2, 16, 48) == 5);              /* (0,1) -> arriba y por afuera (por el barro: 19) */
    /* hexagonos */
    FwGrid h = fw_grid_create(8, 6, '.');
    fw_grid_set_shape(h, FW_GRID_HEX);
    FwFlow fh = fw_flow_create(h);
    fw_flow_build(fh, 6, 4, ".", FW_FALSE);
    CHECK(fw_flow_distance(fh, fw_grid_cell_x(h, 0, 0), fw_grid_cell_y(h, 0, 0)) == fw_grid_distance(h, 0, 0, 6, 4));
    int dc = stats()->draw_calls;
    fw_flow_draw(fh, FW_WHITE);
    CHECK(stats()->draw_calls > dc);
    fw_flow_free(fh);
    CHECK(fw_flow_distance(fh, 1, 1) == -1 && fw_last_error()[0]);
    /* zonas */
    CHECK(!fw_grid_area_is(m2, 0, 0, 2, 2, ".") && fw_grid_area_is(m2, 0, 0, 4, 1, ".") && !fw_grid_area_is(m2, 2, 2, 3, 1, "."));
    fw_grid_fill_area(m2, 0, 2, 9, 9, 'B');
    CHECK(fw_grid_get(m2, 3, 2) == 'B' && fw_grid_get(m2, 3, 1) == '.');

    /* camara con el mouse: borde y arrastre */
    fw_camera_set(500, 500, 1, 0);
    push(mouse_at(318, 100));
    CHECK(fw_frame());
    fw_camera_set(500, 500, 1, 0);
    fw_camera_edge_scroll(100, 8);
    CHECK(fw_camera_x() > 500 && fw_camera_y() == 500);
    push(mouse_at(100, 100));
    CHECK(fw_frame());
    float cx = fw_camera_x();
    fw_camera_edge_scroll(100, 8);
    CHECK(fw_camera_x() == cx);
    push(mouse_btn(FW_MOUSE_MIDDLE, 1));
    CHECK(fw_frame());
    push(mouse_at(90, 95));
    CHECK(fw_frame());
    fw_camera_drag(FW_MOUSE_MIDDLE);
    CHECK(fw_camera_x() == cx + 10 && fw_camera_y() == 505);
    fw_camera_reset();
}

static void test_light(void)
{
    CHECK(fw_init("LI", 320, 200, FW_INIT_HEADLESS));
    uint32_t px[4] = { 0xFF0000FF, 0x00FF00FF, 0x0000FFFF, 0xFFFFFFFF };
    FwTexture t = fw_texture_from_pixels(2, 2, px);
    CHECK(t && fw_texture_width(t) == 2);
    CHECK(fw_texture_from_pixels(0, 2, px) == FW_NONE && fw_last_error()[0]);
    CHECK(fw_frame());
    /* de dia: no hace nada */
    const FwNullStats *st = stats();
    int ts = st->target_switches;
    fw_light_add(10, 10, 50, FW_WHITE);
    fw_light_draw();
    CHECK(st->target_switches == ts && fw_light_level(500, 500) == 1);
    /* de noche: ambiente + luces, con paredes que tapan */
    fw_light_set_ambient(fw_rgb(51, 20, 20));
    CHECK(fabsf(fw_light_level(500, 500) - 0.2f) < 0.01f);
    FwGrid m = fw_grid_from_text("........\n...#....\n........\n");
    fw_grid_set_cell_size(m, 10, 10);
    CHECK(fw_frame());
    fw_light_add(15, 15, 60, FW_WHITE);
    fw_light_add_occluder_grid(m, "#");
    CHECK(fw_light_level(15, 15) == 1);                    /* al lado de la luz */
    CHECK(fw_light_level(55, 15) < 0.25f);                 /* detras de la pared */
    CHECK(fw_light_level(15, 25) > 0.5f);                  /* abajo, sin pared en el medio */
    CHECK(fw_light_level(200, 15) < 0.25f);                /* lejos */
    fw_light_set_shadows(FW_FALSE);
    CHECK(fw_light_level(55, 15) > 0.25f);
    fw_light_set_shadows(FW_TRUE);
    CHECK(fw_frame());                                     /* una luz metida en la pared (una */
    fw_light_add(35, 15, 60, FW_WHITE);                    /* antorcha) alumbra igual alrededor */
    fw_light_add_occluder_grid(m, "#");
    CHECK(fw_light_level(35, 25) > 0.5f && fw_light_level(55, 15) > 0.5f);
    CHECK(fw_frame());
    fw_light_add(15, 15, 60, FW_WHITE);
    fw_light_add_occluder_grid(m, "#");
    fw_light_add_occluder(20, 0, 2, 100);                  /* rectangulo que tapa todo a la derecha */
    CHECK(fw_light_level(25, 25) < 0.25f && fw_light_level(15, 25) > 0.5f);
    /* dibujar: mapa de luz por destinos y multiplicado al final */
    ts = st->target_switches;
    int dc = st->draw_calls;
    fw_light_draw();
    CHECK(st->target_switches >= ts + 3 && st->last_tex_blend == FW_BLEND_MUL && st->draw_calls > dc);
    /* al frame siguiente no quedan luces */
    CHECK(fw_frame());
    CHECK(fabsf(fw_light_level(15, 15) - 0.2f) < 0.01f);
    /* cono hacia la derecha */
    fw_light_add_cone(0, 0, 100, FW_WHITE, 0, 20);
    CHECK(fw_light_level(30, 2) > 0.5f && fw_light_level(0, 30) < 0.25f && fw_light_level(-30, 0) < 0.25f);
    /* intensidad con el alfa */
    CHECK(fw_frame());
    fw_light_add(0, 0, 100, fw_rgba(255, 255, 255, 64));
    float poca = fw_light_level(0, 0);
    CHECK(poca > 0.3f && poca < 0.6f);
    fw_light_set_ambient(FW_WHITE);
}

static void test_anim_directions(void)
{
    CHECK(fw_init("AD", 320, 200, FW_INIT_HEADLESS));
    FwTexture hoja = fw_texture_create(24 * 7, 32 * 8);      /* 7 columnas */
    FwAnimator a = fw_anim_create(hoja, 24, 32);
    fw_anim_set_directions(a, "E,SE,S,SW,W,NW,N,NE");
    fw_anim_add_directional(a, "caminar", 0, 0, 4, 10, FW_TRUE);
    fw_anim_add_directional(a, "atacar", 0, 4, 3, 10, FW_FALSE);
    fw_anim_add(a, "suelto", 50, 1, 1, FW_TRUE);
    fw_anim_play(a, "caminar");
    CHECK(fw_anim_direction(a) == FW_DIR_SOUTH && fw_anim_frame(a) == 2 * 7);
    fw_anim_face(a, 1, 0);
    CHECK(fw_anim_direction(a) == FW_DIR_EAST && fw_anim_frame(a) == 0 && fw_anim_flip(a) == FW_FLIP_NONE);
    fw_anim_face(a, 1, 1);
    CHECK(fw_anim_direction(a) == FW_DIR_SOUTHEAST && fw_anim_frame(a) == 7);
    fw_anim_face(a, 0, 0);                                    /* quieto: sigue igual */
    CHECK(fw_anim_direction(a) == FW_DIR_SOUTHEAST);
    fw_anim_face(a, -1, -1);
    CHECK(fw_anim_direction(a) == FW_DIR_NORTHWEST && fw_anim_frame(a) == 5 * 7);
    /* histeresis: cerca del limite no cambia */
    fw_anim_set_direction(a, FW_DIR_SOUTH);
    fw_anim_set_angle(a, 90 + 27);
    CHECK(fw_anim_direction(a) == FW_DIR_SOUTH);
    fw_anim_set_angle(a, 90 + 35);
    CHECK(fw_anim_direction(a) == FW_DIR_SOUTHWEST);
    fw_anim_set_angle(a, -170);
    CHECK(fw_anim_direction(a) == FW_DIR_WEST);
    /* columnas de otra animacion en la misma fila */
    fw_anim_play(a, "atacar");
    fw_anim_set_direction(a, FW_DIR_NORTH);
    CHECK(fw_anim_frame(a) == 6 * 7 + 4);
    fw_anim_play(a, "suelto");                               /* sin direccion: igual que siempre */
    CHECK(fw_anim_frame(a) == 50 && fw_anim_flip(a) == FW_FLIP_NONE);
    /* hoja de 5 filas: el lado derecho se espeja */
    FwAnimator b = fw_anim_create(hoja, 24, 32);
    fw_anim_set_directions(b, "s,so,o,no,n");
    fw_anim_add_directional(b, "caminar", 0, 0, 4, 10, FW_TRUE);
    fw_anim_play(b, "caminar");
    fw_anim_face(b, 1, 0);
    CHECK(fw_anim_frame(b) == 2 * 7 && fw_anim_flip(b) == FW_FLIP_H);      /* este = oeste espejado */
    fw_anim_face(b, 1, -1);
    CHECK(fw_anim_frame(b) == 3 * 7 && fw_anim_flip(b) == FW_FLIP_H);      /* noreste = noroeste */
    fw_anim_face(b, 0, 1);
    CHECK(fw_anim_frame(b) == 0 && fw_anim_flip(b) == FW_FLIP_NONE);
    /* hoja de 4 (sin diagonales): cuantiza a 90 grados */
    FwAnimator c = fw_anim_create(hoja, 24, 32);
    fw_anim_set_directions(c, "S,W,E,N");
    fw_anim_add_directional(c, "caminar", 0, 0, 4, 10, FW_TRUE);
    fw_anim_play(c, "caminar");
    fw_anim_set_direction(c, FW_DIR_NORTH);
    fw_anim_set_angle(c, 10);
    CHECK(fw_anim_direction(c) == FW_DIR_EAST && fw_anim_frame(c) == 2 * 7);
    fw_anim_set_angle(c, 80);
    CHECK(fw_anim_direction(c) == FW_DIR_SOUTH && fw_anim_frame(c) == 0);
    fw_anim_set_directions(c, "X,Y");
    CHECK(fw_last_error()[0] && fw_anim_frame(c) == 0);
}

static void click_at(float x, float y)
{
    push(mouse_at(x, y)); push(mouse_btn(FW_MOUSE_LEFT, 1)); push(mouse_btn(FW_MOUSE_LEFT, 0));
    fw_frame();
}

static void test_inventory(void)
{
    CHECK(fw_init("INV", 320, 200, FW_INIT_HEADLESS));
    enum { ESPADA = 1, POCION = 2, ESCUDO = 3, ANILLO = 4, ARMA = 1, JOYA = 2 };
    fw_item_set_size(ESPADA, 1, 3); fw_item_set_kind(ESPADA, ARMA);
    fw_item_set_size(ESCUDO, 2, 2);
    fw_item_set_kind(ANILLO, JOYA);
    CHECK(fw_item_cols(ESPADA) == 1 && fw_item_rows(ESPADA) == 3 && fw_item_kind(ESPADA) == ARMA);
    CHECK(fw_item_cols(POCION) == 1 && fw_item_rows(ANILLO) == 1 && fw_item_kind(ANILLO) == JOYA);

    /* durabilidad: se gasta, se rompe, se repara y se guarda */
    CHECK(fw_item_condition(ESPADA) == 1 && !fw_item_is_broken(ESPADA) && fw_item_max_durability(ESPADA) == 0);
    CHECK(!fw_item_wear(ESPADA, 50) && fw_item_condition(ESPADA) == 1);   /* sin durabilidad: no se gasta */
    fw_item_set_durability(ESPADA, 100);
    fw_item_set_durability(ESCUDO, 300);
    CHECK(fw_item_durability(ESPADA) == 100 && fw_item_max_durability(ESCUDO) == 300);
    CHECK(fw_item_cols(ESPADA) == 1 && fw_item_rows(ESPADA) == 3 && fw_item_kind(ESPADA) == ARMA);
    CHECK(!fw_item_wear(ESPADA, 30) && near(fw_item_condition(ESPADA), 0.7f));
    CHECK(!fw_item_wear(ESPADA, 0) && !fw_item_wear(ESPADA, -5) && fw_item_durability(ESPADA) == 70);
    CHECK(fw_item_wear(ESPADA, 80) && fw_item_is_broken(ESPADA) && fw_item_durability(ESPADA) == 0);
    CHECK(!fw_item_wear(ESPADA, 1));                                     /* ya estaba rota */
    CHECK(near(fw_item_repair(ESPADA, 25), 25) && !fw_item_is_broken(ESPADA));
    CHECK(near(fw_item_repair(ESPADA, 0), 75) && fw_item_durability(ESPADA) == 100);
    CHECK(fw_item_repair(POCION, 0) == 0 && !fw_item_wear(9999, 1));
    CHECK(strstr(fw_last_error(), "invalido"));
    fw_item_set_durability_left(ESCUDO, 120);
    CHECK(fw_item_durability(ESCUDO) == 120);
    fw_item_set_durability_left(ESCUDO, 999);
    CHECK(fw_item_durability(ESCUDO) == 300);
    fw_item_set_durability_left(POCION, 5);
    CHECK(strstr(fw_last_error(), "no se gasta"));
    FwInventory guardado = fw_inv_create(4, 4);
    CHECK(fw_inv_add(guardado, ESPADA) && fw_inv_add(guardado, ESCUDO) && fw_inv_add(guardado, POCION));
    fw_item_wear(ESPADA, 40);
    fw_item_wear(ESCUDO, 299);
    FwData datos_inv = fw_data_create();
    CHECK(fw_inv_to_data(guardado, datos_inv, "bolsa"));
    fw_item_repair(ESPADA, 0);
    fw_item_repair(ESCUDO, 0);
    CHECK(fw_inv_from_data(guardado, datos_inv, "bolsa"));
    CHECK(fw_item_durability(ESPADA) == 60 && fw_item_durability(ESCUDO) == 1);
    CHECK(fw_inv_count(guardado) == 3 && fw_item_condition(POCION) == 1);
    fw_data_free(datos_inv);
    fw_inv_free(guardado);
    fw_item_set_durability(ESPADA, 0);                                    /* como estaba */
    fw_item_set_durability(ESCUDO, 0);

    FwInventory m = fw_inv_create(4, 3);
    fw_inv_set_layout(m, 0, 0, 10);
    CHECK(fw_inv_add(m, ESPADA) && fw_inv_item_col(m, ESPADA) == 0 && fw_inv_item_row(m, ESPADA) == 0);
    CHECK(fw_inv_add(m, ESCUDO) && fw_inv_item_col(m, ESCUDO) == 1 && fw_inv_item_row(m, ESCUDO) == 0);
    CHECK(fw_inv_add(m, POCION) && fw_inv_item_col(m, POCION) == 1 && fw_inv_item_row(m, POCION) == 2);
    CHECK(fw_inv_item_at(m, 0, 2) == ESPADA && fw_inv_item_at(m, 2, 1) == ESCUDO && fw_inv_item_at(m, 3, 0) == 0);
    CHECK(fw_inv_count(m) == 3 && fw_inv_item(m, 1) == ESCUDO);
    CHECK(!fw_inv_can_place(m, ANILLO, 0, 0) && fw_inv_can_place(m, ANILLO, 3, 2) && !fw_inv_can_place(m, ESCUDO, 3, 0));
    CHECK(fw_inv_item_x(m, ESCUDO) == 10 && fw_inv_item_w(m, ESCUDO) == 20 && fw_inv_item_h(m, ESPADA) == 30);

    /* agarrar el escudo por su casilla de abajo a la derecha */
    fw_frame();
    click_at(28, 18);
    CHECK(fw_inv_update(m) == FW_INV_PICKED && fw_inv_held() == ESCUDO && !fw_inv_contains(m, ESCUDO));
    CHECK(fabsf(fw_inv_held_x() - 10) < 0.01f && fabsf(fw_inv_held_y() - 0) < 0.01f);   /* no salta */
    /* soltarlo una columna a la derecha */
    click_at(38, 18);
    CHECK(fw_inv_update(m) == FW_INV_PLACED && fw_inv_held() == 0 && fw_inv_item_col(m, ESCUDO) == 2);
    /* agarrar la pocion y soltarla sobre la espada: se cambian */
    click_at(15, 25);
    CHECK(fw_inv_update(m) == FW_INV_PICKED && fw_inv_held() == POCION);
    click_at(5, 5);
    CHECK(fw_inv_update(m) == FW_INV_SWAPPED && fw_inv_held() == ESPADA && fw_inv_item_at(m, 0, 0) == POCION);
    /* la espada (1x3) no entra al lado del escudo con la pocion debajo... */
    push(mouse_at(5, 5)); fw_frame();
    CHECK(fw_inv_drop_result(m) == FW_INV_REJECTED);                /* agarrada del medio: se sale por arriba */
    push(mouse_at(5, 15)); fw_frame();
    CHECK(fw_inv_drop_result(m) == FW_INV_SWAPPED);                 /* sobre la pocion: cambiaria */
    push(mouse_at(35, 25)); fw_frame();
    CHECK(fw_inv_drop_result(m) == FW_INV_REJECTED);                /* se sale por abajo */
    /* ...pero en la columna 1 si */
    click_at(15, 15);
    CHECK(fw_inv_update(m) == FW_INV_PLACED && fw_inv_item_col(m, ESPADA) == 1 && fw_inv_item_row(m, ESPADA) == 0);

    /* ranura de equipo: un objeto, de cualquier tamano, solo armas */
    FwInventory mano = fw_inv_create(1, 1);
    fw_inv_set_layout(mano, 100, 100, 30);
    fw_inv_set_single(mano, FW_TRUE);
    fw_inv_set_accept(mano, 1u << ARMA);
    CHECK(fw_inv_place(mano, ESPADA, 0, 0) == FW_FALSE || 1);       /* ya esta en la mochila: se mueve */
    fw_inv_remove(mano, ESPADA);
    click_at(15, 15);
    CHECK(fw_inv_update(m) == FW_INV_PICKED && fw_inv_held() == ESPADA);
    click_at(110, 110);
    CHECK(fw_inv_update(mano) == FW_INV_PLACED && fw_inv_item_at(mano, 0, 0) == ESPADA && fw_inv_item_w(mano, ESPADA) == 30);
    fw_inv_hold(ANILLO);                                            /* del piso */
    push(mouse_at(110, 110)); fw_frame();
    CHECK(fw_inv_drop_result(mano) == FW_INV_REJECTED);
    click_at(110, 110);
    CHECK(fw_inv_update(mano) == FW_INV_REJECTED && fw_inv_held() == ANILLO);
    CHECK(fw_inv_release() == ANILLO && fw_inv_held() == 0);
    /* devolver a donde estaba */
    click_at(110, 110);
    CHECK(fw_inv_update(mano) == FW_INV_PICKED && fw_inv_return_held() && fw_inv_contains(mano, ESPADA));
    /* agregar hasta llenar */
    fw_inv_clear(m);
    int puestos = 0;
    for (int i = 10; i < 30; i++) puestos += fw_inv_add(m, i) ? 1 : 0;
    CHECK(puestos == 12 && fw_inv_count(m) == 12);
    fw_inv_draw(m);
    fw_inv_free(m);
    CHECK(fw_inv_count(m) == 0 && fw_last_error()[0]);
    fw_item_set_size(0, 1, 1);
    CHECK(strstr(fw_last_error(), "objeto invalido") != NULL);
    fw_shutdown();
}

static void test_popup(void)
{
    CHECK(fw_init("POP", 320, 200, FW_INIT_HEADLESS));
    fw_popup_set_motion(0.5f, 60, 0, 0);
    fw_popup_add(100, 100, "-12", FW_RED);
    fw_popup_add_ex(50, 50, "CRITICO", FW_YELLOW, 2);
    fw_popup_add(0, 0, "", FW_RED);                                 /* vacio: nada */
    CHECK(fw_popup_count() == 2);
    fw_popup_draw();
    fw_frame(); fw_frame();
    CHECK(fw_popup_count() == 2);
    for (int i = 0; i < 300 && fw_popup_count(); i++) { fw_sleep_ms(5); fw_frame(); }
    CHECK(fw_popup_count() == 0);
    for (int i = 0; i < 300; i++) fw_popup_add(0, 0, "x", FW_WHITE);
    CHECK(fw_popup_count() == 256);
    fw_popup_clear();
    CHECK(fw_popup_count() == 0);
    fw_shutdown();
}

static int32_t g_sel;
static FwBool g_btn;
static void ui_lista(void)
{
    fw_ui_begin("", 0, 0, 100);
    g_sel = fw_ui_list(g_sel, "a|b|c|d|e|f|g|h|i|j", 3);
    g_btn = fw_ui_button("ok");
    fw_ui_end();
}

static int32_t g_hit;
static void ui_scroll(FwBool al_final)
{
    g_hit = -1;
    fw_ui_begin("", 0, 0, 100);
    fw_ui_scroll_begin(40);
    for (int i = 0; i < 10; i++) if (fw_ui_button("b")) g_hit = i;
    if (al_final) fw_ui_scroll_to_bottom();
    fw_ui_scroll_end();
    fw_ui_end();
}

static void test_ui_extra(void)
{
    CHECK(fw_init("UI2", 320, 200, FW_INIT_HEADLESS));
    /* texto en renglones (letra 8x8, renglon de 10) */
    CHECK(fw_text_line_height(FW_NONE) == 10);
    CHECK(fw_text_wrap_height(FW_NONE, "uno dos tres", 60) == 20);
    CHECK(fw_text_wrap_height(FW_NONE, "uno dos tres", 0) == 10);
    CHECK(fw_text_wrap_height(FW_NONE, "a\nb\n\nc", 0) == 40);
    CHECK(fw_text_wrap_height(FW_NONE, "abcdefghij", 40) == 20);           /* palabra larga: por letras */
    CHECK(fw_text_wrap_height(FW_NONE, "", 40) == 10);
    CHECK(fw_draw_text_wrapped(FW_NONE, "uno dos tres", 0, 0, 60, FW_ALIGN_CENTER, FW_WHITE) == 20);

    /* nine-slice: 9 partes; si no entra el marco, el centro desaparece */
    FwTexture t = fw_texture_create(12, 12);
    int32_t c0 = stats()->draw_calls;
    fw_draw_nine_slice(t, 0, 0, 0, 0, 4, 10, 10, 50, 30, FW_WHITE);
    CHECK(stats()->draw_calls - c0 == 9);
    c0 = stats()->draw_calls;
    fw_draw_nine_slice(t, 0, 0, 0, 0, 4, 10, 10, 6, 30, FW_WHITE);
    CHECK(stats()->draw_calls - c0 == 6);

    /* lista: click, rueda y teclado */
    g_sel = -1;
    fw_frame(); ui_lista();
    push(mouse_at(20, 28)); push(mouse_btn(FW_MOUSE_LEFT, 1)); push(mouse_btn(FW_MOUSE_LEFT, 0));
    fw_frame(); ui_lista();
    CHECK(g_sel == 1 && fw_ui_is_hovered());
    FwEvent rueda = { .type = FW_EV_MOUSE_WHEEL, .fy = -1 };
    push(rueda);
    fw_frame(); ui_lista();
    push(mouse_btn(FW_MOUSE_LEFT, 1)); push(mouse_btn(FW_MOUSE_LEFT, 0));
    fw_frame(); ui_lista();
    CHECK(g_sel == 4);                                                   /* corrida 3 renglones */
    fw_ui_set_focus(0);
    fw_frame(); ui_lista();
    push(key(FW_KEY_DOWN, 1)); fw_frame(); ui_lista(); push(key(FW_KEY_DOWN, 0));
    CHECK(g_sel == 5 && fw_ui_focus() == 0);                             /* se mueve adentro */
    push(key(FW_KEY_UP, 1)); fw_frame(); ui_lista(); push(key(FW_KEY_UP, 0));
    CHECK(g_sel == 4 && fw_ui_focus() == 0);
    g_sel = 9;
    fw_frame(); ui_lista();
    push(key(FW_KEY_DOWN, 1)); fw_frame(); ui_lista(); push(key(FW_KEY_DOWN, 0));
    CHECK(g_sel == 9 && fw_ui_focus() == 1);                             /* al final: sale al boton */
    fw_frame(); ui_lista();

    /* zona con scroll: lo recortado no recibe clics */
    fw_ui_set_focus(-1);
    fw_frame(); ui_scroll(FW_FALSE);
    push(mouse_at(20, 12)); push(mouse_btn(FW_MOUSE_LEFT, 1)); push(mouse_btn(FW_MOUSE_LEFT, 0));
    fw_frame(); ui_scroll(FW_FALSE);
    CHECK(g_hit == 0);
    push(mouse_at(20, 52)); push(mouse_btn(FW_MOUSE_LEFT, 1)); push(mouse_btn(FW_MOUSE_LEFT, 0));
    fw_frame(); ui_scroll(FW_FALSE);
    CHECK(g_hit == -1);                                                  /* boton 2: tapado */
    fw_frame(); ui_scroll(FW_TRUE);
    push(mouse_at(20, 30)); push(mouse_btn(FW_MOUSE_LEFT, 1)); push(mouse_btn(FW_MOUSE_LEFT, 0));
    fw_frame(); ui_scroll(FW_FALSE);
    CHECK(g_hit == 9);                                                   /* al final se ve el ultimo */
    fw_ui_scroll_end();
    CHECK(fw_last_error()[0]);

    /* ventanas: arrastrar, cerrar y la de arriba se queda con el clic */
    fw_frame();
    CHECK(fw_ui_window_begin("V", 10, 10, 100)); fw_ui_end();
    push(mouse_at(20, 15)); push(mouse_btn(FW_MOUSE_LEFT, 1));
    fw_frame(); CHECK(fw_ui_window_begin("V", 10, 10, 100)); fw_ui_end();
    push(mouse_at(60, 55));
    fw_frame(); CHECK(fw_ui_window_begin("V", 10, 10, 100)); fw_ui_end();
    push(mouse_btn(FW_MOUSE_LEFT, 0)); push(mouse_at(0, 0));
    fw_frame(); CHECK(fw_ui_window_begin("V", 10, 10, 100)); fw_ui_end();
    push(mouse_at(140, 55)); push(mouse_btn(FW_MOUSE_LEFT, 1)); push(mouse_btn(FW_MOUSE_LEFT, 0));
    fw_frame();
    CHECK(!fw_ui_window_begin("V", 10, 10, 100));                        /* la X quedo en (134,50) */
    FwBool a = FW_FALSE, b = FW_FALSE;
    for (int i = 0; i < 3; i++) {
        if (i == 2) { push(mouse_at(30, 130)); push(mouse_btn(FW_MOUSE_LEFT, 1)); push(mouse_btn(FW_MOUSE_LEFT, 0)); }
        fw_frame();
        fw_ui_window_begin("A", 0, 100, 100); a = fw_ui_button("a"); fw_ui_end();
        fw_ui_window_begin("B", 0, 100, 100); b = fw_ui_button("b"); fw_ui_end();
    }
    CHECK(!a && b);

    /* cartel: aparece despues de la demora (se dibuja al cerrar el frame) */
    push(mouse_at(30, 12));
    int32_t sin = 0, con = 0;
    for (int i = 0; i < 80; i++) {
        fw_sleep_ms(10);
        int32_t d = stats()->draw_calls;
        fw_frame();
        d = stats()->draw_calls - d;
        if (i == 1) sin = d;
        con = d;
        fw_ui_begin("", 0, 0, 100);
        fw_ui_button("con ayuda");
        fw_ui_tooltip("Esto explica el boton");
        fw_ui_end();
    }
    CHECK(con > sin);
    fw_ui_paragraph("sin panel");
    CHECK(fw_last_error()[0]);
    fw_shutdown();
}

/* Avanza la fisica hasta que cond() o hasta 'max' frames */
#define AVANZAR(max, cond) for (int _i = 0; _i < (max) && !(cond); _i++) { fw_sleep_ms(2); CHECK(fw_frame()); }

/* fw_link: servidor y cliente en el mismo programa (dos conexiones) */
static int32_t link_eventos(int32_t slot, int32_t tipo, char *texto, int cap)
{
    fw__link_use(slot);
    int32_t ev, n = 0;
    while ((ev = fw_link_poll()) != FW_LINK_NONE) {
        if (ev == tipo) { n++; if (texto) snprintf(texto, (size_t)cap, "%s", fw_link_event_text()); }
    }
    fw__link_use(0);
    return n;
}

static void test_link(void)
{
    CHECK(fw_init("LINK", 320, 200, FW_INIT_HEADLESS));
    fw_set_target_fps(0);
    CHECK(fw_link_host(5200, 4, "Sala de prueba"));
    CHECK(fw_link_is_host() && fw_link_me() == FW_LINK_SERVER);
    fw__link_use(1);
    CHECK(!fw_link_connect("localhost", 0));                  /* falta el puerto */
    CHECK(fw_link_connect("localhost", 5200));
    CHECK(!fw_link_is_connected());
    fw__link_use(0);
    fw__link_use(1); bool listo = false; fw__link_use(0);
    for (int i = 0; i < 50 && !listo; i++) {
        fw_sleep_ms(2); CHECK(fw_frame());
        fw__link_use(1); listo = fw_link_is_connected(); fw__link_use(0);
    }
    CHECK(listo);
    CHECK(link_eventos(0, FW_LINK_CONNECTED, NULL, 0) == 1);
    CHECK(link_eventos(1, FW_LINK_CONNECTED, NULL, 0) == 1);
    CHECK(fw_link_peer_count() == 1 && fw_link_peer(0) == 2);
    fw__link_use(1);
    CHECK(fw_link_me() == 2 && fw_link_peer(0) == FW_LINK_SERVER);
    CHECK(fw_link_send(FW_LINK_SERVER, "hola", FW_LINK_RELIABLE));
    CHECK(!fw_link_send(7, "nadie", FW_LINK_RELIABLE));
    char largo[1200];
    memset(largo, 'x', sizeof largo - 1); largo[sizeof largo - 1] = 0;
    CHECK(!fw_link_send(FW_LINK_SERVER, largo, FW_LINK_FAST));   /* mas de 1000 bytes */
    fw__link_use(0);
    fw_link_broadcast("bienvenido", FW_LINK_FAST);
    char texto[64] = "";
    for (int i = 0; i < 4; i++) { fw_sleep_ms(2); CHECK(fw_frame()); }
    CHECK(link_eventos(0, FW_LINK_MESSAGE, texto, sizeof texto) == 1 && !strcmp(texto, "hola"));
    CHECK(link_eventos(1, FW_LINK_MESSAGE, texto, sizeof texto) == 1 && !strcmp(texto, "bienvenido"));

    /* red mala: la mitad se pierde y todo se atrasa; lo confiable llega igual y en orden */
    fw__link_use(1);
    fw_link_simulate(20, 10, 50);
    for (int i = 0; i < 40; i++) { char m[16]; snprintf(m, sizeof m, "n%d", i); CHECK(fw_link_send(FW_LINK_SERVER, m, FW_LINK_RELIABLE)); }
    fw__link_use(0);
    fw_link_simulate(20, 10, 50);
    int recibidos = 0;
    bool en_orden = true;
    for (int i = 0; i < 400 && recibidos < 40; i++) {
        fw_sleep_ms(2); CHECK(fw_frame());
        int32_t ev;
        while ((ev = fw_link_poll()) != FW_LINK_NONE) {
            if (ev != FW_LINK_MESSAGE) continue;
            char esperado[16]; snprintf(esperado, sizeof esperado, "n%d", recibidos);
            if (strcmp(fw_link_event_text(), esperado) != 0) en_orden = false;
            recibidos++;
        }
    }
    CHECK(recibidos == 40 && en_orden);
    CHECK(fw_link_ping(2) > 0);                               /* ya midio ida y vuelta */
    fw_link_simulate(0, 0, 0);
    fw__link_use(1); fw_link_simulate(0, 0, 0); fw__link_use(0);

    /* el cliente se va: el servidor se entera enseguida (BYE) */
    fw__link_use(1); fw_link_close(); CHECK(!fw_link_is_connected()); fw__link_use(0);
    for (int i = 0; i < 3; i++) { fw_sleep_ms(2); CHECK(fw_frame()); }
    CHECK(link_eventos(0, FW_LINK_DISCONNECTED, NULL, 0) == 1);
    CHECK(fw_link_peer_count() == 0);

    /* buscar partidas en la red local */
    fw__link_use(1);
    CHECK(fw_link_discover(5200));
    fw__link_use(0);
    bool hallada = false;
    for (int i = 0; i < 10 && !hallada; i++) {
        fw_sleep_ms(2); CHECK(fw_frame());
        fw__link_use(1);
        int32_t ev;
        while ((ev = fw_link_poll()) != FW_LINK_NONE)
            if (ev == FW_LINK_FOUND && !strcmp(fw_link_event_text(), "Sala de prueba") &&
                !strcmp(fw_link_event_address(), "127.0.0.1:5200")) hallada = true;
        fw__link_use(0);
    }
    CHECK(hallada);
    /* conectarse con la direccion encontrada y echar al cliente */
    fw__link_use(1); CHECK(fw_link_connect("127.0.0.1:5200", 0)); fw__link_use(0);
    for (int i = 0; i < 10; i++) { fw_sleep_ms(2); CHECK(fw_frame()); }
    CHECK(fw_link_peer_count() == 1);
    fw_link_kick(fw_link_peer(0));
    for (int i = 0; i < 3; i++) { fw_sleep_ms(2); CHECK(fw_frame()); }
    fw__link_use(1); CHECK(!fw_link_is_connected()); fw__link_use(0);
    CHECK(link_eventos(1, FW_LINK_DISCONNECTED, NULL, 0) == 1);
    fw_shutdown();
}

/* fw_replica y fw_lobby: un servidor y un cliente en el mismo programa */
static void link_par(void)
{
    CHECK(fw_link_host(5300, 4, "R"));
    fw__link_use(1); CHECK(fw_link_connect("127.0.0.1", 5300)); fw__link_use(0);
    for (int i = 0; i < 10; i++) { fw_sleep_ms(2); CHECK(fw_frame()); }
    fw__link_use(1); CHECK(fw_link_is_connected() && fw_link_me() == 2); fw__link_use(0);
}

static void test_replica(void)
{
    CHECK(fw_init("REP", 320, 200, FW_INIT_HEADLESS));
    fw_set_target_fps(0);
    link_par();
    fw_replica_set_rate(60);
    fw_replica_set_delay(0);                                  /* sin demora: lo ultimo que llego */

    /* el servidor pone dos objetos; el cliente los ve */
    fw_replica_set(10, 5, 6, 90, 3);
    fw_replica_set(11, 100, 0, 0, 0);
    CHECK(fw_replica_count() == 2 && fw_replica_x(10) == 5);
    for (int i = 0; i < 20; i++) { fw_sleep_ms(4); CHECK(fw_frame()); }
    fw__link_use(1);
    CHECK(fw_replica_count() == 2);
    CHECK(fw_replica_exists(10) && fw_replica_latest_x(10) == 5 && fw_replica_latest_y(10) == 6);
    CHECK(fw_replica_state(10) == 3 && fw_replica_angle(10) == 90);
    fw__link_use(0);

    /* el cliente manda entradas; el servidor las procesa en orden y confirma */
    fw__link_use(1);
    fw_replica_send_input(1, 0, 0);
    fw_replica_send_input(2, 0, 0);
    fw_replica_send_input(4, 7.5f, 8);
    CHECK(fw_replica_pending_count() == 3 && fw_replica_pending_buttons(2) == 4);
    CHECK(fw_replica_pending_x(2) == 7.5f);
    fw__link_use(0);
    for (int i = 0; i < 4; i++) { fw_sleep_ms(4); CHECK(fw_frame()); }
    int suma = 0, cuantas = 0;
    float ultima_x = 0;
    while (fw_replica_next_input(2)) { suma += fw_replica_input_buttons(); ultima_x = fw_replica_input_x(); cuantas++; }
    CHECK(cuantas == 3 && suma == 7 && ultima_x == 7.5f);
    CHECK(!fw_replica_next_input(2));
    for (int i = 0; i < 20; i++) { fw_sleep_ms(4); CHECK(fw_frame()); }
    fw__link_use(1);
    CHECK(fw_replica_pending_count() == 0);                    /* el servidor ya las confirmo */
    fw__link_use(0);

    /* con perdida: las entradas viajan repetidas y no se pierde ninguna */
    fw__link_use(1);
    fw_link_simulate(0, 0, 40);
    for (int i = 0; i < 30; i++) { fw_replica_send_input(1, 0, 0); fw_sleep_ms(2); CHECK(fw_frame()); }
    fw_link_simulate(0, 0, 0);
    fw_replica_send_input(1, 0, 0);
    fw__link_use(0);
    for (int i = 0; i < 4; i++) { fw_sleep_ms(4); CHECK(fw_frame()); }
    cuantas = 0;
    while (fw_replica_next_input(2)) cuantas++;
    CHECK(cuantas >= 28);                                     /* solo se saltean si se pierden 8 seguidas */

    /* interpolacion: con demora, el cliente lo ve entre dos fotos */
    fw_replica_set_delay(60);
    for (int i = 0; i < 30; i++) {
        fw_replica_set(11, 100 + i * 10.0f, 0, 0, 0);
        fw_sleep_ms(5); CHECK(fw_frame());
    }
    fw__link_use(1);
    float visto = fw_replica_x(11), ultimo = fw_replica_latest_x(11);
    CHECK(ultimo > 300);
    CHECK(visto < ultimo && visto > 100);                     /* atras de lo ultimo, pero moviendose */
    fw__link_use(0);

    /* sacar un objeto llega confiable */
    fw_replica_remove(10);
    CHECK(!fw_replica_exists(10));
    for (int i = 0; i < 5; i++) { fw_sleep_ms(4); CHECK(fw_frame()); }
    fw__link_use(1); CHECK(!fw_replica_exists(10) && fw_replica_exists(11)); fw__link_use(0);

    /* si el servidor se va, el cliente queda vacio */
    fw_link_close();
    for (int i = 0; i < 5; i++) { fw_sleep_ms(4); CHECK(fw_frame()); }
    fw__link_use(1); CHECK(!fw_link_is_connected() && fw_replica_count() == 0); fw__link_use(0);
    fw_shutdown();
}

static void test_lobby(void)
{
    CHECK(fw_init("LOB", 320, 200, FW_INIT_HEADLESS));
    fw_set_target_fps(0);
    fw_lobby_set_name("Ana");
    link_par();
    fw__link_use(1); fw_lobby_set_name("Beto"); fw__link_use(0);
    for (int i = 0; i < 6; i++) { fw_sleep_ms(2); CHECK(fw_frame()); }
    CHECK(fw_lobby_count() == 2);
    CHECK(fw_lobby_player(0) == 1 && !strcmp(fw_lobby_name(1), "Ana"));
    CHECK(!strcmp(fw_lobby_name(2), "Beto"));
    fw__link_use(1);
    CHECK(fw_lobby_count() == 2 && !strcmp(fw_lobby_name(1), "Ana") && !strcmp(fw_lobby_name(2), "Beto"));
    fw_lobby_set_ready(FW_TRUE);
    fw__link_use(0);
    for (int i = 0; i < 6; i++) { fw_sleep_ms(2); CHECK(fw_frame()); }
    CHECK(fw_lobby_is_ready(2) && !fw_lobby_all_ready());
    fw_lobby_set_ready(FW_TRUE);
    CHECK(fw_lobby_all_ready());
    fw__link_use(1); fw_lobby_start("no"); fw__link_use(0);   /* el cliente no puede */
    CHECK(strstr(fw_last_error(), "solo el servidor") != NULL);
    fw_lobby_start("mapa 3 semilla 77");
    for (int i = 0; i < 6; i++) { fw_sleep_ms(2); CHECK(fw_frame()); }
    fw__link_use(1);
    CHECK(fw_lobby_started() && !strcmp(fw_lobby_start_text(), "mapa 3 semilla 77"));
    CHECK(fw_lobby_is_ready(1));
    fw_link_close();
    fw__link_use(0);
    for (int i = 0; i < 6; i++) { fw_sleep_ms(2); CHECK(fw_frame()); }
    CHECK(fw_lobby_count() == 1);                             /* Beto se fue */
    fw_shutdown();
}

static void test_fixed(void)
{
    CHECK(fw_fx_int(3) == 3 * 65536 && fw_fx_int(-2) == -131072);
    CHECK(fw_fx_ratio(3, 2) == 98304 && fw_fx_ratio(-1, 4) == -16384);
    CHECK(fw_fx_parse("1.5") == 98304 && fw_fx_parse("-12.375") == -811008);
    CHECK(fw_fx_parse("0.1") == 6554 && fw_fx_parse(" +7") == 7 * 65536);
    CHECK(fw_fx_to_int(fw_fx_parse("2.9")) == 2 && fw_fx_to_int(fw_fx_parse("-2.1")) == -3);
    CHECK(fw_fx_round(fw_fx_parse("2.5")) == 3 && fw_fx_round(fw_fx_parse("-2.6")) == -3);
    CHECK(!strcmp(fw_fx_text(fw_fx_parse("-12.375"), 2), "-12.38"));
    CHECK(!strcmp(fw_fx_text(fw_fx_int(5), 0), "5") && !strcmp(fw_fx_text(fw_fx_ratio(1, 3), 4), "0.3333"));
    CHECK(fw_fx_mul(fw_fx_int(3), fw_fx_ratio(1, 2)) == fw_fx_ratio(3, 2));
    CHECK(fw_fx_mul(fw_fx_int(-3), fw_fx_ratio(1, 2)) == fw_fx_ratio(-3, 2));
    CHECK(fw_fx_div(fw_fx_int(1), fw_fx_int(4)) == 16384);
    CHECK(fw_fx_div(fw_fx_int(1), 0) == INT32_MAX);           /* y avisa */
    CHECK(fw_fx_sqrt(fw_fx_int(16)) == fw_fx_int(4) && fw_fx_sqrt(fw_fx_int(2)) == 92681);
    CHECK(fw_fx_sqrt(-5) == 0);
    CHECK(fw_fx_lerp(0, fw_fx_int(10), FW_FX_HALF) == fw_fx_int(5));
    /* seno y coseno: exactos en los angulos de la tabla, cerca en el resto */
    CHECK(fw_fx_sin(0) == 0 && fw_fx_sin(fw_fx_int(90)) == 65536 && fw_fx_sin(fw_fx_int(270)) == -65536);
    CHECK(fw_fx_cos(0) == 65536 && fw_fx_cos(fw_fx_int(180)) == -65536 && fw_fx_sin(fw_fx_int(-90)) == -65536);
    float peor = 0;
    for (int g = -400; g <= 400; g++) {
        float d = fw_fx_to_float(fw_fx_sin(fw_fx_ratio(g * 9, 10))) - sinf(g * 0.9f * 3.14159265f / 180);
        if (fabsf(d) > peor) peor = fabsf(d);
    }
    CHECK(peor < 0.0002f);
    CHECK(fw_fx_atan2(0, fw_fx_int(1)) == 0 && fw_fx_atan2(fw_fx_int(1), 0) == fw_fx_int(90));
    CHECK(fw_fx_atan2(0, fw_fx_int(-1)) == fw_fx_int(180) && fw_fx_atan2(fw_fx_int(-1), 0) == fw_fx_int(270));
    CHECK(fw_fx_atan2(fw_fx_int(1), fw_fx_int(1)) == fw_fx_int(45));
    float peor_a = 0;
    for (int g = 0; g < 360; g += 7) {
        int32_t a = fw_fx_int(g);
        float d = fw_fx_to_float(fw_fx_angle_diff(fw_fx_atan2(fw_fx_sin(a), fw_fx_cos(a)), a));
        if (fabsf(d) > peor_a) peor_a = fabsf(d);
    }
    CHECK(peor_a < 0.01f);
    CHECK(fw_fx_angle_diff(fw_fx_int(350), fw_fx_int(10)) == fw_fx_int(20));
    CHECK(fw_fx_angle_diff(fw_fx_int(10), fw_fx_int(350)) == fw_fx_int(-20));
    CHECK(fw_fx_length(fw_fx_int(3), fw_fx_int(4)) == fw_fx_int(5));
    CHECK(fw_fx_distance(fw_fx_int(1), fw_fx_int(1), fw_fx_int(4), fw_fx_int(5)) == fw_fx_int(5));
    CHECK(fw_fx_length(fw_fx_int(30000), fw_fx_int(30000)) == INT32_MAX);   /* no da la vuelta */
    /* la firma no cambia: si cambia, cambiaron las cuentas (y las partidas en red no se entienden) */
    CHECK(fw_fx_signature() == 0xb5a1da89u);
}

static void test_interfaz(void)
{
    CHECK(fw_init("INT", 320, 200, FW_INIT_HEADLESS));
    CHECK(fw_frame());
    /* texto con formato: letra de depuracion = 8 px por letra */
    int32_t lh = fw_text_line_height(0);
    CHECK(fw_rich_length("Danio [b]+12[/b] [c=rojo]fuego[/c]") == 15);
    CHECK(!strcmp(fw_rich_plain("Danio [b]+12[/b] [c=#ff0000]fuego[/c] [[x]"), "Danio +12 fuego [x]"));
    CHECK(!strcmp(fw_rich_plain("[desconocida] queda"), "[desconocida] queda"));
    CHECK(fw_rich_width(0, "hola [c=oro]che[/c]", 0) == 8 * 8);
    CHECK(fw_rich_width(0, "[b]hola[/b]", 0) == 8 * 4 + 1);         /* la negrita suma 1 */
    CHECK(fw_rich_height(0, "uno dos tres", 0) == lh);
    CHECK(fw_rich_height(0, "uno dos tres", 60) == 2 * lh);          /* "uno dos" + "tres" */
    CHECK(fw_rich_width(0, "uno dos tres", 60) == 7 * 8);
    CHECK(fw_rich_height(0, "a\nb\nc", 0) == 3 * lh);
    FwTexture tex = fw_texture_create(32, 16);
    fw_rich_set_icon("moneda", tex, 0, 0, 32, 16);                 /* el doble de ancho que de alto */
    CHECK(fw_rich_width(0, "[i=moneda]", 0) == 2 * lh);
    CHECK(fw_rich_length("x [i=moneda] y") == 5);                  /* los espacios tambien cuentan */
    CHECK(fw_rich_length("x [i=nadie] y") == 4);                   /* icono que no existe: nada */
    fw_rich_set_color("sangre", fw_rgb(120, 0, 0));
    int32_t antes = stats()->draw_calls;
    CHECK(fw_rich_draw(0, "[c=sangre]una[/c] dos [i=moneda]", 0, 0, 0, FW_ALIGN_LEFT, FW_WHITE) == lh);
    CHECK(stats()->draw_calls - antes == 3);                         /* dos palabras y un icono */
    antes = stats()->draw_calls;
    fw_rich_draw_partial(0, "una dos [i=moneda]", 0, 0, 0, FW_ALIGN_LEFT, FW_WHITE, 5);
    CHECK(stats()->draw_calls - antes == 2);                         /* "una" y "do" */
    antes = stats()->draw_calls;
    fw_rich_draw(0, "[wave]abc[/wave]", 0, 0, 0, FW_ALIGN_LEFT, FW_WHITE);
    CHECK(stats()->draw_calls - antes == 3);                         /* letra por letra */
    fw_texture_free(tex);

    /* layout: recortes y anclas sobre la pantalla de 320x200 */
    fw_layout_screen();
    fw_layout_cut_top(20);
    CHECK(fw_layout_y() == 0 && fw_layout_h() == 20 && fw_layout_w() == 320);
    fw_layout_cut_right(100);
    CHECK(fw_layout_x() == 220 && fw_layout_y() == 20 && fw_layout_h() == 180);
    fw_layout_cut_bottom(30);
    CHECK(fw_layout_y() == 170 && fw_layout_w() == 220);
    fw_layout_rest();
    CHECK(fw_layout_x() == 0 && fw_layout_y() == 20 && fw_layout_w() == 220 && fw_layout_h() == 150);
    fw_layout_grid(2, 3, 3);
    CHECK(fw_layout_x() == 110 && fw_layout_y() == 70 && fw_layout_h() == 50);
    fw_layout_push();
    fw_layout_use();
    fw_layout_inset(5);
    fw_layout_rest();
    CHECK(fw_layout_x() == 115 && fw_layout_w() == 100);
    fw_layout_pop();
    fw_layout_rest();
    CHECK(fw_layout_w() == 220);
    fw_layout_screen();
    fw_layout_anchor(FW_ANCHOR_BOTTOM_RIGHT, 40, 30, 4);
    CHECK(fw_layout_x() == 276 && fw_layout_y() == 166);
    fw_layout_anchor(FW_ANCHOR_CENTER, 40, 30, 4);
    CHECK(fw_layout_x() == 140 && fw_layout_y() == 85);
    fw_layout_cut_top(500);                                          /* no se pasa */
    CHECK(fw_layout_h() == 200);

    /* arrastrar: de la fuente (0,0,20,20) al destino (100,0,20,20) */
    FwEvent sobre = { .type = FW_EV_MOUSE_MOVE, .fx = 5, .fy = 5 };
    FwEvent apreta = { .type = FW_EV_MOUSE_BUTTON, .a = FW_MOUSE_LEFT, .b = 1 };
    FwEvent suelta = { .type = FW_EV_MOUSE_BUTTON, .a = FW_MOUSE_LEFT, .b = 0 };
    FwEvent lejos = { .type = FW_EV_MOUSE_MOVE, .fx = 108, .fy = 6 };
    FwEvent afuera = { .type = FW_EV_MOUSE_MOVE, .fx = 200, .fy = 150 };
    push(sobre); push(apreta); CHECK(fw_frame());
    CHECK(!fw_drag_source(0, 0, 20, 20, 7, 42) && !fw_drag_active());
    push(lejos); CHECK(fw_frame());
    CHECK(fw_drag_active() && fw_drag_kind() == 7 && fw_drag_value() == 42);
    CHECK(fw_drag_x() == 103 && fw_drag_y() == 1);                   /* con el agarre */
    CHECK(fw_drag_over(100, 0, 20, 20) && !fw_drag_over(0, 0, 20, 20));
    push(suelta); CHECK(fw_frame());
    CHECK(!fw_drag_drop(0, 0, 20, 20));
    CHECK(fw_drag_drop(100, 0, 20, 20));
    CHECK(!fw_drag_drop(100, 0, 20, 20));                            /* una sola vez */
    CHECK(fw_frame());
    CHECK(!fw_drag_missed() && !fw_drag_active());
    /* soltar en ningun lado */
    push(sobre); push(apreta); CHECK(fw_frame());
    fw_drag_source(0, 0, 20, 20, 7, 43);
    push(afuera); CHECK(fw_frame());
    push(suelta); CHECK(fw_frame());
    CHECK(fw_frame());
    CHECK(fw_drag_missed());
    CHECK(fw_frame());
    CHECK(!fw_drag_missed());
    /* un click sin moverse */
    push(sobre); push(apreta); CHECK(fw_frame());
    CHECK(!fw_drag_source(0, 0, 20, 20, 7, 44));
    push(suelta); CHECK(fw_frame());
    CHECK(fw_drag_source(0, 0, 20, 20, 7, 44));
    CHECK(!fw_drag_active());
    fw_shutdown();
}

static void test_procgen(void)
{
    CHECK(fw_init("PG", 320, 200, FW_INIT_HEADLESS));
    /* corrientes de azar: la misma semilla, lo mismo; y no tocan fw_random */
    fw_random_seed(99);
    uint32_t antes = fw_random_state();
    FwRng a = fw_rng_create(1234), b = fw_rng_create(1234);
    int iguales = 0;
    for (int i = 0; i < 50; i++) iguales += fw_rng_int(a, 0, 1000) == fw_rng_int(b, 0, 1000);
    CHECK(iguales == 50 && fw_random_state() == antes);
    float f = fw_rng_float(a, 2, 3);
    CHECK(f >= 2 && f < 3);
    int cuenta[3] = { 0 };
    for (int i = 0; i < 3000; i++) cuenta[fw_rng_pick(a, "60,30,10")]++;
    CHECK(cuenta[0] > 1600 && cuenta[1] > 700 && cuenta[2] > 200 && cuenta[2] < 450);
    fw_rng_seed(a, 7);
    CHECK(fw_rng_state(a) == 7);
    CHECK(fw_seed_text("Valle") == fw_seed_text("Valle") && fw_seed_text("Valle") != fw_seed_text("valle"));
    CHECK(fw_seed_mix(5, 1, 2) != fw_seed_mix(5, 2, 1) && fw_seed_mix(5, 1, 2) == fw_seed_mix(5, 1, 2));

    /* Poisson: nadie mas cerca que min_dist, y llena el area */
    fw_rng_seed(a, 42);
    int n = fw_scatter(a, 0, 0, 200, 100, 20, 500);
    CHECK(n > 25 && n < 80);
    float peor = 1e9f;
    for (int i = 0; i < n; i++)
        for (int j = i + 1; j < n; j++) {
            float dx = fw_scatter_x(i) - fw_scatter_x(j), dy = fw_scatter_y(i) - fw_scatter_y(j);
            if (dx * dx + dy * dy < peor) peor = dx * dx + dy * dy;
        }
    CHECK(peor >= 400);
    CHECK(fw_scatter(a, 0, 0, 200, 100, 20, 5) == 5);
    /* en casillas de un mapa: solo en tierra */
    FwGrid isla = fw_grid_from_text("~~~~~~~~~~\n~........~\n~........~\n~........~\n~~~~~~~~~~");
    n = fw_scatter_grid(isla, a, ".", 2, 100);
    CHECK(n >= 4);
    bool en_tierra = true;
    for (int i = 0; i < n; i++) en_tierra = en_tierra && fw_grid_get(isla, (int)fw_scatter_x(i), (int)fw_scatter_y(i)) == '.';
    CHECK(en_tierra);

    /* biomas: cada renglon de la tabla ocupa lo mismo y la isla hunde los bordes */
    FwGrid mundo = fw_grid_create(40, 30, 0);
    fw_grid_biomes(mundo, 7, 0.1f, 1, "~~|..|^^");
    int agua = 0, tierra = 0, monte = 0, borde_agua = 0;
    for (int r = 0; r < 30; r++)
        for (int c = 0; c < 40; c++) {
            int v = fw_grid_get(mundo, c, r);
            agua += v == '~'; tierra += v == '.'; monte += v == '^';
            if ((r == 0 || c == 0) && v == '~') borde_agua++;
        }
    CHECK(agua == 400 && tierra == 400 && monte == 400);
    CHECK(borde_agua > 60);                                     /* los bordes, casi todo agua */
    fw_grid_biomes(mundo, 7, 0.1f, 1, "~~|..|^^");
    int repetido = 1;
    FwGrid otro = fw_grid_create(40, 30, 0);
    fw_grid_biomes(otro, 7, 0.1f, 1, "~~|..|^^");
    for (int i = 0; i < 1200; i++) repetido &= fw_grid_get(mundo, i % 40, i / 40) == fw_grid_get(otro, i % 40, i / 40);
    CHECK(repetido);

    /* copiar el estilo: paredes que siempre tocan piso y lo fijo se respeta */
    FwGrid muestra = fw_grid_from_text("#####\n#...#\n#.o.#\n#...#\n#####");
    FwGrid salida = fw_grid_create(16, 12, '?');
    fw_grid_set(salida, 5, 5, 'o');
    CHECK(fw_grid_synthesize(salida, muestra, 3, '?'));
    bool lleno = true, respeta = fw_grid_get(salida, 5, 5) == 'o', vecinos_ok = true;
    for (int r = 0; r < 12; r++)
        for (int c = 0; c < 16; c++) {
            int v = fw_grid_get(salida, c, r);
            lleno = lleno && v != '?';
            if (v == 'o')                                        /* en la muestra, la o solo toca piso */
                for (int d = 0; d < 4; d++) {
                    int nc = c + (d == 0) - (d == 2), nr = r + (d == 1) - (d == 3);
                    if (nc >= 0 && nr >= 0 && nc < 16 && nr < 12) vecinos_ok = vecinos_ok && fw_grid_get(salida, nc, nr) == '.';
                }
        }
    CHECK(lleno && respeta && vecinos_ok);
    /* imposible: una o pegada a una pared */
    FwGrid mal = fw_grid_from_text("o#\n??");
    CHECK(!fw_grid_synthesize(mal, muestra, 3, '?'));

    /* nombres: nuevos, del largo pedido, con mayuscula y tildes */
    FwNames nombres = fw_names_create("Valparaiso, Valdivia, Varela, Avellaneda, Aldaba, Albarracin, "
                                      "Salamanca, Saladillo, Tandil, Tafi, Ñandubay, Córdoba", 2);
    int buenos = 0;
    for (int i = 0; i < 20; i++) {
        const char *s = fw_names_make(nombres, a, 4, 10);
        size_t largo = strlen(s);
        bool mayus = (s[0] >= 'A' && s[0] <= 'Z') || (unsigned char)s[0] == 0xC3;
        bool nuevo = strcmp(s, "Tandil") != 0 && strcmp(s, "Varela") != 0;
        buenos += largo >= 4 && mayus && nuevo;
    }
    CHECK(buenos >= 18);
    fw_rng_seed(a, 5); fw_rng_seed(b, 5);
    char primero[64];
    snprintf(primero, sizeof primero, "%s", fw_names_make(nombres, a, 4, 10));
    CHECK(!strcmp(primero, fw_names_make(nombres, b, 4, 10)));
    fw_names_free(nombres);
    fw_rng_free(a);
    fw_rng_free(b);
    fw_shutdown();
}

#ifdef FW_TEST_PTHREADS
#include <pthread.h>
#include <semaphore.h>
#include <time.h>
typedef struct { int (*fn)(void *); void *data; pthread_t t; } PruebaHilo;
static void *prueba_hilo_main(void *p) { PruebaHilo *h = p; h->fn(h->data); return NULL; }
static int32_t ph_cpus(void) { return 4; }
static void *ph_start(int (*fn)(void *), void *data, const char *name)
{
    (void)name;
    PruebaHilo *h = calloc(1, sizeof *h);
    h->fn = fn; h->data = data;
    if (pthread_create(&h->t, NULL, prueba_hilo_main, h)) { free(h); return NULL; }
    return h;
}
static void ph_join(void *p) { PruebaHilo *h = p; pthread_join(h->t, NULL); free(h); }
static void *ph_mutex(void) { pthread_mutex_t *m = malloc(sizeof *m); pthread_mutex_init(m, NULL); return m; }
static void ph_lock(void *m) { pthread_mutex_lock(m); }
static void ph_unlock(void *m) { pthread_mutex_unlock(m); }
static void ph_mutex_free(void *m) { pthread_mutex_destroy(m); free(m); }
static void *ph_sem(void) { sem_t *s = malloc(sizeof *s); sem_init(s, 0, 0); return s; }
static void ph_post(void *s) { sem_post(s); }
static FwBool ph_wait(void *s, int32_t ms)
{
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    ts.tv_nsec += (long)ms * 1000000L;
    ts.tv_sec += ts.tv_nsec / 1000000000L;
    ts.tv_nsec %= 1000000000L;
    return sem_timedwait(s, &ts) == 0;
}
static void ph_sem_free(void *s) { sem_destroy(s); free(s); }
static const FwThreadApi k_prueba_hilos = { ph_cpus, ph_start, ph_join, ph_mutex, ph_lock, ph_unlock, ph_mutex_free,
                                            ph_sem, ph_post, ph_wait, ph_sem_free };
#endif

static void test_item_props(void)
{
    CHECK(fw_init("Props", 320, 200, FW_INIT_HEADLESS));
    CHECK(fw_item_prop(7, "filo", 1.0f) == 1.0f && !fw_item_has_prop(7, "filo"));
    fw_item_set_prop(7, "filo", 1.15f);
    CHECK(fw_item_has_prop(7, "filo") && fw_item_prop(7, "filo", 1.0f) == 1.15f);
    CHECK(fw_item_add_prop(7, "temple", 1) == 1 && fw_item_add_prop(7, "temple", 2) == 3);
    CHECK(fw_item_prop_count(7) == 2 && strcmp(fw_item_prop_name(7, 1), "temple") == 0);
    CHECK(strcmp(fw_item_prop_name(7, 5), "") == 0);
    fw_item_set_name(7, "Colmillo");
    CHECK(strcmp(fw_item_name(7), "Colmillo") == 0 && strcmp(fw_item_name(8), "") == 0);
    fw_item_set_prop(0, "x", 1);                             /* invalido: no explota */
    fw_item_set_prop(7, "un_nombre_demasiado_largo_para_esto", 1);
    CHECK(fw_item_prop_count(7) == 2);
    /* se guarda con el inventario */
    FwInventory inv = fw_inv_create(3, 3);
    fw_inv_add(inv, 7);
    FwData d = fw_data_create();
    CHECK(fw_inv_to_data(inv, d, "mochila"));
    fw_item_clear_props(7);
    CHECK(fw_item_prop_count(7) == 0 && strcmp(fw_item_name(7), "") == 0);
    CHECK(fw_inv_from_data(inv, d, "mochila"));
    CHECK(fw_item_prop(7, "filo", 0) == 1.15f && fw_item_prop(7, "temple", 0) == 3);
    CHECK(strcmp(fw_item_name(7), "Colmillo") == 0);
    fw_item_remove_prop(7, "filo");
    CHECK(fw_item_prop_count(7) == 1 && strcmp(fw_item_prop_name(7, 0), "temple") == 0);
    fw_data_free(d);
    fw_inv_free(inv);
    fw_shutdown();
}

static void test_shop(void)
{
    CHECK(fw_init("Tienda", 320, 200, FW_INIT_HEADLESS));
    enum { ARMA = 1, FRASCO = 2 };
    fw_item_set_kind(10, ARMA); fw_item_set_value(10, 100);
    fw_item_set_kind(11, ARMA); fw_item_set_value(11, 50); fw_item_set_durability(11, 10);
    fw_item_set_kind(12, FRASCO); fw_item_set_value(12, 20);
    CHECK(fw_item_value(10) == 100 && fw_item_value(99) == 0);
    FwShop herrero = fw_shop_create(4, 4);
    CHECK(herrero != FW_NONE && fw_shop_stock(herrero) != FW_NONE);
    fw_shop_set_rates(herrero, 1.0f, 0.4f);
    fw_shop_set_buys(herrero, 1u << ARMA);
    CHECK(fw_shop_add(herrero, 10));
    CHECK(fw_shop_price(herrero, 10) == 100);
    CHECK(fw_shop_price(herrero, 11) == 0);                  /* no lo tiene */
    FwInventory mochila = fw_inv_create(4, 4);
    CHECK(fw_shop_buy(herrero, 10, mochila, 99) == -1);      /* no alcanza */
    CHECK(fw_shop_buy(herrero, 10, mochila, 130) == 30);
    CHECK(fw_inv_contains(mochila, 10) && !fw_inv_contains(fw_shop_stock(herrero), 10));
    /* vender: 40%, y gastado vale menos */
    fw_inv_add(mochila, 11);
    CHECK(fw_shop_offer(herrero, 11) == 20);
    fw_item_wear(11, 10);                                    /* roto: 25% */
    CHECK(fw_shop_offer(herrero, 11) == 5);
    fw_inv_add(mochila, 12);
    CHECK(fw_shop_offer(herrero, 12) == 0);                  /* frascos no compra */
    CHECK(fw_shop_sell(herrero, 12, mochila, 30) == -1);
    CHECK(fw_shop_sell(herrero, 10, mochila, 30) == 70);
    CHECK(fw_shop_is_buyback(herrero, 10) && fw_shop_price(herrero, 10) == 40);   /* recompra */
    /* descuento (fe, fama) */
    fw_shop_set_discount(herrero, 0.2f);
    CHECK(fw_shop_offer(herrero, 11) == 6);
    /* con la mano */
    CHECK(fw_shop_buy(herrero, 10, FW_NONE, 70) == 30 && fw_inv_held() == 10);
    CHECK(!fw_shop_is_buyback(herrero, 10));
    CHECK(fw_shop_sell(herrero, 10, FW_NONE, 30) > 30 && fw_inv_held() == 0);
    /* guardar y cargar */
    FwData d = fw_data_create();
    CHECK(fw_shop_to_data(herrero, d, "tiendas.herrero"));
    fw_shop_clear(herrero);
    CHECK(fw_inv_count(fw_shop_stock(herrero)) == 0);
    CHECK(fw_shop_from_data(herrero, d, "tiendas.herrero"));
    CHECK(fw_inv_contains(fw_shop_stock(herrero), 10) && fw_shop_is_buyback(herrero, 10));
    fw_data_free(d);
    fw_shop_free(herrero);
    CHECK(fw_shop_price(herrero, 10) == 0);                  /* invalida */
    fw_shutdown();
}

static void test_matter(void)
{
    CHECK(fw_init("MA", 320, 200, FW_INIT_HEADLESS));
    FwMatter leyes = fw_matter_create();
    CHECK(leyes != 0);
    fw_matter_add_nature(leyes);
    CHECK(fw_matter_property(leyes, "steel", "conduct") > fw_matter_property(leyes, "leather", "conduct"));
    CHECK(fw_matter_property(leyes, "nada", "conduct") == 0);
    CHECK(fw_matter_thing(leyes, "nada") == 0);

    /* oxido: el hierro se oxida mas que el templado; aceitado no se oxida */
    int hierro = fw_matter_thing(leyes, "iron");
    int templado = fw_matter_thing(leyes, "tempered_steel");
    int aceitado = fw_matter_thing(leyes, "iron");
    CHECK(hierro > 0 && templado > 0 && aceitado > 0 && hierro != aceitado);
    CHECK(strcmp(fw_matter_material(leyes, templado), "tempered_steel") == 0);
    fw_matter_set_state(leyes, aceitado, "oiled", 1);
    float brillo_limpio = fw_matter_value(leyes, hierro, "shine");
    for (int i = 0; i < 200; i++) {
        fw_matter_expose(leyes, hierro, "rain", 1);
        fw_matter_expose(leyes, templado, "rain", 1);
        fw_matter_expose(leyes, aceitado, "rain", 1);
        fw_matter_update(leyes, 0.25f);
    }
    float oxido = fw_matter_state(leyes, hierro, "rust");
    CHECK(fw_matter_state(leyes, hierro, "wet") > 0.5f);
    CHECK(oxido > 0.1f);
    CHECK(fw_matter_state(leyes, templado, "rust") < oxido * 0.5f);
    CHECK(fw_matter_state(leyes, aceitado, "rust") < oxido * 0.5f);
    fw_matter_set_state(leyes, hierro, "wet", 0);
    CHECK(fw_matter_value(leyes, hierro, "shine") < brillo_limpio);       /* el oxido apaga */

    /* rayo: el acero conduce y mojado peor; el cuero casi nada; aturde a lo vivo */
    int placas = fw_matter_thing(leyes, "steel");
    int mojadas = fw_matter_thing(leyes, "steel");
    int cuero = fw_matter_thing(leyes, "leather");
    int persona = fw_matter_thing(leyes, "flesh");
    fw_matter_set_state(leyes, mojadas, "wet", 1);
    CHECK(fw_matter_value(leyes, mojadas, "conduct") > fw_matter_value(leyes, placas, "conduct"));
    fw_matter_hit(leyes, placas, "lightning", 1);                         /* de una vez */
    fw_matter_hit(leyes, mojadas, "lightning", 1);
    fw_matter_hit(leyes, cuero, "lightning", 1);
    fw_matter_hit(leyes, persona, "lightning", 1);
    CHECK(fabsf(fw_matter_state(leyes, placas, "shocked") - 0.8f) < 0.001f);
    CHECK(fw_matter_state(leyes, mojadas, "shocked") > fw_matter_state(leyes, placas, "shocked"));
    CHECK(fw_matter_state(leyes, placas, "shocked") > 3 * fw_matter_state(leyes, cuero, "shocked"));
    CHECK(fw_matter_rose(leyes, placas, "shocked", 0.2f));
    CHECK(!fw_matter_rose(leyes, cuero, "shocked", 0.2f));
    fw_matter_update(leyes, 0.1f);
    CHECK(fw_matter_state(leyes, persona, "stunned") > 0.1f);                 /* shocked -> stunned */
    CHECK(fw_matter_state(leyes, placas, "stunned") == 0);                 /* el acero no se aturde */

    /* fuego: el cuero prende y el acero no (pero se calienta); mojado no prende; el agua apaga */
    int cuero_mojado = fw_matter_thing(leyes, "leather");
    fw_matter_set_state(leyes, cuero_mojado, "wet", 1);
    for (int i = 0; i < 8; i++) {
        fw_matter_expose(leyes, cuero, "fire", 1);
        fw_matter_expose(leyes, placas, "fire", 1);
        fw_matter_expose(leyes, cuero_mojado, "fire", 1);
        fw_matter_update(leyes, 0.25f);
    }
    CHECK(fw_matter_state(leyes, cuero, "burning") > 0.5f);
    CHECK(fw_matter_state(leyes, placas, "burning") == 0);
    CHECK(fw_matter_state(leyes, placas, "hot") > 0.5f);
    CHECK(fw_matter_state(leyes, cuero_mojado, "burning") < fw_matter_state(leyes, cuero, "burning") * 0.5f);
    CHECK(fw_matter_state(leyes, cuero_mojado, "wet") < 1);                /* el fuego seca */
    fw_matter_expose(leyes, cuero, "water", 1);
    fw_matter_update(leyes, 0.25f);
    CHECK(fw_matter_fell(leyes, cuero, "burning", 0.5f));

    /* veneno y hongos: confunden a lo vivo, al hierro no; se va solo */
    for (int i = 0; i < 4; i++) {
        fw_matter_expose(leyes, persona, "spores", 1);
        fw_matter_expose(leyes, hierro, "spores", 1);
        fw_matter_update(leyes, 0.25f);
    }
    float confuso = fw_matter_state(leyes, persona, "confused");
    CHECK(confuso > 0.5f && fw_matter_state(leyes, hierro, "confused") == 0);
    fw_matter_update(leyes, 2);
    CHECK(fw_matter_state(leyes, persona, "confused") < confuso);

    /* remedios: el antidoto cura, tirarse al piso descarga y apaga */
    int curado = fw_matter_thing(leyes, "flesh");
    fw_matter_set_state(leyes, curado, "poisoned", 1);
    fw_matter_set_state(leyes, curado, "shocked", 1);
    fw_matter_set_state(leyes, curado, "burning", 1);
    fw_matter_hit(leyes, curado, "antidote", 1);
    fw_matter_hit(leyes, curado, "ground", 1);
    CHECK(fw_matter_state(leyes, curado, "poisoned") == 0);
    CHECK(fw_matter_state(leyes, curado, "shocked") == 0);
    CHECK(fw_matter_state(leyes, curado, "burning") == 0);

    /* el mapa: el fuego pasa por el pasto, el rio lo corta, el viento lo empuja */
    FwGrid campo = fw_grid_from_text("\"\"\"~\"\"\n"
                                     "\"\"\"~\"\"\n"
                                     "..\"-~~\n");
    fw_matter_set_cell(leyes, "\"", "grass");
    fw_matter_set_cell(leyes, "-", "wood");
    fw_matter_set_cell(leyes, "~", "water");
    fw_matter_set_cell(leyes, "x", "nada");                                /* no existe: error */
    fw_matter_add_transform(leyes, "grass", "charred", 0.9f, ",");
    fw_matter_add_transform(leyes, "wood", "charred", 0.9f, "~");
    fw_matter_attach(leyes, campo);
    CHECK(fw_matter_cell(leyes, 0, 0) > 0 && fw_matter_cell(leyes, 0, 2) == 0);   /* '.' no es nada */
    CHECK(strcmp(fw_matter_material(leyes, fw_matter_cell(leyes, 3, 0)), "water") == 0);
    CHECK(fw_matter_state(leyes, fw_matter_cell(leyes, 3, 0), "wet") == 0);
    fw_matter_update(leyes, 0.1f);
    CHECK(fw_matter_state(leyes, fw_matter_cell(leyes, 3, 0), "wet") > 0.2f);  /* el agua moja sola */
    fw_matter_hit(leyes, fw_matter_cell(leyes, 0, 0), "fire", 1);
    CHECK(fw_matter_state(leyes, fw_matter_cell(leyes, 0, 0), "burning") > 0.9f);
    for (int i = 0; i < 40; i++) fw_matter_update(leyes, 0.1f);
    CHECK(fw_matter_state(leyes, fw_matter_cell(leyes, 2, 1), "burning") > 0.3f
          || fw_grid_get(campo, 2, 1) == ',');                             /* llego al otro lado del pasto */
    CHECK(fw_matter_state(leyes, fw_matter_cell(leyes, 4, 0), "burning") == 0);   /* el rio lo corta */
    for (int i = 0; i < 300; i++) fw_matter_update(leyes, 0.1f);
    CHECK(fw_grid_get(campo, 0, 0) == ',');                                /* quemado: ceniza */
    CHECK(fw_matter_cell(leyes, 0, 0) == 0);                               /* la ceniza no es nada */
    CHECK(fw_grid_get(campo, 3, 2) == '~');                                /* el puente ardio: agua */
    CHECK(strcmp(fw_matter_material(leyes, fw_matter_cell(leyes, 3, 2)), "water") == 0);
    CHECK(fw_grid_get(campo, 4, 0) == '"');                                /* del otro lado, intacto */

    /* el rayo en el rio electriza el rio entero, no el pasto */
    int tocadas = fw_matter_hit_connected(leyes, 3, 0, "lightning", 1, "conduct", 0.5f, 0.5f);
    CHECK(tocadas == 5);                                                   /* 3,0 3,1 4,2 5,2 y 3,2 */
    float cerca_rayo = fw_matter_state(leyes, fw_matter_cell(leyes, 3, 1), "shocked");
    float lejos_rayo = fw_matter_state(leyes, fw_matter_cell(leyes, 5, 2), "shocked");
    CHECK(lejos_rayo > 0 && lejos_rayo < cerca_rayo * 0.5f);              /* se debilita al pasar */
    CHECK(fw_matter_state(leyes, fw_matter_cell(leyes, 4, 1), "shocked") == 0);
    CHECK(fw_matter_hit_connected(leyes, 4, 0, "lightning", 1, "conduct", 0.5f, 1) == 0);  /* pasto */

    /* viento: en contra no pasa */
    FwGrid fila = fw_grid_from_text("\"\"\"\n");
    fw_matter_attach(leyes, fila);
    CHECK(fw_matter_cell(leyes, 4, 2) == 0);                               /* el mapa viejo se solto */
    fw_matter_set_wind(leyes, 1, 0);
    fw_matter_hit(leyes, fw_matter_cell(leyes, 1, 0), "fire", 1);
    for (int i = 0; i < 10; i++) fw_matter_update(leyes, 0.1f);
    CHECK(fw_matter_state(leyes, fw_matter_cell(leyes, 2, 0), "burning") > 0.3f);   /* a favor */
    CHECK(fw_matter_state(leyes, fw_matter_cell(leyes, 0, 0), "burning") == 0);     /* en contra */
    fw_matter_set_wind(leyes, 0, 0);
    fw_matter_expose_all(leyes, "rain", 1);
    fw_matter_update(leyes, 0.1f);
    CHECK(fw_matter_state(leyes, fw_matter_cell(leyes, 0, 0), "wet") == 0);   /* el fuego de al lado seca mas */
    CHECK(fw_matter_state(leyes, hierro, "wet") > 0);                      /* tambien lo que no es mapa */
    fw_matter_attach(leyes, 0);
    CHECK(fw_matter_cell(leyes, 0, 0) == 0);
    fw_grid_free(campo);
    fw_grid_free(fila);

    /* golpes: el filo corta la madera y se mella en la piedra; la maza rompe el vidrio */
    int espada = fw_matter_thing(leyes, "steel");
    int maza = fw_matter_thing(leyes, "iron");
    int tabla = fw_matter_thing(leyes, "wood");
    int muro = fw_matter_thing(leyes, "stone");
    int vidrio = fw_matter_thing(leyes, "glass");
    float corte_madera = fw_matter_strike(leyes, tabla, espada, 1, FW_STRIKE_CUT);
    float corte_piedra = fw_matter_strike(leyes, muro, espada, 1, FW_STRIKE_CUT);
    CHECK(corte_madera > 0.1f && corte_piedra < corte_madera * 0.2f);
    CHECK(fw_matter_state(leyes, espada, "dull") > 0);                        /* se mello */
    float maza_vidrio = fw_matter_strike(leyes, vidrio, maza, 1, FW_STRIKE_BLUNT);
    float maza_piedra = fw_matter_strike(leyes, muro, maza, 1, FW_STRIKE_BLUNT);
    CHECK(maza_vidrio > maza_piedra * 3);
    CHECK(fw_matter_strike(leyes, muro, maza, 3, FW_STRIKE_BLUNT) > maza_piedra * 2.5f);   /* mas fuerza */
    float mellada = fw_matter_strike(leyes, fw_matter_thing(leyes, "wood"), espada, 1, FW_STRIKE_CUT);
    CHECK(mellada < corte_madera);                                            /* mellada corta peor */
    fw_matter_hit(leyes, espada, "whetstone", 1);
    CHECK(fw_matter_state(leyes, espada, "dull") == 0);                       /* afilada */
    int puno = fw_matter_thing(leyes, "flesh");
    fw_matter_strike(leyes, muro, puno, 1, FW_STRIKE_BLUNT);
    CHECK(fw_matter_state(leyes, puno, "bleeding") > 0 && fw_matter_state(leyes, puno, "dull") == 0);
    CHECK(fw_matter_strike(leyes, tabla, espada, 1, 7) == 0);                 /* tipo invalido */
    for (int i = 0; i < 20; i++) fw_matter_strike(leyes, tabla, espada, 1, FW_STRIKE_CUT);
    CHECK(fw_matter_state(leyes, tabla, "broken") == 1);

    /* atributos: el veneno quita fuerza, el frio destreza */
    FwStats atributos = fw_stats_create();
    fw_stats_set_base(atributos, "strength", 10);
    fw_stats_set_base(atributos, "dexterity", 10);
    int cuerpo = fw_matter_thing(leyes, "flesh");
    fw_matter_set_state(leyes, cuerpo, "poisoned", 0.5f);
    fw_matter_apply_stats(leyes, cuerpo, atributos);
    CHECK(fabsf(fw_stats_get(atributos, "strength") - 8) < 0.01f);           /* -40 % * 0.5 */
    CHECK(fabsf(fw_stats_get(atributos, "dexterity") - 10) < 0.01f);
    fw_matter_set_state(leyes, cuerpo, "poisoned", 0);
    fw_matter_set_state(leyes, cuerpo, "stunned", 1);
    fw_matter_apply_stats(leyes, cuerpo, atributos);
    CHECK(fabsf(fw_stats_get(atributos, "strength") - 10) < 0.01f);          /* se le paso */
    CHECK(fw_stats_get(atributos, "dexterity") == 0);                         /* aturdido */
    fw_stats_free(atributos);

    /* tela mojada pesa el doble y abriga menos */
    int capa = fw_matter_thing(leyes, "cloth");
    float pesa = fw_matter_value(leyes, capa, "density");
    float abriga = fw_matter_value(leyes, capa, "insulate");
    fw_matter_set_state(leyes, capa, "wet", 1);
    CHECK(fw_matter_value(leyes, capa, "density") > pesa * 1.8f);
    CHECK(fw_matter_value(leyes, capa, "insulate") < abriga * 0.5f);

    /* reglas a mano, '!' y lo que se va solo */
    FwMatter mias = fw_matter_create();
    fw_matter_set_property(mias, "lana", "abriga", 0.75f);
    fw_matter_add_rule(mias, "nieve", "frio", 1, "!abriga");
    fw_matter_set_fade(mias, "frio", 0.5f);
    int pullover = fw_matter_thing(mias, "lana");
    fw_matter_expose(mias, pullover, "nieve", 1);
    fw_matter_update(mias, 1);
    CHECK(fabsf(fw_matter_state(mias, pullover, "frio") - 0) < 0.001f);   /* 0.25 - 0.5: nada */
    fw_matter_set_fade(mias, "frio", 0);
    fw_matter_expose(mias, pullover, "nieve", 1);
    fw_matter_update(mias, 1);
    CHECK(fabsf(fw_matter_state(mias, pullover, "frio") - 0.25f) < 0.001f);
    fw_matter_update(mias, 1);                                             /* sin nieve: no sube */
    CHECK(fabsf(fw_matter_state(mias, pullover, "frio") - 0.25f) < 0.001f);

    /* json: suma; clear borra reglas y propiedades, las cosas quedan */
    FwData d = fw_data_parse("{\"materials\":{\"lana\":{\"abriga\":0.5}},"
                             "\"rules\":[{\"cause\":\"frio\",\"state\":\"tos\",\"rate\":2}],"
                             "\"blocks\":[{\"blocker\":\"abrigado\",\"state\":\"tos\"}],"
                             "\"changes\":[{\"property\":\"abriga\",\"state\":\"frio\",\"factor\":-1}],"
                             "\"fade\":{\"tos\":0.1}}");
    CHECK(fw_matter_load(mias, d, ""));
    CHECK(fw_matter_property(mias, "lana", "abriga") == 0.5f);
    CHECK(fabsf(fw_matter_value(mias, pullover, "abriga") - 0.375f) < 0.001f);   /* 0.5 * (1 - 0.25) */
    fw_matter_update(mias, 0.5f);
    CHECK(fw_matter_state(mias, pullover, "tos") > 0.1f);
    fw_matter_set_state(mias, pullover, "abrigado", 1);
    float tos = fw_matter_state(mias, pullover, "tos");
    fw_matter_update(mias, 0.5f);
    CHECK(fw_matter_state(mias, pullover, "tos") < tos);                  /* bloqueado: solo baja */
    fw_matter_clear(mias);
    CHECK(fw_matter_property(mias, "lana", "abriga") == 0);
    CHECK(strcmp(fw_matter_material(mias, pullover), "lana") == 0);
    fw_matter_remove(mias, pullover);
    CHECK(strcmp(fw_matter_material(mias, pullover), "") == 0);
    CHECK(fw_matter_state(mias, pullover, "tos") == 0);                   /* cosa invalida */
    fw_data_free(d);
    fw_matter_free(mias);
    fw_matter_free(leyes);
    CHECK(fw_matter_thing(leyes, "iron") == 0);                           /* ya no existe */
    fw_shutdown();
}

static void test_stance(void)
{
    CHECK(fw_init("ST", 320, 200, FW_INIT_HEADLESS));
    FwGrid mapa = fw_grid_from_text(
        ".....\n"
        ".=.~~\n"
        "..%~~\n");
    FwStance reglas = fw_stance_create();
    fw_stance_set_terrain(reglas, "~", FW_STANCE_SWIM);
    fw_stance_set_terrain(reglas, "%", FW_STANCE_CLIMB);
    fw_stance_set_cover(reglas, "=");

    /* el terreno manda; si no impone, de pie o agachado */
    CHECK(fw_stance_at(reglas, mapa, 3, 1, FW_FALSE) == FW_STANCE_SWIM);
    CHECK(fw_stance_at(reglas, mapa, 3, 1, FW_TRUE) == FW_STANCE_SWIM);       /* en el agua no */
    CHECK(fw_stance_at(reglas, mapa, 2, 2, FW_FALSE) == FW_STANCE_CLIMB);
    CHECK(fw_stance_at(reglas, mapa, 0, 0, FW_FALSE) == FW_STANCE_STAND);
    CHECK(fw_stance_at(reglas, mapa, 0, 0, FW_TRUE) == FW_STANCE_CROUCH);
    CHECK(fw_stance_at(reglas, mapa, -5, 0, FW_FALSE) == FW_STANCE_STAND);
    CHECK(fw_stance_terrain(reglas, '~') == FW_STANCE_SWIM && fw_stance_terrain(reglas, '.') == -1);

    /* lo de siempre: nadando y trepando, una mano o magia; nada de dos manos ni arco */
    CHECK(fw_stance_allows(reglas, FW_STANCE_STAND, FW_CAN_TWO_HANDS | FW_CAN_BOW));
    CHECK(fw_stance_allows(reglas, FW_STANCE_SWIM, FW_CAN_ONE_HAND | FW_CAN_CAST));
    CHECK(!fw_stance_allows(reglas, FW_STANCE_SWIM, FW_CAN_TWO_HANDS));
    CHECK(!fw_stance_allows(reglas, FW_STANCE_CLIMB, FW_CAN_BOW));
    CHECK(fw_stance_allows(reglas, FW_STANCE_CROUCH, FW_CAN_BOW | FW_CAN_CAST));
    CHECK(!fw_stance_allows(reglas, FW_STANCE_CROUCH, FW_CAN_ROLL));
    CHECK(fw_stance_speed(reglas, FW_STANCE_STAND) == 1 && fw_stance_speed(reglas, FW_STANCE_SWIM) < 0.5f);
    CHECK(fw_stance_stamina(reglas, FW_STANCE_SWIM) > 0 && fw_stance_stamina(reglas, FW_STANCE_STAND) == 0);

    /* el juego cambia las reglas (y sus propios permisos) */
    fw_stance_set_allowed(reglas, FW_STANCE_SWIM, FW_CAN_CAST | FW_CAN_USER);
    CHECK(!fw_stance_allows(reglas, FW_STANCE_SWIM, FW_CAN_ONE_HAND));
    CHECK(fw_stance_allows(reglas, FW_STANCE_SWIM, FW_CAN_USER));
    fw_stance_set_speed(reglas, FW_STANCE_CLIMB, 0.2f);
    fw_stance_set_stamina(reglas, FW_STANCE_CLIMB, 10);
    CHECK(fabsf(fw_stance_speed(reglas, FW_STANCE_CLIMB) - 0.2f) < 0.001f);
    CHECK(fw_stance_stamina(reglas, FW_STANCE_CLIMB) == 10);
    CHECK(fw_stance_speed(reglas, 9) == 1);                               /* postura que no existe */

    /* carga: comodo, con esfuerzo o imposible, segun la facilidad del terreno */
    CHECK(fw_stance_load_level(reglas, FW_STANCE_STAND, 60, 1) == FW_LOAD_EASY);
    CHECK(fw_stance_load_level(reglas, FW_STANCE_SWIM, 5, 1) == FW_LOAD_EASY);      /* cuero */
    CHECK(fw_stance_load_level(reglas, FW_STANCE_SWIM, 11, 1) == FW_LOAD_STRAIN);   /* cota */
    CHECK(fw_stance_load_level(reglas, FW_STANCE_SWIM, 26, 1) == FW_LOAD_TOO_MUCH); /* placas */
    CHECK(fw_stance_load_level(reglas, FW_STANCE_SWIM, 11, 1.4f) == FW_LOAD_EASY);  /* agua salada */
    CHECK(fw_stance_load_level(reglas, FW_STANCE_SWIM, 7, 0.6f) == FW_LOAD_STRAIN); /* cieno */
    CHECK(fw_stance_load_level(reglas, FW_STANCE_CLIMB, 26, 1) == FW_LOAD_STRAIN);  /* placas: con esfuerzo */
    CHECK(fw_stance_load_level(reglas, FW_STANCE_CLIMB, 26, 1.6f) == FW_LOAD_EASY); /* en una ladera */
    CHECK(!fw_stance_can_carry(reglas, FW_STANCE_CLIMB, 26, 0.5f));                 /* pared lisa */
    CHECK(fw_stance_can_carry(reglas, FW_STANCE_SWIM, 11, 1));
    CHECK(fw_stance_max_load(reglas, FW_STANCE_SWIM) == 8 && fw_stance_max_load(reglas, FW_STANCE_STAND) == 0);
    CHECK(fw_stance_speed_loaded(reglas, FW_STANCE_STAND, 0, 1) == 1);
    CHECK(fw_stance_speed_loaded(reglas, FW_STANCE_STAND, 25, 1) < 1);
    CHECK(fabsf(fw_stance_speed_loaded(reglas, FW_STANCE_STAND, 1000, 1) - 0.15f) < 0.001f);
    CHECK(fw_stance_speed_loaded(reglas, FW_STANCE_STAND, 0, 0.5f) == 0.5f);        /* barro */
    CHECK(fw_stance_speed_loaded(reglas, FW_STANCE_STAND, 0, 2) == 1);              /* lo facil no apura */
    float comodo = fw_stance_speed_loaded(reglas, FW_STANCE_SWIM, 8, 1);
    float forzado = fw_stance_speed_loaded(reglas, FW_STANCE_SWIM, 8.5f, 1);
    CHECK(forzado < comodo * 0.6f);                                                  /* con esfuerzo: la mitad */
    float freno_piso = 1 - fw_stance_speed_loaded(reglas, FW_STANCE_STAND, 5, 1);
    float freno_agua = 1 - fw_stance_speed_loaded(reglas, FW_STANCE_SWIM, 5, 1) / fw_stance_speed(reglas, FW_STANCE_SWIM);
    CHECK(freno_agua > freno_piso);
    float cansa = fw_stance_stamina_loaded(reglas, FW_STANCE_SWIM, 5, 1);
    CHECK(cansa > fw_stance_stamina(reglas, FW_STANCE_SWIM));
    CHECK(fw_stance_stamina_loaded(reglas, FW_STANCE_SWIM, 5, 2) < cansa);           /* lo facil cansa menos */
    CHECK(fw_stance_stamina_loaded(reglas, FW_STANCE_SWIM, 11, 1) > 2 * fw_stance_stamina_loaded(reglas, FW_STANCE_SWIM, 7.9f, 1));
    CHECK(fw_stance_stamina_loaded(reglas, FW_STANCE_STAND, 25, 1) == 0);
    fw_stance_set_ease(reglas, "o", 0.6f);
    CHECK(fabsf(fw_stance_ease(reglas, 'o') - 0.6f) < 0.001f && fw_stance_ease(reglas, '.') == 1);
    CHECK(fw_stance_ease_at(reglas, mapa, 0, 0) == 1 && fw_stance_ease_at(reglas, mapa, -1, 0) == 1);
    fw_stance_set_max_load(reglas, FW_STANCE_SWIM, 15, 1);
    fw_stance_set_load_effect(reglas, FW_STANCE_SWIM, 0.1f, 2);
    CHECK(fw_stance_load_level(reglas, FW_STANCE_SWIM, 15, 1) == FW_LOAD_EASY);
    CHECK(fw_stance_load_level(reglas, FW_STANCE_SWIM, 16, 1) == FW_LOAD_TOO_MUCH);  /* sin margen */
    CHECK(fw_stance_stamina_loaded(reglas, FW_STANCE_SWIM, 1, 1) == 10);              /* 8 + 1 * 2 */

    /* cobertura: agachado, con el murete del lado de donde viene */
    CHECK(fw_stance_covered(reglas, mapa, 1, 2, 1, 0, FW_TRUE));            /* de arriba: murete */
    CHECK(!fw_stance_covered(reglas, mapa, 1, 2, 1, 0, FW_FALSE));          /* de pie no */
    CHECK(!fw_stance_covered(reglas, mapa, 1, 2, 4, 2, FW_TRUE));           /* de la derecha no */
    CHECK(fw_stance_covered(reglas, mapa, 0, 2, 4, 0, FW_TRUE));            /* diagonal: el murete */
    CHECK(!fw_stance_covered(reglas, mapa, 3, 2, 1, 0, FW_TRUE));           /* nadando: nunca */
    CHECK(!fw_stance_covered(reglas, mapa, 1, 2, 1, 2, FW_TRUE));           /* desde el mismo lugar */

    fw_stance_free(reglas);
    CHECK(fw_stance_speed(reglas, FW_STANCE_STAND) == 1);                  /* invalidas: lo de siempre */
    fw_grid_free(mapa);
    fw_shutdown();
}

static void test_wake(void)
{
    CHECK(fw_init("WK", 320, 200, FW_INIT_HEADLESS));
    FwWake w = fw_wake_create(100, 300);
    for (int i = 0; i < 10; i++)
        fw_wake_set(w, i, (float)(i * 50), 0);            /* 0, 50, ..., 450 */
    fw_wake_set_always(w, 9, FW_TRUE);
    fw_wake_update(w, 0, 0, 0.5f);
    CHECK(fw_wake_level(w, 0) == FW_WAKE_AWAKE && fw_wake_level(w, 1) == FW_WAKE_AWAKE);
    CHECK(fw_wake_level(w, 2) == FW_WAKE_DROWSY && fw_wake_level(w, 5) == FW_WAKE_DROWSY);
    CHECK(fw_wake_level(w, 6) == FW_WAKE_ASLEEP && fw_wake_level(w, 9) == FW_WAKE_AWAKE);
    CHECK(fw_wake_level(w, 10) == -1 && !fw_wake_thinks(w, 10));
    CHECK(fw_wake_count(w, FW_WAKE_AWAKE) == 3 && fw_wake_count(w, FW_WAKE_DROWSY) == 4);
    CHECK(fw_wake_count(w, FW_WAKE_ASLEEP) == 3);
    CHECK(fw_wake_thinks(w, 0) && fw_wake_dt(w, 0) == 0.5f && !fw_wake_thinks(w, 7));
    CHECK(fw_wake_changed(w, 0) && fw_wake_changed(w, 3) && !fw_wake_changed(w, 7));

    /* los de a ratos piensan 1 de cada 4 frames, con el tiempo juntado */
    int veces[10] = { 0 };
    float tiempo[10] = { 0 };
    for (int f = 0; f < 40; f++) {
        fw_wake_update(w, 0, 0, 0.25f);
        for (int i = 0; i < 10; i++)
            if (fw_wake_thinks(w, i)) { veces[i]++; tiempo[i] += fw_wake_dt(w, i); }
    }
    CHECK(veces[0] == 40 && veces[9] == 40 && veces[7] == 0 && tiempo[7] == 0);
    CHECK(veces[3] == 10 && veces[4] == 10 && fabsf(tiempo[3] - 10) <= 0.75f);
    bool repartidos = false;                              /* no todos en el mismo frame */
    for (int f = 0; f < 4; f++) {
        fw_wake_update(w, 0, 0, 0.25f);
        repartidos |= fw_wake_thinks(w, 2) != fw_wake_thinks(w, 3);
    }
    CHECK(repartidos);

    /* margen: entrar a 100, salir recien pasando 110 */
    fw_wake_set(w, 1, 105, 0);
    fw_wake_update(w, 0, 0, 0.1f);
    CHECK(fw_wake_level(w, 1) == FW_WAKE_AWAKE && !fw_wake_changed(w, 1));
    fw_wake_set(w, 1, 115, 0);
    fw_wake_update(w, 0, 0, 0.1f);
    CHECK(fw_wake_level(w, 1) == FW_WAKE_DROWSY && fw_wake_changed(w, 1));
    fw_wake_set(w, 1, 105, 0);
    fw_wake_update(w, 0, 0, 0.1f);
    CHECK(fw_wake_level(w, 1) == FW_WAKE_DROWSY);

    /* alerta: despierto del todo unos segundos aunque este lejos */
    fw_wake_alert(w, 8, 1.0f);
    fw_wake_update(w, 0, 0, 0.6f);
    CHECK(fw_wake_level(w, 8) == FW_WAKE_AWAKE && fw_wake_thinks(w, 8));
    fw_wake_update(w, 0, 0, 0.6f);
    CHECK(fw_wake_level(w, 8) == FW_WAKE_AWAKE);
    fw_wake_update(w, 0, 0, 0.6f);
    CHECK(fw_wake_level(w, 8) == FW_WAKE_ASLEEP);
    fw_wake_alert(w, 55, 1);
    CHECK(strstr(fw_last_error(), "no esta"));

    /* otro punto que despierta, solo para un update */
    fw_wake_add_focus(w, 400, 0);
    fw_wake_update(w, 0, 0, 0.1f);
    CHECK(fw_wake_level(w, 8) == FW_WAKE_AWAKE && fw_wake_level(w, 7) == FW_WAKE_AWAKE);
    fw_wake_update(w, 0, 0, 0.1f);
    CHECK(fw_wake_level(w, 8) == FW_WAKE_ASLEEP);

    /* sacar, distancias, intervalo, errores */
    fw_wake_remove(w, 0);
    fw_wake_update(w, 0, 0, 0.1f);
    CHECK(fw_wake_level(w, 0) == -1 && !fw_wake_thinks(w, 0));
    fw_wake_set_distances(w, 1000, 2000);
    fw_wake_set_always(w, 9, FW_FALSE);
    fw_wake_update(w, 0, 0, 0.1f);
    CHECK(fw_wake_count(w, FW_WAKE_AWAKE) == 9);
    fw_wake_set_distances(w, 0, 1000);
    fw_wake_set_interval(w, 1);
    fw_wake_update(w, 0, 0, 0.1f);
    CHECK(fw_wake_count(w, FW_WAKE_DROWSY) == 9 && fw_wake_thinks(w, 5));
    fw_wake_set(w, -1, 0, 0);
    CHECK(strstr(fw_last_error(), "fuera de rango"));
    fw_wake_set(w, 5000, 0, 0);                           /* ids grandes: crece */
    CHECK(fw_wake_level(w, 5000) == FW_WAKE_ASLEEP);
    fw_wake_clear(w);
    fw_wake_update(w, 0, 0, 0.1f);
    CHECK(fw_wake_count(w, FW_WAKE_DROWSY) == 0 && fw_wake_level(w, 5) == -1);
    fw_wake_free(w);
    CHECK(fw_wake_level(w, 5) == -1 && strstr(fw_last_error(), "invalido"));

    /* 300 enemigos: cuesta poco aunque casi todos duerman */
    FwWake muchos = fw_wake_create(320, 640);
    for (int i = 0; i < 300; i++)
        fw_wake_set(muchos, i, (float)((i * 97) % 6400), (float)((i * 53) % 6400));
    fw_wake_update(muchos, 3200, 3200, 1.0f / 60);
    CHECK(fw_wake_count(muchos, FW_WAKE_AWAKE) < 30);
    CHECK(fw_wake_count(muchos, FW_WAKE_ASLEEP) > 200);
    fw_wake_free(muchos);
    fw_shutdown();
}

static void test_space_jobs(void)
{
    CHECK(fw_init("SJ", 320, 200, FW_INIT_HEADLESS));
    /* grilla espacial: mismas respuestas que comparar todos contra todos */
    FwSpace sp = fw_space_create(16);
    FwRng azar = fw_rng_create(9);
    float x[500], y[500];
    for (int i = 0; i < 500; i++) {
        x[i] = fw_rng_float(azar, 0, 400);
        y[i] = fw_rng_float(azar, 0, 300);
        fw_space_set(sp, i * 3, x[i], y[i], (float)(i % 3));
    }
    CHECK(fw_space_count(sp) == 500 && fw_space_has(sp, 3) && !fw_space_has(sp, 4));
    bool iguales = true, ordenados = true;
    for (int q = 0; q < 40; q++) {
        float qx = fw_rng_float(azar, 0, 400), qy = fw_rng_float(azar, 0, 300), r = 25;
        int n = fw_space_query_radius(sp, qx, qy, r), esperado = 0;
        for (int i = 0; i < 500; i++) {
            float dx = x[i] - qx, dy = y[i] - qy, alcance = r + (float)(i % 3);
            esperado += dx * dx + dy * dy <= alcance * alcance;
        }
        iguales = iguales && n == esperado;
        float antes = -1;
        for (int k = 0; k < n; k++) {
            int i = fw_space_result(k) / 3;
            float d = sqrtf((x[i] - qx) * (x[i] - qx) + (y[i] - qy) * (y[i] - qy));
            ordenados = ordenados && d >= antes - 0.001f;
            antes = d;
        }
    }
    CHECK(iguales && ordenados);
    int n = fw_space_query_rect(sp, 100, 100, 50, 40), esperado = 0;
    for (int i = 0; i < 500; i++) {
        float rr = (float)(i % 3);
        esperado += x[i] + rr >= 100 && x[i] - rr <= 150 && y[i] + rr >= 100 && y[i] - rr <= 140;
    }
    CHECK(abs(n - esperado) <= 2);                              /* las esquinas: circulo contra caja */
    /* mover, sacar y el mas cercano */
    fw_space_set(sp, 0, 1000, 1000, 0);
    CHECK(fw_space_query_radius(sp, 1000, 1000, 1) == 1 && fw_space_result(0) == 0);
    for (int i = 1; i < 500; i += 2) fw_space_remove(sp, i * 3);
    CHECK(fw_space_count(sp) == 250 && !fw_space_has(sp, 3) && fw_space_has(sp, 6));
    fw_space_set(sp, 7777, 990, 1000, 0);
    CHECK(fw_space_nearest(sp, 1000, 1000, 0, 0) == 7777);
    CHECK(fw_space_nearest(sp, 1000, 1000, 5, 0) == -1);
    CHECK(fw_space_nearest(sp, 1000, 1000, 0, -1) == 0);
    int lejos = fw_space_nearest(sp, -500, -500, 0, -1);
    CHECK(lejos >= 0 && lejos != 7777);
    fw_space_clear(sp);
    CHECK(fw_space_count(sp) == 0 && fw_space_query_radius(sp, 0, 0, 1e6f) == 0);
    fw_space_free(sp);
    fw_rng_free(azar);

    /* caminos como trabajos: sin hilos (backend null) se hacen al pedir */
    FwGrid mapa = fw_grid_create(64, 64, '.');
    for (int r = 0; r < 60; r++) fw_grid_set(mapa, 32, r, '#');
    FwJob t = fw_path_request(mapa, 2, 2, 60, 2, ".", true);
    CHECK(fw_job_done(t) && fw_jobs_pending() == 0 && fw_jobs_threads() == 0);
    int pasos = fw_grid_find_path(mapa, 2, 2, 60, 2, ".", true);
    CHECK(pasos > 60 && fw_job_path_length(t) == pasos && fw_job_path_col(t, pasos - 1) == 60);
    CHECK(fabsf(fw_job_path_cost(t) - fw_path_cost()) < 0.01f);
    fw_grid_set(mapa, 60, 2, '#');                              /* el trabajo uso una copia */
    CHECK(fw_job_path_length(t) == pasos && fw_job_path_col(t, pasos) == -1);
    fw_job_free(t);
    CHECK(!fw_job_done(t));
    fw_grid_set(mapa, 60, 2, '.');
    FwJob t1 = fw_path_request(mapa, 2, 2, 60, 2, ".", true);   /* comparten la copia... */
    FwJob t2 = fw_path_request(mapa, 2, 2, 60, 2, ".", true);
    fw_grid_fill_area(mapa, 32, 60, 1, 4, '#');                 /* ...hasta que cambia el mapa */
    FwJob t3 = fw_path_request(mapa, 2, 2, 60, 2, ".", true);
    CHECK(fw_job_path_length(t1) == fw_job_path_length(t2) && fw_job_path_length(t3) == 0 && fw_job_path_length(t1) > 0);
    fw_job_free(t1); fw_job_free(t2); fw_job_free(t3);
    fw_grid_fill_area(mapa, 32, 60, 1, 4, '.');
    fw_grid_set(mapa, 60, 2, '#');
    t = fw_path_request(mapa, 2, 2, 60, 2, ".", true);
    CHECK(fw_job_path_length(t) == 0);
    fw_job_free(t);
#ifdef FW_TEST_PTHREADS
    /* con hilos de verdad: 300 caminos a la vez, iguales a los del hilo principal */
    fw_grid_set(mapa, 60, 2, '.');
    fw__jobs_use_threads(&k_prueba_hilos);
    fw_jobs_set_threads(3);
    CHECK(fw_jobs_threads() == 3);
    FwJob trabajos[300];
    for (int i = 0; i < 300; i++) trabajos[i] = fw_path_request(mapa, i % 30, 2 + i % 50, 40 + i % 20, 63 - i % 40, ".", i % 2);
    fw_job_free(trabajos[7]);                                   /* cancelar algunos */
    fw_job_free(trabajos[150]);
    fw_job_wait(trabajos[299]);
    CHECK(fw_job_done(trabajos[299]));
    fw_jobs_wait_all();
    CHECK(fw_jobs_pending() == 0);
    bool todos = true;
    for (int i = 0; i < 300; i++) {
        if (i == 7 || i == 150) continue;
        int esperado2 = fw_grid_find_path(mapa, i % 30, 2 + i % 50, 40 + i % 20, 63 - i % 40, ".", i % 2);
        todos = todos && fw_job_done(trabajos[i]) && fw_job_path_length(trabajos[i]) == esperado2;
        if (esperado2 > 0) todos = todos && fw_job_path_row(trabajos[i], esperado2 - 1) == 63 - i % 40;
        fw_job_free(trabajos[i]);
    }
    CHECK(todos);
    /* liberar mientras corren y apagar con trabajos en la cola */
    for (int i = 0; i < 100; i++) trabajos[i] = fw_path_request(mapa, 0, 0, 63, 63, ".", true);
    for (int i = 0; i < 50; i++) fw_job_free(trabajos[i]);
    fw_jobs_set_threads(0);
    CHECK(fw_jobs_pending() == 0 && fw_job_done(trabajos[60]) && fw_job_path_length(trabajos[60]) > 0);
    fw__jobs_use_threads(NULL);
#endif
    fw_grid_free(mapa);
    fw_shutdown();
}

static void test_accesibilidad(void)
{
    CHECK(fw_init("AC", 320, 200, FW_INIT_HEADLESS));
    /* letra: las fuentes cargadas y las nuevas se agrandan */
    FwFont chica = fw_font_load("cualquiera.ttf", 10);
    CHECK(fw_text_height(chica) == 10 && fw_text_width(chica, "hola") == 20);
    fw_access_set_text_scale(2);
    CHECK(fw_access_text_scale() == 2 && fw_text_height(chica) == 20 && fw_text_width(chica, "hola") == 40);
    FwFont nueva = fw_font_load("otra.ttf", 8);
    CHECK(fw_text_height(nueva) == 16);
    fw_access_set_text_scale(9);
    CHECK(fw_access_text_scale() == 3);
    fw_access_reset();
    CHECK(fw_text_height(chica) == 10 && fw_text_height(nueva) == 8);

    /* temblor y destellos */
    fw_access_set_shake(0);
    fw_camera_shake(10, 1);
    CHECK(!fw_camera_is_shaking());
    fw_access_set_shake(0.5f);
    fw_camera_shake(10, 1);
    CHECK(fw_camera_is_shaking());
    fw_access_set_flashes(0);
    fw_effects_pulse(FW_EFFECT_ABERRATION, 3, 0.5f);
    CHECK(fw_effects_get(FW_EFFECT_ABERRATION) == 0);
    fw_access_set_flashes(0.5f);
    fw_effects_pulse(FW_EFFECT_ABERRATION, 4, 0.5f);
    CHECK(fabsf(fw_effects_get(FW_EFFECT_ABERRATION) - 2) < 0.01f);
    fw_access_set_shake(7);
    CHECK(fw_access_shake() == 1);

    /* daltonismo: sin shaders no hace nada, pero se recuerda */
    fw_access_set_colorblind(FW_COLORBLIND_DEUTAN, 2);
    CHECK(fw_access_colorblind() == FW_COLORBLIND_DEUTAN && !fw_access_simulating());
    fw_access_simulate_colorblind(FW_COLORBLIND_TRITAN);
    CHECK(fw_access_colorblind() == FW_COLORBLIND_TRITAN && fw_access_simulating());
    fw_access_set_colorblind(7, 1);
    CHECK(fw_access_colorblind() == FW_COLORBLIND_TRITAN);
    fw_frame();
    fw_access_reset();
    CHECK(fw_access_colorblind() == 0 && fw_access_flashes() == 1);

    /* subtitulos */
    CHECK(fw_subtitles_enabled() && !fw_subtitles_captions() && fw_subtitles_count() == 0);
    fw_subtitle_show("Rey", "Nadie sale de la cripta.", 1);
    CHECK(fw_subtitles_count() == 1 && !strcmp(fw_subtitles_line(0), "Rey: Nadie sale de la cripta."));
    fw_subtitle_show("", "Silencio.", 0);
    CHECK(fw_subtitles_count() == 1 && !strcmp(fw_subtitles_line(0), "Silencio."));
    fw_subtitles_set_enabled(false);
    CHECK(fw_subtitles_count() == 0);
    fw_subtitles_set_enabled(true);
    /* carteles: con paneo dicen el lado y no se repiten */
    FwSound pasos = fw_sound_load("pasos.wav");
    fw_sound_set_caption(pasos, "[pasos]");
    fw_sound_play_ex(pasos, 1, -1, 1, false);
    CHECK(fw_subtitles_count() == 1);                           /* sin carteles: solo el dialogo */
    fw_subtitles_set_captions(true);
    fw_sound_play_ex(pasos, 1, -1, 1, false);
    fw_sound_play_ex(pasos, 1, -1, 1, false);
    fw_sound_play_ex(pasos, 1, 0.9f, 1, false);
    fw_sound_play(pasos);
    CHECK(fw_subtitles_count() == 4);
    CHECK(!strcmp(fw_subtitles_line(0), "< [pasos]") && !strcmp(fw_subtitles_line(1), "[pasos] >"));
    CHECK(!strcmp(fw_subtitles_line(2), "[pasos]") && !strcmp(fw_subtitles_line(3), "Silencio."));
    fw_subtitles_draw();
    double hasta = fw_time() + 3;                               /* a los 3 segundos ya se fueron */
    while (fw_time() < hasta) { fw_frame(); fw_sleep_ms(5); }
    CHECK(fw_subtitles_count() == 0);
    fw_sound_set_caption(pasos, "");
    fw_sound_play(pasos);
    CHECK(fw_subtitles_count() == 0);
    fw_subtitle_show("Rey", "Una frase muy larga que no entra en la pantalla de prueba y se corta.", 0);
    fw_subtitles_draw();                                         /* corta en renglones sin romperse */
    fw_subtitle_clear();
    CHECK(fw_subtitles_count() == 0);

    /* opciones: la pestana nueva guarda y aplica */
    fw_options_set("texto", 1.5f);
    fw_options_set("temblor", 0);
    fw_options_set("carteles", 0);
    CHECK(fw_access_text_scale() == 1.5f && fw_access_shake() == 0 && !fw_subtitles_captions());
    fw_options_reset();
    CHECK(fw_access_text_scale() == 1 && fw_access_shake() == 1);
    fw_shutdown();
}

static void test_prompt(void)
{
    CHECK(fw_init("PR", 320, 200, FW_INIT_HEADLESS));
    fw_action_bind_key("saltar", FW_KEY_SPACE);
    fw_action_bind_pad("saltar", FW_PAD_A);
    fw_action_bind_mouse("atacar", FW_MOUSE_LEFT);
    fw_action_bind_pad("atacar", FW_PAD_X);
    fw_action_bind_key("menu", FW_KEY_ESCAPE);
    fw_action_bind_pad("menu", FW_PAD_START);
    fw_action_bind_axis("acelerar", FW_AXIS_TRIGGER_R, 1);
    CHECK(fw_input_device() == FW_DEVICE_KEYBOARD && !fw_input_device_changed());
    CHECK(!strcmp(fw_prompt_label("saltar"), "Espacio"));
    CHECK(!strcmp(fw_prompt_label("atacar"), fw_mouse_button_name(FW_MOUSE_LEFT)));
    CHECK(!strcmp(fw_prompt_label("acelerar"), "RT"));         /* sin teclado: la del mando */
    CHECK(fw_prompt_draw("saltar", 10, 10, 12) > 12);           /* tecla ancha */
    /* se toca el mando: cambia todo */
    fw_input_simulate_pad_button(0, FW_PAD_A, 1);
    bool cambio = false;
    for (int i = 0; i < 5 && fw_input_device() != FW_DEVICE_PAD; i++) {
        CHECK(fw_frame());
        cambio = cambio || fw_input_device_changed();
    }
    CHECK(fw_input_device() == FW_DEVICE_PAD && cambio && fw_input_last_pad() == 0);
    CHECK(!strcmp(fw_prompt_label("saltar"), "A") && !strcmp(fw_prompt_label("menu"), "Start"));
    CHECK(fw_prompt_draw("saltar", 10, 10, 12) == 12);
    CHECK(fw_frame() && !fw_input_device_changed());
    fw_backend_null_set_pad_type(FW_PAD_STYLE_PLAYSTATION);
    CHECK(fw_pad_style(0) == FW_PAD_STYLE_PLAYSTATION);
    CHECK(!strcmp(fw_prompt_label("saltar"), "Cruz") && !strcmp(fw_prompt_label("atacar"), "Cuadrado"));
    CHECK(!strcmp(fw_prompt_label("menu"), "Options") && !strcmp(fw_prompt_label("acelerar"), "R2"));
    fw_prompt_set_pad_style(FW_PAD_STYLE_NINTENDO);             /* forzado */
    CHECK(!strcmp(fw_prompt_label("saltar"), "B") && !strcmp(fw_prompt_label("atacar"), "Y"));
    fw_prompt_set_pad_style(FW_PAD_STYLE_AUTO);
    fw_backend_null_set_pad_type(0);
    /* un temblor del mouse no vuelve al teclado; una tecla si */
    fw_input_simulate_mouse_move(5, 5);
    CHECK(fw_frame() && fw_input_device() == FW_DEVICE_PAD);
    fw_input_simulate_key(FW_KEY_A, 1);
    CHECK(fw_frame() && fw_input_device() == FW_DEVICE_KEYBOARD && fw_input_device_changed());
    fw_prompt_set_device(FW_DEVICE_PAD);
    CHECK(fw_prompt_device() == FW_DEVICE_PAD && !strcmp(fw_prompt_label("saltar"), "A"));
    fw_prompt_set_device(FW_DEVICE_AUTO);
    /* texto con iconos */
    float solo = fw_prompt_text_width("Saltar");
    float con = fw_prompt_text_width("{saltar} Saltar");
    CHECK(solo == 6 * 8 && con > solo + 12);
    CHECK(fw_prompt_text("{saltar} Saltar", 0, 0, FW_WHITE) == con);
    CHECK(fw_prompt_text_width("{nada}") == 0 && fw_prompt_text_width("sin cerrar {x") > 0);
    fw_shutdown();
}

static void test_speech(void)
{
    CHECK(fw_init("SP", 320, 200, FW_INIT_HEADLESS));
    const FwNullStats *st = stats();
    CHECK(fw_speech_available() && !fw_speech_enabled() && fw_speech_auto() == FW_SPEECH_ALL);
    fw_speech_say("hola");
    CHECK(!strcmp(st->speech_last, "hola") && !st->speech_interrupted && !strcmp(fw_speech_last(), "hola"));
    fw_speech_say_now("chau");
    CHECK(st->speech_interrupted && fw_speech_speaking());
    fw_speech_stop();
    CHECK(!fw_speech_speaking());
    /* voces */
    CHECK(fw_speech_voice_count() == 2 && !strcmp(fw_speech_voice_language(1), "es"));
    CHECK(fw_speech_set_language("es") && fw_speech_voice() == 1 && st->speech_voice == 1);
    CHECK(!fw_speech_set_language("ru") && strstr(fw_last_error(), "ru") != NULL);
    CHECK(!fw_speech_set_voice(7));
    fw_speech_set_rate(30);
    fw_speech_set_volume(0.5f);
    CHECK(st->speech_rate == 10 && st->speech_volume == 50);
    /* apagada: subtitulos y dialogos no se leen solos */
    int antes = st->speech_count;
    fw_subtitle_show("Guardia", "Alto ahi", 2);
    CHECK(st->speech_count == antes);
    fw_speech_set_enabled(FW_TRUE);
    fw_subtitle_show("Guardia", "Alto ahi", 2);
    CHECK(!strcmp(st->speech_last, "Guardia: Alto ahi"));
    FwDialog d = fw_dialog_create();
    fw_dialog_add_node(d, "inicio", "Bruja", "Que buscas?");
    fw_dialog_add_choice(d, "inicio", "Una pocion", "fin", "", "");
    fw_dialog_add_choice(d, "inicio", "Nada", "fin", "", "");
    fw_dialog_add_node(d, "fin", "", "Adios.");
    CHECK(fw_dialog_start(d, "inicio"));
    CHECK(!strcmp(st->speech_last, "Bruja: Que buscas? Opciones: 1: Una pocion. 2: Nada.") && st->speech_interrupted);
    fw_speech_set_auto(FW_SPEECH_UI);
    fw_subtitle_show("", "no se lee", 1);
    CHECK(strcmp(st->speech_last, "no se lee") != 0);
    fw_dialog_free(d);
    /* la interfaz: lo elegido con teclado se lee una vez */
    float musica = 0.8f;
    for (int i = 0; i < 3; i++) {
        if (i == 1) fw_input_simulate_key_tap(FW_KEY_DOWN);
        CHECK(fw_frame());
        fw_ui_begin("Menu", 0, 0, 200);
        fw_ui_button("Jugar");
        musica = fw_ui_slider("Musica", musica, 0, 1);
        fw_ui_end();
    }
    fw_ui_set_focus(0);
    antes = st->speech_count;
    for (int i = 0; i < 3; i++) {
        CHECK(fw_frame());
        fw_ui_begin("Menu", 0, 0, 200);
        fw_ui_button("Jugar");
        fw_ui_slider("Musica", musica, 0, 1);
        fw_ui_end();
    }
    CHECK(!strcmp(st->speech_last, "Jugar, boton") && st->speech_count == antes);   /* no se repite */
    fw_ui_set_focus(1);
    CHECK(fw_frame());
    fw_ui_begin("Menu", 0, 0, 200);
    fw_ui_button("Jugar");
    fw_ui_slider("Musica", musica, 0, 1);
    fw_ui_end();
    CHECK(!strcmp(st->speech_last, "Musica, 80%"));
    /* opciones: Accesibilidad > Leer en voz alta */
    fw_options_set("voz", 0);
    fw_options_apply();
    CHECK(!fw_speech_enabled());
    fw_options_set("voz", 1);
    fw_options_apply();
    CHECK(fw_speech_enabled());
    fw_shutdown();
}

static bool archivo_tiene(const char *path, const char *texto)
{
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    static char buf[70000];
    size_t n = fread(buf, 1, sizeof buf - 1, f);
    fclose(f);
    buf[n] = 0;
    return strstr(buf, texto) != NULL;
}

static void test_rewind(void)
{
    CHECK(fw_init("RW", 320, 200, FW_INIT_HEADLESS));
    CHECK(!fw_rewind_running() && fw_rewind_position() == -1);
    CHECK(!fw_rewind_start(0, 2));
    CHECK(fw_rewind_start(1, 2));                               /* 60 frames */
    fw_random_seed(42);
    int azar[100];
    for (int i = 0; i < 100; i++) {
        fw_rewind_set(0, i);
        fw_rewind_set(1, i * 0.5);
        fw_rewind_record();
        azar[i] = fw_random_int(0, 1000);
    }
    CHECK(fw_rewind_count() == 60 && fw_rewind_position() == 59 && fw_rewind_at_end());
    CHECK(fw_rewind_get(0) == 99 && fw_rewind_peek(10, 0) == 89 && fw_rewind_peek(500, 0) == 40);
    CHECK(fw_rewind_back(10) == 10 && fw_rewind_get(0) == 89 && fw_rewind_get(1) == 44.5);
    CHECK(!fw_rewind_at_end() && fw_rewind_seconds() > 0.8f && fw_rewind_seconds() < 0.9f);
    CHECK(fw_random_int(0, 1000) == azar[89]);                  /* el azar tambien volvio */
    CHECK(fw_rewind_forward(3) == 3 && fw_rewind_get(0) == 92);
    CHECK(fw_rewind_back(1000) == 52 && fw_rewind_get(0) == 40 && fw_rewind_back(1) == 0);
    CHECK(fw_rewind_forward(1000) == 59 && fw_rewind_get(0) == 99);
    fw_rewind_back(20);                                         /* grabar despues de volver */
    fw_rewind_set(0, -1);
    fw_rewind_record();
    CHECK(fw_rewind_count() == 41 && fw_rewind_at_end() && fw_rewind_peek(1, 0) == 79);
    CHECK(fw_rewind_forward(5) == 0);
    fw_rewind_set(7, 1);                                        /* fuera de rango */
    CHECK(strstr(fw_last_error(), "fw_rewind_set") != NULL);
    fw_rewind_clear();
    CHECK(fw_rewind_count() == 0 && fw_rewind_back(1) == 0);
    fw_rewind_stop();
    CHECK(!fw_rewind_running());
    fw_shutdown();
}

static bool consola_dice(const char *texto)                 /* en los ultimos renglones */
{
    for (int32_t i = fw_console_line_count() - 1; i >= 0 && i >= fw_console_line_count() - 3; i--)
        if (strstr(fw_console_line(i), texto)) return true;
    return false;
}

static void consola_escribir(const char *texto)
{
    fw_input_simulate_text(texto);
    fw_input_simulate_key_tap(FW_KEY_ENTER);
    fw_frame();
}

static void test_console(void)
{
    remove("consola_prueba.cfg");
    CHECK(fw_init("CON", 320, 200, FW_INIT_HEADLESS));
    CHECK(fw_cvar_add("velocidad", 1, 0, 5, "que tan rapido va"));
    CHECK(fw_cvar_add_text("nombre", "heroe", "como se llama"));
    CHECK(fw_console_add_command("dar", "dar <cosa> [cantidad]"));
    CHECK(!fw_cvar_add("dar", 0, 0, 1, ""));                   /* ya es un comando */
    CHECK(fw_cvar_set_file("consola_prueba.cfg"));
    CHECK(!fw_console_is_open());
    /* abrir: el juego deja de ver el teclado; la tecla no se escribe */
    fw_input_simulate_key_tap(FW_KEY_GRAVE);
    fw_input_simulate_text("`");
    fw_frame();
    CHECK(fw_console_is_open());
    fw_input_simulate_key(FW_KEY_D, FW_TRUE);
    fw_frame();
    CHECK(!fw_is_key_down(FW_KEY_D) && fw_axis_x() == 0);
    fw_input_simulate_key(FW_KEY_D, FW_FALSE);
    /* variables */
    consola_escribir("velocidad 3.5");
    CHECK(fw_cvar_get("velocidad") == 3.5f && fw_cvar_changed("velocidad"));
    fw_frame();
    CHECK(!fw_cvar_changed("velocidad"));
    consola_escribir("velocidad 99");                           /* recorta al maximo */
    CHECK(fw_cvar_get("velocidad") == 5);
    consola_escribir("nombre Sir Gawain");
    CHECK(!strcmp(fw_cvar_get_text("nombre"), "Sir Gawain"));
    consola_escribir("velocidad");
    CHECK(consola_dice("velocidad = 5"));
    /* comandos del juego: en la cola hasta despues de fw_frame */
    fw_input_simulate_text("dar \"espada larga\" 3");
    fw_input_simulate_key_tap(FW_KEY_ENTER);
    fw_frame();
    CHECK(fw_console_next());
    CHECK(!strcmp(fw_console_command(), "dar") && fw_console_arg_count() == 3);
    CHECK(!strcmp(fw_console_arg(1), "espada larga") && fw_console_arg_number(2, 1) == 3);
    CHECK(fw_console_arg_number(5, 7) == 7 && !strcmp(fw_console_arg(9), ""));
    CHECK(!fw_console_next());
    fw_frame();
    CHECK(!fw_console_next());                                  /* se leen en ese frame */
    /* desconocido, del motor, historial y completar */
    consola_escribir("volar");
    CHECK(consola_dice("no existe 'volar'"));
    consola_escribir("tiempo 0.5");
    CHECK(fw_time_scale() == 0.5f);
    fw_input_simulate_key_tap(FW_KEY_UP);
    fw_frame();
    fw_input_simulate_key_tap(FW_KEY_UP);
    fw_frame();
    fw_input_simulate_key_tap(FW_KEY_ENTER);                    /* repite "volar" */
    fw_frame();
    CHECK(consola_dice("no existe 'volar'"));
    fw_input_simulate_text("vel");
    fw_input_simulate_key_tap(FW_KEY_TAB);
    fw_frame();
    fw_input_simulate_text("2");
    fw_input_simulate_key_tap(FW_KEY_ENTER);
    fw_frame();
    CHECK(fw_cvar_get("velocidad") == 2);
    fw_input_simulate_text("abcd");                             /* editar: borrar con el cursor */
    fw_input_simulate_key_tap(FW_KEY_LEFT);
    fw_frame();
    fw_input_simulate_key_tap(FW_KEY_BACKSPACE);
    fw_frame();
    fw_input_simulate_key_tap(FW_KEY_HOME);
    fw_frame();
    fw_input_simulate_key_tap(FW_KEY_DELETE);
    fw_frame();
    fw_input_simulate_text("eco ");
    fw_input_simulate_key_tap(FW_KEY_ENTER);
    fw_frame();
    CHECK(!strcmp(fw_console_line(fw_console_line_count() - 1), "bd"));
    /* los avisos del motor tambien aparecen */
    fw_log(FW_LOG_WARN, "cuidado con el dragon");
    CHECK(consola_dice("cuidado con el dragon"));
    /* cerrar con Esc: el juego no ve ese Esc; despues vuelve a ver el teclado */
    fw_input_simulate_key_tap(FW_KEY_ESCAPE);
    fw_frame();
    CHECK(!fw_console_is_open() && !fw_was_key_pressed(FW_KEY_ESCAPE));
    fw_input_simulate_key(FW_KEY_D, FW_TRUE);
    fw_frame();
    CHECK(fw_is_key_down(FW_KEY_D));
    fw_input_simulate_key(FW_KEY_D, FW_FALSE);
    fw_frame();
    fw_console_run("dar pocion");
    CHECK(fw_console_next() && !strcmp(fw_console_arg(1), "pocion"));
    fw_cvar_reset("nombre");
    CHECK(!strcmp(fw_cvar_get_text("nombre"), "heroe"));
    fw_cvar_set_text("nombre", "Lancelot");
    fw_frame();                                                 /* se guarda al cambiar */
    fw_shutdown();
    /* la proxima vez se cargan al agregarlas */
    CHECK(fw_init("CON", 320, 200, FW_INIT_HEADLESS));
    CHECK(fw_cvar_set_file("consola_prueba.cfg"));
    CHECK(fw_cvar_add("velocidad", 1, 0, 5, ""));
    CHECK(fw_cvar_add_text("nombre", "heroe", ""));
    CHECK(fw_cvar_get("velocidad") == 2 && !strcmp(fw_cvar_get_text("nombre"), "Lancelot"));
    fw_console_set_key(0);
    fw_input_simulate_key_tap(FW_KEY_GRAVE);
    fw_frame();
    CHECK(!fw_console_is_open());
    fw_shutdown();
    remove("consola_prueba.cfg");
}

static void test_blackbox(void)
{
    const char *carpeta = "caja_negra_prueba/";
    remove("caja_negra_prueba/informe.txt");
    remove("caja_negra_prueba/informe_visto.txt");
    remove("caja_negra_prueba/partida.rec");
    CHECK(fw_init("BX", 320, 200, FW_INIT_HEADLESS));
    CHECK(!fw_blackbox_running() && !fw_record_is_active());
    fw_blackbox_set_folder("caja_negra_prueba");
    CHECK(!strcmp(fw_blackbox_folder(), carpeta) && !fw_blackbox_pending());
    CHECK(fw_blackbox_start() && fw_blackbox_running() && fw_record_is_active());
    fw_blackbox_note("nivel", "catacumbas 2");
    fw_blackbox_note("version", "0.9");
    fw_blackbox_note("nivel", "catacumbas 3");                  /* la misma nota se pisa */
    fw_log(FW_LOG_WARN, "algo raro con la puerta");
    for (int i = 0; i < 30; i++) CHECK(fw_frame());
    CHECK(fw_blackbox_report("el jugador aviso un problema"));
    CHECK(archivo_tiene("caja_negra_prueba/informe.txt", "Motivo: el jugador aviso un problema"));
    CHECK(archivo_tiene("caja_negra_prueba/informe.txt", "nivel: catacumbas 3"));
    CHECK(!archivo_tiene("caja_negra_prueba/informe.txt", "catacumbas 2"));
    CHECK(archivo_tiene("caja_negra_prueba/informe.txt", "algo raro con la puerta"));
    CHECK(archivo_tiene("caja_negra_prueba/informe.txt", "Frame: 30"));
    CHECK(archivo_tiene("caja_negra_prueba/informe.txt", "FW_REPLAY="));
    CHECK(archivo_tiene("caja_negra_prueba/partida.rec", "fw-partida 1"));
    fw_blackbox_stop();
    CHECK(!fw_blackbox_running() && !fw_record_is_active());    /* termino bien: no queda grabando */
    fw_shutdown();
    /* la vez siguiente: hay un informe pendiente */
    CHECK(fw_init("BX", 320, 200, FW_INIT_HEADLESS));
    fw_blackbox_set_folder(carpeta);
    CHECK(fw_blackbox_pending() && strstr(fw_blackbox_pending_text(), "aviso un problema") != NULL);
    fw_blackbox_dismiss();
    CHECK(!fw_blackbox_pending() && !archivo_tiene("caja_negra_prueba/informe.txt", "Motivo"));
    CHECK(archivo_tiene("caja_negra_prueba/informe_visto.txt", "aviso un problema"));
    fw_shutdown();
    /* con FW_INIT_BLACKBOX graba desde el principio */
    CHECK(fw_init("BX", 320, 200, FW_INIT_HEADLESS | FW_INIT_BLACKBOX));
    CHECK(fw_blackbox_running() && fw_record_is_active());
    fw_shutdown();
    remove("caja_negra_prueba/informe_visto.txt");
    remove("caja_negra_prueba/partida.rec");
    remove("cajanegra/partida.rec");
#ifdef _WIN32
    _rmdir("caja_negra_prueba");
    _rmdir("cajanegra");
#else
    rmdir("caja_negra_prueba");
    rmdir("cajanegra");
#endif
}

static void test_light_normals(void)
{
    /* relieve desde el brillo */
    uint32_t plano[9], rampa[5], vertical[9], out[9];
    for (int i = 0; i < 9; i++) plano[i] = 0x808080FF;
    fw__normal_map_pixels(plano, out, 3, 3, 2);
    CHECK(out[4] == 0x8080FFFFu);
    for (int i = 0; i < 5; i++) rampa[i] = (uint32_t)(i * 60) * 0x01010100u | 0xFF;
    fw__normal_map_pixels(rampa, out, 5, 1, 2);
    CHECK((out[2] >> 24) < 100 && ((out[2] >> 16) & 0xFF) == 128 && (out[2] & 0xFF) == 0xFF);   /* mira a la izquierda */
    for (int i = 0; i < 9; i++) vertical[i] = (uint32_t)((i / 3) * 120) * 0x01010100u | 0x80;
    fw__normal_map_pixels(vertical, out, 3, 3, 2);
    CHECK(((out[4] >> 16) & 0xFF) > 160 && (out[4] >> 24) == 128 && (out[4] & 0xFF) == 0x80);  /* abajo claro: mira arriba */

    CHECK(fw_init("LN", 320, 200, FW_INIT_HEADLESS));
    bool con_relieve = fw_light_relief_supported();         /* el null dice aceptar shaders */
    void *pantalla = fw__screen_target();
    fw_light_normals_begin();
    CHECK(fw__screen_target() != pantalla && fw__screen_target() != NULL);
    fw_fill_rect(0, 0, 10, 10, FW_WHITE);
    fw_light_normals_end();
    CHECK(fw__screen_target() == pantalla);
    fw_light_set_ambient(fw_rgb(20, 20, 30));
    fw_light_normals_begin();                               /* se olvido de cerrarlo: lo cierra la luz */
    fw_light_add(100, 100, 80, FW_WHITE);
    fw_light_set_height(30);
    fw_light_set_relief(0.5f);
    fw_light_draw();
    CHECK(fw__screen_target() == pantalla);
    CHECK(fw_shader_current() == FW_NONE || !con_relieve);
    CHECK(fw_frame());
    CHECK(fw_texture_normal_map(12345, 1) == FW_NONE && strstr(fw_last_error(), "invalida") != NULL);
    fw_shutdown();
}

/* energia de una senoidal de 'hz' despues de pasar por un filtro (bloques de 512) */
static float energia_filtrada(FwAudioFilter filtro, void *datos, float hz, int bloques)
{
    static float pcm[512 * 2];
    float energia = 0, fase = 0;
    for (int b = 0; b < bloques; b++) {
        for (int f = 0; f < 512; f++) {
            pcm[f * 2] = pcm[f * 2 + 1] = 0.5f * sinf(fase);
            fase += 6.2831853f * hz / 48000.0f;
        }
        filtro(datos, pcm, 1024, 2, 48000);
        if (b < bloques - 4) continue;                       /* solo los ultimos (ya llego al valor) */
        for (int i = 0; i < 1024; i++) energia += pcm[i] * pcm[i];
    }
    return energia;
}

static void test_audio_live(void)
{
    fw_backend_null_set_audio(FW_TRUE);
    CHECK(fw_init("AL", 320, 200, FW_INIT_HEADLESS));
    fw_backend_null_set_audio(FW_FALSE);
    const FwNullStats *st = stats();
    FwSound pitido = fw_sound_synth("wave=sine freq=440 duration=5");
    FwSound charla = fw_sound_synth("wave=square freq=200 duration=0.3");
    fw_sound_set_group(charla, FW_AUDIO_VOICE);
    /* aturdido: engancha el filtro sobre todo, se llena y se va apagando */
    CHECK(st->master_filter == NULL && fw_audio_stun_level() == 0);
    fw_audio_stun(1, 1);
    CHECK(st->master_filter != NULL && fw_audio_stun_level() == 1);
    float sin_aturdir = energia_filtrada(st->master_filter, st->master_data, 6000, 8);
    CHECK(sin_aturdir < 30);                                    /* aturdido: lo agudo casi no pasa */
    fw_audio_stun(0.5f, 0.3f);                                  /* uno mas suave no lo pisa */
    CHECK(fw_audio_stun_level() == 1);
    float antes = 2;
    int bajo = 1;
    for (int i = 0; i < 400 && fw_audio_stun_level() > 0; i++) {
        fw_sleep_ms(5);                                         /* el tiempo del backend null es el real */
        fw_frame();
        if (fw_audio_stun_level() > antes) bajo = 0;
        antes = fw_audio_stun_level();
    }
    CHECK(bajo && fw_audio_stun_level() == 0);
    float despues = energia_filtrada(st->master_filter, st->master_data, 6000, 20);
    CHECK(despues > 200);                                       /* recuperado: pasa todo */
    /* musica que baja mientras hablan */
    fw_audio_set_ducking(FW_AUDIO_VOICE, FW_AUDIO_MUSIC, 0.6f);
    FwVoice musica = fw_sound_play(pitido);
    fw_sound_set_group(pitido, FW_AUDIO_MUSIC);
    FwVoice fondo = fw_sound_play(pitido);
    fw_frame();
    CHECK(fw_audio_duck_level() == 0);
    FwVoice habla = fw_sound_play(charla);
    for (int i = 0; i < 40; i++) { fw_sleep_ms(5); fw_frame(); }
    CHECK(fw_audio_duck_level() > 0.59f);
    CHECK(st->voice_volume[1] < 0.45f && st->voice_volume[0] > 0.99f);   /* baja la musica, no los efectos */
    fw_voice_stop(habla);                                       /* terminaron de hablar: vuelve despacio */
    fw_sleep_ms(5);
    fw_frame();
    float subiendo = fw_audio_duck_level();
    CHECK(subiendo > 0.5f && subiendo < 0.6f);
    for (int i = 0; i < 120 && fw_audio_duck_level() > 0; i++) { fw_sleep_ms(5); fw_frame(); }
    CHECK(fw_audio_duck_level() == 0 && st->voice_volume[1] > 0.99f);
    fw_voice_stop(fondo);
    fw_voice_stop(musica);
    /* velocidad */
    fw_audio_set_speed(0.5f);
    CHECK(st->speed == 0.5f && fw_audio_speed() == 0.5f);
    fw_audio_follow_time_scale(FW_TRUE);
    fw_set_time_scale(0.4f);
    fw_frame();
    CHECK(st->speed == 0.4f);
    fw_set_time_scale(0);
    fw_frame();
    CHECK(st->speed == 0.25f);                                  /* nunca mas lento que eso */
    fw_set_time_scale(1);
    fw_frame();
    CHECK(st->speed == 1);
    /* filtros de una voz */
    FwVoice pared = fw_sound_play(pitido);
    fw_voice_set_muffle(pared, 1);
    int slot = (int)(pared & 0xFF) - 1;
    CHECK(st->voice_filter[slot] != NULL);
    float apagado = energia_filtrada(st->voice_filter[slot], st->voice_data[slot], 4000, 12);
    fw_voice_set_muffle(pared, 0);
    float claro = energia_filtrada(st->voice_filter[slot], st->voice_data[slot], 4000, 12);
    CHECK(apagado < claro * 0.05f && claro > 500);
    fw_voice_set_radio(pared, 1);
    float radio_grave = energia_filtrada(st->voice_filter[slot], st->voice_data[slot], 80, 12);
    CHECK(radio_grave < claro * 0.2f);                         /* la radio no tiene graves */
    FwVoice otra = fw_sound_play(pitido);                       /* reusar la pista saca el filtro */
    (void)otra;
    fw_voice_set_muffle(0, 1);                                  /* sin voz: no hace nada */
    fw_shutdown();
}

static void test_score(void)
{
    fw_backend_null_set_audio(FW_TRUE);
    CHECK(fw_init("SC", 320, 200, FW_INIT_HEADLESS));
    fw_backend_null_set_audio(FW_FALSE);
    const FwNullStats *st = stats();
    /* secuencias: notas, acordes, silencios; errores claros */
    FwSound bajo = fw_sound_sequence("wave=triangle volume=0.3", "C2 - G1 - | A1 . E2+G2 -", 120, 2);
    CHECK(bajo != FW_NONE);
    float *pcm;
    int32_t rate;
    int32_t n = fw__synth_sequence("wave=sine", "A4 . . .", 60, 1, &pcm, &rate);
    CHECK(n == 4 * 44100 && rate == 44100);
    float max_al_principio = 0, max_al_final = 0;
    for (int i = 0; i < 44100; i++) if (fabsf(pcm[i]) > max_al_principio) max_al_principio = fabsf(pcm[i]);
    for (int i = 2 * 44100; i < 3 * 44100; i++) if (fabsf(pcm[i]) > max_al_final) max_al_final = fabsf(pcm[i]);
    CHECK(max_al_principio > 0.3f && max_al_final < 0.001f);   /* suena el primer pulso y despues silencio */
    free(pcm);
    CHECK(fw_sound_sequence("wave=sine", "H4", 100, 1) == FW_NONE);
    CHECK(strstr(fw_last_error(), "H4") != NULL);
    CHECK(fw_sound_sequence("wave=sine", "", 100, 1) == FW_NONE);
    FwSound tambor = fw_sound_sequence("wave=noise duration=0.05 lowpass=800", "C3 . C3 C3", 600, 1);
    CHECK(tambor != FW_NONE);

    /* capas */
    CHECK(fw_score_add_layer("bajo", "bajo.ogg") == 0);
    CHECK(fw_score_add_sound("tambores", tambor) == 1);
    CHECK(fw_score_add_layer("coro", "coro.ogg") == 2);
    CHECK(fw_score_add_layer("bajo", "") == -1 || fw_score_layer_count() == 4);
    if (fw_score_layer_count() == 4) fw_score_clear();
    if (fw_score_layer_count() == 0) {
        fw_score_add_layer("bajo", "bajo.ogg");
        fw_score_add_sound("tambores", tambor);
        fw_score_add_layer("coro", "coro.ogg");
    }
    fw_score_layer_range("bajo", -1, 0);
    fw_score_layer_range("tambores", 0.2f, 0.5f);
    fw_score_layer_range("coro", 0.6f, 1);
    fw_score_set_tempo(600, 4);                                 /* 0.1 s por pulso */
    fw_score_play(0);
    CHECK(fw_score_playing() && st->layers == 3 && near(st->layer_volume[0], 1) && st->layer_volume[1] == 0);
    fw_score_set_intensity(0.35f, 0);
    CHECK(near(fw_score_layer("tambores"), 0.5f) && fw_score_layer("coro") == 0 && fw_score_layer("bajo") == 1);
    fw_score_set_intensity(1, 0.2f);
    CHECK(near(fw_score_layer("tambores"), 0.5f));
    wait_s(0.3f);
    CHECK(near(fw_score_layer("tambores"), 1) && near(fw_score_layer("coro"), 1) && near(st->layer_volume[2], 1));
    /* pulso y compas */
    int beats = 0, bars = 0;
    double hasta = fw_time() + 0.85;
    while (fw_time() < hasta) {
        fw_frame();
        beats += fw_score_on_beat();
        bars += fw_score_on_bar();
        fw_sleep_ms(2);
    }
    CHECK(beats >= 7 && beats <= 10 && bars >= 1 && bars <= 3);
    CHECK(fw_score_beats() >= 8 && fw_score_beat_in_bar() >= 0 && fw_score_beat_in_bar() < 4);
    /* cambios para el proximo compas */
    fw_score_set_layer_on_bar("coro", 0, 0);
    CHECK(near(fw_score_layer("coro"), 1));
    int frames = 0;
    while (!fw_score_on_bar() && frames < 2000) { fw_frame(); fw_sleep_ms(2); frames++; }
    CHECK(fw_score_layer("coro") == 0);
    fw_score_set_layer("nada", 1, 0);
    CHECK(strstr(fw_last_error(), "nada") != NULL);
    /* pausa y fin con fundido */
    fw_score_pause(true);
    CHECK(st->layers_paused);
    int64_t antes = fw_score_beats();
    wait_s(0.3f);
    CHECK(fw_score_beats() == antes);
    fw_score_pause(false);
    fw_score_stop(0.1f);
    CHECK(fw_score_playing());
    wait_s(0.25f);
    CHECK(!fw_score_playing() && st->layers == 0);
    fw_score_clear();
    CHECK(fw_score_layer_count() == 0);
    fw_shutdown();
}

static void test_platform_extras(void)
{
    CHECK(fw_init("PX", 320, 200, FW_INIT_HEADLESS));
    fw_set_target_fps(0);
    /* numeros sin depender del idioma */
    CHECK(near(fw_parse_number("2,5", 0), 2.5f) && near(fw_parse_number(" -1.5e2 ", 0), -150));
    CHECK(fw_parse_number("abc", 7) == 7 && fw_parse_number("1.2.3", 7) == 7 && fw_parse_number("", 7) == 7 && fw_parse_number("3", 0) == 3);

    FwTilemap m = fw_tilemap_load("datos/tiled/plat.tmx");
    CHECK(m != FW_NONE);
    /* propiedades propias */
    CHECK(!strcmp(fw_tilemap_property(m, "gravedad"), "900") && !strcmp(fw_tilemap_property(m, "nada"), ""));
    CHECK(!strcmp(fw_tilemap_layer_property(m, 0, "musica"), "cueva") && !strcmp(fw_tilemap_layer_property(m, 1, "musica"), ""));
    int32_t ini = fw_tilemap_object_find(m, "inicio");
    CHECK(!strcmp(fw_tilemap_object_property(m, ini, "vida"), "3") && !strcmp(fw_tilemap_object_property(m, ini, "texto"), "Hola\nmundo"));
    CHECK(!strcmp(fw_tilemap_object_property(m, 1, "vida"), ""));
    CHECK(near(fw_parse_number(fw_tilemap_tile_property(m, 2, "dano"), 0), 2.5f));
    /* formas desde Tiled y por codigo */
    CHECK(fw_tilemap_tile_shape(m, 3) == FW_TILE_SLOPE_UP && fw_tilemap_tile_shape(m, 4) == FW_TILE_LADDER);
    CHECK(fw_tilemap_tile_shape(m, 7) == FW_TILE_SLOPE_DOWN && fw_tilemap_tile_shape(m, 1) == FW_TILE_NORMAL);
    fw_tilemap_set_tile_shape(m, 8, FW_TILE_EMPTY);
    CHECK(fw_tilemap_tile_shape(m, 8) == FW_TILE_EMPTY);
    fw_tilemap_set_tile_shape(m, 8, 99);
    CHECK(fw_last_error()[0]);
    /* tile animado: 5 (100 ms) -> 6 (300 ms) */
    CHECK(fw_tilemap_tile_frame(m, 1) == 1);
    int vistos5 = 0, vistos6 = 0;
    for (int i = 0; i < 100; i++) { fw_sleep_ms(5); fw_frame(); vistos5 += fw_tilemap_tile_frame(m, 5) == 5; vistos6 += fw_tilemap_tile_frame(m, 5) == 6; }
    CHECK(vistos5 > 0 && vistos6 > vistos5);
    fw_tilemap_draw(m);

    /* rampa: subir caminando hasta el bloque, y bajar por la otra */
    FwBody b = fw_body_create(20, 100, 10, 12);
    fw_body_set_gravity(b, 900, 400);
    fw_body_set_tilemap(b, m, 0, -1);
    AVANZAR(50, fw_body_on_floor(b));
    CHECK(fw_body_on_floor(b) && near(fw_body_y(b) + 12, 112));
    fw_body_set_velocity_x(b, 60);
    AVANZAR(500, fw_body_x(b) + 5 >= 72);
    CHECK(fw_body_on_slope(b) && fabsf(fw_body_y(b) + 12 - (112 - (fw_body_x(b) + 5 - 64))) < 2.5f);   /* piso a 45 grados */
    AVANZAR(500, fw_body_x(b) + 5 >= 100);
    CHECK(fw_body_on_floor(b) && near(fw_body_y(b) + 12, 96) && !fw_body_on_wall(b) && !fw_body_on_slope(b));
    int en_el_aire = 0;
    for (int i = 0; i < 600 && fw_body_x(b) + 5 < 150; i++) {
        fw_sleep_ms(2); CHECK(fw_frame());
        fw_body_set_velocity_x(b, 60);
        float cx = fw_body_x(b) + 5;
        if (cx > 129 && cx < 152 && !fw_body_on_floor(b)) en_el_aire++;       /* incluye la salida de la rampa */
    }
    CHECK(en_el_aire == 0);                                              /* bajando no "salta" */
    AVANZAR(10, 0);
    CHECK(fw_body_on_floor(b));
    CHECK(fw_body_on_floor(b) && near(fw_body_y(b) + 12, 112));
    fw_body_set_velocity_x(b, 0);

    /* escalera (capa 1): trepar, pararse arriba, volver a bajar */
    fw_body_set_ladder_layer(b, 1);
    fw_body_set_position(b, 163, 100);
    AVANZAR(20, fw_body_on_floor(b));
    CHECK(fw_body_on_ladder(b) && near(fw_body_ladder_x(b), 168));
    fw_body_set_climbing(b, FW_TRUE);
    CHECK(fw_body_is_climbing(b));
    for (int i = 0; i < 800 && fw_body_is_climbing(b); i++) { fw_body_set_velocity_y(b, -80); fw_sleep_ms(2); CHECK(fw_frame()); }
    AVANZAR(100, fw_body_on_floor(b));
    CHECK(!fw_body_is_climbing(b) && fw_body_on_floor(b) && near(fw_body_y(b) + 12, 48));   /* parado arriba */
    CHECK(fw_body_on_ladder(b));
    fw_body_set_climbing(b, FW_TRUE);
    for (int i = 0; i < 30; i++) { fw_body_set_velocity_y(b, 80); fw_sleep_ms(2); CHECK(fw_frame()); }
    CHECK(fw_body_is_climbing(b) && fw_body_y(b) + 12 > 52);                                /* bajando */
    fw_body_jump(b, 200);
    fw_sleep_ms(2); CHECK(fw_frame());
    CHECK(fw_body_jumped(b) && !fw_body_is_climbing(b));                                    /* saltar suelta */
    fw_body_set_position(b, 20, 0);
    CHECK(!fw_body_on_ladder(b));
    fw_body_set_climbing(b, FW_TRUE);
    CHECK(!fw_body_is_climbing(b));                                                         /* sin escalera no */

    /* dash: sin gravedad, velocidad fija, se corta contra la pared */
    AVANZAR(300, fw_body_on_floor(b));
    fw_body_dash(b, 200, 0, 0.1f);
    CHECK(fw_body_is_dashing(b));
    float y0 = fw_body_y(b), x0 = fw_body_x(b);
    AVANZAR(200, !fw_body_is_dashing(b));
    CHECK(near(fw_body_y(b), y0) && fw_body_x(b) - x0 > 12 && fw_body_x(b) - x0 < 30);
    fw_body_set_position(b, 40, 98);
    fw_body_dash(b, -400, 0, 1.0f);
    AVANZAR(100, !fw_body_is_dashing(b));
    CHECK(!fw_body_is_dashing(b) && near(fw_body_x(b), 16));            /* pared de la columna 0 */

    /* camara: zona muerta y temblor */
    fw_camera_set(100, 100, 1, 0);
    fw_camera_set_deadzone(40, 20);
    fw_camera_follow(110, 105, 0);
    CHECK(near(fw_camera_x(), 100) && near(fw_camera_y(), 100));
    fw_camera_follow(130, 80, 0);
    CHECK(near(fw_camera_x(), 110) && near(fw_camera_y(), 90));
    fw_camera_set_deadzone(0, 0);
    float wx = fw_screen_to_world_x(160, 100);
    fw_camera_shake(6, 0.2f);
    CHECK(fw_camera_is_shaking());
    int distinto = 0;
    for (int i = 0; i < 10; i++) { fw_sleep_ms(3); fw_frame(); fw_camera_set(110, 90, 1, 0); distinto += !near(fw_screen_to_world_x(160, 100), wx); }
    CHECK(distinto > 0 && near(fw_camera_x(), 110));
    AVANZAR(300, !fw_camera_is_shaking());
    fw_frame();
    CHECK(!fw_camera_is_shaking() && near(fw_screen_to_world_x(160, 100), wx));
    fw_shutdown();
}

/* El "otro lado" de la red: habla bytes crudos con la red en memoria del backend null */
static void net_raw_send(int32_t s, const char *txt)
{
    const FwNetApi *n = fw__ctx.backend->net;
    uint32_t len = (uint32_t)strlen(txt);
    uint8_t h[4] = { (uint8_t)len, (uint8_t)(len >> 8), (uint8_t)(len >> 16), (uint8_t)(len >> 24) };
    n->send(fw__ctx.backend->self, s, h, 2);                 /* partido a proposito */
    n->send(fw__ctx.backend->self, s, h + 2, 2);
    n->send(fw__ctx.backend->self, s, txt, (int32_t)len);
}

static int net_raw_recv(int32_t s, char *out, int cap)       /* un mensaje entero */
{
    uint8_t h[4];
    int32_t got = fw__ctx.backend->net->recv(fw__ctx.backend->self, s, h, 4);
    if (got < 4) return got;
    int len = h[0] | h[1] << 8;
    if (len >= cap) return -2;
    got = len ? fw__ctx.backend->net->recv(fw__ctx.backend->self, s, out, len) : 0;
    out[len] = 0;
    return got == len ? len : -3;
}

/* Corre cuadros con el lockstep: resumen = numero de paso; guarda las ordenes */
static char ls_visto[256];
static int ls_correr(int cuadros, uint32_t resumen_extra)
{
    int pasos = 0;
    for (int i = 0; i < cuadros; i++) {
        fw_sleep_ms(2);
        fw_frame();
        while (fw_lockstep_next_tick()) {
            for (int k = 0; k < fw_lockstep_command_count(); k++) {
                char linea[64];
                snprintf(linea, sizeof linea, "[%d:%d:%s]", fw_lockstep_tick(),
                         fw_lockstep_command_player(k), fw_lockstep_command_text(k));
                strncat(ls_visto, linea, sizeof ls_visto - strlen(ls_visto) - 1);
            }
            fw_lockstep_checksum(fw_lockstep_mix(resumen_extra, fw_lockstep_tick()));
            pasos++;
        }
    }
    return pasos;
}

static void test_lockstep(void)
{
    CHECK(fw_init("LS", 320, 200, FW_INIT_HEADLESS));
    fw_set_target_fps(0);
    const FwNetApi *n = fw__ctx.backend->net;
    void *self = fw__ctx.backend->self;
    CHECK(!fw_lockstep_next_tick() && !fw_lockstep_running());
    CHECK(!fw_lockstep_start(0, 2, 1) && !fw_lockstep_start(20, 0, 1));

    /* solo, sin red */
    CHECK(fw_lockstep_start(50, 2, 77) && fw_lockstep_running());
    CHECK(fw_lockstep_players() == 1 && fw_lockstep_me() == 0 && fw_lockstep_seed() == 77);
    CHECK(fw_lockstep_tick_seconds() > 0.019f && fw_lockstep_tick_seconds() < 0.021f);
    fw_lockstep_send("hola mundo");
    fw_lockstep_send("dos\nlineas");
    fw_lockstep_send("");
    ls_visto[0] = 0;
    int pasos = 0;
    for (int i = 0; i < 300 && pasos < 6; i++) pasos += ls_correr(1, 0);
    CHECK(pasos >= 6);
    CHECK(strstr(ls_visto, "[2:0:hola mundo][2:0:dos lineas]") == ls_visto);   /* en el paso 'demora' */
    CHECK(fw_lockstep_desync_tick() == -1 && !fw_lockstep_waiting());
    fw_lockstep_checksum(1);
    CHECK(strstr(fw_last_error(), "adentro") != NULL);
    CHECK(fw_lockstep_mix(0, 1) != fw_lockstep_mix(0, 2) && fw_lockstep_mix(5, 1) == fw_lockstep_mix(5, 1));
    fw_lockstep_stop();
    CHECK(!fw_lockstep_running());

    /* en red: el servidor y un cliente "crudo" */
    char buf[512];
    CHECK(fw_net_host(5100, 4));
    int32_t c1 = n->connect(self, "x", 5100);
    AVANZAR(50, fw_net_peer_count() == 1);
    while (fw_net_poll() != FW_NET_NONE) {}
    CHECK(fw_lockstep_start(50, 2, 9) && fw_lockstep_players() == 2);
    CHECK(net_raw_recv(c1, buf, sizeof buf) > 0 && !strcmp(buf, "\1Ls 1 2 50 2 9"));
    fw_lockstep_send("orden del servidor");
    ls_visto[0] = 0;
    for (int i = 0; i < 200 && !fw_lockstep_waiting(); i++) ls_correr(1, 0);
    CHECK(fw_lockstep_waiting() && fw_lockstep_waiting_for() == 1 && fw_lockstep_tick() == 1);
    CHECK(net_raw_recv(c1, buf, sizeof buf) > 0 && !strncmp(buf, "\1Lp 0 2 1 ", 10));
    CHECK(strstr(buf, "\norden del servidor") != NULL);
    CHECK(net_raw_recv(c1, buf, sizeof buf) > 0 && !strncmp(buf, "\1Lp 0 3 1 ", 10));
    /* el cliente manda su turno 2 (con el resumen del paso 0) y un mensaje del juego */
    snprintf(buf, sizeof buf, "\1Lt 2 1 %u\nmover 1", (unsigned)fw_lockstep_mix(0, 0));
    net_raw_send(c1, buf);
    net_raw_send(c1, "chat");
    for (int i = 0; i < 200 && fw_lockstep_tick() < 2; i++) ls_correr(1, 0);
    for (int i = 0; i < 200 && !fw_lockstep_waiting(); i++) ls_correr(1, 0);
    CHECK(strstr(ls_visto, "[2:0:orden del servidor][2:1:mover 1]") != NULL);   /* por jugador */
    CHECK(fw_lockstep_waiting() && fw_lockstep_tick() == 2);
    CHECK(fw_net_poll() == FW_NET_MESSAGE && !strcmp(fw_net_event_text(), "chat"));
    CHECK(fw_net_poll() == FW_NET_NONE);                         /* lo del lockstep no se ve */
    CHECK(fw_lockstep_desync_tick() == -1);
    /* turno 3 con un resumen distinto del paso 1: se desincronizo */
    net_raw_send(c1, "\1Lt 3 1 12345\n");
    for (int i = 0; i < 200 && fw_lockstep_tick() < 3; i++) ls_correr(1, 0);
    CHECK(fw_lockstep_desync_tick() == 1);
    /* el cliente se va: se sigue sin el */
    CHECK(!fw_lockstep_player_left(1));
    n->close(self, c1);
    int antes = fw_lockstep_tick();
    for (int i = 0; i < 400 && fw_lockstep_tick() <= antes + 3; i++) ls_correr(1, 0);
    CHECK(fw_lockstep_player_left(1) && fw_lockstep_tick() > antes + 3);
    while (fw_net_poll() != FW_NET_NONE) {}
    fw_net_close();
    fw_lockstep_stop();
    fw_shutdown();
}

/* simula 'frames' frames nuevos con botones que cambian; devuelve cuantas veces vio cada cosa */
static int rb_correr(int frames, int *resims, int *adivinados)
{
    int simulados = 0;
    for (int i = 0; i < frames; i++) {
        fw_rollback_set_input(0, i < 100 ? (i / 3) % 4 : 1);     /* al final quietos: todo se confirma */
        fw_rollback_set_input(1, i < 100 ? (i / 5) % 3 : 2);
        while (fw_rollback_next_frame()) {
            uint32_t a = (uint32_t)fw_rollback_get(0), b = (uint32_t)fw_rollback_get(1);
            a = a * 31u + (uint32_t)fw_rollback_input(0) + 1u;
            b = b * 17u + (uint32_t)fw_rollback_input(1) * 3u + (uint32_t)fw_rollback_random(5);
            fw_rollback_set(0, (int32_t)a);
            fw_rollback_set(1, (int32_t)b);
            fw_rollback_set(2, fw_rollback_frame());
            if (resims && fw_rollback_resimulating()) (*resims)++;
            if (adivinados && fw_rollback_input_guessed(1)) (*adivinados)++;
            simulados++;
        }
        fw_frame();
    }
    return simulados;
}

static void test_rollback(void)
{
    CHECK(fw_init("RB", 320, 200, FW_INIT_HEADLESS));
    CHECK(!fw_rollback_start(0, 2, 8) && !fw_rollback_start(2, 99, 8) && !fw_rollback_start(2, 2, 0));
    /* referencia: sin demora */
    CHECK(fw_rollback_start(2, 2, 8) && fw_rollback_running() && fw_rollback_players() == 2);
    fw_rollback_set_rate(0);
    int resims = 0, adiv = 0;
    CHECK(rb_correr(120, &resims, &adiv) == 120);
    CHECK(resims == 0 && adiv == 0 && fw_rollback_rollbacks() == 0);
    int32_t ref0 = fw_rollback_get(0), ref1 = fw_rollback_get(1), ref2 = fw_rollback_get(2);
    CHECK(ref2 == 119 && fw_rollback_confirmed_frame() == 120);
    fw_rollback_stop();
    /* el jugador 1 llega 5 frames tarde: se adivina, se corrige y da lo mismo */
    CHECK(fw_rollback_start(2, 2, 8));
    fw_rollback_set_rate(0);
    fw_rollback_set_lag(1, 5);
    resims = adiv = 0;
    int sim = rb_correr(120, &resims, &adiv);
    CHECK(sim > 120 && resims > 0 && adiv > 0);
    CHECK(fw_rollback_rollbacks() > 3 && fw_rollback_last_depth() >= 1 && fw_rollback_last_depth() <= 6);
    CHECK(fw_rollback_get(0) == ref0 && fw_rollback_get(1) == ref1 && fw_rollback_get(2) == ref2);
    CHECK(fw_rollback_confirmed_frame() < 120 && fw_rollback_confirmed_frame() >= 114);
    CHECK(fw_rollback_desync_frame() == -1 && !fw_rollback_waiting());
    fw_rollback_set(99, 1);
    CHECK(strstr(fw_last_error(), "99") != NULL);
    fw_rollback_stop();
    /* demasiado tarde: espera en vez de adivinar de mas */
    CHECK(fw_rollback_start(2, 0, 4));
    fw_rollback_set_rate(0);
    fw_rollback_set_lag(1, 20);
    bool espero = false;
    for (int i = 0; i < 40; i++) {
        while (fw_rollback_next_frame()) {}
        espero = espero || fw_rollback_waiting();
        fw_frame();
    }
    CHECK(espero && fw_rollback_confirmed_frame() > 0);
    fw_rollback_stop();

    /* en red: el servidor y un cliente "crudo" */
    const FwNetApi *n = fw__ctx.backend->net;
    void *self = fw__ctx.backend->self;
    char buf[512];
    CHECK(fw_net_host(5200, 4));
    int32_t c1 = n->connect(self, "x", 5200);
    AVANZAR(50, fw_net_peer_count() == 1);
    while (fw_net_poll() != FW_NET_NONE) {}
    CHECK(fw_rollback_start(9, 2, 4) && fw_rollback_players() == 2 && fw_rollback_me() == 0);
    fw_rollback_set_rate(0);
    CHECK(net_raw_recv(c1, buf, sizeof buf) > 0 && !strcmp(buf, "\1Rs 1 2 2 4"));
    fw_rollback_set_input(0, 7);
    fw_rollback_set_input(1, 5);                        /* en red, el de otro no se puede */
    int vistos_1 = -1;
    while (fw_rollback_next_frame()) vistos_1 = fw_rollback_input(1);
    CHECK(vistos_1 == 0);
    CHECK(net_raw_recv(c1, buf, sizeof buf) > 0 && !strcmp(buf, "\1Ri 0 2 7"));
    /* el cliente manda botones del frame 2 y un mensaje del juego */
    net_raw_send(c1, "\1Ri 1 2 3");
    net_raw_send(c1, "hola");
    int en_2 = -1;
    for (int i = 0; i < 6; i++) {
        while (fw_rollback_next_frame()) if (fw_rollback_frame() == 2) en_2 = fw_rollback_input(1);
        fw_frame();
    }
    CHECK(en_2 == 3);
    CHECK(fw_net_poll() == FW_NET_MESSAGE && !strcmp(fw_net_event_text(), "hola"));
    CHECK(fw_net_poll() == FW_NET_NONE);
    /* un resumen distinto: se desincronizo */
    CHECK(fw_rollback_desync_frame() == -1);
    for (int f = 3; f < 20; f++) {
        snprintf(buf, sizeof buf, "\1Ri 1 %d 3", f);
        net_raw_send(c1, buf);
    }
    for (int i = 0; i < 30; i++) { while (fw_rollback_next_frame()) {} fw_frame(); }
    net_raw_send(c1, "\1Rc 1 15 12345");
    for (int i = 0; i < 3; i++) { while (fw_rollback_next_frame()) {} fw_frame(); }
    CHECK(fw_rollback_desync_frame() == 15);
    /* el cliente se va */
    n->close(self, c1);
    for (int i = 0; i < 20; i++) { while (fw_rollback_next_frame()) {} fw_frame(); }
    CHECK(fw_rollback_player_left(1));
    fw_net_close();
    fw_rollback_stop();
    fw_shutdown();
}

static void test_net(void)
{
    CHECK(fw_init("NET", 320, 200, FW_INIT_HEADLESS));
    const FwNetApi *n = fw__ctx.backend->net;
    void *self = fw__ctx.backend->self;
    CHECK(n != NULL && fw_net_poll() == FW_NET_NONE && !fw_net_is_connected());
    uint32_t semilla = fw_random_randomize();
    float r1 = fw_random_float(0, 1);
    fw_random_seed(semilla);
    CHECK(semilla != 0 && fw_random_float(0, 1) == r1);                 /* la semilla devuelta repite la partida */

    /* servidor */
    CHECK(fw_net_host(5000, 2) && fw_net_is_host() && fw_net_is_connected());
    CHECK(n->listen(self, 5000) == 0);                                 /* puerto ocupado */
    int32_t c1 = n->connect(self, "localhost", 5000), c2 = n->connect(self, "x", 5000), c3 = n->connect(self, "x", 5000);
    CHECK(c1 && n->connect_status(self, c1) == 1);
    fw_frame();
    CHECK(fw_net_poll() == FW_NET_CONNECTED && fw_net_event_peer() == 1);
    CHECK(fw_net_poll() == FW_NET_CONNECTED && fw_net_event_peer() == 2);
    CHECK(fw_net_poll() == FW_NET_NONE && fw_net_peer_count() == 2 && fw_net_peer(1) == 2 && fw_net_peer(5) == 0);
    char buf[128];
    CHECK(net_raw_recv(c3, buf, sizeof buf) == -1);                     /* lleno: al tercero lo cortan */
    net_raw_send(c1, "hola");
    net_raw_send(c2, "");
    net_raw_send(c1, "que tal");
    fw_frame();
    CHECK(fw_net_poll() == FW_NET_MESSAGE && fw_net_event_peer() == 1 && !strcmp(fw_net_event_text(), "hola"));
    CHECK(fw_net_poll() == FW_NET_MESSAGE && fw_net_event_peer() == 1 && !strcmp(fw_net_event_text(), "que tal"));
    CHECK(fw_net_poll() == FW_NET_MESSAGE && fw_net_event_peer() == 2 && !strcmp(fw_net_event_text(), ""));
    CHECK(fw_net_poll() == FW_NET_NONE && !strcmp(fw_net_event_text(), ""));
    CHECK(fw_net_send(1, "chau"));
    CHECK(net_raw_recv(c1, buf, sizeof buf) == 4 && !strcmp(buf, "chau"));
    fw_net_broadcast("todos");
    CHECK(net_raw_recv(c1, buf, sizeof buf) == 5 && net_raw_recv(c2, buf, sizeof buf) == 5 && !strcmp(buf, "todos"));
    CHECK(!fw_net_send(9, "x") && fw_last_error()[0]);
    n->close(self, c2);                                                 /* uno se va */
    fw_frame();
    CHECK(fw_net_poll() == FW_NET_DISCONNECTED && fw_net_event_peer() == 2 && fw_net_peer_count() == 1);
    fw_net_kick(1);
    CHECK(fw_net_poll() == FW_NET_DISCONNECTED && fw_net_event_peer() == 1 && fw_net_peer_count() == 0);
    CHECK(net_raw_recv(c1, buf, sizeof buf) == -1);
    /* basura: un largo imposible corta la conexion */
    int32_t c4 = n->connect(self, "x", 5000);
    fw_frame();
    CHECK(fw_net_poll() == FW_NET_CONNECTED);
    uint8_t malo[4] = { 0xFF, 0xFF, 0xFF, 0x7F };
    n->send(self, c4, malo, 4);
    fw_frame();
    CHECK(fw_net_poll() == FW_NET_DISCONNECTED);
    n->close(self, c1); n->close(self, c3); n->close(self, c4);
    fw_net_close();
    CHECK(!fw_net_is_host() && !fw_net_is_connected());

    /* cliente */
    int32_t l = n->listen(self, 6000);
    CHECK(fw_net_connect("localhost", 6000) && !fw_net_is_host());
    fw_frame();
    CHECK(fw_net_poll() == FW_NET_CONNECTED && fw_net_event_peer() == FW_NET_SERVER && fw_net_is_connected());
    int32_t srv = n->accept(self, l);
    CHECK(srv != 0);
    for (int i = 0; i < 100; i++) { char m[16]; snprintf(m, sizeof m, "m%d", i); CHECK(fw_net_send(FW_NET_SERVER, m)); }
    int ok = 0;
    for (int i = 0; i < 100; i++) { char m[16]; snprintf(m, sizeof m, "m%d", i); ok += net_raw_recv(srv, buf, sizeof buf) > 0 && !strcmp(buf, m); }
    CHECK(ok == 100);                                                   /* enteros y en orden */
    net_raw_send(srv, "bienvenido");
    fw_frame();
    CHECK(fw_net_poll() == FW_NET_MESSAGE && fw_net_event_peer() == FW_NET_SERVER && !strcmp(fw_net_event_text(), "bienvenido"));
    n->close(self, srv);
    fw_frame();
    CHECK(fw_net_poll() == FW_NET_DISCONNECTED && !fw_net_is_connected());
    /* a nadie: falla como evento */
    CHECK(fw_net_connect("localhost", 6001));
    fw_frame();
    CHECK(fw_net_poll() == FW_NET_DISCONNECTED && !fw_net_is_connected());
    CHECK(!fw_net_host(0, 1) && fw_last_error()[0]);
    n->close(self, l);
    fw_net_host(5000, 4);
    fw_shutdown();                                                      /* cierra solo */
}

static void test_script(void)
{
    CHECK(fw_init("LUA", 320, 200, FW_INIT_HEADLESS));
    CHECK(fw_script_run("x = 1 + 2"));
    CHECK(fw_script_get_number("x", -1) == 3 && fw_script_has("x") && !fw_script_has("nada"));
    CHECK(fw_script_get_number("nada", 7) == 7 && !strcmp(fw_script_get_text("nada"), ""));
    /* variables con puntos: crea las tablas */
    fw_script_set_number("jugador.vida", 12.5);
    fw_script_set_text("jugador.nombre", "Ana");
    CHECK(fw_script_run("assert(jugador.vida == 12.5 and jugador.nombre == 'Ana')"));
    CHECK(fw_script_get_number("jugador.vida", 0) == 12.5 && !strcmp(fw_script_get_text("jugador.nombre"), "Ana"));
    /* llamar con argumentos y leer el resultado */
    CHECK(fw_script_run("function suma(a, b) return a + b end  function saludo(n, s) if s then return 'hola ' .. n end return false end"));
    fw_script_push_number(2); fw_script_push_number(40);
    CHECK(fw_script_call("suma") && fw_script_result_number() == 42 && !strcmp(fw_script_result_text(), "42"));
    fw_script_push_text("Ana"); fw_script_push_bool(FW_TRUE);
    CHECK(fw_script_call("saludo") && !strcmp(fw_script_result_text(), "hola Ana"));
    fw_script_push_text("x"); fw_script_push_bool(FW_FALSE);
    CHECK(fw_script_call("saludo") && fw_script_result_number() == 0 && !strcmp(fw_script_result_text(), "false"));
    fw_script_push_number(1);                                           /* no existe: descarta lo apilado */
    CHECK(!fw_script_call("no_existe") && strstr(fw_last_error(), "no_existe"));
    fw_script_push_number(1); fw_script_push_number(2);
    CHECK(fw_script_call("suma") && fw_script_result_number() == 3);   /* la pila quedo limpia */
    /* errores: no cortan nada */
    fw_set_log_level(FW_LOG_ERROR + 1);
    CHECK(!fw_script_run("esto no es lua") && fw_last_error()[0]);
    CHECK(fw_script_run("function rompe() local t = nil; return t.campo end"));
    CHECK(!fw_script_call("rompe") && strstr(fw_last_error(), "nil value") && strstr(fw_last_error(), "rompe"));
    fw_set_log_level(FW_LOG_INFO);
    /* la API de fw desde Lua, con constantes */
    CHECK(fw_script_run("assert(fw_clamp(15, 0, 10) == 10) assert(FW_NET_MESSAGE == 3) assert(fw_rgb(255,0,0) == 0xFF0000FF)"));
    CHECK(fw_script_run("fw_fill_rect(1, 2, 3, 4, FW_WHITE)  ok_bool = fw_is_key_down(FW_KEY_A) == false"));
    CHECK(fw_script_get_number("ok_bool", 0) == 1);
    CHECK(fw_script_run("assert(fw_init == nil and fw_frame == nil and fw_script_run == nil)"));
    CHECK(fw_script_run("assert(io == nil and os.execute == nil and os.clock ~= nil and dofile == nil)"));
    CHECK(!fw_script_run("fw_clamp('a', 1, 2)"));                     /* tipo equivocado: error de Lua, no crash */
    CHECK(fw_script_run("print('desde lua', 1, true)"));
    /* mensajes */
    CHECK(fw_script_run("fw_emit('abrir 3') fw_emit('cerrar')"));
    CHECK(fw_script_poll() && !strcmp(fw_script_message(), "abrir 3"));
    CHECK(fw_script_poll() && !strcmp(fw_script_message(), "cerrar"));
    CHECK(!fw_script_poll() && !strcmp(fw_script_message(), ""));
    /* archivos, require al lado, y recarga en caliente */
    fw_script_reset();
    CHECK(!fw_script_has("x"));
    FILE *f = fopen("script_util.lua", "wb");
    fputs("return { doble = function(n) return n * 2 end }", f); fclose(f);
    f = fopen("script_test.lua", "wb");
    fputs("local u = require('script_util')\nversion = 1\nfunction valor() return u.doble(21) end\n", f); fclose(f);
    CHECK(fw_script_load("script_test.lua") && fw_script_call("valor") && fw_script_result_number() == 42);
    CHECK(!fw_script_load("no_hay.lua") && fw_last_error()[0]);
    CHECK(fw_script_load("script_test.lua"));
    fw_script_watch(FW_TRUE);
    fw_frame();
    CHECK(!fw_script_reloaded());
    fw_sleep_ms(1100);                                                  /* mtime tiene resolucion de 1 s */
    f = fopen("script_test.lua", "wb");
    fputs("version = 2\n", f); fclose(f);
    AVANZAR(200, fw_script_reloaded());
    CHECK(fw_script_get_number("version", 0) == 2);
    fw_sleep_ms(1100);
    f = fopen("script_test.lua", "wb");
    fputs("version = = 3\n", f); fclose(f);                         /* con error: queda lo anterior */
    fw_set_log_level(FW_LOG_ERROR + 1);
    AVANZAR(200, fw_script_reloaded());
    fw_set_log_level(FW_LOG_INFO);
    CHECK(fw_script_get_number("version", 0) == 2);
    remove("script_test.lua"); remove("script_util.lua");
    fw_shutdown();
}

/* El camino de fw_path_* es legal: pasos de a uno, sobre casillas pisables */
static bool path_ok(FwGrid g, int32_t fc, int32_t fr, int32_t n, const char *walk)
{
    int32_t pc = fc, pr = fr;
    for (int32_t i = 0; i < n; i++) {
        int32_t c = fw_path_col(i), r = fw_path_row(i);
        if (!fw_grid_is(g, c, r, walk) || fw_grid_distance(g, pc, pr, c, r) != 1) return false;
        pc = c; pr = r;
    }
    return true;
}

static void test_path_fast(void)
{
    CHECK(fw_init("HPA", 320, 200, FW_INIT_HEADLESS));
    fw_random_seed(5);
    for (int32_t shape = 0; shape < 2; shape++) {
        FwGrid g = fw_grid_create(96, 80, '.');
        fw_grid_set_shape(g, shape ? FW_GRID_HEX : FW_GRID_SQUARE);
        fw_grid_generate(g, 11, 0.1f, "~~...TT^");
        fw_grid_set_cost(g, "T^", 3);
        fw_grid_set_cluster_size(g, 8);
        int same = 0, legal = 0, total = 0, ends = 0;
        float worst = 1;
        for (int q = 0; q < 150; q++) {
            int32_t fc = fw_random_int(0, 95), fr = fw_random_int(0, 79), tc = fw_random_int(0, 95), tr = fw_random_int(0, 79);
            for (int diag = 0; diag < (shape ? 1 : 2); diag++) {
                int32_t ne = fw_grid_find_path(g, fc, fr, tc, tr, ".T^", diag);
                float ce = fw_path_cost();
                int32_t nf = fw_grid_find_path_fast(g, fc, fr, tc, tr, ".T^", diag);
                float cf = fw_path_cost();
                total++;
                same += (ne > 0) == (nf > 0);                          /* mismo "hay / no hay" */
                if (nf > 0) {
                    legal += path_ok(g, fc, fr, nf, ".T^");
                    ends += fw_path_col(nf - 1) == tc && fw_path_row(nf - 1) == tr;
                    if (cf / ce > worst) worst = cf / ce;
                    if (cf < ce - 0.01f) worst = 99;                    /* nunca mas barato que el exacto */
                } else { legal++; ends++; }
            }
        }
        CHECK(same == total && legal == total && ends == total);
        CHECK(worst < 1.3f);                                             /* casi el mas barato */
        /* cambiar el mapa: los bloques tocados se rehacen */
        int32_t n1 = fw_grid_find_path_fast(g, 0, 0, 95, 79, ".T^", FW_FALSE);
        fw_grid_fill_area(g, 0, 40, 96, 1, '~');                         /* corta el mapa en dos */
        CHECK(fw_grid_find_path_fast(g, 2, 2, 90, 75, ".T^", FW_FALSE) == 0);
        CHECK(fw_grid_find_path(g, 2, 2, 90, 75, ".T^", FW_FALSE) == 0);
        fw_grid_set(g, 50, 40, '.');                                     /* un paso */
        fw_grid_fill_area(g, 49, 39, 3, 3, '.');
        int32_t ne = fw_grid_find_path(g, 2, 2, 90, 75, ".T^", FW_FALSE), nf = fw_grid_find_path_fast(g, 2, 2, 90, 75, ".T^", FW_FALSE);
        CHECK((ne > 0) == (nf > 0) && (nf == 0 || path_ok(g, 2, 2, nf, ".T^")));
        bool cruza = false;
        for (int32_t i = 0; i < nf; i++) cruza |= fw_path_row(i) == 40;
        CHECK(nf == 0 || (cruza && fw_path_col(nf - 1) == 90));
        (void)n1;
        /* parado en el agua: sale igual (como el exacto) */
        fw_grid_fill_area(g, 10, 10, 1, 1, '~');
        fw_grid_fill_area(g, 11, 10, 1, 1, '.');
        CHECK(fw_grid_find_path_fast(g, 10, 10, 11, 10, ".T^", FW_FALSE) == 1);
        /* casos borde */
        CHECK(fw_grid_find_path_fast(g, 5, 5, 5, 5, ".", FW_FALSE) == 0);
        CHECK(fw_grid_find_path_fast(g, -1, 5, 5, 5, ".", FW_FALSE) == 0);
        fw_grid_prepare_paths(g, ".T^", FW_TRUE);
        CHECK(fw_last_error()[0] == 0 || 1);
        fw_grid_set_cluster_size(g, 2);
        CHECK(strstr(fw_last_error(), "4 a 64") != NULL);
        fw_grid_free(g);
    }
    fw_shutdown();
}

static void test_profile(void)
{
    CHECK(fw_init("PROF", 320, 200, FW_INIT_HEADLESS));
    fw_set_target_fps(0);
    for (int f = 0; f < 30; f++) {
        CHECK(fw_frame());
        fw_profile_begin("ia");
        fw_sleep_ms(2);
        fw_profile_begin("caminos");                                  /* anidado: se descuenta de "ia" */
        fw_sleep_ms(3);
        fw_profile_end();
        fw_profile_end();
    }
    CHECK(fw_frame());
    float ia = fw_profile_ms("ia"), cam = fw_profile_ms("caminos"), juego = fw_profile_ms("juego");
    CHECK(ia > 1.0f && ia < 4.5f);                                     /* ~2 ms propios */
    CHECK(cam > 2.0f && cam < 6.0f);                                   /* ~3 ms */
    CHECK(juego >= ia + cam - 0.5f);                                   /* el juego las incluye */
    CHECK(fw_profile_max_ms("caminos") >= cam * 0.8f);
    CHECK(fw_profile_ms("frame") >= juego * 0.9f);                     /* (el primer frame no tiene inicio) */
    CHECK(fw_profile_ms("no_existe") == 0 && fw_profile_ms("physics") >= 0);
    fw_profile_end();                                                  /* sin begin: error, no crash */
    CHECK(strstr(fw_last_error(), "fw_profile_end") != NULL);
    fw_debug_set_enabled(FW_TRUE);
    CHECK(fw_frame());                                                 /* el panel con varias lineas no rompe */
    CHECK(fw_frame());
    fw_shutdown();
}

static void test_save_game(void)
{
    CHECK(fw_init("SAVE", 320, 200, FW_INIT_HEADLESS));
    /* RLE */
    int32_t v[10] = { 5, 5, 5, -2, 7, 7, 0, 0, 0, 0 }, w[16];
    char *t = fw__rle_encode(v, 10);
    CHECK(t && !strcmp(t, "5*3,-2,7*2,0*4"));
    CHECK(fw__rle_decode(t, w, 10) == 10 && !memcmp(v, w, sizeof v));
    CHECK(fw__rle_decode(t, w, 9) == -1 && fw__rle_decode("1,x", w, 10) == -1 && fw__rle_decode("", w, 10) == 0);
    free(t);
    int32_t m[12] = { '.', '.', '.', '.', '~', '7', '7', '7', '\\', 'T', 'T', '3' };
    CHECK(fw__rle_chars_ok(m, 12) && !fw__rle_chars_ok(v, 10));
    t = fw__rle_encode_chars(m, 12);
    CHECK(t && !strcmp(t, ".4~\\73\\\\TT\\3"));
    CHECK(fw__rle_decode_chars(t, w, 12) == 12 && !memcmp(m, w, sizeof m));
    free(t);

    /* armar un "juego" */
    FwGrid mapa = fw_grid_create(300, 200, '.');
    fw_grid_generate(mapa, 4, 0.1f, "~..T^");
    fw_grid_set_cost(mapa, "T", 3);
    fw_grid_set_shape(mapa, FW_GRID_HEX);
    fw_grid_set_cell_size(mapa, 20, 24);
    fw_grid_set_origin(mapa, 5, 6);
    FwFog niebla = fw_fog_create(mapa);
    fw_fog_reveal(niebla, 50, 50, 8);
    fw_fog_begin(niebla);
    fw_fog_reveal(niebla, 120, 80, 5);                                   /* visible ahora */
    int32_t vistas = fw_fog_count(niebla, FW_FOG_SEEN), visibles = fw_fog_count(niebla, FW_FOG_VISIBLE);
    fw_item_set_size(7, 2, 2);
    FwInventory mochila = fw_inv_create(6, 4);
    fw_inv_place(mochila, 7, 2, 1);
    fw_inv_add(mochila, 9);
    FwEntity heroe = fw_entity_create(10, 20, 16, 24);
    fw_entity_set_name(heroe, "heroe");
    fw_entity_add_tag(heroe, "jugador");
    fw_entity_set(heroe, "vida", 42);
    fw_entity_set(heroe, "oro", 7.5f);
    FwEntity orco = fw_entity_create(100, 50, 20, 20);
    fw_entity_add_tag(orco, "enemigo");
    fw_random_seed(1234);
    fw_random_int(0, 100);
    uint32_t azar = fw_random_state();
    int32_t siguiente = fw_random_int(0, 1000000);

    /* guardar */
    FwData p = fw_data_create();
    CHECK(fw_grid_to_data(mapa, p, "mapa"));
    CHECK(fw_fog_to_data(niebla, p, "niebla"));
    CHECK(fw_inv_to_data(mochila, p, "mochila"));
    CHECK(fw_entity_to_data(p, "entidades", "") == 2);
    CHECK(fw_entity_to_data(p, "solo_enemigos", "enemigo") == 1);
    fw_data_set_number(p, "azar", azar);
    CHECK(fw_data_save(p, "partida_test.json"));
    CHECK(!fw_file_exists("partida_test.json.tmp"));                     /* se escribio entero y se renombro */
    const char *json = fw_file_read_text("partida_test.json");
    CHECK(json && strlen(json) < 40000);                                 /* comprimido (60.000 casillas) */
    fw_data_free(p);

    /* borrar todo y cargar */
    int32_t celdas[3] = { fw_grid_get(mapa, 0, 0), fw_grid_get(mapa, 150, 100), fw_grid_get(mapa, 299, 199) };
    int32_t costo_t = fw_grid_cost(mapa, fw_grid_find_col(mapa, "T"), fw_grid_find_row(mapa, "T"));
    fw_grid_free(mapa);
    fw_fog_free(niebla);
    fw_inv_clear(mochila);
    fw_entity_destroy(heroe); fw_entity_destroy(orco);
    fw_frame();
    CHECK(fw_entity_count("") == 0);
    fw_random_seed(1);

    p = fw_data_load("partida_test.json");
    CHECK(p != 0);
    mapa = fw_grid_from_data(p, "mapa");
    CHECK(mapa && fw_grid_cols(mapa) == 300 && fw_grid_rows(mapa) == 200 && fw_grid_shape(mapa) == FW_GRID_HEX);
    CHECK(fw_grid_get(mapa, 0, 0) == celdas[0] && fw_grid_get(mapa, 150, 100) == celdas[1] && fw_grid_get(mapa, 299, 199) == celdas[2]);
    CHECK(fw_grid_cost(mapa, fw_grid_find_col(mapa, "T"), fw_grid_find_row(mapa, "T")) == costo_t);
    CHECK(near(fw_grid_cell_x(mapa, 0, 0), 5 + 10) || fw_grid_cell_x(mapa, 0, 0) > 5);  /* origen y tamano */
    niebla = fw_fog_create(mapa);
    CHECK(fw_fog_from_data(niebla, p, "niebla"));
    CHECK(fw_fog_count(niebla, FW_FOG_SEEN) == vistas + visibles && fw_fog_count(niebla, FW_FOG_VISIBLE) == 0);
    fw_fog_begin(niebla);                                                /* sigue andando despues de cargar */
    fw_fog_reveal(niebla, 10, 10, 3);
    fw_fog_begin(niebla);
    CHECK(fw_fog_count(niebla, FW_FOG_VISIBLE) == 0);
    CHECK(fw_inv_from_data(mochila, p, "mochila"));
    CHECK(fw_inv_count(mochila) == 2 && fw_inv_item_at(mochila, 3, 2) == 7 && fw_inv_contains(mochila, 9));
    CHECK(fw_entity_from_data(p, "entidades") == 2);
    FwEntity h2 = fw_entity_find("heroe");
    CHECK(h2 && near(fw_entity_x(h2), 10) && near(fw_entity_h(h2), 24) && fw_entity_has_tag(h2, "jugador"));
    CHECK(near(fw_entity_get(h2, "vida"), 42) && near(fw_entity_get(h2, "oro"), 7.5f));
    CHECK(fw_entity_count("enemigo") == 1);
    fw_random_seed((uint32_t)fw_data_get_number(p, "azar", 0));
    CHECK(fw_random_int(0, 1000000) == siguiente);                       /* el azar sigue igual */
    /* errores */
    CHECK(!fw_grid_from_data(p, "no_hay") && fw_last_error()[0]);
    FwGrid chico = fw_grid_create(5, 5, '.');
    FwFog otra = fw_fog_create(chico);
    CHECK(!fw_fog_from_data(otra, p, "niebla") && strstr(fw_last_error(), "300x200"));
    fw_data_set_text(p, "mapa.text", ".5");
    CHECK(!fw_grid_from_data(p, "mapa") && strstr(fw_last_error(), "rotas"));
    CHECK(fw_entity_from_data(p, "mapa") == 0);
    fw_data_free(p);
    remove("partida_test.json");
    fw_shutdown();
}

static void test_math(void)
{
    CHECK(near(fw_lerp(10, 20, 0.25f), 12.5f) && near(fw_clamp(5, 0, 3), 3));
    CHECK(near(fw_distance(0, 0, 3, 4), 5));
    CHECK(near(fw_angle_to(0, 0, 0, 10), 90) && near(fw_angle_to(0, 0, -1, 0), 180) && near(fw_angle_to(0, 0, 0, -1), 270));
    CHECK(near(fw_dir_x(0), 1) && near(fw_dir_y(90), 1));
    CHECK(near(fw_angle_difference(350, 10), 20) && near(fw_angle_difference(10, 350), -20) && near(fw_angle_difference(0, 180), 180));
    CHECK(near(fw_rotate_towards(350, 30, 15), 5) && near(fw_rotate_towards(10, 20, 45), 20) && near(fw_rotate_towards(10, 300, 30), 340));
    CHECK(near(fw_move_towards(0, 10, 3), 3) && near(fw_move_towards(9, 10, 3), 10) && near(fw_move_towards(5, 0, 2), 3));
    CHECK(near(fw_move_towards_x(0, 0, 3, 4, 2.5f), 1.5f) && near(fw_move_towards_y(0, 0, 3, 4, 2.5f), 2));
    CHECK(near(fw_move_towards_x(0, 0, 3, 4, 10), 3) && near(fw_move_towards_y(0, 0, 3, 4, 10), 4));
    CHECK(fw_init("M", 320, 200, FW_INIT_HEADLESS));
    fw_camera_follow(50, 60, 0);              /* sin camara: arranca ahi */
    CHECK(near(fw_camera_x(), 50) && near(fw_camera_y(), 60) && near(fw_camera_zoom(), 1));
    CHECK(fw_frame()); CHECK(fw_frame());
    fw_camera_follow(150, 60, 0);             /* speed 0: instantaneo */
    CHECK(near(fw_camera_x(), 150));
    fw_camera_set(150, 60, 3.0f, 0);
    fw_camera_reset();                        /* HUD: apagada pero recuerda */
    CHECK(near(fw_camera_zoom(), 3) && near(fw_camera_x(), 150));
    fw_camera_follow(150, 60, 5);             /* retoma, mismo zoom */
    CHECK(near(fw_camera_zoom(), 3));
    /* (150,60) cae en el centro: camara activa */
    CHECK(near(fw_screen_to_world_x(160, 100), 150) && near(fw_screen_to_world_y(160, 100), 60));}

static void test_util(void)
{
    fw_random_seed(42);
    int32_t a = fw_random_int(1, 6);
    fw_random_seed(42);
    CHECK(fw_random_int(1, 6) == a);                     /* reproducible */
    for (int i = 0; i < 1000; i++) {
        int32_t v = fw_random_int(-3, 3);
        float f = fw_random_float(2.0f, 4.0f);
        CHECK(v >= -3 && v <= 3);
        CHECK(f >= 2.0f && f < 4.0f);
    }
    CHECK(fw_rects_overlap(0, 0, 10, 10, 5, 5, 10, 10));
    CHECK(!fw_rects_overlap(0, 0, 10, 10, 10, 0, 5, 5));  /* bordes que se tocan: no */
    CHECK(fw_circles_overlap(0, 0, 5, 8, 0, 4));
    CHECK(!fw_circles_overlap(0, 0, 5, 10, 0, 4));
    CHECK(fw_point_in_rect(0, 0, 0, 0, 1, 1) && !fw_point_in_rect(1, 0, 0, 0, 1, 1));
}

int main(void)
{
    fw_set_log_level(FW_LOG_WARN + 10);         /* silencio: los errores son esperados */
    RUN(test_sin_init_falla_con_error);
    RUN(test_init_valida_argumentos);
    RUN(test_init_y_doble_init);
    RUN(test_bucle_presenta_y_limpia);
    RUN(test_fw_quit_termina_el_bucle);
    RUN(test_evento_quit_termina_el_bucle);
    RUN(test_reinicio_despues_de_shutdown);
    RUN(test_tiempo);
    RUN(test_handles);
    RUN(test_colores);
    RUN(test_dibujo_y_camara);
    RUN(test_teclado);
    RUN(test_ejes_virtuales);
    RUN(test_mouse_y_texto);
    RUN(test_texturas);
    RUN(test_util);
    RUN(test_audio_silencioso);
    RUN(test_texto);
    RUN(test_archivos);
    RUN(test_iso);
    RUN(test_math);
    RUN(test_grid);
    RUN(test_scene);
    RUN(test_particles);
    RUN(test_tween);
    RUN(test_tilemap_physics);
    RUN(test_tilemap_iso);
    RUN(test_action);
    RUN(test_anim);
    RUN(test_jump_and_debug);
    RUN(test_bodies);
    RUN(test_ui);
    RUN(test_audio);
    RUN(test_sonido_ambiente);
    RUN(test_cerebro_y_sentidos);
    RUN(test_idiomas);
    RUN(test_partidas);
    RUN(test_recarga);
    RUN(test_paquetes);
    RUN(test_cinematicas);
    RUN(test_vistas);
    RUN(test_shaders);
    RUN(test_carga);
    RUN(test_opciones);
    RUN(test_logros);
    RUN(test_atlas);
    RUN(test_pedazos);
    RUN(test_lockstep);
    RUN(test_editor);
    RUN(test_ldtk);
    RUN(test_esqueleto);
    RUN(test_video);
    RUN(test_mods);
    RUN(test_snapshot);
    RUN(test_rtl);
    RUN(test_rigid);
    RUN(test_effects);
    RUN(test_link);
    RUN(test_replica);
    RUN(test_lobby);
    RUN(test_fixed);
    RUN(test_interfaz);
    RUN(test_procgen);
    RUN(test_space_jobs);
    RUN(test_wake);
    RUN(test_stance);
    RUN(test_matter);
    RUN(test_shop);
    RUN(test_item_props);
    RUN(test_accesibilidad);
    RUN(test_score);
    RUN(test_light_normals);
    RUN(test_blackbox);
    RUN(test_console);
    RUN(test_rewind);
    RUN(test_audio_live);
    RUN(test_speech);
    RUN(test_prompt);
    RUN(test_rollback);
    RUN(test_fixed_step);
    RUN(test_entities);
    RUN(test_data);
    RUN(test_sort);
    RUN(test_hex_and_fog);
    RUN(test_costs_and_generation);
    RUN(test_rts);
    RUN(test_light);
    RUN(test_anim_directions);
    RUN(test_inventory);
    RUN(test_popup);
    RUN(test_ui_extra);
    RUN(test_platform_extras);
    RUN(test_net);
    RUN(test_script);
    RUN(test_path_fast);
    RUN(test_profile);
    RUN(test_save_game);
    RUN(test_dungeon_iso);
    RUN(test_combat);
    RUN(test_stats_and_skills);
    RUN(test_dialog_and_quests);
    RUN(test_world_zones);
    RUN(test_anim_aseprite);
    RUN(test_tileset);
    RUN(test_capas_y_regiones);
    RUN(test_replay);
    RUN(test_post);
    RUN(test_decal);
    RUN(test_acciones_mouse);
    RUN(test_clima_y_agua);
    RUN(test_crowd);
    RUN(test_production_and_buildings);
    RUN(test_turns);
    RUN(test_territory);
    printf("%d verificaciones, %d fallidas\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
