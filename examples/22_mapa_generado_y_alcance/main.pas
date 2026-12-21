{ Ejemplo 22 - Mapa generado, costos de terreno, alcance y minimapa (por turnos)

  Un explorador recorre por turnos un mapa hexagonal que se GENERA con una
  semilla (fw_grid_generate): agua, pradera, bosque, colinas y montanas.

    Click      ir hasta ahi (si le alcanzan los puntos)
    Espacio    nueva ronda
    N          otro mapa
    C          mapa de cuevas
    Flechas    mover la camara
    Minimapa   click o arrastrar para mirar ese lugar
    F1         depuracion

  El explorador tiene 4 puntos por ronda. Pradera cuesta 1, bosque y colina
  2; agua y montana no se pisan. Se pintan los hexagonos a los que llega
  (fw_grid_reach) y el camino mas barato hasta el mouse, con su costo.
  Desde una colina ve mas lejos.

  Novedades: fw_grid_generate, fw_grid_cave, fw_grid_set_cost, fw_grid_reach,
  fw_reach_*, fw_path_cost, fw_grid_set_color, fw_grid_draw, fw_minimap_*. }
program MapaGeneradoYAlcance;

uses SysUtils, fw;

const
  ANCHO          = 480;              { pantalla logica, en pixeles }
  ALTO           = 270;
  COLUMNAS       = 60;
  FILAS          = 40;
  TERRENO        = '~~~~....TThh^';  { de lo mas bajo a lo mas alto }
  ESCALA_TERRENO = 0.09;             { mas chico = manchas mas grandes }
  PISABLE        = '.Th';            { pradera, bosque y colina }
  PUNTOS_RONDA   = 4;
  MAX_PASOS      = 64;
  PAUSA_PASO     = 0.15;             { segundos entre paso y paso }
  VISTA_LLANO    = 3;                { casillas que ve alrededor }
  VISTA_COLINA   = 5;
  VEL_CAMARA     = 300;              { pixeles por segundo }

var
  mapa: FwGrid;
  niebla: FwFog;
  semilla: LongWord = 7;             { la del mapa actual }
  ronda: LongInt = 1;
  col, fila: LongInt;                { donde esta el explorador }
  puntos: Single;                    { los que le quedan en esta ronda }
  caminoCol, caminoFila: array[0..MAX_PASOS - 1] of LongInt;
  pasos: LongInt = 0;                { largo del camino que sigue }
  pasoActual: LongInt = 0;           { por cual paso va }
  espera: Single = 0;                { falta para dar el proximo paso }
  camX, camY: Single;
  dt, costo: Single;
  quieto, mouseEnAlcance: Boolean;
  alcance, colMouse, filaMouse: LongInt;

procedure CrearMapa;
begin
  mapa := fw_grid_create(COLUMNAS, FILAS, Ord('.'));
  fw_grid_set_shape(mapa, FW_GRID_HEX);
  fw_grid_set_cell_size(mapa, 28, 32);
  fw_grid_set_cost(mapa, 'Th', 2);                { bosque y colina cuestan 2 }
  fw_grid_set_color(mapa, '~', fw_rgb(50, 90, 170));
  fw_grid_set_color(mapa, '.', fw_rgb(110, 160, 80));
  fw_grid_set_color(mapa, 'T', fw_rgb(60, 120, 60));
  fw_grid_set_color(mapa, 'h', fw_rgb(150, 150, 90));
  fw_grid_set_color(mapa, '^', fw_rgb(120, 110, 100));
  niebla := fw_fog_create(mapa);
  fw_fog_set_blockers(niebla, 'T^');              { bosque y montana tapan la vista }
end;

{ Pone al explorador en la pradera mas cercana al centro y empieza de cero. }
procedure EmpezarMapa;
var
  menorDistancia, distancia, c, f: LongInt;
begin
  menorDistancia := 1 shl 30;
  for f := 0 to FILAS - 1 do
    for c := 0 to COLUMNAS - 1 do
    begin
      distancia := fw_grid_distance(mapa, c, f, COLUMNAS div 2, FILAS div 2);
      if fw_grid_is(mapa, c, f, '.') and (distancia < menorDistancia) then
      begin
        menorDistancia := distancia;
        col := c;
        fila := f;
      end;
    end;
  pasos := 0;
  pasoActual := 0;
  puntos := PUNTOS_RONDA;
  ronda := 1;
  fw_fog_reset(niebla);
  camX := fw_grid_cell_x(mapa, col, fila);
  camY := fw_grid_cell_y(mapa, col, fila);
