{ Ejemplo 77 - Multitud: 600 unidades, vecinos con grilla y caminos en hilos
  
  Cada unidad se aparta de las que tiene pegadas. Para saber cuales son, en
  vez de comparar cada una contra las otras 599 (360.000 cuentas por frame)
  se pregunta a una grilla espacial, que solo mira las celdas de al lado.
  Con un clic, todas buscan camino hasta ahi: son 600 busquedas A* que hacen
  los otros nucleos del procesador mientras el juego sigue andando; cada
  unidad sale cuando su camino esta listo.
  
    Clic  ir ahi      B  vecinos por fuerza bruta (comparar)
    H     con o sin hilos      Esc  salir
  
  Al repetir una partida grabada los tiempos no se muestran (cambian en
  cada maquina) y los caminos se hacen al pedirlos, para que de lo mismo.
  
  Novedades: fw_space_create, fw_space_set, fw_space_query_radius,
  fw_space_result, fw_path_request, fw_job_done, fw_job_path_length,
  fw_job_path_col, fw_job_path_row, fw_job_free, fw_jobs_pending,
  fw_jobs_set_threads, fw_jobs_threads. }
program Multitud;

uses SysUtils, fw;

const
  ANCHO = 480;
  ALTO = 270;
  ARRIBA = 22;              { barra de texto }
  COLUMNAS = 120;
  FILAS = 62;
  CASILLA = 4;
  UNIDADES = 600;
  CERCA = 3;                { a menos de esto, se apartan }

type
  TUnidad = record
    x, y: LongInt;          { en pixeles }
    camino: FwJob;          { 0 = quieta }
    paso: LongInt;
  end;

var
  mapa: FwGrid;
  espacio: FwSpace;
  tropa: array[0..UNIDADES - 1] of TUnidad;
  cantidad: LongInt = 0;
  empujeX, empujeY: array[0..UNIDADES - 1] of LongInt;
  fuerzaBruta: Boolean = False;
  conHilos: Boolean = True;
  destinoCol: LongInt = -1;
  destinoFila: LongInt = -1;
  i: LongInt;

function Signo(valor: LongInt): LongInt;
begin
  if valor > 0 then
    Exit(1);
  if valor < 0 then
    Exit(-1);
  Result := 0;
end;

function ColumnaDe(x: LongInt): LongInt;
begin
  Result := x div CASILLA;
end;

function FilaDe(y: LongInt): LongInt;
begin
  Result := (y - ARRIBA) div CASILLA;
end;

function Libre(x, y: LongInt): Boolean;
var
  col, fila: LongInt;
begin
  col := ColumnaDe(x);
  fila := FilaDe(y);
  if (col < 0) or (fila < 0) or (col >= COLUMNAS) or (fila >= FILAS) then
    Exit(False);
  Result := fw_grid_get(mapa, col, fila) = Ord('.');
end;

procedure ArmarMapa;
var
  azar: FwRng;
  k: LongInt;
begin
  mapa := fw_grid_create(COLUMNAS, FILAS, Ord('.'));
  fw_grid_set_cell_size(mapa, CASILLA, CASILLA);
  fw_grid_set_origin(mapa, 0, ARRIBA);
  fw_grid_biomes(mapa, 3, 0.09, 0, '....|....|....|..##');
  fw_grid_set_color(mapa, '.', fw_rgb(34, 40, 34));
  fw_grid_set_color(mapa, '#', fw_rgb(90, 84, 76));

  azar := fw_rng_create(77);
  cantidad := fw_scatter_grid(mapa, azar, '.', 2.7, UNIDADES);
  for k := 0 to cantidad - 1 do
  begin
    tropa[k].x := Trunc(fw_scatter_x(k)) * CASILLA + 2;
    tropa[k].y := ARRIBA + Trunc(fw_scatter_y(k)) * CASILLA + 2;
    tropa[k].camino := 0;
    tropa[k].paso := 0;
  end;
  fw_rng_free(azar);
end;

{ Cuanto se aparta la unidad a de la otra b (de a un pixel por eje) }
procedure Apartar(a, b: LongInt);
var
  dx, dy: LongInt;
begin
  dx := tropa[a].x - tropa[b].x;
  dy := tropa[a].y - tropa[b].y;
  if (dx = 0) and (dy = 0) then
    dx := Signo(a - b);
  empujeX[a] := empujeX[a] + Signo(dx);
  empujeY[a] := empujeY[a] + Signo(dy);
end;

procedure CalcularEmpujes;
var
  a, b, k, n, dx, dy: LongInt;
begin
  for a := 0 to cantidad - 1 do
  begin
    empujeX[a] := 0;
    empujeY[a] := 0;
    if fuerzaBruta then
    begin
      for b := 0 to cantidad - 1 do
      begin
        dx := tropa[a].x - tropa[b].x;
        dy := tropa[a].y - tropa[b].y;
        if (b <> a) and (dx * dx + dy * dy <= CERCA * CERCA) then
          Apartar(a, b);
      end;
    end
    else
    begin
      n := fw_space_query_radius(espacio, tropa[a].x, tropa[a].y, CERCA);
      for k := 0 to n - 1 do
      begin
        b := fw_space_result(k);
        if b <> a then
          Apartar(a, b);
      end;
    end;
  end;
