{ Ejemplo 17 - Interfaz: menus y opciones con fw_ui

  Botones, casillas, deslizadores, opciones, campo de texto, barra y columnas,
  sobre un fondo de pelotas que rebotan.

    Mouse                     usar los controles
    Flechas + Enter/Espacio   lo mismo con el teclado
    Cruceta + A               lo mismo con el mando
    Escape                    pausa (en el juego) o salir (en el menu)

  El teclado y el mando no se programan: lo hace el motor. El valor entra y
  sale de cada control (modo inmediato): no hay callbacks.

  Novedades: fw_ui_begin/end, fw_ui_button, fw_ui_checkbox, fw_ui_slider,
  fw_ui_choice, fw_ui_text, fw_ui_progress, fw_ui_columns, fw_ui_set_font. }
program Interfaz;

uses SysUtils, fw;

const
  ANCHO_VISTA     = 320;     { pixeles que entran en la pantalla }
  ALTO_VISTA      = 180;
  MAX_PELOTAS     = 80;
  RADIO           = 4;       { de cada pelota, en pixeles }
  DURACION_BARRA  = 30;      { segundos que tarda en llenarse la barra del juego }

  { Escenas: fw_scene las numera, empieza en la 0 }
  ESCENA_MENU     = 0;
  ESCENA_OPCIONES = 1;
  ESCENA_JUEGO    = 2;
  ESCENA_PAUSA    = 3;

type
  TPelota = record
    x, y: Single;
    velocidadX, velocidadY: Single;     { pixeles por segundo }
    color: FwColor;
  end;

  TOpciones = record
    volumen: Single;                    { 0 a 1 }
    velocidad: Single;                  { de las pelotas: 1 = normal }
    pantallaCompleta: Boolean;
    cantidad: LongInt;                  { 0 pocas, 1 normal, 2 muchas }
    nombre: String;
  end;

var
  pelotas: array[0..MAX_PELOTAS - 1] of TPelota;
  opciones: TOpciones;
  copia: TOpciones;                     { para "Volver" sin guardar }
  letra: FwFont;
  escena: LongInt;

procedure CrearPelotas;
var i: LongInt;
begin
  for i := 0 to MAX_PELOTAS - 1 do
  begin
    pelotas[i].x := fw_random_float(10, 310);
    pelotas[i].y := fw_random_float(10, 170);
    pelotas[i].velocidadX := fw_random_float(-60, 60);
    pelotas[i].velocidadY := fw_random_float(-60, 60);
    pelotas[i].color := fw_hsv(fw_random_float(0, 360), 0.5, 0.6, 0.6);
  end;
end;

function CuantasPelotas: LongInt;
begin
  if opciones.cantidad = 0 then
    Exit(10);
  if opciones.cantidad = 1 then
    Exit(30);
  Result := MAX_PELOTAS;
end;

{ Rebotan contra los bordes de la pantalla. }
procedure MoverPelotas;
var i: LongInt; dt: Single;
begin
  dt := fw_delta() * opciones.velocidad;
  for i := 0 to CuantasPelotas - 1 do
    with pelotas[i] do
    begin
      x := x + velocidadX * dt;
      y := y + velocidadY * dt;
      if (x < RADIO) or (x > ANCHO_VISTA - RADIO) then
        velocidadX := -velocidadX;
      if (y < RADIO) or (y > ALTO_VISTA - RADIO) then
        velocidadY := -velocidadY;
    end;
end;

procedure DibujarPelotas;
var i: LongInt;
begin
  for i := 0 to CuantasPelotas - 1 do
    fw_fill_circle(pelotas[i].x, pelotas[i].y, RADIO, pelotas[i].color);
end;

{ x, y = -1: la ventana va centrada. }
procedure MostrarMenu;
begin
  fw_ui_begin('MENU', -1, -1, 150);
  fw_ui_label('Hola, ' + opciones.nombre);
  if fw_ui_button('Jugar')    then fw_scene_go(ESCENA_JUEGO);
  if fw_ui_button('Opciones') then fw_scene_go(ESCENA_OPCIONES);
  if fw_ui_button('Salir')    then fw_quit();
  fw_ui_end();
