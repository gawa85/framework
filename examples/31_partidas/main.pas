{ Ejemplo 31 - Guardar y cargar la partida

  Un explorador recorre un mapa generado y va descubriendo la niebla.

    Flechas   mover al explorador
    N         mapa nuevo (al azar)
    F5        guardar la partida
    F9        cargar la ultima partida guardada

  La partida es un FwData (JSON) que se arma por partes: cada modulo del
  motor sabe guardarse y cargarse solo. Se guarda en la carpeta de partidas
  del usuario (fw_save_path), primero en un .tmp: si se corta, no se rompe.

  Novedades: fw_grid_to_data, fw_grid_from_data, fw_fog_to_data,
  fw_fog_from_data, fw_entity_to_data, fw_entity_from_data, fw_random_state. }
program Partidas;

uses SysUtils, fw;

const
  COLUMNAS = 60;
  FILAS    = 32;
  CASILLA  = 16;
  PISABLE  = '.T';        { pradera y bosque; agua y montana no }
  ALTO_VENTANA = FILAS * CASILLA + 32;    { el mapa y una franja arriba para el texto }

var
  mapa: FwGrid = 0;
  niebla: FwFog = 0;
  explorador: FwEntity = 0;   { su x, y son la columna y la fila }
  archivo: String;
  aviso: String = '';         { lo ultimo que paso, arriba de todo }
  col, fila: LongInt;
  x, y: Single;
  pasos, descubierto: LongInt;

{ Los colores son del dibujo, no de la partida: se ponen cada vez. }
procedure PrepararMapa;
begin
  fw_grid_set_cell_size(mapa, CASILLA, CASILLA);
  fw_grid_set_origin(mapa, 0, 32);
  fw_grid_set_color(mapa, '~', fw_rgb(50, 90, 170));
  fw_grid_set_color(mapa, '.', fw_rgb(110, 160, 80));
  fw_grid_set_color(mapa, 'T', fw_rgb(60, 120, 60));
  fw_grid_set_color(mapa, '^', fw_rgb(120, 110, 100));
  niebla := fw_fog_create(mapa);
  fw_fog_set_blockers(niebla, '^');    { las montanas tapan la vista }
end;

procedure BorrarTodo;
begin
  if mapa = 0 then Exit;
  fw_fog_free(niebla);
  fw_grid_free(mapa);
  fw_entity_destroy(explorador);
end;

procedure MapaNuevo;
var c, f: LongInt;
begin
  BorrarTodo;
  mapa := fw_grid_create(COLUMNAS, FILAS, Ord('.'));
  fw_grid_generate(mapa, fw_random_int(1, 100000), 0.12, '~~...TT^');
  PrepararMapa;

  { el explorador arranca en el centro, en un claro de pradera }
  c := COLUMNAS div 2;
  f := FILAS div 2;
  fw_grid_fill_area(mapa, c - 1, f - 1, 3, 3, Ord('.'));
  explorador := fw_entity_create(c, f, 1, 1);
  fw_entity_set_name(explorador, 'explorador');
  fw_entity_set(explorador, 'pasos', 0);
  aviso := 'Mapa nuevo';
end;

procedure Guardar;
var partida: FwData;
begin
  partida := fw_data_create();
  fw_grid_to_data(mapa, partida, 'mapa');
  fw_fog_to_data(niebla, partida, 'niebla');
  fw_entity_to_data(partida, 'entidades', '');          { '' = todas }
  fw_data_set_number(partida, 'azar', fw_random_state());

  if fw_data_save(partida, archivo) then aviso := 'Partida guardada'
  else aviso := 'No se pudo guardar';
  fw_data_free(partida);
end;

procedure Cargar;
var partida: FwData; guardado: FwGrid;
begin
  partida := fw_data_load(archivo);
  if partida = 0 then
  begin
    aviso := 'Todavia no hay una partida guardada';
    Exit;
  end;
  guardado := fw_grid_from_data(partida, 'mapa');
  if guardado <> 0 then
  begin
    BorrarTodo;
    mapa := guardado;
    PrepararMapa;
    fw_fog_from_data(niebla, partida, 'niebla');
    fw_entity_from_data(partida, 'entidades');
    explorador := fw_entity_find('explorador');
    fw_random_seed(Trunc(fw_data_get_number(partida, 'azar', 1)));
    aviso := 'Partida cargada';
  end;
  fw_data_free(partida);
end;

procedure Mover(dc, df: LongInt);
var c, f: LongInt;
begin
  c := Trunc(fw_entity_x(explorador)) + dc;
  f := Trunc(fw_entity_y(explorador)) + df;
  if not fw_grid_is(mapa, c, f, PISABLE) then Exit;
  fw_entity_set_position(explorador, c, f);
  fw_entity_add(explorador, 'pasos', 1);
end;

begin
  if not fw_init('31 - Guardar y cargar la partida', COLUMNAS * CASILLA, ALTO_VENTANA, 0) then
    Halt(1);
  archivo := fw_save_path('fw', 'ejemplo31') + 'partida.json';
  fw_random_randomize();
  MapaNuevo;
  aviso := 'F5 guardar, F9 cargar, N mapa nuevo';

  while fw_frame() do
  begin
    { entrada }
    if fw_was_key_pressed(FW_KEY_LEFT) then Mover(-1, 0);
    if fw_was_key_pressed(FW_KEY_RIGHT) then Mover(1, 0);
    if fw_was_key_pressed(FW_KEY_UP) then Mover(0, -1);
    if fw_was_key_pressed(FW_KEY_DOWN) then Mover(0, 1);
    if fw_was_key_pressed(FW_KEY_N) then MapaNuevo;
    if fw_was_key_pressed(FW_KEY_F5) then Guardar;
    if fw_was_key_pressed(FW_KEY_F9) then Cargar;
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();

    { niebla: se ve alrededor del explorador }
    col := Trunc(fw_entity_x(explorador));
    fila := Trunc(fw_entity_y(explorador));
    fw_fog_begin(niebla);
    fw_fog_reveal(niebla, col, fila, 5);

    { dibujo }
    fw_clear(fw_rgb(0, 0, 0));
    fw_grid_draw(mapa);
    x := fw_grid_cell_x(mapa, col, fila);
    y := fw_grid_cell_y(mapa, col, fila);
    fw_fill_circle(x, y, 6, fw_rgb(255, 220, 60));
    fw_fog_draw(niebla);

    { interfaz }
    pasos := Trunc(fw_entity_get(explorador, 'pasos'));
    descubierto := COLUMNAS * FILAS - fw_fog_count(niebla, FW_FOG_HIDDEN);
    fw_draw_debug_text(aviso + '  -  pasos: ' + IntToStr(pasos) +
                       '  -  descubierto: ' + IntToStr(descubierto) + ' casillas', 8, 12, FW_WHITE);
  end;

  fw_shutdown();
end.
