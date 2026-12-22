"""Ejemplo 33 - Mazmorra isometrica (accion y rol)

Un aventurero baja por una mazmorra hecha al azar: salas, pasillos,
monstruos que lo persiguen cuando lo ven y botin que queda en el piso.

  Click en el piso       caminar hasta ahi (esquivando paredes)
  Click en un monstruo   ir hasta el y pegarle
  Click derecho o Q      tomar una pocion
  Escalera (amarilla)    bajar al nivel siguiente
  Esc                    salir

Todo se dibuja con cajas de color, sin imagenes. El mapa es una grilla
isometrica: caminos, niebla y mouse funcionan igual que en una cuadrada.
Los monstruos solo persiguen si tienen linea de vista.

Novedades: FW_GRID_ISO, fw_iso_draw_box, fw_grid_dungeon, fw_room_count,
fw_room_col, fw_room_row, fw_room_cols, fw_room_rows, fw_room_center_col,
fw_room_center_row, fw_grid_can_see, fw_random_pick.
"""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO_PANTALLA, ALTO_PANTALLA = 480, 270    # pantalla logica
ZOOM = 1.5
ANCHO_CASILLA, ALTO_CASILLA = 32, 16        # pixeles del rombo
COLUMNAS, FILAS = 48, 36
SALAS = 12              # las que se intentan poner en cada nivel
SALA_MINIMA = 4         # casillas de lado
SALA_MAXIMA = 8
PISABLE = ".>"          # piso y escalera
PARED = "#"
RADIO_LUZ = 6           # casillas que alumbra el aventurero
ALTO_PARED = 18         # pixeles
ALTO_PARED_BAJA = 4     # las de adelante, cerca del aventurero
CERCA = 3               # casillas
MAX_MONSTRUOS = 40
MAX_PISO = 64           # objetos tirados
MAX_CAMINO = 256        # pasos
VIDA_MAXIMA = 100
CURA = 40               # vida que da una pocion
VELOCIDAD_HEROE = 4.0   # casillas por segundo
PAUSA_GOLPE = 0.5       # segundos entre golpes del aventurero
DANO_MINIMO = 5
DANO_MAXIMO = 12
VISION = 8              # casillas: mas lejos los monstruos no ven
BOTIN = "45,30,25"      # pesos de oro, pocion y nada

RATA, GUARDIAN = 0, 1


class TipoDeMonstruo:
    def __init__(self, nombre, vida, dano_minimo, dano_maximo, velocidad, pausa_golpe,
                 lado, alto, color):
        self.nombre = nombre
        self.vida = vida
        self.dano_minimo = dano_minimo
        self.dano_maximo = dano_maximo
        self.velocidad = velocidad        # casillas por segundo
        self.pausa_golpe = pausa_golpe    # segundos entre golpes
        self.lado = lado                  # la caja: lado en casillas
        self.alto = alto                  # y alto en pixeles
        self.color = color


TIPOS = [
    TipoDeMonstruo("Rata de cripta",    14, 2, 5, 3.0, 0.8, 0.35, 10, 0x8C6E5AFF),
    TipoDeMonstruo("Guardian de hueso", 40, 4, 9, 1.6, 1.3, 0.5,  24, 0xD8D2BEFF),
]


class Caminante:
    """Algo que camina de casilla en casilla sin saltar."""
    def __init__(self):
        self.col = 0.0              # donde esta (entre dos casillas mientras camina)
        self.fila = 0.0
        self.destino_col = 0        # la casilla a la que va, o en la que esta
        self.destino_fila = 0


class Monstruo:
    def __init__(self, tipo):
        self.cuerpo = Caminante()
        self.tipo = tipo
        self.vida = TIPOS[tipo].vida
        self.espera = 0.0           # segundos hasta que pueda pegar otra vez
        self.vivo = True


CLASE_ORO, CLASE_POCION = 0, 1


class ObjetoEnElPiso:
    def __init__(self, col, fila, clase, cantidad):
        self.col = col
        self.fila = fila
        self.clase = clase          # CLASE_ORO o CLASE_POCION
        self.cantidad = cantidad    # monedas


mapa = 0
niebla = 0
heroe = Caminante()
vida = VIDA_MAXIMA
oro = 0
pociones = 1
nivel = 1
espera_heroe = 0.0      # segundos hasta el proximo golpe
objetivo = -1           # el monstruo al que va a pegar; -1 ninguno
camino = []             # [(col, fila), ...]
paso_actual = 0
monstruos = []
piso = []               # objetos tirados
aviso = ""              # lo ultimo que paso, arriba de todo


