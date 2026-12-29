{ Ejemplo 90 - Vestir al portador: equipo por capas que se gasta y se repara

  El portador (arte LPC) y lo que lleva puesto: cada pieza es una capa que se
  dibuja con el cuerpo, asi que cambiarla le cambia el aspecto. Las piezas se
  gastan con los golpes (unas duran mas que otras), se rompen y se reparan.

    Mouse          arrastrar piezas entre la mochila y lo puesto
    1 2 3 4 5      cambiar la pieza de cabeza, torso, piernas, espalda, arma
    G              recibir un golpe: se gasta lo que protege
    Espacio        pegar: se gasta el arma
    R              reparar todo
    Flechas        girar
    Esc            salir

  Una pieza gastada se ve mas oscura; rota, casi negra, y no protege.

  Novedades: fw_anim_attach, fw_anim_detach_all, fw_item_set_durability,
  fw_item_wear, fw_item_repair, fw_item_durability, fw_item_max_durability,
  fw_item_is_broken. }
program VestirAlPortador;

uses SysUtils, fw;

const
  ANCHO = 480;
  ALTO = 270;
  LADO = 28;             { pixeles de una casilla de inventario }
  PORTADOR_X = 120;      { los pies }
  PORTADOR_Y = 200;
  ESCALA = 2.0;
  ESCALA_ICONO = 0.8;
  DESTELLO = 10;         { cuadros que brilla al recibir un golpe }
  GASTO_ARMA = 6;        { por golpe }

  CABEZA = 0;
  TORSO = 1;
  PIERNAS = 2;
  ESPALDA = 3;
  ARMA = 4;
  RANURAS = 5;

  NOMBRES_RANURA: array[0..RANURAS - 1] of PChar = ('Cabeza', 'Torso', 'Piernas', 'Espalda',
                                                   'Arma');

  { En el icono se ve la parte de la figura que importa: los pies van mas abajo
    de la casilla cuanto mas arriba esta la pieza (pixeles desde arriba) }
  PIES_ICONO: array[0..RANURAS - 1] of LongInt = (46, 36, 22, 34, 29);

type
  { Cada pieza: su hoja (y la de atras, si tiene), a que profundidad va cada una
    (las de LPC), cuanto dura y cuanto protege }
  TPieza = record
    nombre: PChar;
    ranura: LongInt;
    profundidad: LongInt;
    profundidad_atras: LongInt;   { 0: no tiene hoja de atras }
    durabilidad: LongInt;
    proteccion: LongInt;
  end;

  { Lo que se ve de cada pieza: puesta (pegada al cuerpo) y como icono }
  TDibujo = record
    puesta, puesta_atras: FwAnimator;
    icono, icono_atras: FwAnimator;
  end;

const
  CUANTAS_PIEZAS = 14;
  PIEZAS: array[0..CUANTAS_PIEZAS - 1] of TPieza = (
    (nombre: 'capucha'; ranura: CABEZA; profundidad: 130; profundidad_atras: 0;
     durabilidad: 30; proteccion: 1),
    (nombre: 'capacete'; ranura: CABEZA; profundidad: 130; profundidad_atras: 0;
     durabilidad: 90; proteccion: 3),
    (nombre: 'yelmo'; ranura: CABEZA; profundidad: 130; profundidad_atras: 0;
     durabilidad: 140; proteccion: 4),
    (nombre: 'gran_yelmo'; ranura: CABEZA; profundidad: 130; profundidad_atras: 0;
     durabilidad: 200; proteccion: 5),
    (nombre: 'cuero'; ranura: TORSO; profundidad: 60; profundidad_atras: 0;
     durabilidad: 80; proteccion: 3),
    (nombre: 'cota'; ranura: TORSO; profundidad: 55; profundidad_atras: 0;
     durabilidad: 150; proteccion: 5),
    (nombre: 'coraza'; ranura: TORSO; profundidad: 60; profundidad_atras: 0;
     durabilidad: 260; proteccion: 8),
    (nombre: 'grebas'; ranura: PIERNAS; profundidad: 15; profundidad_atras: 0;
     durabilidad: 180; proteccion: 3),
    (nombre: 'capa'; ranura: ESPALDA; profundidad: 85; profundidad_atras: -5;
     durabilidad: 60; proteccion: 1),
    (nombre: 'espada_vieja'; ranura: ARMA; profundidad: 140; profundidad_atras: -2;
     durabilidad: 60; proteccion: 0),
    (nombre: 'espada_larga'; ranura: ARMA; profundidad: 140; profundidad_atras: -1;
     durabilidad: 160; proteccion: 0),
    (nombre: 'hacha'; ranura: ARMA; profundidad: 140; profundidad_atras: -2;
     durabilidad: 200; proteccion: 0),
    (nombre: 'maza'; ranura: ARMA; profundidad: 140; profundidad_atras: -2;
     durabilidad: 240; proteccion: 0),
    (nombre: 'mayal'; ranura: ARMA; profundidad: 140; profundidad_atras: -2;
     durabilidad: 120; proteccion: 0)
  );

