{ Ejemplo 97 - Mapa encima, como en Diablo

  Un calabozo a oscuras: se ve solo lo que esta cerca. Con Tab se abre el
  mapa encima del juego, traslucido y centrado en el heroe: muestra los
  bordes de las paredes ya vistas como rayitas, y el agua y el barro con su
  color. Lo que nunca se vio no esta en el mapa: se va descubriendo al
  caminar.

    Flechas   caminar
    Tab       abrir o cerrar el mapa
    + / -     acercar o alejar el mapa
    Esc       salir

  Novedades: fw_minimap_draw_overlay (el mapa encima, solo lo explorado). }
program MapaEncima;

uses SysUtils, fw;

const
  ANCHO = 320;
  ALTO = 180;
  ZOOM = 4;
  CASILLA = 16;          { pixeles }
  COLUMNAS = 40;
  FILAS = 24;
  VISTA = 4;             { casillas que ve el heroe }
  PASO = 6;              { cuadros entre paso y paso con la tecla apretada }
  CAMINABLE = '.~,';

  PLANO: array[0..FILAS - 1] of AnsiString = (
    '########################################',
    '#......#.............#.........,,,,....#',
    '#......#.....~~~.....#.........,,,,....#',
    '#......#....~~~~~....#.................#',
    '#...........~~~~~..........#####.......#',
    '#......#.....~~~.....#.....#...#.......#',
    '#......#.............#.....#...#.......#',
    '####.#####.......#####.....#...####.####',
    '#......#.........#...............#.....#',
    '#......#.........#...............#.....#',
    '#..........,,,...#.......~~~.....#.....#',
    '#......#..,,,,,..#......~~~~~....#.....#',
    '#......#...,,,...#.......~~~...........#',
    '####.###.........#########.......#.....#',
    '#..........#.............#.......#######',
    '#..........#.............#.............#',
    '#..~~~.....#......,,.....#.............#',
    '#.~~~~~....#.....,,,,....#....~~~......#',
    '#..~~~.....#......,,..........~~~......#',
    '#..........#.............#.............#',
    '#..........#######.#######.............#',
    '#......................................#',
    '#......................................#',
    '########################################'
  );

var
  mapa: FwGrid;
  niebla: FwFog;
  heroe_col: LongInt = 2;
  heroe_fila: LongInt = 2;
  espera: LongInt = 0;            { cuadros hasta el proximo paso }
  mapa_abierto: LongInt = 0;
  escala_mapa: LongInt = 2;       { en cuartos: 2 es 0.5 }

procedure Preparar;
var
  fila, col: LongInt;
begin
  mapa := fw_grid_create(COLUMNAS, FILAS, Ord('#'));
  fw_grid_set_cell_size(mapa, CASILLA, CASILLA);
  for fila := 0 to FILAS - 1 do
    for col := 0 to COLUMNAS - 1 do
      fw_grid_set(mapa, col, fila, Ord(PLANO[fila][col + 1]));
  fw_grid_set_color(mapa, '~', fw_rgba(60, 110, 200, 110));   { lo que se pinta en el mapa }
  fw_grid_set_color(mapa, ',', fw_rgba(130, 95, 55, 110));
  niebla := fw_fog_create(mapa);
  fw_fog_set_blockers(niebla, '#');
end;

{ Un paso por tecla; si se mantiene, sigue cada PASO cuadros }
procedure Caminar;
var
  hacia_col, hacia_fila: LongInt;
begin
  hacia_col := 0;
  hacia_fila := 0;
  if fw_is_key_down(FW_KEY_LEFT) then  hacia_col := -1;
  if fw_is_key_down(FW_KEY_RIGHT) then hacia_col := 1;
  if fw_is_key_down(FW_KEY_UP) then    hacia_fila := -1;
  if fw_is_key_down(FW_KEY_DOWN) then  hacia_fila := 1;
  if espera > 0 then
    espera := espera - 1;
  if ((hacia_col = 0) and (hacia_fila = 0)) or (espera > 0) then
    Exit;
  if fw_grid_is(mapa, heroe_col + hacia_col, heroe_fila + hacia_fila, CAMINABLE) then
  begin
    heroe_col := heroe_col + hacia_col;
    heroe_fila := heroe_fila + hacia_fila;
  end;
  espera := PASO;
end;

procedure Teclas;
begin
  if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
  if fw_was_key_pressed(FW_KEY_TAB) then    mapa_abierto := 1 - mapa_abierto;
  if fw_was_key_pressed(FW_KEY_EQUALS) and (escala_mapa < 4) then escala_mapa := escala_mapa + 1;
  if fw_was_key_pressed(FW_KEY_MINUS) and (escala_mapa > 1) then  escala_mapa := escala_mapa - 1;
  Caminar;
end;

function ColorDe(letra: LongInt): FwColor;
begin
  if letra = Ord('#') then Exit(fw_rgb(70, 64, 72));
  if letra = Ord('~') then Exit(fw_rgb(30, 60, 110));
  if letra = Ord(',') then Exit(fw_rgb(70, 52, 34));
  Result := fw_rgb(44, 40, 46);
end;

procedure DibujarMundo;
var
  fila, col: LongInt;
begin
  for fila := 0 to FILAS - 1 do
    for col := 0 to COLUMNAS - 1 do
      fw_fill_rect(col * CASILLA, fila * CASILLA, CASILLA, CASILLA,
                   ColorDe(fw_grid_get(mapa, col, fila)));
  fw_fill_circle(heroe_col * CASILLA + 8, heroe_fila * CASILLA + 8, 5, fw_rgb(230, 200, 120));
  fw_fog_draw(niebla);                    { tapa lo oculto y oscurece lo ya visto }
end;

{ El mapa encima: centrado en el heroe, que es el punto del medio }
procedure DibujarMapa;
var
  escala, x, y: Single;
begin
  escala := escala_mapa / 4.0;
  x := heroe_col * CASILLA + 8.0;
  y := heroe_fila * CASILLA + 8.0;
  fw_minimap_draw_overlay(mapa, niebla, x, y, escala, '#', fw_rgba(220, 200, 150, 190));
  fw_fill_rect(ANCHO div 2 - 1, ALTO div 2 - 1, 3, 3, fw_rgb(255, 80, 60));
end;

procedure DibujarInterfaz;
var
  vistas, por_ciento: LongInt;
  texto: AnsiString;
begin
  vistas := fw_fog_count(niebla, FW_FOG_SEEN) + fw_fog_count(niebla, FW_FOG_VISIBLE);
  por_ciento := vistas * 100 div (COLUMNAS * FILAS);
  texto := Format('explorado %d%%   Tab: mapa', [por_ciento]);
  fw_draw_debug_text(PChar(texto), 4, 4, fw_rgb(220, 220, 230));
end;

begin
  if not fw_init('97 - Mapa encima', ANCHO * ZOOM, ALTO * ZOOM, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
  Preparar;

  while fw_frame() do
  begin
    { entrada }
    Teclas;

    { logica }
    fw_fog_begin(niebla);
    fw_fog_reveal(niebla, heroe_col, heroe_fila, VISTA);

    { dibujo }
    fw_clear(FW_BLACK);
    fw_camera_set(heroe_col * CASILLA + 8.0, heroe_fila * CASILLA + 8.0, 1, 0);
    DibujarMundo;
    fw_camera_reset();
    if mapa_abierto = 1 then
      DibujarMapa;

    { interfaz }
    DibujarInterfaz;
  end;

  fw_fog_free(niebla);
  fw_grid_free(mapa);
  fw_shutdown();
end.
