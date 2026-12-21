{ Ejemplo 10 - Caminos y mapas desde archivo
  El nivel esta en assets/mapa.txt (editalo y apreta R para recargarlo).
  Click en una casilla: el heroe va hasta ahi ESQUIVANDO obstaculos (A*).
  Un slime te persigue buscando su propio camino.
  Novedades: fw_grid_load (mapa de texto), fw_grid_is / fw_grid_find_col/row,
  fw_grid_find_path + fw_path_col/row (busqueda de caminos), fw_distance. }
program CaminosYMapas;

uses SysUtils, Math, fw;

const
  PISABLE = '.-@S';             { caracteres del mapa que se pueden pisar }
  MAX_PASOS = 512;

type
  { Algo que camina siguiendo un camino de casillas }
  TCaminante = record
    col, fila: Single;          { pies, en casillas }
    pasoC, pasoF: array[0..MAX_PASOS - 1] of LongInt;
    pasos, actual: LongInt;
    velocidad: Single;
    flip: LongInt;
  end;

{ Busca camino hasta (dc, df) y lo copia (fw_path_* se pisa en cada busqueda) }
procedure IrA(var w: TCaminante; mapa: FwGrid; dc, df: LongInt);
var n, i: LongInt;
begin
  n := Min(fw_grid_find_path(mapa, Floor(w.col), Floor(w.fila), dc, df, PISABLE, FW_TRUE), MAX_PASOS);
  for i := 0 to n - 1 do
  begin
    w.pasoC[i] := fw_path_col(i);
    w.pasoF[i] := fw_path_row(i);
  end;
  w.pasos := n;
  w.actual := 0;
end;

{ Va hacia el centro de la proxima casilla. True si esta caminando }
function Avanzar(var w: TCaminante): Boolean;
var tc, tf, nc, nf, dxPantalla: Single;
begin
  if w.actual >= w.pasos then Exit(False);
  tc := w.pasoC[w.actual] + 0.5; tf := w.pasoF[w.actual] + 0.5;
  nc := fw_move_towards_x(w.col, w.fila, tc, tf, w.velocidad * fw_delta());
  nf := fw_move_towards_y(w.col, w.fila, tc, tf, w.velocidad * fw_delta());
  dxPantalla := (nc - w.col) - (nf - w.fila);
  if dxPantalla < -0.001 then w.flip := FW_FLIP_H;
  if dxPantalla > 0.001 then w.flip := FW_FLIP_NONE;
  w.col := nc; w.fila := nf;
  if (nc = tc) and (nf = tf) then Inc(w.actual);
  Result := True;
end;

procedure ALaSalida(var w: TCaminante; mapa: FwGrid; const marca: UTF8String);
begin
  w.col := fw_grid_find_col(mapa, marca) + 0.5;
  w.fila := fw_grid_find_row(mapa, marca) + 0.5;
  w.pasos := 0; w.actual := 0;
end;

var
  pasto, camino, bloque, arbol, heroe, slime: FwTexture;
  mapa, nuevo: FwGrid;
  yo, bicho: TCaminante;
  pensar, zoom: Single;
  atrapado, mc, mf, c, f, i, n, cuadro: LongInt;
  camina: Boolean;
  estado: string;

