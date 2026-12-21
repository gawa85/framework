{ Ejemplo 09 - Mundo isometrico

  Un personaje camina por un mapa isometrico con arboles y bloques.

    Flechas / WASD / stick   caminar
    Click                    ir hasta esa casilla
    Rueda del mouse          zoom

  El juego piensa en CASILLAS (columna, fila); fw hace la matematica:
  donde dibujar, en que orden (lo de adelante tapa lo de atras) y que
  casilla hay bajo el mouse, aunque la camara se mueva o haga zoom.

  Novedades: fw_iso_setup, fw_iso_draw_floor/block/sprite/frame/diamond,
  fw_iso_mouse_col/row, fw_move_towards_x/y, fw_camera_follow. }
program Isometrico;

uses SysUtils, Math, fw;

const
  COLUMNAS  = 12;
  FILAS     = 12;
  VELOCIDAD = 3.0;       { casillas por segundo }
  ZOOM_PASO = 0.25;      { cuanto acerca cada vuelta de la rueda }
  ZOOM_MIN  = 1.0;
  ZOOM_MAX  = 4.0;

  { '.' pasto  '-' camino  '#' bloque de piedra  'T' arbol }
  MAPA: array[0..FILAS - 1] of string = (
    '##########..',
    '#....T....T.',
    '#.--------..',
    '#.-..T..#-..',
    '#.-.....#-.T',
    'T.-..##.#-..',
    '..-......-..',
    '.T--------..',
    '....T.....T.',
    '..#....T....',
    '.T..........',
    '......T...T.');

var
  pasto: FwTexture;                 { rombos 32x16 }
  camino: FwTexture;
  bloque: FwTexture;                { cubo 32x32 }
  arbol: FwTexture;
  heroe: FwTexture;                 { 4 cuadros 16x24 }

  heroeCol: Single = 5.5;           { pies del heroe, en casillas (con decimales) }
  heroeFila: Single = 6.5;
  destinoCol, destinoFila: Single;  { adonde va despues de un click }
  flip: LongInt = FW_FLIP_NONE;     { hacia donde mira el heroe }

function QueHayEn(col, fila: LongInt): Char;
begin
  Result := MAPA[fila][col + 1];    { los string de Pascal empiezan en 1 }
end;

function SePuedePisar(col, fila: Single): Boolean;
var
  casillaCol, casillaFila: LongInt;
  tipo: Char;
begin
  casillaCol := Floor(col);
  casillaFila := Floor(fila);
  if (casillaCol < 0) or (casillaFila < 0) or (casillaCol >= COLUMNAS) or
     (casillaFila >= FILAS) then
    Exit(False);
  tipo := QueHayEn(casillaCol, casillaFila);
  Result := (tipo = '.') or (tipo = '-');
end;

function CargarImagenes: Boolean;
begin
  pasto  := fw_texture_load('assets/pasto.png');
  camino := fw_texture_load('assets/tierra.png');
  bloque := fw_texture_load('assets/bloque.png');
  arbol  := fw_texture_load('assets/arbol.png');
  heroe  := fw_texture_load('assets/heroe.png');
  Result := (pasto <> FW_NONE) and (camino <> FW_NONE) and (bloque <> FW_NONE) and
            (arbol <> FW_NONE) and (heroe <> FW_NONE);
end;

{ Mira a la izquierda o a la derecha segun hacia donde se mueve en pantalla. }
procedure MirarHacia(movimientoX: Single);
begin
  if movimientoX < 0 then
    flip := FW_FLIP_H;
  if movimientoX > 0 then
    flip := FW_FLIP_NONE;
end;

{ Teclado: las direcciones son de PANTALLA y se pasan a casillas.
  Devuelve True si se esta usando. }
function CaminarConTeclado: Boolean;
var
  ejeX, ejeY: Single;
  avanceCol, avanceFila: Single;
  largo, paso: Single;
begin
  ejeX := fw_axis_x();
  ejeY := fw_axis_y();
  if (ejeX = 0) and (ejeY = 0) then
    Exit(False);

  { derecha en pantalla = columna + 1, fila - 1 }
  avanceCol := ejeX + ejeY;
  avanceFila := ejeY - ejeX;
  largo := Sqrt(avanceCol * avanceCol + avanceFila * avanceFila);
  paso := VELOCIDAD * fw_delta() / largo;

  { cada eje por separado: asi se desliza por las paredes }
  if SePuedePisar(heroeCol + avanceCol * paso, heroeFila) then
    heroeCol := heroeCol + avanceCol * paso;
  if SePuedePisar(heroeCol, heroeFila + avanceFila * paso) then
    heroeFila := heroeFila + avanceFila * paso;

  destinoCol := heroeCol;
  destinoFila := heroeFila;
  MirarHacia(ejeX);
  Result := True;
end;

{ Click en una casilla libre: ir hasta su centro. }
procedure ElegirDestino(colMouse, filaMouse: LongInt);
begin
  if not SePuedePisar(colMouse, filaMouse) then
    Exit;
  destinoCol := colMouse + 0.5;
  destinoFila := filaMouse + 0.5;
end;

procedure IrAlDestino;
var
  paso, nuevaCol, nuevaFila, movimientoX: Single;
