{ Ejemplo 39 - Mapas con tilesets y autotiling

  Una isla generada al azar, dibujada con imagenes en vez de colores: la
  orilla del agua, el borde del pasto y los arboles se acomodan solos segun
  las casillas vecinas. Se puede pintar encima y ver como se acomodan.

    Flechas / WASD   mover la camara
    1..5             elegir terreno (agua, arena, pasto, bosque, montana)
    Click            pintar
    Tab              vista cuadrada / isometrica
    R                otra isla
    Esc              salir

  El mapa (FwGrid) dice QUE hay en cada casilla; el tileset dice COMO se
  ve. Los dos tilesets de suelo (cuadrado e isometrico) tienen los cuadros
  en el mismo orden, asi que las reglas se escriben una sola vez y cambiar
  de vista es cambiar de tileset. Las hojas las dibuja
  assets/generar_assets.py.

  Novedades: fw_tileset_create, fw_tileset_set_variants,
  fw_tileset_set_autotile, fw_tileset_set_animation, fw_tileset_set_raised,
  fw_tileset_draw, fw_tileset_frame, fw_autotile_blob_mask. }
program TilesetsYAutotiling;

uses SysUtils, fw;

const
  COLUMNAS         = 64;
  FILAS            = 48;
  VELOCIDAD_CAMARA = 220;    { pixeles por segundo }
  PRIMER_PASTO     = 16;     { cuadros de las hojas de suelo (ver generar_assets.py) }
  PRIMER_AGUA      = 64;
  PASOS_AGUA       = 2;
  VELOCIDAD_AGUA   = 2;      { pasos por segundo }
  { Lo que se puede pintar, en el orden de las teclas 1..5 }
  TERRENOS = '~:.T^';
  NOMBRES: array[0..4] of String = ('agua', 'arena', 'pasto', 'bosque', 'montana');

type
  TVista = record
    suelo: FwTileset;
    objetos: FwTileset;
    anchoCasilla, altoCasilla: Single;
  end;
  PVista = ^TVista;

var
  isla: FwGrid;
  cuadrada: TVista;
  isometrica: TVista;
  esIsometrica: Boolean = False;
  terrenoElegido: LongInt = 2;       { indice en TERRENOS }
  camaraX, camaraY: Single;          { centro de la pantalla, en el mundo }
  semilla: LongWord = 7;
  hayHojas: Boolean;
  dt: Single;
  i: LongInt;

{ Las mismas reglas para las dos vistas: los cuadros estan en el mismo orden. }
procedure ConfigurarSuelo(suelo: FwTileset);
begin
  fw_tileset_set_variants(suelo, ':', 0, 4);
  { bosque y montana llevan pasto abajo: se unen con el pasto }
  fw_tileset_set_autotile(suelo, '.T^', PRIMER_PASTO, FW_AUTOTILE_BLOB, '.T^');
  fw_tileset_set_autotile(suelo, '~', PRIMER_AGUA, FW_AUTOTILE_EDGES, '~');
  fw_tileset_set_animation(suelo, '~', PASOS_AGUA, VELOCIDAD_AGUA, 16);
end;

procedure ConfigurarObjetos(objetos: FwTileset);
begin
  fw_tileset_set_variants(objetos, 'T', 0, 3);
  fw_tileset_set_variants(objetos, '^', 3, 2);
  fw_tileset_set_raised(objetos, 'T^', True);   { tapan lo que esta detras }
end;

function CrearVista(var vista: TVista; const suelo, objetos: String;
                    ancho, alto: Single; altoObjeto: LongInt): Boolean;
var
  hojaSuelo, hojaObjetos: FwTexture;
begin
  hojaSuelo := fw_texture_load(suelo);
  hojaObjetos := fw_texture_load(objetos);
  if (hojaSuelo = FW_NONE) or (hojaObjetos = FW_NONE) then
    Exit(False);
  vista.suelo := fw_tileset_create(hojaSuelo, Round(ancho), Round(alto));
  vista.objetos := fw_tileset_create(hojaObjetos, Round(ancho), altoObjeto);
  vista.anchoCasilla := ancho;
  vista.altoCasilla := alto;
  ConfigurarSuelo(vista.suelo);
  ConfigurarObjetos(vista.objetos);
  Result := True;
end;

procedure GenerarIsla;
begin
  fw_grid_generate(isla, semilla, 0.09, '~~~~~:::....TT^');
end;

function VistaActual: PVista;
begin
  if esIsometrica then
    Result := @isometrica
  else
    Result := @cuadrada;
end;

{ Cambia la forma del mapa sin mover lo que se mira: misma casilla al centro. }
procedure CambiarVista;
var
  col, fila, forma: LongInt;
  vista: PVista;
begin
  col := fw_grid_col_at(isla, camaraX, camaraY);
  fila := fw_grid_row_at(isla, camaraX, camaraY);
  esIsometrica := not esIsometrica;
  forma := FW_GRID_SQUARE;
  if esIsometrica then
    forma := FW_GRID_ISO;
  vista := VistaActual;
  fw_grid_set_shape(isla, forma);
  fw_grid_set_cell_size(isla, vista^.anchoCasilla, vista^.altoCasilla);
  camaraX := fw_grid_cell_x(isla, col, fila);
  camaraY := fw_grid_cell_y(isla, col, fila);
