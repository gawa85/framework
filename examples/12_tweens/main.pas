{ Ejemplo 12 - Tweens: animaciones con curvas suaves

  A la izquierda, un menu que ENTRA animado: el titulo cae y rebota, los
  botones se deslizan uno tras otro y el boton elegido "late".
  A la derecha, todas las curvas (FW_EASE_*) lado a lado para compararlas.

    Arriba / Abajo   elegir boton
    Espacio          repetir la entrada

  Un tween es un numero que va de un valor a otro en un tiempo, siguiendo
  una curva: se crea una vez y cada frame se le pide su valor.

  Novedades: fw_tween_create / fw_tween_value / fw_tween_set_delay /
  fw_tween_restart, repeticion ONCE / PINGPONG, fw_ease + fw_lerp. }
program Tweens;

uses SysUtils, fw;

const
  BOTONES     = 3;
  BOTON_ANCHO = 140;
  BOTON_ALTO  = 28;

  TEXTOS: array[0..BOTONES - 1] of UTF8String = ('Jugar', 'Opciones', 'Salir');
  CURVAS: array[0..FW_EASE_COUNT - 1] of UTF8String = (
    'LINEAR', 'IN_QUAD', 'OUT_QUAD', 'IN_OUT_QUAD', 'IN_CUBIC', 'OUT_CUBIC',
    'IN_OUT_CUBIC', 'IN_OUT_SINE', 'OUT_BACK', 'OUT_ELASTIC', 'OUT_BOUNCE');

var
  titulo: FwFont;
  letra: FwFont;

  caida: FwTween;                             { altura del titulo }
  boton: array[0..BOTONES - 1] of FwTween;    { x de cada boton }
  latido: FwTween;                            { cuanto crece el boton elegido }
  brillo: FwTween;                            { opacidad del boton elegido }
  demo: FwTween;                              { de 0 a 1 y vuelta, para las curvas }
  elegido: LongInt = 0;                       { boton elegido }

function CargarLetras: Boolean;
begin
  titulo := fw_font_load('assets/DejaVuSans-Bold.ttf', 30);
  letra  := fw_font_load('assets/DejaVuSans.ttf', 14);
  Result := (titulo <> FW_NONE) and (letra <> FW_NONE);
end;

procedure CrearTweens;
var
  i: LongInt;
begin
  { entrada del menu: cada tween va de un valor a otro con su curva }
  caida := fw_tween_create(-50, 40, 1.2, FW_EASE_OUT_BOUNCE, FW_TWEEN_ONCE);
  for i := 0 to BOTONES - 1 do
  begin
    boton[i] := fw_tween_create(-160, 40, 0.7, FW_EASE_OUT_BACK, FW_TWEEN_ONCE);
    fw_tween_set_delay(boton[i], 0.5 + i * 0.15);      { uno detras del otro }
  end;
  latido := fw_tween_create(0, 6, 0.5, FW_EASE_IN_OUT_SINE, FW_TWEEN_PINGPONG);
  brillo := fw_tween_create(90, 255, 0.8, FW_EASE_IN_OUT_SINE, FW_TWEEN_PINGPONG);

  { demo de curvas: un solo tween lineal de 0 a 1 que va y vuelve;
    cada fila le aplica su curva con fw_ease }
  demo := fw_tween_create(0, 1, 1.6, FW_EASE_LINEAR, FW_TWEEN_PINGPONG);
end;

procedure RepetirEntrada;
var
  i: LongInt;
begin
  fw_tween_restart(caida);
  for i := 0 to BOTONES - 1 do
    fw_tween_restart(boton[i]);       { respeta la demora }
end;

procedure DibujarMenu;
var
  i: LongInt;
  x, y, crece: Single;
  ancho, alto, centroX: Single;
  fondo: FwColor;
begin
  fw_draw_text(titulo, 'TWEENS', 40, fw_tween_value(caida), FW_YELLOW);

  for i := 0 to BOTONES - 1 do
  begin
    x := fw_tween_value(boton[i]);
    y := 110 + i * 40;
    crece := 0;
    fondo := fw_rgba(60, 60, 90, 200);
    if i = elegido then
    begin
      crece := fw_tween_value(latido);
      fondo := fw_rgba(70, 110, 220, Trunc(fw_tween_value(brillo)));
    end;
    { crece hacia los cuatro lados, sin moverse de lugar }
    ancho := BOTON_ANCHO + crece * 2;
    alto := BOTON_ALTO + crece;
    fw_fill_rect(x - crece, y - crece / 2, ancho, alto, fondo);
    centroX := x + BOTON_ANCHO / 2;
    fw_draw_text_aligned(letra, TEXTOS[i], centroX, y + 6, FW_ALIGN_CENTER, FW_WHITE);
  end;
  fw_draw_debug_text('Espacio: repetir', 40, 248, FW_GRAY);
end;

{ Una fila por curva: la bolita va de izquierda a derecha con esa curva. }
procedure DibujarCurvas;
var
  curva: LongInt;
  t, x, y: Single;
begin
  t := fw_tween_value(demo);
  fw_draw_line(250, 20, 250, 258, fw_rgb(60, 60, 90));
  fw_draw_line(460, 20, 460, 258, fw_rgb(60, 60, 90));
  for curva := 0 to FW_EASE_COUNT - 1 do
  begin
    y := 26 + curva * 21.5;
    x := fw_lerp(256, 454, fw_ease(curva, t));
    fw_draw_debug_text(CURVAS[curva], 254, y - 10, FW_GRAY);
    fw_draw_line(250, y + 4, 460, y + 4, fw_rgb(40, 40, 64));
    fw_fill_circle(x, y + 4, 4, fw_hsv(curva * 32, 0.6, 1, 1));
  end;
end;

begin
  if not fw_init('12 - Tweens', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX);
  fw_set_clear_color(fw_rgb(22, 24, 44));

  if not CargarLetras then
  begin
    WriteLn('Faltan archivos: ', fw_last_error());
    fw_shutdown();
    Halt(1);
  end;
  CrearTweens;

  while fw_frame() do
  begin
    { entrada }
    if fw_was_key_pressed(FW_KEY_SPACE) then RepetirEntrada;
    if fw_was_key_pressed(FW_KEY_DOWN)  then elegido := (elegido + 1) mod BOTONES;
    if fw_was_key_pressed(FW_KEY_UP)    then elegido := (elegido + BOTONES - 1) mod BOTONES;

    { dibujo }
    DibujarMenu;
    DibujarCurvas;
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
  end;

  fw_shutdown();
end.
