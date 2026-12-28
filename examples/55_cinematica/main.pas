{ Ejemplo 55 - Una escena de cine

  Al empezar, la intro: franjas negras, la camara va hasta el rey, tiembla,
  el rey camina hasta el caballero y habla. El guion esta en
  assets/intro.txt (un paso por linea): se cambia sin recompilar. El juego
  solo hace lo suyo cuando la escena se lo pide (eventos) y le avisa cuando
  termino (senales). Despues se juega: la camara vuelve a seguir al heroe.

    Espacio / click    saltar la escena
    R                  verla de nuevo
    WASD               caminar (cuando termino)
    Esc                salir

  Novedades: fw_cutscene_create, fw_cutscene_load, fw_cutscene_free,
  fw_cutscene_play, fw_cutscene_stop, fw_cutscene_skip,
  fw_cutscene_playing, fw_cutscene_finished, fw_cutscene_step,
  fw_cutscene_step_count, fw_cutscene_time, fw_cutscene_signal,
  fw_cutscene_event, fw_cutscene_camera, fw_cutscene_set_font,
  fw_cutscene_draw, fw_cutscene_text. }
program Cinematica;

uses SysUtils, fw;

const
  ANCHO_PANTALLA = 640;
  ALTO_PANTALLA  = 360;
  ANCHO_MUNDO    = 960;
  ALTO_MUNDO     = 540;
  BALDOSA        = 60;
  VELOCIDAD      = 150.0;

var
  letra: FwFont;
  caballero, esqueleto: FwTexture;
  intro: FwCutscene;
  heroeX: Single = 200;
  heroeY: Single = 300;
  reyX, reyY: Single;
  reyDespierto: Boolean = False;
  reyCaminando: Boolean = False;
  dt: Single;
  saltar: Boolean;

procedure PonerReyEnSuTrono;
begin
  reyX := 760;
  reyY := 210;
  reyDespierto := False;
  reyCaminando := False;
end;

{ Lo que la escena le pide al juego }
procedure AtenderEventos;
var
  evento: String;
begin
  evento := fw_cutscene_event(intro);
  while evento <> '' do
  begin
    if evento = 'rey_despierta' then
      reyDespierto := True;
    if evento = 'rey_camina' then
      reyCaminando := True;
    if evento = 'rey_vuelve' then
      PonerReyEnSuTrono;
    evento := fw_cutscene_event(intro);
  end;
end;

{ El rey camina hasta el caballero; al llegar, se lo dice a la escena }
procedure MoverRey(dt: Single);
var
  distancia, paso: Single;
begin
  if not reyCaminando then
    Exit;
  distancia := fw_distance(reyX, reyY, heroeX + 60, heroeY);
  if distancia < 4 then
  begin
    reyCaminando := False;
    fw_cutscene_signal(intro, 'rey_llego');
    Exit;
  end;
  paso := fw_clamp(90 * dt, 0, distancia);
  reyX := reyX + (heroeX + 60 - reyX) / distancia * paso;
  reyY := reyY + (heroeY - reyY) / distancia * paso;
end;

procedure MoverHeroe(dt: Single);
var
  dx, dy: Single;
begin
  dx := 0;
  dy := 0;
  if fw_is_key_down(FW_KEY_A) then dx := dx - 1;
  if fw_is_key_down(FW_KEY_D) then dx := dx + 1;
  if fw_is_key_down(FW_KEY_W) then dy := dy - 1;
  if fw_is_key_down(FW_KEY_S) then dy := dy + 1;
  heroeX := fw_clamp(heroeX + dx * VELOCIDAD * dt, 20, ANCHO_MUNDO - 20);
  heroeY := fw_clamp(heroeY + dy * VELOCIDAD * dt, 40, ALTO_MUNDO - 10);
end;

procedure DibujarMundo;
var
  fila, col, tono: LongInt;
  color, tinte: FwColor;
begin
  for fila := 0 to ALTO_MUNDO div BALDOSA - 1 do
    for col := 0 to ANCHO_MUNDO div BALDOSA - 1 do
    begin
      if (fila + col) mod 2 = 0 then tono := 46 else tono := 40;
      color := fw_rgb(tono, tono, tono + 8);
      fw_fill_rect(col * BALDOSA, fila * BALDOSA, BALDOSA, BALDOSA, color);
    end;
  fw_fill_rect(720, 150, 80, 40, fw_rgb(90, 60, 40));                 { el trono }
  { figuras al triple, con los pies en (x, y): el rey 16x16, el caballero 16x28 }
  if reyDespierto then tinte := FW_WHITE else tinte := fw_rgb(110, 110, 130);
  fw_draw_texture_ex(esqueleto, 0, 0, 16, 16, reyX - 24, reyY - 48, 48, 48, 0, 0, 0,
                     FW_FLIP_H, tinte);
  fw_draw_texture_ex(caballero, 0, 0, 16, 28, heroeX - 24, heroeY - 84, 48, 84, 0, 0, 0,
                     FW_FLIP_NONE, FW_WHITE);
end;

procedure DibujarEstado;
var
  linea: String;
begin
  if fw_cutscene_playing(intro) then
    linea := Format('escena: paso %d de %d   %.1f s   (Espacio: saltar)',
                    [fw_cutscene_step(intro) + 1, fw_cutscene_step_count(intro),
                     fw_cutscene_time(intro)])
  else
    linea := 'jugando   (R: ver la escena de nuevo)';
  fw_draw_text(letra, linea, 10, 8, fw_rgb(150, 150, 160));
end;

begin
  DefaultFormatSettings.DecimalSeparator := '.';
  if not fw_init('55 - Escena de cine', ANCHO_PANTALLA, ALTO_PANTALLA, 0) then
    Halt(1);
  letra := fw_font_load('assets/DejaVuSans.ttf', 16);
  caballero := fw_texture_load('assets/caballero.png');
  esqueleto := fw_texture_load('assets/esqueleto.png');
  intro := fw_cutscene_load('assets/intro.txt');
  if intro = 0 then
  begin
    fw_log(FW_LOG_ERROR, fw_last_error());   { dice en que linea esta el error }
    fw_shutdown();
    Halt(1);
  end;
  fw_cutscene_set_font(intro, letra);
  PonerReyEnSuTrono;
  fw_camera_set_bounds(0, 0, ANCHO_MUNDO, ALTO_MUNDO);
  fw_cutscene_play(intro);

  while fw_frame() do
  begin
    dt := fw_delta();
    { entrada }
    if fw_was_key_pressed(FW_KEY_ESCAPE) then
      fw_quit();
    saltar := fw_was_key_pressed(FW_KEY_SPACE) or fw_was_mouse_pressed(FW_MOUSE_LEFT);
    if saltar and fw_cutscene_playing(intro) then
      fw_cutscene_skip(intro);
    if fw_was_key_pressed(FW_KEY_R) then
    begin
      fw_cutscene_stop(intro);
      heroeX := 200;
      heroeY := 300;
      PonerReyEnSuTrono;
      fw_cutscene_play(intro);
    end;

    { logica: durante la escena, el juego solo hace lo que ella pide }
    AtenderEventos;
    MoverRey(dt);
    if not fw_cutscene_playing(intro) then
      MoverHeroe(dt);

    { dibujo }
    fw_clear(FW_BLACK);
    if not fw_cutscene_camera(intro) then
      fw_camera_follow(heroeX, heroeY - 40, 6);
    DibujarMundo;
    fw_camera_reset();
    fw_cutscene_draw(intro);
    DibujarEstado;
  end;

  fw_cutscene_free(intro);
  fw_shutdown();
end.
