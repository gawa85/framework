{ Ejemplo 34 - Duelo en la cripta (combate de accion)

  Un duelo contra el Centinela de ceniza en una cripta isometrica. Cada
  ataque suyo se ve venir (se ilumina) y se contrarresta distinto.

    WASD / flechas     moverse
    Mouse              hacia donde mira
    Click izquierdo    tajo
    R                  golpe especial (lento, rompe el equilibrio)
    Click derecho      guardia (mantener)
    Q                  desviar (parry) justo antes del golpe
    Espacio            rodar (no te toca nada)
    F                  saltar (los barridos pasan por abajo)
    E                  bola de fuego (gasta mana)
    1                  tomar un frasco de vida
    Enter              empezar de nuevo

  Tajo amarillo: se desvia o se bloquea. Mazazo rojo: no se bloquea, hay que
  rodar. Barrido azul: se salta. La espalda del Centinela es su punto debil
  y, aturdido (desviado o sin equilibrio), recibe golpes criticos.

  Novedades: fw_move_set, fw_move_set_cost, fw_move_set_damage,
  fw_move_set_low, fw_move_set_unblockable, fw_fighter_create,
  fw_fighter_free, fw_fighter_set_position, fw_fighter_set_facing,
  fw_fighter_facing, fw_fighter_set_resource, fw_fighter_resource,
  fw_fighter_resource_max, fw_fighter_start, fw_fighter_phase,
  fw_fighter_move, fw_fighter_phase_progress, fw_fighter_entered,
  fw_fighter_is_free, fw_fighter_set_blocking, fw_fighter_is_blocking,
  fw_fighter_set_guard, fw_fighter_set_weak_spot, fw_fighter_set_stagger,
  fw_fighter_hit, fw_fighter_damage, fw_fighter_last_damage,
  fw_fighter_last_multiplier, fw_fighter_health, fw_fighter_max_health,
  fw_fighter_heal, fw_fighter_is_dead, fw_angle_difference, fw_rotate_towards. }
program Duelo;

uses SysUtils, Math, fw;

const
  ANCHO_PANTALLA    = 480;      { pantalla logica }
  ALTO_PANTALLA     = 270;
  ANCHO_CASILLA     = 32;       { pixeles del rombo }
  ALTO_CASILLA      = 16;
  LADO_ARENA        = 14;       { casillas, con la pared del borde }
  VELOCIDAD_HEROE   = 3.2;      { casillas por segundo }
  VELOCIDAD_RODANDO = 7.0;
  VELOCIDAD_JEFE    = 1.5;
  GIRO_JEFE         = 110;      { grados por segundo: por eso se le llega a la espalda }
  ALCANCE_HEROE     = 1.5;      { casillas }
  ALCANCE_JEFE      = 1.8;
  FRENTE            = 70;       { grados a cada lado: lo que alcanza un golpe }
  SEPARACION        = 0.9;      { casillas: no se pisan }
  FRASCOS           = 3;
  CURA_FRASCO       = 45;
  MAX_BOLAS         = 8;
  VELOCIDAD_BOLA    = 6.0;
  DANO_BOLA         = 25;
  ALTO_SALTO        = 18;       { pixeles }

  { Movimientos: el numero es del juego, de 0 a 63 }
  TAJO         = 0;             { del heroe }
  ESPECIAL     = 1;
  RODAR        = 2;
  DESVIAR      = 3;
  SALTAR       = 4;
  HECHIZO      = 5;
  JEFE_TAJO    = 6;             { del Centinela }
  JEFE_MAZAZO  = 7;
  JEFE_BARRIDO = 8;

type
  TBola = record
    col, fila: Single;
    pasoCol, pasoFila: Single;  { casillas por segundo }
    activa: Boolean;
  end;

var
  arena: FwGrid;
  heroe: FwFighter = 0;
  jefe: FwFighter = 0;
  heroeCol, heroeFila: Single;
  jefeCol, jefeFila: Single;
  rodarCol, rodarFila: Single;  { hacia donde rueda }
  pausaJefe: Single;            { segundos hasta su proximo ataque }
  frascosQuedan: LongInt;
  bolas: array[0..MAX_BOLAS - 1] of TBola;
  dt, centroX, centroY: Single;