begin
  paso := VELOCIDAD * fw_delta();
  nuevaCol := fw_move_towards_x(heroeCol, heroeFila, destinoCol, destinoFila, paso);
  nuevaFila := fw_move_towards_y(heroeCol, heroeFila, destinoCol, destinoFila, paso);

  if not SePuedePisar(nuevaCol, nuevaFila) then
  begin
    { algo en el camino: frena }
    destinoCol := heroeCol;
    destinoFila := heroeFila;
    Exit;
  end;

  { en pantalla, subir de columna va a la derecha y subir de fila a la izquierda }
  movimientoX := (nuevaCol - heroeCol) - (nuevaFila - heroeFila);
  MirarHacia(movimientoX);
  heroeCol := nuevaCol;
  heroeFila := nuevaFila;
end;

function LlegoAlDestino: Boolean;
begin
  Result := (Abs(heroeCol - destinoCol) <= 0.01) and (Abs(heroeFila - destinoFila) <= 0.01);
end;

procedure MoverCamara;
var
  zoom, x, y: Single;
begin
  zoom := fw_camera_zoom() + fw_mouse_wheel() * ZOOM_PASO;
  zoom := fw_clamp(zoom, ZOOM_MIN, ZOOM_MAX);
  fw_camera_set(fw_camera_x(), fw_camera_y(), zoom, 0);

  { la camara sigue al heroe, un poco arriba de los pies }
  x := fw_iso_to_world_x(heroeCol, heroeFila, 0);
  y := fw_iso_to_world_y(heroeCol, heroeFila, 0) - 12;
  fw_camera_follow(x, y, 5);
end;

{ Se dibuja en cualquier orden: fw lo ordena para que lo de adelante tape. }
procedure DibujarMapa;
var
  col, fila: LongInt;
  tipo: Char;
begin
  for fila := 0 to FILAS - 1 do
    for col := 0 to COLUMNAS - 1 do
    begin
      tipo := QueHayEn(col, fila);
      if tipo = '-' then
        fw_iso_draw_floor(camino, col, fila)
      else
        fw_iso_draw_floor(pasto, col, fila);
      if tipo = '#' then    { z = 16: apoyado en el piso }
        fw_iso_draw_block(bloque, col, fila, 16);
      if tipo = 'T' then
        fw_iso_draw_sprite(arbol, col, fila, 0, FW_FLIP_NONE);
    end;
end;

{ Rombo blanco si se puede ir, rojo si no. }
procedure MarcarCasillaDelMouse(colMouse, filaMouse: LongInt);
var
  color: FwColor;
begin
  if (colMouse < 0) or (filaMouse < 0) or (colMouse >= COLUMNAS) or (filaMouse >= FILAS) then
    Exit;
  color := fw_rgba(255, 60, 60, 90);
  if SePuedePisar(colMouse, filaMouse) then
    color := fw_rgba(255, 255, 255, 90);
  fw_iso_draw_diamond(colMouse, filaMouse, 0, color, True);
end;

procedure DibujarHeroe(caminando: Boolean);
var
  cuadro: LongInt;
begin
  cuadro := 0;
  if caminando then
    cuadro := Trunc(fw_time() * 8) mod 4;
  { (heroeCol, heroeFila) son los pies; draw_frame espera la casilla }
  fw_iso_draw_frame(heroe, 16, 24, cuadro, heroeCol - 0.5, heroeFila - 0.5, 0, flip);
end;

{ Sin camara: en coordenadas de pantalla. }
procedure DibujarInterfaz(colMouse, filaMouse: LongInt);
var
  texto: String;
begin
  texto := Format('Heroe en casilla %d,%d   mouse en %d,%d',
                  [Floor(heroeCol), Floor(heroeFila), colMouse, filaMouse]);
  fw_fill_rect(0, 0, 480, 14, fw_rgba(0, 0, 0, 140));
  fw_draw_debug_text(texto, 4, 3, FW_WHITE);
  fw_draw_debug_text('Flechas/click: caminar  Rueda: zoom', 4, 256, fw_rgb(200, 200, 220));
end;

var
  camaraX, camaraY: Single;
  colMouse, filaMouse: LongInt;
  conTeclado, caminando: Boolean;

begin
  if not fw_init('09 - Isometrico', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX);
  fw_set_clear_color(fw_rgb(24, 26, 40));

  if not CargarImagenes then
  begin
    WriteLn('Faltan imagenes: ', fw_last_error());
    fw_shutdown();
    Halt(1);
  end;

  fw_iso_setup(32, 16);                 { tamano del rombo de cada casilla }
  destinoCol := heroeCol;
  destinoFila := heroeFila;
  camaraX := fw_iso_to_world_x(heroeCol, heroeFila, 0);
  camaraY := fw_iso_to_world_y(heroeCol, heroeFila, 0);
  fw_camera_set(camaraX, camaraY, 2.0, 0);

  while fw_frame() do
  begin
    { entrada y logica }
    conTeclado := CaminarConTeclado;
    colMouse := fw_iso_mouse_col();
    filaMouse := fw_iso_mouse_row();
    if fw_was_mouse_pressed(FW_MOUSE_LEFT) then
      ElegirDestino(colMouse, filaMouse);
    IrAlDestino;
    caminando := conTeclado or not LlegoAlDestino;
    MoverCamara;

    { dibujo }
    DibujarMapa;
    MarcarCasillaDelMouse(colMouse, filaMouse);
    DibujarHeroe(caminando);

    { interfaz }
    fw_camera_reset();
    DibujarInterfaz(colMouse, filaMouse);
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
  end;

  fw_shutdown();
end.
