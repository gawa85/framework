{ Ejemplo 04 - Mover con teclado, mouse y gamepad

  Un cuadrado que se mueve por la pantalla sin salirse de ella.

    Flechas / WASD / stick   mover el cuadrado
    Shift                    correr
    Espacio / boton A        cambiar de color
    Click izquierdo          el cuadrado salta al mouse
    Escape                   salir

  Novedades: fw_axis_x/y, fw_is_key_down, fw_was_key_pressed,
  mouse (posicion y botones) y gamepad. }
program MoverConTeclado;

uses fw;

const
  LADO             = 24;     { del cuadrado, en pixeles logicos }
  VELOCIDAD        = 120;    { pixeles por segundo }
  VELOCIDAD_CORRER = 240;
  SALTO_DE_TONO    = 60;     { cuanto cambia el color con cada pulsacion }

var
  x, y: Single;              { esquina de arriba a la izquierda del cuadrado }
  tono: Single = 200;        { color del cuadrado (0 a 360) }
  velocidad_actual: Single;
  estado_gamepad: AnsiString;

begin
  if not fw_init('04 - Mover con teclado', 800, 600, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(400, 300, FW_SCALE_LETTERBOX);
  fw_set_clear_color(fw_rgb(20, 24, 40));

  x := 188;
  y := 138;

  while fw_frame() do
  begin
    if fw_was_key_pressed(FW_KEY_ESCAPE) then
      fw_quit();

    { mover: fw_axis_x/y juntan flechas, WASD y stick en un numero de -1 a 1 }
    velocidad_actual := VELOCIDAD;
    if fw_is_key_down(FW_KEY_LSHIFT) or fw_is_key_down(FW_KEY_RSHIFT) then
      velocidad_actual := VELOCIDAD_CORRER;
    x := x + fw_axis_x() * velocidad_actual * fw_delta();
    y := y + fw_axis_y() * velocidad_actual * fw_delta();

    { cambiar de color: "pressed" cuenta una vez por pulsacion, no mientras se mantiene }
    if fw_was_key_pressed(FW_KEY_SPACE) or fw_was_pad_pressed(0, FW_PAD_A) then
      tono := tono + SALTO_DE_TONO;

    { click: el cuadrado salta a donde esta el mouse (centrado) }
    if fw_was_mouse_pressed(FW_MOUSE_LEFT) then
    begin
      x := fw_mouse_x() - LADO / 2;
      y := fw_mouse_y() - LADO / 2;
    end;

    { no salir de la pantalla }
    if x < 0 then
      x := 0;
    if y < 0 then
      y := 0;
    if x > fw_screen_width() - LADO then
      x := fw_screen_width() - LADO;
    if y > fw_screen_height() - LADO then
      y := fw_screen_height() - LADO;

    { dibujo: el cuadrado y un circulito donde esta el mouse }
    fw_fill_rect(x, y, LADO, LADO, fw_hsv(tono, 0.7, 1, 1));
    fw_draw_circle(fw_mouse_x(), fw_mouse_y(), 4, FW_WHITE);

    { interfaz }
    fw_draw_debug_text('Flechas/WASD: mover  Shift: correr', 6, 6, FW_WHITE);
    fw_draw_debug_text('Espacio: color  Click: saltar  Esc: salir', 6, 18, FW_WHITE);
    if fw_pad_is_connected(0) then
      estado_gamepad := 'conectado'
    else
      estado_gamepad := 'no conectado';
    fw_draw_debug_text('Gamepad: ' + estado_gamepad, 6, 286, FW_GRAY);
  end;

  fw_shutdown();
end.
