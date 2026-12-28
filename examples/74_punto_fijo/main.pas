{ Ejemplo 74 - Punto fijo: la misma partida en cualquier maquina
  
  Dos copias de la misma simulacion, con los mismos numeros al azar: 60
  bichos que giran, rebotan en las paredes, cada tanto miran al centro y no
  lo pisan. La de la izquierda usa punto fijo (fw_fx_*, solo enteros); la de
  la derecha, float. Arriba esta el resumen de cada una: el de punto fijo
  da lo mismo en C, Python y Pascal (y en cualquier computadora); el de
  float cambia con el lenguaje (Python cuenta con double) y con la maquina.
  En una partida en lockstep esa diferencia termina siendo otra partida.
  
    Espacio  pausa      R  empezar de nuevo      Esc  salir
  
  Al salir se escribe el resumen en la consola, para comparar.
  Para que de igual en todos los lenguajes: dividir con fw_fx_div o
  multiplicar con fw_fx_mul (el / de Python redondea distinto que el de C).
  
  Novedades: fw_fx_int, fw_fx_ratio, fw_fx_mul, fw_fx_div, fw_fx_sin,
  fw_fx_cos, fw_fx_atan2, fw_fx_angle_diff, fw_fx_distance, fw_fx_to_float,
  fw_fx_text, fw_fx_signature, FW_FX_ONE. }
program PuntoFijo;

uses SysUtils, Math, fw;

const
  ANCHO = 480;
  ALTO = 270;
  BICHOS = 60;
  MUNDO_W = 220;
  MUNDO_H = 200;
  CENTRO_X = 110;
  CENTRO_Y = 100;
  SEMILLA = 7;

var
  { La copia con punto fijo: todo en 1/65536 }
  fijoX, fijoY, fijoAngulo, fijoVelocidad, fijoGiro: array[0..BICHOS - 1] of LongInt;
  { La copia con float }
  flotX, flotY, flotAngulo, flotVelocidad, flotGiro: array[0..BICHOS - 1] of Single;
  pasos: LongInt = 0;
  pausa: Boolean = False;
  i: LongInt;

{ Los mismos numeros al azar para las dos copias (cada uno en su linea) }
procedure Empezar;
var
  k, x, y, angulo, velocidad, giro: LongInt;
begin
  fw_random_seed(SEMILLA);
  for k := 0 to BICHOS - 1 do
  begin
    x := fw_random_int(10, MUNDO_W - 10);
    y := fw_random_int(10, MUNDO_H - 10);
    angulo := fw_random_int(0, 359);
    velocidad := fw_random_int(5, 15);         { decimas de pixel por paso }
    giro := fw_random_int(-20, 20);            { decimas de grado por paso }
    fijoX[k] := fw_fx_int(x);
    fijoY[k] := fw_fx_int(y);
    fijoAngulo[k] := fw_fx_int(angulo);
    fijoVelocidad[k] := fw_fx_ratio(velocidad, 10);
    fijoGiro[k] := fw_fx_ratio(giro, 10);
    flotX[k] := x;
    flotY[k] := y;
    flotAngulo[k] := angulo;
    flotVelocidad[k] := velocidad / 10.0;
    flotGiro[k] := giro / 10.0;
  end;
  pasos := 0;
end;

procedure PasoFijo(k: LongInt);
var
  vuelta, dx, dy, haciaCentro, diferencia, distancia: LongInt;
begin
  vuelta := fw_fx_int(360);
  fijoAngulo[k] := fijoAngulo[k] + fijoGiro[k];
  if pasos mod 20 = 0 then
  begin
    dx := fw_fx_int(CENTRO_X) - fijoX[k];
    dy := fw_fx_int(CENTRO_Y) - fijoY[k];
    haciaCentro := fw_fx_atan2(dy, dx);
    diferencia := fw_fx_angle_diff(fijoAngulo[k], haciaCentro);
    fijoAngulo[k] := fijoAngulo[k] + fw_fx_mul(diferencia, fw_fx_ratio(1, 4));
  end;
  if fijoAngulo[k] >= vuelta then
    fijoAngulo[k] := fijoAngulo[k] - vuelta;
  if fijoAngulo[k] < 0 then
    fijoAngulo[k] := fijoAngulo[k] + vuelta;
  fijoX[k] := fijoX[k] + fw_fx_mul(fw_fx_cos(fijoAngulo[k]), fijoVelocidad[k]);
  fijoY[k] := fijoY[k] + fw_fx_mul(fw_fx_sin(fijoAngulo[k]), fijoVelocidad[k]);
  if (fijoX[k] < 0) or (fijoX[k] > fw_fx_int(MUNDO_W)) then
  begin
    if fijoX[k] < 0 then
      fijoX[k] := -fijoX[k]
    else
      fijoX[k] := fw_fx_int(2 * MUNDO_W) - fijoX[k];
    fijoAngulo[k] := fw_fx_int(180) - fijoAngulo[k];
  end;
  if (fijoY[k] < 0) or (fijoY[k] > fw_fx_int(MUNDO_H)) then
  begin
    if fijoY[k] < 0 then
      fijoY[k] := -fijoY[k]
    else
      fijoY[k] := fw_fx_int(2 * MUNDO_H) - fijoY[k];
    fijoAngulo[k] := -fijoAngulo[k];
  end;
  distancia := fw_fx_distance(fijoX[k], fijoY[k], fw_fx_int(CENTRO_X), fw_fx_int(CENTRO_Y));
  if (distancia > 0) and (distancia < fw_fx_int(20)) then        { el centro empuja }
  begin
    fijoX[k] := fijoX[k] + fw_fx_div(fijoX[k] - fw_fx_int(CENTRO_X), distancia);
    fijoY[k] := fijoY[k] + fw_fx_div(fijoY[k] - fw_fx_int(CENTRO_Y), distancia);
  end;
