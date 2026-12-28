{ Ejemplo 62 - Un mundo sin fin, por pedazos
  
  El mundo no tiene borde: esta cortado en pedazos de 16x16 casillas y solo
  estan en memoria los que rodean al heroe. Al caminar se generan los de
  adelante (de a dos por cuadro, primero los mas cercanos) y se sueltan los
  que quedan lejos. Los arboles que se talan siguen talados al volver: el
  pedazo cambiado se guarda al soltarlo. Las orillas empalman entre pedazos.
  
    Flechas / WASD   caminar (Shift: correr; en el agua se nada despacio)
    Click            talar el arbol (suma madera)
    Tab              ver los pedazos
    Esc              salir
  
  Novedades: fw_chunks_create, fw_chunks_template, fw_chunks_set_radius,
  fw_chunks_set_budget, fw_chunks_update, fw_chunks_poll,
  fw_chunks_event_x, fw_chunks_event_y, fw_chunks_event_grid,
  fw_chunks_get_at, fw_chunks_set, fw_chunks_col_at, fw_chunks_row_at,
  fw_chunks_grid, fw_chunks_count, fw_chunks_pending, fw_chunks_data,
  fw_chunks_draw_tiles, fw_grid_noise. }
program MundoSinFin;

uses SysUtils, fw;

const
  ANCHO        = 480;
  ALTO         = 270;
  PEDAZO       = 16;          { casillas por lado }
  CASILLA      = 16;          { pixeles }
  SEMILLA      = 2024;
  VELOCIDAD    = 90;          { pixeles por segundo }
  NADANDO      = 0.4;         { en el agua, parte de la velocidad }
  PRIMER_PASTO = 16;          { cuadros de la hoja de suelo (ejemplo 39) }
  PRIMER_AGUA  = 64;

var
  mundo: FwChunks;
  suelo, objetos: FwTileset;
  hojaHeroe: FwTexture;
  heroeX: Single = 0;
  heroeY: Single = 0;
  mirandoIzquierda: Boolean = False;
  verPedazos: Boolean = False;
  generados: LongInt = 0;
  soltados: LongInt = 0;
  madera: LongInt = 0;

procedure PrepararTilesets;
begin
  suelo := fw_tileset_create(fw_texture_load('assets/suelo.png'), CASILLA, CASILLA);
  fw_tileset_set_variants(suelo, ':', 0, 4);
  fw_tileset_set_autotile(suelo, '.T^', PRIMER_PASTO, FW_AUTOTILE_BLOB, '.T^');
  fw_tileset_set_autotile(suelo, '~', PRIMER_AGUA, FW_AUTOTILE_EDGES, '~');
  fw_tileset_set_animation(suelo, '~', 2, 2, 16);
  objetos := fw_tileset_create(fw_texture_load('assets/objetos.png'), CASILLA, 24);
  fw_tileset_set_variants(objetos, 'T', 0, 3);
  fw_tileset_set_variants(objetos, '^', 3, 2);
end;

procedure PrepararMundo;
begin
  mundo := fw_chunks_create(PEDAZO, CASILLA, CASILLA, Ord('.'));
  fw_chunks_set_radius(mundo, 1, 2);          { carga a 1 pedazo, suelta a mas de 2 }
  fw_chunks_set_budget(mundo, 2);             { de a dos por cuadro }
end;

{ Los avisos del mundo: llenar los pedazos nuevos y contar }
procedure AtenderPedazos;
var
  aviso: LongInt;
begin
  aviso := fw_chunks_poll(mundo);
  while aviso <> FW_CHUNK_NONE do
  begin
    if aviso = FW_CHUNK_GENERATE then
    begin
      fw_grid_noise(fw_chunks_event_grid(mundo), SEMILLA, 0.06, '~~~~::.....TTT^^');
      Inc(generados);
    end;
    if aviso = FW_CHUNK_UNLOADED then
      Inc(soltados);
    aviso := fw_chunks_poll(mundo);
  end;
end;

function SePuedePisar(x, y: Single): Boolean;
var
  valor: LongInt;
begin
  valor := fw_chunks_get_at(mundo, x, y);
  Result := (valor <> Ord('^')) and (valor <> -1);
end;

procedure MoverHeroe(dt: Single);
var
  rapidez, nuevoX, nuevoY: Single;
begin
  rapidez := VELOCIDAD;
  if fw_is_key_down(FW_KEY_LSHIFT) then
    rapidez := VELOCIDAD * 4;
  if fw_chunks_get_at(mundo, heroeX, heroeY) = Ord('~') then
    rapidez := rapidez * NADANDO;
  nuevoX := heroeX + fw_axis_x() * rapidez * dt;
  nuevoY := heroeY + fw_axis_y() * rapidez * dt;
  if SePuedePisar(nuevoX, heroeY) then
    heroeX := nuevoX;
  if SePuedePisar(heroeX, nuevoY) then
    heroeY := nuevoY;
  if fw_axis_x() < 0 then
    mirandoIzquierda := True;
  if fw_axis_x() > 0 then
    mirandoIzquierda := False;
