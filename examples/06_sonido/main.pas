{ Ejemplo 06 - Sonido: efectos y musica
  El juego de las monedas (ejemplo 05) ahora suena:
    - cada moneda hace "bling" con tono al azar y paneo segun su posicion
    - musica de fondo en loop, con fundido de entrada
    M = pausar/reanudar musica, +/- = volumen general.
  Novedades: fw_sound_load, fw_sound_play_ex (volumen, paneo, tono),
  fw_music_load/play/pause/resume, fw_audio_set_master_volume, fw_random_float.
  Sin placa de sonido el juego funciona igual, en silencio. }
program Sonido;

uses SysUtils, fw;

const
  MONEDAS = 6;
  MX: array[0..MONEDAS - 1] of Single = (40, 120, 200, 280, 80, 240);
  MY: array[0..MONEDAS - 1] of Single = (40, 30, 50, 40, 140, 130);

var
  slime, moneda, piso: FwTexture;
  bling: FwSound;
  musica: FwMusic;
  visible: array[0..MONEDAS - 1] of Boolean;
  x, y, ax, t, pan, vol: Single;
  flip, juntadas, i, tx, ty, quedan: LongInt;
  pausada: Boolean;
  estado: AnsiString;

begin
  if not fw_init('06 - Sonido', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);

  fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX);

  slime  := fw_texture_load('assets/slime.png');
  moneda := fw_texture_load('assets/moneda.png');
  piso   := fw_texture_load('assets/piso.png');
  bling  := fw_sound_load('assets/moneda.wav');
  musica := fw_music_load('assets/musica.wav');
  if (slime = FW_NONE) or (moneda = FW_NONE) or (piso = FW_NONE) or
     (bling = FW_NONE) or (musica = FW_NONE) then
  begin
    WriteLn('Faltan archivos: ', fw_last_error());
    fw_shutdown();
    Halt(1);
  end;

  fw_music_set_volume(0.5);
  fw_music_play(musica, FW_TRUE, 2.0);          { loop, 2 s de fundido }

  for i := 0 to MONEDAS - 1 do visible[i] := True;
  x := 152; y := 90;
  flip := FW_FLIP_NONE; juntadas := 0; pausada := False;

  while fw_frame() do
  begin
    { --- Controles de audio --- }
    if fw_was_key_pressed(FW_KEY_M) then
    begin
      pausada := not pausada;
      if pausada then fw_music_pause() else fw_music_resume();
    end;
    vol := fw_audio_master_volume();
    if fw_was_key_pressed(FW_KEY_KP_PLUS) or fw_was_key_pressed(FW_KEY_EQUALS) then
      fw_audio_set_master_volume(vol + 0.1);
    if fw_was_key_pressed(FW_KEY_KP_MINUS) or fw_was_key_pressed(FW_KEY_MINUS) then
      fw_audio_set_master_volume(vol - 0.1);

    { --- Movimiento (igual que el ejemplo 05) --- }
    ax := fw_axis_x();
    x := x + ax * 90 * fw_delta();
    y := y + fw_axis_y() * 90 * fw_delta();
    if ax < 0 then flip := FW_FLIP_H;
    if ax > 0 then flip := FW_FLIP_NONE;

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

    t := fw_time();
    quedan := 0;
    for i := 0 to MONEDAS - 1 do
    begin
      if not visible[i] then Continue;
      if fw_circles_overlap(x + 8, y + 8, 7, MX[i] + 8, MY[i] + 8, 6) then
      begin
        visible[i] := False;
        Inc(juntadas);
        { paneo: -1 (izquierda) .. +1 (derecha) segun donde esta la moneda }
        pan := (MX[i] + 8) / fw_screen_width() * 2 - 1;
        fw_sound_play_ex(bling, 0.8, pan, fw_random_float(0.9, 1.2), FW_FALSE);
        Continue;
      end;
      Inc(quedan);
      fw_draw_texture_ex(moneda, 0, 0, 0, 0, MX[i], MY[i], 16, 16, 8, 8,
                         t * 90 + i * 30, FW_FLIP_NONE, FW_WHITE);
    end;
    if quedan = 0 then                          { ronda completa: festejo mas agudo }
    begin
      fw_sound_play_ex(bling, 1.0, 0, 1.5, FW_FALSE);
      for i := 0 to MONEDAS - 1 do visible[i] := True;
    end;

    fw_draw_frame(slime, 16, 16, Trunc(t * 8), x, y, flip);

    if pausada then estado := 'pausa' else estado := 'on';
    fw_draw_debug_text(PAnsiChar(AnsiString(Format('Monedas: %d   Volumen: %d%%   Musica: %s',
                       [juntadas, Round(fw_audio_master_volume() * 100), estado]))), 4, 4, FW_WHITE);
    fw_draw_debug_text('M: musica   +/-: volumen', 4, 170, FW_GRAY);
  end;

  fw_shutdown();
end.