end;

procedure MapaNuevo;
begin
  Inc(semilla);
  fw_grid_generate(mapa, semilla, ESCALA_TERRENO, TERRENO);
  EmpezarMapa;
end;

procedure MapaDeCuevas;
begin
  Inc(semilla);
  fw_grid_cave(mapa, semilla, 0.45, '^', '.', 5);   { 45% de montana al empezar, 5 pasadas }
  EmpezarMapa;
end;

procedure NuevaRonda;
begin
  puntos := PUNTOS_RONDA;
  Inc(ronda);
end;

procedure MoverCamara(dt: Single);
var
  velocidad: Single;
begin
  velocidad := VEL_CAMARA * dt;
  if fw_is_key_down(FW_KEY_LEFT)  then camX := camX - velocidad;
  if fw_is_key_down(FW_KEY_RIGHT) then camX := camX + velocidad;
  if fw_is_key_down(FW_KEY_UP)    then camY := camY - velocidad;
  if fw_is_key_down(FW_KEY_DOWN)  then camY := camY + velocidad;
  if fw_minimap_is_hovered() and fw_is_mouse_down(FW_MOUSE_LEFT) then
  begin
    camX := fw_minimap_mouse_x();
    camY := fw_minimap_mouse_y();
  end;
  { que no se vea afuera del mapa }
  camX := fw_clamp(camX, ANCHO div 2, fw_grid_world_width(mapa) - ANCHO div 2);
  camY := fw_clamp(camY, ALTO div 2, fw_grid_world_height(mapa) - ALTO div 2);
  fw_camera_set(camX, camY, 1, 0);
end;

procedure IrA(colDestino, filaDestino: LongInt);
var
  largo, i: LongInt;
begin
  largo := fw_grid_find_path(mapa, col, fila, colDestino, filaDestino, PISABLE, False);
  if largo > MAX_PASOS then
    largo := MAX_PASOS;
  for i := 0 to largo - 1 do
  begin
    caminoCol[i] := fw_path_col(i);
    caminoFila[i] := fw_path_row(i);
  end;
  pasos := largo;
  pasoActual := 0;
end;

{ Un paso cada PAUSA_PASO segundos; cada paso gasta el costo de la casilla. }
procedure Caminar(dt: Single);
begin
  espera := espera - dt;
  if (pasoActual >= pasos) or (espera > 0) then
    Exit;
  col := caminoCol[pasoActual];
  fila := caminoFila[pasoActual];
  Inc(pasoActual);
  puntos := puntos - fw_grid_cost(mapa, col, fila);
  espera := PAUSA_PASO;
end;

{ Desde una colina se ve mas lejos. }
procedure DescubrirAlrededor;
var
  vista: LongInt;
begin
  vista := VISTA_LLANO;
  if fw_grid_is(mapa, col, fila, 'h') then
    vista := VISTA_COLINA;
  fw_fog_begin(niebla);
  fw_fog_reveal(niebla, col, fila, vista);
end;

{ Montanas, arboles y colinas, solo en lo que se ve (y un poco mas, para no
  cortar los del borde). Fuera del mapa fw_grid_get da 0: no se dibuja nada. }
procedure DibujarDetalles;
var
  izquierda, arriba, x, y: Single;
  colDesde, filaDesde, colHasta, filaHasta, tipo, c, f: LongInt;
begin
  izquierda := camX - 260;
  arriba := camY - 150;
  colDesde := fw_grid_col_at(mapa, izquierda, arriba);
  filaDesde := fw_grid_row_at(mapa, izquierda, arriba);
  colHasta := fw_grid_col_at(mapa, izquierda + 520, arriba + 300);
  filaHasta := fw_grid_row_at(mapa, izquierda + 520, arriba + 300);

  for f := filaDesde to filaHasta do
    for c := colDesde to colHasta do
    begin
      tipo := fw_grid_get(mapa, c, f);
      x := fw_grid_cell_x(mapa, c, f);
      y := fw_grid_cell_y(mapa, c, f);
      if tipo = Ord('^') then
        fw_fill_triangle(x - 9, y + 7, x, y - 9, x + 9, y + 7, fw_rgb(170, 160, 150))
      else if tipo = Ord('T') then
        fw_fill_circle(x, y - 1, 6, fw_rgb(35, 85, 40))
      else if tipo = Ord('h') then
        fw_fill_circle(x, y + 6, 8, fw_rgb(170, 170, 105));
    end;
