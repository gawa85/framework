{ Ejemplo 35 - Equipo y habilidades

  Oleadas de esqueletos en una arena isometrica. Lo que sueltan se equipa
  al pisarlo y cambia las estadisticas del heroe; las habilidades tienen
  tiempo de recarga y dos de ellas son mejoras que duran unos segundos.

    WASD / flechas     moverse
    Mouse              hacia donde mira
    Click izquierdo    tajo
    1                  torbellino: pega a todos alrededor y los empuja
    2                  embestida: corre hacia adelante sin que lo toquen
    3                  grito de guerra: +50 % de fuerza por 6 segundos
    4                  piel de piedra: +40 % de armadura por 5 segundos
    Enter              empezar de nuevo

  Las estadisticas (fuerza, armadura, velocidad) salen de fw_stats: base +
  equipo + mejoras. Cada frame se le pasan al luchador (ataque y armadura).

  Novedades: fw_stats_create, fw_stats_set_base, fw_stats_get, fw_stats_add,
  fw_stats_remove, fw_stats_time_left, fw_stats_source_count,
  fw_stats_source_name, fw_move_set_cooldown, fw_fighter_cooldown,
  fw_move_set_knockback, fw_fighter_push_x, fw_fighter_push_y,
  fw_fighter_set_attack_multiplier, fw_fighter_set_armor, fw_time_freeze. }
program EquipoYHabilidades;

uses SysUtils, Math, fw;

const
  ANCHO_PANTALLA      = 480;    { pantalla logica }
  ALTO_PANTALLA       = 270;
  ANCHO_CASILLA       = 32;     { pixeles del rombo }
  ALTO_CASILLA        = 16;
  LADO_ARENA          = 16;     { casillas, con la pared del borde }
  MAX_ESQUELETOS      = 12;
  MAX_PISO            = 16;     { objetos tirados }
  ALCANCE_TAJO        = 1.5;    { casillas }
  ALCANCE_TORBELLINO  = 1.8;
  ALCANCE_ESQUELETO   = 1.2;
  FRENTE              = 70;     { grados a cada lado: lo que alcanza un tajo }
  VELOCIDAD_ESQUELETO = 1.3;    { casillas por segundo }
  VELOCIDAD_EMBESTIDA = 9.0;
  SEPARACION          = 0.8;    { casillas: no se pisan }
  FUERZA_BASE         = 10;     { con 10 el ataque vale x1 }
  IMPACTO             = 0.06;   { segundos quieto al pegar fuerte }

  { Movimientos (de 0 a 63) }
  TAJO            = 0;
  TORBELLINO      = 1;
  EMBESTIDA       = 2;
  GRITO           = 3;
  PIEL            = 4;
  GOLPE_ESQUELETO = 5;

  { Las habilidades de las teclas 1 a 4 }
  HABILIDADES = 4;
  HABILIDAD: array[0..HABILIDADES - 1] of LongInt = (TORBELLINO, EMBESTIDA, GRITO, PIEL);
  NOMBRE_HABILIDAD: array[0..HABILIDADES - 1] of String = ('Torb', 'Emb', 'Grit', 'Piel');

  { Equipo: cada objeto va en una ranura y modifica una o dos estadisticas }
  ARMA     = 0;
  ARMADURA = 1;
  ANILLO   = 2;
  RANURAS  = 3;
  NOMBRE_RANURA: array[0..RANURAS - 1] of String = ('Arma', 'Armadura', 'Anillo');

type
  TObjeto = record
    nombre: String;             { tambien es el nombre de la fuente en fw_stats }
    ranura: LongInt;
    estadistica: String;
    suma, porcentaje: Single;
    otra: String;               { segunda estadistica (o '') }
    otraPorcentaje: Single;
  end;

  TEsqueleto = record
    luchador: FwFighter;
    col, fila: Single;
    pausa: Single;              { segundos hasta que pueda volver a atacar }
  end;

  TObjetoEnElPiso = record
    objeto: LongInt;
    col, fila: Single;
  end;