end;

{ Lo mismo, con float }
procedure PasoFloat(k: LongInt);
var
  dx, dy, haciaCentro, diferencia, distancia: Single;
begin
  flotAngulo[k] := flotAngulo[k] + flotGiro[k];
  if pasos mod 20 = 0 then
  begin
    dx := CENTRO_X - flotX[k];
    dy := CENTRO_Y - flotY[k];
    haciaCentro := ArcTan2(dy, dx) * 180 / Pi;
    diferencia := FMod(haciaCentro - flotAngulo[k] + 540, 360) - 180;
    flotAngulo[k] := flotAngulo[k] + diferencia / 4;
  end;
  if flotAngulo[k] >= 360 then
    flotAngulo[k] := flotAngulo[k] - 360;
  if flotAngulo[k] < 0 then
    flotAngulo[k] := flotAngulo[k] + 360;
  flotX[k] := flotX[k] + Cos(flotAngulo[k] * Pi / 180) * flotVelocidad[k];
  flotY[k] := flotY[k] + Sin(flotAngulo[k] * Pi / 180) * flotVelocidad[k];
  if (flotX[k] < 0) or (flotX[k] > MUNDO_W) then
  begin
    if flotX[k] < 0 then
      flotX[k] := -flotX[k]
    else
      flotX[k] := 2 * MUNDO_W - flotX[k];
    flotAngulo[k] := 180 - flotAngulo[k];
  end;
  if (flotY[k] < 0) or (flotY[k] > MUNDO_H) then
  begin
    if flotY[k] < 0 then
      flotY[k] := -flotY[k]
    else
      flotY[k] := 2 * MUNDO_H - flotY[k];
    flotAngulo[k] := -flotAngulo[k];
  end;
  dx := flotX[k] - CENTRO_X;
  dy := flotY[k] - CENTRO_Y;
  distancia := Sqrt(dx * dx + dy * dy);
  if (distancia > 0) and (distancia < 20) then
  begin
    flotX[k] := flotX[k] + dx / distancia;
    flotY[k] := flotY[k] + dy / distancia;
  end;
end;

function ResumenFijo: Cardinal;
var
  k: LongInt;
begin
  Result := 0;
  for k := 0 to BICHOS - 1 do
  begin
    Result := fw_lockstep_mix(Result, fijoX[k]);
    Result := fw_lockstep_mix(Result, fijoY[k]);
  end;
end;

function ResumenFloat: Cardinal;
var
  k: LongInt;
begin
  Result := 0;
  for k := 0 to BICHOS - 1 do
  begin
    Result := fw_lockstep_mix(Result, LongInt(Trunc(flotX[k] * 1000)));
    Result := fw_lockstep_mix(Result, LongInt(Trunc(flotY[k] * 1000)));
  end;
end;

procedure DibujarMundo(izquierda: Single; titulo: String; resumen: Cardinal; fijo: Boolean);
var
  k: LongInt;
  x, y: Single;
  color: FwColor;
begin
  fw_fill_rect(izquierda, 50, MUNDO_W, MUNDO_H, fw_rgb(26, 30, 40));
  fw_draw_circle(izquierda + CENTRO_X, 50 + CENTRO_Y, 20, fw_rgb(70, 70, 90));
  for k := 0 to BICHOS - 1 do
  begin
    x := flotX[k];
    y := flotY[k];
    if fijo then
    begin
      x := fw_fx_to_float(fijoX[k]);
      y := fw_fx_to_float(fijoY[k]);
    end;
    color := fw_hsv(k * 6.0, 0.6, 1, 1);
    fw_fill_rect(izquierda + x - 1, 50 + y - 1, 3, 3, color);
  end;
  fw_draw_debug_text(PChar(titulo + '  ' + IntToHex(Int64(resumen), 8)), izquierda, 34, FW_WHITE);
end;

begin
  if not fw_init('74 - Punto fijo', ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
  Empezar;

  while fw_frame() do
  begin
    if fw_was_key_pressed(FW_KEY_ESCAPE) then
      fw_quit();
    if fw_was_key_pressed(FW_KEY_SPACE) then
      pausa := not pausa;
    if fw_was_key_pressed(FW_KEY_R) then
      Empezar;
    if not pausa then
    begin
      for i := 0 to BICHOS - 1 do
        PasoFijo(i);
      for i := 0 to BICHOS - 1 do
        PasoFloat(i);
      Inc(pasos);
    end;
    fw_clear(fw_rgb(12, 14, 20));
    fw_draw_debug_text(PChar(Format('paso %d   firma %s   x del primero %s',
                       [pasos, IntToHex(Int64(fw_fx_signature()), 8),
                        String(fw_fx_text(fijoX[0], 3))])), 10, 10, fw_rgb(170, 170, 180));
    DibujarMundo(10, 'punto fijo', ResumenFijo, True);
    DibujarMundo(250, 'float     ', ResumenFloat, False);
    fw_draw_debug_text('Espacio pausa   R de nuevo', 10, 256, fw_rgb(120, 120, 130));
  end;

  WriteLn('fijo ', IntToHex(Int64(ResumenFijo), 8), ' float ', IntToHex(Int64(ResumenFloat), 8));
  fw_shutdown();
end.
