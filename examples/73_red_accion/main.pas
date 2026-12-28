{ Ejemplo 73 - Red de accion: sala, prediccion e interpolacion
  
  Abrirlo dos (o mas) veces. Cada uno busca partidas en la red local; si no
  encuentra ninguna, abre la suya (servidor) y los que vienen despues la
  encuentran y entran. En la sala cada uno aprieta Enter cuando esta listo
  y, con todos listos, el servidor arranca. En la arena cada uno mueve su
  circulo: el servidor manda, cada cliente predice lo propio (no espera la
  respuesta para moverse) y ve a los demas interpolados.
  
    Flechas / WASD   mover              L   lag simulado: 0, 100 o 250 ms
    Enter            listo (en la sala) P   perder el 10% de los paquetes
    Esc              salir              O   prediccion si / no
  
  El aro es donde el servidor dice que esta cada uno. Sin prediccion el
  propio circulo va detras del aro y se siente pesado; con prediccion va
  adelante y el servidor lo alcanza.
  
  Novedades: fw_link_host, fw_link_connect, fw_link_discover, fw_link_poll,
  fw_link_event_peer, fw_link_event_address, fw_link_me, fw_link_ping,
  fw_link_simulate, fw_link_peer_count, fw_link_peer, fw_lobby_set_name,
  fw_lobby_set_ready, fw_lobby_count, fw_lobby_player, fw_lobby_name,
  fw_lobby_is_ready, fw_lobby_all_ready, fw_lobby_start, fw_lobby_started,
  fw_replica_set, fw_replica_remove, fw_replica_next_input,
  fw_replica_input_buttons, fw_replica_send_input, fw_replica_pending_count,
  fw_replica_pending_buttons, fw_replica_count, fw_replica_id, fw_replica_x,
  fw_replica_y, fw_replica_latest_x, fw_replica_latest_y. }
program RedAccion;

uses SysUtils, fw;

const
  ANCHO = 480;
  ALTO = 270;
  PUERTO = 5000;
  PASOS = 60;              { pasos por segundo, iguales en todos }
  VELOCIDAD = 120;         { pixeles por segundo }
  RADIO = 10;
  MAX_JUGADORES = 33;      { numeros de par: el servidor es el 1 }
  TIEMPO_BUSCAR = 0.6;     { segundos esperando respuestas de otras partidas }

  IZQUIERDA = 1;
  DERECHA = 2;
  ARRIBA = 4;
  ABAJO = 8;

  BUSCANDO = 0;
  SALA = 1;
  ARENA = 2;

  LAGS: array[0..2] of Single = (0, 100, 250);

var
  fase: LongInt = BUSCANDO;
  espera: Single = TIEMPO_BUSCAR;
  listo: Boolean = False;
  nombrePuesto: Boolean = False;
  lagElegido: LongInt = 0;
  perdida: Boolean = False;
  prediccion: Boolean = True;
  jugadorX: array[0..MAX_JUGADORES - 1] of Single;      { servidor: la verdad }
  jugadorY: array[0..MAX_JUGADORES - 1] of Single;
  hayJugador: array[0..MAX_JUGADORES - 1] of Boolean;
  mioX: Single = 0;                                     { cliente: lo propio, predicho }
  mioY: Single = 0;

function ColorDe(par: LongInt): FwColor;
begin
  if par mod 4 = 1 then
    Exit(fw_rgb(240, 200, 60));
  if par mod 4 = 2 then
    Exit(fw_rgb(90, 170, 250));
  if par mod 4 = 3 then
    Exit(fw_rgb(240, 100, 90));
  Result := fw_rgb(120, 220, 120);
end;

function BotonesApretados: LongInt;
var
  botones: LongInt;
begin
  botones := 0;
  if fw_is_key_down(FW_KEY_LEFT) or fw_is_key_down(FW_KEY_A) then
    botones := botones or IZQUIERDA;
  if fw_is_key_down(FW_KEY_RIGHT) or fw_is_key_down(FW_KEY_D) then
    botones := botones or DERECHA;
  if fw_is_key_down(FW_KEY_UP) or fw_is_key_down(FW_KEY_W) then
    botones := botones or ARRIBA;
  if fw_is_key_down(FW_KEY_DOWN) or fw_is_key_down(FW_KEY_S) then
    botones := botones or ABAJO;
  Result := botones;
