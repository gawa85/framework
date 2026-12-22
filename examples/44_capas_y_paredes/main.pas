{ Ejemplo 44 - Personajes por capas y paredes que se aclaran

  Un caballero camina por una cripta isometrica dibujada con arte de verdad
  (de Flare, CC-BY-SA 3.0): baldosas de distintos tamanos y un personaje
  armado con cuatro imagenes (piernas, pecho, cabeza, espada) que se mueven
  juntas. Cuando pasa detras de una pared, la pared se vuelve transparente.

    WASD / flechas   caminar
    Click            golpe
    T                tinte: normal, rojo, fantasma
    + / -            mas grande / mas chico
    V                paredes que se aclaran: si / no
    Esc              salir

  Las baldosas vienen en assets/mazmorra.json: cada una con su recorte y su
  punto de apoyo (el piso es un rombo; una pared, mucho mas alta). Las capas
  del personaje copian la animacion de la primera con fw_anim_sync; la
  espada va detras del cuerpo cuando mira hacia arriba o a la izquierda.

  Novedades: fw_tileset_load, fw_tileset_set_variant_list,
  fw_tileset_set_autotile_list, fw_anim_sync, fw_anim_set_tint,
  fw_anim_set_scale, fw_anim_scale, fw_iso_set_reveal. }
program CapasYParedes;

uses SysUtils, Math, fw;

const
  ANCHO_PANTALLA = 1280;
  ALTO_PANTALLA  = 720;
  ANCHO_CASILLA  = 96;       { pixeles del rombo }
  ALTO_CASILLA   = 48;
  VELOCIDAD      = 3.5;      { casillas por segundo }
  CANTIDAD_CAPAS          = 4;
  CAMINABLE      = '.x';     { piso y huesos }
  ALTURA_REVELAR = 45;       { pixeles: el pecho del personaje }
  RADIO_REVELAR  = 70;       { pixeles alrededor de ese punto }
  OPACIDAD_PARED = 0.3;
  { N=1 E=2 S=4 O=8: que pieza de pared va segun sus vecinas (0 = columna suelta) }
  PAREDES = '110,66,66,66,66,64,66,64,66,64,65,65,66,64,65,66';
  PLANO =
    '##############' + LineEnding +
    '#............#' + LineEnding +
    '#..x.........#' + LineEnding +
    '#....#...#...#' + LineEnding +
    '#............#' + LineEnding +
    '#.........x..#' + LineEnding +
    '#............#' + LineEnding +
    '#....#...#...#' + LineEnding +
    '#..x.........#' + LineEnding +
    '#............#' + LineEnding +
    '#............#' + LineEnding +
    '##############';
  { De abajo hacia arriba; la espada es la ultima }
  ARCHIVOS: array[0..CANTIDAD_CAPAS - 1] of String = (
    'assets/heroe_leather_pants.json',
    'assets/heroe_leather_chest.json',
    'assets/heroe_head_short.json',
    'assets/heroe_longsword.json');
  ESPADA = 3;
  NOMBRES_TINTE: array[0..2] of String = ('normal', 'rojo', 'fantasma');

var
  sala: FwGrid;
  baldosas: FwTileset;
  capas: array[0..CANTIDAD_CAPAS - 1] of FwAnimator;
  heroeCol: Single = 6.5;
  heroeFila: Single = 5.5;
  golpeando: Boolean = False;
  tinte: LongInt = 0;             { 0 normal, 1 rojo, 2 fantasma }
  escala: Single = 1;
  revelar: Boolean = True;
  dt, x, y: Single;

procedure PrepararSala;
begin
  sala := fw_grid_from_text(PLANO);
  fw_grid_set_shape(sala, FW_GRID_ISO);
  fw_grid_set_cell_size(sala, ANCHO_CASILLA, ALTO_CASILLA);

  baldosas := fw_tileset_load('assets/mazmorra.json');
  fw_tileset_set_variant_list(baldosas, '.', '16,17,18,19,36,37,38');
  fw_tileset_set_variant_list(baldosas, 'x', '176,177,178,179');
  fw_tileset_set_autotile_list(baldosas, '#', PAREDES, FW_AUTOTILE_EDGES, '#');
  fw_tileset_set_under(baldosas, 'x#', Ord('.'));   { piso abajo de huesos y paredes }
  fw_tileset_set_raised(baldosas, '#', True);        { altas: se ordenan con el personaje }
end;

procedure PrepararHeroe;
var
  i: LongInt;
begin
  for i := 0 to CANTIDAD_CAPAS - 1 do
    capas[i] := fw_anim_load_aseprite(ARCHIVOS[i]);
  fw_anim_play(capas[0], 'quieto');
end;

{ Mueve si la casilla de destino se camina: primero en columnas, despues en filas }
procedure Mover(pasoCol, pasoFila: Single);
begin
  if fw_grid_is(sala, Floor(heroeCol + pasoCol), Floor(heroeFila), CAMINABLE) then
    heroeCol := heroeCol + pasoCol;
  if fw_grid_is(sala, Floor(heroeCol), Floor(heroeFila + pasoFila), CAMINABLE) then
    heroeFila := heroeFila + pasoFila;
end;

{ Solo se mueve la primera capa: las demas la copian }
procedure MoverHeroe(dt: Single);
var
  lider: FwAnimator;
  derecha, abajo, pasoCol, pasoFila, largo: Single;