const
  TAMANO_CATALOGO = 6;
  CATALOGO: array[0..TAMANO_CATALOGO - 1] of TObjeto = (
    (nombre: 'Espada oxidada';    ranura: ARMA;     estadistica: 'fuerza';    suma: 2;
     porcentaje: 0;    otra: '';          otraPorcentaje: 0),
    (nombre: 'Hacha pesada';      ranura: ARMA;     estadistica: 'fuerza';    suma: 7;
     porcentaje: 0;    otra: 'velocidad'; otraPorcentaje: -0.15),
    (nombre: 'Cota de malla';     ranura: ARMADURA; estadistica: 'armadura';  suma: 0.15;
     porcentaje: 0;    otra: '';          otraPorcentaje: 0),
    (nombre: 'Peto de hierro';    ranura: ARMADURA; estadistica: 'armadura';  suma: 0.30;
     porcentaje: 0;    otra: 'velocidad'; otraPorcentaje: -0.10),
    (nombre: 'Anillo del viento'; ranura: ANILLO;   estadistica: 'velocidad'; suma: 0;
     porcentaje: 0.25; otra: '';          otraPorcentaje: 0),
    (nombre: 'Anillo de furia';   ranura: ANILLO;   estadistica: 'fuerza';    suma: 0;
     porcentaje: 0.20; otra: '';          otraPorcentaje: 0));

var
  arena: FwGrid;
  heroe: FwFighter = 0;
  estadisticas: FwStats;
  heroeCol, heroeFila: Single;
  equipado: array[0..RANURAS - 1] of LongInt;    { numero de objeto, -1 si nada }
  esqueletos: array[0..MAX_ESQUELETOS - 1] of TEsqueleto;
  cantidadEsqueletos: LongInt = 0;
  piso: array[0..MAX_PISO - 1] of TObjetoEnElPiso;
  enPiso: LongInt;
  oleada: LongInt;
  dt, centroX, centroY: Single;
  i: LongInt;

procedure PrepararMovimientos;
begin
  {                            tipo              prepara activo recupera (segundos) }
  fw_move_set(TAJO,            FW_MOVE_ATTACK,   0.10, 0.12, 0.25);
  fw_move_set(TORBELLINO,      FW_MOVE_ATTACK,   0.15, 0.40, 0.30);
  fw_move_set(EMBESTIDA,       FW_MOVE_DODGE,    0.00, 0.25, 0.10);
  fw_move_set(GRITO,           FW_MOVE_CAST,     0.20, 0.05, 0.20);
  fw_move_set(PIEL,            FW_MOVE_CAST,     0.20, 0.05, 0.20);
  fw_move_set(GOLPE_ESQUELETO, FW_MOVE_ATTACK,   0.50, 0.10, 0.60);
  fw_move_set_damage(TAJO, 10, 20);
  fw_move_set_damage(TORBELLINO, 14, 40);
  fw_move_set_damage(GOLPE_ESQUELETO, 8, 10);
  fw_move_set_knockback(TAJO, 0.4);               { casillas que empuja }
  fw_move_set_knockback(TORBELLINO, 1.8);
  fw_move_set_cooldown(TORBELLINO, 4);            { segundos hasta poder repetirla }
  fw_move_set_cooldown(EMBESTIDA, 2.5);
  fw_move_set_cooldown(GRITO, 12);
  fw_move_set_cooldown(PIEL, 15);
end;

{ Una sala cuadrada con cuatro columnas }
procedure PrepararArena;
begin
  arena := fw_grid_create(LADO_ARENA, LADO_ARENA, Ord('#'));
  fw_grid_set_shape(arena, FW_GRID_ISO);
  fw_grid_set_cell_size(arena, ANCHO_CASILLA, ALTO_CASILLA);
  fw_grid_fill_area(arena, 1, 1, LADO_ARENA - 2, LADO_ARENA - 2, Ord('.'));
  fw_grid_set(arena, 5, 5, Ord('#'));
  fw_grid_set(arena, 10, 5, Ord('#'));
  fw_grid_set(arena, 5, 10, Ord('#'));
  fw_grid_set(arena, 10, 10, Ord('#'));
  fw_grid_set_color(arena, '.', fw_rgb(66, 62, 56));
  fw_grid_set_color(arena, '#', fw_rgb(30, 28, 26));
end;

{ Los numeros y avisos salen arriba de quien recibe }
procedure Mostrar(col, fila: Single; const texto: String; color: FwColor);
var x, y: Single;
begin
  x := fw_iso_to_world_x(col, fila, 0);
  y := fw_iso_to_world_y(col, fila, 30);
  fw_popup_add(x, y, texto, color);
end;

