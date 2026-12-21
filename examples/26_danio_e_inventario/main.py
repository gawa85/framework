"""Ejemplo 26 - Numeros de dano e inventario con arrastrar y soltar (estilo Diablo)
 - Click sobre un esqueleto: le pegas. El dano sale flotando (fw_popup);
   los criticos salen grandes y amarillos. El arma equipada cambia el dano.
 - Al morir tira un objeto al piso: click para agarrarlo y llevalo a la
   mochila. Cada objeto ocupa su tamano en casillas (la espada 1x3).
 - Ranuras de equipo (arma, escudo, anillo, casco) que solo aceptan su tipo.
   Soltar sobre otro objeto los cambia. Soltar en el piso lo tira.
 - Click derecho en una pocion: te curas. Los esqueletos tambien pegan.
Novedades: fw_popup_add/_ex/draw, fw_item_set_size/kind, fw_inv_create,
fw_inv_set_layout/single/accept, fw_inv_add, fw_inv_update, fw_inv_draw,
fw_inv_held/_x/_y, fw_inv_hold, fw_inv_release, fw_inv_hovered_item.
"""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

VARIOS, ARMA, ESCUDO, ANILLO, CASCO, POCION = range(6)                 # tipos (0..31)
T_ESPADA, T_HACHA, T_ESCUDO, T_POCION, T_ANILLO, T_CASCO = range(6)
NOMBRE = ["Espada (6-10)", "Hacha (9-16)", "Escudo (-2 dano)", "Pocion (+25 vida)", "Anillo (+20% critico)", "Casco (-1 dano)"]
COLS, FILAS = [1, 2, 2, 1, 1, 2], [3, 3, 2, 1, 1, 2]
HOJA_X = [0, 16, 48, 80, 96, 112]
CLASE = [ARMA, ARMA, ESCUDO, POCION, ANILLO, CASCO]

tipo_de = {}                      # cada objeto es un numero; aca su tipo
siguiente = 1


def nuevo_objeto(tipo):
    global siguiente
    id_ = siguiente
    siguiente += 1
    tipo_de[id_] = tipo
    fw_item_set_size(id_, COLS[tipo], FILAS[tipo])
    fw_item_set_kind(id_, CLASE[tipo])
    return id_


def icono(id_, x, y, w, h):
    """Icono entrando en el rectangulo sin deformarse."""
    t = tipo_de[id_]
    sw, sh = COLS[t] * 16, FILAS[t] * 16
    s = min(w / sw, h / sh)
    fw_draw_texture_ex(iconos, HOJA_X[t], 0, sw, sh, x + (w - sw * s) / 2, y + (h - sh * s) / 2, sw * s, sh * s, 0, 0, 0, FW_FLIP_NONE, FW_WHITE)


def equipado(ranura):
    id_ = fw_inv_item(ranura, 0)
    return tipo_de[id_] if id_ else -1


if not fw_init("26 - Dano e inventario", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX)
iconos = fw_texture_load("assets/objetos.png")
hoja_heroe, hoja_esq = fw_texture_load("assets/heroe.png"), fw_texture_load("assets/esqueleto.png")
if not iconos or not hoja_heroe or not hoja_esq:
    print("Faltan imagenes:", fw_last_error())
    fw_shutdown()
    sys.exit(1)

mochila = fw_inv_create(10, 6)
fw_inv_set_layout(mochila, 270, 140, 20)
TITULO = ["Arma", "Escudo", "Anillo", "Casco"]
ranura = []
for i, acepta in enumerate([ARMA, ESCUDO, ANILLO, CASCO]):
    r = fw_inv_create(1, 1)
    fw_inv_set_layout(r, 272 + i * 52, 40, 40)
    fw_inv_set_single(r, True)                       # un objeto, de cualquier tamano
    fw_inv_set_accept(r, 1 << acepta)
    ranura.append(r)
fw_inv_add(ranura[0], nuevo_objeto(T_ESPADA))
fw_inv_add(mochila, nuevo_objeto(T_POCION))
fw_inv_add(mochila, nuevo_objeto(T_POCION))
fw_inv_add(mochila, nuevo_objeto(T_ESCUDO))

esqueletos = [{"x": 50, "y": 100, "vida": 40, "muerto": 0}, {"x": 125, "y": 80, "vida": 40, "muerto": 0},
              {"x": 200, "y": 100, "vida": 40, "muerto": 0}]
piso = []                         # [id, x, y]
vida, proximo_golpe = 100, 2.0

