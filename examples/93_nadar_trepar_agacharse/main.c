/*
 * Ejemplo 93 - Nadar, trepar, agacharse
 *
 * Un explorador en un patio con un estanque hondo, un puente, una
 * enredadera y unos muretes. Donde esta decide la postura: en el agua nada
 * (lento, gasta aguante), en la enredadera trepa, y en el piso puede
 * agacharse. Cada postura deja hacer distintas cosas: nadando o trepando no
 * se usa el mandoble ni el arco, si la daga o la magia. Un arquero tira cada
 * dos segundos: agachado detras de un murete, la flecha pega en el murete.
 * Y lo que uno lleva pesa: con cota de malla o placas uno se hunde (no nada),
 * con placas no trepa, y el peso frena y cansa, mucho mas en el agua.
 *
 *   Flechas    caminar (un paso por casilla)
 *   C          agacharse / pararse
 *   1 2 3 4    daga, mandoble, arco, magia
 *   A          cambiar la armadura (ninguna, cuero, cota, placas)
 *   Espacio    usar el arma
 *   Esc        salir
 *
 * Novedades: fw_stance_create, fw_stance_free, fw_stance_set_terrain,
 * fw_stance_terrain, fw_stance_set_cover, fw_stance_set_speed,
 * fw_stance_set_stamina, fw_stance_set_allowed, fw_stance_speed,
 * fw_stance_stamina, fw_stance_allowed, fw_stance_allows, fw_stance_at,
 * fw_stance_covered, fw_stance_set_max_load, fw_stance_max_load,
 * fw_stance_set_load_effect, fw_stance_can_carry, fw_stance_speed_loaded,
 * fw_stance_stamina_loaded.
 */
#include <fw/fw.h>
#include <stdio.h>

#define ANCHO           320
#define ALTO            180
#define ZOOM            4
#define LADO            16      /* pixeles de una casilla */
#define CUADROS_PASO    8       /* cuadros que tarda un paso de pie */
#define AGUANTE_MAXIMO  60
#define CADA_FLECHA     120     /* cuadros entre flecha y flecha */
#define SE_VE_FLECHA    12      /* cuadros que se ve la flecha */
#define SE_VE_AVISO     60      /* cuadros que se ve lo que paso */

/* # pared, ~ agua honda, - puente, % enredadera, = murete, A el arquero */
static const char *PATIO =
    "####################\n"
    "#......%%..........#\n"
    "#......%%..~~~~~...#\n"
    "#..=...%%..~~~~~...#\n"
    "#..=.......~~-~~...#\n"
    "#..........~~-~~.A.#\n"
    "#......=...~~-~~...#\n"
    "#..........~~~~~...#\n"
    "#..................#\n"
    "####################\n";

static const char *NOMBRE_POSTURA[] = { "de pie", "agachado", "nadando", "trepando" };
static const char *NOMBRE_ARMA[] = { "daga", "mandoble", "arco", "magia" };
static const int   USA_ARMA[] = { FW_CAN_ONE_HAND, FW_CAN_TWO_HANDS, FW_CAN_BOW, FW_CAN_CAST };
static const int   PESO_ARMA[] = { 1, 3, 1, 1 };                    /* kilos */
static const char *NOMBRE_ARMADURA[] = { "sin armadura", "cuero", "cota", "placas" };
static const int   PESO_ARMADURA[] = { 0, 4, 12, 25 };

static FwGrid   patio;            /* el mapa */
static FwStance reglas;           /* que postura da cada casilla y que deja hacer */
static int      col = 4;          /* donde esta el explorador */
static int      fila = 8;
static int      agachado;         /* pidio agacharse (1) o no (0) */
static int      espera;           /* cuadros que faltan para poder dar otro paso */
static int      aguante = AGUANTE_MAXIMO;
static int      arma;             /* indice en NOMBRE_ARMA */
static int      armadura = 1;     /* indice en NOMBRE_ARMADURA */
static int      cuadro;           /* cuadros desde que empezo */
static int      flecha;           /* cuadros que le quedan a la flecha en pantalla */
static int      flecha_col;       /* donde pego la flecha */
static int      flecha_fila;
static int      aviso_tiempo;     /* cuadros que le quedan al aviso */
static char     aviso[64];        /* lo ultimo que paso */
static int      golpes;           /* flechas que le pegaron */

