{ Ejemplo 23 - Estrategia en tiempo real: seleccion, ordenes, flujo y edificios
   - 40 unidades. Click o recuadro: elegir. Shift: sumar. Ctrl+1..9 guarda
     el grupo y 1..9 lo vuelve a elegir (fw_select_update).
   - Click derecho: van todas al lugar con UN campo de flujo por orden
     (fw_flow), rodeando agua y montanas; el bosque las frena.
   - B: modo construccion. Un cuartel de 3x3 se puede poner (verde) si todo
     es pradera y no hay unidades; al ponerlo, las ordenes se recalculan.
   - Camara: mouse en el borde, arrastrar con la rueda apretada, flechas o
     click en el minimapa. V: ver las flechas del flujo. F1: depuracion.
  Novedades: fw_select_*, fw_formation_x/y, fw_flow_*, fw_camera_edge_scroll,
  fw_camera_drag, fw_grid_area_is, fw_grid_fill_area. }
program EstrategiaTiempoReal;

uses SysUtils, Math, fw;

const
  CASILLA = 16; PISABLE = '.T'; UNIDADES = 40; ORDENES = 8; LADO = 7;

var
  mapa: FwGrid;
  orden: array[0..ORDENES - 1] of FwFlow;
  enOrden: array[0..ORDENES - 1] of LongInt;   { cuantas unidades siguen cada orden }
  e, primera, u: FwEntity;
  i, creadas, mc, mf, bc, bf, activas, tc, tf: LongInt;
  dt, vel, camX, camY, x, y, mundoW, mundoH: Single;
  construir, flechas, sePuede: Boolean;
  extra: String;

function EsPisable(x, y: Single): Boolean;
begin
  Result := fw_grid_is(mapa, Floor(x / CASILLA), Floor(y / CASILLA), PISABLE);
end;

procedure DarOrden(col, fila: LongInt);
var libre, i, vieja: LongInt; e: FwEntity;
begin
  libre := -1;
  for i := ORDENES - 1 downto 0 do if enOrden[i] = 0 then libre := i;
  if (libre < 0) or not fw_flow_build(orden[libre], col, fila, PISABLE, True) then Exit;
  e := fw_entity_next(0, 'seleccionada');
  while e <> FW_NONE do
  begin
    vieja := Round(fw_entity_get(e, 'orden'));
    if vieja > 0 then Dec(enOrden[vieja - 1]);
    fw_entity_set(e, 'orden', libre + 1);
    Inc(enOrden[libre]);
    e := fw_entity_next(e, 'seleccionada');
  end;
end;

procedure Mover(e: FwEntity; dt: Single);
var
  o, n, i: LongInt;
  x, y, cx, cy, d, nx, ny, vel, dx, dy, dd, empuje: Single;
  v: FwEntity;
begin
  o := Round(fw_entity_get(e, 'orden')) - 1;
  x := fw_entity_x(e); y := fw_entity_y(e);
  cx := x + LADO / 2; cy := y + LADO / 2;
  if o >= 0 then
  begin
    { llego: cerca del destino (mas lejos si el grupo es grande) }
    d := fw_flow_distance(orden[o], cx, cy);
    if (d >= 0) and (d <= 0.5 + Sqrt(enOrden[o]) * 0.45) then
    begin
      fw_entity_set(e, 'orden', 0); Dec(enOrden[o]); o := -1;
    end;
  end;
  nx := x; ny := y;
  if o >= 0 then
  begin
    vel := 55 / fw_grid_cost(mapa, Trunc(cx / CASILLA), Trunc(cy / CASILLA));
    nx := nx + fw_flow_dir_x(orden[o], cx, cy) * vel * dt;
    ny := ny + fw_flow_dir_y(orden[o], cx, cy) * vel * dt;
  end;
  { separarse de las vecinas }
  n := fw_entity_query_radius(cx, cy, LADO + 1, 'unidad');
  for i := 0 to n - 1 do
  begin
    v := fw_entity_query_result(i);
    if v = e then Continue;
    dx := nx - fw_entity_x(v); dy := ny - fw_entity_y(v);
    dd := Sqrt(dx * dx + dy * dy);
    if dd < 0.01 then begin nx := nx + fw_random_float(-0.5, 0.5); Continue; end;
    empuje := Min((LADO + 1 - dd) * 0.3, 1.5);
    if empuje > 0 then begin nx := nx + dx / dd * empuje; ny := ny + dy / dd * empuje; end;
  end;
  { sin meterse en el agua ni en las montanas: probar cada eje }
  if not EsPisable(nx + LADO / 2, y + LADO / 2) then nx := x;
  if not EsPisable(nx + LADO / 2, ny + LADO / 2) then ny := y;
  fw_entity_set_position(e, nx, ny);
end;