end;

{ Un paso de movimiento: lo usan el servidor (la verdad) y el cliente (la prediccion) }
procedure Mover(var x, y: Single; botones: LongInt);
var
  paso: Single;
begin
  paso := VELOCIDAD / PASOS;
  if (botones and IZQUIERDA) <> 0 then
    x := x - paso;
  if (botones and DERECHA) <> 0 then
    x := x + paso;
  if (botones and ARRIBA) <> 0 then
    y := y - paso;
  if (botones and ABAJO) <> 0 then
    y := y + paso;
  x := fw_clamp(x, RADIO, ANCHO - RADIO);
  y := fw_clamp(y, 40 + RADIO, ALTO - RADIO);
end;

procedure AgregarJugador(par: LongInt);
begin
  hayJugador[par] := True;
  jugadorX[par] := 40.0 + par * 50;
  jugadorY[par] := 150;
end;

procedure SacarJugador(par: LongInt);
begin
  hayJugador[par] := False;
  fw_replica_remove(par);
end;

{ Nadie contesto: se abre una partida; si el puerto ya esta tomado, hay una aca }
procedure DejarDeBuscar;
begin
  if fw_link_host(PUERTO, 8, 'Arena del ejemplo 73') then
    AgregarJugador(FW_LINK_SERVER)
  else
    fw_link_connect('127.0.0.1', PUERTO);
  fase := SALA;
end;

procedure LeerRed;
var
  evento, par: LongInt;
begin
  evento := fw_link_poll();
  while evento <> FW_LINK_NONE do
  begin
    par := fw_link_event_peer();
    if (evento = FW_LINK_FOUND) and (fase = BUSCANDO) then
    begin
      fw_link_connect(fw_link_event_address(), 0);
      fase := SALA;
    end;
    if (evento = FW_LINK_CONNECTED) and fw_link_is_host() then
    begin
      AgregarJugador(par);
      if fase = ARENA then
        fw_lobby_start('arena');                     { para el que entra tarde }
    end;
    if (evento = FW_LINK_DISCONNECTED) and fw_link_is_host() then
      SacarJugador(par);
    if (evento = FW_LINK_DISCONNECTED) and (par = FW_LINK_SERVER) then
      fw_quit();                                     { el servidor se fue }
    evento := fw_link_poll();
  end;
end;

procedure CambiarRed;
var
  perder: Single;
begin
  perder := 0;
  if perdida then
    perder := 10;
  fw_link_simulate(LAGS[lagElegido], LAGS[lagElegido] / 5, perder);
end;

procedure ManejarTeclas;
begin
  if fw_was_key_pressed(FW_KEY_ESCAPE) then
    fw_quit();
  if fw_was_key_pressed(FW_KEY_L) then
  begin
    lagElegido := (lagElegido + 1) mod 3;
    CambiarRed;
  end;
  if fw_was_key_pressed(FW_KEY_P) then
  begin
    perdida := not perdida;
    CambiarRed;
  end;
  if fw_was_key_pressed(FW_KEY_O) then
    prediccion := not prediccion;
  if (fase = SALA) and fw_was_key_pressed(FW_KEY_ENTER) then
  begin
    listo := not listo;
    fw_lobby_set_ready(listo);
  end;
end;

procedure ActualizarSala;
begin
  if (not nombrePuesto) and (fw_link_me() <> 0) then
  begin
    fw_lobby_set_name(PChar('Jugador ' + IntToStr(fw_link_me())));
    nombrePuesto := True;
  end;
  if fw_link_is_host() and fw_lobby_all_ready() then
    fw_lobby_start('arena');
  if fw_lobby_started() then
    fase := ARENA;
end;

{ El servidor aplica las entradas de cada cliente, mueve lo suyo y manda la foto }
procedure PasoServidor;
var
  i, par: LongInt;
begin
  Mover(jugadorX[FW_LINK_SERVER], jugadorY[FW_LINK_SERVER], BotonesApretados);
  for i := 0 to fw_link_peer_count() - 1 do
  begin
    par := fw_link_peer(i);
    while fw_replica_next_input(par) do
      Mover(jugadorX[par], jugadorY[par], fw_replica_input_buttons());
  end;
  for par := 1 to MAX_JUGADORES - 1 do
    if hayJugador[par] then
      fw_replica_set(par, jugadorX[par], jugadorY[par], 0, 0);