static void preparar_reglas(void)
{
    reglas = fw_stance_create();
    fw_stance_set_terrain(reglas, "~", FW_STANCE_SWIM);
    fw_stance_set_terrain(reglas, "%", FW_STANCE_CLIMB);
    fw_stance_set_cover(reglas, "=");
    fw_stance_set_stamina(reglas, FW_STANCE_SWIM, 4);      /* puntos por paso, en este ejemplo */
    fw_stance_set_stamina(reglas, FW_STANCE_CLIMB, 3);
}

static int postura(void)
{
    return fw_stance_at(reglas, patio, col, fila, agachado);
}

/* Los kilos que lleva encima */
static int carga(void)
{
    return PESO_ARMADURA[armadura] + PESO_ARMA[arma];
}

static void avisar(const char *texto)
{
    snprintf(aviso, sizeof aviso, "%s", texto);
    aviso_tiempo = SE_VE_AVISO;
}

/* Un paso hacia (dc, df) si se puede pisar y alcanza el aguante */
static void caminar(int dc, int df)
{
    int destino_col = col + dc;
    int destino_fila = fila + df;
    if (fw_grid_is(patio, destino_col, destino_fila, "#=A"))
        return;
    int destino = fw_stance_at(reglas, patio, destino_col, destino_fila, agachado);
    if (!fw_stance_can_carry(reglas, destino, carga())) {
        char texto[64];
        if (destino == FW_STANCE_SWIM)
            snprintf(texto, sizeof texto, "Con %s te hundis", NOMBRE_ARMADURA[armadura]);
        else
            snprintf(texto, sizeof texto, "Con %s no se trepa", NOMBRE_ARMADURA[armadura]);
        avisar(texto);
        return;
    }
    int gasto = (int)fw_stance_stamina_loaded(reglas, destino, carga());
    if (gasto > aguante) {
        avisar("Sin aguante: hay que descansar");
        return;
    }
    aguante -= gasto;
    col = destino_col;
    fila = destino_fila;
    espera = (int)(CUADROS_PASO / fw_stance_speed_loaded(reglas, destino, carga()));
}

static void usar_arma(void)
{
    char texto[64];
    if (fw_stance_allows(reglas, postura(), USA_ARMA[arma]))
        snprintf(texto, sizeof texto, "Usa %s %s", NOMBRE_ARMA[arma], NOMBRE_POSTURA[postura()]);
    else
        snprintf(texto, sizeof texto, "No se puede usar %s %s", NOMBRE_ARMA[arma],
                 NOMBRE_POSTURA[postura()]);
    avisar(texto);
}

/* Nadando o trepando no hay como sacarse ni ponerse nada */
static void cambiar_armadura(void)
{
    if (postura() >= FW_STANCE_SWIM) {
        avisar("Asi no se cambia la armadura");
        return;
    }
    armadura = (armadura + 1) % 4;
}

static void teclas(void)
{
    if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
    if (fw_was_key_pressed(FW_KEY_C))      agachado = 1 - agachado;
    if (fw_was_key_pressed(FW_KEY_1))      arma = 0;
    if (fw_was_key_pressed(FW_KEY_2))      arma = 1;
    if (fw_was_key_pressed(FW_KEY_3))      arma = 2;
    if (fw_was_key_pressed(FW_KEY_4))      arma = 3;
    if (fw_was_key_pressed(FW_KEY_A))      cambiar_armadura();
    if (fw_was_key_pressed(FW_KEY_SPACE))  usar_arma();
    if (espera > 0)
        return;
    if (fw_is_key_down(FW_KEY_LEFT))       caminar(-1, 0);
    else if (fw_is_key_down(FW_KEY_RIGHT)) caminar(1, 0);
    else if (fw_is_key_down(FW_KEY_UP))    caminar(0, -1);
    else if (fw_is_key_down(FW_KEY_DOWN))  caminar(0, 1);
}

/* El arquero tira: si el explorador esta tapado, pega en el murete */
static void tirar_flecha(void)
{
    int arquero_col = fw_grid_find_col(patio, "A");
    int arquero_fila = fw_grid_find_row(patio, "A");
    flecha = SE_VE_FLECHA;
    flecha_col = col;
    flecha_fila = fila;
    if (fw_stance_covered(reglas, patio, col, fila, arquero_col, arquero_fila, agachado)) {
        avisar("La flecha pega en el murete");
        return;
    }
    golpes++;
    avisar("La flecha te alcanza");
}