procedure PrepararMovimientos;
begin
  {                      tipo                 prepara activo recupera (segundos) }
  fw_move_set(TAJO,      FW_MOVE_ATTACK,      0.12, 0.12, 0.30);
  fw_move_set(ESPECIAL,  FW_MOVE_ATTACK,      0.45, 0.15, 0.50);
  fw_move_set(RODAR,     FW_MOVE_DODGE,       0.00, 0.35, 0.15);
  fw_move_set(DESVIAR,   FW_MOVE_PARRY,       0.05, 0.20, 0.40);
  fw_move_set(SALTAR,    FW_MOVE_JUMP,        0.05, 0.45, 0.10);
  fw_move_set(HECHIZO,   FW_MOVE_CAST,        0.30, 0.05, 0.30);
  fw_move_set_cost(TAJO, FW_RES_STAMINA, 18);
  fw_move_set_cost(ESPECIAL, FW_RES_STAMINA, 40);
  fw_move_set_cost(RODAR, FW_RES_STAMINA, 20);
  fw_move_set_cost(DESVIAR, FW_RES_STAMINA, 10);
  fw_move_set_cost(SALTAR, FW_RES_STAMINA, 15);
  fw_move_set_cost(HECHIZO, FW_RES_MANA, 30);
  fw_move_set_damage(TAJO, 12, 15);              { dano y dano al equilibrio }
  fw_move_set_damage(ESPECIAL, 30, 45);

  fw_move_set(JEFE_TAJO,    FW_MOVE_ATTACK, 0.60, 0.15, 0.60);
  fw_move_set(JEFE_MAZAZO,  FW_MOVE_ATTACK, 1.00, 0.20, 0.90);
  fw_move_set(JEFE_BARRIDO, FW_MOVE_ATTACK, 0.70, 0.25, 0.70);
  fw_move_set_damage(JEFE_TAJO, 18, 20);
  fw_move_set_damage(JEFE_MAZAZO, 35, 40);
  fw_move_set_damage(JEFE_BARRIDO, 22, 20);
  fw_move_set_unblockable(JEFE_MAZAZO, FW_TRUE);
  fw_move_set_low(JEFE_BARRIDO, FW_TRUE);
end;

{ Una sala cuadrada con cuatro columnas }
procedure PrepararArena;
begin
  arena := fw_grid_create(LADO_ARENA, LADO_ARENA, Ord('#'));
  fw_grid_set_shape(arena, FW_GRID_ISO);
  fw_grid_set_cell_size(arena, ANCHO_CASILLA, ALTO_CASILLA);
  fw_grid_fill_area(arena, 1, 1, LADO_ARENA - 2, LADO_ARENA - 2, Ord('.'));
  fw_grid_set(arena, 4, 4, Ord('#'));
  fw_grid_set(arena, 9, 4, Ord('#'));
  fw_grid_set(arena, 4, 9, Ord('#'));
  fw_grid_set(arena, 9, 9, Ord('#'));
  fw_grid_set_color(arena, '.', fw_rgb(62, 58, 66));
  fw_grid_set_color(arena, '#', fw_rgb(30, 28, 34));
end;

procedure EmpezarDuelo;
var i: LongInt;
begin
  if heroe <> 0 then
  begin
    fw_fighter_free(heroe);
    fw_fighter_free(jefe);
  end;
  heroe := fw_fighter_create(100);
  fw_fighter_set_resource(heroe, FW_RES_STAMINA, 100, 45, 0.5);   { max, por segundo, espera }
  fw_fighter_set_resource(heroe, FW_RES_MANA, 100, 6, 1);
  fw_fighter_set_resource(heroe, FW_RES_POISE, 30, 20, 1);
  fw_fighter_set_stagger(heroe, 0.8, 1.5);
  fw_fighter_set_guard(heroe, 140, 0.15);       { arco de la guardia y cuanto dano pasa }

  jefe := fw_fighter_create(300);
  fw_fighter_set_resource(jefe, FW_RES_POISE, 100, 15, 2);
  fw_fighter_set_stagger(jefe, 2.0, 3.0);       { aturdido 2 s, golpes por 3 }
  fw_fighter_set_weak_spot(jefe, 180, 100, 2);  { la espalda: dano doble }

  heroeCol := 3;
  heroeFila := 10;
  jefeCol := 9.5;
  jefeFila := 3.5;
  fw_fighter_set_facing(jefe, fw_angle_to(jefeCol, jefeFila, heroeCol, heroeFila));
  pausaJefe := 1.5;
  frascosQuedan := FRASCOS;
  for i := 0 to MAX_BOLAS - 1 do
    bolas[i].activa := False;
