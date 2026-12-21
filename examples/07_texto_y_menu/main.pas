{ Ejemplo 07 - Texto y menu

  Pantalla de titulo con un menu y una pantalla para escribir el nombre
  del jugador (acepta acentos y enie). Cada pantalla es un estado: en cada
  frame se atiende solo la que se esta viendo.

    Flechas / W S       moverse por el menu
    Enter / Espacio     elegir
    Mouse               pasar por encima marca la opcion, el click la elige
    Escape              volver al menu

  Fuente: DejaVu Sans (licencia libre, ver assets/DejaVu-LICENSE.txt).

  Novedades: fw_font_load, fw_draw_text_aligned, fw_text_width,
  fw_text_input_start/get/stop y una maquina de estados simple. }
program TextoYMenu;

{$codepage utf8}   { los textos con acentos de este archivo son UTF-8 }

uses fw;

const
  CANTIDAD_OPCIONES = 3;
  LARGO_NOMBRE      = 32;    { bytes, contando el 0 del final (como en C) }

type
  { las pantallas (los estados) }
  TPantalla = (PANTALLA_MENU, PANTALLA_NOMBRE, PANTALLA_JUEGO);

const
  OPCIONES: array[0..CANTIDAD_OPCIONES - 1] of UTF8String = ('Jugar', 'Cambiar nombre', 'Salir');
  PEDIR_NOMBRE: UTF8String = 'Escribí tu nombre:';
  HOLA: UTF8String = '¡Hola, ';

var
  fuente_titulo: FwFont;                    { 48 puntos }
  fuente_texto: FwFont;                     { 24 puntos }
  pantalla: TPantalla = PANTALLA_MENU;      { la que se esta viendo }
  seleccion: LongInt = 0;                   { opcion marcada en el menu }
  nombre: UTF8String = 'Jugador';           { en UTF-8 }

function CargarFuentes: Boolean;
begin
  fuente_titulo := fw_font_load('assets/DejaVuSans-Bold.ttf', 48);
  fuente_texto  := fw_font_load('assets/DejaVuSans.ttf', 24);
  Result := (fuente_titulo <> FW_NONE) and (fuente_texto <> FW_NONE);
end;

procedure ElegirOpcion;
begin
  case seleccion of
    0:                                      { Jugar }
      pantalla := PANTALLA_JUEGO;
    1:                                      { Cambiar nombre }
      begin
        pantalla := PANTALLA_NOMBRE;
        fw_text_input_start();
      end;
    2:                                      { Salir }
      fw_quit();
  end;
end;

procedure MostrarMenu(centro_x, tiempo: Single);
var
  elegir: Boolean;
  color_titulo: FwColor;
  i: LongInt;
  y, ancho, alto, izquierda: Single;
  marcada: UTF8String;
begin
  { teclado: arriba y abajo cambian la opcion; de la ultima se pasa a la primera }
  if fw_was_key_pressed(FW_KEY_UP) or fw_was_key_pressed(FW_KEY_W) then
    seleccion := (seleccion + CANTIDAD_OPCIONES - 1) mod CANTIDAD_OPCIONES;
  if fw_was_key_pressed(FW_KEY_DOWN) or fw_was_key_pressed(FW_KEY_S) then
    seleccion := (seleccion + 1) mod CANTIDAD_OPCIONES;
  elegir := fw_was_key_pressed(FW_KEY_ENTER) or fw_was_key_pressed(FW_KEY_SPACE);

  color_titulo := fw_hsv(tiempo * 40, 0.6, 1, 1);    { va cambiando de tono }
  fw_draw_text_aligned(fuente_titulo, 'Mi Juego', centro_x, 50, FW_ALIGN_CENTER, color_titulo);

  for i := 0 to CANTIDAD_OPCIONES - 1 do
  begin
    y := 170 + i * 44;
    ancho := fw_text_width(fuente_texto, OPCIONES[i]);
    alto := fw_text_height(fuente_texto);
    izquierda := centro_x - ancho / 2;

    { mouse: moverlo por encima marca la opcion; el click la elige }
    if fw_point_in_rect(fw_mouse_x(), fw_mouse_y(), izquierda, y, ancho, alto) then
    begin
      if (fw_mouse_dx() <> 0) or (fw_mouse_dy() <> 0) then
        seleccion := i;
      if fw_was_mouse_pressed(FW_MOUSE_LEFT) then
      begin
        seleccion := i;
        elegir := True;
      end;
    end;

    if i = seleccion then
    begin
      marcada := '> ' + OPCIONES[i] + ' <';
      fw_draw_text_aligned(fuente_texto, marcada, centro_x, y, FW_ALIGN_CENTER, FW_YELLOW);
    end
    else
      fw_draw_text_aligned(fuente_texto, OPCIONES[i], centro_x, y, FW_ALIGN_CENTER, FW_GRAY);
  end;

  fw_draw_text(fuente_texto, 'Jugador: ' + nombre, 16, 320, FW_WHITE);

  if elegir then
    ElegirOpcion;
