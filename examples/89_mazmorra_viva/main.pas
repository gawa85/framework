{ Ejemplo 89 - Mazmorra viva: salas hechas a mano y solo piensan los de cerca

  Una mazmorra grande (160x120 casillas) hecha al azar, con dos salas
  dibujadas a mano adentro: el salon del trono (columnas y un trono) y una
  cripta con tumbas. La recorren 300 muertos y un cazador.

    Flechas   caminar
    Espacio   gritar: los muertos de alrededor se despiertan y vienen
    Tab       ver las distancias (cerca y lejos)
    R         otra mazmorra
    Esc       salir

  No piensan todos en todos los cuadros: los de cerca (verde) si; los de
  mas lejos (amarillo) piensan uno de cada 4 cuadros, con el tiempo
  juntado, asi caminan igual; los lejanos (gris) duermen. El cazador
  (violeta) piensa siempre: te busca por todo el mapa.

  Novedades: fw_dungeon_reserve, fw_dungeon_set_corridor_width,
  fw_room_find_reserved, fw_room_reserved, fw_grid_stamp, fw_wake_create,
  fw_wake_set, fw_wake_set_always, fw_wake_alert, fw_wake_update,
  fw_wake_thinks, fw_wake_dt, fw_wake_level, fw_wake_count, fw_wake_clear,
  fw_wake_draw_debug. }
program MazmorraViva;

uses SysUtils, fw;

const
  ANCHO = 640;
  ALTO = 360;
  CASILLA = 8;          { pixeles }
  COLUMNAS = 160;
  FILAS = 120;
  SALAS = 40;
  SALA_MINIMA = 5;      { casillas de lado }
  SALA_MAXIMA = 14;
  ANCHO_PASILLO = 2;    { casillas }
  PISO = '.';
  CUANTOS_MUERTOS = 300;
  CERCA = 12;           { casillas: piensan siempre }
  LEJOS = 30;           { casillas: mas alla duermen }
  GRITO = 30;           { casillas que alcanza el grito }
  ALERTA = 6.0;         { segundos que dura el grito }
  PASO_HEROE = 4;       { cuadros por casilla }
  PASO_MUERTO = 14;
  PASO_CAZADOR = 9;

  { Las salas hechas a mano: ' ' deja lo que haya (piso de la sala) }
  TRONO = '             '#10 +
          ' o  o    o o '#10 +
          '             '#10 +
          ' o  o    o o '#10 +
          '             '#10 +
          '             '#10 +
          '             '#10 +
          ' o  o T  o o '#10 +
          '             ';

  CRIPTA = '           '#10 +
           ' ++ ++  ++ '#10 +
           '           '#10 +
           '           '#10 +
           '           '#10 +
           ' ++ ++  ++ '#10 +
           '           ';

type
  TMuerto = record
    col, fila: LongInt;
    cuadros: LongInt;           { juntados para el proximo paso }
    cazador: Boolean;
  end;

var
  mapa: FwGrid;
  dibujo_trono: FwGrid;
  dibujo_cripta: FwGrid;
  despertar: FwWake;
  muertos: array[0..CUANTOS_MUERTOS] of TMuerto;   { el 0 es el cazador }
  cantidad: LongInt = 0;
  heroe_col, heroe_fila: LongInt;
  cuadros_heroe: LongInt = 0;   { desde el ultimo paso }
  toques: LongInt = 0;          { veces que un muerto te alcanzo }
  semilla: LongInt = 7;
  ver_distancias: Boolean = False;
  piensan, i: LongInt;

function Signo(valor: LongInt): LongInt;
begin
  if valor > 0 then
    Exit(1);
  if valor < 0 then
    Exit(-1);
  Result := 0;
end;

function Libre(col, fila: LongInt): Boolean;
begin
  Result := fw_grid_is(mapa, col, fila, PISO);
end;

function Centro(lugar: LongInt): Single;
begin
  Result := lugar * CASILLA + CASILLA div 2;
end;

{ La sala reservada numero 'reserva' con su dibujo encima; -1 si no entro }
function Estampar(reserva: LongInt; dibujo: FwGrid): LongInt;
var
  sala: LongInt;
begin
  sala := fw_room_find_reserved(reserva);
  if sala < 0 then
    Exit(-1);
  fw_grid_stamp(mapa, dibujo, fw_room_col(sala), fw_room_row(sala), ' ');
  Result := sala;
end;

procedure PonerMuerto(col, fila: LongInt; cazador: Boolean);
begin
  muertos[cantidad].col := col;
  muertos[cantidad].fila := fila;
  muertos[cantidad].cuadros := 0;
  muertos[cantidad].cazador := cazador;
  fw_wake_set(despertar, cantidad, Centro(col), Centro(fila));
  fw_wake_set_always(despertar, cantidad, cazador);
  cantidad := cantidad + 1;
end;

{ En las salas al azar, lejos de la entrada (la sala 0) }
procedure Poblar(salas_hechas: LongInt);
var
  intentos, sala, col, fila: LongInt;
