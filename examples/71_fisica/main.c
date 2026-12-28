/*
 * Ejemplo 71 - Fisica con rotacion y uniones
 *
 * Cuerpos rigidos que giran: una piramide de cajas, un auto con ruedas a
 * motor, un puente de tablas unidas por pines (se rompe si le pegan fuerte),
 * una bola de demolicion colgada de una cadena y un canion. Los golpes
 * fuertes sacan chispas. Todo lo mueve el motor; el juego solo dibuja.
 *
 *   Izquierda / Derecha   manejar el auto
 *   Espacio               disparar el canion
 *   Mouse (arrastrar)     agarrar cualquier cuerpo
 *   B                     ver las lineas de la fisica
 *   R                     armar todo de nuevo
 *   Esc                   salir
 *
 * Novedades: fw_rigid_set_gravity, fw_rigid_box, fw_rigid_circle,
 * fw_rigid_polygon, fw_rigid_draw, fw_rigid_draw_world, fw_rigid_clear,
 * fw_rigid_set_bounce, fw_rigid_set_velocity, fw_rigid_at, fw_rigid_count,
 * fw_rigid_hit_count, fw_rigid_hit_speed, fw_rigid_hit_x, fw_rigid_hit_y,
 * fw_joint_pin, fw_joint_distance, fw_joint_mouse, fw_joint_set_target,
 * fw_joint_set_motor, fw_joint_set_break_force, fw_joint_broken,
 * fw_joint_draw, fw_joint_free.
 */
#include <fw/fw.h>
#include <stdbool.h>
#include <stdio.h>

#define ANCHO          480
#define ALTO           270
#define MAX_CUERPOS    128
#define MAX_UNIONES    32
#define MAX_CHISPAS    16
#define TABLAS         8
#define ESLABONES      5
#define VELOCIDAD_AUTO 720
#define TORQUE_AUTO    3000
#define ALTURA_CADENA  36

typedef struct Cuerpo {
    FwRigid rigido;
    FwColor relleno;
} Cuerpo;

typedef struct Chispa {
    float x;
    float y;
    int   vida;
} Chispa;

static Cuerpo  cuerpos[MAX_CUERPOS];
static int     cantidad_cuerpos;
static FwJoint uniones[MAX_UNIONES];
static int     cantidad_uniones;
static FwJoint motor_trasero;
static FwJoint motor_delantero;
static FwJoint mano;
static Chispa  chispas[MAX_CHISPAS];
static int     golpes;
static int     disparos;
static bool    ver_lineas;

static FwRigid agregar(FwRigid rigido, FwColor relleno)
{
    if (cantidad_cuerpos < MAX_CUERPOS) {
        cuerpos[cantidad_cuerpos].rigido = rigido;
        cuerpos[cantidad_cuerpos].relleno = relleno;
        cantidad_cuerpos++;
    }
    return rigido;
}

static FwJoint unir(FwJoint union_nueva)
{
    if (cantidad_uniones < MAX_UNIONES)
        uniones[cantidad_uniones++] = union_nueva;
    return union_nueva;
}

static void armar_escenario(void)
{
    FwColor piedra = fw_rgb(70, 64, 60);
    agregar(fw_rigid_box(ANCHO / 2, ALTO - 10, ANCHO, 20, 0), piedra);
    agregar(fw_rigid_box(5, ALTO / 2, 10, ALTO, 0), piedra);
    agregar(fw_rigid_box(ANCHO - 5, ALTO / 2, 10, ALTO, 0), piedra);
    agregar(fw_rigid_polygon(130, 250, "-30,0 30,0 30,-14", 0), piedra);   /* rampa */
}

static void armar_piramide(void)
{
    FwColor madera = fw_rgb(150, 100, 56);
    for (int fila = 0; fila < 5; fila++) {
        for (int i = 0; i < 5 - fila; i++) {
            float x = 380 + (i - (4 - fila) * 0.5f) * 17;
            float y = 242 - fila * 16.5f;
            agregar(fw_rigid_box(x, y, 16, 16, 1), madera);
        }
    }
}

