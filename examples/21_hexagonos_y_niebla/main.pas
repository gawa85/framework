{ Ejemplo 21 - Mapa hexagonal y niebla de guerra (estilo Civilization)

  Dos exploradores recorren un mapa de hexagonos cubierto por la niebla y
  buscan los campamentos enemigos.

    Click en explorador   elegirlo
    Tab                   elegir el otro
    Click en hexagono     el elegido va por el camino mas corto
    Flechas               mover la camara
    F                     ver todo (sin niebla)
    F1                    panel de depuracion

  El mapa es texto (assets/mapa.txt): '.' pradera, 'T' bosque, '^' montana,
  '~' agua, 'E' campamento enemigo. El camino es A* en 6 direcciones y se
  ve antes de hacer click. NIEBLA: lo que nunca se vio esta negro, lo
  explorado se ve oscuro y los campamentos solo aparecen cuando un
  explorador los ve. Bosques y montanas tapan la vista.

  Novedades: fw_grid_set_shape(FW_GRID_HEX), fw_grid_mouse_col/row,
  fw_grid_cell_x/y, fw_grid_draw_cell, fw_fog_* (niebla de guerra). }
program HexagonosYNiebla;

uses SysUtils, fw;

const
  PISABLE               = '._T@&E';     { '@' y '&' marcan donde arranca cada explorador }
  VISTA                 = 3;            { casillas que ve un explorador }
  MAX_PASOS             = 256;
  CANTIDAD_EXPLORADORES = 2;
  ANCHO_CASILLA         = 28;           { pixeles }
  ALTO_CASILLA          = 32;
  VELOCIDAD             = 6;            { casillas por segundo }
  VELOCIDAD_CAMARA      = 250;          { pixeles por segundo }
  ANCHO_PANTALLA        = 480;          { tamano logico }
  ALTO_PANTALLA         = 270;
  MAX_LADO              = 64;           { columnas y filas que entran en visto[] }

type
  TExplorador = record
    col, fila: LongInt;                    { casilla actual }
    colAnterior, filaAnterior: LongInt;    { de donde viene (para suavizar) }
    avance: Single;                        { 0..1 entre la anterior y la actual }
    caminoCol: array[0..MAX_PASOS - 1] of LongInt;
    caminoFila: array[0..MAX_PASOS - 1] of LongInt;
    pasos: LongInt;                        { largo del camino }
    pasoActual: LongInt;                   { el proximo paso a dar }
    color: FwColor;
  end;

var
  mapa: FwGrid;
  niebla: FwFog;
  columnas, filas: LongInt;
  anchoMundo, altoMundo: Single;                    { pixeles }
  exploradores: array[0..CANTIDAD_EXPLORADORES - 1] of TExplorador;
  elegido: LongInt = 0;                             { el que recibe las ordenes }
  verTodo: Boolean = False;                         { F: sin niebla }
  visto: array[0..MAX_LADO - 1, 0..MAX_LADO - 1] of Boolean;   { campamentos ya vistos [fila, col] }
  campamentosVistos: LongInt = 0;
  totalCampamentos: LongInt = 0;
  camaraX: Single = 240;
  camaraY: Single = 135;
  dt: Single;
  colMouse, filaMouse, i: LongInt;
  mouseEnMapa: Boolean;

{ Arranca en la casilla marcada con esa letra en el mapa. }
function CrearExplorador(const marca: String; color: FwColor): TExplorador;
begin
  FillChar(Result, SizeOf(Result), 0);
  Result.col := fw_grid_find_col(mapa, marca);
  Result.fila := fw_grid_find_row(mapa, marca);
  Result.colAnterior := Result.col;
  Result.filaAnterior := Result.fila;
  Result.avance := 1;
  Result.color := color;
end;

procedure IrA(var explorador: TExplorador; col, fila: LongInt);
var pasos, i: LongInt;
begin
  pasos := fw_grid_find_path(mapa, explorador.col, explorador.fila, col, fila, PISABLE, False);
  if pasos > MAX_PASOS then
    pasos := MAX_PASOS;
  for i := 0 to pasos - 1 do
  begin
    explorador.caminoCol[i] := fw_path_col(i);
    explorador.caminoFila[i] := fw_path_row(i);
  end;
  explorador.pasos := pasos;
  explorador.pasoActual := 0;
end;

{ Cuando termina de llegar a una casilla, pasa a la siguiente del camino. }
procedure Avanzar(var explorador: TExplorador; dt: Single);
begin
  explorador.avance := explorador.avance + dt * VELOCIDAD;
  if explorador.avance < 1 then Exit;
  explorador.avance := 1;
  if explorador.pasoActual >= explorador.pasos then Exit;     { llego }

  explorador.colAnterior := explorador.col;
  explorador.filaAnterior := explorador.fila;
  explorador.col := explorador.caminoCol[explorador.pasoActual];
  explorador.fila := explorador.caminoFila[explorador.pasoActual];
  Inc(explorador.pasoActual);
  explorador.avance := 0;