end;

{ En UTF-8 una letra con acento ocupa mas de un byte: se borran los bytes
  de continuacion (10xxxxxx) y despues el primero de la letra. }
procedure BorrarUltimaLetra;
var largo: LongInt;
begin
  largo := Length(nombre);
  if largo = 0 then
    Exit;
  while (largo > 1) and ((Ord(nombre[largo]) and $C0) = $80) do
    Dec(largo);
  SetLength(nombre, largo - 1);
end;

procedure PedirNombre(centro_x, tiempo: Single);
var
  tipeado: UTF8String;
  ancho, alto: Single;
begin
  { lo que se tipeo en este frame, en UTF-8 (acentos y enie incluidos) }
  tipeado := fw_text_input_get();
  if Length(nombre) + Length(tipeado) < LARGO_NOMBRE then
    nombre := nombre + tipeado;
  if fw_was_key_pressed(FW_KEY_BACKSPACE) then
    BorrarUltimaLetra;
  if fw_was_key_pressed(FW_KEY_ENTER) or fw_was_key_pressed(FW_KEY_ESCAPE) then
  begin
    fw_text_input_stop();
    pantalla := PANTALLA_MENU;
  end;

  fw_draw_text_aligned(fuente_texto, PEDIR_NOMBRE, centro_x, 120, FW_ALIGN_CENTER, FW_WHITE);
  fw_draw_rect(centro_x - 160, 165, 320, 44, FW_WHITE);      { la caja }
  ancho := fw_text_width(fuente_texto, nombre);
  fw_draw_text(fuente_texto, nombre, centro_x - ancho / 2, 172, FW_YELLOW);

  { el cursor parpadea: medio segundo se ve y medio segundo no }
  if Frac(tiempo) < 0.5 then
  begin
    alto := fw_text_height(fuente_texto);
    fw_fill_rect(centro_x + ancho / 2 + 3, 172, 2, alto, FW_YELLOW);
  end;
  fw_draw_text_aligned(FW_NONE, 'Enter: aceptar', centro_x, 240, FW_ALIGN_CENTER, FW_GRAY);
end;

procedure Jugar(centro_x, tiempo: Single);
var
  saludo: UTF8String;
  y: Single;
begin
  if fw_was_key_pressed(FW_KEY_ESCAPE) then
    pantalla := PANTALLA_MENU;

  saludo := HOLA + nombre + '!';
  y := 140 + Sin(tiempo * 3) * 12;                    { sube y baja }
  fw_draw_text_aligned(fuente_titulo, saludo, centro_x, y, FW_ALIGN_CENTER, FW_ORANGE);
  fw_draw_text_aligned(FW_NONE, 'Esc: volver al menu', centro_x, 300, FW_ALIGN_CENTER, FW_GRAY);
end;

var
  centro_x, tiempo: Single;

begin
  if not fw_init('07 - Texto y menu', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(640, 360, FW_SCALE_LETTERBOX);
  fw_set_clear_color(fw_rgb(24, 20, 44));
  if not CargarFuentes then
  begin
    WriteLn('Faltan fuentes: ', fw_last_error());
    fw_shutdown();
    Halt(1);
  end;

  while fw_frame() do
  begin
    centro_x := fw_screen_width() / 2;
    tiempo := fw_time();

    case pantalla of
      PANTALLA_MENU:   MostrarMenu(centro_x, tiempo);
      PANTALLA_NOMBRE: PedirNombre(centro_x, tiempo);
      PANTALLA_JUEGO:  Jugar(centro_x, tiempo);
    end;
  end;

  fw_shutdown();
end.
