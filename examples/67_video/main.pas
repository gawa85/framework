{ Ejemplo 67 - Videos
  
  Arranca con una intro en video a pantalla completa (con bandas si no
  entra justo); Enter o Esc la saltean. Despues el mismo video se ve en una
  tele, y se puede pausar, adelantar, atrasar y hacer que se repita. El
  video es MPEG-1 (.mpg): assets/generar_video.py lo arma; uno propio se
  pasa con ffmpeg (ver third_party/pl_mpeg/README.md).
  
    Enter / Esc      saltear la intro
    Espacio          pausa / sigue
    Izq / Der        un segundo atras / adelante
    L                repetir si / no
    I                ver la intro otra vez
    Esc              salir
  
  Novedades: fw_video_load, fw_video_play, fw_video_update,
  fw_video_draw_fit, fw_video_draw, fw_video_pause, fw_video_seek,
  fw_video_set_loop, fw_video_finished, fw_video_time, fw_video_duration,
  fw_texture_update. }
program Videos;

uses SysUtils, fw;

const
  ANCHO       = 480;
  ALTO        = 270;
  TELE_X      = 112;
  TELE_Y      = 46;
  BARRA_ANCHO = 256;

var
  video: FwVideo;
  enLaIntro: Boolean = True;
  repetir: Boolean = False;

procedure EmpezarIntro;
begin
  enLaIntro := True;
  fw_video_set_loop(video, False);
  fw_video_stop(video);
  fw_video_play(video);
end;

procedure PasarALaTele;
begin
  enLaIntro := False;
  fw_video_set_loop(video, repetir);
  fw_video_stop(video);
  fw_video_play(video);
end;

procedure ManejarIntro;
var
  saltear: Boolean;
begin
  saltear := fw_was_key_pressed(FW_KEY_ENTER) or fw_was_key_pressed(FW_KEY_ESCAPE);
  if saltear or fw_video_finished(video) then
    PasarALaTele;
end;

procedure ManejarTele;
begin
  if fw_was_key_pressed(FW_KEY_ESCAPE) then
    fw_quit();
  if fw_was_key_pressed(FW_KEY_SPACE) then
  begin
    if fw_video_playing(video) then
      fw_video_pause(video)
    else
      fw_video_play(video);
  end;
  if fw_was_key_pressed(FW_KEY_LEFT) then
    fw_video_seek(video, fw_video_time(video) - 1);
  if fw_was_key_pressed(FW_KEY_RIGHT) then
    fw_video_seek(video, fw_video_time(video) + 1);
  if fw_was_key_pressed(FW_KEY_L) then
  begin
    repetir := not repetir;
    fw_video_set_loop(video, repetir);
  end;
  if fw_was_key_pressed(FW_KEY_I) then
    EmpezarIntro;
end;

procedure DibujarTele;
var
  avance: Double;
  lleno: LongInt;
  estado, siNo: String;
begin
  fw_clear(fw_rgb(34, 30, 28));
  fw_fill_rect(TELE_X - 14, TELE_Y - 12, 256 + 28, 144 + 40, fw_rgb(70, 52, 40));
  fw_fill_rect(TELE_X - 4, TELE_Y - 4, 256 + 8, 144 + 8, fw_rgb(10, 10, 10));
  fw_video_draw(video, TELE_X, TELE_Y, 0, 0);

  { la barra de avance: lo que va del video }
  avance := Double(fw_video_time(video)) / Double(fw_video_duration(video));
  if avance > 1 then
    avance := 1;
  lleno := Trunc(BARRA_ANCHO * avance);
  fw_fill_rect(TELE_X, TELE_Y + 152, BARRA_ANCHO, 6, fw_rgb(20, 16, 14));
  fw_fill_rect(TELE_X, TELE_Y + 152, lleno, 6, fw_rgb(200, 60, 50));

  if fw_video_playing(video) then
    estado := 'andando'
  else
    estado := 'en pausa';
  if fw_video_finished(video) then
    estado := 'termino';
  if repetir then
    siNo := 'si'
  else
    siNo := 'no';
  fw_draw_debug_text(Format('%.2f / %.2f s   cuadro %d   %s   repetir: %s',
                     [fw_video_time(video), fw_video_duration(video), fw_video_frame(video),
                      estado, siNo]), 20, 228, fw_rgb(230, 220, 200));
  fw_draw_debug_text('Espacio pausa  Izq/Der saltar  L repetir  I intro', 20, 246,
                     fw_rgb(150, 140, 130));
end;

begin
  if not fw_init('67 - Videos', ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(ANCHO, ALTO, FW_SCALE_LETTERBOX);
  video := fw_video_load('assets/intro.mpg');
  if video = 0 then
  begin
    WriteLn('No se pudo abrir el video: ', fw_last_error());
    fw_shutdown();
    Halt(1);
  end;
  EmpezarIntro;

  while fw_frame() do
  begin
    if enLaIntro then
      ManejarIntro
    else
      ManejarTele;
    fw_video_update(video, fw_delta());

    if enLaIntro then
    begin
      fw_clear(fw_rgb(0, 0, 0));
      fw_video_draw_fit(video, 0, 0, ANCHO, ALTO);
      fw_draw_debug_text('Enter: saltear', ANCHO - 120, ALTO - 12, fw_rgb(120, 120, 120));
    end
    else
      DibujarTele;
  end;

  fw_shutdown();
end.
