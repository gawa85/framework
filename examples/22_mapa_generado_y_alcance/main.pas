{ Ejemplo 22 - Mapa generado, costos de terreno, alcance y minimapa (por turnos)
   - El mapa hexagonal se GENERA con una semilla (fw_grid_generate): agua,
     pradera, bosque, colinas y montanas. N: otro mapa. C: cuevas.
   - El explorador tiene 4 puntos por ronda. Pradera cuesta 1, bosque y
     colina 2; agua y montana no se pisan. Se pintan los hexagonos a los que
     llega (fw_grid_reach) y el camino mas barato hasta el mouse con su costo.
   - Desde una colina ve mas lejos. Espacio: nueva ronda.
   - Minimapa abajo a la derecha (con niebla): click o arrastrar para mirar.
   - Flechas: mover la camara. F1: depuracion.
  Novedades: fw_grid_generate, fw_grid_cave, fw_grid_set_cost, fw_grid_reach,
  fw_reach_*, fw_path_cost, fw_grid_set_color, fw_grid_draw, fw_minimap_*. }
program MapaGeneradoYAlcance;

uses SysUtils, fw;

const
  PISABLE = '.Th';
  PUNTOS_RONDA = 4;
  TERRENO = '~~~~....TThh^';
  MAX_PASOS = 64;

var
  mapa: FwGrid;
  niebla: FwFog;
  col, fila, pasos, actual, ronda, alcance, mc, mf, n, i, c, f, v, c0, f0, c1, f1, vista: LongInt;
  pc, pf: array[0..MAX_PASOS - 1] of LongInt;
  puntos, camX, camY, dt, vel, espera, mundoW, mundoH, x0, y0, x, y, ux, uy, costo: Single;
  semilla: LongWord;
  quieto, sobreMapa: Boolean;

procedure Preparar;
var mejor, d, c, f: LongInt;
begin
  { el explorador arranca en la pradera mas cercana al centro }
  mejor := MaxInt;
  for f := 0 to fw_grid_rows(mapa) - 1 do
    for c := 0 to fw_grid_cols(mapa) - 1 do
    begin
      d := fw_grid_distance(mapa, c, f, fw_grid_cols(mapa) div 2, fw_grid_rows(mapa) div 2);
      if fw_grid_is(mapa, c, f, '.') and (d < mejor) then begin mejor := d; col := c; fila := f; end;
    end;
  pasos := 0; actual := 0;
  puntos := PUNTOS_RONDA;
  fw_fog_reset(niebla);
  camX := fw_grid_cell_x(mapa, col, fila);
  camY := fw_grid_cell_y(mapa, col, fila);
end;