procedure Equipar(objeto: LongInt);
var anterior: LongInt;
begin
  with CATALOGO[objeto] do
  begin
    anterior := equipado[ranura];
    if anterior >= 0 then
      fw_stats_remove(estadisticas, CATALOGO[anterior].nombre);    { todo lo del anterior }
    fw_stats_add(estadisticas, nombre, estadistica,
                 suma, porcentaje, 0);                              { 0 segundos: para siempre }
    if otra <> '' then
      fw_stats_add(estadisticas, nombre, otra, 0, otraPorcentaje, 0);
    equipado[ranura] := objeto;
    Mostrar(heroeCol, heroeFila, nombre, fw_rgb(240, 210, 120));
  end;
end;

procedure NuevaOleada;
var k: LongInt;
    aLoLargo: Single;
    ladosCol, ladosFila: array[0..3] of Single;
begin
  Inc(oleada);
  cantidadEsqueletos := Min(1 + oleada, MAX_ESQUELETOS);
  for k := 0 to cantidadEsqueletos - 1 do
    with esqueletos[k] do
    begin
      if luchador <> 0 then
        fw_fighter_free(luchador);
      luchador := fw_fighter_create(25 + 5 * oleada);
      { entran por los cuatro lados }
      aLoLargo := 2 + (k * 5) mod (LADO_ARENA - 4);
      ladosCol[0] := aLoLargo;
      ladosCol[1] := aLoLargo;
      ladosCol[2] := 1.5;
      ladosCol[3] := LADO_ARENA - 1.5;
      ladosFila[0] := 1.5;
      ladosFila[1] := LADO_ARENA - 1.5;
      ladosFila[2] := aLoLargo;
      ladosFila[3] := aLoLargo;
      col := ladosCol[k mod 4];
      fila := ladosFila[k mod 4];
      pausa := fw_random_float(0.5, 1.5);
    end;
end;

procedure Empezar;
var k: LongInt;
begin
  if heroe <> 0 then
  begin
    fw_fighter_free(heroe);
    fw_stats_free(estadisticas);
  end;
  heroe := fw_fighter_create(100);
  fw_fighter_set_resource(heroe, FW_RES_POISE, 40, 20, 1);
  estadisticas := fw_stats_create();
  fw_stats_set_base(estadisticas, 'fuerza', FUERZA_BASE);
  fw_stats_set_base(estadisticas, 'armadura', 0);
  fw_stats_set_base(estadisticas, 'velocidad', 3.2);       { casillas por segundo }
  for k := 0 to RANURAS - 1 do
    equipado[k] := -1;
  Equipar(0);                                              { arranca con la espada oxidada }
  heroeCol := LADO_ARENA / 2;
  heroeFila := LADO_ARENA / 2;
  enPiso := 0;
  oleada := 0;
  NuevaOleada;
end;

{ Las estadisticas mandan: ataque y armadura del luchador }
procedure AplicarEstadisticas;
var fuerza: Single;
begin
  fuerza := fw_stats_get(estadisticas, 'fuerza');
  fw_fighter_set_attack_multiplier(heroe, fuerza / FUERZA_BASE);
  fw_fighter_set_armor(heroe, fw_stats_get(estadisticas, 'armadura'));
end;

{ Mueve si la casilla de destino es piso: primero en columnas, despues en filas }
procedure Mover(var col, fila: Single; pasoCol, pasoFila: Single);
begin
  if fw_grid_is(arena, Floor(col + pasoCol), Floor(fila), '.') then
    col := col + pasoCol;
  if fw_grid_is(arena, Floor(col), Floor(fila + pasoFila), '.') then
    fila := fila + pasoFila;
end;

procedure UsarHabilidad(numero: LongInt);
var movimiento: LongInt;
begin
  movimiento := HABILIDAD[numero];
  if not fw_fighter_start(heroe, movimiento) then
    Exit;                                       { ocupado o recargando }
  if movimiento = GRITO then
  begin
    fw_stats_add(estadisticas, 'Grito de guerra', 'fuerza', 0, 0.5, 6);
    Mostrar(heroeCol, heroeFila, '+50% fuerza', FW_YELLOW);
  end;
  if movimiento = PIEL then
  begin
    fw_stats_add(estadisticas, 'Piel de piedra', 'armadura', 0.4, 0, 5);
    Mostrar(heroeCol, heroeFila, '+40% armadura', fw_rgb(160, 200, 255));
  end;
