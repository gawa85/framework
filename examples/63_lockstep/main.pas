{ Ejemplo 63 - Lockstep: estrategia en red
  
  Dos ejercitos de 8 unidades. Por la red no viaja donde esta cada unidad:
  solo las ordenes ("mover 120 80"). Las dos maquinas simulan lo mismo,
  paso a paso, con numeros enteros, y comparan un resumen del estado para
  saber que siguen iguales. Solo (S) el otro ejercito lo mueve un bot que
  usa el azar dentro de los pasos: con la misma semilla hace lo mismo.
  
    S         jugar solo (contra el bot)
    H         ser servidor (puerto 5050); Enter arranca con los conectados
    J         unirse a un servidor en esta maquina (127.0.0.1)
    Click     mandar mis unidades ahi
    Esc       salir
  
  Para probar en red: abrir dos veces el ejemplo, H en una y J en la otra,
  y Enter en la del servidor.
  
  Novedades: fw_lockstep_start, fw_lockstep_running, fw_lockstep_players,
  fw_lockstep_me, fw_lockstep_seed, fw_lockstep_send, fw_lockstep_next_tick,
  fw_lockstep_tick, fw_lockstep_command_count, fw_lockstep_command_player,
  fw_lockstep_command_text, fw_lockstep_checksum, fw_lockstep_mix,
  fw_lockstep_desync_tick, fw_lockstep_waiting, fw_lockstep_waiting_for,
  fw_lockstep_alpha, fw_lockstep_player_left. }
program Lockstep;

uses SysUtils, fw;

const
  ANCHO     = 480;
  ALTO      = 270;
  PUERTO    = 5050;
  PASOS     = 20;            { pasos de simulacion por segundo }
  DEMORA    = 3;             { las ordenes se ejecutan 3 pasos despues }
  EJERCITOS = 2;
  UNIDADES  = 8;
  ESCALA    = 16;            { posiciones en 1/16 de pixel: enteros exactos }
  RAPIDEZ   = 48;            { 1/16 de pixel por paso }
  MENU      = 0;
  ESPERANDO = 1;
  JUGANDO   = 2;

type
  TUnidad = record
    x, y: LongInt;                   { ahora (en 1/16 de pixel) }
    antesX, antesY: LongInt;         { en el paso anterior: para dibujar suave }
    destinoX, destinoY: LongInt;
  end;

var
  tropas: array[0..EJERCITOS - 1, 0..UNIDADES - 1] of TUnidad;
  estado: LongInt = MENU;
  hayBot: Boolean = False;
  resumen: LongWord = 0;
  colores: array[0..EJERCITOS - 1] of FwColor;

{ ---- Simulacion: solo enteros, solo dentro de los pasos ---- }

procedure PrepararEjercitos;
var
  e, i: LongInt;
begin
  for e := 0 to EJERCITOS - 1 do
    for i := 0 to UNIDADES - 1 do
      with tropas[e, i] do
      begin
        x := (60 + e * 360 + (i mod 2) * 20) * ESCALA;
        y := (60 + (i div 2) * 40) * ESCALA;
        antesX := x;
        antesY := y;
        destinoX := x;
        destinoY := y;
      end;
end;

{ En formacion: dos columnas alrededor del punto }
procedure Mandar(ejercito, x, y: LongInt);
var
  i: LongInt;
begin
  for i := 0 to UNIDADES - 1 do
  begin
    tropas[ejercito, i].destinoX := (x - 10 + (i mod 2) * 20) * ESCALA;
    tropas[ejercito, i].destinoY := (y - 45 + (i div 2) * 30) * ESCALA;
  end;
end;

function Acercar(desde, hasta: LongInt): LongInt;
begin
  if hasta > desde + RAPIDEZ then
    Result := desde + RAPIDEZ
  else if hasta < desde - RAPIDEZ then
    Result := desde - RAPIDEZ
  else
    Result := hasta;
end;

procedure EjecutarOrden(jugador: LongInt; const orden: String);
var
  resto: String;
  x, y, espacio: LongInt;
begin
  if (Copy(orden, 1, 6) <> 'mover ') or (jugador >= EJERCITOS) then
    Exit;
  resto := Copy(orden, 7, Length(orden));
  espacio := Pos(' ', resto);
  if espacio = 0 then
    Exit;
  x := StrToIntDef(Copy(resto, 1, espacio - 1), 0);
  y := StrToIntDef(Copy(resto, espacio + 1, Length(resto)), 0);
  Mandar(jugador, x, y);
end;

procedure SimularPaso;
var
  e, i, botX, botY: LongInt;
begin
  for i := 0 to fw_lockstep_command_count() - 1 do
    EjecutarOrden(fw_lockstep_command_player(i), fw_lockstep_command_text(i));
  if hayBot and (fw_lockstep_tick() mod 40 = 0) then      { el bot: azar dentro del paso }
  begin
    botX := fw_random_int(60, ANCHO - 60);                { primero x y despues y, en lineas }
    botY := fw_random_int(90, ALTO - 50);                 { aparte: el orden tiene que ser fijo }
    Mandar(1, botX, botY);
  end;
  resumen := 0;
  for e := 0 to EJERCITOS - 1 do
    for i := 0 to UNIDADES - 1 do
      with tropas[e, i] do
      begin
        antesX := x;
        antesY := y;
        x := Acercar(x, destinoX);
        y := Acercar(y, destinoY);
        resumen := fw_lockstep_mix(resumen, x);
        resumen := fw_lockstep_mix(resumen, y);
      end;
  fw_lockstep_checksum(resumen);
