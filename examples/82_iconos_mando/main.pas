{ Ejemplo 82 - Iconos de botones: el cartel muestra el boton del mando que
  se esta usando

  Cada accion del juego tiene una tecla y un boton del mando. Los carteles
  se dibujan con el icono que corresponde: teclas y mouse si se juega con
  teclado, o los botones del mando apenas se lo toca, con los colores y
  simbolos de cada familia (Xbox, PlayStation, Nintendo).

    Espacio / A    saltar          Click / X     atacar
    Q / Y          magia           Shift / B     esquivar
    flechas / cruceta   moverse    Tab / Start   menu
    T   probar las familias de mandos (Xbox, PlayStation, Nintendo)
    Esc salir

  Novedades: fw_prompt_text, fw_prompt_draw, fw_prompt_label,
  fw_input_device, fw_input_device_changed, fw_prompt_set_pad_style,
  fw_prompt_set_device, fw_prompt_pad_style. }
program IconosMando;

uses SysUtils, fw;

const
  ANCHO = 320;
  ALTO = 180;
  ACCIONES = 6;

  ACCION: array[0..ACCIONES - 1] of PChar = (
    'saltar', 'atacar', 'magia', 'esquivar', 'subir', 'menu');
  TITULO: array[0..ACCIONES - 1] of PChar = (
    'Saltar', 'Atacar', 'Magia', 'Esquivar', 'Subir', 'Menu');
  FAMILIAS: array[0..3] of PChar = ('generico', 'Xbox', 'PlayStation', 'Nintendo');

var
  brillo: array[0..ACCIONES - 1] of Single;
  probando: LongInt = -1;     { familia forzada con T (-1 = la del mando) }
  aviso: Single = 0;          { segundos que queda el cartel de cambio }

procedure Asignar;
begin
  fw_action_bind_key('saltar', FW_KEY_SPACE);
  fw_action_bind_pad('saltar', FW_PAD_A);
  fw_action_bind_mouse('atacar', FW_MOUSE_LEFT);
  fw_action_bind_pad('atacar', FW_PAD_X);
  fw_action_bind_key('magia', FW_KEY_Q);
  fw_action_bind_pad('magia', FW_PAD_Y);
  fw_action_bind_key('esquivar', FW_KEY_LSHIFT);
  fw_action_bind_pad('esquivar', FW_PAD_B);
  fw_action_bind_key('subir', FW_KEY_UP);
  fw_action_bind_pad('subir', FW_PAD_DPAD_UP);
  fw_action_bind_key('menu', FW_KEY_TAB);
  fw_action_bind_pad('menu', FW_PAD_START);
end;

procedure Teclas;
var
  i: LongInt;
begin
  if fw_was_key_pressed(FW_KEY_ESCAPE) then
    fw_quit();
  if fw_was_key_pressed(FW_KEY_T) then
  begin
    probando := probando + 1;
    if probando > 3 then
      probando := -1;
    fw_prompt_set_pad_style(probando);
    if probando >= 0 then
      fw_prompt_set_device(FW_DEVICE_PAD)
    else
      fw_prompt_set_device(FW_DEVICE_AUTO);
  end;
  if fw_input_device_changed() then
    aviso := 1.5;
  aviso := aviso - fw_delta();
  for i := 0 to ACCIONES - 1 do
  begin
    if fw_action_pressed(ACCION[i]) then
      brillo[i] := 1;
    brillo[i] := brillo[i] - fw_delta() * 2;
    if brillo[i] < 0 then
      brillo[i] := 0;
  end;
end;

procedure DibujarLista;
var
  i, luz: LongInt;
  y, ancho: Single;
begin
  for i := 0 to ACCIONES - 1 do
  begin
    y := 40.0 + i * 18;
    luz := Trunc(brillo[i] * 120);
    fw_fill_rect(20, y - 3, 270, 16, fw_rgb(30 + luz, 30 + luz, 40 + luz div 2));
    ancho := fw_prompt_draw(ACCION[i], 26, y - 1, 12);
    fw_draw_debug_text(TITULO[i], 34 + ancho, y + 1, FW_WHITE);
    fw_draw_debug_text(fw_prompt_label(ACCION[i]), 180, y + 1, fw_rgb(150, 150, 160));
  end;
end;

procedure DibujarEstado;
var
  linea: AnsiString;
begin
  if fw_prompt_device() = FW_DEVICE_PAD then
    linea := Format('usando: mando (%s)', [FAMILIAS[fw_prompt_pad_style()]])
  else
    linea := 'usando: teclado y mouse';
  fw_draw_debug_text(PChar(linea), 8, 8, FW_WHITE);
  if probando >= 0 then
    fw_draw_debug_text('probando con T', 8, 20, fw_rgb(250, 200, 120));
  if aviso > 0 then
    fw_draw_debug_text('cambio el control!', 150, 20, fw_rgb(120, 220, 160));
end;

begin
  if not fw_init('82 - Iconos de botones', ANCHO * 3, ALTO * 3, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
  FillChar(brillo, SizeOf(brillo), 0);
  Asignar;

  while fw_frame() do
  begin
    Teclas;
    fw_clear(fw_rgb(18, 18, 26));
    DibujarEstado;
    DibujarLista;
    fw_prompt_text('{atacar} pegar  {saltar} saltar  {menu} menu', 8, 156, FW_WHITE);
  end;

  fw_shutdown();
end.
