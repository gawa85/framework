{ Ejemplo 37 - Zonas que recuerdan

  Un pueblo, una casa y una cueva. Las puertas llevan de una zona a otra
  con un fundido. Lo que se hace en cada zona queda: las monedas juntadas
  no vuelven, el cofre sigue abierto y la reja de la cueva sigue levantada.

    WASD / flechas     caminar
    E                  abrir el cofre o mover la palanca (al lado)
    F5                 guardar la partida
    F9                 cargar la partida

  Las zonas, sus puntos de llegada y sus puertas estan en assets/zonas.json;
  los mapas son texto. Todo lo de las zonas vive en un FwData: guardar es
  escribirlo en un archivo y cargar es copiar lo leido adentro.

  Novedades: fw_world_create, fw_world_load, fw_world_set_entity_tag,
  fw_world_enter, fw_world_entered, fw_world_first_visit, fw_world_zone,
  fw_world_grid, fw_world_spawn_col, fw_world_spawn_row, fw_world_take_link,
  fw_world_changing, fw_world_mark, fw_world_is_marked, fw_world_zone_count,
  fw_world_zone_name, fw_world_visited, fw_world_store, fw_world_restore,
  fw_data_copy. }
program ZonasQueRecuerdan;

uses SysUtils, fw;

const
  ANCHO_PANTALLA = 480;     { pantalla logica }
  ALTO_PANTALLA  = 270;
  CASILLA        = 16;      { pixeles }
  VELOCIDAD      = 80;      { pixeles por segundo }
  MEDIO_CUERPO   = 5;       { el jugador ocupa 10 x 10 pixeles }
  PISABLE        = '.DES';  { piso, puerta, entrada de la cueva, salida }
  VALOR_MONEDA   = 1;
  MONEDAS_COFRE  = 10;
  DURACION_AVISO = 2;       { segundos }

var
  mundo: FwWorld;
  estado: FwData;           { la partida entera }
  mapa: FwGrid;             { el de la zona actual (es del mundo) }
  jugadorX, jugadorY: Single;
  archivo: String;
  aviso: String = '';
  avisoTiempo: Single = 0;
  zonas: FwData;
  dt: Single;
  col, fila: LongInt;

procedure MostrarAviso(const texto: String);
begin
  aviso := texto;
  avisoTiempo := DURACION_AVISO;
end;

{ Los colores son del dibujo, no de la partida: se ponen al entrar }
procedure PintarMapa;
var piso: FwColor;
begin
  piso := fw_rgb(78, 120, 60);                      { pasto del pueblo }
  if fw_world_zone(mundo) = 'casa' then
    piso := fw_rgb(120, 90, 60);
  if fw_world_zone(mundo) = 'cueva' then
    piso := fw_rgb(70, 66, 74);
  fw_grid_set_cell_size(mapa, CASILLA, CASILLA);
  fw_grid_set_color(mapa, '.',  piso);
  fw_grid_set_color(mapa, ' ',  FW_BLACK);
  fw_grid_set_color(mapa, '#',  fw_rgb(110, 75, 55));
  fw_grid_set_color(mapa, 'M',  fw_rgb(95, 90, 85));
  fw_grid_set_color(mapa, 'T',  fw_rgb(35, 70, 35));
  fw_grid_set_color(mapa, 'DS', fw_rgb(200, 160, 90));
  fw_grid_set_color(mapa, 'E',  fw_rgb(20, 18, 24));
  fw_grid_set_color(mapa, '|',  fw_rgb(150, 150, 160));
  fw_grid_set_color(mapa, 'C',  fw_rgb(200, 150, 40));
  fw_grid_set_color(mapa, 'c',  fw_rgb(90, 60, 30));
  fw_grid_set_color(mapa, 'L',  piso);
end;

{ La primera vez: las 'o' del mapa se vuelven monedas de la zona }
procedure CrearMonedas;
var c, f: LongInt;
    x, y: Single;
    moneda: FwEntity;
begin
  for f := 0 to fw_grid_rows(mapa) - 1 do
    for c := 0 to fw_grid_cols(mapa) - 1 do
    begin
      if not fw_grid_is(mapa, c, f, 'o') then
        Continue;
      x := fw_grid_cell_x(mapa, c, f);
      y := fw_grid_cell_y(mapa, c, f);
      moneda := fw_entity_create(x - 3, y - 3, 6, 6);
      fw_entity_add_tag(moneda, 'zona');                { el mundo la guarda con la zona }
      fw_entity_add_tag(moneda, 'moneda');
      fw_entity_set(moneda, 'valor', VALOR_MONEDA);
      fw_grid_set(mapa, c, f, Ord('.'));
    end;
end;