end;

{ Los numeros y avisos salen arriba de quien recibe }
procedure Mostrar(col, fila: Single; const texto: String; color: FwColor; escala: Single);
var x, y: Single;
begin
  x := fw_iso_to_world_x(col, fila, 0);
  y := fw_iso_to_world_y(col, fila, 34);
  fw_popup_add_ex(x, y, texto, color, escala);
end;

{ Que paso con un golpe, en pantalla }
procedure Avisar(resultado: LongInt; quien: FwFighter; col, fila: Single);
var dano: LongInt;
    color: FwColor;
    texto: String;
begin
  dano := Round(fw_fighter_last_damage(quien));
  if quien = heroe then color := FW_RED else color := FW_WHITE;
  case resultado of
    FW_HIT_DODGED:
      Mostrar(col, fila, 'esquivado', fw_rgb(170, 170, 190), 1);
    FW_HIT_PARRIED:
      begin
        Mostrar(col, fila, 'desviado!', FW_YELLOW, 1.5);
        fw_camera_shake(3, 0.15);
      end;
    FW_HIT_BLOCKED:
      Mostrar(col, fila, 'bloqueado ' + IntToStr(dano), fw_rgb(140, 190, 255), 1);
    FW_HIT_TAKEN, FW_HIT_STAGGERED, FW_HIT_KILLED:
      begin
        texto := IntToStr(dano);
        if fw_fighter_last_multiplier(quien) > 1 then
        begin
          texto := IntToStr(dano) + ' critico!';
          color := fw_rgb(255, 150, 40);
        end;
        if resultado = FW_HIT_TAKEN then
          Mostrar(col, fila, texto, color, 1)
        else
          Mostrar(col, fila, texto, color, 1.5);
        if resultado = FW_HIT_STAGGERED then
          Mostrar(col, fila - 0.6, 'aturdido', fw_rgb(200, 200, 255), 1);
        if resultado = FW_HIT_TAKEN then
          fw_camera_shake(2, 0.2)
        else
          fw_camera_shake(5, 0.2);
      end;
  end;
end;

{ Mueve si la casilla de destino es piso: primero en columnas, despues en filas }
procedure Mover(var col, fila: Single; pasoCol, pasoFila: Single);
begin
  if fw_grid_is(arena, Floor(col + pasoCol), Floor(fila), '.') then
    col := col + pasoCol;
  if fw_grid_is(arena, Floor(col), Floor(fila + pasoFila), '.') then
    fila := fila + pasoFila;
end;

{ Las flechas mueven en la pantalla: hay que pasarlas a columnas y filas }
procedure MoverHeroe(dt: Single);
var derecha, abajo, pasoCol, pasoFila, largo, paso, velocidad: Single;
begin
  derecha := fw_axis_x();
  abajo := fw_axis_y();
  pasoCol := derecha + abajo;
  pasoFila := abajo - derecha;
  largo := Sqrt(pasoCol * pasoCol + pasoFila * pasoFila);
  if largo > 0 then
  begin
    pasoCol := pasoCol / largo;
    pasoFila := pasoFila / largo;
  end;
  if fw_fighter_move(heroe) = RODAR then
  begin
    paso := VELOCIDAD_RODANDO * dt;
    Mover(heroeCol, heroeFila, rodarCol * paso, rodarFila * paso);
    Exit;
  end;
  velocidad := VELOCIDAD_HEROE;
  if fw_fighter_is_blocking(heroe) then
    velocidad := VELOCIDAD_HEROE / 2            { con la guardia, despacio }
  else if not fw_fighter_is_free(heroe) then
    Exit;
  Mover(heroeCol, heroeFila, pasoCol * velocidad * dt, pasoFila * velocidad * dt);

  { para rodar: hacia donde camina o, quieto, hacia donde mira }
  if largo > 0 then
  begin
    rodarCol := pasoCol;
    rodarFila := pasoFila;
  end
  else
  begin
    rodarCol := fw_dir_x(fw_fighter_facing(heroe));
    rodarFila := fw_dir_y(fw_fighter_facing(heroe));
  end;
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

