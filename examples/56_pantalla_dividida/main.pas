{ Ejemplo 56 - Pantalla dividida y varias camaras

  Dos jugadores en el mismo mundo, cada uno con su mitad de pantalla y su
  camara. Arriba a la derecha, una tercera vista con el mapa entero (otra
  camara, con zoom chico). Un click en cualquier vista pone una bandera
  en ese punto del mundo: el motor sabe que vista hay debajo del mouse.

    WASD           jugador 1           flechas     jugador 2
    V              mitades al lado / una arriba de otra
    M              mostrar / ocultar el mapa
    click          bandera
    Esc            salir

  Novedades: fw_view_set, fw_view_split, fw_view_clear, fw_view_count,
  fw_view_begin, fw_view_end, fw_view_current, fw_view_at, fw_view_x,
  fw_view_y, fw_view_width, fw_view_height. }
program PantallaDividida;

uses SysUtils, fw;

const
  ANCHO_PANTALLA = 640;
  ALTO_PANTALLA  = 360;
  ANCHO_MUNDO    = 1200;
  ALTO_MUNDO     = 800;
  BALDOSA        = 50;
  VELOCIDAD      = 160.0;
  VISTA_MAPA     = 2;
  MAX_BANDERAS   = 16;
  NOMBRES: array[0..2] of String = ('Jugador 1', 'Jugador 2', 'Mapa');

type
  TJugador = record
    x, y: Single;
    hoja: FwTexture;
    alto: LongInt;                { alto del cuadro (16 o 28) }
    arriba, abajo, izquierda, derecha: LongInt;
  end;

var
  letra: FwFont;
  jugadores: array[0..1] of TJugador;
  apiladas: Boolean = False;
  conMapa: Boolean = True;
  banderaX, banderaY: array[0..MAX_BANDERAS - 1] of Single;
  banderas: LongInt = 0;
  dt: Single;
  i: LongInt;

procedure ArmarVistas;
begin
  fw_view_split(2, apiladas);
  if conMapa then
    fw_view_set(VISTA_MAPA, ANCHO_PANTALLA - 170, 10, 160, 107);
end;

procedure Mover(var j: TJugador; dt: Single);
var
  dx, dy: Single;
begin
  dx := 0;
  dy := 0;
  if fw_is_key_down(j.izquierda) then dx := dx - 1;
  if fw_is_key_down(j.derecha) then dx := dx + 1;
  if fw_is_key_down(j.arriba) then dy := dy - 1;
  if fw_is_key_down(j.abajo) then dy := dy + 1;
  j.x := fw_clamp(j.x + dx * VELOCIDAD * dt, 20, ANCHO_MUNDO - 20);
  j.y := fw_clamp(j.y + dy * VELOCIDAD * dt, 40, ALTO_MUNDO - 10);
end;

{ El click cae en una vista: con su camara se sabe que punto del mundo es }
procedure PonerBandera;
var
  vista: LongInt;
begin
  vista := fw_view_at(fw_mouse_x(), fw_mouse_y());
  if (vista < 0) or (banderas = MAX_BANDERAS) then
    Exit;
  fw_view_begin(vista);
  banderaX[banderas] := fw_screen_to_world_x(fw_mouse_x(), fw_mouse_y());
  banderaY[banderas] := fw_screen_to_world_y(fw_mouse_x(), fw_mouse_y());
  fw_view_end();
  Inc(banderas);
end;

procedure DibujarMundo;
var
  fila, col, tono, k: LongInt;
  color: FwColor;
  alto: Single;
