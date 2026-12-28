{ Ejemplo 50 - Sigilo: guardias que ven, oyen y piensan
  
  Hay que llegar al cofre sin que te atrapen. Cada guardia mira hacia
  adelante con un cono que las paredes tapan (fw_senses) y decide que hacer
  con un cerebro de estados (fw_brain): patrulla, sospecha cuando algo le
  llama la atencion, persigue cuando esta seguro y, si te pierde, busca en
  el ultimo lugar donde te vio. Correr hace ruido; una piedra tirada lejos
  los distrae.
  
    WASD / flechas   caminar
    Shift            correr (se oye de lejos)
    Click            tirar una piedra (ruido donde cae)
    Esc              salir
  
  Arte: 0x72, "16x16 DungeonTileset II" (CC0).
  
  Novedades: fw_brain_create, fw_brain_free, fw_brain_add_transition,
  fw_brain_set_number, fw_brain_set_bool, fw_brain_number, fw_brain_update,
  fw_brain_go, fw_brain_state, fw_brain_previous, fw_brain_is,
  fw_brain_entered, fw_brain_time, fw_senses_create, fw_senses_free,
  fw_senses_set_walls, fw_senses_set_near, fw_senses_set_memory,
  fw_senses_set_alert_speed, fw_senses_set_view, fw_senses_update, fw_senses_sees,
  fw_senses_heard, fw_senses_awareness, fw_senses_alerted, fw_senses_remembers,
  fw_senses_last_x, fw_senses_last_y, fw_senses_last_age, fw_senses_forget,
  fw_senses_noise, fw_senses_draw. }
program Sigilo;

uses SysUtils, Math, fw;

const
  ANCHO_PANTALLA = 320;
  ALTO_PANTALLA  = 192;
  ZOOM_VENTANA   = 4;
  BALDOSA        = 16;
  CAMINAR        = 35;      { pixeles por segundo }
  CORRER         = 70;
  RUIDO_CAMINAR  = 24;      { radio del ruido de un paso }
  RUIDO_CORRER   = 110;
  RUIDO_PIEDRA   = 150;
  PASO           = 0.3;     { segundos entre pasos }
  CANTIDAD       = 2;       { guardias }
  VISTA          = 90;      { alcance de la vista, en pixeles }
  ANGULO_VISTA   = 80;      { grados }
  ATRAPA         = 11;      { tan cerca te agarran }
  PISABLE        = '.JT';

  { '#' pared, 'J' donde empezas, 'T' el cofre }
  PLANO =
    '####################' + #10 +
    '#......#..........T#' + #10 +
    '#......#...####....#' + #10 +
    '#..##..#...#.......#' + #10 +
    '#..##......#..##...#' + #10 +
    '#..........#..##...#' + #10 +
    '#.....######.......#' + #10 +
    '#..................#' + #10 +
    '#..####.....####...#' + #10 +
    '#..#..........#....#' + #10 +
    '#J.#..........#....#' + #10 +
    '####################' + #10;

type
  TGuardia = record
    x, y: Single;
    mira: Single;                         { grados: 0 = derecha, 90 = abajo }
    cerebro: FwBrain;
    ojos: FwSenses;
    anim: FwAnimator;
    ronda: array[0..3, 0..1] of LongInt;  { casillas de la patrulla }
    puntos: LongInt;
    siguiente: LongInt;
  end;

var
  mapa: FwGrid;
  hojaCaballero: FwTexture;
  hojaGuardia: FwTexture;
  caballero: FwAnimator;
  guardias: array[0..CANTIDAD - 1] of TGuardia;
  jugadorX, jugadorY: Single;
  hastaElPaso: Single = 0;
  piedraX, piedraY: Single;
  piedraTiempo: Single = 0;               { segundos que se ve la onda de la piedra }
  cartel: String = '';
  cartelTiempo: Single = 0;
  dt: Single;
  i: LongInt;

function Centro(casilla: LongInt): Single;
begin
  Centro := casilla * BALDOSA + BALDOSA / 2.0;
end;

