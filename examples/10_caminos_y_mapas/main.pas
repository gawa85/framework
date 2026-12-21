{ Ejemplo 10 - Caminos y mapas desde archivo

  El heroe va hasta la casilla del click ESQUIVANDO obstaculos (A*) y un
  slime lo persigue buscando su propio camino.

    Click             ir hasta esa casilla
    R                 recargar assets/mapa.txt
    Rueda del mouse   zoom

  El nivel esta en assets/mapa.txt: se puede editar con cualquier editor de
  texto y apretar R para verlo sin cerrar el juego.

  Novedades: fw_grid_load (mapa de texto), fw_grid_is / fw_grid_find_col/row,
  fw_grid_find_path + fw_path_col/row (busqueda de caminos), fw_distance. }
program CaminosYMapas;

uses SysUtils, Math, fw;

const
  PISABLE          = '.-@S';   { caracteres del mapa que se pueden pisar }
  MAX_PASOS        = 512;
  VELOCIDAD_HEROE  = 3.5;      { casillas por segundo }
  VELOCIDAD_SLIME  = 1.6;
  PENSAR_CADA      = 0.4;      { segundos entre busquedas del slime }
  DISTANCIA_ATRAPA = 0.5;      { en casillas }
  ZOOM_PASO        = 0.25;     { cuanto acerca cada vuelta de la rueda }

type
  { Algo que camina siguiendo un camino de casillas. }
  TCaminante = record
    col, fila: Single;                                { pies, en casillas (con decimales) }
    caminoCol: array[0..MAX_PASOS - 1] of LongInt;    { las casillas del camino, en orden }
    caminoFila: array[0..MAX_PASOS - 1] of LongInt;
    pasos: LongInt;                                   { largo del camino }
    actual: LongInt;                                  { por que paso del camino va }
    velocidad: Single;                                { casillas por segundo }
    flip: LongInt;                                    { hacia donde mira }
  end;

var
  pasto: FwTexture;
  camino: FwTexture;
  bloque: FwTexture;
  arbol: FwTexture;
  heroe: FwTexture;               { 4 cuadros 16x24 }
  slime: FwTexture;               { 4 cuadros 16x16 }
  mapa: FwGrid;

  jugador: TCaminante;
  perseguidor: TCaminante;
  tiempoParaPensar: Single = 0;   { el slime recalcula su camino cada tanto }
  vecesAtrapado: LongInt = 0;

{ Busca el camino hasta la casilla y lo copia: fw_path_* se pisa en cada busqueda. }
procedure IrA(var quien: TCaminante; destinoCol, destinoFila: LongInt);
var
  desdeCol, desdeFila, pasos, i: LongInt;
begin
  desdeCol := Floor(quien.col);
  desdeFila := Floor(quien.fila);
  pasos := fw_grid_find_path(mapa, desdeCol, desdeFila, destinoCol, destinoFila,
                             PISABLE, FW_TRUE);
  if pasos > MAX_PASOS then
    pasos := MAX_PASOS;
  for i := 0 to pasos - 1 do
  begin
    quien.caminoCol[i] := fw_path_col(i);
    quien.caminoFila[i] := fw_path_row(i);
  end;
  quien.pasos := pasos;
  quien.actual := 0;
end;

{ Avanza hacia el centro de la proxima casilla del camino.
  Devuelve True si esta caminando. }
function Avanzar(var quien: TCaminante): Boolean;
var
  metaCol, metaFila, paso, nuevaCol, nuevaFila, movimientoX: Single;
begin
  if quien.actual >= quien.pasos then
    Exit(False);

  metaCol := quien.caminoCol[quien.actual] + 0.5;
  metaFila := quien.caminoFila[quien.actual] + 0.5;
  paso := quien.velocidad * fw_delta();
  nuevaCol := fw_move_towards_x(quien.col, quien.fila, metaCol, metaFila, paso);
  nuevaFila := fw_move_towards_y(quien.col, quien.fila, metaCol, metaFila, paso);

  { en pantalla, subir de columna va a la derecha y subir de fila a la izquierda }
  movimientoX := (nuevaCol - quien.col) - (nuevaFila - quien.fila);
  if movimientoX < -0.001 then
    quien.flip := FW_FLIP_H;
  if movimientoX > 0.001 then
    quien.flip := FW_FLIP_NONE;

  quien.col := nuevaCol;
  quien.fila := nuevaFila;
  if (nuevaCol = metaCol) and (nuevaFila = metaFila) then
    Inc(quien.actual);
  Result := True;
