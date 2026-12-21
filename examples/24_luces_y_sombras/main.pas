{ Ejemplo 24 - Luces y sombras (mazmorra estilo rol de accion)

  Una cueva generada (fw_grid_cave) a oscuras: solo se ve lo iluminado.
  Tu antorcha titila (ruido) y la linterna apunta al mouse (luz en cono).
  Las paredes se iluminan de frente y tiran sombra detras. Hay braseros de
  colores por el mapa y fantasmas que te persiguen SOLO si estas iluminado
  (fw_light_level): apaga la linterna para esconderte.

    WASD   moverse
    Mouse  apuntar la linterna
    F      linterna si/no
    L      luces si/no
    Q      sombras si/no
    F1     depuracion

  Novedades: fw_light_set_ambient, fw_light_add, fw_light_add_cone,
  fw_light_add_occluder_grid, fw_light_draw, fw_light_level, fw_noise. }
program LucesYSombras;

uses SysUtils, Math, fw;

const
  CASILLA       = 16;     { pixeles }
  COLUMNAS      = 60;
  FILAS         = 40;
  NUM_BRASEROS  = 10;
  NUM_FANTASMAS = 6;
  VEL_JUGADOR   = 70;     { pixeles por segundo }
  VEL_PERSIGUE  = 38;     { fantasma que te vio }
  VEL_PASEO     = 15;     { fantasma que da vueltas }
  LUZ_DELATA    = 0.35;   { con mas luz que esta, te ven }
  VISTA         = 220;    { hasta donde ven los fantasmas, en pixeles }

type
  TBrasero = record
    x, y: Single;
    color: FwColor;
  end;

  TFantasma = record
    x, y: Single;
  end;

var
  mapa: FwGrid;
  noche: FwColor;                     { la luz de ambiente }
  jugadorX, jugadorY: Single;
  braseros: array[0..NUM_BRASEROS - 1] of TBrasero;
  fantasmas: array[0..NUM_FANTASMAS - 1] of TFantasma;
  linterna: Boolean = True;
  luces: Boolean = True;              { False: todo iluminado, como de dia }
  sombras: Boolean = True;
  dt, t, luz: Single;

function Libre(x, y: Single): Boolean;
begin
  Result := fw_grid_is(mapa, Floor(x / CASILLA), Floor(y / CASILLA), '.');
end;

{ Un lugar al azar sin pared: el centro de una casilla libre. }
procedure LugarLibre(out x, y: Single);
begin
  repeat
    x := fw_random_float(0, COLUMNAS * CASILLA);
    y := fw_random_float(0, FILAS * CASILLA);
  until Libre(x, y);
  x := (Floor(x / CASILLA) + 0.5) * CASILLA;
  y := (Floor(y / CASILLA) + 0.5) * CASILLA;
end;

procedure CrearCueva;
begin
  mapa := fw_grid_create(COLUMNAS, FILAS, Ord('#'));
  fw_grid_set_cell_size(mapa, CASILLA, CASILLA);
  fw_grid_cave(mapa, 11, 0.44, '#', '.', 5);   { 44% de pared al empezar, 5 pasadas }
  fw_grid_set_color(mapa, '#', fw_rgb(95, 85, 80));
  fw_grid_set_color(mapa, '.', fw_rgb(150, 135, 110));
end;

{ El jugador, los braseros (de un color al azar) y los fantasmas. }
procedure RepartirTodo;
var
  i: LongInt;
begin
  fw_random_seed(5);                           { siempre el mismo reparto }
  LugarLibre(jugadorX, jugadorY);
  for i := 0 to NUM_BRASEROS - 1 do
  begin
    LugarLibre(braseros[i].x, braseros[i].y);
    braseros[i].color := fw_hsv(fw_random_float(0, 360), 0.6, 1, 1);
  end;
  for i := 0 to NUM_FANTASMAS - 1 do
    LugarLibre(fantasmas[i].x, fantasmas[i].y);
end;

procedure CambiarLuces;
begin
  luces := not luces;
  if luces then
    fw_light_set_ambient(noche)
  else
    fw_light_set_ambient(FW_WHITE);
end;

procedure CambiarSombras;
begin
  sombras := not sombras;
  fw_light_set_shadows(sombras);
end;

{ Sin atravesar paredes: cada eje por separado, para deslizarse por ellas. }
procedure MoverJugador(dt: Single);
var
  pasoX, pasoY: Single;
begin
  pasoX := fw_axis_x() * VEL_JUGADOR * dt;
  pasoY := fw_axis_y() * VEL_JUGADOR * dt;
  if Libre(jugadorX + pasoX, jugadorY) then
    jugadorX := jugadorX + pasoX;
  if Libre(jugadorX, jugadorY + pasoY) then
    jugadorY := jugadorY + pasoY;
end;

{ Las luces se ponen de nuevo en cada frame, con lo que las tapa. }
procedure PonerLuces(t: Single);
var
  mouseX, mouseY, apunta, titila, radio: Single;
  i: LongInt;
