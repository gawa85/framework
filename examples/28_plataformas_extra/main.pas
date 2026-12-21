{ Ejemplo 28 - Extras de plataformas

  Un nivel de plataformas con rampas, una escalera, una plataforma y agua
  animada. Todo sale del mapa de Tiled.

    Flechas / WASD   mover
    Espacio          saltar (soltarlo antes: salto mas corto)
    Shift            dash
    Arriba / Abajo   trepar, en la escalera

  Las formas (rampa, escalera, plataforma) y la animacion del agua estan
  puestas en el tileset con Tiled (propiedad "shape" y editor de animacion).
  El mapa tambien trae propiedades propias: su titulo y la velocidad del
  objeto "inicio". El dash hace temblar la camara, que tiene zona muerta.

  Novedades: FW_TILE_*, fw_tilemap_tile_shape, fw_tilemap_get_at,
  fw_tilemap_*_property, fw_parse_number, fw_body_set_climbing, fw_body_on_ladder,
  fw_body_dash, fw_body_on_slope,
  fw_camera_set_deadzone, fw_camera_shake. }
program PlataformasExtra;

uses SysUtils, fw;

const
  ANCHO          = 10;     { del jugador, en pixeles }
  ALTO           = 14;
  GRAVEDAD       = 900;    { pixeles por segundo, cada segundo }
  CAIDA_MAXIMA   = 400;    { pixeles por segundo }
  SALTO          = 300;    { pixeles por segundo, hacia arriba }
  TREPAR_X       = 30;     { en la escalera, pixeles por segundo }
  TREPAR_Y       = 60;
  VELOCIDAD_DASH = 300;    { pixeles por segundo }
  DURACION_DASH  = 0.15;   { segundos }

var
  mapa: FwTilemap;
  jugador: FwBody;
  velocidad: Single;          { caminando; la trae el objeto "inicio" del mapa }
  mirando: Single = 1;        { 1 derecha, -1 izquierda: para ahi sale el dash }
  x, y: Single;

{ Donde arranca y que tan rapido camina salen del mapa: el objeto "inicio"
  tiene una propiedad propia "velocidad", puesta en Tiled. }
procedure CrearJugador;
var
  inicio: LongInt;
  propiedad: String;
  inicioX, inicioY: Single;
begin
  inicio := fw_tilemap_object_find(mapa, 'inicio');
  propiedad := fw_tilemap_object_property(mapa, inicio, 'velocidad');
  velocidad := fw_parse_number(propiedad, 80);           { 80 si el mapa no la trae }

  inicioX := fw_tilemap_object_x(mapa, inicio);
  inicioY := fw_tilemap_object_y(mapa, inicio);
  jugador := fw_body_create(inicioX, inicioY, ANCHO, ALTO);
  fw_body_set_gravity(jugador, GRAVEDAD, CAIDA_MAXIMA);
  fw_body_set_tilemap(jugador, mapa, 0, -1);             { choca con la capa 0 }
  fw_body_set_jump_assist(jugador, 0.1, 0.1);            { coyote y buffer, en segundos }
end;

procedure MoverJugador;
var ejeX, ejeY: Single;
begin
  ejeX := fw_axis_x();
  ejeY := fw_axis_y();
  if ejeX <> 0 then
    mirando := ejeX;

  { en la escalera, arriba o abajo engancha al jugador }
  if fw_body_on_ladder(jugador) and (ejeY <> 0) then
    fw_body_set_climbing(jugador, True);

  if fw_body_is_climbing(jugador) then
    fw_body_set_velocity(jugador, ejeX * TREPAR_X, ejeY * TREPAR_Y)
  else if not fw_body_is_dashing(jugador) then           { durante el dash manda el dash }
    fw_body_set_velocity_x(jugador, ejeX * velocidad);

  if fw_was_key_pressed(FW_KEY_SPACE) then  fw_body_jump(jugador, SALTO);
  if fw_was_key_released(FW_KEY_SPACE) then fw_body_cut_jump(jugador, 0.5);

  if fw_was_key_pressed(FW_KEY_LSHIFT) and not fw_body_is_dashing(jugador) then
  begin
    fw_body_dash(jugador, mirando * VELOCIDAD_DASH, 0, DURACION_DASH);
    fw_camera_shake(3, 0.2);
  end;
