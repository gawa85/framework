{ Ejemplo 05 - Sprites: imagenes, animacion y rotacion

  Un slime animado junta monedas que giran sobre un piso de baldosas.
  Cuando junta todas, vuelven a aparecer.

    Flechas / WASD / stick   mover al slime

  Las imagenes estan en assets/ (generadas por assets/generar_assets.py).
  Se ejecuta desde la carpeta del ejemplo (make run EJ=05 lo hace solo).

  Novedades: fw_texture_load, fw_draw_texture (baldosas), fw_draw_frame
  (animacion desde una tira de cuadros), fw_draw_texture_ex (rotacion,
  escala y tinte), volteo horizontal e icono de ventana. }
program Sprites;

uses SysUtils, fw;

const
  MONEDAS             = 6;
  TAM                 = 16;    { lado de cada imagen, en pixeles }
  MEDIO               = 8;     { mitad de TAM: del borde al centro }
  VELOCIDAD           = 90;    { del slime, en pixeles por segundo }
  RADIO_SLIME         = 7;     { para ver si toca una moneda }
  RADIO_MONEDA        = 6;
  CUADROS_POR_SEGUNDO = 8;     { de la animacion del slime }

  { donde esta cada moneda (su esquina de arriba a la izquierda) }
  MONEDA_X: array[0..MONEDAS - 1] of Single = (40, 120, 200, 280, 80, 240);
  MONEDA_Y: array[0..MONEDAS - 1] of Single = (40, 30, 50, 40, 140, 130);

var
  imagen_slime: FwTexture;          { tira de 4 cuadros de 16x16 }
  imagen_moneda: FwTexture;
  imagen_piso: FwTexture;
  x: Single = 152;                  { posicion del slime }
  y: Single = 90;
  volteo: LongInt = FW_FLIP_NONE;   { FW_FLIP_H cuando mira a la izquierda }
  visible: array[0..MONEDAS - 1] of Boolean;
  juntadas: LongInt = 0;            { monedas juntadas en total }

function CargarImagenes: Boolean;
begin
  imagen_slime  := fw_texture_load('assets/slime.png');
  imagen_moneda := fw_texture_load('assets/moneda.png');
  imagen_piso   := fw_texture_load('assets/piso.png');
  Result := (imagen_slime <> FW_NONE) and (imagen_moneda <> FW_NONE) and (imagen_piso <> FW_NONE);
end;

{ La imagen del slime mira a la derecha: para ir a la izquierda se voltea. }
procedure MoverSlime;
var direccion_x: Single;
begin
  direccion_x := fw_axis_x();
  x := x + direccion_x * VELOCIDAD * fw_delta();
  y := y + fw_axis_y() * VELOCIDAD * fw_delta();
  if direccion_x < 0 then
    volteo := FW_FLIP_H;
  if direccion_x > 0 then
    volteo := FW_FLIP_NONE;
end;

{ Las que toca el slime desaparecen (se comparan circulos en los centros). }
procedure JuntarMonedas;
var
  i: LongInt;
  centro_x, centro_y: Single;
begin
  for i := 0 to MONEDAS - 1 do
  begin
    if not visible[i] then
      Continue;
    centro_x := MONEDA_X[i] + MEDIO;
    centro_y := MONEDA_Y[i] + MEDIO;
    if fw_circles_overlap(x + MEDIO, y + MEDIO, RADIO_SLIME, centro_x, centro_y, RADIO_MONEDA) then
    begin
      visible[i] := False;
      Inc(juntadas);
    end;
  end;
end;

{ Cuando no queda ninguna, vuelven a aparecer todas. }
procedure ReponerMonedas;
var i, quedan: LongInt;
begin
  quedan := 0;
  for i := 0 to MONEDAS - 1 do
    if visible[i] then
      Inc(quedan);
  if quedan > 0 then
    Exit;
  for i := 0 to MONEDAS - 1 do
    visible[i] := True;
end;

{ La misma baldosa repetida en grilla hasta cubrir la pantalla. }
procedure DibujarPiso;
var baldosa_x, baldosa_y: LongInt;
begin
  baldosa_y := 0;
  while baldosa_y < fw_screen_height() do
  begin
    baldosa_x := 0;
    while baldosa_x < fw_screen_width() do
    begin
      fw_draw_texture(imagen_piso, baldosa_x, baldosa_y);
      baldosa_x := baldosa_x + TAM;
    end;
    baldosa_y := baldosa_y + TAM;
  end;
end;

{ Giran (rotacion) y laten (escala y tinte); cada una con su desfase i. }
procedure DibujarMonedas(tiempo: Single);
var
  i: LongInt;
  escala, tam_actual, centro_x, centro_y, angulo, brillo, mitad: Single;
  tinte: FwColor;
begin
  for i := 0 to MONEDAS - 1 do
  begin
    if not visible[i] then
      Continue;
    escala := 1 + 0.15 * Sin(tiempo * 4 + i);
    tam_actual := TAM * escala;
    centro_x := MONEDA_X[i] + MEDIO;
    centro_y := MONEDA_Y[i] + MEDIO;
    angulo := tiempo * 90 + i * 30;                       { grados }
    brillo := 0.5 + 0.5 * Sin(tiempo * 3 + i);            { 0 blanca, 1 naranja }
    tinte := fw_color_lerp(FW_WHITE, FW_ORANGE, brillo);
    mitad := tam_actual / 2;
    fw_draw_texture_ex(imagen_moneda,
                       0, 0, 0, 0,                                  { la imagen entera }
                       centro_x - mitad, centro_y - mitad, tam_actual, tam_actual,
                       mitad, mitad, angulo,                        { gira sobre su centro }
                       FW_FLIP_NONE, tinte);
  end;
end;

var
  i: LongInt;
  tiempo: Single;
  cuadro: LongInt;

begin
  if not fw_init('05 - Sprites', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX);
  fw_window_set_icon('assets/moneda.png');
  if not CargarImagenes then
  begin
    WriteLn('Faltan imagenes: ', fw_last_error());
    fw_shutdown();
    Halt(1);
  end;
  for i := 0 to MONEDAS - 1 do
    visible[i] := True;

  while fw_frame() do
  begin
    { logica }
    MoverSlime;
    JuntarMonedas;

    { dibujo }
    DibujarPiso;
    tiempo := fw_time();
    DibujarMonedas(tiempo);
    ReponerMonedas;         { las repuestas se ven desde el frame que viene }
    { cuadro de la animacion; pasado el ultimo, el motor vuelve al primero }
    cuadro := Trunc(tiempo * CUADROS_POR_SEGUNDO);
    fw_draw_frame(imagen_slime, TAM, TAM, cuadro, x, y, volteo);

    { interfaz }
    fw_draw_debug_text(Format('Monedas: %d', [juntadas]), 4, 4, FW_WHITE);
  end;

  fw_shutdown();       { libera tambien las imagenes }
end.
