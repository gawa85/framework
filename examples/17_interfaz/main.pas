{ Ejemplo 17 - Interfaz: menus y opciones con fw_ui
  Botones, casillas, deslizadores, opciones, campo de texto, barra y columnas.
  Todo se maneja con mouse, con teclado (flechas + Enter/Espacio) o con
  joystick (cruceta + A), sin escribir nada de eso: lo hace el motor.
  El valor entra y sale de cada control (modo inmediato): no hay callbacks.
  Novedades: fw_ui_begin/end, fw_ui_button, fw_ui_checkbox, fw_ui_slider,
  fw_ui_choice, fw_ui_text, fw_ui_progress, fw_ui_columns, fw_ui_set_font. }
program Interfaz;

uses SysUtils, fw;

const
  ESC_MENU = 0; ESC_OPCIONES = 1; ESC_JUEGO = 2; ESC_PAUSA = 3;
  MAX_PELOTAS = 80;

var
  px, py, pvx, pvy: array[0..MAX_PELOTAS - 1] of Single;
  pcolor: array[0..MAX_PELOTAS - 1] of FwColor;
  { Opciones (lo que se guarda) y copia para "Volver" sin guardar }
  volumen, velocidad, vol0, vel0: Single;
  pantallaCompleta, pc, pc0: Boolean;
  cantidad, cant0, escena, i: LongInt;
  nombre, nom0: String;
  letra: FwFont;

function Cuantas: LongInt;
begin
  case cantidad of
    0: Result := 10;
    1: Result := 30;
  else
    Result := MAX_PELOTAS;
  end;
end;

procedure Fondo(mover: Boolean);
var
  k: LongInt;
  dt: Single;
begin
  dt := fw_delta() * velocidad;
  for k := 0 to Cuantas - 1 do
  begin
    if mover then
    begin
      px[k] := px[k] + pvx[k] * dt; py[k] := py[k] + pvy[k] * dt;
      if (px[k] < 4) or (px[k] > 316) then pvx[k] := -pvx[k];
      if (py[k] < 4) or (py[k] > 176) then pvy[k] := -pvy[k];
    end;
    fw_fill_circle(px[k], py[k], 4, pcolor[k]);
  end;
end;

begin
  if not fw_init('17 - Interfaz', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX);
  fw_set_clear_color(fw_rgb(20, 24, 36));
  letra := fw_font_load('assets/DejaVuSans.ttf', 10);
  fw_ui_set_font(letra);                     { sin esto usa la letra de depuracion }
  fw_ui_set_color(FW_UI_COLOR_ACCENT, fw_rgb(90, 200, 140));

  for i := 0 to MAX_PELOTAS - 1 do
  begin
    px[i] := fw_random_float(10, 310); py[i] := fw_random_float(10, 170);
    pvx[i] := fw_random_float(-60, 60); pvy[i] := fw_random_float(-60, 60);
    pcolor[i] := fw_hsv(fw_random_float(0, 360), 0.5, 0.6, 0.6);
  end;

  volumen := 0.8; velocidad := 1.0; pantallaCompleta := False; cantidad := 1; nombre := 'Jugador';
  vol0 := 0; vel0 := 0; pc0 := False; cant0 := 0; nom0 := '';

  while fw_frame() do
  begin
    escena := fw_scene_current();
    Fondo(escena <> ESC_PAUSA);

    if escena = ESC_MENU then
    begin
      fw_ui_begin('MENU', -1, -1, 150);
      fw_ui_label('Hola, ' + nombre);
      if fw_ui_button('Jugar') then fw_scene_go(ESC_JUEGO);
      if fw_ui_button('Opciones') then fw_scene_go(ESC_OPCIONES);
      if fw_ui_button('Salir') then fw_quit();
      fw_ui_end();
    end
    else if escena = ESC_OPCIONES then
    begin
      if fw_scene_entered() then
      begin
        vol0 := volumen; vel0 := velocidad; pc0 := pantallaCompleta; cant0 := cantidad; nom0 := nombre;
      end;
      fw_ui_begin('OPCIONES', -1, -1, 220);
      volumen := fw_ui_slider('Volumen', volumen, 0, 1);
      velocidad := fw_ui_slider('Velocidad', velocidad, 0.5, 3);
      pc := fw_ui_checkbox('Pantalla completa', pantallaCompleta);
      cantidad := fw_ui_choice('Pelotas', cantidad, 'Pocas|Normal|Muchas');
      nombre := fw_ui_text('Nombre', nombre, 16);
      fw_ui_separator();
      fw_ui_columns(2);
      if fw_ui_button('Aceptar') then fw_scene_go(ESC_MENU);
      if fw_ui_button('Volver') then          { deshacer }
      begin
        volumen := vol0; velocidad := vel0; pc := pc0; cantidad := cant0; nombre := nom0;
        fw_scene_go(ESC_MENU);
      end;
      fw_ui_end();
      if pc <> pantallaCompleta then
      begin
        pantallaCompleta := pc;
        fw_window_set_fullscreen(pc);
      end;
      fw_audio_set_master_volume(volumen);
    end
    else
    begin
      fw_ui_begin('', 4, 4, 110);             { HUD }
      fw_ui_label(Format('%s: %.0f s', [nombre, fw_scene_time()]));
      fw_ui_progress(fw_scene_time() / 30);
      if fw_ui_button('Pausa') and (escena = ESC_JUEGO) then fw_scene_push(ESC_PAUSA);
      fw_ui_end();
      if (escena = ESC_JUEGO) and fw_was_key_pressed(FW_KEY_ESCAPE) then fw_scene_push(ESC_PAUSA);
      if escena = ESC_PAUSA then
      begin
        fw_ui_begin('PAUSA', -1, -1, 140);
        if fw_ui_button('Seguir') then fw_scene_pop();
        if fw_ui_button('Menu principal') then fw_scene_go(ESC_MENU);
        fw_ui_end();
      end;
    end;
    if (escena = ESC_MENU) and fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
  end;

  fw_shutdown();
end.
