{ Ejemplo 64 - Editor de niveles dentro del juego
  
  El nivel es un archivo de texto (assets/nivel.txt). Se juega caminando
  por la isla y con F2 se abre el editor encima del mismo mapa: paleta con
  las imagenes del tileset, lapiz, rectangulo, balde, gotero, deshacer y
  guardar. Al cerrar el editor se sigue jugando en el nivel cambiado; al
  guardar, el archivo queda listo para la proxima vez que arranque.
  
    Flechas / WASD   caminar (en el editor: mover la camara)
    F2               abrir / cerrar el editor
    En el editor     1..5 pincel, B lapiz, R rectangulo, F balde,
                     click izq. pintar, click der. gotero, rueda acercar,
                     Ctrl+Z / Ctrl+Y deshacer y rehacer, Ctrl+S guardar,
                     G grilla
    Esc              salir
  
  Novedades: fw_editor_open, fw_editor_close, fw_editor_active,
  fw_editor_add_brush, fw_editor_set_tilesets, fw_editor_update,
  fw_editor_draw, fw_editor_changed, fw_tileset_draw_value, fw_grid_save. }
program EditorDeNiveles;

uses SysUtils, fw;

const
  ANCHO        = 480;
  ALTO         = 270;
  CASILLA      = 16;
  VELOCIDAD    = 80;
  PRIMER_PASTO = 16;          { cuadros de la hoja de suelo (ejemplo 39) }
  PRIMER_AGUA  = 64;
  NIVEL        = 'assets/nivel.txt';

var
  mapa: FwGrid;
  suelo, objetos: FwTileset;
  hojaHeroe: FwTexture;
  heroeX: Single = 0;
  heroeY: Single = 0;
  mirandoIzquierda: Boolean = False;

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
  fw_tileset_set_under(objetos, 'T^', Ord('.'));    { en la paleta: con pasto abajo }
end;

{ La paleta del editor: que valor pone cada pincel }
procedure PrepararEditor;
begin
  fw_editor_add_brush(Ord('.'), 'pasto');
  fw_editor_add_brush(Ord(':'), 'arena');
  fw_editor_add_brush(Ord('~'), 'agua');
  fw_editor_add_brush(Ord('T'), 'arbol');
  fw_editor_add_brush(Ord('^'), 'monte');
  fw_editor_set_tilesets(suelo, objetos);
end;

function SePuedePisar(x, y: Single): Boolean;
var
  col, fila: LongInt;
begin
  col := fw_grid_col_at(mapa, x, y);
  fila := fw_grid_row_at(mapa, x, y);
  Result := fw_grid_inside(mapa, col, fila) and not fw_grid_is(mapa, col, fila, '~^T');
end;

procedure MoverHeroe(dt: Single);
var
  nuevoX, nuevoY: Single;
begin
  nuevoX := heroeX + fw_axis_x() * VELOCIDAD * dt;
  nuevoY := heroeY + fw_axis_y() * VELOCIDAD * dt;
  if SePuedePisar(nuevoX, heroeY) then
    heroeX := nuevoX;
  if SePuedePisar(heroeX, nuevoY) then
    heroeY := nuevoY;
  if fw_axis_x() < 0 then
    mirandoIzquierda := True;
  if fw_axis_x() > 0 then
    mirandoIzquierda := False;
  fw_camera_set(heroeX, heroeY, 1, 0);
end;

procedure AbrirOCerrarEditor;
begin
  if fw_editor_active() then
  begin
    fw_editor_close();
    Exit;
  end;
  fw_editor_open(mapa, NIVEL);
end;

procedure DibujarHeroe;
var
  cuadro, giro: LongInt;
begin
  cuadro := 0;
  if (not fw_editor_active()) and ((fw_axis_x() <> 0) or (fw_axis_y() <> 0)) then
    cuadro := Trunc(fw_time() * 8) mod 4;
  giro := FW_FLIP_NONE;
  if mirandoIzquierda then
    giro := FW_FLIP_H;
  fw_draw_frame(hojaHeroe, 16, 24, cuadro, heroeX - 8, heroeY - 22, giro);
end;

procedure DibujarAyuda;
begin
  if fw_editor_active() then
    Exit;
  fw_camera_reset();
  fw_fill_rect(0, ALTO - 14, ANCHO, 14, fw_rgba(0, 0, 0, 150));
  fw_draw_debug_text('WASD caminar   F2 editor', 4, ALTO - 11, fw_rgb(220, 220, 230));
end;

begin
  if not fw_init('64 - Editor de niveles', ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(ANCHO, ALTO, FW_SCALE_LETTERBOX);
  PrepararTilesets;
  PrepararEditor;
  hojaHeroe := fw_texture_load('assets/heroe.png');
  mapa := fw_grid_load(NIVEL);
  if mapa = FW_NONE then
  begin
    WriteLn('No se pudo leer el nivel: ', fw_last_error());
    fw_shutdown();
    Halt(1);
  end;
  fw_grid_set_cell_size(mapa, CASILLA, CASILLA);
  heroeX := fw_grid_cell_x(mapa, 20, 12);
  heroeY := fw_grid_cell_y(mapa, 20, 12);

  while fw_frame() do
  begin
    if fw_was_key_pressed(FW_KEY_ESCAPE) then
      fw_quit();
    if fw_was_key_pressed(FW_KEY_F2) then
      AbrirOCerrarEditor;
    if fw_editor_active() then
      fw_editor_update()                        { el editor maneja todo }
    else
      MoverHeroe(fw_delta());

    fw_clear(fw_rgb(20, 30, 50));
    fw_tileset_draw(suelo, mapa);
    fw_tileset_draw(objetos, mapa);
    DibujarHeroe;
    fw_editor_draw();                           { si esta abierto: arriba de todo }
    DibujarAyuda;
  end;

  fw_shutdown();
end.