while fw_frame():
    dt, mx, my = fw_delta(), fw_mouse_x(), fw_mouse_y()
    en_panel = mx >= 260

    # Inventario: agarrar, soltar, cambiar
    fw_inv_update(mochila)
    for r in ranura:
        fw_inv_update(r)
    bajo_mouse = fw_inv_hovered_item(mochila)
    if fw_was_mouse_pressed(FW_MOUSE_RIGHT) and bajo_mouse and tipo_de[bajo_mouse] == T_POCION:
        fw_inv_remove(mochila, bajo_mouse)
        vida = min(100, vida + 25)
        fw_popup_add(125, 190, "+25", fw_rgb(90, 230, 110))

    if not en_panel and fw_was_mouse_pressed(FW_MOUSE_LEFT):
        if fw_inv_held():                                    # tirarlo al piso
            piso.append([fw_inv_release(), mx, my])
        else:
            hecho = False
            for obj in reversed(piso):                       # levantar del piso
                if fw_distance(mx, my, obj[1], obj[2]) < 12:
                    fw_inv_hold(obj[0])
                    piso.remove(obj)
                    hecho = True
                    break
            for e in esqueletos:                             # pegar
                if hecho or e["muerto"] > 0 or fw_distance(mx, my, e["x"], e["y"] - 24) > 22:
                    continue
                arma = equipado(ranura[0])
                dano = fw_random_int(9, 16) if arma == T_HACHA else fw_random_int(6, 10) if arma == T_ESPADA else fw_random_int(1, 3)
                critico = fw_random_float(0, 1) < (0.35 if equipado(ranura[2]) == T_ANILLO else 0.15)
                if critico:
                    dano *= 2
                    fw_popup_add_ex(e["x"], e["y"] - 40, f"{dano}!", FW_YELLOW, 2)
                else:
                    fw_popup_add(e["x"], e["y"] - 40, str(dano), FW_WHITE)
                e["vida"] -= dano
                if e["vida"] <= 0:
                    e["muerto"] = 3
                    piso.append([nuevo_objeto(fw_random_int(0, 5)), e["x"], e["y"] - 6])
                hecho = True

    # Los esqueletos pegan de vez en cuando
    proximo_golpe -= dt
    if proximo_golpe <= 0:
        proximo_golpe = fw_random_float(1.2, 2.5)
        if esqueletos[fw_random_int(0, 2)]["muerto"] <= 0:
            dano = fw_random_int(3, 7) - (2 if equipado(ranura[1]) == T_ESCUDO else 0) - (1 if equipado(ranura[3]) == T_CASCO else 0)
            dano = max(1, dano)
            vida -= dano
            fw_popup_add(125, 190, f"-{dano}", FW_RED)
            if vida <= 0:
                vida = 100
                fw_popup_add_ex(125, 170, "De nuevo!", fw_rgb(150, 200, 255), 2)
    for e in esqueletos:
        if e["muerto"] > 0:
            e["muerto"] -= dt
            if e["muerto"] <= 0:
                e["vida"] = 40                               # vuelve

    # --- Dibujo ---
    fw_clear(fw_rgb(70, 88, 60))
    for id_, x, y in piso:
        fw_fill_circle(x, y + 6, 9, fw_rgba(0, 0, 0, 60))
        icono(id_, x - 10, y - 12, 20, 20)
    for e in esqueletos:
        if e["muerto"] > 0:
            continue
        sobre = not en_panel and fw_distance(mx, my, e["x"], e["y"] - 24) <= 22
        fw_draw_texture_ex(hoja_esq, 0, 0, 24, 32, e["x"] - 24, e["y"] - 58, 48, 64, 0, 0, 0, FW_FLIP_NONE, fw_rgb(255, 200, 200) if sobre else FW_WHITE)
        fw_fill_rect(e["x"] - 15, e["y"] + 8, 30, 3, fw_rgb(60, 20, 20))
        fw_fill_rect(e["x"] - 15, e["y"] + 8, 30 * e["vida"] / 40, 3, FW_RED)
    fw_draw_texture_ex(hoja_heroe, 0, 4 * 32, 24, 32, 101, 172, 48, 64, 0, 0, 0, FW_FLIP_NONE, FW_WHITE)   # mirando al norte
    fw_fill_rect(10, 255, 100, 8, fw_rgb(60, 20, 20))
    fw_fill_rect(10, 255, vida, 8, FW_RED)
    fw_draw_debug_text("Vida", 114, 255, FW_WHITE)
    fw_popup_draw()

    # Panel
    fw_fill_rect(260, 0, 220, 270, fw_rgb(40, 34, 46))
    fw_draw_debug_text("Equipo", 270, 10, FW_WHITE)
    for i, r in enumerate(ranura):
        fw_inv_draw(r)
        fw_draw_debug_text(TITULO[i], 292 + i * 52 - fw_text_width(FW_NONE, TITULO[i]) / 2, 86, fw_rgb(170, 160, 180))
        id_ = fw_inv_item(r, 0)
        if id_:
            icono(id_, fw_inv_item_x(r, id_) + 3, fw_inv_item_y(r, id_) + 3, 34, 34)
    fw_draw_debug_text("Mochila", 270, 124, FW_WHITE)
    fw_inv_draw(mochila)
    for i in range(fw_inv_count(mochila)):
        id_ = fw_inv_item(mochila, i)
        icono(id_, fw_inv_item_x(mochila, id_), fw_inv_item_y(mochila, id_), fw_inv_item_w(mochila, id_), fw_inv_item_h(mochila, id_))

    # Lo que esta en la mano, y el nombre de lo que esta bajo el mouse
    mano = fw_inv_held()
    if mano:
        icono(mano, fw_inv_held_x(), fw_inv_held_y(), COLS[tipo_de[mano]] * 20, FILAS[tipo_de[mano]] * 20)
    nombre = bajo_mouse
    for r in ranura:
        nombre = nombre or fw_inv_hovered_item(r)
    if nombre and not mano:
        n = NOMBRE[tipo_de[nombre]]
        w = fw_text_width(FW_NONE, n) + 6
        tx = min(mx + 8, 480 - w)
        fw_fill_rect(tx, my + 10, w, 12, fw_rgba(0, 0, 0, 200))
        fw_draw_debug_text(n, tx + 3, my + 12, FW_YELLOW)
    fw_draw_debug_text("Click: pegar / agarrar", 4, 4, fw_rgb(220, 230, 210))
    fw_draw_debug_text("Der: tomar pocion", 4, 14, fw_rgb(220, 230, 210))
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()

fw_shutdown()
