{ Ejemplo 60 - Logros y contadores
  
  Hay que cazar slimes con el mouse. El motor lleva la cuenta de todo
  entre partidas (slimes, monedas, el mejor combo, la ronda mas rapida) y
  da logros: algunos se ganan a mano, otros solos cuando un contador llega
  a la meta, y uno esta oculto. Al ganar uno aparece un aviso en la
  esquina. Todo se guarda en logros.json.
  
    click   cazar un slime o juntar una moneda
    L       ver la lista de logros
    B       borrar logros y contadores
    Esc     salir
  
  Novedades: fw_counter_add, fw_counter_set, fw_counter_max,
  fw_counter_min, fw_counter_get, fw_counter_has, fw_achievement_add,
  fw_achievement_bind_counter, fw_achievement_unlock,
  fw_achievement_unlocked, fw_achievement_progress, fw_achievement_count,
  fw_achievement_unlocked_count, fw_achievement_id, fw_achievement_name,
  fw_achievement_description, fw_achievement_just_unlocked,
  fw_achievement_reset, fw_achievement_load, fw_achievement_save,
  fw_achievement_draw_toasts, fw_achievement_menu. }
program LogrosYContadores;

uses SysUtils, fw;

const
  ANCHO = 640;
  ALTO  = 360;
  SLIMES = 6;
  POR_RONDA = 10;
  TIEMPO_COMBO = 1.5;
  LADO = 48.0;

type
  TCosa = record
    x, y: Single;
  end;

var
  letra: FwFont;
  hojaSlime, moneda: FwTexture;
  campana: FwSound;
  bichos: array[0..SLIMES - 1] of TCosa;
  laMoneda: TCosa;
  hayMoneda: Boolean = False;
  combo: LongInt = 0;
  ultimoCazado: Double = -10;
  cazadosEnRonda: LongInt = 0;
  inicioRonda: Double = 0;
  viendoLista: Boolean = False;
  i: LongInt;

procedure PrepararLogros;
begin
  fw_achievement_add('primera', 'Primera presa', 'Caza un slime', 1, False);
  fw_achievement_add('cazador', 'Cazador', 'Caza 30 slimes', 30, False);
  fw_achievement_bind_counter('cazador', 'slimes');
  fw_achievement_add('rico', 'Bolsillo lleno', 'Junta 5 monedas', 5, False);
  fw_achievement_bind_counter('rico', 'monedas');
  fw_achievement_add('combo', 'Sin respiro', 'Caza 5 seguidos sin pausa', 1, False);
  fw_achievement_add('veloz', 'Manos rapidas', 'Una ronda de 10 en menos de 8 segundos',
                     1, False);
  fw_achievement_add('luna', 'Lunatico', 'Hiciste click en la luna', 1, True);
end;

procedure Ubicar(var cosa: TCosa);
begin
  cosa.x := fw_random_float(40, ANCHO - 40 - LADO);
  cosa.y := fw_random_float(90, ALTO - 40 - LADO);
end;

function Tocado(const cosa: TCosa; mx, my: Single): Boolean;
begin
  Result := (mx >= cosa.x) and (mx < cosa.x + LADO) and (my >= cosa.y) and (my < cosa.y + LADO);
end;

procedure Cazar(var bicho: TCosa);
var
  segundos: Double;
begin
  fw_counter_add('slimes', 1);
  fw_achievement_unlock('primera');
  if fw_time() - ultimoCazado < TIEMPO_COMBO then Inc(combo) else combo := 1;
  ultimoCazado := fw_time();
  fw_counter_max('mejor_combo', combo);
  if combo >= 5 then
    fw_achievement_unlock('combo');
  Inc(cazadosEnRonda);
  if cazadosEnRonda = POR_RONDA then
  begin
    segundos := fw_time() - inicioRonda;
    fw_counter_min('ronda_mas_rapida', segundos);
    if segundos < 8 then
      fw_achievement_unlock('veloz');
    cazadosEnRonda := 0;
    inicioRonda := fw_time();
  end;
  Ubicar(bicho);
  if (not hayMoneda) and (fw_random_int(0, 3) = 0) then
  begin
    Ubicar(laMoneda);
    hayMoneda := True;
  end;
