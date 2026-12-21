{ Ejemplo 28 - Extras de plataformas (todo sale del mapa de Tiled):
   - rampas, escalera, plataforma y agua animada: formas y animaciones
     puestas en el tileset con Tiled (propiedad "shape" y editor de animacion)
   - propiedades propias: el titulo del mapa y la velocidad del objeto "inicio"
   - dash con temblor de camara y camara con zona muerta
  Flechas/WASD: mover, Espacio: saltar, Shift: dash, arriba/abajo en la escalera.
  Novedades: FW_TILE_*, fw_tilemap_*_property, fw_parse_number,
  fw_body_set_climbing, fw_body_on_ladder, fw_body_dash, fw_body_on_slope,
  fw_camera_set_deadzone, fw_camera_shake. }
program PlataformasExtra;

uses SysUtils, fw;

var
  mapa: FwTilemap;
  yo: FwBody;
  ini: LongInt;
  velocidad, mirando, ax, ay, x, y: Single;
  estado: String;
  color: FwColor;

begin
  if not fw_init('28 - Extras de plataformas', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX);
  mapa := fw_tilemap_load('assets/nivel.tmx');
  if mapa = FW_NONE then
  begin
    WriteLn('No se pudo cargar el mapa: ', fw_last_error());
    fw_shutdown();
    Halt(1);
  end;

  ini := fw_tilemap_object_find(mapa, 'inicio');
  velocidad := fw_parse_number(fw_tilemap_object_property(mapa, ini, 'velocidad'), 80);
  yo := fw_body_create(fw_tilemap_object_x(mapa, ini), fw_tilemap_object_y(mapa, ini), 10, 14);
  fw_body_set_gravity(yo, 900, 400);
  fw_body_set_tilemap(yo, mapa, 0, -1);
  fw_body_set_jump_assist(yo, 0.1, 0.1);
  fw_camera_set_bounds(0, 0, fw_tilemap_width(mapa), fw_tilemap_height(mapa));
  fw_camera_set_deadzone(60, 40);
  mirando := 1;

  while fw_frame() do
  begin
    ax := fw_axis_x(); ay := fw_axis_y();
    if ax <> 0 then mirando := ax;
    if fw_body_on_ladder(yo) and (ay <> 0) then fw_body_set_climbing(yo, True);
    if fw_body_is_climbing(yo) then
      fw_body_set_velocity(yo, ax * 30, ay * 60)
    else if not fw_body_is_dashing(yo) then
      fw_body_set_velocity_x(yo, ax * velocidad);
    if fw_was_key_pressed(FW_KEY_SPACE) then fw_body_jump(yo, 300);
    if fw_was_key_released(FW_KEY_SPACE) then fw_body_cut_jump(yo, 0.5);
    if fw_was_key_pressed(FW_KEY_LSHIFT) and not fw_body_is_dashing(yo) then
    begin
      fw_body_dash(yo, mirando * 300, 0, 0.15);
      fw_camera_shake(3, 0.2);
    end;

    x := fw_body_render_x(yo); y := fw_body_render_y(yo);
    fw_camera_follow(x + 5, y + 7, 8);
    fw_clear(fw_rgb(36, 40, 64));
    fw_tilemap_draw(mapa);                                 { el agua se anima sola }
    if fw_body_is_dashing(yo) then color := fw_rgb(255, 240, 120) else color := fw_rgb(240, 90, 80);
    fw_fill_rect(x, y, 10, 14, color);

    fw_camera_reset();
    fw_draw_debug_text(fw_tilemap_property(mapa, 'titulo'), 4, 4, FW_WHITE);
    estado := '';
    if fw_body_on_slope(yo) then estado := estado + 'rampa ';
    if fw_body_is_climbing(yo) then estado := estado + 'trepando '
    else if fw_body_on_ladder(yo) then estado := estado + 'escalera ';
    if fw_body_is_dashing(yo) then estado := estado + 'dash';
    fw_draw_debug_text(estado, 4, 14, FW_YELLOW);
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
  end;

  fw_shutdown();
end.