begin
  if not fw_init('10 - Caminos y mapas', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX);
  fw_set_clear_color(fw_rgb(24, 26, 40));

  pasto  := fw_texture_load('assets/pasto.png');
  camino := fw_texture_load('assets/tierra.png');
  bloque := fw_texture_load('assets/bloque.png');
  arbol  := fw_texture_load('assets/arbol.png');
  heroe  := fw_texture_load('assets/heroe.png');    { 4 cuadros 16x24 }
  slime  := fw_texture_load('assets/slime.png');    { 4 cuadros 16x16 }
  mapa   := fw_grid_load('assets/mapa.txt');
  if (pasto = FW_NONE) or (camino = FW_NONE) or (bloque = FW_NONE) or (arbol = FW_NONE) or
     (heroe = FW_NONE) or (slime = FW_NONE) or (mapa = FW_NONE) then
  begin
    WriteLn('Faltan archivos: ', fw_last_error());
    fw_shutdown();
    Halt(1);
  end;
  fw_iso_setup(32, 16);

  FillChar(yo, SizeOf(yo), 0); FillChar(bicho, SizeOf(bicho), 0);
  yo.velocidad := 3.5; bicho.velocidad := 1.6;
  ALaSalida(yo, mapa, '@');
  ALaSalida(bicho, mapa, 'S');
  pensar := 0;                  { el slime recalcula su camino cada tanto }
  atrapado := 0;

  fw_camera_set(fw_iso_to_world_x(yo.col, yo.fila, 0), fw_iso_to_world_y(yo.col, yo.fila, 0), 2.0, 0);

  while fw_frame() do
  begin
    { R: recargar el mapa (editaste mapa.txt?) }
    if fw_was_key_pressed(FW_KEY_R) then
    begin
      nuevo := fw_grid_load('assets/mapa.txt');
      if nuevo <> FW_NONE then
      begin
        fw_grid_free(mapa);
        mapa := nuevo;
        ALaSalida(yo, mapa, '@');
        ALaSalida(bicho, mapa, 'S');
      end;
    end;

    { Click: camino hasta la casilla (si se puede llegar) }
    mc := fw_iso_mouse_col(); mf := fw_iso_mouse_row();
    if fw_was_mouse_pressed(FW_MOUSE_LEFT) then IrA(yo, mapa, mc, mf);
    camina := Avanzar(yo);

    { El slime: cada 0.4 s busca el camino hacia el heroe }
    pensar := pensar - fw_delta();
    if pensar <= 0 then
    begin
      pensar := 0.4;
      IrA(bicho, mapa, Floor(yo.col), Floor(yo.fila));
    end;
    Avanzar(bicho);
    if fw_distance(yo.col, yo.fila, bicho.col, bicho.fila) < 0.5 then
    begin
      Inc(atrapado);
      ALaSalida(bicho, mapa, 'S');
    end;

    { Camara y zoom }
    zoom := fw_clamp(fw_camera_zoom() + fw_mouse_wheel() * 0.25, 1, 4);
    fw_camera_set(fw_camera_x(), fw_camera_y(), zoom, 0);
    fw_camera_follow(fw_iso_to_world_x(yo.col, yo.fila, 0), fw_iso_to_world_y(yo.col, yo.fila, 0) - 12, 5);

    { Mundo }
    for f := 0 to fw_grid_rows(mapa) - 1 do
      for c := 0 to fw_grid_cols(mapa) - 1 do
      begin
        if fw_grid_is(mapa, c, f, '-') then fw_iso_draw_floor(camino, c, f)
        else fw_iso_draw_floor(pasto, c, f);
        if fw_grid_is(mapa, c, f, '#') then fw_iso_draw_block(bloque, c, f, 16);
        if fw_grid_is(mapa, c, f, 'T') then fw_iso_draw_sprite(arbol, c, f, 0, FW_FLIP_NONE);
      end;
    { Vista previa: el camino que haria si haces click ahi }
    n := fw_grid_find_path(mapa, Floor(yo.col), Floor(yo.fila), mc, mf, PISABLE, FW_TRUE);
    for i := 0 to n - 1 do
      fw_iso_draw_diamond(fw_path_col(i), fw_path_row(i), 0, fw_rgba(255, 255, 120, 110), FW_TRUE);
    if fw_grid_inside(mapa, mc, mf) then
      if n > 0 then fw_iso_draw_diamond(mc, mf, 0, fw_rgba(255, 255, 255, 200), FW_FALSE)
      else fw_iso_draw_diamond(mc, mf, 0, fw_rgba(255, 60, 60, 200), FW_FALSE);

    if camina then cuadro := Trunc(fw_time() * 8) mod 4 else cuadro := 0;
    fw_iso_draw_frame(heroe, 16, 24, cuadro, yo.col - 0.5, yo.fila - 0.5, 0, yo.flip);
    fw_iso_draw_frame(slime, 16, 16, Trunc(fw_time() * 6) mod 4, bicho.col - 0.5, bicho.fila - 0.5, 0, bicho.flip);

    { HUD }
    fw_camera_reset();
    if n > 0 then estado := 'click: ir'
    else if fw_grid_inside(mapa, mc, mf) then estado := 'no se puede llegar'
    else estado := '';
    fw_fill_rect(0, 0, 480, 14, fw_rgba(0, 0, 0, 140));
    fw_draw_debug_text(Format('Atrapado: %d   %s', [atrapado, estado]), 4, 3, FW_WHITE);
    fw_draw_debug_text('R: recargar assets/mapa.txt  Rueda: zoom', 4, 256, fw_rgb(200, 200, 220));
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
  end;

  fw_shutdown();
end.