end;

procedure DibujarAlcance(alcance: LongInt);
var
  i, c, f: LongInt;
begin
  for i := 0 to alcance - 1 do
  begin
    c := fw_reach_col(i);
    f := fw_reach_row(i);
    fw_grid_draw_cell(mapa, c, f, fw_rgba(255, 255, 255, 45), True);
  end;
end;

{ Dibuja el camino mas barato hasta ahi y devuelve lo que cuesta. }
function DibujarCamino(colDestino, filaDestino: LongInt): Single;
var
  largo, i: LongInt;
begin
  largo := fw_grid_find_path(mapa, col, fila, colDestino, filaDestino, PISABLE, False);
  for i := 0 to largo - 1 do
    fw_grid_draw_cell(mapa, fw_path_col(i), fw_path_row(i), fw_rgb(255, 230, 120), False);
  Result := fw_path_cost();
end;

procedure DibujarExplorador;
var
  x, y: Single;
begin
  x := fw_grid_cell_x(mapa, col, fila);
  y := fw_grid_cell_y(mapa, col, fila);
  fw_fill_circle(x, y, 7, fw_rgb(240, 220, 90));
  fw_draw_circle(x, y, 8, fw_rgb(60, 40, 0));
end;

{ costo: el del camino hasta el mouse; -1 si no hay camino que mostrar }
procedure DibujarInterfaz(costo: Single);
begin
  fw_camera_reset();
  fw_minimap_draw(mapa, niebla, 354, 194, 120, 70);
  fw_draw_debug_text(Format('Ronda %d   Puntos %.0f/%d   Semilla %d',
                            [ronda, puntos, PUNTOS_RONDA, semilla]), 4, 4, FW_WHITE);
  if costo >= 0 then
    fw_draw_debug_text(Format('Ir ahi cuesta %.0f', [costo]), 4, 16, fw_rgb(255, 230, 120));
  fw_draw_debug_text('Click: mover  Espacio: ronda  N/C: mapa', 4, 260, fw_rgb(220, 220, 230));
end;

begin
  if not fw_init('22 - Mapa generado y alcance', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(ANCHO, ALTO, FW_SCALE_LETTERBOX);
  fw_set_clear_color(fw_rgb(0, 0, 0));
  CrearMapa;
  fw_grid_generate(mapa, semilla, ESCALA_TERRENO, TERRENO);
  EmpezarMapa;

  while fw_frame() do
  begin
    dt := fw_delta();

    { entrada }
    if fw_was_key_pressed(FW_KEY_N)      then MapaNuevo;
    if fw_was_key_pressed(FW_KEY_C)      then MapaDeCuevas;
    if fw_was_key_pressed(FW_KEY_SPACE)  then NuevaRonda;
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
    MoverCamara(dt);

    { logica: mientras camina no se muestra el alcance ni se dan ordenes }
    Caminar(dt);
    quieto := pasoActual >= pasos;
    DescubrirAlrededor;
    alcance := 0;
    if quieto then
      alcance := fw_grid_reach(mapa, col, fila, puntos, PISABLE, False);
    colMouse := fw_grid_mouse_col(mapa);
    filaMouse := fw_grid_mouse_row(mapa);
    mouseEnAlcance := quieto
                      and not fw_minimap_is_hovered()
                      and fw_reach_contains(colMouse, filaMouse);
    if mouseEnAlcance and fw_was_mouse_pressed(FW_MOUSE_LEFT) then
      IrA(colMouse, filaMouse);

    { dibujo }
    fw_grid_draw(mapa);                 { el terreno, una tanda por color }
    DibujarDetalles;
    DibujarAlcance(alcance);
    costo := -1;
    if mouseEnAlcance then
      costo := DibujarCamino(colMouse, filaMouse);
    DibujarExplorador;
    fw_fog_draw(niebla);

    { interfaz }
    DibujarInterfaz(costo);
  end;

  fw_shutdown();
end.
