{ Ejemplo 14 - Mapa isometrico de Tiled

  Un mapa isometrico de 40x40 casillas (assets/mapa.tmx, editable con Tiled)
  mucho mas grande que la pantalla: la camara sigue al heroe y el mapa corre.

    Click    caminar hasta ahi, esquivando arboles, ruinas y agua (A*)
    Rueda    zoom

  fw dibuja solo lo que se ve y ordena los arboles y ruinas del mapa con el
  heroe: si pasa por detras de un arbol, queda tapado.

  Novedades: fw_tilemap_load con mapas isometricos, fw_tilemap_draw (1a capa
  piso, el resto ordenado), fw_tilemap_layer_to_grid, fw_tilemap_object_col/row,
  fw_camera_set_bounds con el rombo del mapa. }
program IsometricoTiled;

uses SysUtils, Math, fw;

const
  ANCHO_VISTA  = 480;     { pixeles del mundo que entran en la pantalla }
  ALTO_VISTA   = 270;
  AGUA         = 3;       { numero del tile de agua en el tileset }
  MAX_PASOS    = 512;
  VELOCIDAD    = 4;       { casillas por segundo }
  ANCHO_CUADRO = 16;      { cada cuadro de heroe.png }
  ALTO_CUADRO  = 24;
  ZOOM_MINIMO  = 1;
  ZOOM_MAXIMO  = 4;
  PASO_ZOOM    = 0.25;    { por cada vuelta de la rueda }

var
  mapa: FwTilemap;
  imagenHeroe: FwTexture;               { 4 cuadros de 16x24 }
  caminable: FwGrid;                    { '.' se puede pisar, '#' no }
  col, fila: Single;                    { el heroe, en casillas (con decimales) }
  caminoCol, caminoFila: array[0..MAX_PASOS - 1] of LongInt;
  pasos: LongInt = 0;                   { largo del camino que sigue }
  actual: LongInt = 0;                  { paso al que esta yendo }
  caminando: Boolean = False;
  espejo: LongInt = FW_FLIP_NONE;       { el dibujo mira a la derecha }
  colMouse, filaMouse: LongInt;         { casilla bajo el mouse }
  largoAlMouse: LongInt = 0;            { pasos hasta ahi; 0 si no se llega }
  zoom: Single;
  inicio: LongInt;

{ Se camina donde no hay objetos (la capa "objetos" pasa a '#') ni agua. }
procedure PrepararCaminable;
var suelo, objetos, c, f: LongInt;
begin
  suelo := fw_tilemap_layer_find(mapa, 'suelo');
  objetos := fw_tilemap_layer_find(mapa, 'objetos');
  caminable := fw_tilemap_layer_to_grid(mapa, objetos);
  for f := 0 to fw_tilemap_rows(mapa) - 1 do
    for c := 0 to fw_tilemap_cols(mapa) - 1 do
      if fw_tilemap_get(mapa, suelo, c, f) = AGUA then
        fw_grid_set(caminable, c, f, Ord('#'));
end;

{ Se busca el camino hasta el mouse en cada frame, para mostrarlo antes del click. }
procedure BuscarCaminoAlMouse;
begin
  colMouse := fw_iso_mouse_col();
  filaMouse := fw_iso_mouse_row();
  largoAlMouse := fw_grid_find_path(caminable, Floor(col), Floor(fila),
                                    colMouse, filaMouse, '.', FW_TRUE);
end;

procedure SeguirCaminoAlMouse;
var i: LongInt;
begin
  pasos := Min(largoAlMouse, MAX_PASOS);
  for i := 0 to pasos - 1 do
  begin
    caminoCol[i] := fw_path_col(i);
    caminoFila[i] := fw_path_row(i);
  end;
  actual := 0;
end;

{ Avanza hacia el centro de la proxima casilla del camino. }
procedure Caminar;
var destinoCol, destinoFila, avance, nuevaCol, nuevaFila, haciaLaDerecha: Single;
begin
  caminando := actual < pasos;
  if not caminando then Exit;
  destinoCol := caminoCol[actual] + 0.5;
  destinoFila := caminoFila[actual] + 0.5;
  avance := VELOCIDAD * fw_delta();
  nuevaCol := fw_move_towards_x(col, fila, destinoCol, destinoFila, avance);
  nuevaFila := fw_move_towards_y(col, fila, destinoCol, destinoFila, avance);

  { en isometrico, ir a la derecha en pantalla es sumar columnas o restar filas }
  haciaLaDerecha := (nuevaCol - col) - (nuevaFila - fila);
  if haciaLaDerecha < -0.001 then espejo := FW_FLIP_H;
  if haciaLaDerecha > 0.001 then espejo := FW_FLIP_NONE;

  col := nuevaCol;
  fila := nuevaFila;
  if (col = destinoCol) and (fila = destinoFila) then
    Inc(actual);
