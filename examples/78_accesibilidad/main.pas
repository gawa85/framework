{ Ejemplo 78 - Accesibilidad: daltonismo, letra, subtitulos, temblor y destellos
  
  Un tablero donde el color importa (enemigos rojos, aliados verdes, gemas
  de colores) y una guardiana que habla. Cada opcion de accesibilidad se
  prueba con una tecla; el motor las aplica solo a todo el juego.
  
    1  corregir colores (rojo, verde, azul)   2  simular como lo ve
    T  tamano de letra      S  subtitulos     C  carteles de sonidos
    M  temblor              F  destellos      Espacio  golpe   Esc  salir
  
  Los pasos suenan a la izquierda y a la derecha: con los carteles prendidos
  se escribe de que lado vienen.
  
  Novedades: fw_access_set_colorblind, fw_access_simulate_colorblind,
  fw_access_set_text_scale, fw_access_set_shake, fw_access_set_flashes,
  fw_subtitle_show, fw_subtitles_set_enabled, fw_subtitles_set_captions,
  fw_subtitles_set_font, fw_sound_set_caption. }
program Accesibilidad;

uses SysUtils, fw;

const
  ANCHO = 480;
  ALTO = 270;
  FRASES = 4;
  GEMAS = 6;

  TIPOS: array[0..3] of PChar = ('no', 'rojo', 'verde', 'azul');
  LETRAS: array[0..3] of Single = (1.0, 1.25, 1.5, 2.0);
  NIVELES: array[0..2] of Single = (1.0, 0.5, 0.0);

  FRASES_GUARDIANA: array[0..FRASES - 1] of PChar = (
    'Los rojos son enemigos; los verdes, de los nuestros.',
    'Si no los distinguis, proba la tecla 1.',
    'Escucha: alguien camina cerca.',
    'La gema dorada abre la puerta del norte.');

var
  letra: FwFont;
  pasos, golpe: FwSound;
  corregir: LongInt = 0;
  simular: LongInt = 0;
  tamano: LongInt = 0;
  temblor: LongInt = 0;
  destellos: LongInt = 0;
  subtitulos: Boolean = True;
  carteles: Boolean = False;
  relojFrase: Single = 0;
  frase: LongInt = 0;
  relojPasos: Single = 0;
  pasosIzquierda: Boolean = True;

function ColorGema(i: LongInt): FwColor;
begin
  case i of
    0: Result := fw_rgb(220, 50, 40);
    1: Result := fw_rgb(60, 180, 70);
    2: Result := fw_rgb(240, 200, 40);
    3: Result := fw_rgb(240, 130, 30);
    4: Result := fw_rgb(50, 110, 230);
  else
    Result := fw_rgb(160, 70, 200);
  end;
end;

procedure DibujarTablero;
var
  i: LongInt;
  x, y: Single;
  color: FwColor;
begin
  fw_fill_rect(20, 20, 260, 170, fw_rgb(36, 34, 40));
  fw_draw_rect(20, 20, 260, 170, fw_rgb(90, 86, 96));
  for i := 0 to 11 do
  begin
    x := 40 + (i * 53) mod 220;
    y := 40 + (i * 37) mod 130;
    if i mod 2 = 0 then
      color := fw_rgb(220, 50, 40)
    else
      color := fw_rgb(60, 180, 70);
    fw_fill_circle(x, y, 6, color);
  end;
  for i := 0 to GEMAS - 1 do
    fw_fill_rect(30 + i * 42, 200, 30, 20, ColorGema(i));
end;

procedure Escribir(const texto: AnsiString; var y: Single);
begin
  fw_draw_text(letra, PChar(texto), 300, y, FW_WHITE);
  y := y + fw_text_line_height(letra);
end;

function SiNo(valor: Boolean): AnsiString;
begin
  if valor then
    Result := 'si'
  else
    Result := 'no';
end;

procedure DibujarPanel;
var
  y: Single;