end;

{ Las flechas mueven en la pantalla: hay que pasarlas a columnas y filas }
procedure MoverHeroe(dt: Single);
var mira, paso, pasoCol, pasoFila, derecha, abajo, largo: Single;
begin
  mira := fw_fighter_facing(heroe);
  if fw_fighter_move(heroe) = EMBESTIDA then
  begin
    paso := VELOCIDAD_EMBESTIDA * dt;
    pasoCol := fw_dir_x(mira) * paso;
    pasoFila := fw_dir_y(mira) * paso;
    Mover(heroeCol, heroeFila, pasoCol, pasoFila);
    Exit;
  end;
  if not fw_fighter_is_free(heroe) then
    Exit;
  derecha := fw_axis_x();
  abajo := fw_axis_y();
  pasoCol := derecha + abajo;
  pasoFila := abajo - derecha;
  largo := Sqrt(pasoCol * pasoCol + pasoFila * pasoFila);
  if largo = 0 then
    Exit;
  paso := fw_stats_get(estadisticas, 'velocidad') * dt / largo;
  Mover(heroeCol, heroeFila, pasoCol * paso, pasoFila * paso);
end;

{ Mira hacia el mouse (no se puede girar en medio de un golpe) }
procedure ApuntarHeroe;
var mouseX, mouseY, col, fila: Single;
begin
  if not fw_fighter_is_free(heroe) then
    Exit;
  mouseX := fw_screen_to_world_x(fw_mouse_x(), fw_mouse_y());
  mouseY := fw_screen_to_world_y(fw_mouse_x(), fw_mouse_y());
  col := fw_iso_col_at(mouseX, mouseY);
  fila := fw_iso_row_at(mouseX, mouseY);
  fw_fighter_set_facing(heroe, fw_angle_to(heroeCol, heroeFila, col, fila));
end;

procedure SoltarBotin(col, fila: Single);
begin
  if (enPiso = MAX_PISO) or (fw_random_pick('60,40') = 0) then
    Exit;                                       { 40 % de las veces suelta algo }
  piso[enPiso].objeto := fw_random_int(0, TAMANO_CATALOGO - 1);
  piso[enPiso].col := col;
  piso[enPiso].fila := fila;
  Inc(enPiso);
end;

procedure LevantarObjetos;
var k: LongInt;
begin
  for k := enPiso - 1 downto 0 do
  begin
    if fw_distance(heroeCol, heroeFila, piso[k].col, piso[k].fila) > 0.6 then
      Continue;
    Equipar(piso[k].objeto);
    Dec(enPiso);
    piso[k] := piso[enPiso];                    { el ultimo ocupa su lugar }
  end;
end;

{ Pega si corresponde y muestra el resultado }
procedure Golpear(var esqueleto: TEsqueleto);
var resultado: LongInt;
    dano: Single;
begin
  resultado := fw_fighter_hit(heroe, esqueleto.luchador);
  if resultado = FW_HIT_NONE then
    Exit;
  dano := fw_fighter_last_damage(esqueleto.luchador);
  Mostrar(esqueleto.col, esqueleto.fila, IntToStr(Round(dano)), FW_WHITE);
  if (resultado = FW_HIT_STAGGERED) or (fw_fighter_move(heroe) = TORBELLINO) then
    fw_time_freeze(IMPACTO);                    { los golpes fuertes se sienten }
  if resultado = FW_HIT_KILLED then
    SoltarBotin(esqueleto.col, esqueleto.fila);
end;

procedure GolpesDelHeroe;
var k, movimiento: LongInt;
    distancia, haciaEl: Single;
begin
  movimiento := fw_fighter_move(heroe);
  for k := 0 to cantidadEsqueletos - 1 do
  begin
    if fw_fighter_is_dead(esqueletos[k].luchador) then
      Continue;
    distancia := fw_distance(heroeCol, heroeFila, esqueletos[k].col, esqueletos[k].fila);
    if (movimiento = TORBELLINO) and (distancia <= ALCANCE_TORBELLINO) then
      Golpear(esqueletos[k]);                   { para todos lados }
    if (movimiento <> TAJO) or (distancia > ALCANCE_TAJO) then
      Continue;
    haciaEl := fw_angle_to(heroeCol, heroeFila, esqueletos[k].col, esqueletos[k].fila);
    if Abs(fw_angle_difference(fw_fighter_facing(heroe), haciaEl)) <= FRENTE then
      Golpear(esqueletos[k]);
  end;
