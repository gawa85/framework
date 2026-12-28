{ Ejemplo 52 - Partidas guardadas en ranuras

  Junta las monedas y guarda cuando quieras en una de tres ranuras. A la
  derecha esta cada ranura con su ficha: nombre, fecha y tiempo jugado. Al
  abrir el ejemplo sigue solo desde la partida mas nueva. Las partidas
  quedan en la carpeta del usuario (fw_save_path), no junto al programa.

    WASD       caminar
    1 2 3      elegir ranura
    G          guardar en la ranura          C   cargar
    B          borrar la ranura              N   partida nueva
    P          pausa (el reloj de juego no cuenta)
    Esc        salir

  Novedades: fw_savegame_set_folder, fw_savegame_set_version,
  fw_savegame_write, fw_savegame_read, fw_savegame_exists,
  fw_savegame_delete, fw_savegame_latest, fw_savegame_label,
  fw_savegame_date, fw_savegame_playtime, fw_savegame_version,
  fw_savegame_clock, fw_savegame_set_clock, fw_savegame_pause,
  fw_format_time. }
program Partidas;

uses SysUtils, fw;

const
  ANCHO_PANTALLA  = 640;
  ALTO_PANTALLA   = 360;
  SALA            = 340;      { lado de la sala donde se camina }
  RANURAS         = 3;
  MONEDAS         = 8;
  VELOCIDAD       = 140.0;
  VERSION_PARTIDA = 1;        { si cambia lo que se guarda, se sube }
  MONEDA_X: array[0..MONEDAS - 1] of Single = (60, 280, 170, 40, 300, 120, 230, 190);
  MONEDA_Y: array[0..MONEDAS - 1] of Single = (50, 60, 120, 230, 250, 300, 190, 40);

var
  letra: FwFont;
  heroeX, heroeY: Single;
  tomada: array[0..MONEDAS - 1] of Boolean;
  ranura: LongInt = 1;
  enPausa: Boolean = False;
  aviso: String = '';
  tiempoAviso: Single = 0;
  ultima: LongInt;
  dt: Single;

procedure Avisar(const texto: String);
begin
  aviso := texto;
  tiempoAviso := 2;
end;

function MonedasJuntadas: LongInt;
var
  i: LongInt;
begin
  Result := 0;
  for i := 0 to MONEDAS - 1 do
    if tomada[i] then
      Inc(Result);
end;

procedure PartidaNueva;
var
  i: LongInt;
begin
  heroeX := SALA / 2;
  heroeY := SALA / 2;
  for i := 0 to MONEDAS - 1 do
    tomada[i] := False;
  fw_savegame_set_clock(0);
end;

{ Todo lo que hace falta para seguir jugando va a un FwData }
procedure Guardar;
var
  datos: FwData;
  i: LongInt;
  nombre: String;
begin
  datos := fw_data_create();
  fw_data_set_number(datos, 'heroe.x', heroeX);
  fw_data_set_number(datos, 'heroe.y', heroeY);
  for i := 0 to MONEDAS - 1 do
    fw_data_set_bool(datos, Format('monedas.m%d', [i]), tomada[i]);
  nombre := Format('Monedas: %d de %d', [MonedasJuntadas, MONEDAS]);
  if fw_savegame_write(ranura, datos, nombre) then
    Avisar('Guardado')
  else
    Avisar(fw_last_error());
  fw_data_free(datos);
end;

procedure Cargar(cual: LongInt);
var
  datos: FwData;
  i: LongInt;
begin
  datos := fw_savegame_read(cual);    { el reloj de juego sigue desde ahi }
  if datos = 0 then
  begin
    Avisar('No hay nada en esa ranura');
    Exit;
  end;
  heroeX := fw_data_get_number(datos, 'heroe.x', SALA / 2);
  heroeY := fw_data_get_number(datos, 'heroe.y', SALA / 2);
  for i := 0 to MONEDAS - 1 do
    tomada[i] := fw_data_get_bool(datos, Format('monedas.m%d', [i]), False);
  fw_data_free(datos);
  ranura := cual;
  Avisar('Cargada');
end;

procedure MoverHeroe(dt: Single);
var
  dx, dy: Single;
  i: LongInt;
begin
  dx := 0;
  dy := 0;
  if fw_is_key_down(FW_KEY_A) then dx := dx - 1;
  if fw_is_key_down(FW_KEY_D) then dx := dx + 1;
  if fw_is_key_down(FW_KEY_W) then dy := dy - 1;
  if fw_is_key_down(FW_KEY_S) then dy := dy + 1;
  heroeX := fw_clamp(heroeX + dx * VELOCIDAD * dt, 10, SALA - 10);
  heroeY := fw_clamp(heroeY + dy * VELOCIDAD * dt, 10, SALA - 10);
  for i := 0 to MONEDAS - 1 do
    if (not tomada[i]) and (fw_distance(heroeX, heroeY, MONEDA_X[i], MONEDA_Y[i]) < 16) then
      tomada[i] := True;