end;

{ Un pixel hacia el centro de la proxima casilla del camino }
procedure SeguirCamino(var u: TUnidad);
var
  x, y: LongInt;
begin
  if (u.camino = 0) or not fw_job_done(u.camino) then
    Exit;
  if u.paso >= fw_job_path_length(u.camino) then
  begin
    fw_job_free(u.camino);
    u.camino := 0;
    Exit;
  end;
  x := fw_job_path_col(u.camino, u.paso) * CASILLA + 2;
  y := ARRIBA + fw_job_path_row(u.camino, u.paso) * CASILLA + 2;
  u.x := u.x + Signo(x - u.x);
  u.y := u.y + Signo(y - u.y);
  if (u.x = x) and (u.y = y) then
    u.paso := u.paso + 1;
end;

procedure Mover;
var
  a, nx, ny: LongInt;
begin
  for a := 0 to cantidad - 1 do
  begin
    nx := tropa[a].x + Signo(empujeX[a]);
    ny := tropa[a].y + Signo(empujeY[a]);
    if Libre(nx, tropa[a].y) then
      tropa[a].x := nx;
    if Libre(tropa[a].x, ny) then
      tropa[a].y := ny;
    SeguirCamino(tropa[a]);
    fw_space_set(espacio, a, tropa[a].x, tropa[a].y, 0);
  end;
end;

procedure MandarA(col, fila: LongInt);
var
  a: LongInt;
begin
  if (col < 0) or (fila < 0) or (col >= COLUMNAS) or (fila >= FILAS) then
    Exit;
  if fw_grid_get(mapa, col, fila) <> Ord('.') then
    Exit;
  destinoCol := col;
  destinoFila := fila;
  for a := 0 to cantidad - 1 do
  begin
    if tropa[a].camino <> 0 then
      fw_job_free(tropa[a].camino);
    tropa[a].camino := fw_path_request(mapa, ColumnaDe(tropa[a].x), FilaDe(tropa[a].y),
                                       col, fila, '.', True);
    tropa[a].paso := 0;
  end;
end;

procedure Dibujar;
var
  a: LongInt;
  x, y: Single;
  color: FwColor;
begin
  fw_grid_draw(mapa);
  if destinoCol >= 0 then
  begin
    x := destinoCol * CASILLA;
    y := ARRIBA + destinoFila * CASILLA;
    fw_draw_rect(x - 3, y - 3, CASILLA + 6, CASILLA + 6, fw_rgb(250, 90, 60));
  end;
  for a := 0 to cantidad - 1 do
  begin
    color := fw_rgb(200, 200, 210);
    if tropa[a].camino <> 0 then
      color := fw_rgb(250, 210, 90);
    fw_fill_rect(tropa[a].x - 1, tropa[a].y - 1, 2, 2, color);
  end;
end;

procedure EscribirEstado;
var
  tiempo, modo, linea: AnsiString;
begin
  tiempo := '--';
  if not fw_replay_is_active() then
    tiempo := Format('%.2f ms', [fw_profile_ms('vecinos')]);
  modo := 'grilla';
  if fuerzaBruta then
    modo := 'fuerza bruta';
  linea := Format('%d unidades   vecinos: %s %s   (B)', [cantidad, modo, tiempo]);
  fw_draw_debug_text(PChar(linea), 4, 2, FW_WHITE);
  linea := Format('caminos por hacer: %d   hilos: %d (H)   clic: ir',
                  [fw_jobs_pending(), fw_jobs_threads()]);
  fw_draw_debug_text(PChar(linea), 4, 12, FW_WHITE);
end;

begin
  if not fw_init('77 - Multitud', ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
  ArmarMapa;
  espacio := fw_space_create(8);
  for i := 0 to cantidad - 1 do
    fw_space_set(espacio, i, tropa[i].x, tropa[i].y, 0);

  while fw_frame() do
  begin
    if fw_was_key_pressed(FW_KEY_ESCAPE) then
      fw_quit();
    if fw_was_key_pressed(FW_KEY_B) then
      fuerzaBruta := not fuerzaBruta;
    if fw_was_key_pressed(FW_KEY_H) then
    begin
      conHilos := not conHilos;
      if conHilos then
        fw_jobs_set_threads(-1)
      else
        fw_jobs_set_threads(0);
    end;
    if fw_was_mouse_pressed(FW_MOUSE_LEFT) then
      MandarA(ColumnaDe(Trunc(fw_mouse_x())), FilaDe(Trunc(fw_mouse_y())));

    fw_profile_begin('vecinos');
    CalcularEmpujes;
    fw_profile_end();
    Mover;

    fw_clear(fw_rgb(12, 14, 12));
    Dibujar;
    EscribirEstado;
  end;

  fw_shutdown();
end.