begin
  intentos := 0;
  while (cantidad < CUANTOS_MUERTOS + 1) and (intentos < CUANTOS_MUERTOS * 20) do
  begin
    intentos := intentos + 1;
    sala := fw_random_int(1, salas_hechas - 1);
    if fw_room_reserved(sala) >= 0 then
      Continue;
    col := fw_room_col(sala) + fw_random_int(0, fw_room_cols(sala) - 1);
    fila := fw_room_row(sala) + fw_random_int(0, fw_room_rows(sala) - 1);
    if Libre(col, fila) then
      PonerMuerto(col, fila, False);
  end;
end;

procedure MazmorraNueva;
var
  salas_hechas, sala_trono: LongInt;
begin
  fw_dungeon_reserve(fw_grid_cols(dibujo_trono), fw_grid_rows(dibujo_trono));     { reserva 0 }
  fw_dungeon_reserve(fw_grid_cols(dibujo_cripta), fw_grid_rows(dibujo_cripta));   { reserva 1 }
  salas_hechas := fw_grid_dungeon(mapa, semilla, SALAS, SALA_MINIMA, SALA_MAXIMA, '#', PISO);
  sala_trono := Estampar(0, dibujo_trono);
  Estampar(1, dibujo_cripta);

  fw_random_seed(semilla);
  fw_wake_clear(despertar);
  cantidad := 0;
  heroe_col := fw_room_center_col(0);
  heroe_fila := fw_room_center_row(0);
  if sala_trono < 0 then
    sala_trono := salas_hechas - 1;
  PonerMuerto(fw_room_center_col(sala_trono), fw_room_center_row(sala_trono), True);
  Poblar(salas_hechas);
  toques := 0;
end;

procedure Preparar;
begin
  dibujo_trono := fw_grid_from_text(TRONO);
  dibujo_cripta := fw_grid_from_text(CRIPTA);
  mapa := fw_grid_create(COLUMNAS, FILAS, Ord('#'));
  fw_grid_set_cell_size(mapa, CASILLA, CASILLA);
  fw_grid_set_color(mapa, '#', fw_rgb(24, 22, 28));
  fw_grid_set_color(mapa, '.', fw_rgb(56, 52, 60));
  fw_grid_set_color(mapa, 'o', fw_rgb(120, 112, 120));
  fw_grid_set_color(mapa, 'T', fw_rgb(200, 160, 60));
  fw_grid_set_color(mapa, '+', fw_rgb(90, 80, 104));
  fw_dungeon_set_corridor_width(ANCHO_PASILLO);
  despertar := fw_wake_create(CERCA * CASILLA, LEJOS * CASILLA);
  MazmorraNueva;
end;

procedure CaminarHeroe;
var
  paso_col, paso_fila: LongInt;
begin
  cuadros_heroe := cuadros_heroe + 1;
  if cuadros_heroe < PASO_HEROE then
    Exit;
  paso_col := 0;
  paso_fila := 0;
  if fw_is_key_down(FW_KEY_LEFT) then  paso_col := -1;
  if fw_is_key_down(FW_KEY_RIGHT) then paso_col := 1;
  if fw_is_key_down(FW_KEY_UP) then    paso_fila := -1;
  if fw_is_key_down(FW_KEY_DOWN) then  paso_fila := 1;
  if (paso_col = 0) and (paso_fila = 0) then
    Exit;
  cuadros_heroe := 0;
  if Libre(heroe_col + paso_col, heroe_fila) then
    heroe_col := heroe_col + paso_col;
  if Libre(heroe_col, heroe_fila + paso_fila) then
    heroe_fila := heroe_fila + paso_fila;
end;

{ Los que oyen el grito se despiertan del todo un rato, aunque esten lejos }
procedure Gritar;
var
  k, distancia: LongInt;
begin
  for k := 0 to cantidad - 1 do
  begin
    distancia := Abs(muertos[k].col - heroe_col) + Abs(muertos[k].fila - heroe_fila);
    if distancia <= GRITO then
      fw_wake_alert(despertar, k, ALERTA);
  end;
end;

{ Mueve una casilla hacia el destino, si no hay pared; al heroe no lo pisa }
procedure IrHacia(var muerto: TMuerto; col, fila: LongInt);
begin
  if (col = heroe_col) and (fila = heroe_fila) then
  begin
    toques := toques + 1;
    Exit;
  end;
  if not Libre(col, fila) then
    Exit;
  muerto.col := col;
  muerto.fila := fila;
end;

{ El cazador sabe el camino; los demas van derecho o dan vueltas }
procedure DarPaso(indice: LongInt);
var
  pasos, falta_col, falta_fila, distancia, col, fila, direccion: LongInt;
  despierto: Boolean;