end;

{ La camara sigue al heroe sin salirse del mapa; la rueda cambia el zoom. }
procedure MoverCamara;
var x, y: Single;
begin
  zoom := fw_clamp(fw_camera_zoom() + fw_mouse_wheel() * PASO_ZOOM, ZOOM_MINIMO, ZOOM_MAXIMO);
  fw_camera_set(fw_camera_x(), fw_camera_y(), zoom, 0);
  x := fw_iso_to_world_x(col, fila, 0);
  y := fw_iso_to_world_y(col, fila, 0) - 12;     { mirar al cuerpo, no a los pies }
  fw_camera_follow(x, y, 6);
end;

function ElegirCuadro: LongInt;
begin
  if not caminando then
    Exit(0);
  Result := Trunc(fw_time() * 8) mod 4;          { 8 cuadros por segundo }
end;

{ El mapa (piso + objetos ordenados), el camino hasta el mouse y el heroe. }
procedure DibujarMundo;
var i, c, f: LongInt; borde: FwColor;
begin
  fw_tilemap_draw(mapa);
  for i := 0 to largoAlMouse - 1 do
  begin
    c := fw_path_col(i);
    f := fw_path_row(i);
    fw_iso_draw_diamond(c, f, 0, fw_rgba(255, 255, 120, 90), FW_TRUE);
  end;
  if fw_grid_inside(caminable, colMouse, filaMouse) then
  begin
    if largoAlMouse > 0 then borde := FW_WHITE
    else borde := fw_rgb(255, 60, 60);           { rojo: no se llega }
    fw_iso_draw_diamond(colMouse, filaMouse, 0, borde, FW_FALSE);
  end;
  { el dibujo se apoya en el centro de la casilla }
  fw_iso_draw_frame(imagenHeroe, ANCHO_CUADRO, ALTO_CUADRO, ElegirCuadro,
                    col - 0.5, fila - 0.5, 0, espejo);
end;

procedure DibujarInterfaz;
var texto: String;
begin
  fw_camera_reset();
  texto := Format('Casilla %d,%d   zoom %.2f   FPS %d',
                  [Floor(col), Floor(fila), zoom, Round(fw_fps())]);
  fw_fill_rect(0, 0, ANCHO_VISTA, 14, fw_rgba(0, 0, 0, 140));
  fw_draw_debug_text(texto, 4, 3, FW_WHITE);
  fw_draw_debug_text('Click: caminar   Rueda: zoom', 4, 256, fw_rgb(200, 200, 220));
end;

begin
  if not fw_init('14 - Isometrico con Tiled', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(ANCHO_VISTA, ALTO_VISTA, FW_SCALE_LETTERBOX);
  fw_set_clear_color(fw_rgb(24, 26, 40));

  mapa := fw_tilemap_load('assets/mapa.tmx');          { tambien configura fw_iso }
  imagenHeroe := fw_texture_load('assets/heroe.png');
  if (mapa = FW_NONE) or (imagenHeroe = FW_NONE) then
  begin
    WriteLn('Faltan archivos: ', fw_last_error());
    fw_shutdown();
    Halt(1);
  end;
  PrepararCaminable;

  inicio := fw_tilemap_object_find(mapa, 'inicio');
  col := fw_tilemap_object_col(mapa, inicio);
  fila := fw_tilemap_object_row(mapa, inicio);

  fw_camera_set_bounds(0, 0, fw_tilemap_width(mapa), fw_tilemap_height(mapa));
  fw_camera_set(fw_iso_to_world_x(col, fila, 0), fw_iso_to_world_y(col, fila, 0), 1.5, 0);

  while fw_frame() do
  begin
    { entrada }
    BuscarCaminoAlMouse;
    if fw_was_mouse_pressed(FW_MOUSE_LEFT) and (largoAlMouse > 0) then
      SeguirCaminoAlMouse;

    { logica }
    Caminar;
    MoverCamara;

    { dibujo }
    DibujarMundo;

    { interfaz }
    DibujarInterfaz;
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
  end;

  fw_shutdown();
end.