end;

{ Talar: el cambio queda en el pedazo y se guarda al soltarlo }
procedure Talar;
var
  x, y: Single;
  col, fila: LongInt;
begin
  x := fw_screen_to_world_x(fw_mouse_x(), fw_mouse_y());
  y := fw_screen_to_world_y(fw_mouse_x(), fw_mouse_y());
  col := fw_chunks_col_at(mundo, x);
  fila := fw_chunks_row_at(mundo, y);
  if fw_chunks_get(mundo, col, fila) = Ord('T') then
  begin
    fw_chunks_set(mundo, col, fila, Ord('.'));
    Inc(madera);
  end;
end;

procedure DibujarPedazos;
var
  centroX, centroY, x, y: LongInt;
  lado: Single;
begin
  centroX := fw_chunks_col_at(mundo, heroeX) div PEDAZO;
  centroY := fw_chunks_row_at(mundo, heroeY) div PEDAZO;
  lado := PEDAZO * CASILLA;
  for y := centroY - 4 to centroY + 4 do
    for x := centroX - 4 to centroX + 4 do
      if fw_chunks_grid(mundo, x, y) <> FW_NONE then
        fw_draw_rect(x * lado, y * lado, lado, lado, fw_rgba(255, 255, 0, 160));
end;

procedure DibujarHeroe;
var
  cuadro, giro: LongInt;
begin
  cuadro := 0;
  if (fw_axis_x() <> 0) or (fw_axis_y() <> 0) then
    cuadro := Trunc(fw_time() * 8) mod 4;
  giro := FW_FLIP_NONE;
  if mirandoIzquierda then
    giro := FW_FLIP_H;
  fw_draw_frame(hojaHeroe, 16, 24, cuadro, heroeX - 8, heroeY - 22, giro);
end;

procedure DibujarDatos;
var
  col, fila, cambiados: LongInt;
begin
  col := fw_chunks_col_at(mundo, heroeX);
  fila := fw_chunks_row_at(mundo, heroeY);
  cambiados := fw_data_count(fw_chunks_data(mundo), '');
  fw_fill_rect(0, 0, ANCHO, 26, fw_rgba(0, 0, 0, 170));
  fw_draw_debug_text(Format('casilla %d,%d   cargados %d  esperando %d',
                     [col, fila, fw_chunks_count(mundo), fw_chunks_pending(mundo)]),
                     4, 4, FW_WHITE);
  fw_draw_debug_text(Format('generados %d  soltados %d  con cambios %d  madera %d',
                     [generados, soltados, cambiados, madera]), 4, 15, fw_rgb(200, 220, 160));
  fw_fill_rect(0, ALTO - 14, ANCHO, 14, fw_rgba(0, 0, 0, 150));
  fw_draw_debug_text('WASD caminar  Shift correr  Click talar  Tab pedazos', 4, ALTO - 11,
                     fw_rgb(220, 220, 230));
end;

begin
  if not fw_init('62 - Mundo sin fin', ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(ANCHO, ALTO, FW_SCALE_LETTERBOX);
  PrepararTilesets;
  PrepararMundo;
  hojaHeroe := fw_texture_load('assets/heroe.png');

  { Al empezar se carga todo lo de alrededor de una vez, y se busca pasto }
  fw_chunks_set_budget(mundo, 0);
  fw_chunks_update(mundo, heroeX, heroeY);
  AtenderPedazos;
  fw_chunks_set_budget(mundo, 2);
  while (not SePuedePisar(heroeX, heroeY)) and (heroeX < PEDAZO * CASILLA * 2) do
    heroeX := heroeX + CASILLA;

  while fw_frame() do
  begin
    if fw_was_key_pressed(FW_KEY_ESCAPE) then
      fw_quit();
    if fw_was_key_pressed(FW_KEY_TAB) then
      verPedazos := not verPedazos;
    MoverHeroe(fw_delta());
    fw_chunks_update(mundo, heroeX, heroeY);
    AtenderPedazos;

    fw_camera_set(heroeX, heroeY, 1, 0);
    if fw_was_mouse_pressed(FW_MOUSE_LEFT) then
      Talar;
    fw_clear(fw_rgb(20, 30, 50));
    fw_chunks_draw_tiles(mundo, suelo);
    fw_chunks_draw_tiles(mundo, objetos);
    DibujarHeroe;
    if verPedazos then
      DibujarPedazos;

    fw_camera_reset();
    DibujarDatos;
  end;

  fw_shutdown();
end.
