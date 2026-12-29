{ Ejemplo 95 - Fuego por casilla

  Cada casilla del mapa es de un material: pasto, enredadera, madera,
  agua o piedra. El fuego pasa a las casillas vecinas que pueden arder: el
  pasto prende enseguida, la piedra y el agua no, asi que un camino de piedra
  o un rio lo cortan (salvo por un hueco, o por el puente de madera). El
  viento lo empuja: a favor corre el doble, en contra no avanza. Lo que se
  quema se vuelve ceniza, y el puente quemado se cae al agua: el mapa cambia
  de verdad. La lluvia moja, y lo mojado no prende. Un rayo en el rio
  electriza todo el rio (cada vez menos lejos de donde cae), pero no el
  charco de al lado. Todo tiene intensidad: la llovizna apenas moja y la
  tormenta apaga; la brisa empuja el fuego y el viento fuerte lo vuela.

    Flechas    mover el cursor
    F          prender fuego en el cursor
    R          cae un rayo en el cursor
    L          lluvia: nada, llovizna, lluvia, tormenta
    V          viento: nada, brisa y fuerte al este, brisa y fuerte al oeste
    Esc        salir

  Novedades: fw_matter_set_cell, fw_matter_attach, fw_matter_cell,
  fw_matter_add_spread, fw_matter_set_wind, fw_matter_add_transform,
  fw_matter_expose_all, fw_matter_hit_connected. }
program FuegoPorCasilla;

uses SysUtils, fw;