begin
  mouseX := fw_screen_to_world_x(fw_mouse_x(), fw_mouse_y());
  mouseY := fw_screen_to_world_y(fw_mouse_x(), fw_mouse_y());
  apunta := fw_angle_to(jugadorX, jugadorY, mouseX, mouseY);

  fw_light_add_occluder_grid(mapa, '#');
  titila := 0.85 + 0.3 * fw_noise(t * 4, 0);
  fw_light_add(jugadorX, jugadorY, 90 * titila, fw_rgba(255, 190, 120, 230));
  if linterna then
    fw_light_add_cone(jugadorX, jugadorY, 230, fw_rgba(255, 255, 230, 255), apunta, 22);
  for i := 0 to NUM_BRASEROS - 1 do
  begin
    radio := 70 + 6 * fw_noise(t * 3, i);
    fw_light_add(braseros[i].x, braseros[i].y, radio, braseros[i].color);
  end;
end;

{ Te ve si estas iluminado y cerca. }
function TeVe(const fantasma: TFantasma; luz: Single): Boolean;
var
  distancia: Single;
begin
  distancia := fw_distance(fantasma.x, fantasma.y, jugadorX, jugadorY);
  Result := (luz > LUZ_DELATA) and (distancia < VISTA);
end;

procedure MoverFantasmas(luz, t, dt: Single);
var
  i: LongInt;
  angulo, velocidad, nuevaX, nuevaY: Single;
begin
  for i := 0 to NUM_FANTASMAS - 1 do
  begin
    if TeVe(fantasmas[i], luz) then
    begin
      angulo := fw_angle_to(fantasmas[i].x, fantasmas[i].y, jugadorX, jugadorY);
      velocidad := VEL_PERSIGUE * dt;
    end
    else
    begin
      angulo := fw_noise(t * 0.3, i * 10) * 720;   { vueltas suaves al azar }
      velocidad := VEL_PASEO * dt;
    end;
    nuevaX := fantasmas[i].x + fw_dir_x(angulo) * velocidad;
    nuevaY := fantasmas[i].y + fw_dir_y(angulo) * velocidad;
    if Libre(nuevaX, nuevaY) then
    begin
      fantasmas[i].x := nuevaX;
      fantasmas[i].y := nuevaY;
    end;
  end;
end;

procedure DibujarBraseros(t: Single);
var
  i: LongInt;
  x, y, llama: Single;
begin
  for i := 0 to NUM_BRASEROS - 1 do
  begin
    x := braseros[i].x;
    y := braseros[i].y;
    llama := 2.5 + fw_noise(t * 8, i);
    fw_fill_circle(x, y, 4, fw_rgb(60, 50, 40));
    fw_fill_circle(x, y - 2, llama, braseros[i].color);
  end;
end;

{ Rojos si te estan viendo. }
procedure DibujarFantasmas(luz: Single);
var
  i: LongInt;
  color: FwColor;
  x, y: Single;
begin
  for i := 0 to NUM_FANTASMAS - 1 do
  begin
    color := fw_rgb(200, 220, 255);
    if TeVe(fantasmas[i], luz) then
      color := fw_rgb(255, 120, 120);
    x := fantasmas[i].x;
    y := fantasmas[i].y;
    fw_fill_circle(x, y, 6, color);
    fw_fill_rect(x - 6, y, 12, 6, color);
  end;
end;

{ Cuanta luz te da, con una barra que se pone roja cuando te pueden ver. }
procedure DibujarInterfaz(luz: Single);
var
  color: FwColor;
begin
  fw_draw_debug_text(Format('Luz sobre vos %3.0f%%', [luz * 100]), 4, 4, FW_WHITE);
  color := fw_rgb(120, 200, 120);
  if luz > LUZ_DELATA then
    color := fw_rgb(255, 120, 90);
  fw_fill_rect(150, 5, 80 * luz, 6, color);
  fw_draw_rect(150, 5, 80, 6, FW_WHITE);
  fw_draw_debug_text('WASD  F: linterna  L: luces  Q: sombras', 4, 260, fw_rgb(200, 200, 210));
end;

begin
  if not fw_init('24 - Luces y sombras', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX);
  fw_set_clear_color(fw_rgb(0, 0, 0));
  CrearCueva;
  RepartirTodo;
  fw_camera_set_bounds(0, 0, COLUMNAS * CASILLA, FILAS * CASILLA);
  noche := fw_rgb(18, 18, 32);
  fw_light_set_ambient(noche);

  while fw_frame() do
  begin
    dt := fw_delta();
    t := fw_time();

    { entrada }
    if fw_was_key_pressed(FW_KEY_F)      then linterna := not linterna;
    if fw_was_key_pressed(FW_KEY_L)      then CambiarLuces;
    if fw_was_key_pressed(FW_KEY_Q)      then CambiarSombras;
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();

    { logica }
    MoverJugador(dt);
    fw_camera_follow(jugadorX, jugadorY, 8);
    PonerLuces(t);
    luz := fw_light_level(jugadorX, jugadorY);
    MoverFantasmas(luz, t, dt);

    { dibujo }
    fw_grid_draw(mapa);
    DibujarBraseros(t);
    DibujarFantasmas(luz);
    fw_fill_circle(jugadorX, jugadorY, 5, fw_rgb(240, 210, 80));
    fw_light_draw();                 { oscurece todo lo dibujado hasta aca }

    { interfaz: sin oscurecer y sin camara }
    fw_camera_reset();
    DibujarInterfaz(luz);
  end;

  fw_shutdown();
end.
