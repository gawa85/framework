{ Ejemplo 08 - Guardar el record

  "Atrapa la estrella": hay que hacer click en la estrella la mayor cantidad
  de veces posible en 15 segundos. El mejor puntaje se guarda en un archivo
  y sobrevive a cerrar el juego.

    Click             atrapar la estrella
    Espacio / click   jugar otra ronda (al terminar)

  Novedades: fw_save_path (carpeta del usuario para guardar datos),
  fw_file_read_text / fw_file_write_text, fw_random_float. }
program GuardarRecord;

uses SysUtils, fw;

const
  DURACION = 15.0;    { segundos de cada ronda }
  RADIO    = 10;      { de la estrella, en pixeles logicos }

var
  archivo: UTF8String;                { donde se guarda el record }
  puntaje_record: LongInt = 0;        { el mejor puntaje de todas las partidas }
  estrella_x: Single = 160;
  estrella_y: Single = 90;
  restante: Single = DURACION;        { segundos que le quedan a la ronda }
  puntos: LongInt = 0;
  jugando: Boolean = True;            { False: se muestra el resultado }
  nuevo_record: Boolean = False;      { la ultima ronda supero al record }

procedure CargarRecord;
begin
  { Windows: C:\Users\<usuario>\AppData\Roaming\fw-ejemplos\08_record\record.txt }
  archivo := fw_save_path('fw-ejemplos', '08_record') + 'record.txt';
  if fw_file_exists(archivo) then
    puntaje_record := StrToIntDef(Trim(fw_file_read_text(archivo)), 0)
  else
    puntaje_record := 0;
end;

procedure GuardarRecord;
begin
  fw_file_write_text(archivo, IntToStr(puntaje_record));
end;

procedure EmpezarRonda;
begin
  jugando := True;
  puntos := 0;
  restante := DURACION;
end;

procedure TerminarRonda;
begin
  jugando := False;
  nuevo_record := puntos > puntaje_record;
  if nuevo_record then
  begin
    puntaje_record := puntos;
    GuardarRecord;
  end;
end;

procedure JugarRonda(tiempo: Single);
var
  atrapada: Boolean;
  radio_actual, segundos: Single;
begin
  restante := restante - fw_delta();

  { RADIO + 2: el tamano mas grande que llega a tener al latir }
  atrapada := fw_was_mouse_pressed(FW_MOUSE_LEFT) and
              fw_circles_overlap(fw_mouse_x(), fw_mouse_y(), 0,
                                 estrella_x, estrella_y, RADIO + 2);
  if atrapada then
  begin
    Inc(puntos);
    estrella_x := fw_random_float(20, 300);      { salta a otro lugar }
    estrella_y := fw_random_float(30, 160);
  end;
  if restante <= 0 then
    TerminarRonda;

  radio_actual := RADIO + 2 * Sin(tiempo * 8);   { late }
  fw_fill_circle(estrella_x, estrella_y, radio_actual, FW_YELLOW);

  if restante > 0 then                           { sin negativos }
    segundos := restante
  else
    segundos := 0;
  fw_draw_debug_text(Format('Puntos: %d   Tiempo: %.1f', [puntos, segundos]), 4, 4, FW_WHITE);
end;

procedure MostrarResultado(tiempo: Single);
var color: FwColor;
begin
  fw_draw_text_aligned(FW_NONE, 'Fin de la ronda', 160, 60, FW_ALIGN_CENTER, FW_WHITE);
  fw_draw_text_aligned(FW_NONE, Format('Puntos: %d', [puntos]), 160, 80,
                       FW_ALIGN_CENTER, FW_YELLOW);
  if nuevo_record then
  begin
    color := fw_hsv(tiempo * 200, 0.7, 1, 1);     { cambia rapido de color }
    fw_draw_text_aligned(FW_NONE, 'Nuevo record!', 160, 96, FW_ALIGN_CENTER, color);
  end;
  fw_draw_text_aligned(FW_NONE, 'Espacio o click: otra vez', 160, 130, FW_ALIGN_CENTER, FW_GRAY);

  if fw_was_key_pressed(FW_KEY_SPACE) or fw_was_mouse_pressed(FW_MOUSE_LEFT) then
    EmpezarRonda;
end;

var
  tiempo: Single;

begin
  if not fw_init('08 - Guardar el record', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX);
  fw_set_clear_color(fw_rgb(16, 20, 36));
  fw_random_seed(LongWord(Trunc(fw_time() * 1000000)));    { otro azar en cada partida }
  CargarRecord;

  while fw_frame() do
  begin
    tiempo := fw_time();
    if jugando then
      JugarRonda(tiempo)
    else
      MostrarResultado(tiempo);

    { el record se ve siempre, arriba a la derecha }
    fw_draw_text_aligned(FW_NONE, 'Record: ' + IntToStr(puntaje_record), 316, 4,
                         FW_ALIGN_RIGHT, FW_ORANGE);
  end;

  fw_shutdown();
end.