var
  portador: FwAnimator;
  dibujos: array[0..CUANTAS_PIEZAS - 1] of TDibujo;
  equipo: array[0..RANURAS - 1] of FwInventory;
  mochila: FwInventory;
  angulo: Single = 90;          { hacia donde mira: 90 = abajo }
  golpeando: Boolean = False;
  brillo: LongInt = 0;          { cuadros que le quedan }
  aviso: AnsiString = '';
  ranura_actual: LongInt;

{ El numero de objeto de una pieza (los objetos van de 1 en adelante) }
function Objeto(pieza: LongInt): LongInt;
begin
  Result := pieza + 1;
end;

function CargarHoja(nombre: PChar; sufijo: AnsiString): FwAnimator;
var
  ruta: AnsiString;
begin
  ruta := Format('assets/%s%s.json', [nombre, sufijo]);
  Result := fw_anim_load_aseprite(PChar(ruta));
  fw_anim_play(Result, 'quieto');
end;

procedure PrepararPiezas;
var
  i: LongInt;
begin
  for i := 0 to CUANTAS_PIEZAS - 1 do
  begin
    dibujos[i].puesta := CargarHoja(PIEZAS[i].nombre, '');
    dibujos[i].icono := fw_anim_copy(dibujos[i].puesta);
    fw_anim_set_scale(dibujos[i].icono, ESCALA_ICONO);
    fw_anim_play(dibujos[i].icono, 'quieto');
    fw_anim_set_angle(dibujos[i].icono, 90);
    dibujos[i].puesta_atras := 0;
    dibujos[i].icono_atras := 0;
    if PIEZAS[i].profundidad_atras <> 0 then
    begin
      dibujos[i].puesta_atras := CargarHoja(PIEZAS[i].nombre, '_atras');
      dibujos[i].icono_atras := fw_anim_copy(dibujos[i].puesta_atras);
      fw_anim_attach(dibujos[i].icono, dibujos[i].icono_atras, PIEZAS[i].profundidad_atras);
    end;
    fw_item_set_kind(Objeto(i), PIEZAS[i].ranura);
    fw_item_set_durability(Objeto(i), PIEZAS[i].durabilidad);
  end;
end;

procedure PrepararInventarios;
var
  ranura, i: LongInt;
begin
  for ranura := 0 to RANURAS - 1 do
  begin
    equipo[ranura] := fw_inv_create(1, 1);
    fw_inv_set_single(equipo[ranura], True);
    fw_inv_set_accept(equipo[ranura], 1 shl ranura);
    fw_inv_set_layout(equipo[ranura], 250, 24 + ranura * (LADO + 8), LADO);
  end;
  fw_inv_set_colors(fw_rgb(34, 32, 38), fw_rgb(52, 48, 56), fw_rgba(90, 160, 90, 120),
                    fw_rgba(170, 60, 60, 120));
  mochila := fw_inv_create(3, 5);
  fw_inv_set_layout(mochila, 370, 24, LADO);
  { empieza con capucha, cuero y espada vieja; lo demas, en la mochila }
  fw_inv_add(equipo[CABEZA], Objeto(0));
  fw_inv_add(equipo[TORSO], Objeto(4));
  fw_inv_add(equipo[ARMA], Objeto(9));
  for i := 0 to CUANTAS_PIEZAS - 1 do
    if (i <> 0) and (i <> 4) and (i <> 9) then
      fw_inv_add(mochila, Objeto(i));
end;

{ Lo que se gasto se ve: de su color a oscuro; rota, casi negra }
function ColorDe(item: LongInt): FwColor;
var
  queda, maximo, porciento: LongInt;
begin
  if fw_item_is_broken(item) then
    Exit(fw_rgb(110, 70, 60));
  queda := Trunc(fw_item_durability(item));
  maximo := Trunc(fw_item_max_durability(item));
  porciento := queda * 100 div maximo;
  Result := fw_rgb(150 + porciento, 130 + porciento * 125 div 100, 120 + porciento * 135 div 100);
end;

{ La pieza puesta en una ranura; 0 si esta vacia }
function PuestaEn(ranura: LongInt): LongInt;
begin
  if fw_inv_count(equipo[ranura]) = 0 then
    Exit(0);
  Result := fw_inv_item(equipo[ranura], 0);