end;

{ Se acerca, ataca cada tanto y vuela si lo empujan }
procedure PensarEsqueleto(var esqueleto: TEsqueleto; dt: Single);
var luchador: FwFighter;
    empujeCol, empujeFila, haciaHeroe, distancia, paso, pasoCol, pasoFila: Single;
    resultado: LongInt;
begin
  luchador := esqueleto.luchador;
  empujeCol := fw_fighter_push_x(luchador);
  empujeFila := fw_fighter_push_y(luchador);
  Mover(esqueleto.col, esqueleto.fila, empujeCol, empujeFila);
  if fw_fighter_is_dead(luchador) or fw_fighter_is_dead(heroe) then
    Exit;
  haciaHeroe := fw_angle_to(esqueleto.col, esqueleto.fila, heroeCol, heroeFila);
  distancia := fw_distance(esqueleto.col, esqueleto.fila, heroeCol, heroeFila);
  esqueleto.pausa := esqueleto.pausa - dt;
  if (fw_fighter_phase(luchador) = FW_PHASE_ACTIVE) and (distancia <= ALCANCE_ESQUELETO + 0.3) then
  begin
    resultado := fw_fighter_hit(luchador, heroe);
    if (resultado = FW_HIT_TAKEN) or (resultado = FW_HIT_STAGGERED) then
      Mostrar(heroeCol, heroeFila, '-' + IntToStr(Round(fw_fighter_last_damage(heroe))), FW_RED);
  end;
  if not fw_fighter_is_free(luchador) then
    Exit;
  fw_fighter_set_facing(luchador, haciaHeroe);
  if distancia > ALCANCE_ESQUELETO then
  begin
    paso := VELOCIDAD_ESQUELETO * dt;
    pasoCol := fw_dir_x(haciaHeroe) * paso;
    pasoFila := fw_dir_y(haciaHeroe) * paso;
    Mover(esqueleto.col, esqueleto.fila, pasoCol, pasoFila);
    Exit;
  end;
  if esqueleto.pausa > 0 then
    Exit;
  fw_fighter_start(luchador, GOLPE_ESQUELETO);
  esqueleto.pausa := fw_random_float(0.8, 1.8);
end;

{ Nadie se pisa: cada esqueleto se corre del heroe y de los otros }
procedure Separar;
var uno, k: LongInt;
    otroCol, otroFila, distancia, falta, afuera, pasoCol, pasoFila: Single;
begin
  for uno := 0 to cantidadEsqueletos - 1 do
  begin
    if fw_fighter_is_dead(esqueletos[uno].luchador) then
      Continue;
    for k := -1 to cantidadEsqueletos - 1 do
    begin
      otroCol := heroeCol;
      otroFila := heroeFila;
      if k >= 0 then
      begin
        if (k = uno) or fw_fighter_is_dead(esqueletos[k].luchador) then
          Continue;
        otroCol := esqueletos[k].col;
        otroFila := esqueletos[k].fila;
      end;
      with esqueletos[uno] do
      begin
        distancia := fw_distance(col, fila, otroCol, otroFila);
        if (distancia >= SEPARACION) or (distancia = 0) then
          Continue;
        falta := (SEPARACION - distancia) / 2;
        afuera := fw_angle_to(otroCol, otroFila, col, fila);
        pasoCol := fw_dir_x(afuera) * falta;
        pasoFila := fw_dir_y(afuera) * falta;
        Mover(col, fila, pasoCol, pasoFila);
      end;
    end;
  end;
end;

function OleadaTerminada: Boolean;
var k: LongInt;
begin
  for k := 0 to cantidadEsqueletos - 1 do
    if not fw_fighter_is_dead(esqueletos[k].luchador) then
      Exit(False);
  Result := True;
end;

procedure DibujarArena;
var col, fila, k: LongInt;
    color, colorHeroe: FwColor;
    colorRanura: array[0..RANURAS - 1] of FwColor;
    giro, angulo, cuchillaCol, cuchillaFila: Single;
