{ Ejemplo 71 - Fisica con rotacion y uniones
  
  Cuerpos rigidos que giran: una piramide de cajas, un auto con ruedas a
  motor, un puente de tablas unidas por pines (se rompe si le pegan fuerte),
  una bola de demolicion colgada de una cadena y un canion. Los golpes
  fuertes sacan chispas. Todo lo mueve el motor; el juego solo dibuja.
  
    Izquierda / Derecha   manejar el auto
    Espacio               disparar el canion
    Mouse (arrastrar)     agarrar cualquier cuerpo
    B                     ver las lineas de la fisica
    R                     armar todo de nuevo
    Esc                   salir
  
  Novedades: fw_rigid_set_gravity, fw_rigid_box, fw_rigid_circle,
  fw_rigid_polygon, fw_rigid_draw, fw_rigid_draw_world, fw_rigid_clear,
  fw_rigid_set_bounce, fw_rigid_set_velocity, fw_rigid_at, fw_rigid_count,
  fw_rigid_hit_count, fw_rigid_hit_speed, fw_rigid_hit_x, fw_rigid_hit_y,
  fw_joint_pin, fw_joint_distance, fw_joint_mouse, fw_joint_set_target,
  fw_joint_set_motor, fw_joint_set_break_force, fw_joint_broken,
  fw_joint_draw, fw_joint_free. }
program Fisica;

uses SysUtils, fw;

const
  ANCHO          = 480;
  ALTO           = 270;
  MAX_CUERPOS    = 128;
  MAX_UNIONES    = 32;
  MAX_CHISPAS    = 16;
  TABLAS         = 8;
  ESLABONES      = 5;
  VELOCIDAD_AUTO = 720;
  TORQUE_AUTO    = 3000;
  ALTURA_CADENA  = 36;

type
  TCuerpo = record
    rigido: FwRigid;
    relleno: FwColor;
  end;

  TChispa = record
    x: Single;
    y: Single;
    vida: LongInt;
  end;

var
  cuerpos: array[0..MAX_CUERPOS - 1] of TCuerpo;
  cantidadCuerpos: LongInt = 0;
  uniones: array[0..MAX_UNIONES - 1] of FwJoint;
  cantidadUniones: LongInt = 0;
  motorTrasero: FwJoint;
  motorDelantero: FwJoint;
  mano: FwJoint = 0;
  chispas: array[0..MAX_CHISPAS - 1] of TChispa;
  golpes: LongInt = 0;
  disparos: LongInt = 0;
  verLineas: Boolean = False;

function Agregar(rigido: FwRigid; relleno: FwColor): FwRigid;
begin
  if cantidadCuerpos < MAX_CUERPOS then
  begin
    cuerpos[cantidadCuerpos].rigido := rigido;
    cuerpos[cantidadCuerpos].relleno := relleno;
    Inc(cantidadCuerpos);
  end;
  Result := rigido;
end;

function Unir(unionNueva: FwJoint): FwJoint;
begin
  if cantidadUniones < MAX_UNIONES then
  begin
    uniones[cantidadUniones] := unionNueva;
    Inc(cantidadUniones);
  end;
  Result := unionNueva;
end;

procedure ArmarEscenario;
var
  piedra: FwColor;
begin
  piedra := fw_rgb(70, 64, 60);
  Agregar(fw_rigid_box(ANCHO / 2, ALTO - 10, ANCHO, 20, 0), piedra);
  Agregar(fw_rigid_box(5, ALTO / 2, 10, ALTO, 0), piedra);
  Agregar(fw_rigid_box(ANCHO - 5, ALTO / 2, 10, ALTO, 0), piedra);
  Agregar(fw_rigid_polygon(130, 250, '-30,0 30,0 30,-14', 0), piedra);   { rampa }
end;

procedure ArmarPiramide;
var
  madera: FwColor;
  fila, i: LongInt;
  x, y: Single;
begin
  madera := fw_rgb(150, 100, 56);
  for fila := 0 to 4 do
    for i := 0 to 4 - fila do
    begin
      x := 380 + (i - (4 - fila) * 0.5) * 17;
      y := 242 - fila * 16.5;
      Agregar(fw_rigid_box(x, y, 16, 16, 1), madera);
    end;