{ Primer frame en una zona: mapa, lugar de llegada y, si es nueva, lo que tiene }
procedure PrepararZona;
begin
  mapa := fw_world_grid(mundo);
  PintarMapa;
  if fw_world_spawn_col(mundo) >= 0 then
  begin
    jugadorX := fw_grid_cell_x(mapa, fw_world_spawn_col(mundo), fw_world_spawn_row(mundo));
    jugadorY := fw_grid_cell_y(mapa, fw_world_spawn_col(mundo), fw_world_spawn_row(mundo));
  end;
  if fw_world_first_visit(mundo) then
    CrearMonedas;
end;

function PuedePararse(x, y: Single): Boolean;
var esquina, c, f: LongInt;
    esquinaX, esquinaY: Single;
begin
  for esquina := 0 to 3 do
  begin
    esquinaX := x - MEDIO_CUERPO + (esquina mod 2) * 2 * MEDIO_CUERPO;
    esquinaY := y - MEDIO_CUERPO + (esquina div 2) * 2 * MEDIO_CUERPO;
    c := fw_grid_col_at(mapa, esquinaX, esquinaY);
    f := fw_grid_row_at(mapa, esquinaX, esquinaY);
    if not fw_grid_is(mapa, c, f, PISABLE) then
      Exit(False);
  end;
  Result := True;
end;

procedure MoverJugador(dt: Single);
var pasoX, pasoY: Single;
begin
  pasoX := fw_axis_x() * VELOCIDAD * dt;
  pasoY := fw_axis_y() * VELOCIDAD * dt;
  if PuedePararse(jugadorX + pasoX, jugadorY) then
    jugadorX := jugadorX + pasoX;
  if PuedePararse(jugadorX, jugadorY + pasoY) then
    jugadorY := jugadorY + pasoY;
end;

procedure JuntarMonedas;
var moneda: FwEntity;
    total: Double;
begin
  moneda := fw_entity_nearest(jugadorX, jugadorY, 'moneda', 9);
  if moneda = FW_NONE then
    Exit;
  total := fw_data_get_number(estado, 'monedas', 0) + fw_entity_get(moneda, 'valor');
  fw_data_set_number(estado, 'monedas', total);
  fw_entity_destroy(moneda);
end;