end;

procedure DibujarJugador(x, y: Single);
var color: FwColor;
begin
  color := fw_rgb(240, 90, 80);
  if fw_body_is_dashing(jugador) then
    color := fw_rgb(255, 240, 120);
  fw_fill_rect(x, y, ANCHO, ALTO, color);
end;

{ Arriba: el titulo del mapa (propiedad propia) y lo que esta haciendo el jugador }
{ Nombre de cada forma de tile (FW_TILE_*): las pone Tiled con la
  propiedad "shape" del tileset, o el codigo con fw_tilemap_set_tile_shape. }
function NombreDeForma(forma: LongInt): String;
begin
  case forma of
    FW_TILE_SOLID:  Result := 'solido';
    FW_TILE_ONEWAY: Result := 'plataforma';
    FW_TILE_SLOPE_UP, FW_TILE_SLOPE_DOWN,
    FW_TILE_SLOPE_UP_LOW, FW_TILE_SLOPE_UP_HIGH,
    FW_TILE_SLOPE_DOWN_HIGH, FW_TILE_SLOPE_DOWN_LOW: Result := 'rampa';
    FW_TILE_LADDER: Result := 'escalera';
    FW_TILE_EMPTY:  Result := 'vacio';
  else
    Result := 'piso';         { FW_TILE_NORMAL }
  end;
end;

procedure DibujarInterfaz;
var rampa, escalera, dash, estado, debajo: String;
    piesX, piesY: Single;
    tile: LongInt;
begin
  fw_draw_debug_text(fw_tilemap_property(mapa, 'titulo'), 4, 4, FW_WHITE);

  rampa := '';
  escalera := '';
  dash := '';
  if fw_body_on_slope(jugador) then
    rampa := 'rampa ';
  if fw_body_is_climbing(jugador) then
    escalera := 'trepando '
  else if fw_body_on_ladder(jugador) then
    escalera := 'escalera ';
  if fw_body_is_dashing(jugador) then
    dash := 'dash';

  estado := rampa + escalera + dash;
  fw_draw_debug_text(estado, 4, 14, FW_YELLOW);

  { el tile que esta justo debajo de los pies }
  piesX := fw_body_x(jugador) + ANCHO / 2;
  piesY := fw_body_y(jugador) + ALTO + 1;
  tile := fw_tilemap_get_at(mapa, 0, piesX, piesY);
  debajo := 'debajo: aire';
  if tile <> 0 then
    debajo := 'debajo: ' + NombreDeForma(fw_tilemap_tile_shape(mapa, tile));
  fw_draw_debug_text(debajo, 4, 24, FW_GRAY);
end;

begin
  if not fw_init('28 - Extras de plataformas', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX);

  mapa := fw_tilemap_load('assets/nivel.tmx');
  if mapa = FW_NONE then
  begin
    WriteLn('No se pudo cargar el mapa: ', fw_last_error());
    fw_shutdown();
    Halt(1);
  end;
  CrearJugador;

  fw_camera_set_bounds(0, 0, fw_tilemap_width(mapa), fw_tilemap_height(mapa));
  fw_camera_set_deadzone(60, 40);      { la camara no se mueve mientras el jugador ande ahi }

  while fw_frame() do
  begin
    { entrada }
    MoverJugador;
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();

    { dibujo: la camara sigue al centro del jugador }
    x := fw_body_render_x(jugador);
    y := fw_body_render_y(jugador);
    fw_camera_follow(x + ANCHO / 2, y + ALTO / 2, 8);
    fw_clear(fw_rgb(36, 40, 64));
    fw_tilemap_draw(mapa);                               { el agua se anima sola }
    DibujarJugador(x, y);

    { interfaz, en coordenadas de pantalla }
    fw_camera_reset();
    DibujarInterfaz;
  end;

  fw_shutdown();
end.
