{ Ejemplo 12 - Tweens: animaciones con curvas suaves
  A la izquierda, un menu que ENTRA animado: el titulo cae y rebota, los
  botones se deslizan uno tras otro y el boton elegido "late".
  A la derecha, todas las curvas (FW_EASE_*) lado a lado para compararlas.
  Controles: Arriba/Abajo elegir, Espacio repetir la entrada.
  Novedades: fw_tween_create / fw_tween_value / fw_tween_set_delay /
  fw_tween_restart, repeticion ONCE / PINGPONG, fw_ease + fw_lerp. }
program Tweens;

uses SysUtils, fw;

const
  BOTONES = 3;
  TEXTOS: array[0..BOTONES - 1] of UTF8String = ('Jugar', 'Opciones', 'Salir');
  CURVAS: array[0..FW_EASE_COUNT - 1] of UTF8String = (
    'LINEAR', 'IN_QUAD', 'OUT_QUAD', 'IN_OUT_QUAD', 'IN_CUBIC', 'OUT_CUBIC',
    'IN_OUT_CUBIC', 'IN_OUT_SINE', 'OUT_BACK', 'OUT_ELASTIC', 'OUT_BOUNCE');

var
  titulo, letra: FwFont;
  caida, latido, brillo, demo: FwTween;
  boton: array[0..BOTONES - 1] of FwTween;
  elegido, i, e: LongInt;
  x, y, crece, t: Single;
  fondo: FwColor;

begin
  if not fw_init('12 - Tweens', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX);
  fw_set_clear_color(fw_rgb(22, 24, 44));

  titulo := fw_font_load('assets/DejaVuSans-Bold.ttf', 30);
  letra  := fw_font_load('assets/DejaVuSans.ttf', 14);
  if (titulo = FW_NONE) or (letra = FW_NONE) then
  begin
    WriteLn('Faltan archivos: ', fw_last_error());
    fw_shutdown();
    Halt(1);
  end;

  { Entrada del menu: cada tween va de un valor a otro con su curva }
  caida := fw_tween_create(-50, 40, 1.2, FW_EASE_OUT_BOUNCE, FW_TWEEN_ONCE);
  for i := 0 to BOTONES - 1 do
  begin
    boton[i] := fw_tween_create(-160, 40, 0.7, FW_EASE_OUT_BACK, FW_TWEEN_ONCE);
    fw_tween_set_delay(boton[i], 0.5 + i * 0.15);       { uno detras del otro }
  end;
  latido := fw_tween_create(0, 6, 0.5, FW_EASE_IN_OUT_SINE, FW_TWEEN_PINGPONG);
  brillo := fw_tween_create(90, 255, 0.8, FW_EASE_IN_OUT_SINE, FW_TWEEN_PINGPONG);

  { Demo de curvas: un solo tween de 0 a 1 que va y vuelve;
    cada fila le aplica su curva con fw_ease }
  demo := fw_tween_create(0, 1, 1.6, FW_EASE_LINEAR, FW_TWEEN_PINGPONG);

  elegido := 0;

  while fw_frame() do
  begin
    if fw_was_key_pressed(FW_KEY_SPACE) then
    begin
      fw_tween_restart(caida);
      for i := 0 to BOTONES - 1 do fw_tween_restart(boton[i]);   { respeta la demora }
    end;
    if fw_was_key_pressed(FW_KEY_DOWN) then elegido := (elegido + 1) mod BOTONES;
    if fw_was_key_pressed(FW_KEY_UP) then elegido := (elegido + BOTONES - 1) mod BOTONES;

    { --- Menu animado --- }
    fw_draw_text(titulo, 'TWEENS', 40, fw_tween_value(caida), FW_YELLOW);
    for i := 0 to BOTONES - 1 do
    begin
      x := fw_tween_value(boton[i]); y := 110 + i * 40;
      if i = elegido then
      begin
        crece := fw_tween_value(latido);
        fondo := fw_rgba(70, 110, 220, Round(fw_tween_value(brillo)));
      end
      else
      begin
        crece := 0;
        fondo := fw_rgba(60, 60, 90, 200);
      end;
      fw_fill_rect(x - crece, y - crece / 2, 140 + crece * 2, 28 + crece, fondo);
      fw_draw_text_aligned(letra, TEXTOS[i], x + 70, y + 6, FW_ALIGN_CENTER, FW_WHITE);
    end;
    fw_draw_debug_text('Espacio: repetir', 40, 248, FW_GRAY);

    { --- Todas las curvas --- }
    t := fw_tween_value(demo);
    fw_draw_line(250, 20, 250, 258, fw_rgb(60, 60, 90));
    fw_draw_line(460, 20, 460, 258, fw_rgb(60, 60, 90));
    for e := 0 to FW_EASE_COUNT - 1 do
    begin
      y := 26 + e * 21.5;
      fw_draw_debug_text(CURVAS[e], 254, y - 10, FW_GRAY);
      fw_draw_line(250, y + 4, 460, y + 4, fw_rgb(40, 40, 64));
      fw_fill_circle(fw_lerp(256, 454, fw_ease(e, t)), y + 4, 4, fw_hsv(e * 32, 0.6, 1, 1));
    end;
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
  end;

  fw_shutdown();
end.
