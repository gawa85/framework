{ Ejemplo 93 - Nadar, trepar, agacharse

  Un explorador en un patio con un estanque hondo, un puente, una
  enredadera y unos muretes. Donde esta decide la postura: en el agua nada
  (lento, gasta aguante), en la enredadera trepa, y en el piso puede
  agacharse. Cada postura deja hacer distintas cosas: nadando o trepando no
  se usa el mandoble ni el arco, si la daga o la magia. Un arquero tira cada
  dos segundos: agachado detras de un murete, la flecha pega en el murete.
  Y lo que uno lleva pesa: con cota de malla o placas uno se hunde (no nada),
  con placas no trepa, y el peso frena y cansa, mucho mas en el agua.

    Flechas    caminar (un paso por casilla)
    C          agacharse / pararse
    1 2 3 4    daga, mandoble, arco, magia
    A          cambiar la armadura (ninguna, cuero, cota, placas)
    Espacio    usar el arma
    Esc        salir

  Novedades: fw_stance_create, fw_stance_free, fw_stance_set_terrain,
  fw_stance_terrain, fw_stance_set_cover, fw_stance_set_speed,
  fw_stance_set_stamina, fw_stance_set_allowed, fw_stance_speed,
  fw_stance_stamina, fw_stance_allowed, fw_stance_allows, fw_stance_at,
  fw_stance_covered, fw_stance_set_max_load, fw_stance_max_load,
  fw_stance_set_load_effect, fw_stance_can_carry, fw_stance_speed_loaded,
  fw_stance_stamina_loaded. }
program NadarTreparAgacharse;

uses SysUtils, fw;

