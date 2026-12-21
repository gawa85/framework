{ Ejemplo 03 - Objeto en movimiento
  Una pelota rebota contra los bordes. La velocidad se multiplica por
  fw_delta() (segundos del frame), asi se mueve igual a 30, 60 o 144 FPS.
  Novedades: movimiento con delta, fw_screen_width/height, resolucion logica. }
program ObjetoEnMovimiento;

uses SysUtils, fw;

var
  x, y, vx, vy, dt: Single;
  radio: Single = 12;

begin
  if not fw_init('03 - Objeto en movimiento', 800, 600, FW_INIT_RESIZABLE) then
    Halt(1);

  { El juego "piensa" en 400x300: fw lo escala a la ventana (proba agrandarla). }
  fw_set_logical_size(400, 300, FW_SCALE_LETTERBOX);
  fw_set_clear_color(fw_rgb(20, 24, 40));

  x := 200;  y := 150;      { posicion  (pixeles logicos)   }
  vx := 140; vy := 100;     { velocidad (pixeles / segundo) }

  while fw_frame() do
  begin
    dt := fw_delta();
    x := x + vx * dt;
    y := y + vy * dt;

    { Rebote: invertir la velocidad al tocar un borde }
    if x - radio < 0 then                  begin x := radio;                     vx := -vx; end;
    if x + radio > fw_screen_width() then  begin x := fw_screen_width() - radio;  vx := -vx; end;
    if y - radio < 0 then                  begin y := radio;                     vy := -vy; end;
    if y + radio > fw_screen_height() then begin y := fw_screen_height() - radio; vy := -vy; end;

    fw_draw_rect(0, 0, fw_screen_width(), fw_screen_height(), FW_GRAY);
    fw_fill_circle(x, y, radio, fw_hsv(fw_time() * 60, 0.7, 1, 1));

    fw_draw_debug_text(PAnsiChar(Format('FPS %d  x %.0f  y %.0f', [fw_fps(), x, y])), 6, 6, FW_WHITE);
  end;

  fw_shutdown();
end.
