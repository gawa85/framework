{ Ejemplo 25 - Animaciones en 8 direcciones (estilo rol de accion)

  Un heroe camina y ataca en 8 direcciones entre esqueletos que pasean.

    Click (o mantener)   caminar hasta ahi
    WASD                 caminar
    Click derecho        atacar hacia el mouse
    Espacio              atacar hacia el mouse

  assets/heroe.png tiene una FILA POR DIRECCION (S, SO, O, NO, N, NE, E, SE);
  columnas 0..3 caminar y 4..6 atacar (generada con generar_sprites.py).
  assets/esqueleto.png tiene solo 5 filas (S, SO, O, NO, N): el lado derecho
  se dibuja ESPEJANDO el izquierdo. Media hoja menos de dibujo. Se tapan
  bien entre ellos porque se dibujan ordenados por los pies (fw_sort).

  Novedades: fw_anim_set_directions, fw_anim_add_directional, fw_anim_face,
  fw_anim_direction, fw_anim_flip. }
program OchoDirecciones;

uses SysUtils, fw;

const
  NUM_ESQUELETOS = 6;
  ANCHO_CUADRO   = 24;     { de cada cuadro de las hojas, en pixeles }
  ALTO_CUADRO    = 32;
  VEL_HEROE      = 80;     { pixeles por segundo }
  VEL_ESQUELETO  = 30;
  ANCHO_MUNDO    = 640;    { el piso, en pixeles }
  ALTO_MUNDO     = 480;
  { Como las numera fw_anim_direction: 0 = este y sigue cada 45 grados. }
  NOMBRE_DIRECCION: array[0..7] of String = ('E', 'SE', 'S', 'SO', 'O', 'NO', 'N', 'NE');

type
  TEsqueleto = record
    x, y: Single;
    destinoX, destinoY: Single;
    espera: Single;                  { segundos que le quedan de descanso }
    anim: FwAnimator;
  end;

var
  heroe: FwAnimator;
  heroeX: Single = 320;
  heroeY: Single = 240;
  destinoX: Single = 320;            { a donde camina el heroe }
  destinoY: Single = 240;
  esqueletos: array[0..NUM_ESQUELETOS - 1] of TEsqueleto;
  piso: FwGrid;
  hojaHeroe, hojaEsqueleto: FwTexture;
  dt, mouseX, mouseY: Single;
  quiereAtacar: Boolean;
  i: LongInt;

procedure CrearHeroe(hoja: FwTexture);
begin
  heroe := fw_anim_create(hoja, ANCHO_CUADRO, ALTO_CUADRO);
  fw_anim_set_directions(heroe, 'S,SO,O,NO,N,NE,E,SE');   { una fila por direccion }
  fw_anim_add_directional(heroe, 'quieto', 0, 0, 1, 1, True);
  fw_anim_add_directional(heroe, 'caminar', 0, 0, 4, 9, True);
  fw_anim_add_directional(heroe, 'atacar', 0, 4, 3, 14, False);
  fw_anim_play(heroe, 'quieto');
end;

procedure CrearEsqueletos(hoja: FwTexture);
var
  i: LongInt;
begin
  for i := 0 to NUM_ESQUELETOS - 1 do
  begin
    esqueletos[i].x := fw_random_float(60, 580);
    esqueletos[i].destinoX := esqueletos[i].x;
    esqueletos[i].y := fw_random_float(60, 420);
    esqueletos[i].destinoY := esqueletos[i].y;
    esqueletos[i].espera := fw_random_float(0, 2);
    esqueletos[i].anim := fw_anim_create(hoja, ANCHO_CUADRO, ALTO_CUADRO);
    fw_anim_set_directions(esqueletos[i].anim, 'S,SO,O,NO,N');   { el resto, espejado }
    fw_anim_add_directional(esqueletos[i].anim, 'quieto', 0, 0, 1, 1, True);
    fw_anim_add_directional(esqueletos[i].anim, 'caminar', 0, 0, 4, 6, True);
  end;
end;

{ Piso a cuadros con una grilla de dos colores. }
procedure CrearPiso;
var
  c, f: LongInt;