begin
  y := 20;
  if simular > 0 then
    Escribir(Format('Simula: %s (2)', [String(TIPOS[simular])]), y)
  else
    Escribir(Format('Corrige: %s (1)', [String(TIPOS[corregir])]), y);
  Escribir(Format('Letra: %.0f%% (T)', [LETRAS[tamano] * 100]), y);
  Escribir(Format('Subtitulos: %s (S)', [SiNo(subtitulos)]), y);
  Escribir(Format('Carteles: %s (C)', [SiNo(carteles)]), y);
  Escribir(Format('Temblor: %.0f%% (M)', [NIVELES[temblor] * 100]), y);
  Escribir(Format('Destellos: %.0f%% (F)', [NIVELES[destellos] * 100]), y);
end;

procedure Teclas;
begin
  if fw_was_key_pressed(FW_KEY_ESCAPE) then
    fw_quit();
  if fw_was_key_pressed(FW_KEY_1) then
  begin
    corregir := (corregir + 1) mod 4;
    simular := 0;
    fw_access_set_colorblind(corregir, 1);
  end;
  if fw_was_key_pressed(FW_KEY_2) then
  begin
    simular := (simular + 1) mod 4;
    corregir := 0;
    fw_access_simulate_colorblind(simular);
  end;
  if fw_was_key_pressed(FW_KEY_T) then
  begin
    tamano := (tamano + 1) mod 4;
    fw_access_set_text_scale(LETRAS[tamano]);
  end;
  if fw_was_key_pressed(FW_KEY_S) then
  begin
    subtitulos := not subtitulos;
    fw_subtitles_set_enabled(subtitulos);
  end;
  if fw_was_key_pressed(FW_KEY_C) then
  begin
    carteles := not carteles;
    fw_subtitles_set_captions(carteles);
  end;
  if fw_was_key_pressed(FW_KEY_M) then
  begin
    temblor := (temblor + 1) mod 3;
    fw_access_set_shake(NIVELES[temblor]);
  end;
  if fw_was_key_pressed(FW_KEY_F) then
  begin
    destellos := (destellos + 1) mod 3;
    fw_access_set_flashes(NIVELES[destellos]);
  end;
  if fw_was_key_pressed(FW_KEY_SPACE) then
  begin
    fw_camera_shake(6, 0.4);
    fw_post_flash(fw_rgba(255, 255, 255, 200), 0.25);
    fw_sound_play(golpe);
  end;
end;

{ La guardiana habla cada tanto y alguien camina, de un lado y del otro }
procedure SonidosYFrases;
var
  lado: Single;
begin
  relojFrase := relojFrase - fw_delta();
  if relojFrase <= 0 then
  begin
    fw_subtitle_show('Guardiana', FRASES_GUARDIANA[frase], 3.5);
    frase := (frase + 1) mod FRASES;
    relojFrase := 4;
  end;
  relojPasos := relojPasos - fw_delta();
  if relojPasos <= 0 then
  begin
    lado := 1.0;
    if pasosIzquierda then
      lado := -1.0;
    fw_sound_play_ex(pasos, 0.6, lado, 1, False);
    pasosIzquierda := not pasosIzquierda;
    relojPasos := 2.5;
  end;
end;

begin
  if not fw_init('78 - Accesibilidad', ANCHO * 2, ALTO * 2,
                 FW_INIT_RESIZABLE or FW_INIT_SHADERS) then
    Halt(1);
  fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
  letra := fw_font_load('assets/DejaVuSans.ttf', 11);
  fw_subtitles_set_font(letra);
  pasos := fw_sound_synth('wave=brown lowpass=500 duration=0.12 release=0.1');
  golpe := fw_sound_synth('wave=noise lowpass=900 duration=0.25 release=0.2');
  fw_sound_set_caption(pasos, '[pasos]');
  fw_sound_set_caption(golpe, '[golpe seco]');

  while fw_frame() do
  begin
    Teclas;
    SonidosYFrases;
    fw_clear(fw_rgb(18, 16, 22));
    DibujarTablero;
    DibujarPanel;
  end;

  fw_shutdown();
end.
