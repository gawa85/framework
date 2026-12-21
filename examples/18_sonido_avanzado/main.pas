{ Ejemplo 18 - Sonido avanzado

  Un caminante recorre un mundo con dos zonas, una calma y una de accion,
  mientras una abeja da vueltas zumbando del lado derecho.

    Flechas / A D   caminar (cada paso suena un poco distinto)
    Click           una campana suena en ese lugar del mundo
    Panel           volumen de cada grupo y oyente movil o fijo

  El sonido tiene lugar en el mundo: la abeja se oye mas fuerte cerca y del
  lado en que esta. Al pasar la mitad, la musica cruza a la de accion (y
  vuelve). El panel regula grupos enteros (efectos, musica, interfaz),
  aunque ya esten sonando.

  Novedades: fw_audio_set_group_volume, fw_sound_set_group,
  fw_sound_set_variation, fw_sound_set_max_voices, fw_sound_play_at,
  fw_voice_set_position, fw_audio_set_listener, fw_music_crossfade. }
program SonidoAvanzado;

uses SysUtils, fw;

const
  ANCHO_MUNDO   = 960;       { pixeles; en pantalla entran 320 }
  ALTO_MUNDO    = 180;
  VELOCIDAD     = 90;        { pixeles por segundo }
  ENTRE_PASOS   = 0.28;      { segundos entre un paso y el siguiente }
  ALCANCE_OIDO  = 260;       { pixeles: mas lejos no se oye }
  MAX_CAMPANAS  = 8;
  DURACION_ONDA = 1.2;       { segundos que se ve la onda de una campana }

type
  TCampana = record
    x, y: Single;
    inicio: Single;          { fw_time() del momento en que sono }
  end;

var
  paso: FwSound;
  zumbido: FwSound;
  campana: FwSound;
  click: FwSound;
  calma: FwMusic;
  accion: FwMusic;
  abeja: FwVoice;                          { el zumbido que esta sonando }
  ahora: Single;                           { fw_time() de este frame }
  caminanteX: Single = 120;
  relojPasos: Single = 0;                  { cuanto falta para el proximo paso }
  abejaX, abejaY: Single;
  campanas: array[0..MAX_CAMPANAS - 1] of TCampana;   { las ultimas que sonaron, para dibujarlas }
  cantidadCampanas: LongInt = 0;
  volumenGeneral: Single = 1;
  volumenEfectos: Single = 1;
  volumenMusica: Single = 0.7;
  volumenInterfaz: Single = 1;
  oyenteMovil: Boolean = True;             { sigue a la camara o queda fijo }
  dt, mouseX, mouseY: Single;

function CargarSonidos: Boolean;
begin
  paso := fw_sound_load('assets/paso.wav');
  zumbido := fw_sound_load('assets/zumbido.wav');
  campana := fw_sound_load('assets/campana.wav');
  click := fw_sound_load('assets/click.wav');
  calma := fw_music_load('assets/musica_calma.wav');
  accion := fw_music_load('assets/musica_accion.wav');
  Result := (paso <> FW_NONE) and (zumbido <> FW_NONE) and (campana <> FW_NONE)
            and (click <> FW_NONE) and (calma <> FW_NONE) and (accion <> FW_NONE);
end;

procedure PrepararSonidos;
begin
  fw_sound_set_variation(paso, 0.08, 0.2);      { cada paso suena un poco distinto }
  fw_sound_set_max_voices(paso, 3);
  fw_sound_set_group(click, FW_AUDIO_UI);
  fw_audio_set_hearing_range(ALCANCE_OIDO);
end;

procedure PrepararTeclas;
begin
  fw_action_bind_key('izquierda', FW_KEY_LEFT);
  fw_action_bind_key('izquierda', FW_KEY_A);
  fw_action_bind_key('derecha', FW_KEY_RIGHT);
  fw_action_bind_key('derecha', FW_KEY_D);
end;

{ Los pasos suenan donde esta el caminante, no en el centro de la pantalla. }
procedure Caminar(dt: Single);
var direccion: Single;
begin
  direccion := fw_action_axis('izquierda', 'derecha');
  caminanteX := fw_clamp(caminanteX + direccion * VELOCIDAD * dt, 8, ANCHO_MUNDO - 8);

  relojPasos := relojPasos - dt;
  if (direccion <> 0) and (relojPasos <= 0) then
  begin
    fw_sound_play_at(paso, caminanteX, 150);
    relojPasos := ENTRE_PASOS;
  end;
end;

{ La abeja da vueltas en la zona de la derecha y el zumbido la sigue. }
procedure MoverAbeja;
begin
  abejaX := 700 + Cos(ahora * 0.7) * 160;
  abejaY := 80 + Sin(ahora * 1.4) * 30;
  fw_voice_set_position(abeja, abejaX, abejaY);
end;

{ Si la musica pedida ya suena, fw_music_crossfade no hace nada. }
procedure ElegirMusica;
begin
  if caminanteX < ANCHO_MUNDO / 2 then
    fw_music_crossfade(calma, FW_TRUE, 1.5)
  else
    fw_music_crossfade(accion, FW_TRUE, 1.5);
end;