def colocar(caminante, col, fila):
    caminante.col = col
    caminante.fila = fila
    caminante.destino_col = col
    caminante.destino_fila = fila


def avanzar(caminante, velocidad, dt):
    """Camina hacia su casilla de destino; verdadero cuando ya llego."""
    destino_col = caminante.destino_col
    destino_fila = caminante.destino_fila
    paso = velocidad * dt
    col = fw_move_towards_x(caminante.col, caminante.fila, destino_col, destino_fila, paso)
    fila = fw_move_towards_y(caminante.col, caminante.fila, destino_col, destino_fila, paso)
    caminante.col = col
    caminante.fila = fila
    return col == destino_col and fila == destino_fila


def monstruo_en(col, fila):
    """El monstruo vivo que esta en (o va hacia) esa casilla; -1 si no hay."""
    for i, monstruo in enumerate(monstruos):
        cuerpo = monstruo.cuerpo
        if monstruo.vivo and cuerpo.destino_col == col and cuerpo.destino_fila == fila:
            return i
    return -1


def ocupada(col, fila):
    if heroe.destino_col == col and heroe.destino_fila == fila:
        return True
    return monstruo_en(col, fila) >= 0


def monstruo_bajo_el_mouse():
    """El monstruo bajo el mouse, si se ve; -1 si no hay."""
    col = fw_grid_mouse_col(mapa)
    fila = fw_grid_mouse_row(mapa)
    if not fw_fog_is_visible(niebla, col, fila):
        return -1
    return monstruo_en(col, fila)


def mostrar_numero(col, fila, texto, color):
    """Los numeros salen arriba de la cabeza."""
    x = fw_iso_to_world_x(col + 0.5, fila + 0.5, 0)
    y = fw_iso_to_world_y(col + 0.5, fila + 0.5, 30)
    fw_popup_add(x, y, texto, color)


def poner_monstruos():
    """De 1 a 3 monstruos por sala, menos en la primera (la entrada)."""
    monstruos.clear()
    pesos = "80,20" if nivel == 1 else "50,50"      # ratas y guardianes
    for sala in range(1, fw_room_count()):
        cuantos = fw_random_int(1, 3)
        for _ in range(cuantos):
            if len(monstruos) == MAX_MONSTRUOS:
                return
            col = fw_room_col(sala) + fw_random_int(0, fw_room_cols(sala) - 1)
            fila = fw_room_row(sala) + fw_random_int(0, fw_room_rows(sala) - 1)
            if ocupada(col, fila) or not fw_grid_is(mapa, col, fila, "."):
                continue
            monstruo = Monstruo(fw_random_pick(pesos))
            colocar(monstruo.cuerpo, col, fila)
            monstruos.append(monstruo)


def volver_a_la_entrada():
    global objetivo, camino
    colocar(heroe, fw_room_center_col(0), fw_room_center_row(0))
    camino = []
    objetivo = -1


def nivel_nuevo():
    global mapa, niebla, aviso
    if mapa:
        fw_fog_free(niebla)
        fw_grid_free(mapa)
    mapa = fw_grid_create(COLUMNAS, FILAS, ord("#"))
    fw_grid_set_shape(mapa, FW_GRID_ISO)
    fw_grid_set_cell_size(mapa, ANCHO_CASILLA, ALTO_CASILLA)
    fw_grid_dungeon(mapa, fw_random_int(1, 100000), SALAS, SALA_MINIMA, SALA_MAXIMA,
                    PARED, ".")
    fw_grid_set_color(mapa, ".", fw_rgb(70, 64, 58))
    fw_grid_set_color(mapa, ">", fw_rgb(200, 170, 60))
    fw_grid_set_color(mapa, "#", fw_rgb(40, 36, 34))

    # la escalera, en la ultima sala: la mas lejos de la entrada
    ultima = fw_room_count() - 1
    fw_grid_set(mapa, fw_room_center_col(ultima), fw_room_center_row(ultima), ord(">"))

    niebla = fw_fog_create(mapa)
    fw_fog_set_blockers(niebla, PARED)
    fw_fog_set_colors(niebla, FW_BLACK, fw_rgba(0, 0, 0, 150))
    volver_a_la_entrada()
    piso.clear()
    poner_monstruos()
    aviso = f"Nivel {nivel}"


