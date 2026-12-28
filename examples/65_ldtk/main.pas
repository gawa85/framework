{ Ejemplo 65 - Niveles de LDtk
  
  LDtk es un editor de niveles gratuito (ldtk.io). Su proyecto (.ldtk) se
  carga como un mapa mas: las capas de tiles se dibujan con
  fw_tilemap_draw, la capa IntGrid "Suelo" da las colisiones (1 = agua) y
  las entidades (Jugador, Moneda, Cartel) son objetos con sus campos como
  propiedades. El proyecto tiene dos niveles; Tab pasa al otro.
  assets/generar_nivel.py arma assets/nivel.ldtk; uno hecho en LDtk se
  carga igual.
  
    Flechas / WASD   caminar
    Tab              otro nivel
    Esc              salir
  
  Novedades: fw_tilemap_load_ldtk (y las capas IntGrid como valores en
  fw_tilemap_layer_to_grid). }
program NivelesDeLDtk;

uses SysUtils, fw;

const
  ANCHO       = 480;
  ALTO        = 270;
  PROYECTO    = 'assets/nivel.ldtk';
  VELOCIDAD   = 90;
  MAX_MONEDAS = 32;

type
  TMoneda = record
    x, y: Single;
    valor: LongInt;
    juntada: Boolean;
  end;

var
  mapa: FwTilemap = 0;
  suelo: FwGrid = 0;                 { '1' agua, '2' arena, '3' pasto }
  hojaHeroe, imagenMoneda: FwTexture;
  monedas: array[0..MAX_MONEDAS - 1] of TMoneda;
  cantidadMonedas: LongInt = 0;
  heroeX: Single = 0;
  heroeY: Single = 0;
  cartelX: Single = 0;
  cartelY: Single = 0;
  cartelTexto: String = '';
  nivelActual: LongInt = 0;
  puntos: LongInt = 0;

{ Los nombres de los niveles estan en el mismo .ldtk (es JSON) }
function CantidadDeNiveles: LongInt;
var
  datos: FwData;
begin
  datos := fw_data_load(PROYECTO);
  Result := fw_data_count(datos, 'levels');
  fw_data_free(datos);
end;

function NombreDeNivel(indice: LongInt): String;
var
  datos: FwData;
begin
  datos := fw_data_load(PROYECTO);
  Result := fw_data_get_text(datos, Format('levels[%d].identifier', [indice]), '');
  fw_data_free(datos);
end;

{ Las entidades del nivel: donde arranca el jugador, monedas y el cartel }
procedure LeerEntidades;
var
  i: LongInt;
  tipo: String;
  x, y: Single;
begin
  cantidadMonedas := 0;
  cartelTexto := '';
  for i := 0 to fw_tilemap_object_count(mapa) - 1 do
  begin
    tipo := fw_tilemap_object_type(mapa, i);
    x := fw_tilemap_object_x(mapa, i) + fw_tilemap_object_w(mapa, i) / 2;
    y := fw_tilemap_object_y(mapa, i) + fw_tilemap_object_h(mapa, i);
    if tipo = 'Jugador' then
    begin
      heroeX := x;
      heroeY := y;
    end;
    if (tipo = 'Moneda') and (cantidadMonedas < MAX_MONEDAS) then
    begin
      monedas[cantidadMonedas].x := x;
      monedas[cantidadMonedas].y := y - 8;
      monedas[cantidadMonedas].valor :=
        StrToIntDef(fw_tilemap_object_property(mapa, i, 'valor'), 0);
      monedas[cantidadMonedas].juntada := False;
      Inc(cantidadMonedas);
    end;
    if tipo = 'Cartel' then
    begin
      cartelX := x;
      cartelY := y - 8;
      cartelTexto := fw_tilemap_object_property(mapa, i, 'texto');
    end;
  end;
end;

procedure CargarNivel(indice: LongInt);
var
  nombre: String;
begin
  nombre := NombreDeNivel(indice);
  if mapa <> 0 then
    fw_tilemap_free(mapa);
  if suelo <> 0 then
    fw_grid_free(suelo);
  mapa := fw_tilemap_load_ldtk(PROYECTO, nombre);
  suelo := fw_tilemap_layer_to_grid(mapa, fw_tilemap_layer_find(mapa, 'Suelo'));
  fw_grid_set_cell_size(suelo, fw_tilemap_tile_width(mapa), fw_tilemap_tile_height(mapa));
  nivelActual := indice;
  LeerEntidades;