begin
  piso := fw_grid_create(40, 30, Ord('.'));
  fw_grid_set_cell_size(piso, 16, 16);
  for f := 0 to 29 do
    for c := 0 to 39 do
      if (c + f) mod 2 = 1 then
        fw_grid_set(piso, c, f, Ord(','));
  fw_grid_set_color(piso, '.', fw_rgb(86, 110, 70));
  fw_grid_set_color(piso, ',', fw_rgb(80, 102, 64));
end;

{ Un ataque empezado no se corta: hasta que termina, no camina ni ataca. }
function EstaAtacando: Boolean;
begin
  Result := (fw_anim_current(heroe) = 'atacar') and not fw_anim_finished(heroe);
end;

procedure Atacar(mouseX, mouseY: Single);
begin
  fw_anim_face(heroe, mouseX - heroeX, mouseY - heroeY);   { hacia el mouse }
  fw_anim_play(heroe, 'atacar');
  fw_anim_restart(heroe);
  destinoX := heroeX;                    { al terminar, se queda donde esta }
  destinoY := heroeY;
end;

{ Con el mouse apretado va hacia el mouse; con WASD, hacia donde apunten las
  teclas. Siempre mira hacia donde camina. }
procedure CaminarHeroe(mouseX, mouseY, dt: Single);
var
  ejeX, ejeY, paso, nuevaX, nuevaY: Single;
begin
  if fw_is_mouse_down(FW_MOUSE_LEFT) then
  begin
    destinoX := mouseX;
    destinoY := mouseY;
  end;
  ejeX := fw_axis_x();
  ejeY := fw_axis_y();
  if (ejeX <> 0) or (ejeY <> 0) then
  begin
    destinoX := heroeX + ejeX * 20;
    destinoY := heroeY + ejeY * 20;
  end;

  paso := VEL_HEROE * dt;
  nuevaX := fw_move_towards_x(heroeX, heroeY, destinoX, destinoY, paso);
  nuevaY := fw_move_towards_y(heroeX, heroeY, destinoX, destinoY, paso);
  fw_anim_face(heroe, nuevaX - heroeX, nuevaY - heroeY);
  if (nuevaX <> heroeX) or (nuevaY <> heroeY) then
    fw_anim_play(heroe, 'caminar')
  else
    fw_anim_play(heroe, 'quieto');
  heroeX := fw_clamp(nuevaX, 12, 628);   { sin salirse del piso }
  heroeY := fw_clamp(nuevaY, 30, 476);
end;

{ Descansa un rato, camina hasta su destino y elige otro lugar cerca. }
procedure MoverEsqueleto(var esqueleto: TEsqueleto; dt: Single);
var
  x, y, paso, nuevaX, nuevaY: Single;
  llego: Boolean;
begin
  esqueleto.espera := esqueleto.espera - dt;
  if esqueleto.espera > 0 then
  begin
    fw_anim_play(esqueleto.anim, 'quieto');
    Exit;
  end;
  x := esqueleto.x;
  y := esqueleto.y;
  paso := VEL_ESQUELETO * dt;
  nuevaX := fw_move_towards_x(x, y, esqueleto.destinoX, esqueleto.destinoY, paso);
  nuevaY := fw_move_towards_y(x, y, esqueleto.destinoX, esqueleto.destinoY, paso);
  fw_anim_face(esqueleto.anim, nuevaX - x, nuevaY - y);
  fw_anim_play(esqueleto.anim, 'caminar');
  esqueleto.x := nuevaX;
  esqueleto.y := nuevaY;

  llego := (nuevaX = esqueleto.destinoX) and (nuevaY = esqueleto.destinoY);
  if llego then
  begin
    esqueleto.espera := fw_random_float(0.5, 2.5);
    esqueleto.destinoX := fw_clamp(nuevaX + fw_random_float(-120, 120), 20, 620);
    esqueleto.destinoY := fw_clamp(nuevaY + fw_random_float(-90, 90), 40, 470);
  end;
end;

{ Ordenados por los pies (la y): el que esta mas abajo tapa al de arriba. }
procedure DibujarPersonajes;
var
  i: LongInt;
  x, y: Single;
