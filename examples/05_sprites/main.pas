{ Ejemplo 05 - Sprites: imagenes, animacion y rotacion
  Un slime animado junta monedas que giran sobre un piso de baldosas.
  Las imagenes estan en assets/ (generadas por assets/generar_assets.py).
  Novedades: fw_texture_load, fw_draw_texture (baldosas), fw_draw_frame
  (animacion desde una tira de cuadros), fw_draw_texture_ex (rotacion,
  escala y tinte), volteo horizontal e icono de ventana.
  Se ejecuta desde la carpeta del ejemplo (make run EJ=05 lo hace solo). }
program Sprites;

uses SysUtils, fw;

const
  MONEDAS = 6;
  MX: array[0..MONEDAS - 1] of Single = (40, 120, 200, 280, 80, 240);
  MY: array[0..MONEDAS - 1] of Single = (40, 30, 50, 40, 140, 130);

var
  slime, moneda, piso: FwTexture;
  visible: array[0..MONEDAS - 1] of Boolean;
  x, y, ax, t, tam: Single;
  flip, juntadas, i, tx, ty, quedan: LongInt;

begin
  if not fw_init('05 - Sprites', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);

  fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX);
  fw_window_set_icon('assets/moneda.png');

  slime  := fw_texture_load('assets/slime.png');    { 4 cuadros de 16x16 }
  moneda := fw_texture_load('assets/moneda.png');
  piso   := fw_texture_load('assets/piso.png');
  if (slime = FW_NONE) or (moneda = FW_NONE) or (piso = FW_NONE) then
  begin
    WriteLn('Faltan imagenes: ', fw_last_error());
    fw_shutdown();
    Halt(1);
  end;

  for i := 0 to MONEDAS - 1 do visible[i] := True;
  x := 152; y := 90;
  flip := FW_FLIP_NONE; juntadas := 0;

  while fw_frame() do
  begin
    { Mover y mirar hacia donde camina }
    ax := fw_axis_x();
    x := x + ax * 90 * fw_delta();
    y := y + fw_axis_y() * 90 * fw_delta();
    if ax < 0 then flip := FW_FLIP_H;
    if ax > 0 then flip := FW_FLIP_NONE;

    { Piso: la misma imagen repetida en grilla }
    ty := 0;
    while ty < fw_screen_height() do
    begin
      tx := 0;
      while tx < fw_screen_width() do
      begin
        fw_draw_texture(piso, tx, ty);
        tx := tx + 16;
      end;
      ty := ty + 16;
    end;

    { Monedas: giran (rotacion) y laten (escala + tinte) }
    t := fw_time();
    for i := 0 to MONEDAS - 1 do
    begin
      if not visible[i] then Continue;
      if fw_circles_overlap(x + 8, y + 8, 7, MX[i] + 8, MY[i] + 8, 6) then
      begin
        visible[i] := False;
        Inc(juntadas);
        Continue;
      end;
      tam := 16 * (1 + 0.15 * Sin(t * 4 + i));
      fw_draw_texture_ex(moneda, 0, 0, 0, 0,                        { imagen entera }
                         MX[i] + 8 - tam / 2, MY[i] + 8 - tam / 2, tam, tam,
                         tam / 2, tam / 2, t * 90 + i * 30,           { rotar sobre su centro }
                         FW_FLIP_NONE, fw_color_lerp(FW_WHITE, FW_ORANGE, 0.5 + 0.5 * Sin(t * 3 + i)));
    end;

    { Todas juntadas: vuelven a aparecer }
    quedan := 0;
    for i := 0 to MONEDAS - 1 do if visible[i] then Inc(quedan);
    if quedan = 0 then
      for i := 0 to MONEDAS - 1 do visible[i] := True;

    { Slime: cuadro de animacion segun el tiempo (8 cuadros por segundo) }
    fw_draw_frame(slime, 16, 16, Trunc(t * 8), x, y, flip);

    fw_draw_debug_text(PAnsiChar(AnsiString(Format('Monedas: %d', [juntadas]))), 4, 4, FW_WHITE);
  end;

  fw_shutdown();       { libera tambien las texturas }
end.