procedure TomarFrasco;
begin
  if (frascosQuedan = 0) or not fw_fighter_is_free(heroe) then
    Exit;
  Dec(frascosQuedan);
  fw_fighter_heal(heroe, CURA_FRASCO);
  Mostrar(heroeCol, heroeFila, '+45', fw_rgb(90, 230, 110), 1);
end;

procedure AccionesDelHeroe;
begin
  if fw_was_mouse_pressed(FW_MOUSE_LEFT) then fw_fighter_start(heroe, TAJO);
  if fw_was_key_pressed(FW_KEY_R) then fw_fighter_start(heroe, ESPECIAL);
  if fw_was_key_pressed(FW_KEY_Q) then fw_fighter_start(heroe, DESVIAR);
  if fw_was_key_pressed(FW_KEY_SPACE) then fw_fighter_start(heroe, RODAR);
  if fw_was_key_pressed(FW_KEY_F) then fw_fighter_start(heroe, SALTAR);
  if fw_was_key_pressed(FW_KEY_E) then fw_fighter_start(heroe, HECHIZO);
  if fw_was_key_pressed(FW_KEY_1) then TomarFrasco;
  fw_fighter_set_blocking(heroe, fw_is_mouse_down(FW_MOUSE_RIGHT));
end;

{ El otro esta cerca y adelante (dentro del arco del golpe) }
function Alcanza(col, fila: Single; atacante: FwFighter;
                 otroCol, otroFila, alcance: Single): Boolean;
var haciaEl, desvio: Single;
begin
  if fw_distance(col, fila, otroCol, otroFila) > alcance then
    Exit(False);
  haciaEl := fw_angle_to(col, fila, otroCol, otroFila);
  desvio := fw_angle_difference(fw_fighter_facing(atacante), haciaEl);
  Result := Abs(desvio) <= FRENTE;
end;

procedure LanzarBola;
var i: LongInt;
    mira: Single;
begin
  for i := 0 to MAX_BOLAS - 1 do
  begin
    if bolas[i].activa then
      Continue;
    mira := fw_fighter_facing(heroe);
    bolas[i].col := heroeCol + fw_dir_x(mira) * 0.5;
    bolas[i].fila := heroeFila + fw_dir_y(mira) * 0.5;
    bolas[i].pasoCol := fw_dir_x(mira) * VELOCIDAD_BOLA;
    bolas[i].pasoFila := fw_dir_y(mira) * VELOCIDAD_BOLA;
    bolas[i].activa := True;
    Exit;
  end;
end;

procedure GolpesDelHeroe;
var resultado: LongInt;
begin
  if fw_fighter_entered(heroe, FW_PHASE_ACTIVE) and (fw_fighter_move(heroe) = HECHIZO) then
    LanzarBola;
  if not Alcanza(heroeCol, heroeFila, heroe, jefeCol, jefeFila, ALCANCE_HEROE) then
    Exit;
  resultado := fw_fighter_hit(heroe, jefe);     { nada si no esta pegando o ya le pego }
  Avisar(resultado, jefe, jefeCol, jefeFila);
end;