end;

{ Se arma de nuevo cada cuadro: el cuerpo y encima (o detras) lo que lleva }
procedure Vestir;
var
  ranura, item: LongInt;
begin
  fw_anim_detach_all(portador);
  for ranura := 0 to RANURAS - 1 do
  begin
    item := PuestaEn(ranura);
    if item = 0 then
      Continue;
    fw_anim_set_tint(dibujos[item - 1].puesta, ColorDe(item));
    fw_anim_attach(portador, dibujos[item - 1].puesta, PIEZAS[item - 1].profundidad);
    if dibujos[item - 1].puesta_atras <> 0 then
    begin
      fw_anim_set_tint(dibujos[item - 1].puesta_atras, ColorDe(item));
      fw_anim_attach(portador, dibujos[item - 1].puesta_atras, PIEZAS[item - 1].profundidad_atras);
    end;
  end;
end;

{ Teclas 1 a 5: la siguiente pieza de esa ranura que haya en la mochila }
procedure CambiarPieza(ranura: LongInt);
var
  antes, siguiente, paso, item: LongInt;
begin
  antes := PuestaEn(ranura);
  siguiente := 0;
  paso := 1;
  while (paso <= CUANTAS_PIEZAS) and (siguiente = 0) do
  begin
    item := (antes + paso - 1) mod CUANTAS_PIEZAS + 1;
    if (PIEZAS[item - 1].ranura = ranura) and fw_inv_contains(mochila, item) then
      siguiente := item;
    paso := paso + 1;
  end;
  if siguiente = 0 then
    Exit;
  fw_inv_remove(mochila, siguiente);
  if antes <> 0 then
  begin
    fw_inv_remove(equipo[ranura], antes);
    fw_inv_add(mochila, antes);
  end;
  fw_inv_add(equipo[ranura], siguiente);
end;

function ProteccionTotal: LongInt;
var
  ranura, item: LongInt;
begin
  Result := 0;
  for ranura := 0 to ARMA - 1 do
  begin
    item := PuestaEn(ranura);
    if (item <> 0) and not fw_item_is_broken(item) then
      Result := Result + PIEZAS[item - 1].proteccion;
  end;
end;

{ Cada pieza que protege se gasta un poco; la que se rompe avisa }
procedure RecibirGolpe;
var
  ranura, item, gasto: LongInt;
begin
  brillo := DESTELLO;
  for ranura := 0 to ARMA - 1 do
  begin
    item := PuestaEn(ranura);
    if item = 0 then
      Continue;
    gasto := fw_random_int(6, 14);
    if fw_item_wear(item, gasto) then
      aviso := Format('Se rompio: %s', [PIEZAS[item - 1].nombre]);
  end;
end;

procedure Pegar;
var
  arma_puesta: LongInt;
begin
  if golpeando then
    Exit;
  golpeando := True;
  fw_anim_play(portador, 'golpe');
  fw_anim_restart(portador);
  arma_puesta := PuestaEn(ARMA);
  if (arma_puesta <> 0) and fw_item_wear(arma_puesta, GASTO_ARMA) then
    aviso := Format('Se rompio: %s', [PIEZAS[arma_puesta - 1].nombre]);
end;

procedure RepararTodo;
var
  i: LongInt;
begin
  for i := 0 to CUANTAS_PIEZAS - 1 do
    fw_item_repair(Objeto(i), 0);
  aviso := 'Todo reparado';
end;

procedure Teclas;
begin
  if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
  if fw_was_key_pressed(FW_KEY_1) then      CambiarPieza(CABEZA);
  if fw_was_key_pressed(FW_KEY_2) then      CambiarPieza(TORSO);
  if fw_was_key_pressed(FW_KEY_3) then      CambiarPieza(PIERNAS);
  if fw_was_key_pressed(FW_KEY_4) then      CambiarPieza(ESPALDA);
  if fw_was_key_pressed(FW_KEY_5) then      CambiarPieza(ARMA);
  if fw_was_key_pressed(FW_KEY_G) then      RecibirGolpe;
  if fw_was_key_pressed(FW_KEY_SPACE) then  Pegar;
  if fw_was_key_pressed(FW_KEY_R) then      RepararTodo;
  if fw_was_key_pressed(FW_KEY_LEFT) then   angulo := angulo - 90;
  if fw_was_key_pressed(FW_KEY_RIGHT) then  angulo := angulo + 90;
end;

procedure MoverPortador;
var
  tinte: FwColor;