end;

function SePuedePisar(x, y: Single): Boolean;
var
  col, fila: LongInt;
begin
  col := fw_grid_col_at(suelo, x, y);
  fila := fw_grid_row_at(suelo, x, y);
  Result := fw_grid_inside(suelo, col, fila) and not fw_grid_is(suelo, col, fila, '1');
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
end;

procedure JuntarMonedas;
var
  i: LongInt;
begin
  for i := 0 to cantidadMonedas - 1 do
    if (not monedas[i].juntada) and
       (fw_distance(heroeX, heroeY - 8, monedas[i].x, monedas[i].y) < 12) then
    begin
      monedas[i].juntada := True;
      Inc(puntos, monedas[i].valor);
    end;
end;

procedure DibujarMundo;
var
  i, cuadro: LongInt;
begin
  fw_tilemap_draw(mapa);
  for i := 0 to cantidadMonedas - 1 do
    if not monedas[i].juntada then
      fw_draw_texture(imagenMoneda, monedas[i].x - 8, monedas[i].y - 8);
  if cartelTexto <> '' then
  begin
    fw_fill_rect(cartelX - 6, cartelY - 6, 12, 10, fw_rgb(150, 100, 50));
    fw_fill_rect(cartelX - 1, cartelY + 4, 2, 6, fw_rgb(110, 70, 40));
  end;
  cuadro := 0;
  if (fw_axis_x() <> 0) or (fw_axis_y() <> 0) then
    cuadro := Trunc(fw_time() * 8) mod 4;
  fw_draw_frame(hojaHeroe, 16, 24, cuadro, heroeX - 8, heroeY - 22, FW_FLIP_NONE);
end;

procedure DibujarDatos;
begin
  fw_fill_rect(0, 0, ANCHO, 26, fw_rgba(0, 0, 0, 170));
  fw_draw_debug_text(Format('%s  (nivel %d de %d: %s)',
                     [fw_tilemap_property(mapa, 'titulo'), nivelActual + 1, CantidadDeNiveles,
                      fw_tilemap_property(mapa, 'identifier')]), 4, 4, FW_WHITE);
  fw_draw_debug_text(Format('puntos %d   capas %d   entidades %d',
                     [puntos, fw_tilemap_layer_count(mapa), fw_tilemap_object_count(mapa)]),
                     4, 15, fw_rgb(240, 220, 120));
  if (cartelTexto <> '') and (fw_distance(heroeX, heroeY, cartelX, cartelY) < 28) then
  begin
    fw_fill_rect(80, ALTO - 50, ANCHO - 160, 22, fw_rgba(0, 0, 0, 200));
    fw_draw_debug_text(cartelTexto, 90, ALTO - 43, fw_rgb(255, 240, 200));
  end;
  fw_fill_rect(0, ALTO - 14, ANCHO, 14, fw_rgba(0, 0, 0, 150));
  fw_draw_debug_text('WASD caminar   Tab otro nivel', 4, ALTO - 11, fw_rgb(220, 220, 230));
end;

begin
  if not fw_init('65 - Niveles de LDtk', ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(ANCHO, ALTO, FW_SCALE_LETTERBOX);
  hojaHeroe := fw_texture_load('assets/heroe.png');
  imagenMoneda := fw_texture_load('assets/moneda.png');
  CargarNivel(0);
  if mapa = 0 then
  begin
    WriteLn('No se pudo cargar el nivel: ', fw_last_error());
    fw_shutdown();
    Halt(1);
  end;

  while fw_frame() do
  begin
    if fw_was_key_pressed(FW_KEY_ESCAPE) then
      fw_quit();
    if fw_was_key_pressed(FW_KEY_TAB) then
      CargarNivel((nivelActual + 1) mod CantidadDeNiveles);
    MoverHeroe(fw_delta());
    JuntarMonedas;

    fw_clear(fw_rgb(30, 42, 68));
    fw_camera_set(heroeX, heroeY, 1, 0);
    fw_camera_set_bounds(0, 0, fw_tilemap_width(mapa), fw_tilemap_height(mapa));
    DibujarMundo;
    fw_camera_reset();
    DibujarDatos;
  end;

  fw_shutdown();
end.