procedure MoverBolas(dt: Single);
var i, resultado: LongInt;
begin
  for i := 0 to MAX_BOLAS - 1 do
    with bolas[i] do
    begin
      if not activa then
        Continue;
      col := col + pasoCol * dt;
      fila := fila + pasoFila * dt;
      if not fw_grid_is(arena, Floor(col), Floor(fila), '.') then
      begin
        activa := False;                        { choco con una pared }
        Continue;
      end;
      if fw_distance(col, fila, jefeCol, jefeFila) < 0.6 then
      begin
        resultado := fw_fighter_damage(jefe, col, fila, DANO_BOLA, 30, FW_FALSE);
        Avisar(resultado, jefe, jefeCol, jefeFila);
        activa := False;
      end;
    end;
end;

{ Gira de a poco hacia el heroe, se acerca y ataca cada tanto }
procedure PensarJefe(dt: Single);
var haciaHeroe, mira, distancia, paso: Single;
    fase, ataque: LongInt;
begin
  if fw_fighter_is_dead(jefe) or fw_fighter_is_dead(heroe) then
    Exit;
  haciaHeroe := fw_angle_to(jefeCol, jefeFila, heroeCol, heroeFila);
  fase := fw_fighter_phase(jefe);
  if (fase = FW_PHASE_NONE) or (fase = FW_PHASE_WINDUP) then
  begin
    mira := fw_rotate_towards(fw_fighter_facing(jefe), haciaHeroe, GIRO_JEFE * dt);
    fw_fighter_set_facing(jefe, mira);
  end;
  pausaJefe := pausaJefe - dt;
  if not fw_fighter_is_free(jefe) then
    Exit;
  distancia := fw_distance(jefeCol, jefeFila, heroeCol, heroeFila);
  if distancia > ALCANCE_JEFE - 0.3 then
  begin
    paso := VELOCIDAD_JEFE * dt;
    Mover(jefeCol, jefeFila, fw_dir_x(haciaHeroe) * paso, fw_dir_y(haciaHeroe) * paso);
    Exit;
  end;
  if pausaJefe > 0 then
    Exit;
  ataque := fw_random_pick('50,25,25');         { tajo, mazazo, barrido }
  fw_fighter_start(jefe, JEFE_TAJO + ataque);
  pausaJefe := fw_random_float(0.3, 1.2);
end;

procedure GolpesDelJefe;
var resultado: LongInt;
begin
  if not Alcanza(jefeCol, jefeFila, jefe, heroeCol, heroeFila, ALCANCE_JEFE) then
    Exit;
  resultado := fw_fighter_hit(jefe, heroe);
  Avisar(resultado, heroe, heroeCol, heroeFila);
  if resultado = FW_HIT_PARRIED then
    Avisar(resultado, jefe, jefeCol, jefeFila);
end;

{ No se pisan: el heroe se corre }
procedure Separar;
var distancia, falta, haciaAfuera: Single;
begin
  distancia := fw_distance(heroeCol, heroeFila, jefeCol, jefeFila);
  if (distancia >= SEPARACION) or (distancia = 0) then
    Exit;
  falta := SEPARACION - distancia;
  haciaAfuera := fw_angle_to(jefeCol, jefeFila, heroeCol, heroeFila);
  Mover(heroeCol, heroeFila, fw_dir_x(haciaAfuera) * falta, fw_dir_y(haciaAfuera) * falta);
end;

{ El color del Centinela avisa que ataque prepara }
function ColorDelJefe: FwColor;
var normal, aviso: FwColor;
    fase: LongInt;
begin
  normal := fw_rgb(120, 40, 40);
  fase := fw_fighter_phase(jefe);
  if fw_fighter_is_dead(jefe) then
    Exit(fw_rgb(50, 45, 45));
  if fase = FW_PHASE_STAGGER then
    Exit(fw_rgb(130, 130, 170));
  if fase <> FW_PHASE_WINDUP then
    Exit(normal);
  aviso := FW_YELLOW;
  if fw_fighter_move(jefe) = JEFE_MAZAZO then
    aviso := FW_RED;
  if fw_fighter_move(jefe) = JEFE_BARRIDO then
    aviso := fw_rgb(70, 140, 255);
  Result := fw_color_lerp(normal, aviso, fw_fighter_phase_progress(jefe));
end;