static void actualizar(void)
{
    cuadro++;
    if (espera > 0)
        espera--;
    if (postura() <= FW_STANCE_CROUCH && aguante < AGUANTE_MAXIMO && cuadro % 4 == 0)
        aguante++;                                 /* en el piso se recupera */
    if (cuadro % CADA_FLECHA == 0)
        tirar_flecha();
    if (flecha > 0)
        flecha--;
    if (aviso_tiempo > 0)
        aviso_tiempo--;
}

static FwColor color_de(int casilla)
{
    if (casilla == '#') return fw_rgb(60, 56, 64);
    if (casilla == '~') return fw_rgb(30, 60, 110);
    if (casilla == '-') return fw_rgb(110, 80, 50);
    if (casilla == '%') return fw_rgb(40, 100, 50);
    if (casilla == '=') return fw_rgb(120, 112, 100);
    return fw_rgb(34, 34, 40);
}

static void dibujar_patio(void)
{
    for (int f = 0; f < fw_grid_rows(patio); f++) {
        for (int c = 0; c < fw_grid_cols(patio); c++)
            fw_fill_rect(c * LADO, f * LADO, LADO, LADO, color_de(fw_grid_get(patio, c, f)));
    }
    int arquero_col = fw_grid_find_col(patio, "A");
    int arquero_fila = fw_grid_find_row(patio, "A");
    fw_fill_rect(arquero_col * LADO + 4, arquero_fila * LADO + 2, 8, 12, fw_rgb(170, 60, 50));
}

/* De pie, entero; agachado, la mitad; nadando, solo la cabeza; trepando, con los brazos */
static void dibujar_explorador(void)
{
    int x = col * LADO;
    int y = fila * LADO;
    FwColor color = fw_rgb(230, 200, 140);
    int ahora = postura();
    if (ahora == FW_STANCE_STAND)
        fw_fill_rect(x + 5, y + 2, 6, 13, color);
    if (ahora == FW_STANCE_CROUCH)
        fw_fill_rect(x + 4, y + 8, 8, 7, color);
    if (ahora == FW_STANCE_SWIM)
        fw_fill_rect(x + 5, y + 6, 6, 5, color);
    if (ahora == FW_STANCE_CLIMB) {
        fw_fill_rect(x + 5, y + 3, 6, 12, color);
        fw_fill_rect(x + 2, y + 2, 12, 2, color);
    }
}

static void dibujar_flecha(void)
{
    if (flecha <= 0)
        return;
    float desde_x = fw_grid_find_col(patio, "A") * LADO + 8.0f;
    float desde_y = fw_grid_find_row(patio, "A") * LADO + 8.0f;
    fw_draw_line(desde_x, desde_y, flecha_col * LADO + 8.0f, flecha_fila * LADO + 8.0f,
                 fw_rgb(240, 230, 200));
}

static void dibujar_interfaz(void)
{
    char texto[96];
    snprintf(texto, sizeof texto, "%s, aguante %d, %s, %s", NOMBRE_POSTURA[postura()], aguante,
             NOMBRE_ARMA[arma], NOMBRE_ARMADURA[armadura]);
    fw_draw_debug_text(texto, 4, ALTO - 18, fw_rgb(220, 220, 230));
    snprintf(texto, sizeof texto, "golpes %d", golpes);
    fw_draw_debug_text(texto, ANCHO - 76, 4, fw_rgb(220, 220, 230));
    if (aviso_tiempo > 0)
        fw_draw_debug_text(aviso, 4, ALTO - 9, fw_rgb(240, 200, 120));
}

int main(void)
{
    if (!fw_init("93 - Nadar, trepar, agacharse", ANCHO * ZOOM, ALTO * ZOOM, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
    patio = fw_grid_from_text(PATIO);
    preparar_reglas();

    while (fw_frame()) {
        /* entrada */
        teclas();

        /* logica */
        actualizar();

        /* dibujo */
        fw_clear(fw_rgb(10, 10, 14));
        dibujar_patio();
        dibujar_explorador();
        dibujar_flecha();

        /* interfaz */
        dibujar_interfaz();
    }

    fw_stance_free(reglas);
    fw_grid_free(patio);
    fw_shutdown();
    return 0;
}
