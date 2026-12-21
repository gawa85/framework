{ Ejemplo 09 - Mundo isometrico
  Un personaje camina por un mapa isometrico con arboles y bloques.
  El juego piensa en CASILLAS (columna, fila); fw hace la matematica:
  donde dibujar, en que orden (lo de adelante tapa lo de atras) y que
  casilla hay bajo el mouse, aunque la camara se mueva o haga zoom.
  Novedades: fw_iso_setup, fw_iso_draw_floor/block/sprite/frame/diamond,
  fw_iso_mouse_col/row, fw_move_towards_x/y, fw_camera_follow.
  Controles: flechas/WASD o stick para caminar, click para ir a una casilla,
  rueda del mouse para zoom. }
program Isometrico;

uses SysUtils, Math, fw;

const
  ANCHO = 12;
  ALTO  = 12;
  { '.' pasto  '-' camino  '#' bloque de piedra  'T' arbol }
  MAPA: array[0..ALTO - 1] of string = (
    '##########..',
    '#....T....T.',
    '#.--------..',
    '#.-..T..#-..',
    '#.-.....#-.T',
    'T.-..##.#-..',
    '..-......-..',
    '.T--------..',
    '....T.....T.',
    '..#....T....',
    '.T..........',
    '......T...T.');

{ Se puede pisar? }
function Libre(col, fila: Single): Boolean;
var c, f: LongInt;
begin
  c := Floor(col); f := Floor(fila);
  if (c < 0) or (f < 0) or (c >= ANCHO) or (f >= ALTO) then Exit(False);
  Result := MAPA[f][c + 1] in ['.', '-'];     { los string de Pascal empiezan en 1 }
end;

var
  pasto, camino, bloque, arbol, heroe: FwTexture;
  col, fila, destinoCol, destinoFila, ax, ay, dc, df, paso, nc, nf, dxPantalla, zoom: Single;
  flip, mc, mf, c, f, cuadro: LongInt;
  caminando: Boolean;
  color: FwColor;

begin
  if not fw_init('09 - Isometrico', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX);
  fw_set_clear_color(fw_rgb(24, 26, 40));

  pasto  := fw_texture_load('assets/pasto.png');    { rombos 32x16 }
  camino := fw_texture_load('assets/tierra.png');
  bloque := fw_texture_load('assets/bloque.png');   { cubo 32x32 }
  arbol  := fw_texture_load('assets/arbol.png');
  heroe  := fw_texture_load('assets/heroe.png');    { 4 cuadros 16x24 }
  if (pasto = FW_NONE) or (camino = FW_NONE) or (bloque = FW_NONE) or (arbol = FW_NONE) or (heroe = FW_NONE) then
  begin
    WriteLn('Faltan imagenes: ', fw_last_error());
    fw_shutdown();
    Halt(1);
  end;

  fw_iso_setup(32, 16);                 { tamano del rombo de cada casilla }

  col := 5.5; fila := 6.5;              { pies del heroe, en casillas (con decimales) }
  destinoCol := col; destinoFila := fila;
  flip := FW_FLIP_NONE;

  fw_camera_set(fw_iso_to_world_x(col, fila, 0), fw_iso_to_world_y(col, fila, 0), 2.0, 0);

  while fw_frame() do
  begin
    { --- Teclado: direcciones de PANTALLA convertidas a casillas --- }
    ax := fw_axis_x(); ay := fw_axis_y();
    if (ax <> 0) or (ay <> 0) then
    begin
      dc := ax + ay; df := ay - ax;     { derecha en pantalla = col+1, fila-1 }
      paso := 3.0 * fw_delta() / Sqrt(dc * dc + df * df);   { 3 casillas por segundo }
      if Libre(col + dc * paso, fila) then col := col + dc * paso;    { cada eje por separado: }
      if Libre(col, fila + df * paso) then fila := fila + df * paso;  { se desliza por las paredes }
      destinoCol := col; destinoFila := fila;
      if ax < 0 then flip := FW_FLIP_H;
      if ax > 0 then flip := FW_FLIP_NONE;
    end;

    { --- Mouse: click en una casilla libre = ir hasta ahi --- }
    mc := fw_iso_mouse_col(); mf := fw_iso_mouse_row();
    if fw_was_mouse_pressed(FW_MOUSE_LEFT) and Libre(mc, mf) then
    begin
      destinoCol := mc + 0.5;           { centro de la casilla }
      destinoFila := mf + 0.5;
    end;
    nc := fw_move_towards_x(col, fila, destinoCol, destinoFila, 3.0 * fw_delta());
    nf := fw_move_towards_y(col, fila, destinoCol, destinoFila, 3.0 * fw_delta());
    if Libre(nc, nf) then
    begin
      dxPantalla := (nc - col) - (nf - fila);
      if dxPantalla < 0 then flip := FW_FLIP_H;
      if dxPantalla > 0 then flip := FW_FLIP_NONE;
      col := nc; fila := nf;
    end
    else
    begin
      destinoCol := col; destinoFila := fila;   { algo en el camino: frena }
    end;
    caminando := (Abs(col - destinoCol) > 0.01) or (Abs(fila - destinoFila) > 0.01) or (ax <> 0) or (ay <> 0);

    { --- Zoom con la rueda --- }
    zoom := EnsureRange(fw_camera_zoom() + fw_mouse_wheel() * 0.25, 1.0, 4.0);
    fw_camera_set(fw_camera_x(), fw_camera_y(), zoom, 0);

    { --- La camara sigue al heroe (un poco arriba de los pies) --- }
    fw_camera_follow(fw_iso_to_world_x(col, fila, 0), fw_iso_to_world_y(col, fila, 0) - 12, 5);

    { --- Mundo: se dibuja en cualquier orden, fw lo ordena --- }
    for f := 0 to ALTO - 1 do
      for c := 0 to ANCHO - 1 do
      begin
        if MAPA[f][c + 1] = '-' then fw_iso_draw_floor(camino, c, f)
        else fw_iso_draw_floor(pasto, c, f);
        if MAPA[f][c + 1] = '#' then fw_iso_draw_block(bloque, c, f, 16);   { z=16: apoyado en el piso }
        if MAPA[f][c + 1] = 'T' then fw_iso_draw_sprite(arbol, c, f, 0, FW_FLIP_NONE);
      end;
    if (mc >= 0) and (mf >= 0) and (mc < ANCHO) and (mf < ALTO) then
    begin
      if Libre(mc, mf) then color := fw_rgba(255, 255, 255, 90)
      else color := fw_rgba(255, 60, 60, 90);
      fw_iso_draw_diamond(mc, mf, 0, color, True);
    end;
    if caminando then cuadro := Trunc(fw_time() * 8) mod 4 else cuadro := 0;
    { (col, fila) es la posicion de los pies; draw_frame espera la casilla }
    fw_iso_draw_frame(heroe, 16, 24, cuadro, col - 0.5, fila - 0.5, 0, flip);

    { --- HUD: sin camara, en coordenadas de pantalla --- }
    fw_camera_reset();
    fw_fill_rect(0, 0, 480, 14, fw_rgba(0, 0, 0, 140));
    fw_draw_debug_text(Format('Heroe en casilla %d,%d   mouse en %d,%d', [Floor(col), Floor(fila), mc, mf]),
                       4, 3, FW_WHITE);
    fw_draw_debug_text('Flechas/click: caminar  Rueda: zoom', 4, 256, fw_rgb(200, 200, 220));
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
  end;

  fw_shutdown();
end.