{ El arma (o el escudo) delante del luchador }
procedure DibujarArma(col, fila: Single; luchador: FwFighter; z: Single; color: FwColor);
var mira, distancia, armaCol, armaFila: Single;
begin
  mira := fw_fighter_facing(luchador);
  distancia := 0.35;
  if fw_fighter_phase(luchador) = FW_PHASE_ACTIVE then
    distancia := 0.7;                           { estocada }
  armaCol := col + fw_dir_x(mira) * distancia - 0.5;
  armaFila := fila + fw_dir_y(mira) * distancia - 0.5;
  fw_iso_draw_box(armaCol, armaFila, z + 8, 0.18, 6, color);
end;

procedure DibujarDuelo;
var col, fila, i: LongInt;
    z: Single;
    colorHeroe, colorArma: FwColor;
begin
  fw_clear(FW_BLACK);
  fw_grid_draw(arena);
  for fila := 0 to LADO_ARENA - 1 do
    for col := 0 to LADO_ARENA - 1 do
      if fw_grid_is(arena, col, fila, '#') then
        fw_iso_draw_box(col, fila, 0, 1, 14, fw_rgb(84, 76, 90));

  { el heroe salta con una curva: arriba a la mitad del salto }
  z := 0;
  if (fw_fighter_move(heroe) = SALTAR) and (fw_fighter_phase(heroe) = FW_PHASE_ACTIVE) then
    z := Sin(fw_fighter_phase_progress(heroe) * Pi) * ALTO_SALTO;
  colorHeroe := fw_rgb(70, 120, 230);
  if fw_fighter_move(heroe) = RODAR then
    colorHeroe := fw_rgb(140, 170, 240);
  if fw_fighter_phase(heroe) = FW_PHASE_STAGGER then
    colorHeroe := fw_rgb(130, 130, 170);
  if fw_fighter_is_dead(heroe) then
    colorHeroe := fw_rgb(40, 50, 80);
  { las cajas se dibujan desde el centro de la casilla: se corre media }
  fw_iso_draw_box(heroeCol - 0.5, heroeFila - 0.5, z, 0.4, 22, colorHeroe);
  colorArma := fw_rgb(210, 210, 220);
  if fw_fighter_is_blocking(heroe) or (fw_fighter_move(heroe) = DESVIAR) then
    colorArma := fw_rgb(120, 200, 255);         { el escudo levantado }
  DibujarArma(heroeCol, heroeFila, heroe, z, colorArma);

  fw_iso_draw_box(jefeCol - 0.5, jefeFila - 0.5, 0, 0.7, 36, ColorDelJefe);
  DibujarArma(jefeCol, jefeFila, jefe, 12, fw_rgb(90, 80, 70));

  for i := 0 to MAX_BOLAS - 1 do
  begin
    if not bolas[i].activa then
      Continue;
    fw_iso_draw_box(bolas[i].col - 0.5, bolas[i].fila - 0.5, 10, 0.2, 6, fw_rgb(255, 140, 40));
  end;
  fw_popup_draw();                              { tambien vacia la cola de cajas }
end;

{ Un circulo lleno hasta la altura del valor: se recorta con fw_clip_set }
procedure DibujarOrbe(centroX: LongInt; valor, maximo: Single; color: FwColor);
const
  RADIO    = 24;
  CENTRO_Y = ALTO_PANTALLA - 30;
var altoLleno: LongInt;
begin
  altoLleno := Trunc(2 * RADIO * valor / maximo);
  fw_fill_circle(centroX, CENTRO_Y, RADIO, fw_color_lerp(color, FW_BLACK, 0.8));
  fw_clip_set(centroX - RADIO, CENTRO_Y + RADIO - altoLleno, 2 * RADIO, altoLleno);
  fw_fill_circle(centroX, CENTRO_Y, RADIO, color);
  fw_clip_reset();
  fw_draw_circle(centroX, CENTRO_Y, RADIO, fw_rgb(150, 130, 100));
end;

procedure DibujarBarra(x, y, ancho, valor, maximo: Single; color: FwColor);
begin
  fw_fill_rect(x, y, ancho, 5, fw_rgb(30, 30, 30));
  fw_fill_rect(x, y, ancho * valor / maximo, 5, color);