end;

procedure MoverCamara(dt: Single);
begin
  camaraX := camaraX + fw_axis_x() * VELOCIDAD_CAMARA * dt;
  camaraY := camaraY + fw_axis_y() * VELOCIDAD_CAMARA * dt;
end;

{ Pintar es cambiar el mapa: el tileset lee las vecinas al dibujar. }
procedure Pintar;
var
  col, fila: LongInt;
begin
  col := fw_grid_mouse_col(isla);
  fila := fw_grid_mouse_row(isla);
  if fw_grid_inside(isla, col, fila) then
    fw_grid_set(isla, col, fila, Ord(TERRENOS[terrenoElegido + 1]));
end;

procedure DibujarIsla;
var
  vista: PVista;
  col, fila: LongInt;
begin
  vista := VistaActual;
  fw_tileset_draw(vista^.suelo, isla);
  fw_tileset_draw(vista^.objetos, isla);
  col := fw_grid_mouse_col(isla);
  fila := fw_grid_mouse_row(isla);
  if fw_grid_inside(isla, col, fila) then
    fw_grid_draw_cell(isla, col, fila, fw_rgba(255, 255, 255, 200), False);
end;

{ Que tile eligio el autotiling bajo el mouse y que vecinas tiene. }
procedure DibujarDetalle;
var
  col, fila, cuadro, vecinas: LongInt;
  texto: String;
  esPasto: Boolean;
begin
  col := fw_grid_mouse_col(isla);
  fila := fw_grid_mouse_row(isla);
  if not fw_grid_inside(isla, col, fila) then
    Exit;
  cuadro := fw_tileset_frame(VistaActual^.suelo, isla, col, fila);
  texto := Format('Casilla %d,%d  tile %d', [col, fila, cuadro]);
  esPasto := (cuadro >= PRIMER_PASTO) and (cuadro < PRIMER_PASTO + 47);
  if esPasto then
  begin
    vecinas := fw_autotile_blob_mask(cuadro - PRIMER_PASTO);
    texto := Format('Casilla %d,%d  tile %d  vecinas %d', [col, fila, cuadro, vecinas]);
  end;
  fw_draw_debug_text(texto, 4, 16, fw_rgb(230, 230, 200));
end;

procedure DibujarInterfaz;
var
  vista, texto: String;
begin
  vista := 'cuadrada';
  if esIsometrica then
    vista := 'isometrica';
  texto := Format('Pintar: %d %s   Vista: %s',
                  [terrenoElegido + 1, NOMBRES[terrenoElegido], vista]);
  fw_fill_rect(0, 0, 480, 28, fw_rgba(0, 0, 0, 150));
  fw_draw_debug_text(texto, 4, 4, FW_WHITE);
  DibujarDetalle;
  fw_fill_rect(0, 254, 480, 16, fw_rgba(0, 0, 0, 150));
  fw_draw_debug_text('1-5 terreno  Click pintar  Tab vista  R otra', 4, 258,
                     fw_rgb(220, 220, 230));
end;

begin
  if not fw_init('39 - Tilesets y autotiling', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX);

  hayHojas := CrearVista(cuadrada, 'assets/suelo.png', 'assets/objetos.png', 16, 16, 24)
          and CrearVista(isometrica, 'assets/suelo_iso.png', 'assets/objetos_iso.png',
                         32, 16, 40);
  if not hayHojas then
  begin
    WriteLn('Faltan imagenes: ', fw_last_error());
    fw_shutdown();
    Halt(1);
  end;
  isla := fw_grid_create(COLUMNAS, FILAS, Ord('~'));
  fw_grid_set_cell_size(isla, cuadrada.anchoCasilla, cuadrada.altoCasilla);
  GenerarIsla;
  camaraX := fw_grid_cell_x(isla, COLUMNAS div 2, FILAS div 2);
  camaraY := fw_grid_cell_y(isla, COLUMNAS div 2, FILAS div 2);

  while fw_frame() do
  begin
    dt := fw_delta();

    { entrada }
    for i := 0 to 4 do
      if fw_was_key_pressed(FW_KEY_1 + i) then
        terrenoElegido := i;
    if fw_was_key_pressed(FW_KEY_TAB) then CambiarVista;
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
    if fw_was_key_pressed(FW_KEY_R) then
    begin
      semilla := semilla + 1;
      GenerarIsla;
    end;

    { logica }
    MoverCamara(dt);
    fw_camera_set(camaraX, camaraY, 1, 0);
    if fw_is_mouse_down(FW_MOUSE_LEFT) then
      Pintar;

    { dibujo }
    fw_clear(fw_rgb(40, 70, 120));
    DibujarIsla;

    { interfaz }
    fw_camera_reset();
    DibujarInterfaz;
  end;

  fw_shutdown();
end.
