{ Ejemplo 42 - Turnos y puntos de movimiento

  Dos jugadores en la misma computadora se turnan sobre un mapa de
  hexagonos. Cada pieza tiene puntos por turno: la pradera cuesta 1, el
  bosque 2 y la montana 3; el agua no se cruza. Se ve hasta donde llega
  la pieza elegida y el camino hasta el mouse (en gris lo que queda para
  el turno siguiente).

    Click           mover la pieza elegida (o elegir otra propia)
    Espacio         esperar (pasa a la siguiente pieza)
    F               fortificar / despertar (no pide ordenes)
    Enter           terminar el turno
    Esc             salir

  El motor lleva de quien es el turno, la ronda, los puntos de cada pieza
  y cual espera ordenes (fw_turns); fw_path_steps_within dice hasta que
  paso del camino alcanzan los puntos.

  Novedades: fw_turns_create, fw_turns_add_player, fw_turns_player_name,
  fw_turns_current, fw_turns_round, fw_turns_end_turn, fw_turns_started,
  fw_turns_add_unit, fw_turns_unit_owner, fw_turns_moves, fw_turns_spend,
  fw_turns_next_unit, fw_turns_ready_count, fw_turns_wait,
  fw_turns_set_sleeping, fw_turns_sleeping, fw_path_step_cost,
  fw_path_steps_within. }
program TurnosYPuntos;

uses SysUtils, fw;

const
  COLUMNAS        = 25;
  FILAS           = 13;
  SEMILLA         = 7;
  ESCALA_TERRENO  = 0.18;
  TERRENO         = '~~....bb^';       { agua, pradera, bosque, montana }
  PISABLE         = '.b^';
  MAX_PIEZAS      = 12;
  MAX_CAMINO      = 64;
  SEGUNDOS_PASO   = 0.15;              { lo que tarda en cruzar una casilla }
  SEGUNDOS_CARTEL = 1.5;

  COLOR_JUGADOR: array[0..1] of FwColor = ($D04A3CFF, $3C78D0FF);

type
  TPieza = record
    numero: LongInt;                   { el de fw_turns }
    col, fila: LongInt;
    nombre: String;
  end;

var
  mapa: FwGrid;
  turnos: FwTurns;
  piezas: array[0..MAX_PIEZAS - 1] of TPieza;
  numPiezas: LongInt = 0;
  elegida: LongInt = 0;                { numero de la pieza elegida, 0 = ninguna }
  caminoCol: array[0..MAX_CAMINO - 1] of LongInt;   { el camino que esta recorriendo }
  caminoFila: array[0..MAX_CAMINO - 1] of LongInt;
  caminoCosto: array[0..MAX_CAMINO - 1] of Single;
  caminoLargo: LongInt = 0;
  caminoPaso: LongInt = 0;
  relojPaso: Single = 0;
  relojCartel: Single = 0;
  dt: Single;

procedure PrepararMapa;
begin
  mapa := fw_grid_create(COLUMNAS, FILAS, Ord('.'));
  fw_grid_set_shape(mapa, FW_GRID_HEX);
  fw_grid_set_cell_size(mapa, 36, 42);
  fw_grid_set_origin(mapa, 20, 20);
  fw_grid_generate(mapa, SEMILLA, ESCALA_TERRENO, TERRENO);
  fw_grid_fill_area(mapa, 1, 4, 3, 5, Ord('.'));            { las bases, en pradera }
  fw_grid_fill_area(mapa, COLUMNAS - 4, 4, 3, 5, Ord('.'));
  fw_grid_set_cost(mapa, 'b', 2);
  fw_grid_set_cost(mapa, '^', 3);
  fw_grid_set_color(mapa, '~', fw_rgb(40, 80, 150));
  fw_grid_set_color(mapa, '.', fw_rgb(110, 160, 80));
  fw_grid_set_color(mapa, 'b', fw_rgb(50, 110, 60));
  fw_grid_set_color(mapa, '^', fw_rgb(130, 120, 110));
end;

procedure AgregarPieza(jugador: LongInt; const nombre: String; puntos: Single; col, fila: LongInt);
begin
  piezas[numPiezas].numero := fw_turns_add_unit(turnos, jugador, puntos);
  piezas[numPiezas].nombre := nombre;
  piezas[numPiezas].col := col;
  piezas[numPiezas].fila := fila;
  numPiezas := numPiezas + 1;
end;

procedure PrepararTurnos;
var
  rojo, azul, i: LongInt;