end;

procedure ArmarAuto;
var
  chasis, trasera, delantera: FwRigid;
begin
  chasis := Agregar(fw_rigid_box(50, 226, 44, 10, 1), fw_rgb(170, 50, 40));
  trasera := Agregar(fw_rigid_circle(36, 238, 8, 1), fw_rgb(40, 40, 44));
  delantera := Agregar(fw_rigid_circle(64, 238, 8, 1), fw_rgb(40, 40, 44));
  fw_rigid_set_friction(trasera, 1.2);
  fw_rigid_set_friction(delantera, 1.2);
  motorTrasero := Unir(fw_joint_pin(chasis, trasera, 36, 238));
  motorDelantero := Unir(fw_joint_pin(chasis, delantera, 64, 238));
end;

procedure ArmarPuente;
var
  piedra, tabla: FwColor;
  anchoTabla, x: Single;
  anterior, actual: FwRigid;
  pin, ultimo: FwJoint;
  i: LongInt;
begin
  piedra := fw_rgb(90, 84, 78);
  tabla := fw_rgb(120, 84, 50);
  Agregar(fw_rigid_box(185, 215, 10, 70, 0), piedra);
  Agregar(fw_rigid_box(305, 215, 10, 70, 0), piedra);
  anchoTabla := 100.0 / TABLAS;
  anterior := 0;
  for i := 0 to TABLAS - 1 do
  begin
    x := 195 + (i + 0.5) * anchoTabla;
    actual := Agregar(fw_rigid_box(x, 182, anchoTabla - 1, 4, 1), tabla);
    pin := Unir(fw_joint_pin(anterior, actual, 195 + i * anchoTabla, 182));
    fw_joint_set_break_force(pin, 2500);
    anterior := actual;
  end;
  ultimo := Unir(fw_joint_pin(anterior, 0, 295, 182));
  fw_joint_set_break_force(ultimo, 2500);
  Agregar(fw_rigid_circle(250, 160, 7, 1), fw_rgb(90, 140, 170));
end;

procedure ArmarBolaDeDemolicion;
var
  anterior, eslabon, bola: FwRigid;
  x, siguienteX, y: Single;
  i: LongInt;
begin
  anterior := 0;
  x := 240;
  for i := 0 to ESLABONES - 1 do
  begin
    siguienteX := 240 - (i + 1) * 15.0;
    eslabon := Agregar(fw_rigid_circle(siguienteX, ALTURA_CADENA, 2, 0.5), fw_rgb(120, 120, 130));
    y := ALTURA_CADENA;
    Unir(fw_joint_distance(anterior, x, y, eslabon, siguienteX, y));
    anterior := eslabon;
    x := siguienteX;
  end;
  bola := Agregar(fw_rigid_circle(x - 12, ALTURA_CADENA, 10, 6), fw_rgb(50, 50, 56));
  Unir(fw_joint_distance(anterior, x, ALTURA_CADENA, bola, x - 12, ALTURA_CADENA));
end;

procedure ArmarTodo;
begin
  fw_rigid_clear();
  cantidadCuerpos := 0;
  cantidadUniones := 0;
  mano := 0;
  disparos := 0;
  fw_rigid_set_gravity(0, 600);
  ArmarEscenario;
  ArmarPiramide;
  ArmarAuto;
  ArmarPuente;
  ArmarBolaDeDemolicion;
end;

procedure Disparar;
var
  bala: FwRigid;
begin
  bala := Agregar(fw_rigid_circle(30, 120, 5, 8), fw_rgb(30, 30, 30));
  fw_rigid_set_bounce(bala, 0.3);
  fw_rigid_set_velocity(bala, 420, -120 + disparos * 40);
  disparos := (disparos + 1) mod 4;
end;

procedure ManejarAuto;
var
  eje, torque: Single;
begin
  eje := 0;
  if fw_is_key_down(FW_KEY_RIGHT) then
    eje := eje + 1;
  if fw_is_key_down(FW_KEY_LEFT) then
    eje := eje - 1;
  if eje <> 0 then
    torque := TORQUE_AUTO
  else
    torque := 50;                                   { sin teclas: frena un poco }
  fw_joint_set_motor(motorTrasero, eje * VELOCIDAD_AUTO, torque);
  fw_joint_set_motor(motorDelantero, eje * VELOCIDAD_AUTO, torque);