function EsPisable(x, y: Single): Boolean;
begin
  EsPisable := fw_grid_is(mapa, fw_grid_col_at(mapa, x, y), fw_grid_row_at(mapa, x, y), PISABLE);
end;

{ El cerebro de un guardia: cuando pasa de un estado a otro }
function ArmarCerebro: FwBrain;
var
  cerebro: FwBrain;
begin
  cerebro := fw_brain_create('patrulla');
  fw_brain_add_transition(cerebro, 'patrulla', 'persigue', 'alerta >= 1');
  fw_brain_add_transition(cerebro, 'patrulla', 'sospecha', 'alerta > 0.3 || oye');
  fw_brain_add_transition(cerebro, 'sospecha', 'persigue', 'alerta >= 1');
  fw_brain_add_transition(cerebro, 'sospecha', 'patrulla', 'alerta < 0.1 && time > 3');
  fw_brain_add_transition(cerebro, 'persigue', 'busca', '!ve');
  fw_brain_add_transition(cerebro, 'busca', 'persigue', 've && alerta >= 1');
  fw_brain_add_transition(cerebro, 'busca', 'sospecha', 'oye');
  fw_brain_add_transition(cerebro, 'busca', 'patrulla', 'time > 6 || !recuerda');
  ArmarCerebro := cerebro;
end;

procedure AgregarPunto(var g: TGuardia; col, fila: LongInt);
begin
  g.ronda[g.puntos, 0] := col;
  g.ronda[g.puntos, 1] := fila;
  g.puntos := g.puntos + 1;
end;

procedure PrepararGuardia(var g: TGuardia);
begin
  g.cerebro := ArmarCerebro;
  g.ojos := fw_senses_create(VISTA, ANGULO_VISTA, 1);
  fw_senses_set_walls(g.ojos, mapa, '#');
  fw_senses_set_near(g.ojos, 14);             { pegado a el, te nota aunque no mire }
  fw_senses_set_memory(g.ojos, 10);
  fw_senses_set_alert_speed(g.ojos, 1.2, 0.2);
  g.anim := fw_anim_create(hojaGuardia, 16, 16);
  fw_anim_add(g.anim, 'quieto', 0, 4, 5, True);
  fw_anim_add(g.anim, 'correr', 4, 4, 9, True);
  fw_anim_set_origin(g.anim, 8, 14);
end;

{ Todos a su lugar: al empezar, al ser atrapado o al llegar al cofre }
procedure Empezar;
var
  k: LongInt;
begin
  jugadorX := Centro(fw_grid_find_col(mapa, 'J'));
  jugadorY := Centro(fw_grid_find_row(mapa, 'J'));
  for k := 0 to CANTIDAD - 1 do
  begin
    guardias[k].x := Centro(guardias[k].ronda[0, 0]);
    guardias[k].y := Centro(guardias[k].ronda[0, 1]);
    guardias[k].siguiente := 1;
    guardias[k].mira := 0;
    fw_senses_forget(guardias[k].ojos);
    fw_brain_go(guardias[k].cerebro, 'patrulla');
  end;
end;

procedure Avisar(texto: String);
begin
  cartel := texto;
  cartelTiempo := 2.5;
end;

{ ---- Jugador ---------------------------------------------------------------- }

procedure MoverJugador(dt: Single);
var
  corre, camina: Boolean;
  velocidad, nuevoX, nuevoY: Single;
begin
  corre := fw_is_key_down(FW_KEY_LSHIFT);
  if corre then velocidad := CORRER else velocidad := CAMINAR;
  nuevoX := jugadorX + fw_axis_x() * velocidad * dt;
  nuevoY := jugadorY + fw_axis_y() * velocidad * dt;
  if EsPisable(nuevoX, jugadorY) then
    jugadorX := nuevoX;
  if EsPisable(jugadorX, nuevoY) then
    jugadorY := nuevoY;

  camina := (fw_axis_x() <> 0) or (fw_axis_y() <> 0);
  if camina then
    fw_anim_play(caballero, 'correr')
  else
    fw_anim_play(caballero, 'quieto');
  hastaElPaso := hastaElPaso - dt;
  if camina and (hastaElPaso <= 0) then      { cada paso hace ruido }
  begin
    hastaElPaso := PASO;
    if corre then
      fw_senses_noise(jugadorX, jugadorY, RUIDO_CORRER)
    else
      fw_senses_noise(jugadorX, jugadorY, RUIDO_CAMINAR);
  end;
