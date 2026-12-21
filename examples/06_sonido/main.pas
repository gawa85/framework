{ Ejemplo 06 - Sonido: efectos y musica

  El juego de las monedas (ejemplo 05) ahora suena: cada moneda hace "bling"
  con un tono al azar y se escucha del lado donde esta; de fondo hay musica
  en loop, que entra de a poco.

    Flechas / WASD / stick   mover al slime
    M                        pausar o seguir la musica
    + / -                    subir o bajar el volumen general

  Sin placa de sonido el juego funciona igual, en silencio.

  Novedades: fw_sound_load, fw_sound_play_ex (volumen, paneo, tono),
  fw_music_load/play/pause/resume, fw_audio_set_master_volume, fw_random_float. }
program Sonido;

uses SysUtils, fw;

const
  MONEDAS             = 6;
  TAM                 = 16;    { lado de cada imagen, en pixeles }
  MEDIO               = 8;     { mitad de TAM: del borde al centro }
  VELOCIDAD           = 90;    { del slime, en pixeles por segundo }
  RADIO_SLIME         = 7;     { para ver si toca una moneda }
  RADIO_MONEDA        = 6;
  CUADROS_POR_SEGUNDO = 8;     { de la animacion del slime }
  PASO_VOLUMEN        = 0.1;   { lo que cambia el volumen con + o - }

  { donde esta cada moneda (su esquina de arriba a la izquierda) }
  MONEDA_X: array[0..MONEDAS - 1] of Single = (40, 120, 200, 280, 80, 240);
  MONEDA_Y: array[0..MONEDAS - 1] of Single = (40, 30, 50, 40, 140, 130);

var
  imagen_slime: FwTexture;          { tira de 4 cuadros de 16x16 }
  imagen_moneda: FwTexture;
  imagen_piso: FwTexture;
  sonido_moneda: FwSound;           { el "bling" }
  musica: FwMusic;
  x: Single = 152;                  { posicion del slime }
  y: Single = 90;
  volteo: LongInt = FW_FLIP_NONE;   { FW_FLIP_H cuando mira a la izquierda }
  visible: array[0..MONEDAS - 1] of Boolean;
  juntadas: LongInt = 0;            { monedas juntadas en total }
  musica_pausada: Boolean = False;

function CargarArchivos: Boolean;
begin
  imagen_slime  := fw_texture_load('assets/slime.png');
  imagen_moneda := fw_texture_load('assets/moneda.png');
  imagen_piso   := fw_texture_load('assets/piso.png');
  sonido_moneda := fw_sound_load('assets/moneda.wav');
  musica        := fw_music_load('assets/musica.wav');
  Result := (imagen_slime <> FW_NONE) and (imagen_moneda <> FW_NONE) and
            (imagen_piso <> FW_NONE) and (sonido_moneda <> FW_NONE) and (musica <> FW_NONE);
end;

procedure AtenderTeclasDeAudio;
var
  subir, bajar: Boolean;
  volumen: Single;
begin
  if fw_was_key_pressed(FW_KEY_M) then
  begin
    musica_pausada := not musica_pausada;
    if musica_pausada then
      fw_music_pause()
    else
      fw_music_resume();
  end;

  { el "+" del teclado principal comparte la tecla con el "=" }
  subir := fw_was_key_pressed(FW_KEY_KP_PLUS) or fw_was_key_pressed(FW_KEY_EQUALS);
  bajar := fw_was_key_pressed(FW_KEY_KP_MINUS) or fw_was_key_pressed(FW_KEY_MINUS);
  volumen := fw_audio_master_volume();
  if subir then
    fw_audio_set_master_volume(volumen + PASO_VOLUMEN);
  if bajar then
    fw_audio_set_master_volume(volumen - PASO_VOLUMEN);
end;

{ Igual que en el ejemplo 05. }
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

{ Cada moneda juntada suena con un tono distinto y del lado donde esta. }
procedure JuntarMonedas;
var
  i: LongInt;
  centro_x, centro_y, paneo, tono: Single;
begin
  for i := 0 to MONEDAS - 1 do
  begin
    if not visible[i] then
      Continue;
    centro_x := MONEDA_X[i] + MEDIO;
    centro_y := MONEDA_Y[i] + MEDIO;
    if fw_circles_overlap(x + MEDIO, y + MEDIO, RADIO_SLIME,
                          centro_x, centro_y, RADIO_MONEDA) then
    begin
      visible[i] := False;
      Inc(juntadas);
      { paneo: de -1 (izquierda) a +1 (derecha) }
      paneo := centro_x / fw_screen_width() * 2 - 1;
      tono := fw_random_float(0.9, 1.2);
      fw_sound_play_ex(sonido_moneda, 0.8, paneo, tono, FW_FALSE);
    end;
  end;
end;

{ Ronda completa: un bling mas agudo de festejo y vuelven todas. }
procedure ReponerMonedas;
var i, quedan: LongInt;
begin
  quedan := 0;
  for i := 0 to MONEDAS - 1 do
    if visible[i] then
      Inc(quedan);
  if quedan > 0 then
    Exit;
  fw_sound_play_ex(sonido_moneda, 1.0, 0, 1.5, FW_FALSE);
  for i := 0 to MONEDAS - 1 do
    visible[i] := True;
end;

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

{ Aca solo giran, sobre su centro. }
procedure DibujarMonedas(tiempo: Single);
var
  i: LongInt;
  angulo: Single;
begin
  for i := 0 to MONEDAS - 1 do
  begin
    if not visible[i] then
      Continue;
    angulo := tiempo * 90 + i * 30;      { grados }
    fw_draw_texture_ex(imagen_moneda, 0, 0, 0, 0,
                       MONEDA_X[i], MONEDA_Y[i], TAM, TAM,
                       MEDIO, MEDIO, angulo,
                       FW_FLIP_NONE, FW_WHITE);
  end;
end;

procedure DibujarInterfaz;
var
  volumen: LongInt;
  estado_musica: AnsiString;
begin
  volumen := Round(fw_audio_master_volume() * 100);    { en porcentaje }
  if musica_pausada then
    estado_musica := 'pausa'
  else
    estado_musica := 'on';
  fw_draw_debug_text(Format('Monedas: %d   Volumen: %d%%   Musica: %s',
                            [juntadas, volumen, estado_musica]), 4, 4, FW_WHITE);
  fw_draw_debug_text('M: musica   +/-: volumen', 4, 170, FW_GRAY);
end;

var
  i: LongInt;
  tiempo: Single;
  cuadro: LongInt;

begin
  if not fw_init('06 - Sonido', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX);
  if not CargarArchivos then
  begin
    WriteLn('Faltan archivos: ', fw_last_error());
    fw_shutdown();
    Halt(1);
  end;
  for i := 0 to MONEDAS - 1 do
    visible[i] := True;

  fw_music_set_volume(0.5);
  fw_music_play(musica, FW_TRUE, 2.0);         { en loop, entra en 2 segundos }

  while fw_frame() do
  begin
    { entrada }
    AtenderTeclasDeAudio;

    { logica }
    MoverSlime;
    JuntarMonedas;

    { dibujo }
    DibujarPiso;
    tiempo := fw_time();
    DibujarMonedas(tiempo);
    ReponerMonedas;         { las repuestas se ven desde el frame que viene }
    cuadro := Trunc(tiempo * CUADROS_POR_SEGUNDO);
    fw_draw_frame(imagen_slime, TAM, TAM, cuadro, x, y, volteo);

    { interfaz }
    DibujarInterfaz;
  end;

  fw_shutdown();
end.