begin
  lider := capas[0];
  if fw_was_mouse_pressed(FW_MOUSE_LEFT) then
  begin
    fw_anim_play(lider, 'golpe');
    fw_anim_restart(lider);
    golpeando := True;
  end;
  if golpeando and fw_anim_finished(lider) then
    golpeando := False;
  if golpeando then
    Exit;
  derecha := fw_axis_x();
  abajo := fw_axis_y();
  if (derecha = 0) and (abajo = 0) then
  begin
    fw_anim_play(lider, 'quieto');
    Exit;
  end;
  fw_anim_play(lider, 'correr');
  fw_anim_face(lider, derecha, abajo);             { hacia donde va en la pantalla }

  { las flechas mueven en la pantalla: hay que pasarlas a la grilla }
  pasoCol := derecha + abajo;
  pasoFila := abajo - derecha;
  largo := Sqrt(pasoCol * pasoCol + pasoFila * pasoFila);
  Mover(pasoCol / largo * VELOCIDAD * dt, pasoFila / largo * VELOCIDAD * dt);
end;

function ColorDelTinte: FwColor;
begin
  if tinte = 1 then
    Exit(fw_rgb(255, 110, 110));
  if tinte = 2 then
    Exit(fw_rgba(170, 200, 255, 120));               { el alfa lo hace transparente }
  Result := FW_WHITE;
end;

procedure CambiarEscala(cambio: Single);
begin
  escala := Min(2.0, Max(0.5, escala + cambio));
end;

procedure VestirCapas;
var
  i: LongInt;
begin
  for i := 0 to CANTIDAD_CAPAS - 1 do
  begin
    if i > 0 then
      fw_anim_sync(capas[i], capas[0]);              { misma animacion, momento y direccion }
    fw_anim_set_tint(capas[i], ColorDelTinte);
    fw_anim_set_scale(capas[i], escala);
  end;
end;

{ Mirando hacia arriba o a la izquierda, la espada queda detras del cuerpo }
function EspadaAtras: Boolean;
var
  direccion: LongInt;
begin
  direccion := fw_anim_direction(capas[0]);
  Result := (direccion >= FW_DIR_SOUTHWEST) and (direccion <= FW_DIR_NORTH);
end;

procedure DibujarHeroe;
var
  col, fila: Single;
  i: LongInt;
begin
  { todas en el mismo lugar: se dibujan en el orden en que se piden }
  col := heroeCol - 0.5;
  fila := heroeFila - 0.5;
  if EspadaAtras then
    fw_iso_draw_anim(capas[ESPADA], col, fila, 0, FW_FLIP_NONE);
  for i := 0 to CANTIDAD_CAPAS - 1 do
    if i <> ESPADA then
      fw_iso_draw_anim(capas[i], col, fila, 0, FW_FLIP_NONE);
  if not EspadaAtras then
    fw_iso_draw_anim(capas[ESPADA], col, fila, 0, FW_FLIP_NONE);
end;

procedure DibujarSala;
begin
  fw_clear(fw_rgb(12, 10, 16));
  fw_tileset_draw(baldosas, sala);
  DibujarHeroe;
  { las paredes delante del pecho del personaje se dibujan transparentes }
  if revelar then
    fw_iso_set_reveal(heroeCol - 0.5, heroeFila - 0.5, ALTURA_REVELAR * escala,
                      RADIO_REVELAR * escala, OPACIDAD_PARED)
  else
    fw_iso_set_reveal(0, 0, 0, 0, 1);                { radio 0: apagado }
end;

procedure DibujarInterfaz;
var
  paredes, texto: String;
begin
  fw_camera_reset();
  fw_fill_rect(0, 0, ANCHO_PANTALLA, 26, fw_rgba(0, 0, 0, 170));
  paredes := 'normales';
  if revelar then
    paredes := 'se aclaran';
  texto := Format('Tinte (T): %s   Escala (+/-): %.2f   Paredes (V): %s',
                  [NOMBRES_TINTE[tinte], fw_anim_scale(capas[0]), paredes]);
  fw_draw_debug_text(texto, 8, 9, FW_WHITE);
  fw_draw_debug_text('WASD caminar   Click golpe', 8, ALTO_PANTALLA - 16, fw_rgb(200, 200, 210));
end;

begin
  if not fw_init('44 - Personajes por capas y paredes que se aclaran', ANCHO_PANTALLA,
                 ALTO_PANTALLA, 0) then
    Halt(1);
  fw_iso_setup(ANCHO_CASILLA, ALTO_CASILLA);       { el mismo rombo que la grilla }
  PrepararSala;
  PrepararHeroe;
  if (baldosas = FW_NONE) or (capas[0] = FW_NONE) then
  begin
    WriteLn('Faltan imagenes: ', fw_last_error());
    fw_shutdown();
    Halt(1);
  end;

  while fw_frame() do
  begin
    dt := fw_delta();

    { entrada }
    if fw_was_key_pressed(FW_KEY_ESCAPE) then
      fw_quit();
    if fw_was_key_pressed(FW_KEY_T) then
      tinte := (tinte + 1) mod 3;
    if fw_was_key_pressed(FW_KEY_V) then
      revelar := not revelar;
    if fw_was_key_pressed(FW_KEY_EQUALS) or fw_was_key_pressed(FW_KEY_KP_PLUS) then
      CambiarEscala(0.25);
    if fw_was_key_pressed(FW_KEY_MINUS) or fw_was_key_pressed(FW_KEY_KP_MINUS) then
      CambiarEscala(-0.25);

    { logica }
    MoverHeroe(dt);
    VestirCapas;
    x := fw_iso_to_world_x(heroeCol, heroeFila, 0);
    y := fw_iso_to_world_y(heroeCol, heroeFila, 0);
    fw_camera_set(x, y - 40, 1, 0);

    { dibujo }
    DibujarSala;

    { interfaz }
    DibujarInterfaz;
  end;

  fw_shutdown();
end.