def ir_a(col, fila):
    global camino, paso_actual
    pasos = fw_grid_find_path(mapa, heroe.destino_col, heroe.destino_fila, col, fila,
                              PISABLE, FW_TRUE)
    pasos = min(pasos, MAX_CAMINO)
    camino = [(fw_path_col(i), fw_path_row(i)) for i in range(pasos)]
    paso_actual = 0


def click_izquierdo():
    global objetivo, camino
    monstruo = monstruo_bajo_el_mouse()
    if monstruo >= 0:
        objetivo = monstruo
        camino = []
        return
    col = fw_grid_mouse_col(mapa)
    fila = fw_grid_mouse_row(mapa)
    if fw_fog_state(niebla, col, fila) == FW_FOG_HIDDEN:
        return                      # no se camina a lo que nunca se vio
    objetivo = -1
    ir_a(col, fila)


def tomar_pocion():
    global pociones, vida
    if pociones == 0 or vida == VIDA_MAXIMA:
        return
    pociones -= 1
    vida = min(VIDA_MAXIMA, vida + CURA)
    mostrar_numero(heroe.col, heroe.fila, "+40", fw_rgb(90, 230, 110))


def soltar_botin(col, fila):
    """Al morir, un monstruo puede dejar oro o una pocion."""
    que = fw_random_pick(BOTIN)
    if que == 2 or len(piso) == MAX_PISO:
        return
    clase = CLASE_ORO if que == 0 else CLASE_POCION
    piso.append(ObjetoEnElPiso(col, fila, clase, fw_random_int(5, 15) * nivel))


def golpear_monstruo(indice):
    global objetivo, aviso
    monstruo = monstruos[indice]
    dano = fw_random_int(DANO_MINIMO, DANO_MAXIMO)
    mostrar_numero(monstruo.cuerpo.col, monstruo.cuerpo.fila, f"{dano}", FW_WHITE)
    monstruo.vida -= dano
    if monstruo.vida > 0:
        return
    monstruo.vivo = False
    objetivo = -1
    soltar_botin(monstruo.cuerpo.destino_col, monstruo.cuerpo.destino_fila)
    aviso = f"Cayo: {TIPOS[monstruo.tipo].nombre}"


def levantar_objetos():
    """Lo que hay en la casilla del aventurero pasa a ser suyo."""
    global oro, pociones
    for objeto in list(piso):
        if objeto.col != heroe.destino_col or objeto.fila != heroe.destino_fila:
            continue
        if objeto.clase == CLASE_ORO:
            oro += objeto.cantidad
            mostrar_numero(heroe.col, heroe.fila, f"+{objeto.cantidad} oro", FW_YELLOW)
        else:
            pociones += 1
            mostrar_numero(heroe.col, heroe.fila, "pocion", fw_rgb(240, 90, 90))
        piso.remove(objeto)


def decidir_heroe():
    """Cada vez que el aventurero llega a una casilla decide que hace."""
    global nivel, espera_heroe, camino, paso_actual
    levantar_objetos()
    if fw_grid_is(mapa, heroe.destino_col, heroe.destino_fila, ">"):
        nivel += 1
        nivel_nuevo()
        return
    if objetivo >= 0:
        cuerpo = monstruos[objetivo].cuerpo
        distancia = fw_grid_distance(mapa, heroe.destino_col, heroe.destino_fila,
                                     cuerpo.destino_col, cuerpo.destino_fila)
        if distancia <= 1:
            if espera_heroe <= 0:
                golpear_monstruo(objetivo)
                espera_heroe = PAUSA_GOLPE
            return
        ir_a(cuerpo.destino_col, cuerpo.destino_fila)    # se movio
    if paso_actual >= len(camino):
        return
    col, fila = camino[paso_actual]
    if ocupada(col, fila):
        camino = []                 # alguien se puso en el medio
        return
    heroe.destino_col = col
    heroe.destino_fila = fila
    paso_actual += 1


def actualizar_heroe(dt):
    global espera_heroe
    espera_heroe -= dt
    if avanzar(heroe, VELOCIDAD_HEROE, dt):
        decidir_heroe()


def pegar_al_heroe(monstruo):
    global vida, oro, aviso
    tipo = TIPOS[monstruo.tipo]
    dano = fw_random_int(tipo.dano_minimo, tipo.dano_maximo)
    mostrar_numero(heroe.col, heroe.fila, f"-{dano}", FW_RED)
    vida -= dano
    if vida > 0:
        return
    vida = VIDA_MAXIMA
    oro //= 2
    volver_a_la_entrada()
    aviso = "Caiste: perdiste la mitad del oro"