begin
  fw_clear(FW_BLACK);
  fw_grid_draw(arena);
  for fila := 0 to LADO_ARENA - 1 do
    for col := 0 to LADO_ARENA - 1 do
      if fw_grid_is(arena, col, fila, '#') then
        fw_iso_draw_box(col, fila, 0, 1, 14, fw_rgb(90, 82, 72));
  colorRanura[ARMA] := fw_rgb(220, 220, 230);
  colorRanura[ARMADURA] := fw_rgb(120, 160, 220);
  colorRanura[ANILLO] := fw_rgb(240, 200, 60);
  for k := 0 to enPiso - 1 do
  begin
    color := colorRanura[CATALOGO[piso[k].objeto].ranura];
    fw_iso_draw_box(piso[k].col - 0.5, piso[k].fila - 0.5, 0, 0.25, 5, color);
  end;
  for k := 0 to cantidadEsqueletos - 1 do
    with esqueletos[k] do
    begin
      if fw_fighter_is_dead(luchador) then
        Continue;
      color := fw_rgb(215, 208, 190);
      if fw_fighter_phase(luchador) = FW_PHASE_WINDUP then
        color := fw_color_lerp(color, FW_RED, fw_fighter_phase_progress(luchador));   { avisa }
      fw_iso_draw_box(col - 0.5, fila - 0.5, 0, 0.35, 20, color);
    end;

  { el heroe, y si gira, ocho cuchillas alrededor }
  colorHeroe := fw_rgb(70, 120, 230);
  if fw_stats_time_left(estadisticas, 'Piel de piedra') > 0 then
    colorHeroe := fw_rgb(150, 150, 160);
  fw_iso_draw_box(heroeCol - 0.5, heroeFila - 0.5, 0, 0.4, 22, colorHeroe);
  if (fw_fighter_move(heroe) = TORBELLINO) and (fw_fighter_phase(heroe) = FW_PHASE_ACTIVE) then
  begin
    giro := fw_fighter_phase_progress(heroe) * 360;
    for k := 0 to 7 do
    begin
      angulo := giro + k * 45;
      cuchillaCol := heroeCol + fw_dir_x(angulo) * 1.2 - 0.5;
      cuchillaFila := heroeFila + fw_dir_y(angulo) * 1.2 - 0.5;
      fw_iso_draw_box(cuchillaCol, cuchillaFila, 8, 0.15, 4, fw_rgb(230, 230, 240));
    end;
  end;
  fw_popup_draw();                              { tambien vacia la cola de cajas }
end;

{ Las cuatro habilidades: oscuras mientras se recargan }
procedure DibujarHabilidades;
const LADO = 36;
var k: LongInt;
    x, y, casillaX, falta: Single;
begin
  x := ANCHO_PANTALLA / 2 - 2 * (LADO + 4);
  y := ALTO_PANTALLA - LADO - 6;
  for k := 0 to HABILIDADES - 1 do
  begin
    casillaX := x + k * (LADO + 4);
    fw_fill_rect(casillaX, y, LADO, LADO, fw_rgb(60, 50, 40));
    falta := fw_fighter_cooldown(heroe, HABILIDAD[k]);
    if falta > 0 then
    begin
      fw_fill_rect(casillaX, y, LADO, LADO, fw_rgba(0, 0, 0, 170));
      fw_draw_debug_text(IntToStr(Ceil(falta)), casillaX + 14, y + 16, fw_rgb(200, 200, 200));
    end
    else
      fw_draw_debug_text(NOMBRE_HABILIDAD[k], casillaX + 2, y + 16, FW_WHITE);
    fw_draw_debug_text(IntToStr(k + 1), casillaX + 2, y + 2, FW_YELLOW);
    fw_draw_rect(casillaX, y, LADO, LADO, fw_rgb(150, 130, 100));
  end;
end;

{ Estadisticas, equipo y mejoras activas, a la izquierda }
procedure DibujarPanel;
var y, falta, fuerza, armadura, velocidad: Single;
    k: LongInt;
    nombre, fuente: String;
