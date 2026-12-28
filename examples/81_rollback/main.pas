{ Ejemplo 81 - Rollback: pelea en red sin esperar al otro

  Dos luchadores en una arena. El jugador 2 "llega tarde": sus botones
  tardan unos frames, como en una red con demora. El motor adivina lo que
  hizo (lo mismo que antes), simula igual, y cuando llegan sus botones de
  verdad vuelve atras y corrige en el mismo cuadro. Arriba se ve cuantas
  correcciones hubo y cuantos frames tuvo que rehacer.

    Jugador 1: A D mover, W saltar, F golpe
    Jugador 2: flechas, Enter golpe
    L  demora del jugador 2 (0, 4 u 8 frames)
    H  ser servidor    C  conectarse a esta PC (en red cada uno usa A D W F)
    Esc  salir

  Novedades: fw_rollback_start, fw_rollback_set_input, fw_rollback_next_frame,
  fw_rollback_input, fw_rollback_get, fw_rollback_set, fw_rollback_random,
  fw_rollback_resimulating, fw_rollback_set_lag, fw_rollback_rollbacks,
  fw_rollback_last_depth, fw_rollback_confirmed_frame, fw_rollback_me. }
program Rollback;

uses SysUtils, fw;

const
  ANCHO = 320;
  ALTO = 180;
  PUERTO = 5300;
  DEMORA_RED = 2;
  PISO = 140;

  { Botones: un bit cada uno }
  IZQUIERDA = 1;
  DERECHA = 2;
  SALTO = 4;
  GOLPE = 8;

  { El estado vive en el motor: 5 enteros por luchador }
  CAMPO_X = 0;
  CAMPO_Y = 1;
  CAMPO_VY = 2;
  VIDA = 3;
  ESPERA = 4;
  CAMPOS = 5;
  ESTADO = CAMPOS * 2;

  DEMORAS: array[0..2] of LongInt = (0, 4, 8);

var
  demora: LongInt = 1;
  sonidoGolpe: FwSound;

function Campo(jugador, cual: LongInt): LongInt;
begin
  Result := fw_rollback_get(jugador * CAMPOS + cual);
end;

procedure Poner(jugador, cual, valor: LongInt);
begin
  fw_rollback_set(jugador * CAMPOS + cual, valor);
end;

procedure EmpezarSinRed;
begin
  fw_rollback_start(2, DEMORA_RED, ESTADO);
  fw_rollback_set_lag(1, DEMORAS[demora]);
end;

function BotonesJugador1: LongInt;
begin
  Result := 0;
  if fw_is_key_down(FW_KEY_A) then
    Result := Result or IZQUIERDA;
  if fw_is_key_down(FW_KEY_D) then
    Result := Result or DERECHA;
  if fw_is_key_down(FW_KEY_W) then
    Result := Result or SALTO;
  if fw_is_key_down(FW_KEY_F) then
    Result := Result or GOLPE;
end;

function BotonesJugador2: LongInt;
begin
  Result := 0;
  if fw_is_key_down(FW_KEY_LEFT) then
    Result := Result or IZQUIERDA;
  if fw_is_key_down(FW_KEY_RIGHT) then
    Result := Result or DERECHA;
  if fw_is_key_down(FW_KEY_UP) then
    Result := Result or SALTO;
  if fw_is_key_down(FW_KEY_ENTER) then
    Result := Result or GOLPE;
end;

{ ---- La simulacion: solo enteros, solo con lo que guarda el motor ---- }
procedure Mover(j, botones: LongInt);
var
  x, y, vy: LongInt;
begin
  x := Campo(j, CAMPO_X);
  if (botones and IZQUIERDA) <> 0 then
    x := x - 2;
  if (botones and DERECHA) <> 0 then
    x := x + 2;
  if x < 10 then
    x := 10;
  if x > ANCHO - 26 then
    x := ANCHO - 26;
  Poner(j, CAMPO_X, x);
  y := Campo(j, CAMPO_Y);
  vy := Campo(j, CAMPO_VY);
  if ((botones and SALTO) <> 0) and (y = PISO) then
    vy := -7;
  y := y + vy;
  vy := vy + 1;
  if y >= PISO then
  begin
    y := PISO;
    vy := 0;
  end;
  Poner(j, CAMPO_Y, y);
  Poner(j, CAMPO_VY, vy);
end;

procedure Pegar(j, botones: LongInt);
var
  otro, quieto, distancia, dano: LongInt;
begin
  otro := 1 - j;
  quieto := Campo(j, ESPERA);
  if quieto > 0 then
  begin
    Poner(j, ESPERA, quieto - 1);
    Exit;
  end;
  if (botones and GOLPE) = 0 then
    Exit;
  Poner(j, ESPERA, 20);
  distancia := Campo(otro, CAMPO_X) - Campo(j, CAMPO_X);
  if (distancia < -28) or (distancia > 28) then
    Exit;
  dano := 10 + fw_rollback_random(6);
  Poner(otro, VIDA, Campo(otro, VIDA) - dano);
  if distancia > 0 then
    Poner(otro, CAMPO_X, Campo(otro, CAMPO_X) + 12)
  else
    Poner(otro, CAMPO_X, Campo(otro, CAMPO_X) - 12);
  if not fw_rollback_resimulating() then    { al corregir no se repite el sonido }
    fw_sound_play(sonidoGolpe);