end;

{ ---- Arranque y red ---- }

procedure Empezar;
begin
  fw_random_seed(fw_lockstep_seed());
  PrepararEjercitos;
  hayBot := fw_lockstep_players() = 1;
  estado := JUGANDO;
end;

procedure AtenderMenu;
begin
  if fw_was_key_pressed(FW_KEY_S) then
  begin
    fw_lockstep_start(PASOS, DEMORA, 1234);
    Empezar;
  end;
  if fw_was_key_pressed(FW_KEY_H) and fw_net_host(PUERTO, 3) then
    estado := ESPERANDO;
  if fw_was_key_pressed(FW_KEY_J) and fw_net_connect('127.0.0.1', PUERTO) then
    estado := ESPERANDO;
end;

procedure AtenderEspera;
begin
  while fw_net_poll() <> FW_NET_NONE do
    ;
  if fw_net_is_host() and fw_was_key_pressed(FW_KEY_ENTER) then
  begin
    fw_lockstep_start(PASOS, DEMORA, fw_random_int(1, 1000000));
    Empezar;
  end;
  if (not fw_net_is_host()) and fw_lockstep_running() then   { llego el aviso del servidor }
    Empezar;
end;

{ ---- Dibujo ---- }

procedure DibujarUnidades;
var
  e, i: LongInt;
  alfa, x, y: Single;
begin
  alfa := fw_lockstep_alpha();
  for e := 0 to EJERCITOS - 1 do
    for i := 0 to UNIDADES - 1 do
    begin
      x := fw_lerp(tropas[e, i].antesX, tropas[e, i].x, alfa) / ESCALA;
      y := fw_lerp(tropas[e, i].antesY, tropas[e, i].y, alfa) / ESCALA;
      fw_fill_circle(x, y, 7, colores[e]);
      fw_draw_circle(x, y, 7, fw_rgb(20, 20, 30));
    end;
end;

procedure DibujarDatos;
var
  aviso: String;
  color: FwColor;
begin
  fw_fill_rect(0, 0, ANCHO, 26, fw_rgba(0, 0, 0, 170));
  fw_draw_debug_text(Format('paso %d   jugadores %d   yo %d   resumen %.8X',
                     [fw_lockstep_tick(), fw_lockstep_players(), fw_lockstep_me(), resumen]),
                     4, 4, FW_WHITE);
  aviso := 'iguales en todas las maquinas';
  color := fw_rgb(150, 230, 150);
  if fw_lockstep_waiting() then
  begin
    aviso := Format('esperando al jugador %d...', [fw_lockstep_waiting_for()]);
    color := fw_rgb(240, 220, 120);
  end;
  if fw_lockstep_player_left(1 - fw_lockstep_me()) and (fw_lockstep_players() > 1) then
  begin
    aviso := 'el otro jugador se fue';
    color := fw_rgb(240, 220, 120);
  end;
  if fw_lockstep_desync_tick() >= 0 then
  begin
    aviso := Format('DESINCRONIZADOS desde el paso %d', [fw_lockstep_desync_tick()]);
    color := fw_rgb(255, 90, 90);
  end;
  fw_draw_debug_text(aviso, 4, 15, color);
end;

procedure DibujarMenu;
begin
  fw_draw_debug_text('LOCKSTEP', 200, 70, FW_WHITE);
  if estado = MENU then
  begin
    fw_draw_debug_text('S  jugar solo (contra el bot)', 120, 110, fw_rgb(220, 220, 230));
    fw_draw_debug_text('H  ser servidor', 120, 126, fw_rgb(220, 220, 230));
    fw_draw_debug_text('J  unirse (127.0.0.1)', 120, 142, fw_rgb(220, 220, 230));
    Exit;
  end;
  if fw_net_is_host() then
  begin
    fw_draw_debug_text(Format('servidor: %d conectados. Enter para empezar',
                       [fw_net_peer_count()]), 90, 120, fw_rgb(240, 220, 120));
    Exit;
  end;
  if fw_net_is_connected() then
    fw_draw_debug_text('conectado: esperando que empiece el servidor', 90, 120,
                       fw_rgb(240, 220, 120))
  else
    fw_draw_debug_text('conectando...', 90, 120, fw_rgb(240, 220, 120));
end;

begin
  if not fw_init('63 - Lockstep', ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(ANCHO, ALTO, FW_SCALE_LETTERBOX);
  colores[0] := fw_rgb(90, 140, 240);
  colores[1] := fw_rgb(224, 96, 74);

  while fw_frame() do
  begin
    if fw_was_key_pressed(FW_KEY_ESCAPE) then
      fw_quit();
    fw_clear(fw_rgb(34, 44, 36));
    if estado = MENU then
      AtenderMenu
    else if estado = ESPERANDO then
      AtenderEspera;
    if estado <> JUGANDO then
    begin
      DibujarMenu;
      Continue;
    end;

    if fw_was_mouse_pressed(FW_MOUSE_LEFT) then      { la orden viaja; no se mueve nada aca }
      fw_lockstep_send(Format('mover %d %d', [Trunc(fw_mouse_x()), Trunc(fw_mouse_y())]));
    while fw_net_poll() <> FW_NET_NONE do
      ;
    while fw_lockstep_next_tick() do
      SimularPaso;
    DibujarUnidades;
    DibujarDatos;
  end;

  fw_net_close();
  fw_shutdown();
end.
