{ Ejemplo 85 - Consola: comandos y variables para probar el juego en vivo

  La tecla de arriba a la izquierda (la de º) abre la consola. Ahi se
  cambian variables mientras el juego corre y se dan ordenes de prueba.
  Mientras esta abierta el juego no ve el teclado.

    flechas  mover                     º  abrir / cerrar la consola
    En la consola: velocidad 4, color rojo, dar pocion 3, ir 40 60, dios,
    ayuda, vars, tiempo 0.5 ... Tab completa, flechas: lo anterior.

  Novedades: fw_cvar_add, fw_cvar_add_text, fw_cvar_get, fw_cvar_get_text,
  fw_cvar_set_file, fw_console_add_command, fw_console_next,
  fw_console_command, fw_console_arg, fw_console_arg_number, fw_console_print. }
program Consola;

uses SysUtils, fw;

const
  ANCHO = 320;
  ALTO = 180;
  COSAS = 6;

var
  x: LongInt = 150;
  y: LongInt = 100;
  dios: Boolean = False;
  nombres: array[0..COSAS - 1] of AnsiString;
  cantidades: array[0..COSAS - 1] of LongInt;
  cuantas: LongInt = 0;

procedure PrepararConsola;
begin
  fw_cvar_add('velocidad', 2, 1, 6, 'pixeles por frame');
  fw_cvar_add_text('color', 'azul', 'azul, rojo o verde');
  fw_console_add_command('dar', 'dar <cosa> [cantidad]');
  fw_console_add_command('ir', 'ir <x> <y>');
  fw_console_add_command('dios', 'no te hacen dano');
  fw_cvar_set_file('85_consola.cfg');
end;

procedure Dar(cosa: AnsiString; cantidad: LongInt);
var
  i: LongInt;
  aviso: AnsiString;
begin
  for i := 0 to cuantas - 1 do
    if nombres[i] = cosa then
    begin
      cantidades[i] := cantidades[i] + cantidad;
      Exit;
    end;
  if cuantas = COSAS then
    Exit;
  nombres[cuantas] := cosa;
  cantidades[cuantas] := cantidad;
  cuantas := cuantas + 1;
  aviso := 'tenes ' + cosa + ' nuevo';
  fw_console_print(PChar(aviso));
end;

procedure LeerComandos;
var
  orden: AnsiString;
begin
  while fw_console_next() do
  begin
    orden := fw_console_command();
    if (orden = 'dar') and (fw_console_arg_count() > 1) then
      Dar(fw_console_arg(1), Trunc(fw_console_arg_number(2, 1)));
    if orden = 'ir' then
    begin
      x := Trunc(fw_console_arg_number(1, x));
      y := Trunc(fw_console_arg_number(2, y));
    end;
    if orden = 'dios' then
    begin
      dios := not dios;
      if dios then
        fw_console_print('modo dios: si')
      else
        fw_console_print('modo dios: no');
    end;
  end;
end;

procedure Mover;
var
  paso: LongInt;
begin
  paso := Trunc(fw_cvar_get('velocidad'));
  if fw_is_key_down(FW_KEY_LEFT) then x := x - paso;
  if fw_is_key_down(FW_KEY_RIGHT) then x := x + paso;
  if fw_is_key_down(FW_KEY_UP) then y := y - paso;
  if fw_is_key_down(FW_KEY_DOWN) then y := y + paso;
end;

function ColorElegido: FwColor;
var
  nombre: AnsiString;
begin
  nombre := fw_cvar_get_text('color');
  if nombre = 'rojo' then
    ColorElegido := fw_rgb(230, 80, 70)
  else if nombre = 'verde' then
    ColorElegido := fw_rgb(110, 210, 110)
  else
    ColorElegido := fw_rgb(90, 150, 240);
end;

procedure Dibujar;
var
  i: LongInt;
  linea: AnsiString;
begin
  fw_clear(fw_rgb(22, 24, 30));
  fw_fill_rect(x - 8, y - 8, 16, 16, ColorElegido);
  if dios then
    fw_draw_rect(x - 11, y - 11, 22, 22, FW_YELLOW);
  fw_draw_debug_text('Mochila:', 8, 100, FW_WHITE);
  for i := 0 to cuantas - 1 do
  begin
    linea := Format('%s x%d', [nombres[i], cantidades[i]]);
    fw_draw_debug_text(PChar(linea), 8, 112 + i * 10, fw_rgb(200, 200, 160));
  end;
  linea := Format('velocidad %d', [Trunc(fw_cvar_get('velocidad'))]);
  fw_draw_debug_text(PChar(linea), 230, ALTO - 12, fw_rgb(150, 160, 180));
  fw_draw_debug_text('tecla junto al 1: consola', 8, ALTO - 12, fw_rgb(150, 160, 180));
end;

begin
  if not fw_init('85 - Consola', ANCHO * 3, ALTO * 3, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
  PrepararConsola;

  while fw_frame() do
  begin
    if fw_was_key_pressed(FW_KEY_ESCAPE) then
      fw_quit();
    LeerComandos;
    Mover;
    Dibujar;
  end;

  fw_shutdown();
end.
