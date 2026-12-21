{ Ejemplo 08 - Guardar el record
  "Atrapa la estrella": hace click en la estrella la mayor cantidad de
  veces posible en 15 segundos. El mejor puntaje se guarda en un archivo
  y sobrevive a cerrar el juego.
  Novedades: fw_save_path (carpeta del usuario para guardar datos),
  fw_file_read_text / fw_file_write_text, fw_random_float. }
program GuardarRecord;

uses SysUtils, fw;

const
  DURACION = 15.0;

var
  archivo: UTF8String;
  sx, sy, radio, restante, t, resto: Single;
  record_, puntos: LongInt;          { "record" es palabra reservada en Pascal }
  jugando, nuevo_record: Boolean;

begin
  if not fw_init('08 - Guardar el record', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);

  fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX);
  fw_set_clear_color(fw_rgb(16, 20, 36));
  fw_random_seed(LongWord(Trunc(fw_time() * 1000000)));

  { Windows: C:\Users\<usuario>\AppData\Roaming\fw-ejemplos\08_record\record.txt }
  archivo := fw_save_path('fw-ejemplos', '08_record') + 'record.txt';
  if fw_file_exists(archivo) then
    record_ := StrToIntDef(Trim(fw_file_read_text(archivo)), 0)
  else
    record_ := 0;

  sx := 160; sy := 90; radio := 10;
  restante := DURACION;
  puntos := 0; jugando := True; nuevo_record := False;

  while fw_frame() do
  begin
    t := fw_time();

    if jugando then
    begin
      restante := restante - fw_delta();
      if fw_was_mouse_pressed(FW_MOUSE_LEFT) and
         fw_circles_overlap(fw_mouse_x(), fw_mouse_y(), 0, sx, sy, radio + 2) then
      begin
        Inc(puntos);
        sx := fw_random_float(20, 300);         { nueva posicion al azar }
        sy := fw_random_float(30, 160);
      end;
      if restante <= 0 then                     { fin de la ronda }
      begin
        jugando := False;
        nuevo_record := puntos > record_;
        if nuevo_record then
        begin
          record_ := puntos;
          fw_file_write_text(archivo, IntToStr(record_));
        end;
      end;
      fw_fill_circle(sx, sy, radio + 2 * Sin(t * 8), FW_YELLOW);
      if restante > 0 then resto := restante else resto := 0;
      fw_draw_debug_text(Format('Puntos: %d   Tiempo: %.1f', [puntos, resto]), 4, 4, FW_WHITE);
    end
    else
    begin
      fw_draw_text_aligned(FW_NONE, 'Fin de la ronda', 160, 60, FW_ALIGN_CENTER, FW_WHITE);
      fw_draw_text_aligned(FW_NONE, Format('Puntos: %d', [puntos]), 160, 80, FW_ALIGN_CENTER, FW_YELLOW);
      if nuevo_record then
        fw_draw_text_aligned(FW_NONE, 'Nuevo record!', 160, 96, FW_ALIGN_CENTER, fw_hsv(t * 200, 0.7, 1, 1));
      fw_draw_text_aligned(FW_NONE, 'Espacio o click: otra vez', 160, 130, FW_ALIGN_CENTER, FW_GRAY);
      if fw_was_key_pressed(FW_KEY_SPACE) or fw_was_mouse_pressed(FW_MOUSE_LEFT) then
      begin
        jugando := True;
        puntos := 0;
        restante := DURACION;
      end;
    end;
    fw_draw_text_aligned(FW_NONE, Format('Record: %d', [record_]), 316, 4, FW_ALIGN_RIGHT, FW_ORANGE);
  end;

  fw_shutdown();
end.