end;

procedure HacerClick(mx, my: Single);
var
  k: LongInt;
begin
  if fw_distance(mx, my, 560, 50) < 22 then
    fw_achievement_unlock('luna');
  if hayMoneda and Tocado(laMoneda, mx, my) then
  begin
    fw_counter_add('monedas', 1);
    hayMoneda := False;
    Exit;
  end;
  for k := 0 to SLIMES - 1 do
    if Tocado(bichos[k], mx, my) then
    begin
      Cazar(bichos[k]);
      Exit;
    end;
end;

procedure Dibujar;
var
  k, cuadro: LongInt;
begin
  fw_clear(fw_rgb(24, 30, 40));
  fw_fill_circle(560, 50, 20, fw_rgb(230, 230, 190));            { la luna }
  fw_fill_rect(0, ALTO - 40, ANCHO, 40, fw_rgb(30, 50, 30));
  cuadro := Trunc(fw_time() * 6) mod 4;
  for k := 0 to SLIMES - 1 do
    fw_draw_texture_ex(hojaSlime, cuadro * 16, 0, 16, 16, bichos[k].x, bichos[k].y,
                       LADO, LADO, 0, 0, 0, FW_FLIP_NONE, FW_WHITE);
  if hayMoneda then
    fw_draw_texture_ex(moneda, 0, 0, 16, 16, laMoneda.x, laMoneda.y, LADO, LADO,
                       0, 0, 0, FW_FLIP_NONE, FW_WHITE);
  fw_draw_text(letra, Format('slimes: %.0f   monedas: %.0f   mejor combo: %.0f',
               [fw_counter_get('slimes'), fw_counter_get('monedas'),
                fw_counter_get('mejor_combo')]), 12, 10, FW_WHITE);
  if fw_counter_has('ronda_mas_rapida') then
    fw_draw_text(letra, Format('ronda mas rapida: %.1f s', [fw_counter_get('ronda_mas_rapida')]),
                 12, 50, fw_rgb(200, 200, 160));
  fw_draw_text(letra, Format('logros: %d de %d',
               [fw_achievement_unlocked_count(), fw_achievement_count()]),
               12, 30, fw_rgb(200, 200, 160));
  fw_draw_text(letra, 'click: cazar   L: logros   B: borrar todo', 12, ALTO - 28,
               fw_rgb(200, 220, 180));
end;

begin
  DefaultFormatSettings.DecimalSeparator := '.';
  if not fw_init('60 - Logros', ANCHO, ALTO, 0) then
    Halt(1);
  letra := fw_font_load('assets/DejaVuSans.ttf', 14);
  fw_ui_set_font(letra);
  hojaSlime := fw_texture_load('assets/slime.png');
  moneda := fw_texture_load('assets/moneda.png');
  fw_texture_set_filter(hojaSlime, FW_FILTER_NEAREST);
  fw_texture_set_filter(moneda, FW_FILTER_NEAREST);
  campana := fw_sound_load('assets/campana.wav');
  fw_savegame_set_folder(fw_save_path('fw-ejemplos', '60_logros'));
  PrepararLogros;
  fw_achievement_load();
  for i := 0 to SLIMES - 1 do
    Ubicar(bichos[i]);

  while fw_frame() do
  begin
    if fw_was_key_pressed(FW_KEY_ESCAPE) and not viendoLista then
      fw_quit();
    Dibujar;
    if viendoLista then
    begin
      if fw_achievement_menu('Logros') then
        viendoLista := False;
    end
    else
    begin
      if fw_was_mouse_pressed(FW_MOUSE_LEFT) then
        HacerClick(fw_mouse_x(), fw_mouse_y());
      if fw_was_key_pressed(FW_KEY_L) then
        viendoLista := True;
      if fw_was_key_pressed(FW_KEY_B) then
        fw_achievement_reset();
    end;
    { un sonido por cada logro nuevo }
    while fw_achievement_just_unlocked() <> '' do
      fw_sound_play(campana);
    fw_achievement_draw_toasts(letra);
  end;

  fw_shutdown();
end.