end;

{ El cliente manda lo que aprieta y predice: lo ultimo del servidor + lo no confirmado }
procedure PasoCliente;
var
  yo, i: LongInt;
begin
  yo := fw_link_me();
  fw_replica_send_input(BotonesApretados, 0, 0);
  if not fw_replica_exists(yo) then
    Exit;
  mioX := fw_replica_latest_x(yo);
  mioY := fw_replica_latest_y(yo);
  for i := 0 to fw_replica_pending_count() - 1 do
    Mover(mioX, mioY, fw_replica_pending_buttons(i));
end;

procedure DibujarSala;
var
  i, par: LongInt;
  estado: String;
begin
  fw_draw_debug_text('SALA DE ESPERA', 180, 60, FW_WHITE);
  for i := 0 to fw_lobby_count() - 1 do
  begin
    par := fw_lobby_player(i);
    if fw_lobby_is_ready(par) then
      estado := 'listo'
    else
      estado := '...';
    fw_draw_debug_text(PChar(Format('%-12s %s', [fw_lobby_name(par), estado])), 160,
                       90 + i * 14, ColorDe(par));
  end;
  fw_draw_debug_text('Enter: listo', 180, 220, fw_rgb(160, 160, 170));
end;

procedure DibujarJugador(id: LongInt);
var
  x, y: Single;
  propio: Boolean;
begin
  x := fw_replica_x(id);
  y := fw_replica_y(id);
  propio := (id = fw_link_me()) and not fw_link_is_host();
  if propio and prediccion then
  begin
    x := mioX;
    y := mioY;
  end;
  if propio and not prediccion then
  begin
    x := fw_replica_latest_x(id);
    y := fw_replica_latest_y(id);
  end;
  fw_fill_circle(x, y, RADIO, ColorDe(id));
  fw_draw_circle(fw_replica_latest_x(id), fw_replica_latest_y(id), RADIO + 3, FW_WHITE);
end;

procedure DibujarArena;
var
  i: LongInt;
begin
  fw_fill_rect(0, 40, ANCHO, ALTO - 40, fw_rgb(30, 34, 44));
  for i := 0 to fw_replica_count() - 1 do
    DibujarJugador(fw_replica_id(i));
end;

procedure DibujarEstado;
var
  papel, textoPerdida, textoPrediccion: String;
  ping: Single;
begin
  papel := 'cliente';
  ping := fw_link_ping(FW_LINK_SERVER);
  if fw_link_is_host() then
  begin
    papel := 'servidor';
    ping := 0;
  end;
  textoPerdida := 'no';
  if perdida then
    textoPerdida := '10%';
  textoPrediccion := 'no';
  if prediccion then
    textoPrediccion := 'si';
  fw_draw_debug_text(PChar(Format('%s %d  ping %3.0f ms  lag %3.0f  perdida %s  prediccion %s',
                     [papel, fw_link_me(), ping, LAGS[lagElegido], textoPerdida,
                      textoPrediccion])), 6, 8, FW_WHITE);
  fw_draw_debug_text(PChar(Format('sin confirmar: %d   L lag  P perdida  O prediccion',
                     [fw_replica_pending_count()])), 6, 22, fw_rgb(160, 160, 170));
end;

begin
  if not fw_init('73 - Red de accion', ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
  fw_set_fixed_step(PASOS);
  fw_link_discover(PUERTO);

  while fw_frame() do
  begin
    LeerRed;
    ManejarTeclas;
    if fase = BUSCANDO then
    begin
      espera := espera - fw_delta();
      if espera <= 0 then
        DejarDeBuscar;
    end;
    if fase = SALA then
      ActualizarSala;
    while fw_fixed_update() do
    begin
      if (fase = ARENA) and fw_link_is_host() then
        PasoServidor;
      if (fase = ARENA) and not fw_link_is_host() then
        PasoCliente;
    end;
    fw_clear(fw_rgb(16, 18, 24));
    if fase = BUSCANDO then
      fw_draw_debug_text('buscando partidas...', 170, 130, FW_WHITE);
    if fase = SALA then
      DibujarSala;
    if fase = ARENA then
      DibujarArena;
    DibujarEstado;
  end;

  fw_shutdown();
end.
