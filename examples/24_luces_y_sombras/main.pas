{ Ejemplo 24 - Luces y sombras (mazmorra estilo rol de accion)
   - Cueva generada (fw_grid_cave). Esta oscuro: solo se ve lo iluminado.
   - Tu antorcha titila (ruido) y la linterna apunta al mouse (luz en cono).
     Las paredes se iluminan de frente y tiran sombra detras.
   - Braseros de colores por el mapa. Fantasmas que te persiguen SOLO si
     estas iluminado (fw_light_level): apaga la linterna para esconderte.
   - WASD: moverse. F: linterna. L: luces si/no. Q: sombras si/no. F1.
  Novedades: fw_light_set_ambient, fw_light_add, fw_light_add_cone,
  fw_light_add_occluder_grid, fw_light_draw, fw_light_level, fw_noise. }
program LucesYSombras;

uses SysUtils, Math, fw;

const
  CASILLA = 16; BRASEROS = 10; FANTASMAS = 6;

var
  mapa: FwGrid;
  px, py, dt, t, vx, vy, mx, my, apunta, titila, luz, a, v, nx, ny: Single;
  bx, by: array[0..BRASEROS - 1] of Single;
  bc: array[0..BRASEROS - 1] of FwColor;
  fx, fy: array[0..FANTASMAS - 1] of Single;
  i: LongInt;
  linterna, luces, sombras, teVe: Boolean;
  noche, color: FwColor;

function Libre(x, y: Single): Boolean;
begin
  Result := fw_grid_is(mapa, Floor(x / CASILLA), Floor(y / CASILLA), '.');
end;

procedure LugarLibre(out x, y: Single);
begin
  repeat
    x := fw_random_float(0, 60 * CASILLA); y := fw_random_float(0, 40 * CASILLA);
  until Libre(x, y);
  x := (Floor(x / CASILLA) + 0.5) * CASILLA;
  y := (Floor(y / CASILLA) + 0.5) * CASILLA;
end;

begin
  if not fw_init('24 - Luces y sombras', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX);
  fw_set_clear_color(fw_rgb(0, 0, 0));

  mapa := fw_grid_create(60, 40, Ord('#'));
  fw_grid_set_cell_size(mapa, CASILLA, CASILLA);
  fw_grid_cave(mapa, 11, 0.44, '#', '.', 5);
  fw_grid_set_color(mapa, '#', fw_rgb(95, 85, 80));
  fw_grid_set_color(mapa, '.', fw_rgb(150, 135, 110));
  fw_random_seed(5);

  LugarLibre(px, py);
  for i := 0 to BRASEROS - 1 do
  begin
    LugarLibre(bx[i], by[i]);
    bc[i] := fw_hsv(fw_random_float(0, 360), 0.6, 1, 1);
  end;
  for i := 0 to FANTASMAS - 1 do LugarLibre(fx[i], fy[i]);
  fw_camera_set_bounds(0, 0, 60 * CASILLA, 40 * CASILLA);
  noche := fw_rgb(18, 18, 32);
  fw_light_set_ambient(noche);
  linterna := True; luces := True; sombras := True;

  while fw_frame() do
  begin
    dt := fw_delta(); t := fw_time();
    if fw_was_key_pressed(FW_KEY_F) then linterna := not linterna;
    if fw_was_key_pressed(FW_KEY_L) then
    begin
      luces := not luces;
      if luces then fw_light_set_ambient(noche) else fw_light_set_ambient(FW_WHITE);
    end;
    if fw_was_key_pressed(FW_KEY_Q) then begin sombras := not sombras; fw_light_set_shadows(sombras); end;

    { Moverse sin atravesar paredes (cada eje por separado) }
    vx := fw_axis_x() * 70 * dt; vy := fw_axis_y() * 70 * dt;
    if Libre(px + vx, py) then px := px + vx;
    if Libre(px, py + vy) then py := py + vy;
    fw_camera_follow(px, py, 8);
    mx := fw_screen_to_world_x(fw_mouse_x(), fw_mouse_y()); my := fw_screen_to_world_y(fw_mouse_x(), fw_mouse_y());
    apunta := fw_angle_to(px, py, mx, my);

    { Luces de este frame (y lo que tapa) }
    fw_light_add_occluder_grid(mapa, '#');
    titila := 0.85 + 0.3 * fw_noise(t * 4, 0);
    fw_light_add(px, py, 90 * titila, fw_rgba(255, 190, 120, 230));
    if linterna then fw_light_add_cone(px, py, 230, fw_rgba(255, 255, 230, 255), apunta, 22);
    for i := 0 to BRASEROS - 1 do fw_light_add(bx[i], by[i], 70 + 6 * fw_noise(t * 3, i), bc[i]);

    { Fantasmas: te persiguen si te ven iluminado }
    luz := fw_light_level(px, py);
    for i := 0 to FANTASMAS - 1 do
    begin
      teVe := (luz > 0.35) and (fw_distance(fx[i], fy[i], px, py) < 220);
      if teVe then begin a := fw_angle_to(fx[i], fy[i], px, py); v := 38 * dt; end
      else begin a := fw_noise(t * 0.3, i * 10) * 720; v := 15 * dt; end;
      nx := fx[i] + fw_dir_x(a) * v; ny := fy[i] + fw_dir_y(a) * v;
      if Libre(nx, ny) then begin fx[i] := nx; fy[i] := ny; end;
    end;

    { Dibujo del mundo }
    fw_grid_draw(mapa);
    for i := 0 to BRASEROS - 1 do
    begin
      fw_fill_circle(bx[i], by[i], 4, fw_rgb(60, 50, 40));
      fw_fill_circle(bx[i], by[i] - 2, 2.5 + fw_noise(t * 8, i), bc[i]);
    end;
    for i := 0 to FANTASMAS - 1 do
    begin
      if (luz > 0.35) and (fw_distance(fx[i], fy[i], px, py) < 220) then color := fw_rgb(255, 120, 120)
      else color := fw_rgb(200, 220, 255);
      fw_fill_circle(fx[i], fy[i], 6, color);
      fw_fill_rect(fx[i] - 6, fy[i], 12, 6, color);
    end;
    fw_fill_circle(px, py, 5, fw_rgb(240, 210, 80));
    fw_light_draw();                             { oscurece todo lo dibujado }

    { Interfaz: sin oscurecer }
    fw_camera_reset();
    fw_draw_debug_text(Format('Luz sobre vos %3.0f%%', [luz * 100]), 4, 4, FW_WHITE);
    if luz > 0.35 then color := fw_rgb(255, 120, 90) else color := fw_rgb(120, 200, 120);
    fw_fill_rect(150, 5, 80 * luz, 6, color);
    fw_draw_rect(150, 5, 80, 6, FW_WHITE);
    fw_draw_debug_text('WASD  F: linterna  L: luces  Q: sombras', 4, 260, fw_rgb(200, 200, 210));
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
  end;

  fw_shutdown();
end.