begin
  fw_sort_begin();
  for i := 0 to NUM_ESQUELETOS - 1 do
  begin
    x := esqueletos[i].x;
    y := esqueletos[i].y;
    fw_sort_depth(y);
    { sin FW_FLIP: el espejo de los esqueletos lo pone el animador }
    fw_anim_draw(esqueletos[i].anim, x - 12, y - 29, FW_FLIP_NONE);
  end;
  fw_sort_depth(heroeY);
  fw_anim_draw(heroe, heroeX - 12, heroeY - 29, FW_FLIP_NONE);
  fw_sort_end();
end;

{ Las 8 direcciones, con la que mira el heroe resaltada. }
procedure DibujarBrujula;
var
  d: LongInt;
  angulo, puntaX, puntaY: Single;
  color: FwColor;
begin
  fw_fill_circle(290, 150, 22, fw_rgba(0, 0, 0, 120));
  for d := 0 to 7 do
  begin
    angulo := d * 45;
    puntaX := 290 + fw_dir_x(angulo) * 18;
    puntaY := 150 + fw_dir_y(angulo) * 18;
    color := fw_rgba(255, 255, 255, 70);
    if d = fw_anim_direction(heroe) then
      color := fw_rgb(255, 220, 90);
    fw_draw_line(290, 150, puntaX, puntaY, color);
  end;
end;

procedure DibujarInterfaz;
var
  primero: FwAnimator;
  espejo: String;
begin
  DibujarBrujula;

  fw_draw_debug_text('Heroe mira ' + NOMBRE_DIRECCION[fw_anim_direction(heroe)], 4, 4, FW_WHITE);

  primero := esqueletos[0].anim;
  espejo := '';
  if fw_anim_flip(primero) <> 0 then
    espejo := ' (espejado)';
  fw_draw_debug_text('Esqueleto: ' + NOMBRE_DIRECCION[fw_anim_direction(primero)] + espejo,
                     4, 14, fw_rgb(230, 225, 200));
  fw_draw_debug_text('Click: ir  Der/Espacio: atacar', 4, 170, fw_rgb(220, 230, 210));
end;

begin
  if not fw_init('25 - Ocho direcciones', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX);

  hojaHeroe := fw_texture_load('assets/heroe.png');
  hojaEsqueleto := fw_texture_load('assets/esqueleto.png');
  if (hojaHeroe = FW_NONE) or (hojaEsqueleto = FW_NONE) then
  begin
    WriteLn('Faltan imagenes: ', fw_last_error());
    fw_shutdown();
    Halt(1);
  end;
  CrearHeroe(hojaHeroe);
  CrearEsqueletos(hojaEsqueleto);
  CrearPiso;
  fw_camera_set_bounds(0, 0, ANCHO_MUNDO, ALTO_MUNDO);

  while fw_frame() do
  begin
    dt := fw_delta();
    mouseX := fw_screen_to_world_x(fw_mouse_x(), fw_mouse_y());
    mouseY := fw_screen_to_world_y(fw_mouse_x(), fw_mouse_y());

    { entrada }
    quiereAtacar := fw_was_mouse_pressed(FW_MOUSE_RIGHT) or fw_was_key_pressed(FW_KEY_SPACE);
    if fw_was_key_pressed(FW_KEY_ESCAPE) then
      fw_quit();

    { logica }
    if not EstaAtacando then
    begin
      if quiereAtacar then
        Atacar(mouseX, mouseY)
      else
        CaminarHeroe(mouseX, mouseY, dt);
    end;
    for i := 0 to NUM_ESQUELETOS - 1 do
      MoverEsqueleto(esqueletos[i], dt);

    { dibujo }
    fw_camera_follow(heroeX, heroeY - 12, 6);
    fw_grid_draw(piso);
    if fw_is_mouse_down(FW_MOUSE_LEFT) then
      fw_draw_circle(destinoX, destinoY, 4, fw_rgba(255, 255, 255, 120));
    DibujarPersonajes;

    { interfaz }
    fw_camera_reset();
    DibujarInterfaz;
  end;

  fw_shutdown();
end.