end;

procedure LeerTeclas;
begin
  if fw_was_key_pressed(FW_KEY_1) then ranura := 1;
  if fw_was_key_pressed(FW_KEY_2) then ranura := 2;
  if fw_was_key_pressed(FW_KEY_3) then ranura := 3;
  if fw_was_key_pressed(FW_KEY_G) then
    Guardar;
  if fw_was_key_pressed(FW_KEY_C) then
    Cargar(ranura);
  if fw_was_key_pressed(FW_KEY_B) and fw_savegame_delete(ranura) then
    Avisar('Ranura borrada');
  if fw_was_key_pressed(FW_KEY_N) then
  begin
    PartidaNueva;
    Avisar('Partida nueva');
  end;
  if fw_was_key_pressed(FW_KEY_P) then
  begin
    enPausa := not enPausa;
    fw_savegame_pause(enPausa);
  end;
end;

procedure DibujarSala;
var
  i: LongInt;
begin
  fw_fill_rect(10, 10, SALA, SALA, fw_rgb(40, 44, 56));
  for i := 0 to MONEDAS - 1 do
    if not tomada[i] then
      fw_fill_circle(10 + MONEDA_X[i], 10 + MONEDA_Y[i], 7, fw_rgb(240, 200, 60));
  fw_fill_circle(10 + heroeX, 10 + heroeY, 10, fw_rgb(120, 200, 255));
end;

{ Una ficha por ranura: se leen sin cargar la partida entera }
procedure DibujarRanuras;
var
  x, y: Single;
  i, masNueva: LongInt;
  borde: FwColor;
  titulo, linea: String;
begin
  x := SALA + 30;
  masNueva := fw_savegame_latest(RANURAS);
  for i := 1 to RANURAS do
  begin
    y := 20 + (i - 1) * 80;
    if i = ranura then borde := fw_rgb(120, 200, 255) else borde := fw_rgb(70, 74, 90);
    fw_draw_rect(x, y, 250, 70, borde);
    titulo := Format('Ranura %d', [i]);
    if i = masNueva then
      titulo := titulo + '  (la mas nueva)';
    fw_draw_text(letra, titulo, x + 10, y + 6, borde);
    if not fw_savegame_exists(i) then
    begin
      fw_draw_text(letra, 'vacia', x + 10, y + 28, fw_rgb(90, 90, 100));
      Continue;
    end;
    linea := String(fw_savegame_date(i)) + '   jugado ' +
             String(fw_format_time(fw_savegame_playtime(i)));
    fw_draw_text(letra, fw_savegame_label(i), x + 10, y + 26, FW_WHITE);
    fw_draw_text(letra, linea, x + 10, y + 46, fw_rgb(160, 160, 170));
  end;
end;

procedure DibujarEstado;
var
  linea: String;
begin
  linea := Format('Monedas %d/%d   reloj %s',
                  [MonedasJuntadas, MONEDAS, String(fw_format_time(fw_savegame_clock()))]);
  if enPausa then
    linea := linea + '  (pausa)';
  fw_draw_text(letra, linea, SALA + 30, 270, FW_WHITE);
  fw_draw_text(letra, '1-3 ranura  G guardar  C cargar', SALA + 30, 300, fw_rgb(130, 130, 140));
  fw_draw_text(letra, 'B borrar  N nueva  P pausa', SALA + 30, 320, fw_rgb(130, 130, 140));
  if tiempoAviso > 0 then
    fw_draw_text(letra, aviso, 20, 20, fw_rgb(255, 230, 160));
end;

begin
  if not fw_init('52 - Partidas guardadas', ANCHO_PANTALLA, ALTO_PANTALLA, 0) then
    Halt(1);
  letra := fw_font_load('assets/DejaVuSans.ttf', 15);
  fw_savegame_set_folder(fw_save_path('fw-ejemplos', '52_partidas'));
  fw_savegame_set_version(VERSION_PARTIDA);

  { seguir desde la mas nueva, si hay }
  PartidaNueva;
  ultima := fw_savegame_latest(RANURAS);
  if ultima > 0 then
    Cargar(ultima);

  while fw_frame() do
  begin
    dt := fw_delta();
    if fw_was_key_pressed(FW_KEY_ESCAPE) then
      fw_quit();
    LeerTeclas;
    if not enPausa then
      MoverHeroe(dt);
    tiempoAviso := tiempoAviso - dt;

    fw_clear(fw_rgb(20, 22, 28));
    DibujarSala;
    DibujarRanuras;
    DibujarEstado;
  end;

  fw_shutdown();
end.