end;

procedure TirarPiedra;
begin
  piedraX := fw_mouse_x();
  piedraY := fw_mouse_y();
  piedraTiempo := 0.6;
  fw_senses_noise(piedraX, piedraY, RUIDO_PIEDRA);
end;

{ ---- Guardias ---------------------------------------------------------------- }

{ Camina hacia un punto por el mapa (A*), girando de a poco. True = llego }
function CaminarHacia(var g: TGuardia; x, y, velocidad, dt: Single): Boolean;
var
  pasoX, pasoY, hacia, avance: Single;
  desdeCol, desdeFila, hastaCol, hastaFila, pasos: LongInt;
begin
  if fw_distance(g.x, g.y, x, y) < 2 then
  begin
    CaminarHacia := True;
    Exit;
  end;
  pasoX := x;
  pasoY := y;
  desdeCol := fw_grid_col_at(mapa, g.x, g.y);
  desdeFila := fw_grid_row_at(mapa, g.x, g.y);
  hastaCol := fw_grid_col_at(mapa, x, y);
  hastaFila := fw_grid_row_at(mapa, x, y);
  pasos := fw_grid_find_path(mapa, desdeCol, desdeFila, hastaCol, hastaFila, PISABLE, False);
  if pasos > 1 then
  begin
    pasoX := Centro(fw_path_col(0));
    pasoY := Centro(fw_path_row(0));
  end;
  hacia := fw_angle_to(g.x, g.y, pasoX, pasoY);
  g.mira := fw_rotate_towards(g.mira, hacia, 360 * dt);
  avance := Min(velocidad * dt, fw_distance(g.x, g.y, pasoX, pasoY));
  g.x := g.x + fw_dir_x(hacia) * avance;
  g.y := g.y + fw_dir_y(hacia) * avance;
  CaminarHacia := False;
end;

{ Lo que hace en cada estado }
procedure Actuar(var g: TGuardia; dt: Single);
var
  ultimoX, ultimoY, x, y, hacia: Single;
  camina: Boolean;
begin
  ultimoX := fw_senses_last_x(g.ojos);
  ultimoY := fw_senses_last_y(g.ojos);
  camina := True;

  if fw_brain_is(g.cerebro, 'patrulla') then
  begin
    x := Centro(g.ronda[g.siguiente, 0]);
    y := Centro(g.ronda[g.siguiente, 1]);
    if CaminarHacia(g, x, y, 25, dt) then
      g.siguiente := (g.siguiente + 1) mod g.puntos;
  end
  else if fw_brain_is(g.cerebro, 'sospecha') then
  begin
    { primero se da vuelta a mirar; despues se acerca despacio }
    hacia := fw_angle_to(g.x, g.y, ultimoX, ultimoY);
    g.mira := fw_rotate_towards(g.mira, hacia, 180 * dt);
    camina := fw_brain_time(g.cerebro) > 1;
    if camina then
      CaminarHacia(g, ultimoX, ultimoY, 15, dt);
  end
  else if fw_brain_is(g.cerebro, 'persigue') then
    CaminarHacia(g, jugadorX, jugadorY, 52, dt)
  else if CaminarHacia(g, ultimoX, ultimoY, 32, dt) then   { busca: va y mira alrededor }
  begin
    g.mira := g.mira + 120 * dt;
    camina := False;
  end;
  if camina then
    fw_anim_play(g.anim, 'correr')
  else
    fw_anim_play(g.anim, 'quieto');

  { al entrar a un estado: persiguiendo mira mas lejos y mas abierto }
  if fw_brain_entered(g.cerebro) then
  begin
    if fw_brain_is(g.cerebro, 'persigue') then
    begin
      fw_senses_set_view(g.ojos, VISTA * 1.4, 120);
      fw_camera_shake(1.5, 0.2);
    end;
    if fw_brain_is(g.cerebro, 'patrulla') then
      fw_senses_set_view(g.ojos, VISTA, ANGULO_VISTA);
  end;