end;

{ Lo pone en la casilla del mapa marcada con esa letra, quieto. }
procedure VolverALaSalida(var quien: TCaminante; const marca: UTF8String);
begin
  quien.col := fw_grid_find_col(mapa, marca) + 0.5;
  quien.fila := fw_grid_find_row(mapa, marca) + 0.5;
  quien.pasos := 0;
  quien.actual := 0;
end;

function CargarArchivos: Boolean;
begin
  pasto  := fw_texture_load('assets/pasto.png');
  camino := fw_texture_load('assets/tierra.png');
  bloque := fw_texture_load('assets/bloque.png');
  arbol  := fw_texture_load('assets/arbol.png');
  heroe  := fw_texture_load('assets/heroe.png');
  slime  := fw_texture_load('assets/slime.png');
  mapa   := fw_grid_load('assets/mapa.txt');
  Result := (pasto <> FW_NONE) and (camino <> FW_NONE) and (bloque <> FW_NONE) and
            (arbol <> FW_NONE) and (heroe <> FW_NONE) and (slime <> FW_NONE) and
            (mapa <> FW_NONE);
end;

{ R: vuelve a leer mapa.txt (por si lo editaste). }
procedure RecargarMapa;
var
  nuevo: FwGrid;
begin
  nuevo := fw_grid_load('assets/mapa.txt');
  if nuevo = FW_NONE then
    Exit;
  fw_grid_free(mapa);
  mapa := nuevo;
  VolverALaSalida(jugador, '@');
  VolverALaSalida(perseguidor, 'S');
end;

{ El slime busca el camino hacia el heroe cada tanto; si lo alcanza, vuelve a salir. }
procedure Perseguir;
var
  distancia: Single;
begin
  tiempoParaPensar := tiempoParaPensar - fw_delta();
  if tiempoParaPensar <= 0 then
  begin
    tiempoParaPensar := PENSAR_CADA;
    IrA(perseguidor, Floor(jugador.col), Floor(jugador.fila));
  end;
  Avanzar(perseguidor);

  distancia := fw_distance(jugador.col, jugador.fila, perseguidor.col, perseguidor.fila);
  if distancia < DISTANCIA_ATRAPA then
  begin
    Inc(vecesAtrapado);
    VolverALaSalida(perseguidor, 'S');
  end;
end;

procedure MoverCamara;
var
  zoom, x, y: Single;
begin
  zoom := fw_clamp(fw_camera_zoom() + fw_mouse_wheel() * ZOOM_PASO, 1, 4);
  fw_camera_set(fw_camera_x(), fw_camera_y(), zoom, 0);

  { la camara sigue al heroe, un poco arriba de los pies }
  x := fw_iso_to_world_x(jugador.col, jugador.fila, 0);
  y := fw_iso_to_world_y(jugador.col, jugador.fila, 0) - 12;
  fw_camera_follow(x, y, 5);
end;

procedure DibujarMapa;
var
  col, fila: LongInt;
begin
  for fila := 0 to fw_grid_rows(mapa) - 1 do
    for col := 0 to fw_grid_cols(mapa) - 1 do
    begin
      if fw_grid_is(mapa, col, fila, '-') then
        fw_iso_draw_floor(camino, col, fila)
      else
        fw_iso_draw_floor(pasto, col, fila);
      if fw_grid_is(mapa, col, fila, '#') then
        fw_iso_draw_block(bloque, col, fila, 16);
      if fw_grid_is(mapa, col, fila, 'T') then
        fw_iso_draw_sprite(arbol, col, fila, 0, FW_FLIP_NONE);
    end;
end;

{ El camino que haria con un click ahi: es la ultima busqueda, la que guarda fw_path_*.
  El rombo del mouse es blanco si se puede llegar y rojo si no. }
procedure DibujarVistaPrevia(pasos, colMouse, filaMouse: LongInt);
var
  i, col, fila: LongInt;
  color: FwColor;
