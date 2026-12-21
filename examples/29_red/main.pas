{ Ejemplo 29 - Red: varios jugadores moviendo su cuadrado.
  Abrir el ejemplo dos (o mas) veces: el primero no encuentra a nadie y se
  vuelve servidor; los demas se conectan a el. Flechas/WASD para moverse.
  Para jugar entre dos computadoras, cambiar "localhost" por la IP del servidor.
  Mensajes: el cliente manda "x y"; el servidor reenvia "id x y" a los demas.
  Novedades: fw_net_host, fw_net_connect, fw_net_poll, fw_net_event_peer,
  fw_net_event_text, fw_net_send, fw_net_broadcast, fw_net_is_host. }
program Red;

uses SysUtils, fw;

const
  PUERTO = 5000;
  MAXIMO = 65;

var
  ox, oy: array[0..MAXIMO - 1] of Single;      { los otros, por id (el servidor es el 0) }
  hay: array[0..MAXIMO - 1] of Boolean;
  x, y, envio, mx, my: Single;
  ev, de, ident, i: LongInt;
  partes: array of String;
  estado: String;

{ "a b c" -> ['a', 'b', 'c'] }
procedure Partir(const s: String);
var k, ini: LongInt;
begin
  SetLength(partes, 0);
  ini := 1;
  for k := 1 to Length(s) + 1 do
    if (k > Length(s)) or (s[k] = ' ') then
    begin
      if k > ini then
      begin
        SetLength(partes, Length(partes) + 1);
        partes[High(partes)] := Copy(s, ini, k - ini);
      end;
      ini := k + 1;
    end;
end;

begin
  if not fw_init('29 - Red', 640, 360, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_random_randomize();                             { cada ventana arranca en otro lugar }
  fw_net_connect('localhost', PUERTO);               { si no hay nadie, sere el servidor }
  x := fw_random_float(40, 600); y := fw_random_float(40, 320); envio := 0;

  while fw_frame() do
  begin
    ev := fw_net_poll();
    while ev <> FW_NET_NONE do
    begin
      de := fw_net_event_peer();
      if (ev = FW_NET_DISCONNECTED) and not fw_net_is_host() and not fw_net_is_connected() then
      begin
        if fw_net_host(PUERTO, 8) then WriteLn('Soy el servidor (puerto ', PUERTO, ')');
      end
      else if ev = FW_NET_CONNECTED then
        WriteLn('Conectado: ', de)
      else if (ev = FW_NET_DISCONNECTED) and fw_net_is_host() and (de < MAXIMO) then
      begin
        hay[de] := False;
        fw_net_broadcast(IntToStr(de) + ' -9999 0');  { avisar que se fue }
      end
      else if ev = FW_NET_MESSAGE then
      begin
        Partir(fw_net_event_text());
        ident := -1;
        if fw_net_is_host() and (Length(partes) = 2) then   { "x y": reenviar a los demas }
        begin
          ident := de;
          mx := fw_parse_number(partes[0], 0); my := fw_parse_number(partes[1], 0);
          for i := 0 to fw_net_peer_count() - 1 do
            if fw_net_peer(i) <> de then
              fw_net_send(fw_net_peer(i), IntToStr(de) + ' ' + partes[0] + ' ' + partes[1]);
        end
        else if not fw_net_is_host() and (Length(partes) = 3) then
        begin
          ident := Trunc(fw_parse_number(partes[0], -1));
          mx := fw_parse_number(partes[1], 0); my := fw_parse_number(partes[2], 0);
        end;
        if (ident >= 0) and (ident < MAXIMO) then
        begin
          hay[ident] := mx > -9000; ox[ident] := mx; oy[ident] := my;
        end;
      end;
      ev := fw_net_poll();
    end;

    x := fw_clamp(x + fw_axis_x() * 150 * fw_delta(), 0, 620);
    y := fw_clamp(y + fw_axis_y() * 150 * fw_delta(), 0, 340);
    envio := envio - fw_delta();
    if (envio <= 0) and fw_net_is_connected() then   { 20 veces por segundo }
    begin
      envio := 0.05;
      if fw_net_is_host() then fw_net_broadcast('0 ' + IntToStr(Round(x)) + ' ' + IntToStr(Round(y)))
      else fw_net_send(FW_NET_SERVER, IntToStr(Round(x)) + ' ' + IntToStr(Round(y)));
    end;

    fw_clear(fw_rgb(30, 34, 48));
    for i := 0 to MAXIMO - 1 do
      if hay[i] then fw_fill_rect(ox[i], oy[i], 20, 20, fw_rgb(90, 160, 255));
    fw_fill_rect(x, y, 20, 20, fw_rgb(255, 200, 60));
    if fw_net_is_host() then estado := 'Servidor'
    else if fw_net_is_connected() then estado := 'Cliente'
    else estado := 'Buscando...';
    fw_draw_debug_text(estado + ' - ' + IntToStr(fw_net_peer_count()) + ' conectados', 8, 8, FW_WHITE);
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
  end;

  fw_shutdown();
end.