{ Con la lista llena, la nueva ocupa el primer lugar. }
procedure TocarCampana(x, y: Single);
var lugar: LongInt;
begin
  fw_sound_play_at(campana, x, y);

  lugar := 0;
  if cantidadCampanas < MAX_CAMPANAS then
  begin
    lugar := cantidadCampanas;
    Inc(cantidadCampanas);
  end;
  campanas[lugar].x := x;
  campanas[lugar].y := y;
  campanas[lugar].inicio := ahora;
end;

procedure DibujarOyente;
var oyenteX, oyenteY: Single;
begin
  oyenteX := ANCHO_MUNDO / 2;                   { fijo: el centro del mundo }
  oyenteY := 90;
  if oyenteMovil then
  begin
    oyenteX := fw_camera_x();
    oyenteY := fw_camera_y();
  end;
  fw_draw_circle(oyenteX, oyenteY, ALCANCE_OIDO, fw_rgba(255, 255, 255, 30));
  fw_fill_circle(oyenteX, oyenteY, 2, FW_WHITE);
end;

{ Cada campana deja una onda que crece y se apaga. }
procedure DibujarCampanas;
var
  i, opacidad: LongInt;
  edad, radio: Single;
begin
  for i := 0 to cantidadCampanas - 1 do
  begin
    edad := ahora - campanas[i].inicio;
    if edad >= DURACION_ONDA then Continue;
    radio := 4 + edad * 40;
    opacidad := Round(255 * (1 - edad / DURACION_ONDA));
    fw_draw_circle(campanas[i].x, campanas[i].y, radio, fw_rgba(255, 220, 120, opacidad));
  end;
end;

procedure DibujarMundo;
begin
  fw_fill_rect(0, 0, ANCHO_MUNDO / 2, ALTO_MUNDO, fw_rgb(22, 34, 52));
  fw_fill_rect(ANCHO_MUNDO / 2, 0, ANCHO_MUNDO / 2, ALTO_MUNDO, fw_rgb(52, 24, 30));
  fw_fill_rect(0, 160, ANCHO_MUNDO, 20, fw_rgb(60, 64, 80));
  fw_draw_debug_text('zona calma', 200, 20, fw_rgb(120, 160, 220));
  fw_draw_debug_text('zona de accion', 640, 20, fw_rgb(230, 120, 120));

  DibujarOyente;
  DibujarCampanas;

  { la abeja y el caminante }
  fw_fill_circle(abejaX, abejaY, 5, fw_rgb(250, 210, 60));
  fw_fill_rect(abejaX - 2, abejaY - 1, 4, 2, fw_rgb(30, 30, 30));
  fw_fill_rect(caminanteX - 5, 146, 10, 14, fw_rgb(120, 230, 150));
end;

procedure CambiarOyente(movil: Boolean);
begin
  oyenteMovil := movil;
  fw_sound_play(click);
  if movil then
    fw_audio_listener_auto()                    { sigue a la camara }
  else
    fw_audio_set_listener(ANCHO_MUNDO / 2, 90); { fijo en el centro del mundo }
end;

{ El panel regula grupos enteros, aunque ya esten sonando. }
procedure DibujarPanel;
var movil: Boolean;
begin
  fw_ui_begin('Volumen', 4, 4, 130);
  volumenGeneral := fw_ui_slider('General', volumenGeneral, 0, 1);
  volumenEfectos := fw_ui_slider('Efectos', volumenEfectos, 0, 1);
  volumenMusica := fw_ui_slider('Musica', volumenMusica, 0, 1);
  volumenInterfaz := fw_ui_slider('Interfaz', volumenInterfaz, 0, 1);
  movil := fw_ui_checkbox('Oyente movil', oyenteMovil);
  if fw_ui_button('Probar click') then
    fw_sound_play(click);
  fw_ui_end();

  fw_audio_set_master_volume(volumenGeneral);
  fw_audio_set_group_volume(FW_AUDIO_SFX, volumenEfectos);
  fw_audio_set_group_volume(FW_AUDIO_MUSIC, volumenMusica);
  fw_audio_set_group_volume(FW_AUDIO_UI, volumenInterfaz);
  if movil <> oyenteMovil then
    CambiarOyente(movil);
end;

begin
  if not fw_init('18 - Sonido avanzado', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX);
  fw_set_clear_color(fw_rgb(16, 18, 28));

  if not CargarSonidos then
  begin
    WriteLn('Faltan sonidos: ', fw_last_error());
    fw_shutdown();
    Halt(1);
  end;
  PrepararSonidos;
  PrepararTeclas;
  fw_camera_set_bounds(0, 0, ANCHO_MUNDO, ALTO_MUNDO);
  abeja := fw_sound_play_ex(zumbido, 0.8, 0, 1, FW_TRUE);     { en loop }

  while fw_frame() do
  begin
    dt := fw_delta();
    ahora := fw_time();

    { logica }
    Caminar(dt);
    MoverAbeja;
    ElegirMusica;
    fw_camera_follow(caminanteX, 90, 6);

    { entrada: un click sobre el panel no hace sonar campanas }
    mouseX := fw_screen_to_world_x(fw_mouse_x(), fw_mouse_y());
    mouseY := fw_screen_to_world_y(fw_mouse_x(), fw_mouse_y());
    if fw_was_mouse_pressed(FW_MOUSE_LEFT) and not fw_ui_is_hovered() then
      TocarCampana(mouseX, mouseY);

    { dibujo }
    DibujarMundo;

    { interfaz }
    DibujarPanel;
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
  end;

  fw_shutdown();
end.
