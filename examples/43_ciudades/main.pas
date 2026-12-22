{ Ejemplo 43 - Ciudades y territorio

  Fundas ciudades en un mapa de hexagonos. Cada una reclama las casillas de
  alrededor y trabaja tantas como habitantes tiene: la pradera da comida,
  el bosque produccion, la montana oro. Con comida crece; con los turnos
  su frontera se agranda y empuja contra la del vecino azul.

    Click en tierra libre      fundar una ciudad
    Click en una ciudad propia elegirla
    Click en su territorio     trabajar / dejar una casilla
    Enter                      pasar el turno
    Esc                        salir

  El motor lleva de quien es cada casilla (la ciudad mas cercana que la
  alcanza), las fronteras, lo que rinde cada casilla y cuales se trabajan
  (fw_territory). El juego decide como crece cada ciudad.

  Novedades: fw_territory_create, fw_territory_add_source,
  fw_territory_set_source_radius, fw_territory_source_col,
  fw_territory_source_row, fw_territory_source_at, fw_territory_owner,
  fw_territory_claimed_by, fw_territory_count, fw_territory_set_yield,
  fw_territory_set_worked, fw_territory_worked, fw_territory_worked_count,
  fw_territory_work_best, fw_territory_source_yield,
  fw_territory_set_color, fw_territory_draw, fw_territory_draw_worked. }
program CiudadesYTerritorio;

uses SysUtils, fw;

const
  COLUMNAS             = 25;
  FILAS                = 13;
  SEMILLA              = 7;
  ESCALA_TERRENO       = 0.18;
  TERRENO              = '~~....bb^';   { agua, pradera, bosque, montana }
  MAX_CIUDADES         = 16;
  DISTANCIA_MINIMA     = 3;             { casillas entre ciudades }
  COMIDA_POR_HABITANTE = 2;
  PESOS                = 'comida:3,produccion:2,oro:1';   { que prefiere trabajar }

  ROJO = 0;
  AZUL = 1;
  COLOR_JUGADOR: array[0..1] of FwColor = ($D04A3CFF, $3C78D0FF);

type
  TCiudad = record
    territorio: LongInt;               { numero de la ciudad en fw_territory }
    habitantes: LongInt;
    comida: Single;                    { guardada para crecer }
    cultura: Single;                   { agranda la frontera }
  end;

var
  mapa: FwGrid;
  tierra: FwTerritory;
  ciudades: array[0..MAX_CIUDADES - 1] of TCiudad;
  numCiudades: LongInt = 0;
  elegida: LongInt = -1;               { indice en ciudades, -1 = ninguna }
  turno: LongInt = 1;
  oro: Single = 0;                     { del jugador rojo }

procedure PrepararMapa;
begin
  mapa := fw_grid_create(COLUMNAS, FILAS, Ord('.'));
  fw_grid_set_shape(mapa, FW_GRID_HEX);
  fw_grid_set_cell_size(mapa, 36, 42);
  fw_grid_set_origin(mapa, 20, 20);
  fw_grid_generate(mapa, SEMILLA, ESCALA_TERRENO, TERRENO);
  fw_grid_set_color(mapa, '~', fw_rgb(40, 80, 150));
  fw_grid_set_color(mapa, '.', fw_rgb(110, 160, 80));
  fw_grid_set_color(mapa, 'b', fw_rgb(50, 110, 60));
  fw_grid_set_color(mapa, '^', fw_rgb(130, 120, 110));

  tierra := fw_territory_create(mapa);
  fw_territory_set_yield(tierra, '.', 'comida:2');
  fw_territory_set_yield(tierra, 'b', 'comida:1,produccion:2');
  fw_territory_set_yield(tierra, '^', 'produccion:1,oro:2');
  fw_territory_set_yield(tierra, '~', 'comida:1,oro:1');
  fw_territory_set_color(tierra, ROJO, fw_rgba(208, 74, 60, 70));
  fw_territory_set_color(tierra, AZUL, fw_rgba(60, 120, 208, 70));
end;

procedure Fundar(jugador, col, fila: LongInt);
begin
  with ciudades[numCiudades] do
  begin
    territorio := fw_territory_add_source(tierra, jugador, col, fila, 1);
    habitantes := 1;
    comida := 0;
    cultura := 0;
    fw_territory_work_best(tierra, territorio, 1, PESOS);
  end;
  numCiudades := numCiudades + 1;
end;

{ Tierra firme, sin dueno ajeno y lejos de otras ciudades }
function SePuedeFundar(col, fila: LongInt): Boolean;
var
  i, duenio, otraCol, otraFila: LongInt;
begin
  Result := False;
  if (numCiudades = MAX_CIUDADES) or not fw_grid_inside(mapa, col, fila) then
    Exit;
  if fw_grid_is(mapa, col, fila, '~') then
    Exit;
  duenio := fw_territory_owner(tierra, col, fila);
  if (duenio <> -1) and (duenio <> ROJO) then
    Exit;
  for i := 0 to numCiudades - 1 do
  begin
    otraCol := fw_territory_source_col(tierra, ciudades[i].territorio);
    otraFila := fw_territory_source_row(tierra, ciudades[i].territorio);
    if fw_grid_distance(mapa, col, fila, otraCol, otraFila) < DISTANCIA_MINIMA then
      Exit;
  end;
  Result := True;
end;

function CiudadDe(territorio: LongInt): LongInt;
var
  i: LongInt;
begin
  for i := 0 to numCiudades - 1 do
    if ciudades[i].territorio = territorio then
      Exit(i);
  Result := -1;
end;

procedure Click;
var
  col, fila, enLaCasilla, deQuien, territorio: LongInt;
  trabajada, hayLugar: Boolean;
