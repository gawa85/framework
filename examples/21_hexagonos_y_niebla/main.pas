{ Ejemplo 21 - Mapa hexagonal y niebla de guerra (estilo Civilization)
   - El mapa es texto (assets/mapa.txt) dibujado con casillas HEXAGONALES:
     '.' pradera, 'T' bosque, '^' montana, '~' agua, 'E' campamento enemigo.
   - Click en un explorador para elegirlo (o Tab) y click en un hexagono:
     va por el camino mas corto (A* en 6 direcciones); se ve el recorrido
     antes de hacer click.
   - NIEBLA: lo que nunca se vio esta negro, lo explorado se ve oscuro y
     los campamentos solo aparecen cuando un explorador los ve. Bosques y
     montanas tapan la vista.
   - Flechas: mover la camara. F: ver todo (sin niebla). F1: depuracion.
  Novedades: fw_grid_set_shape(FW_GRID_HEX), fw_grid_mouse_col/row,
  fw_grid_cell_x/y, fw_grid_draw_cell, fw_fog_* (niebla de guerra). }
program HexagonosYNiebla;

uses SysUtils, fw;

const
  PISABLE = '._T@&E';
  VISTA = 3;
  MAX_PASOS = 256;

type
  TExplorador = record
    col, fila, antCol, antFila: LongInt;   { casilla actual y la anterior (para suavizar) }
    t: Single;                             { 0..1 entre la anterior y la actual }
    pc, pf: array[0..MAX_PASOS - 1] of LongInt;
    pasos, actual: LongInt;
    color: FwColor;
  end;

var
  mapa: FwGrid;
  niebla: FwFog;
  ex: array[0..1] of TExplorador;
  visto: array[0..63, 0..63] of Boolean;
  cols, filas, elegido, totalCampos, vistos, mc, mf, i, n, c, f, v, estado, otro, celdas: LongInt;
  ancho, alto, camX, camY, dt, vel, x, y: Single;
  enMapa, verTodo: Boolean;

procedure IrA(var e: TExplorador; c, f: LongInt);
var n, i: LongInt;
begin
  n := fw_grid_find_path(mapa, e.col, e.fila, c, f, PISABLE, False);
  if n > MAX_PASOS then n := MAX_PASOS;
  for i := 0 to n - 1 do begin e.pc[i] := fw_path_col(i); e.pf[i] := fw_path_row(i); end;
  e.pasos := n;
  e.actual := 0;
end;

procedure Avanzar(var e: TExplorador; dt: Single);
begin
  e.t := e.t + dt * 6;                     { 6 casillas por segundo }
  if e.t < 1 then Exit;
  e.t := 1;
  if e.actual >= e.pasos then Exit;
  e.antCol := e.col; e.antFila := e.fila;
  e.col := e.pc[e.actual]; e.fila := e.pf[e.actual];
  Inc(e.actual);
  e.t := 0;
end;

procedure Iniciar(var e: TExplorador; const marca: String; color: FwColor);
begin
  e.col := fw_grid_find_col(mapa, marca); e.fila := fw_grid_find_row(mapa, marca);
  e.antCol := e.col; e.antFila := e.fila;
  e.t := 1; e.pasos := 0; e.actual := 0; e.color := color;
end;

function ColorTerreno(v: LongInt): FwColor;
begin
  case Chr(v) of
    '~': Result := fw_rgb(50, 90, 170);
    '^': Result := fw_rgb(120, 110, 100);
    'T': Result := fw_rgb(60, 120, 60);
  else
    Result := fw_rgb(110, 160, 80);
  end;
end;