static void armar_auto(void)
{
    FwRigid chasis = agregar(fw_rigid_box(50, 226, 44, 10, 1), fw_rgb(170, 50, 40));
    FwRigid trasera = agregar(fw_rigid_circle(36, 238, 8, 1), fw_rgb(40, 40, 44));
    FwRigid delantera = agregar(fw_rigid_circle(64, 238, 8, 1), fw_rgb(40, 40, 44));
    fw_rigid_set_friction(trasera, 1.2f);
    fw_rigid_set_friction(delantera, 1.2f);
    motor_trasero = unir(fw_joint_pin(chasis, trasera, 36, 238));
    motor_delantero = unir(fw_joint_pin(chasis, delantera, 64, 238));
}

static void armar_puente(void)
{
    FwColor piedra = fw_rgb(90, 84, 78);
    FwColor tabla = fw_rgb(120, 84, 50);
    agregar(fw_rigid_box(185, 215, 10, 70, 0), piedra);
    agregar(fw_rigid_box(305, 215, 10, 70, 0), piedra);
    float ancho_tabla = 100.0f / TABLAS;
    FwRigid anterior = 0;
    for (int i = 0; i < TABLAS; i++) {
        float x = 195 + (i + 0.5f) * ancho_tabla;
        FwRigid actual = agregar(fw_rigid_box(x, 182, ancho_tabla - 1, 4, 1), tabla);
        FwJoint pin = unir(fw_joint_pin(anterior, actual, 195 + i * ancho_tabla, 182));
        fw_joint_set_break_force(pin, 2500);
        anterior = actual;
    }
    FwJoint ultimo = unir(fw_joint_pin(anterior, 0, 295, 182));
    fw_joint_set_break_force(ultimo, 2500);
    agregar(fw_rigid_circle(250, 160, 7, 1), fw_rgb(90, 140, 170));
}

static void armar_bola_de_demolicion(void)
{
    FwRigid anterior = 0;
    float x = 240;
    for (int i = 0; i < ESLABONES; i++) {
        float siguiente_x = 240 - (i + 1) * 15.0f;
        FwColor gris = fw_rgb(120, 120, 130);
        FwRigid eslabon = agregar(fw_rigid_circle(siguiente_x, ALTURA_CADENA, 2, 0.5f), gris);
        float y = ALTURA_CADENA;
        unir(fw_joint_distance(anterior, x, y, eslabon, siguiente_x, y));
        anterior = eslabon;
        x = siguiente_x;
    }
    FwRigid bola = agregar(fw_rigid_circle(x - 12, ALTURA_CADENA, 10, 6), fw_rgb(50, 50, 56));
    unir(fw_joint_distance(anterior, x, ALTURA_CADENA, bola, x - 12, ALTURA_CADENA));
}

static void armar_todo(void)
{
    fw_rigid_clear();
    cantidad_cuerpos = 0;
    cantidad_uniones = 0;
    mano = 0;
    disparos = 0;
    fw_rigid_set_gravity(0, 600);
    armar_escenario();
    armar_piramide();
    armar_auto();
    armar_puente();
    armar_bola_de_demolicion();
}

static void disparar(void)
{
    FwRigid bala = agregar(fw_rigid_circle(30, 120, 5, 8), fw_rgb(30, 30, 30));
    fw_rigid_set_bounce(bala, 0.3f);
    fw_rigid_set_velocity(bala, 420, -120 + disparos * 40);
    disparos = (disparos + 1) % 4;
}

static void manejar_auto(void)
{
    float eje = 0;
    if (fw_is_key_down(FW_KEY_RIGHT))
        eje = eje + 1;
    if (fw_is_key_down(FW_KEY_LEFT))
        eje = eje - 1;
    float torque = eje != 0 ? TORQUE_AUTO : 50;            /* sin teclas: frena un poco */
    fw_joint_set_motor(motor_trasero, eje * VELOCIDAD_AUTO, torque);
    fw_joint_set_motor(motor_delantero, eje * VELOCIDAD_AUTO, torque);
}