begin
  col := fw_grid_mouse_col(mapa);
  fila := fw_grid_mouse_row(mapa);
  enLaCasilla := CiudadDe(fw_territory_source_at(tierra, col, fila));
  if enLaCasilla >= 0 then
  begin
    if fw_territory_owner(tierra, col, fila) = ROJO then
      elegida := enLaCasilla;
    Exit;
  end;
  { una casilla de la ciudad elegida: trabajarla o dejarla }
  deQuien := fw_territory_claimed_by(tierra, col, fila);
  if (elegida >= 0) and (deQuien = ciudades[elegida].territorio) then
  begin
    territorio := ciudades[elegida].territorio;
    trabajada := fw_territory_worked(tierra, col, fila);
    hayLugar := fw_territory_worked_count(tierra, territorio) < ciudades[elegida].habitantes;
    if trabajada or hayLugar then
      fw_territory_set_worked(tierra, territorio, col, fila, not trabajada);
    Exit;
  end;
  if SePuedeFundar(col, fila) then
  begin
    Fundar(ROJO, col, fila);
    elegida := numCiudades - 1;
  end;
end;

{ Comer, crecer y agrandar la frontera }
procedure Crecer(var ciudad: TCiudad);
var
  comida, paraCrecer, radio: Single;
begin
  comida := fw_territory_source_yield(tierra, ciudad.territorio, 'comida');
  ciudad.comida := ciudad.comida + comida - ciudad.habitantes * COMIDA_POR_HABITANTE;
  if ciudad.comida < 0 then
    ciudad.comida := 0;
  paraCrecer := 6 + ciudad.habitantes * 4;
  if ciudad.comida >= paraCrecer then
  begin
    ciudad.comida := 0;
    ciudad.habitantes := ciudad.habitantes + 1;
    fw_territory_work_best(tierra, ciudad.territorio, ciudad.habitantes, PESOS);
  end;
  ciudad.cultura := ciudad.cultura + 1 +
                    fw_territory_source_yield(tierra, ciudad.territorio, 'produccion') / 2;
  radio := 1 + ciudad.cultura / 12;
  if radio > 3 then
    radio := 3;
  fw_territory_set_source_radius(tierra, ciudad.territorio, radio);
end;

procedure PasarTurno;
var
  i: LongInt;
begin
  for i := 0 to numCiudades - 1 do
  begin
    Crecer(ciudades[i]);
    if fw_territory_source_owner(tierra, ciudades[i].territorio) = ROJO then
      oro := oro + fw_territory_source_yield(tierra, ciudades[i].territorio, 'oro');
  end;
  turno := turno + 1;
end;

procedure DibujarCiudades;
var
  i, col, fila: LongInt;
  x, y: Single;
  color: FwColor;
begin
  for i := 0 to numCiudades - 1 do
  begin
    col := fw_territory_source_col(tierra, ciudades[i].territorio);
    fila := fw_territory_source_row(tierra, ciudades[i].territorio);
    x := fw_grid_cell_x(mapa, col, fila);
    y := fw_grid_cell_y(mapa, col, fila);
    color := COLOR_JUGADOR[fw_territory_source_owner(tierra, ciudades[i].territorio)];
    fw_fill_rect(x - 11, y - 9, 22, 18, color);
    fw_draw_debug_text(IntToStr(ciudades[i].habitantes), x - 3, y - 4, FW_WHITE);
    if i = elegida then
      fw_draw_rect(x - 14, y - 12, 28, 24, fw_rgb(255, 240, 120));
  end;
end;

procedure DibujarInterfaz;
var
  texto: String;
  territorio: LongInt;
begin
  fw_fill_rect(0, 480, 960, 60, fw_rgb(30, 30, 36));
  texto := Format('Turno %d   Oro: %.0f   Casillas: rojo %d, azul %d',
                  [turno, oro, fw_territory_count(tierra, ROJO), fw_territory_count(tierra, AZUL)]);
  fw_draw_debug_text(texto, 8, 488, fw_rgb(255, 230, 120));
  if elegida >= 0 then
  begin
    territorio := ciudades[elegida].territorio;
    texto := Format('Ciudad: %d habitantes, trabaja %d - comida %.0f, produccion %.0f, oro %.0f',
                    [ciudades[elegida].habitantes, fw_territory_worked_count(tierra, territorio),
                     fw_territory_source_yield(tierra, territorio, 'comida'),
                     fw_territory_source_yield(tierra, territorio, 'produccion'),
                     fw_territory_source_yield(tierra, territorio, 'oro')]);
    fw_draw_debug_text(texto, 8, 504, FW_WHITE);
  end;
  fw_draw_debug_text('Click fundar / elegir / trabajar casilla   Enter pasar turno',
                     8, 520, fw_rgb(170, 170, 170));
end;

begin
  if not fw_init('43 - Ciudades y territorio', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(960, 540, FW_SCALE_LETTERBOX);
  PrepararMapa;
  Fundar(AZUL, 19, 4);                 { el vecino }
  Fundar(AZUL, 20, 9);
  Fundar(ROJO, 5, 4);
  elegida := 2;

  while fw_frame() do
  begin
    { entrada }
    if fw_was_mouse_pressed(FW_MOUSE_LEFT) then Click;
    if fw_was_key_pressed(FW_KEY_ENTER) then PasarTurno;
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();

    { dibujo }
    fw_grid_draw(mapa);
    fw_territory_draw(tierra);
    if elegida >= 0 then
      fw_territory_draw_worked(tierra, ciudades[elegida].territorio, FW_WHITE);
    DibujarCiudades;

    { interfaz }
    DibujarInterfaz;
  end;

  fw_shutdown();
end.