end;

{ Donde se dibuja: entre el centro de la casilla anterior y el de la actual. }
function PosicionX(const explorador: TExplorador): Single;
var desde, hasta: Single;
begin
  desde := fw_grid_cell_x(mapa, explorador.colAnterior, explorador.filaAnterior);
  hasta := fw_grid_cell_x(mapa, explorador.col, explorador.fila);
  Result := fw_lerp(desde, hasta, explorador.avance);
end;

function PosicionY(const explorador: TExplorador): Single;
var desde, hasta: Single;
begin
  desde := fw_grid_cell_y(mapa, explorador.colAnterior, explorador.filaAnterior);
  hasta := fw_grid_cell_y(mapa, explorador.col, explorador.fila);
  Result := fw_lerp(desde, hasta, explorador.avance);
end;

procedure ContarCampamentos;
var col, fila: LongInt;
begin
  for fila := 0 to filas - 1 do
    for col := 0 to columnas - 1 do
      if fw_grid_get(mapa, col, fila) = Ord('E') then
        Inc(totalCampamentos);
end;

procedure MoverCamara(dt: Single);
var avance: Single;
begin
  avance := VELOCIDAD_CAMARA * dt;
  if fw_is_key_down(FW_KEY_LEFT) then camaraX := camaraX - avance;
  if fw_is_key_down(FW_KEY_RIGHT) then camaraX := camaraX + avance;
  if fw_is_key_down(FW_KEY_UP) then camaraY := camaraY - avance;
  if fw_is_key_down(FW_KEY_DOWN) then camaraY := camaraY + avance;

  { que no se vea afuera del mapa }
  camaraX := fw_clamp(camaraX, ANCHO_PANTALLA / 2, anchoMundo - ANCHO_PANTALLA / 2);
  camaraY := fw_clamp(camaraY, ALTO_PANTALLA / 2, altoMundo - ALTO_PANTALLA / 2);
  fw_camera_set(camaraX, camaraY, 1, 0);
end;

{ Que explorador esta en esa casilla (-1 si ninguno). }
function ExploradorEn(col, fila: LongInt): LongInt;
var i: LongInt;
begin
  for i := 0 to CANTIDAD_EXPLORADORES - 1 do
    if (exploradores[i].col = col) and (exploradores[i].fila = fila) then
      Exit(i);
  Result := -1;
end;

{ Click sobre un explorador: elegirlo. Sobre otra casilla: mandar al elegido. }
procedure HacerClick(col, fila: LongInt);
var otro: LongInt;
begin
  otro := ExploradorEn(col, fila);
  if otro >= 0 then
    elegido := otro
  else
    IrA(exploradores[elegido], col, fila);
end;

function ColorTerreno(casilla: LongInt): FwColor;
begin
  case Chr(casilla) of
    '~': Result := fw_rgb(50, 90, 170);
    '^': Result := fw_rgb(120, 110, 100);
    'T': Result := fw_rgb(60, 120, 60);
  else
    Result := fw_rgb(110, 160, 80);              { pradera }
  end;
end;

procedure DibujarCasilla(col, fila: LongInt);
var
  estado, casilla: LongInt;
  x, y: Single;
  seVeAhora: Boolean;
begin
  estado := fw_fog_state(niebla, col, fila);
  if (estado = FW_FOG_HIDDEN) and not verTodo then
    Exit;                                          { lo tapa la niebla }

  casilla := fw_grid_get(mapa, col, fila);
  x := fw_grid_cell_x(mapa, col, fila);
  y := fw_grid_cell_y(mapa, col, fila);
  fw_grid_draw_cell(mapa, col, fila, ColorTerreno(casilla), True);
  fw_grid_draw_cell(mapa, col, fila, fw_rgba(0, 0, 0, 60), False);   { el borde }

  if casilla = Ord('^') then
    fw_fill_triangle(x - 9, y + 7, x, y - 9, x + 9, y + 7, fw_rgb(170, 160, 150));
  if casilla = Ord('T') then
  begin
    fw_fill_circle(x - 5, y + 1, 5, fw_rgb(30, 80, 40));
    fw_fill_circle(x + 4, y - 3, 6, fw_rgb(40, 95, 45));
  end;

  { los campamentos solo aparecen si alguien los ve ahora, no en lo explorado }
  seVeAhora := (estado = FW_FOG_VISIBLE) or verTodo;
  if (casilla = Ord('E')) and seVeAhora then
  begin
    fw_fill_triangle(x - 8, y + 7, x, y - 8, x + 8, y + 7, fw_rgb(200, 60, 50));
    if not visto[fila, col] then
    begin
      visto[fila, col] := True;
      Inc(campamentosVistos);
    end;
  end;
end;

procedure DibujarTerreno;
var col, fila: LongInt;
begin
  for fila := 0 to filas - 1 do
    for col := 0 to columnas - 1 do
      DibujarCasilla(col, fila);
