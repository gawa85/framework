{ Ejemplo 18 - Sonido avanzado: grupos, variacion, sonido en el espacio y
  musica que cruza de una a otra.
   - Caminando (flechas / A D): pasos con variacion de tono y volumen.
   - La abeja zumba DONDE ESTA: se oye mas fuerte cerca y del lado en que esta.
   - Clic en el mundo: una campana suena en ese lugar.
   - A la derecha de la mitad la musica cruza a la de accion (y vuelve).
   - El panel regula grupos enteros (efectos, musica, interfaz), aunque ya suenen.
  Novedades: fw_audio_set_group_volume, fw_sound_set_group,
  fw_sound_set_variation, fw_sound_set_max_voices, fw_sound_play_at,
  fw_voice_set_position, fw_audio_set_listener, fw_music_crossfade. }
program SonidoAvanzado;

uses SysUtils, fw;

const
  ANCHO = 960;
  MAX_CAMPANAS = 8;

var
  paso, zumbido, campana, click: FwSound;
  calma, accion: FwMusic;
  abeja: FwVoice;
  x, relojPasos, dt, mover, t, bx, by, mx, my, lx, ly, edad: Single;
  cx, cy, ct: array[0..MAX_CAMPANAS - 1] of Single;
  nc, i: LongInt;
  general, efectos, musica, interfaz: Single;
  oyenteMovil, movil: Boolean;

begin
  if not fw_init('18 - Sonido avanzado', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX);
  fw_set_clear_color(fw_rgb(16, 18, 28));

  paso := fw_sound_load('assets/paso.wav');
  zumbido := fw_sound_load('assets/zumbido.wav');
  campana := fw_sound_load('assets/campana.wav');
  click := fw_sound_load('assets/click.wav');
  calma := fw_music_load('assets/musica_calma.wav');
  accion := fw_music_load('assets/musica_accion.wav');
  if (paso = FW_NONE) or (zumbido = FW_NONE) or (campana = FW_NONE) or (click = FW_NONE)
     or (calma = FW_NONE) or (accion = FW_NONE) then
  begin
    WriteLn('Faltan sonidos: ', fw_last_error());
    fw_shutdown();
    Halt(1);
  end;
  fw_sound_set_variation(paso, 0.08, 0.2);      { cada paso suena un poco distinto }
  fw_sound_set_max_voices(paso, 3);
  fw_sound_set_group(click, FW_AUDIO_UI);
  fw_audio_set_hearing_range(260);

  fw_action_bind_key('izquierda', FW_KEY_LEFT);
  fw_action_bind_key('izquierda', FW_KEY_A);
  fw_action_bind_key('derecha', FW_KEY_RIGHT);
  fw_action_bind_key('derecha', FW_KEY_D);
  fw_camera_set_bounds(0, 0, ANCHO, 180);

  x := 120; relojPasos := 0; nc := 0;
  abeja := fw_sound_play_ex(zumbido, 0.8, 0, 1, FW_TRUE);   { en loop }
  general := 1; efectos := 1; musica := 0.7; interfaz := 1;
  oyenteMovil := True;

  while fw_frame() do
  begin
    dt := fw_delta();
    mover := fw_action_axis('izquierda', 'derecha');
    x := fw_clamp(x + mover * 90 * dt, 8, ANCHO - 8);
    relojPasos := relojPasos - dt;
    if (mover <> 0) and (relojPasos <= 0) then
    begin
      fw_sound_play_at(paso, x, 150);
      relojPasos := 0.28;
    end;

    { La abeja da vueltas en la zona de la derecha y el zumbido la sigue }
    t := fw_time();
    bx := 700 + Cos(t * 0.7) * 160; by := 80 + Sin(t * 1.4) * 30;
    fw_voice_set_position(abeja, bx, by);

    { Musica segun la zona: cruzar a la otra (si ya suena, no hace nada) }
    if x < ANCHO / 2 then fw_music_crossfade(calma, FW_TRUE, 1.5)
    else fw_music_crossfade(accion, FW_TRUE, 1.5);

    fw_camera_follow(x, 90, 6);
    mx := fw_screen_to_world_x(fw_mouse_x(), fw_mouse_y());
    my := fw_screen_to_world_y(fw_mouse_x(), fw_mouse_y());
    if fw_was_mouse_pressed(FW_MOUSE_LEFT) and not fw_ui_is_hovered() then
    begin
      fw_sound_play_at(campana, mx, my);
      if nc < MAX_CAMPANAS then begin i := nc; Inc(nc); end else i := 0;
      cx[i] := mx; cy[i] := my; ct[i] := t;
    end;

    { Mundo }
    fw_fill_rect(0, 0, ANCHO / 2, 180, fw_rgb(22, 34, 52));
    fw_fill_rect(ANCHO / 2, 0, ANCHO / 2, 180, fw_rgb(52, 24, 30));
    fw_fill_rect(0, 160, ANCHO, 20, fw_rgb(60, 64, 80));
    fw_draw_debug_text('zona calma', 200, 20, fw_rgb(120, 160, 220));
    fw_draw_debug_text('zona de accion', 640, 20, fw_rgb(230, 120, 120));
    if oyenteMovil then begin lx := fw_camera_x(); ly := fw_camera_y(); end
    else begin lx := ANCHO / 2; ly := 90; end;
    fw_draw_circle(lx, ly, 260, fw_rgba(255, 255, 255, 30));   { hasta donde se oye }
    fw_fill_circle(lx, ly, 2, FW_WHITE);
    for i := 0 to nc - 1 do
    begin
      edad := t - ct[i];
      if edad < 1.2 then
        fw_draw_circle(cx[i], cy[i], 4 + edad * 40, fw_rgba(255, 220, 120, Round(255 * (1 - edad / 1.2))));
    end;
    fw_fill_circle(bx, by, 5, fw_rgb(250, 210, 60));
    fw_fill_rect(bx - 2, by - 1, 4, 2, fw_rgb(30, 30, 30));
    fw_fill_rect(x - 5, 146, 10, 14, fw_rgb(120, 230, 150));

    { Panel: grupos enteros }
    fw_ui_begin('Volumen', 4, 4, 130);
    general := fw_ui_slider('General', general, 0, 1);
    efectos := fw_ui_slider('Efectos', efectos, 0, 1);
    musica := fw_ui_slider('Musica', musica, 0, 1);
    interfaz := fw_ui_slider('Interfaz', interfaz, 0, 1);
    movil := fw_ui_checkbox('Oyente movil', oyenteMovil);
    if fw_ui_button('Probar click') then fw_sound_play(click);
    fw_ui_end();
    fw_audio_set_master_volume(general);
    fw_audio_set_group_volume(FW_AUDIO_SFX, efectos);
    fw_audio_set_group_volume(FW_AUDIO_MUSIC, musica);
    fw_audio_set_group_volume(FW_AUDIO_UI, interfaz);
    if movil <> oyenteMovil then
    begin
      oyenteMovil := movil;
      fw_sound_play(click);
      if movil then fw_audio_listener_auto()        { sigue a la camara }
      else fw_audio_set_listener(ANCHO / 2, 90);    { fijo en el centro del mundo }
    end;
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
  end;

  fw_shutdown();
end.
