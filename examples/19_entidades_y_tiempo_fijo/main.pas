{ Ejemplo 19 - Entidades, busqueda por zona y tiempo fijo (estilo estrategia)
   - 150 unidades como ENTIDADES con etiqueta "unidad" y valores con nombre
     ("destino_x", "destino_y").
   - Arrastrar con el boton izquierdo: selecciona con un recuadro
     (fw_entity_query_rect, rapido aunque haya miles: grilla espacial).
   - Boton derecho: las seleccionadas van al lugar en formacion y se
     separan entre ellas (fw_entity_query_radius).
   - La logica corre a 30 pasos fijos por segundo (fw_set_fixed_step):
     la partida es la misma en cualquier PC; el dibujo se suaviza con
     fw_entity_render_x/y.
   - Mouse en el borde o flechas: mover la camara. F1: depuracion.
  Novedades: fw_entity_*, fw_set_fixed_step, fw_fixed_update, fw_fixed_delta. }
program EntidadesYTiempoFijo;

uses SysUtils, Math, fw;

const
  MUNDO_W = 1600; MUNDO_H = 1000; UNIDADES = 150; LADO = 8;

var
  u, e: FwEntity;
  i, n, total, lado_f: LongInt;
  camX, camY, vel, mx, my, wx, wy, selX, selY, x, y: Single;
  arrastrando: Boolean;

procedure MoverUnidad(e: FwEntity; dt: Single);
var
  x, y, tx, ty, d, paso, ox, oy, dd, empuje: Single;
  n, i: LongInt;
  o: FwEntity;
begin
  x := fw_entity_x(e); y := fw_entity_y(e);
  { ir hacia el destino }
  tx := fw_entity_get(e, 'destino_x'); ty := fw_entity_get(e, 'destino_y');
  d := fw_distance(x, y, tx, ty);
  if d > 1 then
  begin
    paso := Min(70 * dt, d);
    x := x + (tx - x) / d * paso;
    y := y + (ty - y) / d * paso;
  end;
  { separarse de las vecinas (sin esto se apilan todas en un punto) }
  n := fw_entity_query_radius(x + LADO / 2, y + LADO / 2, LADO + 1, 'unidad');
  for i := 0 to n - 1 do
  begin
    o := fw_entity_query_result(i);
    if o = e then Continue;
    ox := fw_entity_x(o); oy := fw_entity_y(o);
    dd := fw_distance(x, y, ox, oy);
    if dd < 0.01 then begin x := x + fw_random_float(-1, 1); Continue; end;
    empuje := (LADO + 1 - dd) * 0.25;
    if empuje > 0 then
    begin
      x := x + (x - ox) / dd * empuje;
      y := y + (y - oy) / dd * empuje;
    end;
  end;
  fw_entity_set_position(e, fw_clamp(x, 0, MUNDO_W - LADO), fw_clamp(y, 0, MUNDO_H - LADO));
end;

