{ Ejemplo 07 - Texto y menu
  Pantalla de titulo con menu (teclado o mouse) y una pantalla para
  escribir el nombre del jugador (acepta acentos y enie).
  Novedades: fw_font_load, fw_draw_text_aligned, fw_text_width,
  fw_text_input_start/get/stop y una maquina de estados simple.
  Fuente: DejaVu Sans (licencia libre, ver assets/DejaVu-LICENSE.txt). }
program TextoYMenu;

{$codepage utf8}   { los textos con acentos de este archivo son UTF-8 }

uses fw;

type
  { Pascal no distingue mayusculas: los estados llevan prefijo para no
    chocar con la variable "nombre" }
  TEstado = (EST_MENU, EST_NOMBRE, EST_JUGANDO);

const
  OPCIONES: array[0..2] of UTF8String = ('Jugar', 'Cambiar nombre', 'Salir');
  PEDIR_NOMBRE: UTF8String = 'Escribí tu nombre:';
  HOLA: UTF8String = '¡Hola, ';

var
  titulo, texto: FwFont;
  estado: TEstado;
  sel, i, n: LongInt;
  nombre, nuevo: UTF8String;
  cx, t, y, w: Single;
  elegir: Boolean;

begin
  if not fw_init('07 - Texto y menu', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);

  fw_set_logical_size(640, 360, FW_SCALE_LETTERBOX);
  fw_set_clear_color(fw_rgb(24, 20, 44));

  titulo := fw_font_load('assets/DejaVuSans-Bold.ttf', 48);
  texto  := fw_font_load('assets/DejaVuSans.ttf', 24);
  if (titulo = FW_NONE) or (texto = FW_NONE) then
  begin
    WriteLn('Faltan fuentes: ', fw_last_error());
    fw_shutdown();
    Halt(1);
  end;

  nombre := 'Jugador';
  estado := EST_MENU;
  sel := 0;

  while fw_frame() do
  begin
    cx := fw_screen_width() / 2;
    t := fw_time();

    case estado of
    EST_MENU:
      begin
        { Teclado: arriba/abajo cambia la opcion }
        if fw_was_key_pressed(FW_KEY_UP) or fw_was_key_pressed(FW_KEY_W) then sel := (sel + 2) mod 3;
        if fw_was_key_pressed(FW_KEY_DOWN) or fw_was_key_pressed(FW_KEY_S) then sel := (sel + 1) mod 3;
        elegir := fw_was_key_pressed(FW_KEY_ENTER) or fw_was_key_pressed(FW_KEY_SPACE);

        fw_draw_text_aligned(titulo, 'Mi Juego', cx, 50, FW_ALIGN_CENTER, fw_hsv(t * 40, 0.6, 1, 1));

        for i := 0 to 2 do
        begin
          y := 170 + i * 44;
          w := fw_text_width(texto, OPCIONES[i]);
          { Mouse: pasar por encima selecciona, click elige }
          if fw_point_in_rect(fw_mouse_x(), fw_mouse_y(), cx - w / 2, y, w, fw_text_height(texto)) then
          begin
            if (fw_mouse_dx() <> 0) or (fw_mouse_dy() <> 0) then sel := i;
            if fw_was_mouse_pressed(FW_MOUSE_LEFT) then begin sel := i; elegir := True; end;
          end;
          if i = sel then
            fw_draw_text_aligned(texto, '> ' + OPCIONES[i] + ' <', cx, y, FW_ALIGN_CENTER, FW_YELLOW)
          else
            fw_draw_text_aligned(texto, OPCIONES[i], cx, y, FW_ALIGN_CENTER, FW_GRAY);
        end;

        fw_draw_text(texto, 'Jugador: ' + nombre, 16, 320, FW_WHITE);

        if elegir then
          case sel of
            0: estado := EST_JUGANDO;
            1: begin estado := EST_NOMBRE; fw_text_input_start(); end;
            2: fw_quit();
          end;
      end;

    EST_NOMBRE:
      begin
        { Lo tipeado en este frame (UTF-8: acentos y enie incluidos) }
        nuevo := fw_text_input_get();
        if Length(nombre) + Length(nuevo) < 32 then nombre := nombre + nuevo;

        if fw_was_key_pressed(FW_KEY_BACKSPACE) and (Length(nombre) > 0) then
        begin
          n := Length(nombre);                           { borrar un caracter UTF-8 }
          while (n > 1) and ((Ord(nombre[n]) and $C0) = $80) do Dec(n);
          SetLength(nombre, n - 1);
        end;
        if fw_was_key_pressed(FW_KEY_ENTER) or fw_was_key_pressed(FW_KEY_ESCAPE) then
        begin
          fw_text_input_stop();
          estado := EST_MENU;
        end;

        fw_draw_text_aligned(texto, PEDIR_NOMBRE, cx, 120, FW_ALIGN_CENTER, FW_WHITE);
        fw_draw_rect(cx - 160, 165, 320, 44, FW_WHITE);
        w := fw_text_width(texto, nombre);
        fw_draw_text(texto, nombre, cx - w / 2, 172, FW_YELLOW);
        if Frac(t) < 0.5 then                           { cursor que parpadea }
          fw_fill_rect(cx + w / 2 + 3, 172, 2, fw_text_height(texto), FW_YELLOW);
        fw_draw_text_aligned(FW_NONE, 'Enter: aceptar', cx, 240, FW_ALIGN_CENTER, FW_GRAY);
      end;

    EST_JUGANDO:
      begin
        if fw_was_key_pressed(FW_KEY_ESCAPE) then estado := EST_MENU;
        fw_draw_text_aligned(titulo, HOLA + nombre + '!', cx, 140 + Sin(t * 3) * 12,
                             FW_ALIGN_CENTER, FW_ORANGE);
        fw_draw_text_aligned(FW_NONE, 'Esc: volver al menu', cx, 300, FW_ALIGN_CENTER, FW_GRAY);
      end;
    end;
  end;

  fw_shutdown();
end.