end;

procedure SimularFrame;
var
  j: LongInt;
begin
  if fw_rollback_frame() = 0 then
  begin
    for j := 0 to 1 do
    begin
      Poner(j, CAMPO_X, 80 + j * 140);
      Poner(j, CAMPO_Y, PISO);
      Poner(j, VIDA, 100);
    end;
  end;
  for j := 0 to 1 do
    Mover(j, fw_rollback_input(j));
  for j := 0 to 1 do
    Pegar(j, fw_rollback_input(j));
  for j := 0 to 1 do
  begin
    if Campo(j, VIDA) <= 0 then
      Poner(j, VIDA, 100);
  end;
end;

{ ---- Teclas y red ---- }
procedure Teclas;
var
  evento: LongInt;
begin
  if fw_was_key_pressed(FW_KEY_ESCAPE) then
    fw_quit();
  if fw_was_key_pressed(FW_KEY_L) and not fw_net_is_connected() then
  begin
    demora := (demora + 1) mod 3;
    fw_rollback_set_lag(1, DEMORAS[demora]);
  end;
  if fw_was_key_pressed(FW_KEY_H) then
  begin
    fw_rollback_stop();
    fw_net_host(PUERTO, 1);
  end;
  if fw_was_key_pressed(FW_KEY_C) then
  begin
    fw_rollback_stop();
    fw_net_connect('127.0.0.1', PUERTO);
  end;
  evento := fw_net_poll();
  while evento <> FW_NET_NONE do
  begin
    if (evento = FW_NET_CONNECTED) and fw_net_is_host() then
      fw_rollback_start(2, DEMORA_RED, ESTADO);
    evento := fw_net_poll();
  end;
end;

procedure DarBotones;
begin
  if fw_net_is_connected() then
  begin
    fw_rollback_set_input(fw_rollback_me(), BotonesJugador1);
    Exit;
  end;
  fw_rollback_set_input(0, BotonesJugador1);
  fw_rollback_set_input(1, BotonesJugador2);
end;

{ ---- Dibujo ---- }
procedure DibujarLuchador(j: LongInt; color: FwColor);
var
  x, y, barra: Single;
begin
  x := Campo(j, CAMPO_X);
  y := Campo(j, CAMPO_Y);
  fw_fill_rect(x, y - 24, 16, 24, color);
  if Campo(j, ESPERA) > 14 then
    fw_fill_rect(x - 8, y - 16, 32, 4, FW_WHITE);
  barra := Campo(j, VIDA);
  fw_fill_rect(10.0 + j * 170, 28, barra * 1.4, 6, color);
end;

procedure DibujarDatos;
var
  linea: AnsiString;
  adivinados: LongInt;
begin
  if fw_net_is_connected() then
    linea := Format('en red: soy el jugador %d', [fw_rollback_me() + 1])
  else
    linea := Format('demora del jugador 2: %d frames (L)', [DEMORAS[demora]]);
  fw_draw_debug_text(PChar(linea), 4, 4, FW_WHITE);
  linea := Format('correcciones %d (la ultima rehizo %d)',
                  [fw_rollback_rollbacks(), fw_rollback_last_depth()]);
  fw_draw_debug_text(PChar(linea), 4, 14, fw_rgb(200, 200, 120));
  adivinados := fw_rollback_frame() + 1 - fw_rollback_confirmed_frame();
  linea := Format('frames adivinados ahora: %d', [adivinados]);
  fw_draw_debug_text(PChar(linea), 4, 44, fw_rgb(160, 160, 160));
  if fw_rollback_waiting() then
    fw_draw_debug_text('esperando al otro...', 4, 164, fw_rgb(250, 150, 120));
end;

begin
  if not fw_init('81 - Rollback', ANCHO * 3, ALTO * 3, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
  sonidoGolpe := fw_sound_synth('wave=noise lowpass=1200 duration=0.08 release=0.06');
  EmpezarSinRed;

  while fw_frame() do
  begin
    Teclas;
    DarBotones;
    while fw_rollback_next_frame() do
      SimularFrame;
    fw_clear(fw_rgb(24, 22, 30));
    fw_fill_rect(0, PISO, ANCHO, ALTO - PISO, fw_rgb(60, 50, 44));
    if fw_rollback_running() then
    begin
      DibujarLuchador(0, fw_rgb(90, 160, 240));
      DibujarLuchador(1, fw_rgb(240, 110, 90));
    end;
    DibujarDatos;
  end;

  fw_net_close();
  fw_shutdown();
end.
