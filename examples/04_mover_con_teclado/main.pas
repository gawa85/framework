{ Ejemplo 04 - Mover con teclado, mouse y gamepad
  Flechas / WASD / stick izquierdo mueven el cuadrado.
  Shift = correr, Espacio o boton A = cambiar color,
  click izquierdo = teletransportar al mouse, Escape = salir.
  Novedades: fw_axis_x/y, fw_is_key_down, fw_was_key_pressed,
  mouse (posicion y botones) y gamepad. }
program MoverConTeclado;

uses fw;

var
  x, y, velocidad: Single;
  lado: Single = 24;
  tono: Single = 200;           { color del jugador (0..360) }
  estado: AnsiString;

begin
  if not fw_init('04 - Mover con teclado', 800, 600, FW_INIT_RESIZABLE) then
    Halt(1);

  fw_set_logical_size(400, 300, FW_SCALE_LETTERBOX);
  fw_set_clear_color(fw_rgb(20, 24, 40));

  x := 188; y := 138;

  while fw_frame() do
  begin
    if fw_was_key_pressed(FW_KEY_ESCAPE) then
      fw_quit();

    { Movimiento: un solo calculo sirve para teclado y gamepad }
    velocidad := 120;
    if fw_is_key_down(FW_KEY_LSHIFT) or fw_is_key_down(FW_KEY_RSHIFT) then
      velocidad := 240;
    x := x + fw_axis_x() * velocidad * fw_delta();
    y := y + fw_axis_y() * velocidad * fw_delta();

    { Cambiar color: una vez por pulsacion (pressed), no mientras se mantiene }
    if fw_was_key_pressed(FW_KEY_SPACE) or fw_was_pad_pressed(0, FW_PAD_A) then
      tono := tono + 60;

    { Click: el cuadrado salta a donde esta el mouse }
    if fw_was_mouse_pressed(FW_MOUSE_LEFT) then
    begin
      x := fw_mouse_x() - lado / 2;
      y := fw_mouse_y() - lado / 2;
    end;

    { No salir de la pantalla }
    if x < 0 then x := 0;
    if y < 0 then y := 0;
    if x > fw_screen_width() - lado then x := fw_screen_width() - lado;
    if y > fw_screen_height() - lado then y := fw_screen_height() - lado;

    fw_fill_rect(x, y, lado, lado, fw_hsv(tono, 0.7, 1, 1));
    fw_draw_circle(fw_mouse_x(), fw_mouse_y(), 4, FW_WHITE);

    fw_draw_debug_text('Flechas/WASD: mover  Shift: correr', 6, 6, FW_WHITE);
    fw_draw_debug_text('Espacio: color  Click: saltar  Esc: salir', 6, 18, FW_WHITE);
    if fw_pad_is_connected(0) then estado := 'conectado' else estado := 'no conectado';
    fw_draw_debug_text(PAnsiChar('Gamepad: ' + estado), 6, 286, FW_GRAY);
  end;

  fw_shutdown();
end.