static void manejar_mouse(void)
{
    float x = fw_mouse_x();
    float y = fw_mouse_y();
    if (fw_was_mouse_pressed(FW_MOUSE_LEFT)) {
        FwRigid tocado = fw_rigid_at(x, y);
        if (tocado && fw_rigid_mass(tocado) > 0)
            mano = fw_joint_mouse(tocado, x, y, 0);
    }
    if (mano && fw_joint_is_valid(mano))
        fw_joint_set_target(mano, x, y);
    if (fw_was_mouse_released(FW_MOUSE_LEFT) && mano) {
        fw_joint_free(mano);
        mano = 0;
    }
}

static void juntar_chispas(void)
{
    for (int i = 0; i < fw_rigid_hit_count(); i++) {
        if (fw_rigid_hit_speed(i) < 150)
            continue;
        golpes++;
        Chispa *chispa = &chispas[golpes % MAX_CHISPAS];
        chispa->x = fw_rigid_hit_x(i);
        chispa->y = fw_rigid_hit_y(i);
        chispa->vida = 12;
    }
}

static void dibujar(void)
{
    fw_clear(fw_rgb(28, 26, 32));
    FwColor borde = fw_rgba(0, 0, 0, 160);
    for (int i = 0; i < cantidad_cuerpos; i++)
        fw_rigid_draw(cuerpos[i].rigido, cuerpos[i].relleno, borde);
    for (int i = 0; i < cantidad_uniones; i++) {
        bool es_cadena = fw_joint_type(uniones[i]) == FW_JOINT_TYPE_DISTANCE;
        if (es_cadena)
            fw_joint_draw(uniones[i], fw_rgb(150, 150, 160));
    }
    if (mano)
        fw_joint_draw(mano, fw_rgb(250, 220, 120));
    for (int i = 0; i < MAX_CHISPAS; i++) {
        if (chispas[i].vida <= 0)
            continue;
        fw_fill_circle(chispas[i].x, chispas[i].y, chispas[i].vida * 0.5f, fw_rgb(255, 210, 120));
        chispas[i].vida--;
    }
    if (ver_lineas)
        fw_rigid_draw_world(fw_rgb(120, 255, 140));
}

static void dibujar_ayuda(void)
{
    int rotas = 0;
    for (int i = 0; i < cantidad_uniones; i++) {
        if (fw_joint_broken(uniones[i]))
            rotas++;
    }
    char linea[96];
    int total = fw_rigid_count();
    snprintf(linea, sizeof linea, "cuerpos %d  golpes fuertes %d  uniones rotas %d", total, golpes,
             rotas);
    fw_draw_debug_text(linea, 14, 8, fw_rgb(220, 210, 190));
    FwColor gris = fw_rgb(170, 160, 150);
    fw_draw_debug_text("Flechas auto  Espacio canion  Mouse agarrar", 14, ALTO - 18, gris);
    fw_draw_debug_text("B lineas  R de nuevo  Esc salir", 14, ALTO - 9, gris);
}

int main(void)
{
    if (!fw_init("71 - Fisica con rotacion y uniones", ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_LETTERBOX);
    armar_todo();

    while (fw_frame()) {
        if (fw_was_key_pressed(FW_KEY_ESCAPE))
            fw_quit();
        if (fw_was_key_pressed(FW_KEY_R))
            armar_todo();
        if (fw_was_key_pressed(FW_KEY_SPACE))
            disparar();
        if (fw_was_key_pressed(FW_KEY_B))
            ver_lineas = !ver_lineas;
        manejar_auto();
        manejar_mouse();
        juntar_chispas();
        dibujar();
        dibujar_ayuda();
    }

    fw_shutdown();
    return 0;
}