begin
  turnos := fw_turns_create();
  rojo := fw_turns_add_player(turnos, 'Rojo');
  azul := fw_turns_add_player(turnos, 'Azul');
  for i := 0 to 2 do
  begin
    AgregarPieza(rojo, 'guerrero', 2, 2, 4 + i * 2);
    AgregarPieza(azul, 'guerrero', 2, COLUMNAS - 3, 4 + i * 2);
  end;
  AgregarPieza(rojo, 'jinete', 4, 1, 6);
  AgregarPieza(azul, 'jinete', 4, COLUMNAS - 2, 6);
end;

{ Indice en piezas, -1 si no esta }
function BuscarPieza(numero: LongInt): LongInt;
var
  i: LongInt;
begin
  for i := 0 to numPiezas - 1 do
    if piezas[i].numero = numero then
      Exit(i);
  Result := -1;
end;

function PiezaEn(col, fila: LongInt): LongInt;
var
  i: LongInt;
begin
  for i := 0 to numPiezas - 1 do
    if (piezas[i].col = col) and (piezas[i].fila = fila) then
      Exit(i);
  Result := -1;
end;

function Moviendo: Boolean;
begin
  Result := caminoPaso < caminoLargo;
end;

{ Copia el camino hasta donde alcanzan los puntos de la pieza }
procedure OrdenarMover(col, fila: LongInt);
var
  p, pasos, alcanza, i: LongInt;
  gastado: Single;
begin
  p := BuscarPieza(elegida);
  pasos := fw_grid_find_path(mapa, piezas[p].col, piezas[p].fila, col, fila, PISABLE, False);
  alcanza := fw_path_steps_within(fw_turns_moves(turnos, elegida));
  if (pasos = 0) or (alcanza = 0) then
    Exit;
  caminoLargo := 0;
  caminoPaso := 0;
  gastado := 0;
  i := 0;
  while (i < alcanza) and (i < MAX_CAMINO) do
  begin
    caminoCol[i] := fw_path_col(i);
    caminoFila[i] := fw_path_row(i);
    caminoCosto[i] := fw_path_step_cost(i) - gastado;
    gastado := fw_path_step_cost(i);
    caminoLargo := caminoLargo + 1;
    i := i + 1;
  end;
  relojPaso := 0;
end;

{ Un paso por vez; se frena si la casilla siguiente esta ocupada }
procedure Avanzar(dt: Single);
var
  p, col, fila: LongInt;
  ocupada: Boolean;
begin
  relojPaso := relojPaso + dt;
  if relojPaso < SEGUNDOS_PASO then
    Exit;
  relojPaso := 0;
  p := BuscarPieza(elegida);
  col := caminoCol[caminoPaso];
  fila := caminoFila[caminoPaso];
  ocupada := PiezaEn(col, fila) >= 0;
  if ocupada or not fw_turns_spend(turnos, elegida, caminoCosto[caminoPaso]) then
  begin
    caminoLargo := 0;
    Exit;
  end;
  piezas[p].col := col;
  piezas[p].fila := fila;
  caminoPaso := caminoPaso + 1;
end;

procedure Click;
var
  col, fila, otra: LongInt;
  propia: Boolean;
begin
  col := fw_grid_mouse_col(mapa);
  fila := fw_grid_mouse_row(mapa);
  otra := PiezaEn(col, fila);
  propia := (otra >= 0) and
            (fw_turns_unit_owner(turnos, piezas[otra].numero) = fw_turns_current(turnos));
  if propia then
  begin
    elegida := piezas[otra].numero;
    fw_turns_set_sleeping(turnos, elegida, False);
    Exit;
  end;
  if (elegida <> 0) and (otra < 0) then
    OrdenarMover(col, fila);
end;

procedure Esperar;
begin
  if elegida = 0 then
    Exit;
  fw_turns_wait(turnos, elegida);
  elegida := fw_turns_next_unit(turnos);
end;

procedure Fortificar;
begin
  if elegida = 0 then
    Exit;
  fw_turns_set_sleeping(turnos, elegida, not fw_turns_sleeping(turnos, elegida));
  elegida := fw_turns_next_unit(turnos);
end;

{ Cuando la elegida ya no puede hacer nada, pasa a la que sigue }
procedure ElegirSiguiente;
var
  propia: Boolean;
begin
  if Moviendo then
    Exit;
  propia := (elegida <> 0) and (fw_turns_unit_owner(turnos, elegida) = fw_turns_current(turnos));
  if not propia or (fw_turns_moves(turnos, elegida) <= 0) then
    elegida := fw_turns_next_unit(turnos);
end;

procedure DibujarAlcance;
var
  p, cuantas, pasos, alcanza, i: LongInt;
  puntos: Single;
  color, alcance: FwColor;