begin
  for fila := 0 to ALTO_MUNDO div BALDOSA - 1 do
    for col := 0 to ANCHO_MUNDO div BALDOSA - 1 do
    begin
      if (fila + col) mod 2 = 0 then tono := 60 else tono := 50;
      color := fw_rgb(tono - 10, tono, tono - 20);
      fw_fill_rect(col * BALDOSA, fila * BALDOSA, BALDOSA, BALDOSA, color);
    end;
  fw_fill_rect(500, 300, 200, 200, fw_rgb(40, 70, 120));               { un lago }
  fw_draw_rect(0, 0, ANCHO_MUNDO, ALTO_MUNDO, fw_rgb(200, 180, 120));
  for k := 0 to banderas - 1 do
  begin
    fw_fill_rect(banderaX[k], banderaY[k] - 30, 3, 30, fw_rgb(220, 220, 220));
    fw_fill_triangle(banderaX[k] + 3, banderaY[k] - 30, banderaX[k] + 21, banderaY[k] - 24,
                     banderaX[k] + 3, banderaY[k] - 18, fw_rgb(220, 60, 60));
  end;
  for k := 0 to 1 do
  begin
    alto := jugadores[k].alto * 3;
    fw_draw_texture_ex(jugadores[k].hoja, 0, 0, 16, jugadores[k].alto,
                       jugadores[k].x - 24, jugadores[k].y - alto, 48, alto,
                       0, 0, 0, FW_FLIP_NONE, FW_WHITE);
  end;
end;

{ Cada jugador en su vista, y el mapa con el mundo entero }
procedure DibujarVistas;
var
  k: LongInt;
  zoom: Single;
begin
  for k := 0 to 1 do
  begin
    fw_view_begin(k);
    fw_camera_follow(jugadores[k].x, jugadores[k].y - 40, 6);
    DibujarMundo;
    fw_view_end();
  end;
  if not conMapa then
    Exit;
  fw_view_begin(VISTA_MAPA);
  zoom := fw_view_width(VISTA_MAPA) / ANCHO_MUNDO;
  fw_camera_set(ANCHO_MUNDO / 2, ALTO_MUNDO / 2, zoom, 0);
  DibujarMundo;
  fw_view_end();
end;

{ En pantalla (sin camara): el borde de cada vista y su nombre }
procedure DibujarMarcos;
var
  k: LongInt;
  x, y: Single;
begin
  for k := 0 to 2 do
  begin
    if (k = VISTA_MAPA) and not conMapa then
      Continue;
    x := fw_view_x(k);
    y := fw_view_y(k);
    fw_draw_rect(x, y, fw_view_width(k), fw_view_height(k), fw_rgb(20, 20, 24));
    fw_draw_text(letra, NOMBRES[k], x + 6, y + 4, FW_WHITE);
  end;
  fw_draw_text(letra, Format('vistas: %d   banderas: %d', [fw_view_count(), banderas]),
               10, ALTO_PANTALLA - 22, fw_rgb(230, 230, 200));
end;

procedure PrepararJugador(var j: TJugador; x, y: Single; const hoja: String; alto: LongInt;
                          arriba, abajo, izquierda, derecha: LongInt);
begin
  j.x := x;
  j.y := y;
  j.hoja := fw_texture_load(hoja);
  j.alto := alto;
  j.arriba := arriba;
  j.abajo := abajo;
  j.izquierda := izquierda;
  j.derecha := derecha;
end;

begin
  if not fw_init('56 - Pantalla dividida', ANCHO_PANTALLA, ALTO_PANTALLA, 0) then
    Halt(1);
  letra := fw_font_load('assets/DejaVuSans.ttf', 14);
  PrepararJugador(jugadores[0], 300, 400, 'assets/caballero.png', 28,
                  FW_KEY_W, FW_KEY_S, FW_KEY_A, FW_KEY_D);
  PrepararJugador(jugadores[1], 900, 400, 'assets/esqueleto.png', 16,
                  FW_KEY_UP, FW_KEY_DOWN, FW_KEY_LEFT, FW_KEY_RIGHT);
  fw_camera_set_bounds(0, 0, ANCHO_MUNDO, ALTO_MUNDO);   { las vistas la heredan }
  ArmarVistas;

  while fw_frame() do
  begin
    dt := fw_delta();
    { entrada }
    if fw_was_key_pressed(FW_KEY_ESCAPE) then
      fw_quit();
    if fw_was_key_pressed(FW_KEY_V) then
    begin
      apiladas := not apiladas;
      ArmarVistas;
    end;
    if fw_was_key_pressed(FW_KEY_M) then
    begin
      conMapa := not conMapa;
      ArmarVistas;
    end;
    if fw_was_mouse_pressed(FW_MOUSE_LEFT) then
      PonerBandera;
    for i := 0 to 1 do
      Mover(jugadores[i], dt);

    { dibujo }
    fw_clear(FW_BLACK);
    DibujarVistas;
    DibujarMarcos;
  end;

  fw_shutdown();
end.