end;

procedure Pensar(var g: TGuardia; dt: Single);
begin
  fw_senses_update(g.ojos, g.x, g.y, g.mira, jugadorX, jugadorY, dt);
  fw_brain_set_number(g.cerebro, 'alerta', fw_senses_awareness(g.ojos));
  fw_brain_set_bool(g.cerebro, 've', fw_senses_sees(g.ojos));
  fw_brain_set_bool(g.cerebro, 'oye', fw_senses_heard(g.ojos));
  fw_brain_set_bool(g.cerebro, 'recuerda', fw_senses_remembers(g.ojos));
  fw_brain_update(g.cerebro, dt);
  Actuar(g, dt);
  if fw_distance(g.x, g.y, jugadorX, jugadorY) < ATRAPA then
  begin
    Avisar('Te atraparon');
    Empezar;
  end;
end;

{ ---- Dibujo ------------------------------------------------------------------ }

procedure DibujarMapa;
var
  fila, col, tipo: LongInt;
  color: FwColor;
begin
  for fila := 0 to fw_grid_rows(mapa) - 1 do
    for col := 0 to fw_grid_cols(mapa) - 1 do
    begin
      tipo := fw_grid_get(mapa, col, fila);
      if (col + fila) mod 2 = 1 then
        color := fw_rgb(44, 42, 50)
      else
        color := fw_rgb(40, 38, 46);
      if tipo = Ord('#') then
        color := fw_rgb(84, 78, 92);
      fw_fill_rect(col * BALDOSA, fila * BALDOSA, BALDOSA, BALDOSA, color);
      if tipo = Ord('T') then
        fw_fill_rect(col * BALDOSA + 3, fila * BALDOSA + 5, 10, 8, fw_rgb(220, 170, 60));
    end;
end;

{ El cono va de verde (tranquilo) a rojo (seguro de que te vio) }
procedure DibujarGuardia(const g: TGuardia);
var
  alerta: Single;
  color, iconoColor: FwColor;
  espejo: LongInt;
  icono: String;
begin
  alerta := fw_senses_awareness(g.ojos);
  color := fw_color_lerp(fw_rgba(90, 200, 120, 45), fw_rgba(240, 60, 40, 90), alerta);
  fw_senses_draw(g.ojos, g.x, g.y, g.mira, color);
  if fw_dir_x(g.mira) < 0 then espejo := FW_FLIP_H else espejo := FW_FLIP_NONE;
  fw_anim_draw(g.anim, Round(g.x), Round(g.y), espejo);
  icono := '';
  iconoColor := FW_YELLOW;
  if fw_brain_is(g.cerebro, 'sospecha') then
    icono := '?';
  if fw_brain_is(g.cerebro, 'busca') then
  begin
    icono := '?';
    iconoColor := fw_rgb(255, 150, 40);
  end;
  if fw_brain_is(g.cerebro, 'persigue') then
  begin
    icono := '!';
    iconoColor := fw_rgb(255, 60, 50);
  end;
  fw_draw_debug_text(icono, Round(g.x) - 3, Round(g.y) - 26, iconoColor);
end;

{ Arriba, lo que piensa cada guardia }
procedure DibujarEstado(indice: LongInt);
var
  texto: String;
  alerta: Double;
  color: FwColor;
begin
  alerta := fw_brain_number(guardias[indice].cerebro, 'alerta');
  texto := Format('%d: %s <- %s %.2f', [indice + 1, String(fw_brain_state(guardias[indice].cerebro)),
                  String(fw_brain_previous(guardias[indice].cerebro)), alerta]);
  if fw_senses_alerted(guardias[indice].ojos) then
    color := fw_rgb(255, 90, 70)
  else
    color := fw_rgb(200, 200, 210);
  fw_draw_debug_text(texto, 4, 2 + indice * 9, color);
  if fw_senses_remembers(guardias[indice].ojos) then
  begin
    texto := Format('hace %.1fs', [fw_senses_last_age(guardias[indice].ojos)]);
    fw_draw_debug_text(texto, 240, 2 + indice * 9, fw_rgb(150, 150, 160));
  end;