begin
  if not fw_init('21 - Hexagonos y niebla', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX);
  fw_set_clear_color(fw_rgb(10, 10, 16));

  mapa := fw_grid_load('assets/mapa.txt');
  if mapa = FW_NONE then
  begin
    WriteLn('Falta el mapa: ', fw_last_error());
    fw_shutdown();
    Halt(1);
  end;
  fw_grid_set_shape(mapa, FW_GRID_HEX);
  fw_grid_set_cell_size(mapa, 28, 32);
  cols := fw_grid_cols(mapa); filas := fw_grid_rows(mapa);
  ancho := (cols + 0.5) * 28; alto := filas * 24 + 8;

  niebla := fw_fog_create(mapa);
  fw_fog_set_blockers(niebla, 'T^');      { bosques y montanas tapan lo que hay detras }

  Iniciar(ex[0], '@', fw_rgb(240, 220, 90));
  Iniciar(ex[1], '&', fw_rgb(90, 220, 240));
  elegido := 0; verTodo := False; vistos := 0; totalCampos := 0;
  FillChar(visto, SizeOf(visto), 0);
  for f := 0 to filas - 1 do
    for c := 0 to cols - 1 do
      if fw_grid_get(mapa, c, f) = Ord('E') then Inc(totalCampos);
  camX := 240; camY := 135;

  while fw_frame() do
  begin
    dt := fw_delta(); vel := 250 * dt;
    if fw_is_key_down(FW_KEY_LEFT) then camX := camX - vel;
    if fw_is_key_down(FW_KEY_RIGHT) then camX := camX + vel;
    if fw_is_key_down(FW_KEY_UP) then camY := camY - vel;
    if fw_is_key_down(FW_KEY_DOWN) then camY := camY + vel;
    camX := fw_clamp(camX, 240, ancho - 240);
    camY := fw_clamp(camY, 135, alto - 135);
    fw_camera_set(camX, camY, 1, 0);
    if fw_was_key_pressed(FW_KEY_TAB) then elegido := 1 - elegido;
    if fw_was_key_pressed(FW_KEY_F) then verTodo := not verTodo;

    mc := fw_grid_mouse_col(mapa); mf := fw_grid_mouse_row(mapa);
    enMapa := fw_grid_inside(mapa, mc, mf);
    if enMapa and fw_was_mouse_pressed(FW_MOUSE_LEFT) then
    begin
      otro := -1;
      for i := 0 to 1 do
        if (ex[i].col = mc) and (ex[i].fila = mf) then otro := i;
      if otro >= 0 then elegido := otro
      else IrA(ex[elegido], mc, mf);
    end;
    for i := 0 to 1 do Avanzar(ex[i], dt);

    { Niebla: lo de antes queda explorado, y cada explorador ve a su alrededor }
    fw_fog_begin(niebla);
    for i := 0 to 1 do fw_fog_reveal(niebla, ex[i].col, ex[i].fila, VISTA);

    { Terreno }
    for f := 0 to filas - 1 do
      for c := 0 to cols - 1 do
      begin
        estado := fw_fog_state(niebla, c, f); v := fw_grid_get(mapa, c, f);
        if (estado = FW_FOG_HIDDEN) and not verTodo then Continue;   { lo tapa la niebla }
        x := fw_grid_cell_x(mapa, c, f); y := fw_grid_cell_y(mapa, c, f);
        fw_grid_draw_cell(mapa, c, f, ColorTerreno(v), True);
        fw_grid_draw_cell(mapa, c, f, fw_rgba(0, 0, 0, 60), False);
        if v = Ord('^') then fw_fill_triangle(x - 9, y + 7, x, y - 9, x + 9, y + 7, fw_rgb(170, 160, 150));
        if v = Ord('T') then
        begin
          fw_fill_circle(x - 5, y + 1, 5, fw_rgb(30, 80, 40));
          fw_fill_circle(x + 4, y - 3, 6, fw_rgb(40, 95, 45));
        end;
        if (v = Ord('E')) and ((estado = FW_FOG_VISIBLE) or verTodo) then   { solo si se ve ahora }
        begin
          fw_fill_triangle(x - 8, y + 7, x, y - 8, x + 8, y + 7, fw_rgb(200, 60, 50));
          if not visto[f, c] then begin visto[f, c] := True; Inc(vistos); end;
        end;
      end;

    { Recorrido posible hasta el mouse }
    if enMapa then
    begin
      n := fw_grid_find_path(mapa, ex[elegido].col, ex[elegido].fila, mc, mf, PISABLE, False);
      for i := 0 to n - 1 do
        fw_grid_draw_cell(mapa, fw_path_col(i), fw_path_row(i), fw_rgba(255, 255, 255, 70), True);
      if n > 0 then fw_grid_draw_cell(mapa, mc, mf, FW_WHITE, False)
      else fw_grid_draw_cell(mapa, mc, mf, FW_RED, False);
    end;

    for i := 0 to 1 do
    begin
      x := fw_lerp(fw_grid_cell_x(mapa, ex[i].antCol, ex[i].antFila), fw_grid_cell_x(mapa, ex[i].col, ex[i].fila), ex[i].t);
      y := fw_lerp(fw_grid_cell_y(mapa, ex[i].antCol, ex[i].antFila), fw_grid_cell_y(mapa, ex[i].col, ex[i].fila), ex[i].t);
      if i = elegido then fw_draw_circle(x, y, 9, FW_WHITE);
      fw_fill_circle(x, y, 6, ex[i].color);
    end;
    if not verTodo then fw_fog_draw(niebla);

    fw_camera_reset();
    celdas := cols * filas;
    fw_draw_debug_text(Format('Explorado %d%%   Campamentos %d/%d',
      [(celdas - fw_fog_count(niebla, FW_FOG_HIDDEN)) * 100 div celdas, vistos, totalCampos]), 4, 4, FW_WHITE);
    fw_draw_debug_text('Click: elegir/mover  Tab  Flechas  F: ver todo', 4, 260, fw_rgb(200, 200, 210));
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
  end;

  fw_shutdown();
end.