begin
  if golpeando and fw_anim_finished(portador) then
  begin
    golpeando := False;
    fw_anim_play(portador, 'quieto');
  end;
  fw_anim_set_angle(portador, angulo);
  tinte := FW_WHITE;
  if brillo > 0 then
  begin
    brillo := brillo - 1;
    tinte := fw_rgb(255, 150, 140);
  end;
  fw_anim_set_tint(portador, tinte);
end;

procedure DibujarPortador;
var
  linea: AnsiString;
begin
  fw_fill_rect(20, PORTADOR_Y - 6, 200, 12, fw_rgb(36, 34, 40));     { el piso }
  Vestir;
  fw_anim_draw(portador, PORTADOR_X, PORTADOR_Y, FW_FLIP_NONE);
  linea := Format('Proteccion %d', [ProteccionTotal]);
  fw_draw_debug_text(PChar(linea), 20, 216, fw_rgb(200, 190, 170));
end;

{ El icono de cada pieza (su hoja, sola, recortada a la casilla) y lo que le queda }
procedure DibujarIcono(item: LongInt; x, y: Single);
var
  ranura, queda, maximo, lleno: LongInt;
begin
  ranura := PIEZAS[item - 1].ranura;
  fw_anim_set_tint(dibujos[item - 1].icono, ColorDe(item));
  fw_clip_set(Trunc(x), Trunc(y), LADO, LADO);
  fw_anim_draw(dibujos[item - 1].icono, x + LADO div 2, y + PIES_ICONO[ranura], FW_FLIP_NONE);
  fw_clip_reset();
  queda := Trunc(fw_item_durability(item));
  maximo := Trunc(fw_item_max_durability(item));
  lleno := (LADO - 4) * queda div maximo;
  fw_fill_rect(x + 2, y + LADO - 3, LADO - 4, 2, fw_rgb(50, 20, 20));
  fw_fill_rect(x + 2, y + LADO - 3, lleno, 2, fw_rgb(200, 170, 80));
end;

procedure DibujarInventario(inventario: FwInventory);
var
  i, item: LongInt;
begin
  fw_inv_draw(inventario);
  for i := 0 to fw_inv_count(inventario) - 1 do
  begin
    item := fw_inv_item(inventario, i);
    DibujarIcono(item, fw_inv_item_x(inventario, item), fw_inv_item_y(inventario, item));
  end;
end;

procedure DibujarEquipo;
var
  ranura, en_la_mano, encima: LongInt;
  linea: AnsiString;
begin
  for ranura := 0 to RANURAS - 1 do
  begin
    DibujarInventario(equipo[ranura]);
    fw_draw_debug_text(NOMBRES_RANURA[ranura], 284, 24 + ranura * (LADO + 8) + 10,
                       fw_rgb(170, 160, 150));
  end;
  fw_draw_debug_text('Mochila', 370, 10, fw_rgb(170, 160, 150));
  DibujarInventario(mochila);
  en_la_mano := fw_inv_held();
  if en_la_mano <> 0 then
    DibujarIcono(en_la_mano, fw_inv_held_x(), fw_inv_held_y());
  encima := fw_inv_hovered_item(mochila);
  for ranura := 0 to RANURAS - 1 do
    if encima = 0 then
      encima := fw_inv_hovered_item(equipo[ranura]);
  if encima <> 0 then
  begin
    linea := Format('%s  %d/%d', [PIEZAS[encima - 1].nombre, Trunc(fw_item_durability(encima)),
                                  Trunc(fw_item_max_durability(encima))]);
    fw_draw_debug_text(PChar(linea), 250, 210, FW_WHITE);
  end;
end;

begin
  if not fw_init('90 - Vestir al portador', ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
  portador := fw_anim_load_aseprite('assets/cuerpo.json');
  fw_anim_set_scale(portador, ESCALA);
  fw_anim_play(portador, 'quieto');
  PrepararPiezas;
  PrepararInventarios;

  while fw_frame() do
  begin
    { entrada }
    Teclas;
    for ranura_actual := 0 to RANURAS - 1 do
      fw_inv_update(equipo[ranura_actual]);
    fw_inv_update(mochila);

    { logica }
    MoverPortador;

    { dibujo }
    fw_clear(fw_rgb(16, 15, 18));
    DibujarPortador;
    DibujarEquipo;

    { interfaz }
    fw_draw_debug_text(PChar(aviso), 20, 10, fw_rgb(230, 150, 120));
    fw_draw_debug_text('G golpe   Espacio pegar   R reparar   1-5 cambiar',
                       20, ALTO - 14, fw_rgb(130, 130, 150));
  end;

  fw_shutdown();
end.