end;

procedure DibujarInterfaz;
var
  k: LongInt;
  gris: FwColor;
begin
  for k := 0 to CANTIDAD - 1 do
    DibujarEstado(k);
  gris := fw_rgb(150, 150, 160);
  fw_draw_debug_text('Shift: correr  Click: piedra', 4, ALTO_PANTALLA - 10, gris);
  if cartelTiempo > 0 then
    fw_draw_debug_text(cartel, ANCHO_PANTALLA / 2 - 48, ALTO_PANTALLA / 2, FW_WHITE);
  if piedraTiempo > 0 then                     { la onda del ruido de la piedra }
    fw_draw_circle(piedraX, piedraY, (0.6 - piedraTiempo) * 60, fw_rgba(255, 255, 255, 140));
end;

begin
  DefaultFormatSettings.DecimalSeparator := '.';
  if not fw_init('50 - Sigilo', ANCHO_PANTALLA * ZOOM_VENTANA, ALTO_PANTALLA * ZOOM_VENTANA, 0) then
    Halt(1);
  fw_set_logical_size(ANCHO_PANTALLA, ALTO_PANTALLA, FW_SCALE_PIXEL);
  mapa := fw_grid_from_text(PLANO);
  fw_grid_set_cell_size(mapa, BALDOSA, BALDOSA);
  hojaCaballero := fw_texture_load('assets/caballero.png');
  hojaGuardia := fw_texture_load('assets/esqueleto.png');
  caballero := fw_anim_create(hojaCaballero, 16, 28);
  fw_anim_add(caballero, 'quieto', 0, 4, 6, True);
  fw_anim_add(caballero, 'correr', 4, 4, 12, True);
  fw_anim_set_origin(caballero, 8, 26);

  { el del pasillo }
  guardias[0].puntos := 0;
  AgregarPunto(guardias[0], 4, 7);
  AgregarPunto(guardias[0], 17, 7);
  PrepararGuardia(guardias[0]);
  { el de las salas }
  guardias[1].puntos := 0;
  AgregarPunto(guardias[1], 9, 1);
  AgregarPunto(guardias[1], 16, 1);
  AgregarPunto(guardias[1], 16, 5);
  AgregarPunto(guardias[1], 9, 5);
  PrepararGuardia(guardias[1]);
  Empezar;

  while fw_frame() do
  begin
    dt := fw_delta();

    { entrada }
    if fw_was_key_pressed(FW_KEY_ESCAPE) then
      fw_quit();
    if fw_was_mouse_pressed(FW_MOUSE_LEFT) then
      TirarPiedra;

    { logica }
    MoverJugador(dt);
    for i := 0 to CANTIDAD - 1 do
      Pensar(guardias[i], dt);
    if fw_grid_is(mapa, fw_grid_col_at(mapa, jugadorX, jugadorY),
                  fw_grid_row_at(mapa, jugadorX, jugadorY), 'T') then
    begin
      Avisar('El cofre es tuyo!');
      Empezar;
    end;
    cartelTiempo := cartelTiempo - dt;
    piedraTiempo := piedraTiempo - dt;

    { dibujo }
    fw_clear(FW_BLACK);
    DibujarMapa;
    for i := 0 to CANTIDAD - 1 do
      DibujarGuardia(guardias[i]);
    fw_anim_draw(caballero, Round(jugadorX), Round(jugadorY), FW_FLIP_NONE);

    { interfaz }
    DibujarInterfaz;
  end;

  for i := 0 to CANTIDAD - 1 do
  begin
    fw_brain_free(guardias[i].cerebro);
    fw_senses_free(guardias[i].ojos);
  end;
  fw_shutdown();
end.
