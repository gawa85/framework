{ Ejemplo 29 - Red: varios jugadores moviendo su cuadrado

  Cada ventana es un jugador: el cuadrado propio es amarillo y los de los
  demas, azules. Abrir el ejemplo dos (o mas) veces: el primero no encuentra
  a nadie y se vuelve servidor; los demas se conectan a el.

    Flechas / WASD   mover el cuadrado

  Para jugar entre dos computadoras, cambiar "localhost" por la IP del servidor.
  Mensajes: el cliente manda "x y"; el servidor reenvia "id x y" a los demas
  (y "id -9999 0" cuando alguien se va).

  Novedades: fw_net_host, fw_net_connect, fw_net_poll, fw_net_event_peer,
  fw_net_event_text, fw_net_send, fw_net_broadcast, fw_net_is_host, fw_random_randomize. }
program Red;

uses SysUtils, StrUtils, fw;

const
  PUERTO          = 5000;
  MAX_CLIENTES    = 8;
  MAX_JUGADORES   = 65;       { ids de los pares: el servidor es el 0 }
  LADO            = 20;       { del cuadrado, en pixeles }
  VELOCIDAD       = 150;      { pixeles por segundo }
  INTERVALO_ENVIO = 0.05;     { segundos: la posicion se manda 20 veces por segundo }
  FUERA           = -9999;    { x que avisa "este jugador se fue" }
  ESPACIO: TSysCharSet = [' '];

var
  jugadorX, jugadorY: Single;                       { el cuadrado propio }
  esperaEnvio: Single = 0;                          { segundos hasta el proximo envio }
  otrosX: array[0..MAX_JUGADORES - 1] of Single;    { los cuadrados de los demas, por id }
  otrosY: array[0..MAX_JUGADORES - 1] of Single;
  hayOtro: array[0..MAX_JUGADORES - 1] of Boolean;

{ Nadie contesto en el puerto: este programa pasa a ser el servidor }
procedure HacerseServidor;
begin
  if fw_net_host(PUERTO, MAX_CLIENTES) then
    WriteLn('Soy el servidor (puerto ', PUERTO, ')');
end;

procedure AnotarOtro(idJugador: LongInt; x, y: Single);
begin
  if (idJugador < 0) or (idJugador >= MAX_JUGADORES) then
    Exit;
  hayOtro[idJugador] := x > -9000;        { FUERA: se fue }
  otrosX[idJugador] := x;
  otrosY[idJugador] := y;
end;

{ Solo el servidor: un cliente se desconecto y se les avisa a los demas }
procedure SeFue(quien: LongInt);
begin
  if quien >= MAX_JUGADORES then
    Exit;
  hayOtro[quien] := False;
  fw_net_broadcast(IntToStr(quien) + ' ' + IntToStr(FUERA) + ' 0');
end;

procedure Recibir(quien: LongInt; const texto: String);
var
  idJugador, i: LongInt;
  x, y: Single;
  mensaje: String;
begin
  if fw_net_is_host() then
  begin
    { de un cliente llega "x y": se le agrega quien es y se reenvia a los demas }
    if WordCount(texto, ESPACIO) <> 2 then
      Exit;
    idJugador := quien;
    x := fw_parse_number(ExtractWord(1, texto, ESPACIO), 0);
    y := fw_parse_number(ExtractWord(2, texto, ESPACIO), 0);
    mensaje := IntToStr(idJugador) + ' ' + IntToStr(Round(x)) + ' ' + IntToStr(Round(y));
    for i := 0 to fw_net_peer_count() - 1 do
      if fw_net_peer(i) <> quien then
        fw_net_send(fw_net_peer(i), mensaje);
  end
  else
  begin
    { del servidor llega "id x y" }
    if WordCount(texto, ESPACIO) <> 3 then
      Exit;
    idJugador := Trunc(fw_parse_number(ExtractWord(1, texto, ESPACIO), -1));
    x := fw_parse_number(ExtractWord(2, texto, ESPACIO), 0);
    y := fw_parse_number(ExtractWord(3, texto, ESPACIO), 0);
  end;
  AnotarOtro(idJugador, x, y);
end;

procedure AtenderRed;
var evento, quien: LongInt;
begin
  evento := fw_net_poll();
  while evento <> FW_NET_NONE do
  begin
    quien := fw_net_event_peer();
    if (evento = FW_NET_DISCONNECTED) and not fw_net_is_host() and not fw_net_is_connected() then
      HacerseServidor
    else if evento = FW_NET_CONNECTED then
      WriteLn('Conectado: ', quien)
    else if (evento = FW_NET_DISCONNECTED) and fw_net_is_host() then
      SeFue(quien)
    else if evento = FW_NET_MESSAGE then
      Recibir(quien, fw_net_event_text());
    evento := fw_net_poll();
  end;
end;

procedure Mover;
begin
  jugadorX := fw_clamp(jugadorX + fw_axis_x() * VELOCIDAD * fw_delta(), 0, 640 - LADO);
  jugadorY := fw_clamp(jugadorY + fw_axis_y() * VELOCIDAD * fw_delta(), 0, 360 - LADO);
end;

procedure EnviarPosicion;
var posicion: String;
begin
  esperaEnvio := esperaEnvio - fw_delta();
  if (esperaEnvio > 0) or not fw_net_is_connected() then
    Exit;
  esperaEnvio := INTERVALO_ENVIO;

  posicion := IntToStr(Round(jugadorX)) + ' ' + IntToStr(Round(jugadorY));
  if fw_net_is_host() then
    fw_net_broadcast('0 ' + posicion)     { el servidor es el 0 }
  else
    fw_net_send(FW_NET_SERVER, posicion);
end;

procedure DibujarJugadores;
var i: LongInt;
begin
  for i := 0 to MAX_JUGADORES - 1 do
    if hayOtro[i] then
      fw_fill_rect(otrosX[i], otrosY[i], LADO, LADO, fw_rgb(90, 160, 255));
  fw_fill_rect(jugadorX, jugadorY, LADO, LADO, fw_rgb(255, 200, 60));
end;

procedure DibujarInterfaz;
var estado, texto: String;
begin
  estado := 'Buscando...';
  if fw_net_is_host() then
    estado := 'Servidor'
  else if fw_net_is_connected() then
    estado := 'Cliente';

  texto := estado + ' - ' + IntToStr(fw_net_peer_count()) + ' conectados';
  fw_draw_debug_text(texto, 8, 8, FW_WHITE);
end;

begin
  if not fw_init('29 - Red', 640, 360, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_random_randomize();                    { cada ventana arranca en otro lugar }
  fw_net_connect('localhost', PUERTO);      { si no hay nadie, sere el servidor }
  jugadorX := fw_random_float(40, 600);
  jugadorY := fw_random_float(40, 320);

  while fw_frame() do
  begin
    { red }
    AtenderRed;

    { entrada }
    Mover;
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();

    { logica }
    EnviarPosicion;

    { dibujo }
    fw_clear(fw_rgb(30, 34, 48));
    DibujarJugadores;

    { interfaz }
    DibujarInterfaz;
  end;

  fw_shutdown();
end.