end;

procedure DibujarInterfaz;
var mana, manaMaximo, aguante, aguanteMaximo, ancho: Single;
    final: String;
begin
  fw_camera_reset();
  DibujarOrbe(32, fw_fighter_health(heroe), fw_fighter_max_health(heroe), fw_rgb(200, 30, 40));
  mana := fw_fighter_resource(heroe, FW_RES_MANA);
  manaMaximo := fw_fighter_resource_max(heroe, FW_RES_MANA);
  DibujarOrbe(ANCHO_PANTALLA - 32, mana, manaMaximo, fw_rgb(40, 70, 210));

  aguante := fw_fighter_resource(heroe, FW_RES_STAMINA);
  aguanteMaximo := fw_fighter_resource_max(heroe, FW_RES_STAMINA);
  DibujarBarra(ANCHO_PANTALLA / 2 - 80, ALTO_PANTALLA - 18, 160, aguante, aguanteMaximo,
               fw_rgb(80, 200, 90));
  fw_draw_debug_text('Frascos ' + IntToStr(frascosQuedan) + ' (1)', ANCHO_PANTALLA / 2 - 56,
                     ALTO_PANTALLA - 32, FW_WHITE);

  fw_draw_debug_text('Centinela de ceniza', ANCHO_PANTALLA / 2 - 76, 8, fw_rgb(230, 210, 160));
  DibujarBarra(ANCHO_PANTALLA / 2 - 100, 20, 200, fw_fighter_health(jefe),
               fw_fighter_max_health(jefe), fw_rgb(190, 40, 40));
  fw_draw_debug_text('amarillo: Q o guardia   rojo: rodar   azul: saltar', 44, 32,
                     fw_rgb(150, 150, 160));

  final := '';
  if fw_fighter_is_dead(jefe) then
    final := 'VICTORIA  -  Enter: otra vez';
  if fw_fighter_is_dead(heroe) then
    final := 'MORISTE  -  Enter: otra vez';
  if final <> '' then
  begin
    ancho := fw_text_width(FW_NONE, final);
    fw_draw_debug_text(final, (ANCHO_PANTALLA - ancho) / 2, ALTO_PANTALLA / 2 - 4, FW_WHITE);
  end;
end;

begin
  if not fw_init('34 - Duelo en la cripta', ANCHO_PANTALLA * 2, ALTO_PANTALLA * 2, 0) then
    Halt(1);
  fw_set_logical_size(ANCHO_PANTALLA, ALTO_PANTALLA, FW_SCALE_LETTERBOX);
  fw_iso_setup(ANCHO_CASILLA, ALTO_CASILLA);      { el mismo rombo que la grilla }
  fw_random_randomize();
  PrepararMovimientos;
  PrepararArena;
  EmpezarDuelo;

  while fw_frame() do
  begin
    dt := fw_delta();

    { camara: la arena entera, centrada (antes de leer el mouse) }
    centroX := fw_iso_to_world_x(LADO_ARENA / 2, LADO_ARENA / 2, 0);
    centroY := fw_iso_to_world_y(LADO_ARENA / 2, LADO_ARENA / 2, 0);
    fw_camera_set(centroX, centroY + 10, 1, 0);

    { entrada }
    if fw_was_key_pressed(FW_KEY_ENTER) then EmpezarDuelo;
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
    if not fw_fighter_is_dead(heroe) then
    begin
      ApuntarHeroe;
      AccionesDelHeroe;
    end;

    { logica }
    if not fw_fighter_is_dead(heroe) then
      MoverHeroe(dt);
    PensarJefe(dt);
    Separar;
    fw_fighter_set_position(heroe, heroeCol, heroeFila);
    fw_fighter_set_position(jefe, jefeCol, jefeFila);
    GolpesDelHeroe;
    GolpesDelJefe;
    MoverBolas(dt);

    { dibujo }
    DibujarDuelo;

    { interfaz }
    DibujarInterfaz;
  end;

  fw_shutdown();
end.