const
  ANCHO = 320;
  ALTO = 180;
  ZOOM = 4;
  LADO = 16;             { pixeles de una casilla }
  PASO = 0.05;           { segundos que pasan en cada cuadro }
  SE_VE_AVISO = 90;      { cuadros que se ve lo que paso }

  { # pared, . piedra, " pasto, % enredadera, - puente de madera, ~ agua, , ceniza }
  CAMPO_TEXTO =
    '####################'#10 +
    '#""".""""~~~...%%%%#'#10 +
    '#""""""""~~~...%%%%#'#10 +
    '#""".""""~~~...%%%%#'#10 +
    '#""".""""---.......#'#10 +
    '#""".""""~~~.......#'#10 +
    '#""".""""~~~.~.....#'#10 +
    '#""".""""~~~.......#'#10 +
    '####################'#10;

  NOMBRE_LLUVIA: array[0..3] of PChar = ('', ', llovizna', ', lluvia', ', tormenta');
  FUERZA_LLUVIA: array[0..3] of Single = (0, 0.3, 0.6, 1);
  NOMBRE_VIENTO: array[0..4] of PChar = ('sin viento', 'brisa al este', 'viento al este',
                                         'brisa al oeste', 'viento al oeste');
  VIENTO_X: array[0..4] of Single = (0, 0.5, 1, -0.5, -1);

var
  campo: FwGrid;                  { el mapa }
  leyes: FwMatter;                { las leyes naturales }
  cursor_col: LongInt = 2;
  cursor_fila: LongInt = 4;
  lluvia: LongInt = 0;            { indice en NOMBRE_LLUVIA }
  viento: LongInt = 0;            { indice en NOMBRE_VIENTO }
  cuadro: LongInt = 0;
  aviso_tiempo: LongInt = 0;
  aviso: AnsiString = '';

procedure Avisar(texto: AnsiString);
begin
  aviso := texto;
  aviso_tiempo := SE_VE_AVISO;
end;

{ Un estado de la casilla en entero, de 0 a 100 (0 si no es de ningun material) }
function Cuanto(col, fila: LongInt; estado: PChar): LongInt;
var
  casilla: LongInt;
  valor: Double;
begin
  casilla := fw_matter_cell(leyes, col, fila);
  if casilla = 0 then
    Exit(0);
  valor := fw_matter_state(leyes, casilla, estado);
  Result := Trunc(valor * 100.0);
end;

procedure Preparar;
begin
  campo := fw_grid_from_text(CAMPO_TEXTO);
  leyes := fw_matter_create();
  fw_matter_add_nature(leyes);
  fw_matter_set_cell(leyes, '"', 'grass');
  fw_matter_set_cell(leyes, '%', 'vine');
  fw_matter_set_cell(leyes, '-', 'wood');
  fw_matter_set_cell(leyes, '~', 'water');
  fw_matter_add_transform(leyes, 'grass', 'charred', 0.9, ',');    { ceniza }
  fw_matter_add_transform(leyes, 'vine', 'charred', 0.9, ',');
  fw_matter_add_transform(leyes, 'wood', 'charred', 0.9, '~');     { el puente se cae }
  fw_matter_attach(leyes, campo);
end;

procedure Prender;
var
  casilla: LongInt;
begin
  casilla := fw_matter_cell(leyes, cursor_col, cursor_fila);
  if casilla = 0 then
  begin
    Avisar('Eso no arde');
    Exit;
  end;
  fw_matter_hit(leyes, casilla, 'fire', 1);
  if Cuanto(cursor_col, cursor_fila, 'burning') < 50 then
    Avisar('No prende');
end;

{ En lo que conduce (el agua) pasa a todo lo que este unido }
procedure Rayo;
var
  tocadas, casilla: LongInt;
begin
  tocadas := fw_matter_hit_connected(leyes, cursor_col, cursor_fila, 'lightning', 1,
                                     'conduct', 0.5, 0.85);
  if tocadas = 0 then
  begin
    casilla := fw_matter_cell(leyes, cursor_col, cursor_fila);
    if casilla <> 0 then
      fw_matter_hit(leyes, casilla, 'lightning', 1);
    Avisar('El rayo cae y no pasa a nada mas');
    Exit;
  end;
  Avisar(Format('El rayo electriza %d casillas de agua', [tocadas]));
end;

procedure Teclas;
begin
  if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
  if fw_was_key_pressed(FW_KEY_LEFT) then   cursor_col := cursor_col - 1;
  if fw_was_key_pressed(FW_KEY_RIGHT) then  cursor_col := cursor_col + 1;
  if fw_was_key_pressed(FW_KEY_UP) then     cursor_fila := cursor_fila - 1;
  if fw_was_key_pressed(FW_KEY_DOWN) then   cursor_fila := cursor_fila + 1;
  if fw_was_key_pressed(FW_KEY_F) then      Prender;
  if fw_was_key_pressed(FW_KEY_R) then      Rayo;
  if fw_was_key_pressed(FW_KEY_L) then      lluvia := (lluvia + 1) mod 4;
  if fw_was_key_pressed(FW_KEY_V) then
  begin
    viento := (viento + 1) mod 5;
    fw_matter_set_wind(leyes, VIENTO_X[viento], 0);
  end;
  if cursor_col < 1 then  cursor_col := 1;
  if cursor_col > 18 then cursor_col := 18;
  if cursor_fila < 1 then cursor_fila := 1;
  if cursor_fila > 7 then cursor_fila := 7;
end;

procedure Actualizar;
begin
  cuadro := cuadro + 1;
  if lluvia > 0 then
    fw_matter_expose_all(leyes, 'rain', FUERZA_LLUVIA[lluvia]);
  fw_matter_update(leyes, PASO);
  if aviso_tiempo > 0 then
    aviso_tiempo := aviso_tiempo - 1;
end;

function ColorDe(letra: LongInt): FwColor;
begin
  if letra = Ord('#') then Exit(fw_rgb(60, 56, 64));
  if letra = Ord('"') then Exit(fw_rgb(70, 110, 45));
  if letra = Ord('%') then Exit(fw_rgb(40, 95, 55));
  if letra = Ord('-') then Exit(fw_rgb(120, 85, 50));
  if letra = Ord('~') then Exit(fw_rgb(30, 60, 110));
  if letra = Ord(',') then Exit(fw_rgb(48, 44, 42));
  Result := fw_rgb(34, 34, 40);
end;

{ Quemado oscurece, mojado azula, electrizado amarillea, y encima las llamas }
procedure DibujarCasilla(col, fila: LongInt);
var
  x, y, letra, quemado, mojado, electrizado, fuego, alto: LongInt;
begin
  x := col * LADO;
  y := fila * LADO;
  letra := fw_grid_get(campo, col, fila);
  fw_fill_rect(x, y, LADO, LADO, ColorDe(letra));
  quemado := Cuanto(col, fila, 'charred');
  mojado := Cuanto(col, fila, 'wet');
  electrizado := Cuanto(col, fila, 'shocked');
  fuego := Cuanto(col, fila, 'burning');
  if quemado > 0 then
    fw_fill_rect(x, y, LADO, LADO, fw_rgba(20, 14, 10, quemado * 2));
  if (mojado > 0) and (letra <> Ord('~')) then
    fw_fill_rect(x, y, LADO, LADO, fw_rgba(40, 70, 160, mojado div 2));
  if electrizado > 0 then
    fw_fill_rect(x, y, LADO, LADO, fw_rgba(250, 240, 120, electrizado * 2));
  if fuego > 0 then
  begin
    alto := fuego * 12 div 100 + (cuadro + col * 3 + fila * 5) mod 3;
    fw_fill_rect(x + 3, y + LADO - alto, 10, alto, fw_rgb(240, 130, 40));
    fw_fill_rect(x + 6, y + LADO - alto div 2, 4, alto div 2, fw_rgb(255, 220, 120));
  end;
end;

procedure DibujarCampo;
var
  col, fila: LongInt;
begin
  for fila := 0 to fw_grid_rows(campo) - 1 do
    for col := 0 to fw_grid_cols(campo) - 1 do
      DibujarCasilla(col, fila);
end;

procedure DibujarLluvia;
var
  i, gota_x, gota_y: LongInt;
begin
  for i := 0 to lluvia * 25 - 1 do
  begin
    gota_x := (i * 37 + cuadro * 3) mod ANCHO;
    gota_y := (i * 53 + cuadro * 7) mod 144;
    fw_draw_line(gota_x, gota_y, gota_x - 2, gota_y + 6, fw_rgb(90, 100, 130));
  end;
end;

procedure DibujarCursor;
var
  x, y: LongInt;
  blanco: FwColor;
begin
  x := cursor_col * LADO;
  y := cursor_fila * LADO;
  blanco := fw_rgb(240, 240, 240);
  fw_draw_line(x, y, x + LADO - 1, y, blanco);
  fw_draw_line(x, y + LADO - 1, x + LADO - 1, y + LADO - 1, blanco);
  fw_draw_line(x, y, x, y + LADO - 1, blanco);
  fw_draw_line(x + LADO - 1, y, x + LADO - 1, y + LADO - 1, blanco);
end;

procedure DibujarInterfaz;
var
  texto: AnsiString;
begin
  texto := AnsiString(NOMBRE_VIENTO[viento]) + NOMBRE_LLUVIA[lluvia];
  fw_draw_debug_text(PChar(texto), 4, 148, fw_rgb(220, 220, 230));
  if aviso_tiempo > 0 then
    fw_draw_debug_text(PChar(aviso), 4, 160, fw_rgb(240, 200, 120));
end;

begin
  if not fw_init('95 - Fuego por casilla', ANCHO * ZOOM, ALTO * ZOOM, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
  Preparar;

  while fw_frame() do
  begin
    { entrada }
    Teclas;

    { logica }
    Actualizar;

    { dibujo }
    fw_clear(fw_rgb(12, 12, 16));
    DibujarCampo;
    DibujarLluvia;
    DibujarCursor;

    { interfaz }
    DibujarInterfaz;
  end;

  fw_matter_free(leyes);
  fw_grid_free(campo);
  fw_shutdown();
end.