end;

{ Cada control recibe el valor actual y devuelve el nuevo. }
procedure MostrarOpciones;
var pantallaAntes: Boolean;
begin
  if fw_scene_entered() then
    copia := opciones;
  pantallaAntes := opciones.pantallaCompleta;

  fw_ui_begin('OPCIONES', -1, -1, 220);
  opciones.volumen := fw_ui_slider('Volumen', opciones.volumen, 0, 1);
  opciones.velocidad := fw_ui_slider('Velocidad', opciones.velocidad, 0.5, 3);
  opciones.pantallaCompleta := fw_ui_checkbox('Pantalla completa', opciones.pantallaCompleta);
  opciones.cantidad := fw_ui_choice('Pelotas', opciones.cantidad, 'Pocas|Normal|Muchas');
  opciones.nombre := fw_ui_text('Nombre', opciones.nombre, 16);     { hasta 16 letras }
  fw_ui_separator();
  fw_ui_columns(2);                     { los dos botones, uno al lado del otro }
  if fw_ui_button('Aceptar') then
    fw_scene_go(ESCENA_MENU);
  if fw_ui_button('Volver') then
  begin
    opciones := copia;                  { deshacer }
    fw_scene_go(ESCENA_MENU);
  end;
  fw_ui_end();

  if opciones.pantallaCompleta <> pantallaAntes then
    fw_window_set_fullscreen(opciones.pantallaCompleta);
  fw_audio_set_master_volume(opciones.volumen);
end;

{ Juego y pausa comparten el HUD; la pausa se apila encima del juego. }
procedure MostrarJuego(escena: LongInt);
begin
  fw_ui_begin('', 4, 4, 110);           { HUD: sin titulo, en la esquina }
  fw_ui_label(Format('%s: %.0f s', [opciones.nombre, fw_scene_time()]));
  fw_ui_progress(fw_scene_time() / DURACION_BARRA);
  if fw_ui_button('Pausa') and (escena = ESCENA_JUEGO) then
    fw_scene_push(ESCENA_PAUSA);
  fw_ui_end();
  if (escena = ESCENA_JUEGO) and fw_was_key_pressed(FW_KEY_ESCAPE) then
    fw_scene_push(ESCENA_PAUSA);

  if escena <> ESCENA_PAUSA then Exit;
  fw_ui_begin('PAUSA', -1, -1, 140);
  if fw_ui_button('Seguir')         then fw_scene_pop();
  if fw_ui_button('Menu principal') then fw_scene_go(ESCENA_MENU);
  fw_ui_end();
end;

begin
  if not fw_init('17 - Interfaz', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(ANCHO_VISTA, ALTO_VISTA, FW_SCALE_LETTERBOX);
  fw_set_clear_color(fw_rgb(20, 24, 36));
  letra := fw_font_load('assets/DejaVuSans.ttf', 10);
  fw_ui_set_font(letra);                { sin esto usa la letra de depuracion }
  fw_ui_set_color(FW_UI_COLOR_ACCENT, fw_rgb(90, 200, 140));
  CrearPelotas;

  opciones.volumen := 0.8;
  opciones.velocidad := 1.0;
  opciones.pantallaCompleta := False;
  opciones.cantidad := 1;
  opciones.nombre := 'Jugador';

  while fw_frame() do
  begin
    escena := fw_scene_current();

    { fondo: en la pausa las pelotas se quedan quietas }
    if escena <> ESCENA_PAUSA then
      MoverPelotas;
    DibujarPelotas;

    { interfaz }
    if escena = ESCENA_MENU then
      MostrarMenu
    else if escena = ESCENA_OPCIONES then
      MostrarOpciones
    else
      MostrarJuego(escena);
    if (escena = ESCENA_MENU) and fw_was_key_pressed(FW_KEY_ESCAPE) then
      fw_quit();
  end;

  fw_shutdown();
end.