begin
  if not fw_init('22 - Mapa generado y alcance', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX);
  fw_set_clear_color(fw_rgb(0, 0, 0));

  mapa := fw_grid_create(60, 40, Ord('.'));
  fw_grid_set_shape(mapa, FW_GRID_HEX);
  fw_grid_set_cell_size(mapa, 28, 32);
  fw_grid_set_cost(mapa, 'Th', 2);              { bosque y colina cuestan 2 }
  fw_grid_set_color(mapa, '~', fw_rgb(50, 90, 170));
  fw_grid_set_color(mapa, '.', fw_rgb(110, 160, 80));
  fw_grid_set_color(mapa, 'T', fw_rgb(60, 120, 60));
  fw_grid_set_color(mapa, 'h', fw_rgb(150, 150, 90));
  fw_grid_set_color(mapa, '^', fw_rgb(120, 110, 100));
  niebla := fw_fog_create(mapa);
  fw_fog_set_blockers(niebla, 'T^');
  semilla := 7; ronda := 1; espera := 0;
  fw_grid_generate(mapa, semilla, 0.09, TERRENO);
  Preparar;
  mundoW := fw_grid_world_width(mapa); mundoH := fw_grid_world_height(mapa);

  while fw_frame() do
  begin
    dt := fw_delta(); vel := 300 * dt;
    if fw_was_key_pressed(FW_KEY_N) then
    begin
      Inc(semilla); fw_grid_generate(mapa, semilla, 0.09, TERRENO); Preparar; ronda := 1;
    end;
    if fw_was_key_pressed(FW_KEY_C) then
    begin
      Inc(semilla); fw_grid_cave(mapa, semilla, 0.45, '^', '.', 5); Preparar; ronda := 1;
    end;
    if fw_was_key_pressed(FW_KEY_SPACE) then begin puntos := PUNTOS_RONDA; Inc(ronda); end;
    if fw_is_key_down(FW_KEY_LEFT) then camX := camX - vel;
    if fw_is_key_down(FW_KEY_RIGHT) then camX := camX + vel;
    if fw_is_key_down(FW_KEY_UP) then camY := camY - vel;
    if fw_is_key_down(FW_KEY_DOWN) then camY := camY + vel;
    if fw_minimap_is_hovered() and fw_is_mouse_down(FW_MOUSE_LEFT) then
    begin
      camX := fw_minimap_mouse_x(); camY := fw_minimap_mouse_y();
    end;
    camX := fw_clamp(camX, 240, mundoW - 240);
    camY := fw_clamp(camY, 135, mundoH - 135);
    fw_camera_set(camX, camY, 1, 0);

    { Caminar paso a paso; cada paso gasta el costo de la casilla }
    espera := espera - dt;
    if (actual < pasos) and (espera <= 0) then
    begin
      col := pc[actual]; fila := pf[actual]; Inc(actual);
      puntos := puntos - fw_grid_cost(mapa, col, fila);
      espera := 0.15;
    end;
    quieto := actual >= pasos;

    { Niebla: desde una colina se ve mas lejos }
    fw_fog_begin(niebla);
    if fw_grid_is(mapa, col, fila, 'h') then vista := 5 else vista := 3;
    fw_fog_reveal(niebla, col, fila, vista);

    { A donde llega con los puntos que le quedan }
    if quieto then alcance := fw_grid_reach(mapa, col, fila, puntos, PISABLE, False) else alcance := 0;
    mc := fw_grid_mouse_col(mapa); mf := fw_grid_mouse_row(mapa);
    sobreMapa := quieto and not fw_minimap_is_hovered() and fw_reach_contains(mc, mf);
    if sobreMapa and fw_was_mouse_pressed(FW_MOUSE_LEFT) then
    begin
      n := fw_grid_find_path(mapa, col, fila, mc, mf, PISABLE, False);
      if n > MAX_PASOS then n := MAX_PASOS;
      for i := 0 to n - 1 do begin pc[i] := fw_path_col(i); pf[i] := fw_path_row(i); end;
      pasos := n; actual := 0;
    end;

    { Dibujo: terreno (una tanda por color), detalles solo en lo que se ve }
    fw_grid_draw(mapa);
    x0 := camX - 260; y0 := camY - 150;
    c0 := fw_grid_col_at(mapa, x0, y0); f0 := fw_grid_row_at(mapa, x0, y0);
    c1 := fw_grid_col_at(mapa, x0 + 520, y0 + 300); f1 := fw_grid_row_at(mapa, x0 + 520, y0 + 300);
    for f := f0 to f1 do
      for c := c0 to c1 do
      begin
        v := fw_grid_get(mapa, c, f);
        x := fw_grid_cell_x(mapa, c, f); y := fw_grid_cell_y(mapa, c, f);
        if v = Ord('^') then fw_fill_triangle(x - 9, y + 7, x, y - 9, x + 9, y + 7, fw_rgb(170, 160, 150))
        else if v = Ord('T') then fw_fill_circle(x, y - 1, 6, fw_rgb(35, 85, 40))
        else if v = Ord('h') then fw_fill_circle(x, y + 6, 8, fw_rgb(170, 170, 105));
      end;
    for i := 0 to alcance - 1 do
      fw_grid_draw_cell(mapa, fw_reach_col(i), fw_reach_row(i), fw_rgba(255, 255, 255, 45), True);
    costo := -1;
    if sobreMapa then
    begin
      n := fw_grid_find_path(mapa, col, fila, mc, mf, PISABLE, False);
      for i := 0 to n - 1 do fw_grid_draw_cell(mapa, fw_path_col(i), fw_path_row(i), fw_rgb(255, 230, 120), False);
      costo := fw_path_cost();
    end;
    ux := fw_grid_cell_x(mapa, col, fila); uy := fw_grid_cell_y(mapa, col, fila);
    fw_fill_circle(ux, uy, 7, fw_rgb(240, 220, 90));
    fw_draw_circle(ux, uy, 8, fw_rgb(60, 40, 0));
    fw_fog_draw(niebla);

    fw_camera_reset();
    fw_minimap_draw(mapa, niebla, 354, 194, 120, 70);
    fw_draw_debug_text(Format('Ronda %d   Puntos %.0f/%d   Semilla %d', [ronda, puntos, PUNTOS_RONDA, semilla]), 4, 4, FW_WHITE);
    if costo >= 0 then fw_draw_debug_text(Format('Ir ahi cuesta %.0f', [costo]), 4, 16, fw_rgb(255, 230, 120));
    fw_draw_debug_text('Click: mover  Espacio: ronda  N/C: mapa', 4, 260, fw_rgb(220, 220, 230));
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
  end;

  fw_shutdown();
end.