begin
  if (elegida = 0) or Moviendo then
    Exit;
  p := BuscarPieza(elegida);
  puntos := fw_turns_moves(turnos, elegida);
  cuantas := fw_grid_reach(mapa, piezas[p].col, piezas[p].fila, puntos, PISABLE, False);
  alcance := fw_rgba(255, 255, 255, 50);
  for i := 0 to cuantas - 1 do
    fw_grid_draw_cell(mapa, fw_reach_col(i), fw_reach_row(i), alcance, True);

  { el camino hasta el mouse: blanco lo de este turno, gris el resto }
  pasos := fw_grid_find_path(mapa, piezas[p].col, piezas[p].fila, fw_grid_mouse_col(mapa),
                             fw_grid_mouse_row(mapa), PISABLE, False);
  alcanza := fw_path_steps_within(puntos);
  for i := 0 to pasos - 1 do
  begin
    color := fw_rgb(120, 120, 120);
    if i < alcanza then
      color := FW_WHITE;
    fw_fill_circle(fw_grid_cell_x(mapa, fw_path_col(i), fw_path_row(i)),
                   fw_grid_cell_y(mapa, fw_path_col(i), fw_path_row(i)), 3, color);
  end;
end;

procedure DibujarPiezas;
var
  i: LongInt;
  x, y, radio: Single;
  color: FwColor;
begin
  for i := 0 to numPiezas - 1 do
  begin
    x := fw_grid_cell_x(mapa, piezas[i].col, piezas[i].fila);
    y := fw_grid_cell_y(mapa, piezas[i].col, piezas[i].fila);
    color := COLOR_JUGADOR[fw_turns_unit_owner(turnos, piezas[i].numero)];
    radio := 10;
    if piezas[i].nombre[1] = 'j' then
      radio := 13;
    fw_fill_circle(x, y, radio, color);
    if fw_turns_sleeping(turnos, piezas[i].numero) then
      fw_draw_debug_text('F', x - 3, y - 4, FW_WHITE);
    if piezas[i].numero = elegida then
      fw_draw_circle(x, y, radio + 4, fw_rgb(255, 240, 120));
  end;
end;

procedure DibujarInterfaz;
var
  jugador: LongInt;
  texto: String;
begin
  jugador := fw_turns_current(turnos);
  fw_fill_rect(0, 480, 960, 60, fw_rgb(30, 30, 36));
  texto := Format('Ronda %d - juega %s - piezas que esperan ordenes: %d',
                  [fw_turns_round(turnos), String(fw_turns_player_name(turnos, jugador)),
                   fw_turns_ready_count(turnos)]);
  fw_draw_debug_text(texto, 8, 488, COLOR_JUGADOR[jugador]);
  if elegida <> 0 then
  begin
    texto := Format('%s: %.0f de %.0f puntos', [piezas[BuscarPieza(elegida)].nombre,
                    fw_turns_moves(turnos, elegida), fw_turns_max_moves(turnos, elegida)]);
    fw_draw_debug_text(texto, 8, 504, FW_WHITE);
  end
  else
    fw_draw_debug_text('Nadie espera ordenes: Enter termina el turno', 8, 504, FW_WHITE);
  fw_draw_debug_text('Click mover   Espacio esperar   F fortificar   Enter terminar turno',
                     8, 520, fw_rgb(170, 170, 170));
  if relojCartel > 0 then
  begin
    texto := 'Turno de ' + fw_turns_player_name(turnos, jugador);
    fw_fill_rect(330, 200, 300, 40, fw_rgba(0, 0, 0, 180));
    fw_draw_debug_text(texto, 420, 216, COLOR_JUGADOR[jugador]);
  end;
end;

begin
  if not fw_init('42 - Turnos y puntos de movimiento', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(960, 540, FW_SCALE_LETTERBOX);
  PrepararMapa;
  PrepararTurnos;

  while fw_frame() do
  begin
    dt := fw_delta();

    { entrada }
    if not Moviendo then
    begin
      if fw_was_mouse_pressed(FW_MOUSE_LEFT) then Click;
      if fw_was_key_pressed(FW_KEY_SPACE) then Esperar;
      if fw_was_key_pressed(FW_KEY_F) then Fortificar;
      if fw_was_key_pressed(FW_KEY_ENTER) then fw_turns_end_turn(turnos);
    end;
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();

    { logica }
    if fw_turns_started(turnos) then
    begin
      relojCartel := SEGUNDOS_CARTEL;
      elegida := 0;
    end;
    relojCartel := relojCartel - dt;
    if Moviendo then
      Avanzar(dt);
    ElegirSiguiente;

    { dibujo }
    fw_grid_draw(mapa);
    DibujarAlcance;
    DibujarPiezas;

    { interfaz }
    DibujarInterfaz;
  end;

  fw_shutdown();
end.