end;

procedure ManejarMouse;
var
  x, y: Single;
  tocado: FwRigid;
begin
  x := fw_mouse_x();
  y := fw_mouse_y();
  if fw_was_mouse_pressed(FW_MOUSE_LEFT) then
  begin
    tocado := fw_rigid_at(x, y);
    if (tocado <> 0) and (fw_rigid_mass(tocado) > 0) then
      mano := fw_joint_mouse(tocado, x, y, 0);
  end;
  if (mano <> 0) and fw_joint_is_valid(mano) then
    fw_joint_set_target(mano, x, y);
  if fw_was_mouse_released(FW_MOUSE_LEFT) and (mano <> 0) then
  begin
    fw_joint_free(mano);
    mano := 0;
  end;
end;

procedure JuntarChispas;
var
  i, cual: LongInt;
begin
  for i := 0 to fw_rigid_hit_count() - 1 do
  begin
    if fw_rigid_hit_speed(i) < 150 then
      Continue;
    Inc(golpes);
    cual := golpes mod MAX_CHISPAS;
    chispas[cual].x := fw_rigid_hit_x(i);
    chispas[cual].y := fw_rigid_hit_y(i);
    chispas[cual].vida := 12;
  end;
end;

procedure Dibujar;
var
  borde: FwColor;
  i: LongInt;
  esCadena: Boolean;
begin
  fw_clear(fw_rgb(28, 26, 32));
  borde := fw_rgba(0, 0, 0, 160);
  for i := 0 to cantidadCuerpos - 1 do
    fw_rigid_draw(cuerpos[i].rigido, cuerpos[i].relleno, borde);
  for i := 0 to cantidadUniones - 1 do
  begin
    esCadena := fw_joint_type(uniones[i]) = FW_JOINT_TYPE_DISTANCE;
    if esCadena then
      fw_joint_draw(uniones[i], fw_rgb(150, 150, 160));
  end;
  if mano <> 0 then
    fw_joint_draw(mano, fw_rgb(250, 220, 120));
  for i := 0 to MAX_CHISPAS - 1 do
  begin
    if chispas[i].vida <= 0 then
      Continue;
    fw_fill_circle(chispas[i].x, chispas[i].y, chispas[i].vida * 0.5, fw_rgb(255, 210, 120));
    Dec(chispas[i].vida);
  end;
  if verLineas then
    fw_rigid_draw_world(fw_rgb(120, 255, 140));
end;

procedure DibujarAyuda;
var
  rotas, i, total: LongInt;
  gris: FwColor;
  linea: String;
begin
  rotas := 0;
  for i := 0 to cantidadUniones - 1 do
    if fw_joint_broken(uniones[i]) then
      Inc(rotas);
  total := fw_rigid_count();
  linea := Format('cuerpos %d  golpes fuertes %d  uniones rotas %d', [total, golpes, rotas]);
  fw_draw_debug_text(linea, 14, 8, fw_rgb(220, 210, 190));
  gris := fw_rgb(170, 160, 150);
  fw_draw_debug_text('Flechas auto  Espacio canion  Mouse agarrar', 14, ALTO - 18, gris);
  fw_draw_debug_text('B lineas  R de nuevo  Esc salir', 14, ALTO - 9, gris);
end;

begin
  if not fw_init('71 - Fisica con rotacion y uniones', ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(ANCHO, ALTO, FW_SCALE_LETTERBOX);
  ArmarTodo;

  while fw_frame() do
  begin
    if fw_was_key_pressed(FW_KEY_ESCAPE) then
      fw_quit();
    if fw_was_key_pressed(FW_KEY_R) then
      ArmarTodo;
    if fw_was_key_pressed(FW_KEY_SPACE) then
      Disparar;
    if fw_was_key_pressed(FW_KEY_B) then
      verLineas := not verLineas;
    ManejarAuto;
    ManejarMouse;
    JuntarChispas;
    Dibujar;
    DibujarAyuda;
  end;

  fw_shutdown();
end.