begin
  y := 8;
  fw_draw_debug_text('Oleada ' + IntToStr(oleada), 8, y, fw_rgb(230, 210, 160));
  y := y + 14;
  fw_draw_debug_text('Vida ' + FormatFloat('0', fw_fighter_health(heroe)), 8, y, FW_RED);
  y := y + 10;
  fuerza := fw_stats_get(estadisticas, 'fuerza');
  fw_draw_debug_text('Fuerza ' + FormatFloat('0.0', fuerza), 8, y, FW_WHITE);
  y := y + 10;
  armadura := fw_stats_get(estadisticas, 'armadura') * 100;
  fw_draw_debug_text('Armadura ' + FormatFloat('0', armadura) + '%', 8, y, FW_WHITE);
  y := y + 10;
  velocidad := fw_stats_get(estadisticas, 'velocidad');
  fw_draw_debug_text('Velocidad ' + FormatFloat('0.0', velocidad), 8, y, FW_WHITE);
  y := y + 14;
  for k := 0 to RANURAS - 1 do
  begin
    nombre := '-';
    if equipado[k] >= 0 then
      nombre := CATALOGO[equipado[k]].nombre;
    fw_draw_debug_text(NOMBRE_RANURA[k] + ': ' + nombre, 8, y, fw_rgb(200, 190, 170));
    y := y + 10;
  end;
  { las fuentes con tiempo son las mejoras de las habilidades }
  y := y + 4;
  for k := 0 to fw_stats_source_count(estadisticas) - 1 do
  begin
    fuente := fw_stats_source_name(estadisticas, k);
    falta := fw_stats_time_left(estadisticas, fuente);
    if falta <= 0 then
      Continue;
    fw_draw_debug_text(fuente + ' ' + FormatFloat('0.0', falta) + ' s', 8, y, FW_YELLOW);
    y := y + 10;
  end;
end;

procedure DibujarInterfaz;
var final: String;
    ancho: Single;
begin
  fw_camera_reset();
  DibujarPanel;
  DibujarHabilidades;
  if fw_fighter_is_dead(heroe) then
  begin
    final := 'CAISTE  -  Enter: otra vez';
    ancho := fw_text_width(FW_NONE, final);
    fw_draw_debug_text(final, (ANCHO_PANTALLA - ancho) / 2, ALTO_PANTALLA / 2 - 4, FW_WHITE);
  end;
end;

begin
  if not fw_init('35 - Equipo y habilidades', ANCHO_PANTALLA * 2, ALTO_PANTALLA * 2, 0) then
    Halt(1);
  fw_set_logical_size(ANCHO_PANTALLA, ALTO_PANTALLA, FW_SCALE_LETTERBOX);
  fw_iso_setup(ANCHO_CASILLA, ALTO_CASILLA);      { el mismo rombo que la grilla }
  fw_random_randomize();
  PrepararMovimientos;
  PrepararArena;
  Empezar;

  while fw_frame() do
  begin
    dt := fw_delta();

    { camara: la arena entera, corrida a la derecha (a la izquierda va el panel) }
    centroX := fw_iso_to_world_x(LADO_ARENA / 2, LADO_ARENA / 2, 0);
    centroY := fw_iso_to_world_y(LADO_ARENA / 2, LADO_ARENA / 2, 0);
    fw_camera_set(centroX - 40, centroY + 6, 0.9, 0);

    { entrada }
    if fw_was_key_pressed(FW_KEY_ENTER) then Empezar;
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
    if not fw_fighter_is_dead(heroe) then
    begin
      ApuntarHeroe;
      if fw_was_mouse_pressed(FW_MOUSE_LEFT) then fw_fighter_start(heroe, TAJO);
      if fw_was_key_pressed(FW_KEY_1) then UsarHabilidad(0);
      if fw_was_key_pressed(FW_KEY_2) then UsarHabilidad(1);
      if fw_was_key_pressed(FW_KEY_3) then UsarHabilidad(2);
      if fw_was_key_pressed(FW_KEY_4) then UsarHabilidad(3);
    end;

    { logica }
    AplicarEstadisticas;
    if not fw_fighter_is_dead(heroe) then
      MoverHeroe(dt);
    for i := 0 to cantidadEsqueletos - 1 do
      PensarEsqueleto(esqueletos[i], dt);
    Separar;
    fw_fighter_set_position(heroe, heroeCol, heroeFila);
    for i := 0 to cantidadEsqueletos - 1 do
      fw_fighter_set_position(esqueletos[i].luchador, esqueletos[i].col, esqueletos[i].fila);
    GolpesDelHeroe;
    LevantarObjetos;
    if OleadaTerminada then
      NuevaOleada;

    { dibujo }
    DibujarArena;

    { interfaz }
    DibujarInterfaz;
  end;

  fw_shutdown();
end.