{ Lo que hay en las cuatro casillas de al lado que sea de 'cosas', o #0 }
function CosaAlLado(const cosas: String; out colCosa, filaCosa: LongInt): Char;
const
  PASOS_COL: array[0..3] of LongInt = (1, -1, 0, 0);
  PASOS_FILA: array[0..3] of LongInt = (0, 0, 1, -1);
var c, f, i: LongInt;
begin
  c := fw_grid_col_at(mapa, jugadorX, jugadorY);
  f := fw_grid_row_at(mapa, jugadorX, jugadorY);
  for i := 0 to 3 do
  begin
    colCosa := c + PASOS_COL[i];
    filaCosa := f + PASOS_FILA[i];
    if fw_grid_is(mapa, colCosa, filaCosa, cosas) then
      Exit(Chr(fw_grid_get(mapa, colCosa, filaCosa)));
  end;
  Result := #0;
end;

{ El cofre queda abierto en el mapa; la palanca, en una marca de la zona }
procedure UsarCosa;
var c, f, colReja, filaReja: LongInt;
    cosa: Char;
    total: Double;
begin
  cosa := CosaAlLado('CL', c, f);
  if cosa = 'C' then
  begin
    fw_grid_set(mapa, c, f, Ord('c'));
    total := fw_data_get_number(estado, 'monedas', 0) + MONEDAS_COFRE;
    fw_data_set_number(estado, 'monedas', total);
    MostrarAviso('El cofre tenia 10 monedas');
  end;
  if (cosa = 'L') and not fw_world_is_marked(mundo, 'palanca') then
  begin
    fw_world_mark(mundo, 'palanca');
    colReja := fw_grid_find_col(mapa, '|');
    filaReja := fw_grid_find_row(mapa, '|');
    fw_grid_set(mapa, colReja, filaReja, Ord('.'));
    MostrarAviso('Se escucha una reja que sube');
  end;
end;

procedure Guardar;
begin
  fw_world_store(mundo);                            { la zona actual pasa al FwData }
  fw_data_set_number(estado, 'jugador.x', jugadorX);
  fw_data_set_number(estado, 'jugador.y', jugadorY);
  if fw_data_save(estado, archivo) then
    MostrarAviso('Partida guardada');
end;

procedure Cargar;
var leida: FwData;
begin
  leida := fw_data_load(archivo);
  if leida = FW_NONE then
  begin
    MostrarAviso('No hay partida guardada');
    Exit;
  end;
  fw_data_copy(estado, '', leida, '');              { el mismo FwData, con lo leido }
  fw_data_free(leida);
  fw_world_restore(mundo);
  jugadorX := fw_data_get_number(estado, 'jugador.x', jugadorX);
  jugadorY := fw_data_get_number(estado, 'jugador.y', jugadorY);
  MostrarAviso('Partida cargada');
end;

procedure DibujarZona;
var colPalanca: LongInt;
    x, y, puntaX: Single;
    moneda: FwEntity;
begin
  fw_clear(FW_BLACK);
  fw_grid_draw(mapa);
  colPalanca := fw_grid_find_col(mapa, 'L');
  if colPalanca >= 0 then
  begin
    x := fw_grid_cell_x(mapa, colPalanca, fw_grid_find_row(mapa, 'L'));
    y := fw_grid_cell_y(mapa, colPalanca, fw_grid_find_row(mapa, 'L'));
    puntaX := x - 5;
    if fw_world_is_marked(mundo, 'palanca') then
      puntaX := x + 5;
    fw_draw_line(x, y + 5, puntaX, y - 5, fw_rgb(200, 200, 210));
    fw_fill_rect(x - 4, y + 3, 8, 4, fw_rgb(90, 90, 100));
  end;
  moneda := fw_entity_next(FW_NONE, 'moneda');
  while moneda <> FW_NONE do
  begin
    fw_fill_circle(fw_entity_x(moneda) + 3, fw_entity_y(moneda) + 3, 3, fw_rgb(250, 210, 60));
    moneda := fw_entity_next(moneda, 'moneda');
  end;
  fw_fill_rect(jugadorX - MEDIO_CUERPO, jugadorY - MEDIO_CUERPO, 10, 10, fw_rgb(60, 140, 255));
end;

{ Arriba: donde estoy y las monedas. Abajo: las zonas ya visitadas }
procedure DibujarInterfaz;
var x, ancho, avisoX: Single;
    monedas: Double;
    i, c, f: LongInt;
    zona, texto: String;
begin
  monedas := fw_data_get_number(estado, 'monedas', 0);
  texto := fw_world_zone(mundo) + '   Monedas: ' + FormatFloat('0', monedas);
  fw_fill_rect(0, 256, ANCHO_PANTALLA, 14, FW_BLACK);
  fw_draw_debug_text(texto, 6, 259, fw_rgb(240, 210, 120));
  x := 250;
  fw_draw_debug_text('Visitadas:', x, 259, fw_rgb(160, 160, 160));
  x := x + 88;
  for i := 0 to fw_world_zone_count(mundo) - 1 do
  begin
    zona := fw_world_zone_name(mundo, i);
    if not fw_world_visited(mundo, zona) then
      Continue;
    fw_draw_debug_text(zona, x, 259, FW_WHITE);
    x := x + fw_text_width(FW_NONE, zona) + 8;
  end;
  if CosaAlLado('CL', c, f) <> #0 then
    fw_draw_debug_text('E', jugadorX - 4, jugadorY - 18, FW_YELLOW);
  if avisoTiempo > 0 then
  begin
    ancho := fw_text_width(FW_NONE, aviso);
    avisoX := (ANCHO_PANTALLA - ancho) / 2;
    fw_fill_rect(avisoX - 8, 6, ancho + 16, 18, fw_rgba(20, 18, 30, 220));
    fw_draw_debug_text(aviso, avisoX, 11, fw_rgb(255, 230, 140));
  end;
end;

begin
  if not fw_init('37 - Zonas que recuerdan', ANCHO_PANTALLA * 2, ALTO_PANTALLA * 2, 0) then
    Halt(1);
  fw_set_logical_size(ANCHO_PANTALLA, ALTO_PANTALLA, FW_SCALE_LETTERBOX);
  archivo := fw_save_path('fw', 'ejemplo37') + 'zonas.json';
  estado := fw_data_create();
  mundo := fw_world_create(estado);
  zonas := fw_data_load('assets/zonas.json');
  if not fw_world_load(mundo, zonas, '') then
    WriteLn('Ojo con zonas.json: ', fw_last_error());
  fw_data_free(zonas);
  fw_world_set_entity_tag(mundo, 'zona');
  fw_world_enter(mundo, 'pueblo', 'inicio');

  while fw_frame() do
  begin
    dt := fw_delta();
    if fw_world_entered(mundo) then
      PrepararZona;

    { entrada: durante el fundido no se hace nada }
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
    if not fw_world_changing(mundo) then
    begin
      if fw_was_key_pressed(FW_KEY_E) then UsarCosa;
      if fw_was_key_pressed(FW_KEY_F5) then Guardar;
      if fw_was_key_pressed(FW_KEY_F9) then Cargar;
    end;

    { logica }
    if not fw_world_changing(mundo) then
      MoverJugador(dt);
    JuntarMonedas;
    col := fw_grid_col_at(mapa, jugadorX, jugadorY);
    fila := fw_grid_row_at(mapa, jugadorX, jugadorY);
    fw_world_take_link(mundo, col, fila);           { pisar una puerta }
    avisoTiempo := avisoTiempo - dt;

    { dibujo }
    DibujarZona;

    { interfaz }
    DibujarInterfaz;
  end;

  fw_shutdown();
end.