def actualizar_monstruo(monstruo, dt):
    """Pega si esta al lado; si ve al aventurero, da un paso hacia el."""
    tipo = TIPOS[monstruo.tipo]
    monstruo.espera -= dt
    if not avanzar(monstruo.cuerpo, tipo.velocidad, dt):
        return
    col = monstruo.cuerpo.destino_col
    fila = monstruo.cuerpo.destino_fila
    distancia = fw_grid_distance(mapa, col, fila, heroe.destino_col, heroe.destino_fila)
    if distancia <= 1:
        if monstruo.espera <= 0:
            pegar_al_heroe(monstruo)
            monstruo.espera = tipo.pausa_golpe
        return
    if distancia > VISION:
        return
    if not fw_grid_can_see(mapa, col, fila, heroe.destino_col, heroe.destino_fila, PARED):
        return
    pasos = fw_grid_find_path(mapa, col, fila, heroe.destino_col, heroe.destino_fila,
                              PISABLE, FW_TRUE)
    if pasos == 0:
        return
    siguiente_col = fw_path_col(0)
    siguiente_fila = fw_path_row(0)
    if ocupada(siguiente_col, siguiente_fila):
        return
    monstruo.cuerpo.destino_col = siguiente_col
    monstruo.cuerpo.destino_fila = siguiente_fila


def seguir_con_la_camara():
    x = fw_iso_to_world_x(heroe.col + 0.5, heroe.fila + 0.5, 0)
    y = fw_iso_to_world_y(heroe.col + 0.5, heroe.fila + 0.5, 0)
    fw_camera_set(x, y, ZOOM, 0)


def dibujar_paredes():
    """Las paredes que ya se vieron: mas oscuras si ahora no se ven. Las que
    estan delante del aventurero y cerca van bajas: si no, lo taparian."""
    profundidad_heroe = heroe.destino_col + heroe.destino_fila
    for fila in range(FILAS):
        for col in range(COLUMNAS):
            if not fw_grid_is(mapa, col, fila, PARED):
                continue
            estado = fw_fog_state(niebla, col, fila)
            if estado == FW_FOG_HIDDEN:
                continue
            color = fw_rgb(120, 104, 92)
            if estado == FW_FOG_SEEN:
                color = fw_rgb(50, 44, 40)
            alto = ALTO_PARED
            delante = col + fila > profundidad_heroe
            distancia = fw_grid_distance(mapa, col, fila, heroe.destino_col, heroe.destino_fila)
            if delante and distancia <= CERCA:
                alto = ALTO_PARED_BAJA
            fw_iso_draw_box(col, fila, 0, 1, alto, color)


def dibujar_objetos():
    for objeto in piso:
        if fw_fog_state(niebla, objeto.col, objeto.fila) == FW_FOG_HIDDEN:
            continue
        if objeto.clase == CLASE_ORO:
            fw_iso_draw_box(objeto.col, objeto.fila, 0, 0.25, 4, fw_rgb(240, 200, 60))
        else:
            fw_iso_draw_box(objeto.col, objeto.fila, 0, 0.2, 8, fw_rgb(220, 50, 60))


def dibujar_monstruos():
    """Solo los que se ven: la niebla los tapa."""
    bajo_el_mouse = monstruo_bajo_el_mouse()
    for i, monstruo in enumerate(monstruos):
        cuerpo = monstruo.cuerpo
        tipo = TIPOS[monstruo.tipo]
        if not monstruo.vivo:
            continue
        if not fw_fog_is_visible(niebla, cuerpo.destino_col, cuerpo.destino_fila):
            continue
        color = tipo.color
        if i == bajo_el_mouse or i == objetivo:
            color = fw_color_lerp(color, fw_rgb(255, 80, 80), 0.5)    # rojizo: se le pega
        fw_iso_draw_box(cuerpo.col, cuerpo.fila, 0, tipo.lado, tipo.alto, color)