begin
  for i := 0 to pasos - 1 do
  begin
    col := fw_path_col(i);
    fila := fw_path_row(i);
    fw_iso_draw_diamond(col, fila, 0, fw_rgba(255, 255, 120, 110), FW_TRUE);
  end;
  if not fw_grid_inside(mapa, colMouse, filaMouse) then
    Exit;
  color := fw_rgba(255, 60, 60, 200);
  if pasos > 0 then
    color := fw_rgba(255, 255, 255, 200);
  fw_iso_draw_diamond(colMouse, filaMouse, 0, color, FW_FALSE);
end;

procedure DibujarPersonajes(heroeCamina: Boolean);
var
  cuadroHeroe, cuadroSlime: LongInt;
begin
  cuadroHeroe := 0;
  if heroeCamina then
    cuadroHeroe := Trunc(fw_time() * 8) mod 4;
  cuadroSlime := Trunc(fw_time() * 6) mod 4;

  { (col, fila) son los pies; draw_frame espera la casilla }
  fw_iso_draw_frame(heroe, 16, 24, cuadroHeroe,
                    jugador.col - 0.5, jugador.fila - 0.5, 0, jugador.flip);
  fw_iso_draw_frame(slime, 16, 16, cuadroSlime,
                    perseguidor.col - 0.5, perseguidor.fila - 0.5, 0, perseguidor.flip);
end;

{ Sin camara: en coordenadas de pantalla. }
procedure DibujarInterfaz(pasos, colMouse, filaMouse: LongInt);
var
  estado: String;
begin
  estado := '';
  if pasos > 0 then
    estado := 'click: ir'
  else if fw_grid_inside(mapa, colMouse, filaMouse) then
    estado := 'no se puede llegar';

  fw_fill_rect(0, 0, 480, 14, fw_rgba(0, 0, 0, 140));
  fw_draw_debug_text(Format('Atrapado: %d   %s', [vecesAtrapado, estado]), 4, 3, FW_WHITE);
  fw_draw_debug_text('R: recargar assets/mapa.txt  Rueda: zoom', 4, 256, fw_rgb(200, 200, 220));
end;

var
  camaraX, camaraY: Single;
  colMouse, filaMouse, pasos: LongInt;
  heroeCamina: Boolean;

begin
  if not fw_init('10 - Caminos y mapas', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX);
  fw_set_clear_color(fw_rgb(24, 26, 40));

  if not CargarArchivos then
  begin
    WriteLn('Faltan archivos: ', fw_last_error());
    fw_shutdown();
    Halt(1);
  end;
  fw_iso_setup(32, 16);

  jugador.velocidad := VELOCIDAD_HEROE;
  jugador.flip := FW_FLIP_NONE;
  perseguidor.velocidad := VELOCIDAD_SLIME;
  perseguidor.flip := FW_FLIP_NONE;
  VolverALaSalida(jugador, '@');
  VolverALaSalida(perseguidor, 'S');
  camaraX := fw_iso_to_world_x(jugador.col, jugador.fila, 0);
  camaraY := fw_iso_to_world_y(jugador.col, jugador.fila, 0);
  fw_camera_set(camaraX, camaraY, 2.0, 0);

  while fw_frame() do
  begin
    { entrada }
    if fw_was_key_pressed(FW_KEY_R) then RecargarMapa;
    colMouse := fw_iso_mouse_col();
    filaMouse := fw_iso_mouse_row();
    if fw_was_mouse_pressed(FW_MOUSE_LEFT) then IrA(jugador, colMouse, filaMouse);

    { logica }
    heroeCamina := Avanzar(jugador);
    Perseguir;
    MoverCamara;

    { dibujo }
    DibujarMapa;
    pasos := fw_grid_find_path(mapa, Floor(jugador.col), Floor(jugador.fila),
                               colMouse, filaMouse, PISABLE, FW_TRUE);
    DibujarVistaPrevia(pasos, colMouse, filaMouse);
    DibujarPersonajes(heroeCamina);

    { interfaz }
    fw_camera_reset();
    DibujarInterfaz(pasos, colMouse, filaMouse);
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
  end;

  fw_shutdown();
end.
