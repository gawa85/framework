{ Ejemplo 84 - Caja negra: que queda cuando el juego se cae o se cuelga

  Con FW_INIT_BLACKBOX el motor graba la partida y vigila. Si el juego se
  cae o deja de responder, escribe un informe (motivo, pila de llamadas,
  ultimos mensajes, notas del juego) y la partida hasta ese momento, para
  repetirla con FW_REPLAY. Al abrir el juego otra vez, muestra el informe.

    flechas  mover el cuadrado              I  escribir un informe ya mismo
    1        romper el juego (un error)     2  colgarlo 5 segundos
    Enter    cerrar el informe              Esc  salir

  Novedades: FW_INIT_BLACKBOX, fw_blackbox_note, fw_blackbox_report,
  fw_blackbox_pending, fw_blackbox_pending_text, fw_blackbox_dismiss,
  fw_blackbox_set_hang_seconds. }
program CajaNegra;

uses SysUtils, fw;

const
  ANCHO = 320;
  ALTO = 180;

var
  x: Single = 150;
  y: Single = 90;
  aviso: Single = 0;
  dt: Single;
  textoError: AnsiString;

procedure Romper;
var
  nada, resultado: LongInt;
begin
  nada := 0;
  resultado := 10 div nada;          { dividir por cero: un error de Pascal }
  x := x + resultado;
end;

procedure Mover(paso: Single);
var
  posicion: AnsiString;
begin
  if fw_is_key_down(FW_KEY_LEFT) then x := x - 80 * paso;
  if fw_is_key_down(FW_KEY_RIGHT) then x := x + 80 * paso;
  if fw_is_key_down(FW_KEY_UP) then y := y - 80 * paso;
  if fw_is_key_down(FW_KEY_DOWN) then y := y + 80 * paso;
  posicion := Format('%d, %d', [Trunc(x), Trunc(y)]);
  fw_blackbox_note('posicion', PChar(posicion));
  if x < ANCHO / 2 then
    fw_blackbox_note('zona', 'oeste')
  else
    fw_blackbox_note('zona', 'este');
end;

procedure Teclas;
begin
  if fw_was_key_pressed(FW_KEY_ESCAPE) then
    fw_quit();
  if fw_was_key_pressed(FW_KEY_1) then
    Romper;
  if fw_was_key_pressed(FW_KEY_2) then
    fw_sleep_ms(5000);               { el vigilante avisa a los 3 segundos }
  if fw_was_key_pressed(FW_KEY_I) then
  begin
    fw_blackbox_report('el jugador aviso un problema');
    aviso := 3;
  end;
end;

procedure MostrarInforme;
begin
  fw_clear(fw_rgb(40, 16, 16));
  fw_draw_debug_text('La vez anterior el juego termino mal:', 8, 6, fw_rgb(255, 200, 120));
  fw_draw_text_wrapped(FW_NONE, fw_blackbox_pending_text(), 8, 20, ANCHO - 16, FW_ALIGN_LEFT,
                       FW_WHITE);
  fw_draw_debug_text('Enter: seguir', 8, ALTO - 12, fw_rgb(255, 200, 120));
  if fw_was_key_pressed(FW_KEY_ENTER) then
    fw_blackbox_dismiss();
end;

procedure Dibujar;
begin
  fw_clear(fw_rgb(16, 20, 28));
  fw_draw_line(ANCHO / 2, 0, ANCHO / 2, ALTO, fw_rgb(40, 50, 70));
  fw_fill_rect(x - 6, y - 6, 12, 12, fw_rgb(120, 200, 255));
  fw_draw_debug_text('1: romper  2: colgar  I: informe', 8, 6, FW_WHITE);
  if fw_blackbox_running() then
    fw_draw_debug_text('caja negra: vigilando', 8, 18, fw_rgb(140, 220, 140))
  else
    fw_draw_debug_text('caja negra: apagada', 8, 18, fw_rgb(140, 220, 140));
  if aviso > 0 then
    fw_draw_debug_text('informe escrito en la carpeta cajanegra', 8, ALTO - 12, FW_YELLOW);
end;

begin
  if not fw_init('84 - Caja negra', ANCHO * 3, ALTO * 3, FW_INIT_RESIZABLE or FW_INIT_BLACKBOX) then
    Halt(1);
  fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
  fw_blackbox_set_hang_seconds(3);
  fw_blackbox_note('version', '1.0 de prueba');

  try
    while fw_frame() do
    begin
      if fw_blackbox_pending() then
      begin
        MostrarInforme;
        continue;
      end;
      dt := fw_delta();
      aviso := aviso - dt;
      Teclas;
      Mover(dt);
      Dibujar;
    end;
  except
    { Los errores de Pascal los atrapa Pascal: se le pasan a la caja negra }
    on E: Exception do
    begin
      textoError := 'error de Pascal: ' + E.ClassName + ': ' + E.Message;
      fw_blackbox_report(PChar(textoError));
      fw_shutdown();
      Halt(1);
    end;
  end;

  fw_shutdown();
end.
