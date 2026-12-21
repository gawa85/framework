/* test_core.c - Tests del nucleo usando el backend null (sin ventana). */
#include <fw/fw.h>
#include "core/fw_internal.h"
#include "core/fw_handles.h"
#include "backend/null/fw_backend_null.h"
#include <stdio.h>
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
    printf("%d verificaciones, %d fallidas\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
