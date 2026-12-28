{ Ejemplo 86 - Rebobinar: volver el tiempo atras y ver de nuevo la jugada

  Caen piedras (al azar) y hay que esquivarlas. Con R el tiempo vuelve
  atras; al soltarla se sigue desde ahi y lo de adelante se borra. El
  azar tambien vuelve: si no te moves, caen las mismas piedras. Con
  Espacio se ve de nuevo lo que paso en los ultimos 2 segundos.

    flechas  mover     R  rebobinar (mantener)     Espacio  repeticion

  Novedades: fw_rewind_start, fw_rewind_set, fw_rewind_get,
  fw_rewind_record, fw_rewind_back, fw_rewind_forward, fw_rewind_at_end,
  fw_rewind_peek, fw_rewind_seconds. }
program Rebobinar;

uses SysUtils, fw;

const
  ANCHO = 320;
  ALTO = 180;
  PIEDRAS = 8;
  SEGUNDOS = 5;
  NUMEROS = 5 + PIEDRAS * 3;

var
  x: LongInt = 160;
  y: LongInt = 150;
  vida: LongInt = 5;
  espera: LongInt = 0;
  cuantas: LongInt = 0;
  piedraX, piedraY, piedraV: array[0..PIEDRAS - 1] of LongInt;
  viendo: Boolean = False;

procedure Guardar;
var
  i: LongInt;
begin
  fw_rewind_set(0, x);
  fw_rewind_set(1, y);
  fw_rewind_set(2, vida);
  fw_rewind_set(3, espera);
  fw_rewind_set(4, cuantas);
  for i := 0 to PIEDRAS - 1 do
  begin
    fw_rewind_set(5 + i * 3, piedraX[i]);
    fw_rewind_set(6 + i * 3, piedraY[i]);
    fw_rewind_set(7 + i * 3, piedraV[i]);
  end;
  fw_rewind_record();
end;

procedure Cargar;
var
  i: LongInt;
begin
  x := Trunc(fw_rewind_get(0));
  y := Trunc(fw_rewind_get(1));
  vida := Trunc(fw_rewind_get(2));
  espera := Trunc(fw_rewind_get(3));
  cuantas := Trunc(fw_rewind_get(4));
  for i := 0 to PIEDRAS - 1 do
  begin
    piedraX[i] := Trunc(fw_rewind_get(5 + i * 3));
    piedraY[i] := Trunc(fw_rewind_get(6 + i * 3));
    piedraV[i] := Trunc(fw_rewind_get(7 + i * 3));
  end;
end;

procedure SacarPiedra(i: LongInt);
begin
  cuantas := cuantas - 1;
  piedraX[i] := piedraX[cuantas];
  piedraY[i] := piedraY[cuantas];
  piedraV[i] := piedraV[cuantas];
end;

procedure Jugar;
var
  i: LongInt;
begin
  if vida <= 0 then
    Exit;
  if fw_is_key_down(FW_KEY_LEFT) and (x > 8) then x := x - 2;
  if fw_is_key_down(FW_KEY_RIGHT) and (x < ANCHO - 8) then x := x + 2;
  if fw_is_key_down(FW_KEY_UP) and (y > 40) then y := y - 2;
  if fw_is_key_down(FW_KEY_DOWN) and (y < ALTO - 8) then y := y + 2;
  espera := espera - 1;
  if (espera <= 0) and (cuantas < PIEDRAS) then
  begin
    piedraX[cuantas] := fw_random_int(10, ANCHO - 10);
    piedraY[cuantas] := -6;
    piedraV[cuantas] := fw_random_int(1, 3);
    cuantas := cuantas + 1;
    espera := 14;
  end;
  i := 0;
  while i < cuantas do
  begin
    piedraY[i] := piedraY[i] + piedraV[i];
    if (Abs(piedraX[i] - x) < 10) and (Abs(piedraY[i] - y) < 10) then
    begin
      vida := vida - 1;
      SacarPiedra(i);
    end
    else if piedraY[i] > ALTO + 6 then
      SacarPiedra(i)
    else
      i := i + 1;
  end;
end;

procedure Tiempo;
begin
  if viendo then
  begin
    { repeticion: hacia adelante de a uno }
    fw_rewind_forward(1);
    Cargar;
    if fw_rewind_at_end() then
      viendo := False;
    Exit;
  end;
  if fw_was_key_pressed(FW_KEY_SPACE) and (fw_rewind_back(120) > 0) then
  begin
    Cargar;
    viendo := True;
    Exit;
  end;
  if fw_is_key_down(FW_KEY_R) then
  begin
    if fw_rewind_back(2) > 0 then     { el doble de rapido }
      Cargar;
    Exit;
  end;
  Jugar;
  Guardar;
end;

procedure Dibujar;
var
  i, atras: LongInt;
  fx, fy: Single;
  texto: AnsiString;
begin
  fw_clear(fw_rgb(26, 30, 40));
  atras := 30;
  while atras >= 10 do
  begin
    { el rastro de antes }
    fx := fw_rewind_peek(atras, 0);
    fy := fw_rewind_peek(atras, 1);
    fw_fill_rect(fx - 5, fy - 5, 10, 10, fw_rgba(120, 170, 255, 50));
    atras := atras - 10;
  end;
  for i := 0 to cuantas - 1 do
    fw_fill_circle(piedraX[i], piedraY[i], 6, fw_rgb(150, 120, 100));
  fw_fill_rect(x - 7, y - 7, 14, 14, fw_rgb(120, 170, 255));
  texto := Format('vida %d', [vida]);
  fw_draw_debug_text(PChar(texto), 8, 8, FW_WHITE);
  fw_fill_rect(8, 20, 100, 4, fw_rgb(50, 56, 70));
  fw_fill_rect(8, 20, fw_rewind_seconds() * 100 / SEGUNDOS, 4, fw_rgb(120, 200, 255));
  if viendo then
    fw_draw_debug_text('REPETICION', 120, 8, FW_YELLOW)
  else if fw_is_key_down(FW_KEY_R) then
    fw_draw_debug_text('<< REBOBINANDO', 120, 8, fw_rgb(120, 200, 255))
  else if vida <= 0 then
    fw_draw_debug_text('Perdiste. R para volver', 120, 8, fw_rgb(255, 120, 110));
end;

begin
  if not fw_init('86 - Rebobinar', ANCHO * 3, ALTO * 3, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
  fw_random_seed(7);
  fw_rewind_start(SEGUNDOS, NUMEROS);
  Guardar;

  while fw_frame() do
  begin
    if fw_was_key_pressed(FW_KEY_ESCAPE) then
      fw_quit();
    Tiempo;
    Dibujar;
  end;

  fw_shutdown();
end.
