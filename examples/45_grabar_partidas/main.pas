{ Ejemplo 45 - Grabar y repetir partidas, entrada simulada

  Juntar monedas con un circulo. Se puede grabar una partida y verla otra
  vez identica (las monedas salen en los mismos lugares porque la semilla
  del azar tambien se graba), o dejar jugar a un piloto automatico que
  aprieta las flechas con fw_input_simulate_key, como si fuera una persona.
  Si se graba mientras juega el piloto, la grabacion es suya.

    Flechas / WASD   mover
    G                empezar / terminar de grabar (partida.rec)
    R                repetir la ultima grabacion (Esc la corta)
    P                piloto automatico si / no
    Esc              salir

  Para probar un juego sin tocarlo: FW_RECORD=partida.rec graba desde que
  arranca y FW_REPLAY=partida.rec la repite y sale solo al terminar.

  Novedades: fw_record_start, fw_record_stop, fw_record_is_active,
  fw_record_frames, fw_replay_start, fw_replay_stop, fw_replay_is_active,
  fw_replay_frame, fw_replay_length, fw_replay_live_key,
  fw_input_simulate_key. }
program GrabarPartidas;

uses SysUtils, fw;

const
  ANCHO_PANTALLA = 480;      { pantalla logica }
  ALTO_PANTALLA  = 270;
  VELOCIDAD      = 130;      { pixeles por segundo }
  RADIO_JUGADOR  = 8;
  RADIO_MONEDA   = 5;
  MONEDAS        = 5;
  ARCHIVO        = 'partida.rec';
  DIRECCIONES    = 4;
  { Las flechas que aprieta el piloto }
  FLECHAS: array[0..DIRECCIONES - 1] of LongInt =
    (FW_KEY_RIGHT, FW_KEY_LEFT, FW_KEY_DOWN, FW_KEY_UP);

var
  jugadorX, jugadorY: Single;
  monedasX, monedasY: array[0..MONEDAS - 1] of Single;
  puntos: LongInt;
  tiempo: Single;
  piloto: Boolean = False;
  sostenidas: array[0..DIRECCIONES - 1] of Boolean;   { flechas que el piloto tiene apretadas }
  dt: Single;
  d: LongInt;

procedure PonerMoneda(i: LongInt);
begin
  monedasX[i] := fw_random_float(20, ANCHO_PANTALLA - 20);
  monedasY[i] := fw_random_float(40, ALTO_PANTALLA - 20);
end;

{ Todo vuelve al principio: grabar y repetir arrancan desde aca }
procedure EmpezarPartida;
var
  i: LongInt;
begin
  fw_random_randomize();                 { grabando, la semilla queda en el archivo }
  jugadorX := ANCHO_PANTALLA / 2;
  jugadorY := ALTO_PANTALLA / 2;
  puntos := 0;
  tiempo := 0;
  for i := 0 to MONEDAS - 1 do
    PonerMoneda(i);
end;

procedure Grabar;
begin
  if fw_record_is_active() then
  begin
    fw_record_stop();
    Exit;
  end;
  if fw_record_start(ARCHIVO) then
    EmpezarPartida;
end;

{ El piloto suelta lo que tenia apretado: la repeticion trae su propia entrada }
procedure Apretar(direccion: LongInt; quiere: Boolean);
begin
  if sostenidas[direccion] = quiere then
    Exit;
  fw_input_simulate_key(FLECHAS[direccion], quiere);   { llega en el proximo frame }
  sostenidas[direccion] := quiere;
end;

procedure Repetir;
var
  d: LongInt;
begin
  piloto := False;
  for d := 0 to DIRECCIONES - 1 do
    Apretar(d, False);
  if fw_replay_start(ARCHIVO) then
    EmpezarPartida;
end;

{ Va hacia la moneda mas cercana apretando flechas, como una persona }
procedure Pilotear;
var
  cercana, i: LongInt;
  distancia, dx, dy: Single;