end;

{ El camino que haria el elegido hasta el mouse; rojo si no se puede llegar. }
procedure DibujarRecorrido(col, fila: LongInt);
var
  pasos, i: LongInt;
  sombra: FwColor;
begin
  pasos := fw_grid_find_path(mapa, exploradores[elegido].col, exploradores[elegido].fila,
                             col, fila, PISABLE, False);
  sombra := fw_rgba(255, 255, 255, 70);
  for i := 0 to pasos - 1 do
    fw_grid_draw_cell(mapa, fw_path_col(i), fw_path_row(i), sombra, True);

  if pasos > 0 then
    fw_grid_draw_cell(mapa, col, fila, FW_WHITE, False)
  else
    fw_grid_draw_cell(mapa, col, fila, FW_RED, False);
end;

procedure DibujarExploradores;
var
  i: LongInt;
  x, y: Single;
begin
  for i := 0 to CANTIDAD_EXPLORADORES - 1 do
  begin
    x := PosicionX(exploradores[i]);
    y := PosicionY(exploradores[i]);
    if i = elegido then
      fw_draw_circle(x, y, 9, FW_WHITE);
    fw_fill_circle(x, y, 6, exploradores[i].color);
  end;
end;

procedure DibujarInterfaz;
var casillas, descubiertas, explorado: LongInt;
begin
  casillas := columnas * filas;
  descubiertas := casillas - fw_fog_count(niebla, FW_FOG_HIDDEN);
  explorado := descubiertas * 100 div casillas;          { por ciento }

  fw_draw_debug_text(Format('Explorado %d%%   Campamentos %d/%d',
                     [explorado, campamentosVistos, totalCampamentos]), 4, 4, FW_WHITE);
  fw_draw_debug_text('Click: elegir/mover  Tab  Flechas  F: ver todo', 4, 260,
                     fw_rgb(200, 200, 210));
end;

begin
  if not fw_init('21 - Hexagonos y niebla', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(ANCHO_PANTALLA, ALTO_PANTALLA, FW_SCALE_LETTERBOX);
  fw_set_clear_color(fw_rgb(10, 10, 16));

  mapa := fw_grid_load('assets/mapa.txt');
  if mapa = FW_NONE then
  begin
    WriteLn('Falta el mapa: ', fw_last_error());
    fw_shutdown();
    Halt(1);
  end;
  fw_grid_set_shape(mapa, FW_GRID_HEX);
  fw_grid_set_cell_size(mapa, ANCHO_CASILLA, ALTO_CASILLA);
  columnas := fw_grid_cols(mapa);
  filas := fw_grid_rows(mapa);

  { Las filas de hexagonos se encastran: cada una baja 3/4 del alto, y
    las impares se corren media casilla a la derecha. }
  anchoMundo := (columnas + 0.5) * ANCHO_CASILLA;
  altoMundo := filas * (ALTO_CASILLA * 3 div 4) + ALTO_CASILLA div 4;

  niebla := fw_fog_create(mapa);
  fw_fog_set_blockers(niebla, 'T^');      { bosques y montanas tapan lo que hay detras }

  exploradores[0] := CrearExplorador('@', fw_rgb(240, 220, 90));
  exploradores[1] := CrearExplorador('&', fw_rgb(90, 220, 240));
  FillChar(visto, SizeOf(visto), 0);
  ContarCampamentos;

  while fw_frame() do
  begin
    dt := fw_delta();

    { entrada }
    MoverCamara(dt);
    if fw_was_key_pressed(FW_KEY_TAB) then elegido := 1 - elegido;
    if fw_was_key_pressed(FW_KEY_F) then verTodo := not verTodo;

    colMouse := fw_grid_mouse_col(mapa);
    filaMouse := fw_grid_mouse_row(mapa);
    mouseEnMapa := fw_grid_inside(mapa, colMouse, filaMouse);
    if mouseEnMapa and fw_was_mouse_pressed(FW_MOUSE_LEFT) then
      HacerClick(colMouse, filaMouse);

    { logica }
    for i := 0 to CANTIDAD_EXPLORADORES - 1 do
      Avanzar(exploradores[i], dt);

    { niebla: lo de antes queda explorado, y cada explorador ve a su alrededor }
    fw_fog_begin(niebla);
    for i := 0 to CANTIDAD_EXPLORADORES - 1 do
      fw_fog_reveal(niebla, exploradores[i].col, exploradores[i].fila, VISTA);

    { dibujo }
    DibujarTerreno;
    if mouseEnMapa then
      DibujarRecorrido(colMouse, filaMouse);
    DibujarExploradores;
    if not verTodo then
      fw_fog_draw(niebla);

    { interfaz, en coordenadas de pantalla }
    fw_camera_reset();
    DibujarInterfaz;
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
  end;

  fw_shutdown();
end.