const
  ANCHO = 320;
  ALTO = 180;
  ZOOM = 4;
  LADO = 16;             { pixeles de una casilla }
  CUADROS_PASO = 8;      { cuadros que tarda un paso de pie }
  AGUANTE_MAXIMO = 60;
  CADA_FLECHA = 120;     { cuadros entre flecha y flecha }
  SE_VE_FLECHA = 12;     { cuadros que se ve la flecha }
  SE_VE_AVISO = 60;      { cuadros que se ve lo que paso }

  { # pared, ~ agua honda, - puente, % enredadera, = murete, A el arquero }
  PATIO_TEXTO =
    '####################'#10 +
    '#......%%..........#'#10 +
    '#......%%..~~~~~...#'#10 +
    '#..=...%%..~~~~~...#'#10 +
    '#..=.......~~-~~...#'#10 +
    '#..........~~-~~.A.#'#10 +
    '#......=...~~-~~...#'#10 +
    '#..........~~~~~...#'#10 +
    '#..................#'#10 +
    '####################'#10;

  NOMBRE_POSTURA: array[0..3] of PChar = ('de pie', 'agachado', 'nadando', 'trepando');
  NOMBRE_ARMA: array[0..3] of PChar = ('daga', 'mandoble', 'arco', 'magia');
  USA_ARMA: array[0..3] of LongInt = (FW_CAN_ONE_HAND, FW_CAN_TWO_HANDS, FW_CAN_BOW, FW_CAN_CAST);
  PESO_ARMA: array[0..3] of LongInt = (1, 3, 1, 1);                 { kilos }
  NOMBRE_ARMADURA: array[0..3] of PChar = ('sin armadura', 'cuero', 'cota', 'placas');
  PESO_ARMADURA: array[0..3] of LongInt = (0, 4, 12, 25);

var
  patio: FwGrid;                  { el mapa }
  reglas: FwStance;               { que postura da cada casilla y que deja hacer }
  col: LongInt = 4;               { donde esta el explorador }
  fila: LongInt = 8;
  agachado: LongInt = 0;          { pidio agacharse (1) o no (0) }
  espera: LongInt = 0;            { cuadros que faltan para poder dar otro paso }
  aguante: LongInt = AGUANTE_MAXIMO;
  arma: LongInt = 0;              { indice en NOMBRE_ARMA }
  armadura: LongInt = 1;          { indice en NOMBRE_ARMADURA }
  cuadro: LongInt = 0;            { cuadros desde que empezo }
  flecha: LongInt = 0;            { cuadros que le quedan a la flecha en pantalla }
  flecha_col: LongInt = 0;        { donde pego la flecha }
  flecha_fila: LongInt = 0;
  aviso_tiempo: LongInt = 0;      { cuadros que le quedan al aviso }
  aviso: AnsiString = '';         { lo ultimo que paso }
  golpes: LongInt = 0;            { flechas que le pegaron }

procedure PrepararReglas;
begin
  reglas := fw_stance_create();
  fw_stance_set_terrain(reglas, '~', FW_STANCE_SWIM);
  fw_stance_set_terrain(reglas, '%', FW_STANCE_CLIMB);
  fw_stance_set_cover(reglas, '=');
  fw_stance_set_stamina(reglas, FW_STANCE_SWIM, 4);      { puntos por paso, en este ejemplo }
  fw_stance_set_stamina(reglas, FW_STANCE_CLIMB, 3);
end;

function Postura: LongInt;
begin
  Result := fw_stance_at(reglas, patio, col, fila, agachado <> 0);
end;

{ Los kilos que lleva encima }
function Carga: LongInt;
begin
  Result := PESO_ARMADURA[armadura] + PESO_ARMA[arma];
end;

procedure Avisar(texto: AnsiString);
begin
  aviso := texto;
  aviso_tiempo := SE_VE_AVISO;
end;

{ Un paso hacia (dc, df) si se puede pisar y alcanza el aguante }
procedure Caminar(dc, df: LongInt);
var
  destino_col, destino_fila, destino, gasto: LongInt;
begin
  destino_col := col + dc;
  destino_fila := fila + df;
  if fw_grid_is(patio, destino_col, destino_fila, '#=A') then
    Exit;
  destino := fw_stance_at(reglas, patio, destino_col, destino_fila, agachado <> 0);
  if not fw_stance_can_carry(reglas, destino, Carga) then
  begin
    if destino = FW_STANCE_SWIM then
      Avisar(Format('Con %s te hundis', [NOMBRE_ARMADURA[armadura]]))
    else
      Avisar(Format('Con %s no se trepa', [NOMBRE_ARMADURA[armadura]]));
    Exit;
  end;
  gasto := Trunc(fw_stance_stamina_loaded(reglas, destino, Carga));
  if gasto > aguante then
  begin
    Avisar('Sin aguante: hay que descansar');
    Exit;
  end;
  aguante := aguante - gasto;
  col := destino_col;
  fila := destino_fila;
  espera := Trunc(CUADROS_PASO / fw_stance_speed_loaded(reglas, destino, Carga));
end;

procedure UsarArma;
begin
  if fw_stance_allows(reglas, Postura, USA_ARMA[arma]) then
    Avisar(Format('Usa %s %s', [NOMBRE_ARMA[arma], NOMBRE_POSTURA[Postura]]))
  else
    Avisar(Format('No se puede usar %s %s', [NOMBRE_ARMA[arma], NOMBRE_POSTURA[Postura]]));
end;

{ Nadando o trepando no hay como sacarse ni ponerse nada }
procedure CambiarArmadura;
begin
  if Postura >= FW_STANCE_SWIM then
  begin
    Avisar('Asi no se cambia la armadura');
    Exit;
  end;
  armadura := (armadura + 1) mod 4;
end;

procedure Teclas;
begin
  if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
  if fw_was_key_pressed(FW_KEY_C) then      agachado := 1 - agachado;
  if fw_was_key_pressed(FW_KEY_1) then      arma := 0;
  if fw_was_key_pressed(FW_KEY_2) then      arma := 1;
  if fw_was_key_pressed(FW_KEY_3) then      arma := 2;
  if fw_was_key_pressed(FW_KEY_4) then      arma := 3;
  if fw_was_key_pressed(FW_KEY_A) then      CambiarArmadura;
  if fw_was_key_pressed(FW_KEY_SPACE) then  UsarArma;
  if espera > 0 then
    Exit;
  if fw_is_key_down(FW_KEY_LEFT) then        Caminar(-1, 0)
  else if fw_is_key_down(FW_KEY_RIGHT) then  Caminar(1, 0)
  else if fw_is_key_down(FW_KEY_UP) then     Caminar(0, -1)
  else if fw_is_key_down(FW_KEY_DOWN) then   Caminar(0, 1);
end;

{ El arquero tira: si el explorador esta tapado, pega en el murete }
procedure TirarFlecha;
var
  arquero_col, arquero_fila: LongInt;
begin
  arquero_col := fw_grid_find_col(patio, 'A');
  arquero_fila := fw_grid_find_row(patio, 'A');
  flecha := SE_VE_FLECHA;
  flecha_col := col;
  flecha_fila := fila;
  if fw_stance_covered(reglas, patio, col, fila, arquero_col, arquero_fila, agachado <> 0) then
  begin
    Avisar('La flecha pega en el murete');
    Exit;
  end;
  golpes := golpes + 1;
  Avisar('La flecha te alcanza');
end;

procedure Actualizar;
begin
  cuadro := cuadro + 1;
  if espera > 0 then
    espera := espera - 1;
  if (Postura <= FW_STANCE_CROUCH) and (aguante < AGUANTE_MAXIMO) and (cuadro mod 4 = 0) then
    aguante := aguante + 1;                       { en el piso se recupera }
  if cuadro mod CADA_FLECHA = 0 then
    TirarFlecha;
  if flecha > 0 then
    flecha := flecha - 1;
  if aviso_tiempo > 0 then
    aviso_tiempo := aviso_tiempo - 1;
end;

function ColorDe(casilla: LongInt): FwColor;
begin
  if casilla = Ord('#') then Exit(fw_rgb(60, 56, 64));
  if casilla = Ord('~') then Exit(fw_rgb(30, 60, 110));
  if casilla = Ord('-') then Exit(fw_rgb(110, 80, 50));
  if casilla = Ord('%') then Exit(fw_rgb(40, 100, 50));
  if casilla = Ord('=') then Exit(fw_rgb(120, 112, 100));
  Result := fw_rgb(34, 34, 40);
end;

procedure DibujarPatio;
var
  c, f, arquero_col, arquero_fila: LongInt;
begin
  for f := 0 to fw_grid_rows(patio) - 1 do
    for c := 0 to fw_grid_cols(patio) - 1 do
      fw_fill_rect(c * LADO, f * LADO, LADO, LADO, ColorDe(fw_grid_get(patio, c, f)));
  arquero_col := fw_grid_find_col(patio, 'A');
  arquero_fila := fw_grid_find_row(patio, 'A');
  fw_fill_rect(arquero_col * LADO + 4, arquero_fila * LADO + 2, 8, 12, fw_rgb(170, 60, 50));
end;

{ De pie, entero; agachado, la mitad; nadando, solo la cabeza; trepando, con los brazos }
procedure DibujarExplorador;
var
  x, y, ahora: LongInt;
  color: FwColor;
begin
  x := col * LADO;
  y := fila * LADO;
  color := fw_rgb(230, 200, 140);
  ahora := Postura;
  if ahora = FW_STANCE_STAND then
    fw_fill_rect(x + 5, y + 2, 6, 13, color);
  if ahora = FW_STANCE_CROUCH then
    fw_fill_rect(x + 4, y + 8, 8, 7, color);
  if ahora = FW_STANCE_SWIM then
    fw_fill_rect(x + 5, y + 6, 6, 5, color);
  if ahora = FW_STANCE_CLIMB then
  begin
    fw_fill_rect(x + 5, y + 3, 6, 12, color);
    fw_fill_rect(x + 2, y + 2, 12, 2, color);
  end;
end;

procedure DibujarFlecha;
var
  desde_x, desde_y: Single;
begin
  if flecha <= 0 then
    Exit;
  desde_x := fw_grid_find_col(patio, 'A') * LADO + 8.0;
  desde_y := fw_grid_find_row(patio, 'A') * LADO + 8.0;
  fw_draw_line(desde_x, desde_y, flecha_col * LADO + 8.0, flecha_fila * LADO + 8.0,
               fw_rgb(240, 230, 200));
end;

procedure DibujarInterfaz;
var
  texto: AnsiString;
begin
  texto := Format('%s, aguante %d, %s, %s', [NOMBRE_POSTURA[Postura], aguante, NOMBRE_ARMA[arma],
                                            NOMBRE_ARMADURA[armadura]]);
  fw_draw_debug_text(PChar(texto), 4, ALTO - 18, fw_rgb(220, 220, 230));
  texto := Format('golpes %d', [golpes]);
  fw_draw_debug_text(PChar(texto), ANCHO - 76, 4, fw_rgb(220, 220, 230));
  if aviso_tiempo > 0 then
    fw_draw_debug_text(PChar(aviso), 4, ALTO - 9, fw_rgb(240, 200, 120));
end;

begin
  if not fw_init('93 - Nadar, trepar, agacharse', ANCHO * ZOOM, ALTO * ZOOM, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
  patio := fw_grid_from_text(PATIO_TEXTO);
  PrepararReglas;

  while fw_frame() do
  begin
    { entrada }
    Teclas;

    { logica }
    Actualizar;

    { dibujo }
    fw_clear(fw_rgb(10, 10, 14));
    DibujarPatio;
    DibujarExplorador;
    DibujarFlecha;

    { interfaz }
    DibujarInterfaz;
  end;

  fw_stance_free(reglas);
  fw_grid_free(patio);
  fw_shutdown();
end.