def dibujar_barras_de_vida():
    """Arriba de los monstruos heridos que se ven."""
    for monstruo in monstruos:
        tipo = TIPOS[monstruo.tipo]
        if not monstruo.vivo or monstruo.vida == tipo.vida:
            continue
        if not fw_fog_is_visible(niebla, monstruo.cuerpo.destino_col, monstruo.cuerpo.destino_fila):
            continue
        x = fw_iso_to_world_x(monstruo.cuerpo.col + 0.5, monstruo.cuerpo.fila + 0.5, 0)
        y = fw_iso_to_world_y(monstruo.cuerpo.col + 0.5, monstruo.cuerpo.fila + 0.5,
                              tipo.alto + 6)
        lleno = 16 * monstruo.vida / tipo.vida
        fw_fill_rect(x - 8, y, 16, 2, fw_rgb(60, 20, 20))
        fw_fill_rect(x - 8, y, lleno, 2, FW_RED)


def dibujar_mazmorra():
    """Piso y niebla primero; las cajas se ordenan solas por profundidad."""
    fw_clear(FW_BLACK)
    fw_grid_draw(mapa)
    fw_fog_draw(niebla)

    col = fw_grid_mouse_col(mapa)
    fila = fw_grid_mouse_row(mapa)
    if fw_fog_state(niebla, col, fila) != FW_FOG_HIDDEN:
        fw_iso_draw_diamond(col, fila, 0, fw_rgba(255, 255, 255, 120), FW_FALSE)

    dibujar_paredes()
    dibujar_objetos()
    dibujar_monstruos()
    fw_iso_draw_box(heroe.col, heroe.fila, 0, 0.4, 22, fw_rgb(70, 120, 230))
    dibujar_barras_de_vida()        # dibujar otra cosa vacia la cola de cajas antes
    fw_popup_draw()


def dibujar_orbe_de_vida():
    """Un circulo rojo lleno hasta la altura de la vida: se recorta con fw_clip_set."""
    radio = 26
    centro_x = 34
    centro_y = ALTO_PANTALLA - 34
    alto_lleno = 2 * radio * vida // VIDA_MAXIMA
    fw_fill_circle(centro_x, centro_y, radio, fw_rgb(50, 10, 14))
    fw_clip_set(centro_x - radio, centro_y + radio - alto_lleno, 2 * radio, alto_lleno)
    fw_fill_circle(centro_x, centro_y, radio, fw_rgb(200, 30, 40))
    fw_clip_reset()
    fw_draw_circle(centro_x, centro_y, radio, fw_rgb(150, 130, 100))
    texto = f"{vida}"
    ancho_texto = fw_text_width(FW_NONE, texto)
    fw_draw_debug_text(texto, centro_x - ancho_texto / 2, centro_y - 4, FW_WHITE)


def dibujar_interfaz():
    fw_camera_reset()
    dibujar_orbe_de_vida()
    texto = f"Nivel {nivel}   Oro {oro}   Pociones {pociones} (Q)"
    fw_draw_debug_text(texto, 72, ALTO_PANTALLA - 14, FW_WHITE)
    fw_draw_debug_text(aviso, 8, 8, fw_rgb(230, 210, 160))

    monstruo = monstruo_bajo_el_mouse()
    if monstruo >= 0:
        nombre = TIPOS[monstruos[monstruo].tipo].nombre
        x = (ANCHO_PANTALLA - fw_text_width(FW_NONE, nombre)) / 2
        fw_draw_debug_text(nombre, x, 24, fw_rgb(255, 140, 140))


if not fw_init("33 - Mazmorra isometrica", ANCHO_PANTALLA * 2, ALTO_PANTALLA * 2, 0):
    sys.exit(1)
fw_set_logical_size(ANCHO_PANTALLA, ALTO_PANTALLA, FW_SCALE_LETTERBOX)
fw_iso_setup(ANCHO_CASILLA, ALTO_CASILLA)       # el mismo rombo que la grilla
fw_random_randomize()
nivel_nuevo()

while fw_frame():
    dt = fw_delta()

    # camara: antes de leer el mouse, que se pasa al mundo con ella
    seguir_con_la_camara()

    # entrada
    if fw_was_mouse_pressed(FW_MOUSE_LEFT):
        click_izquierdo()
    if fw_was_mouse_pressed(FW_MOUSE_RIGHT):
        tomar_pocion()
    if fw_was_key_pressed(FW_KEY_Q):
        tomar_pocion()
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()

    # logica
    actualizar_heroe(dt)
    for monstruo in monstruos:
        if monstruo.vivo:
            actualizar_monstruo(monstruo, dt)
    fw_fog_begin(niebla)
    fw_fog_reveal(niebla, heroe.destino_col, heroe.destino_fila, RADIO_LUZ)

    # dibujo
    dibujar_mazmorra()

    # interfaz
    dibujar_interfaz()

fw_shutdown()