begin
  cercana := 0;
  for i := 1 to MONEDAS - 1 do
  begin
    distancia := fw_distance(jugadorX, jugadorY, monedasX[i], monedasY[i]);
    if distancia < fw_distance(jugadorX, jugadorY, monedasX[cercana], monedasY[cercana]) then
      cercana := i;
  end;
  dx := monedasX[cercana] - jugadorX;
  dy := monedasY[cercana] - jugadorY;
  Apretar(0, dx > 3);
  Apretar(1, dx < -3);
  Apretar(2, dy > 3);
  Apretar(3, dy < -3);
end;

procedure MoverJugador(dt: Single);
begin
  jugadorX := jugadorX + fw_axis_x() * VELOCIDAD * dt;
  jugadorY := jugadorY + fw_axis_y() * VELOCIDAD * dt;
  jugadorX := fw_clamp(jugadorX, RADIO_JUGADOR, ANCHO_PANTALLA - RADIO_JUGADOR);
  jugadorY := fw_clamp(jugadorY, 30, ALTO_PANTALLA - RADIO_JUGADOR);
end;

procedure JuntarMonedas;
var
  i: LongInt;
  distancia: Single;
begin
  for i := 0 to MONEDAS - 1 do
  begin
    distancia := fw_distance(jugadorX, jugadorY, monedasX[i], monedasY[i]);
    if distancia < RADIO_JUGADOR + RADIO_MONEDA then
    begin
      puntos := puntos + 1;
      PonerMoneda(i);
    end;
  end;
end;

procedure DibujarJuego;
var
  i: LongInt;
  color: FwColor;
begin
  fw_clear(fw_rgb(24, 28, 36));
  for i := 0 to MONEDAS - 1 do
    fw_fill_circle(monedasX[i], monedasY[i], RADIO_MONEDA, fw_rgb(250, 210, 60));
  color := fw_rgb(90, 150, 255);
  if piloto then
    color := fw_rgb(120, 220, 140);
  fw_fill_circle(jugadorX, jugadorY, RADIO_JUGADOR, color);
end;

procedure DibujarInterfaz;
var
  texto: String;
begin
  fw_fill_rect(0, 0, ANCHO_PANTALLA, 26, fw_rgba(0, 0, 0, 150));
  texto := 'Puntos ' + IntToStr(puntos) + '   Tiempo ' + FormatFloat('0.0', tiempo);
  fw_draw_debug_text(texto, 4, 4, FW_WHITE);
  if fw_record_is_active() then
  begin
    texto := 'GRABANDO  ' + IntToStr(fw_record_frames()) + ' frames  (G termina)';
    fw_draw_debug_text(texto, 4, 15, FW_RED);
  end
  else if fw_replay_is_active() then
  begin
    texto := 'REPITIENDO  ' + IntToStr(fw_replay_frame()) + ' / ' + IntToStr(fw_replay_length()) +
             '  (Esc corta)';
    fw_draw_debug_text(texto, 4, 15, fw_rgb(120, 200, 255));
  end
  else
    fw_draw_debug_text('G grabar   R repetir   P piloto', 4, 15, fw_rgb(180, 180, 190));
end;

begin
  if not fw_init('45 - Grabar y repetir partidas', ANCHO_PANTALLA * 2, ALTO_PANTALLA * 2, 0) then
    Halt(1);
  fw_set_logical_size(ANCHO_PANTALLA, ALTO_PANTALLA, FW_SCALE_LETTERBOX);
  EmpezarPartida;

  while fw_frame() do
  begin
    dt := fw_delta();

    { entrada: repitiendo, el teclado real no le llega al juego }
    if fw_replay_is_active() then
    begin
      if fw_replay_live_key() = FW_KEY_ESCAPE then
        fw_replay_stop();
    end
    else
    begin
      if fw_was_key_pressed(FW_KEY_ESCAPE) then
        fw_quit();
      if fw_was_key_pressed(FW_KEY_G) then
        Grabar;
      if fw_was_key_pressed(FW_KEY_R) then
        Repetir;
      if fw_was_key_pressed(FW_KEY_P) then
        piloto := not piloto;
      if piloto then
        Pilotear
      else
        for d := 0 to DIRECCIONES - 1 do
          Apretar(d, False);
    end;

    { logica }
    tiempo := tiempo + dt;
    MoverJugador(dt);
    JuntarMonedas;

    { dibujo }
    DibujarJuego;

    { interfaz }
    DibujarInterfaz;
  end;

  fw_shutdown();
end.