begin
  if not fw_init('23 - Estrategia en tiempo real', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX);

  mapa := fw_grid_create(80, 50, Ord('.'));
  fw_grid_set_cell_size(mapa, CASILLA, CASILLA);
  fw_grid_generate(mapa, 3, 0.08, '~~...........TTT^');
  fw_grid_set_cost(mapa, 'T', 2);
  fw_grid_set_color(mapa, '~', fw_rgb(50, 90, 170));
  fw_grid_set_color(mapa, '.', fw_rgb(100, 150, 75));
  fw_grid_set_color(mapa, 'T', fw_rgb(55, 110, 55));
  fw_grid_set_color(mapa, '^', fw_rgb(120, 110, 100));
  fw_grid_set_color(mapa, 'H', fw_rgb(150, 90, 60));
  for i := 0 to ORDENES - 1 do begin orden[i] := fw_flow_create(mapa); enOrden[i] := 0; end;
  mundoW := fw_grid_world_width(mapa); mundoH := fw_grid_world_height(mapa);

  { unidades en pradera, cerca del centro }
  creadas := 0;
  while creadas < UNIDADES do
  begin
    x := fw_random_float(560, 720); y := fw_random_float(330, 470);
    if EsPisable(x + LADO / 2, y + LADO / 2) and fw_grid_is(mapa, Trunc(x / CASILLA), Trunc(y / CASILLA), '.') then
    begin
      u := fw_entity_create(x, y, LADO, LADO);
      fw_entity_add_tag(u, 'unidad');
      Inc(creadas);
    end;
  end;
  fw_entity_set_cell_size(32);
  fw_camera_set_bounds(0, 0, mundoW, mundoH);
  fw_camera_set(640, 400, 1, 0);
  construir := False; flechas := False;

  while fw_frame() do
  begin
    dt := fw_delta(); vel := 300 * dt;
    { Camara: borde, rueda apretada, flechas, minimapa }
    fw_camera_edge_scroll(350, 6);
    fw_camera_drag(FW_MOUSE_MIDDLE);
    camX := fw_camera_x(); camY := fw_camera_y();
    if fw_is_key_down(FW_KEY_LEFT) then camX := camX - vel;
    if fw_is_key_down(FW_KEY_RIGHT) then camX := camX + vel;
    if fw_is_key_down(FW_KEY_UP) then camY := camY - vel;
    if fw_is_key_down(FW_KEY_DOWN) then camY := camY + vel;
    if fw_minimap_is_hovered() and fw_is_mouse_down(FW_MOUSE_LEFT) then
    begin
      camX := fw_minimap_mouse_x(); camY := fw_minimap_mouse_y();
    end;
    fw_camera_set(camX, camY, 1, 0);

    if fw_was_key_pressed(FW_KEY_B) then construir := not construir;
    if fw_was_key_pressed(FW_KEY_V) then flechas := not flechas;
    mc := fw_grid_mouse_col(mapa); mf := fw_grid_mouse_row(mapa);

    { Construir: cuartel de 3x3 centrado en el mouse }
    bc := mc - 1; bf := mf - 1;
    sePuede := fw_grid_area_is(mapa, bc, bf, 3, 3, '.') and
               (fw_entity_query_rect(bc * CASILLA, bf * CASILLA, 3 * CASILLA, 3 * CASILLA, 'unidad') = 0);
    if construir then
    begin
      if sePuede and fw_was_mouse_pressed(FW_MOUSE_LEFT) and not fw_minimap_is_hovered() then
      begin
        fw_grid_fill_area(mapa, bc, bf, 3, 3, Ord('H'));
        for i := 0 to ORDENES - 1 do if enOrden[i] > 0 then fw_flow_rebuild(orden[i]);
      end;
    end
    else
    begin
      fw_select_update('unidad');
      if fw_was_mouse_pressed(FW_MOUSE_RIGHT) and (fw_select_count() > 0) and fw_grid_is(mapa, mc, mf, PISABLE) then
        DarOrden(mc, mf);
    end;

    e := fw_entity_next(0, 'unidad');
    while e <> FW_NONE do begin Mover(e, dt); e := fw_entity_next(e, 'unidad'); end;

    { Dibujo }
    fw_grid_draw(mapa);
    primera := fw_entity_next(0, 'seleccionada');
    if flechas and (primera <> FW_NONE) and (fw_entity_get(primera, 'orden') > 0) then
      fw_flow_draw(orden[Round(fw_entity_get(primera, 'orden')) - 1], fw_rgba(255, 255, 255, 120));
    for i := 0 to ORDENES - 1 do
      if enOrden[i] > 0 then
      begin
        tc := fw_flow_target_col(orden[i]); tf := fw_flow_target_row(orden[i]);
        fw_draw_circle(fw_grid_cell_x(mapa, tc, tf), fw_grid_cell_y(mapa, tc, tf),
                       5 + 2 * Sin(fw_time() * 6), fw_rgb(255, 230, 120));
      end;
    e := fw_entity_next(0, 'unidad');
    while e <> FW_NONE do
    begin
      x := fw_entity_x(e); y := fw_entity_y(e);
      fw_fill_rect(x, y, LADO, LADO, fw_rgb(70, 140, 230));
      if fw_entity_has_tag(e, 'seleccionada') then fw_draw_rect(x - 1, y - 1, LADO + 2, LADO + 2, fw_rgb(140, 255, 140));
      e := fw_entity_next(e, 'unidad');
    end;
    if construir and fw_grid_inside(mapa, mc, mf) then
      if sePuede then fw_fill_rect(bc * CASILLA, bf * CASILLA, 3 * CASILLA, 3 * CASILLA, fw_rgba(80, 255, 80, 110))
      else fw_fill_rect(bc * CASILLA, bf * CASILLA, 3 * CASILLA, 3 * CASILLA, fw_rgba(255, 60, 60, 110));
    fw_select_draw(fw_rgb(140, 255, 140));

    fw_camera_reset();
    fw_minimap_draw(mapa, FW_NONE, 374, 194, 100, 62);
    activas := 0;
    for i := 0 to ORDENES - 1 do if enOrden[i] > 0 then Inc(activas);
    if construir then extra := '   CONSTRUYENDO' else extra := '';
    fw_draw_debug_text(Format('Elegidas %d/%d   Ordenes %d%s', [fw_select_count(), UNIDADES, activas, extra]), 4, 4, FW_WHITE);
    fw_draw_debug_text('Izq: elegir  Der: ir  B: construir  V: flujo', 4, 260, fw_rgb(230, 230, 230));
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
  end;

  fw_shutdown();
end.