begin
  if muertos[indice].cazador then
  begin
    pasos := fw_grid_find_path_fast(mapa, muertos[indice].col, muertos[indice].fila,
                                    heroe_col, heroe_fila, PISO, False);
    if pasos > 0 then
      IrHacia(muertos[indice], fw_path_col(0), fw_path_row(0));
    Exit;
  end;
  falta_col := heroe_col - muertos[indice].col;
  falta_fila := heroe_fila - muertos[indice].fila;
  distancia := Abs(falta_col) + Abs(falta_fila);
  despierto := fw_wake_level(despertar, indice) = FW_WAKE_AWAKE;
  if despierto and (distancia <= GRITO) then
  begin
    col := muertos[indice].col;
    fila := muertos[indice].fila;
    if Abs(falta_col) >= Abs(falta_fila) then
      col := col + Signo(falta_col)
    else
      fila := fila + Signo(falta_fila);
    IrHacia(muertos[indice], col, fila);
    Exit;
  end;
  col := muertos[indice].col;
  fila := muertos[indice].fila;
  direccion := fw_random_int(0, 4);                 { 4: se queda }
  if direccion = 0 then IrHacia(muertos[indice], col + 1, fila);
  if direccion = 1 then IrHacia(muertos[indice], col - 1, fila);
  if direccion = 2 then IrHacia(muertos[indice], col, fila + 1);
  if direccion = 3 then IrHacia(muertos[indice], col, fila - 1);
end;

{ El tiempo que le toca (todo el que paso desde que penso) en pasos enteros }
procedure Pensar(indice: LongInt);
var
  cuadros, paso: LongInt;
begin
  cuadros := Trunc(fw_wake_dt(despertar, indice) * 60 + 0.5);
  paso := PASO_MUERTO;
  if muertos[indice].cazador then
    paso := PASO_CAZADOR;
  muertos[indice].cuadros := muertos[indice].cuadros + cuadros;
  while muertos[indice].cuadros >= paso do
  begin
    muertos[indice].cuadros := muertos[indice].cuadros - paso;
    DarPaso(indice);
  end;
  fw_wake_set(despertar, indice, Centro(muertos[indice].col), Centro(muertos[indice].fila));
end;

function Pensando: LongInt;
var
  k: LongInt;
begin
  Result := 0;
  for k := 0 to cantidad - 1 do
    if fw_wake_thinks(despertar, k) then
      Result := Result + 1;
end;

procedure DibujarMuertos;
const
  POR_ESTADO: array[0..2] of FwColor = ($4A4652FF, $B89A48FF, $7CD070FF);
var
  k: LongInt;
  color: FwColor;
begin
  for k := 0 to cantidad - 1 do
  begin
    color := POR_ESTADO[fw_wake_level(despertar, k)];
    if muertos[k].cazador then
      color := fw_rgb(190, 90, 230);
    fw_fill_rect(muertos[k].col * CASILLA + 1, muertos[k].fila * CASILLA + 1,
                 CASILLA - 2, CASILLA - 2, color);
  end;
end;

procedure DibujarInterfaz(cuantos_piensan: LongInt);
var
  linea: AnsiString;
begin
  linea := Format('Despiertos %d   De a ratos %d   Dormidos %d',
                  [fw_wake_count(despertar, FW_WAKE_AWAKE),
                   fw_wake_count(despertar, FW_WAKE_DROWSY),
                   fw_wake_count(despertar, FW_WAKE_ASLEEP)]);
  fw_draw_debug_text(PChar(linea), 8, 8, FW_WHITE);
  linea := Format('Piensan en este cuadro: %d de %d', [cuantos_piensan, cantidad]);
  fw_draw_debug_text(PChar(linea), 8, 20, fw_rgb(170, 200, 170));
  linea := Format('Mazmorra %d   Te alcanzaron %d', [semilla, toques]);
  fw_draw_debug_text(PChar(linea), 8, 32, fw_rgb(200, 170, 170));
  fw_draw_debug_text('Flechas caminar  Espacio gritar  Tab distancias  R otra mazmorra',
                     8, ALTO - 14, fw_rgb(150, 150, 170));
end;

begin
  if not fw_init('89 - Mazmorra viva', ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
  Preparar;

  while fw_frame() do
  begin
    { entrada }
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
    if fw_was_key_pressed(FW_KEY_SPACE) then  Gritar;
    if fw_was_key_pressed(FW_KEY_TAB) then    ver_distancias := not ver_distancias;
    if fw_was_key_pressed(FW_KEY_R) then
    begin
      semilla := semilla + 1;
      MazmorraNueva;
    end;

    { logica: primero quien piensa, despues que piensa cada uno }
    CaminarHeroe;
    fw_wake_update(despertar, Centro(heroe_col), Centro(heroe_fila), fw_delta());
    piensan := Pensando;
    for i := 0 to cantidad - 1 do
      if fw_wake_thinks(despertar, i) then
        Pensar(i);

    { dibujo }
    fw_clear(FW_BLACK);
    fw_camera_set(Centro(heroe_col), Centro(heroe_fila), 1, 0);
    fw_grid_draw(mapa);
    DibujarMuertos;
    fw_fill_rect(heroe_col * CASILLA, heroe_fila * CASILLA, CASILLA, CASILLA,
                 fw_rgb(90, 150, 255));
    if ver_distancias then
      fw_wake_draw_debug(despertar);

    { interfaz }
    fw_camera_reset();
    DibujarInterfaz(piensan);
  end;

  fw_wake_free(despertar);
  fw_grid_free(mapa);
  fw_grid_free(dibujo_trono);
  fw_grid_free(dibujo_cripta);
  fw_shutdown();
end.