begin
  if not fw_init('19 - Entidades y tiempo fijo', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX);
  fw_set_clear_color(fw_rgb(34, 52, 36));
  fw_set_fixed_step(30);                       { la logica: 30 pasos por segundo }
  fw_entity_set_cell_size(32);

  for i := 1 to UNIDADES do
  begin
    u := fw_entity_create(fw_random_float(100, 500), fw_random_float(100, 400), LADO, LADO);
    fw_entity_add_tag(u, 'unidad');
    fw_entity_set(u, 'destino_x', fw_entity_x(u));
    fw_entity_set(u, 'destino_y', fw_entity_y(u));
  end;

  camX := 300; camY := 250;
  fw_camera_set_bounds(0, 0, MUNDO_W, MUNDO_H);
  selX := 0; selY := 0; arrastrando := False;

  while fw_frame() do
  begin
    { Camara: flechas o mouse en el borde (en tiempo real, no en pasos) }
    vel := 300 * fw_delta(); mx := fw_mouse_x(); my := fw_mouse_y();
    if fw_is_key_down(FW_KEY_LEFT) or (mx < 6) then camX := camX - vel;
    if fw_is_key_down(FW_KEY_RIGHT) or (mx > 474) then camX := camX + vel;
    if fw_is_key_down(FW_KEY_UP) or (my < 6) then camY := camY - vel;
    if fw_is_key_down(FW_KEY_DOWN) or (my > 264) then camY := camY + vel;
    camX := fw_clamp(camX, 240, MUNDO_W - 240);
    camY := fw_clamp(camY, 135, MUNDO_H - 135);
    fw_camera_set(camX, camY, 1, 0);
    wx := fw_screen_to_world_x(mx, my); wy := fw_screen_to_world_y(mx, my);

    { Seleccion con recuadro }
    if fw_was_mouse_pressed(FW_MOUSE_LEFT) then
    begin
      arrastrando := True; selX := wx; selY := wy;
    end;
    if arrastrando and fw_was_mouse_released(FW_MOUSE_LEFT) then
    begin
      arrastrando := False;
      e := fw_entity_next(0, 'seleccionada');
      while e <> FW_NONE do
      begin
        fw_entity_remove_tag(e, 'seleccionada');
        e := fw_entity_next(e, 'seleccionada');
      end;
      n := fw_entity_query_rect(selX, selY, wx - selX, wy - selY, 'unidad');
      for i := 0 to n - 1 do fw_entity_add_tag(fw_entity_query_result(i), 'seleccionada');
    end;

    { Orden: ir al lugar, en formacion cuadrada }
    if fw_was_mouse_pressed(FW_MOUSE_RIGHT) then
    begin
      total := fw_entity_count('seleccionada');
      lado_f := Max(1, Ceil(Sqrt(total)));
      i := 0;
      e := fw_entity_next(0, 'seleccionada');
      while e <> FW_NONE do
      begin
        fw_entity_set(e, 'destino_x', wx + (i mod lado_f - lado_f div 2) * (LADO + 3));
        fw_entity_set(e, 'destino_y', wy + (i div lado_f - lado_f div 2) * (LADO + 3));
        Inc(i);
        e := fw_entity_next(e, 'seleccionada');
      end;
    end;

    { Logica en pasos fijos: 0, 1 o varios por frame }
    while fw_fixed_update() do
    begin
      e := fw_entity_next(0, 'unidad');
      while e <> FW_NONE do
      begin
        MoverUnidad(e, fw_fixed_delta());
        e := fw_entity_next(e, 'unidad');
      end;
    end;

    { Dibujo suavizado }
    e := fw_entity_next(0, 'unidad');
    while e <> FW_NONE do
    begin
      x := fw_entity_render_x(e); y := fw_entity_render_y(e);
      fw_fill_rect(x, y, LADO, LADO, fw_rgb(90, 170, 240));
      if fw_entity_has_tag(e, 'seleccionada') then
        fw_draw_rect(x - 1, y - 1, LADO + 2, LADO + 2, fw_rgb(120, 255, 120));
      e := fw_entity_next(e, 'unidad');
    end;
    if arrastrando then
      fw_draw_rect(Min(selX, wx), Min(selY, wy), Abs(wx - selX), Abs(wy - selY), fw_rgb(120, 255, 120));
    fw_draw_rect(0, 0, MUNDO_W, MUNDO_H, fw_rgb(80, 110, 80));

    fw_camera_reset();
    fw_draw_debug_text(Format('Seleccionadas %d/%d   paso %d', [fw_entity_count('seleccionada'),
      fw_entity_count('unidad'), fw_fixed_tick()]), 4, 4, FW_WHITE);
    fw_draw_debug_text('Izq: seleccionar  Der: mover  Borde: camara  F1', 4, 260, fw_rgb(200, 220, 200));
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
  end;

  fw_shutdown();
end.
