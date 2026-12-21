{ Ejemplo 23 - Estrategia en tiempo real: seleccion, ordenes, flujo y edificios

  40 unidades en un mapa generado. Se eligen, se les da una orden y van todas
  juntas rodeando el agua y las montanas; el bosque las frena.

    Click o recuadro   elegir unidades (fw_select_update)
    Shift              sumar a las elegidas
    Ctrl+1..9          guardar el grupo elegido
    1..9               volver a elegir ese grupo
    Click derecho      ir ahi
    B                  modo construccion (click: poner un cuartel)
    V                  ver las flechas del flujo
    Flechas            mover la camara (tambien: mouse en el borde, arrastrar
                       con la rueda apretada o click en el minimapa)
    F1                 depuracion

  Cada orden es UN campo de flujo (fw_flow) para todo el grupo, no un camino
  por unidad. El cuartel de 3x3 se puede poner (verde) si todo es pradera y
  no hay unidades; al ponerlo, las ordenes se recalculan.

  Novedades: fw_select_*, fw_formation_x/y, fw_flow_*, fw_camera_edge_scroll,
  fw_camera_drag, fw_grid_area_is, fw_grid_fill_area. }
program EstrategiaTiempoReal;

uses SysUtils, Math, fw;

const
  CASILLA    = 16;       { pixeles }
  PISABLE    = '.T';     { pradera y bosque }
  UNIDADES   = 40;
  ORDENES    = 8;        { ordenes distintas en marcha a la vez }
  LADO       = 7;        { de una unidad, en pixeles }
  VEL_UNIDAD = 55;        { de una unidad en pradera, pixeles por segundo }
  CUARTEL    = 3;        { lado del cuartel, en casillas }
  VEL_CAMARA = 300;      { pixeles por segundo }
  INICIO_X   = 560;      { centro de la formacion inicial, en pixeles }
  INICIO_Y   = 440;
  SEPARACION = 11;       { entre unidades de la formacion, en pixeles }

var
  mapa: FwGrid;
  orden: array[0..ORDENES - 1] of FwFlow;
  enOrden: array[0..ORDENES - 1] of LongInt;   { cuantas unidades siguen cada orden }
  construir: Boolean = False;                  { modo construccion }
  verFlechas: Boolean = False;                 { dibujar el flujo }
  dt: Single;
  colMouse, filaMouse, colCuartel, filaCuartel: LongInt;
  sePuede, click, hayElegidas, destinoPisable: Boolean;

function EsPisable(x, y: Single): Boolean;
begin
  Result := fw_grid_is(mapa, Floor(x / CASILLA), Floor(y / CASILLA), PISABLE);
end;

procedure CrearMapa;
var
  i: LongInt;
begin
  mapa := fw_grid_create(80, 50, Ord('.'));
  fw_grid_set_cell_size(mapa, CASILLA, CASILLA);
  fw_grid_generate(mapa, 3, 0.08, '~~...........TTT^');
  fw_grid_set_cost(mapa, 'T', 2);                 { en el bosque van a mitad de velocidad }
  fw_grid_set_color(mapa, '~', fw_rgb(50, 90, 170));
  fw_grid_set_color(mapa, '.', fw_rgb(100, 150, 75));
  fw_grid_set_color(mapa, 'T', fw_rgb(55, 110, 55));
  fw_grid_set_color(mapa, '^', fw_rgb(120, 110, 100));
  fw_grid_set_color(mapa, 'H', fw_rgb(150, 90, 60));   { cuartel }
  for i := 0 to ORDENES - 1 do
  begin
    orden[i] := fw_flow_create(mapa);
    enOrden[i] := 0;
  end;
end;

{ Las unidades arrancan en formacion, en una pradera cerca del centro del
  mapa: fw_formation_x/y dan el centro del lugar numero i de un cuadrado. }
procedure CrearUnidades;
var
  i: LongInt;
  centroX, centroY: Single;
  unidad: FwEntity;
begin
  for i := 0 to UNIDADES - 1 do
  begin
    centroX := fw_formation_x(i, UNIDADES, INICIO_X, SEPARACION);
    centroY := fw_formation_y(i, UNIDADES, INICIO_Y, SEPARACION);
    unidad := fw_entity_create(centroX - LADO / 2, centroY - LADO / 2, LADO, LADO);
    fw_entity_add_tag(unidad, 'unidad');
  end;
end;

{ La primera orden que no sigue nadie, o -1 si estan todas en uso. }
function OrdenLibre: LongInt;
var
  i: LongInt;
begin
  for i := 0 to ORDENES - 1 do
    if enOrden[i] = 0 then
      Exit(i);
  Result := -1;
end;

{ Cada unidad guarda en 'orden' cual sigue: 0 = ninguna, n = orden[n - 1]. }
procedure DarOrden(col, fila: LongInt);
var
  libre, vieja: LongInt;
  unidad: FwEntity;
begin
  libre := OrdenLibre;
  if libre < 0 then
    Exit;
  if not fw_flow_build(orden[libre], col, fila, PISABLE, True) then
    Exit;
  unidad := fw_entity_next(0, 'seleccionada');
  while unidad <> FW_NONE do
  begin
    vieja := Trunc(fw_entity_get(unidad, 'orden'));
    if vieja > 0 then
      Dec(enOrden[vieja - 1]);
    fw_entity_set(unidad, 'orden', libre + 1);
    Inc(enOrden[libre]);
    unidad := fw_entity_next(unidad, 'seleccionada');
  end;
end;

{ Llego si esta cerca del destino; mas lejos cuanto mas grande es el grupo,
  porque no entran todas en la misma casilla. }
function Llego(o: LongInt; x, y: Single): Boolean;
var
  distancia, radio: Single;
begin
  distancia := fw_flow_distance(orden[o], x, y);
  radio := 0.5 + Sqrt(enOrden[o]) * 0.45;
  Result := (distancia >= 0) and (distancia <= radio);
end;

{ Empuja (x, y) lejos de las otras unidades que tiene encima. }
procedure SepararDeVecinas(unidad: FwEntity; centroX, centroY: Single; var x, y: Single);
var
  vecinas, i: LongInt;
  vecina: FwEntity;
  dx, dy, distancia, empuje: Single;
begin
  vecinas := fw_entity_query_radius(centroX, centroY, LADO + 1, 'unidad');
  for i := 0 to vecinas - 1 do
  begin
    vecina := fw_entity_query_result(i);
    if vecina = unidad then
      Continue;
    dx := x - fw_entity_x(vecina);
    dy := y - fw_entity_y(vecina);
    distancia := Sqrt(dx * dx + dy * dy);
    if distancia < 0.01 then
    begin
      x := x + fw_random_float(-0.5, 0.5);   { justo encima: para cualquier lado }
      Continue;
    end;
    empuje := Min((LADO + 1 - distancia) * 0.3, 1.5);
    if empuje > 0 then
    begin
      x := x + dx / distancia * empuje;
      y := y + dy / distancia * empuje;
    end;
  end;
end;

procedure Mover(unidad: FwEntity; dt: Single);
var
  o, costo: LongInt;
  x, y, centroX, centroY, nuevaX, nuevaY, velocidad: Single;
begin
  o := Trunc(fw_entity_get(unidad, 'orden')) - 1;
  x := fw_entity_x(unidad);
  y := fw_entity_y(unidad);
  centroX := x + LADO / 2;
  centroY := y + LADO / 2;
  if (o >= 0) and Llego(o, centroX, centroY) then
  begin
    fw_entity_set(unidad, 'orden', 0);
    Dec(enOrden[o]);
    o := -1;
  end;

  nuevaX := x;
  nuevaY := y;
  if o >= 0 then
  begin
    costo := fw_grid_cost(mapa, Trunc(centroX / CASILLA), Trunc(centroY / CASILLA));
    velocidad := VEL_UNIDAD / costo;
    nuevaX := nuevaX + fw_flow_dir_x(orden[o], centroX, centroY) * velocidad * dt;
    nuevaY := nuevaY + fw_flow_dir_y(orden[o], centroX, centroY) * velocidad * dt;
  end;
  SepararDeVecinas(unidad, centroX, centroY, nuevaX, nuevaY);

  { sin meterse en el agua ni en las montanas: cada eje por separado,
    asi se desliza por la orilla en vez de frenarse }
  if not EsPisable(nuevaX + LADO / 2, y + LADO / 2) then
    nuevaX := x;
  if not EsPisable(nuevaX + LADO / 2, nuevaY + LADO / 2) then
    nuevaY := y;
  fw_entity_set_position(unidad, nuevaX, nuevaY);
end;

procedure MoverUnidades(dt: Single);
var
  unidad: FwEntity;
begin
  unidad := fw_entity_next(0, 'unidad');
  while unidad <> FW_NONE do
  begin
    Mover(unidad, dt);
    unidad := fw_entity_next(unidad, 'unidad');
  end;
end;

{ Camara: mouse en el borde, rueda apretada, flechas o minimapa. }
procedure MoverCamara(dt: Single);
var
  camX, camY, velocidad: Single;
begin
  fw_camera_edge_scroll(350, 6);
  fw_camera_drag(FW_MOUSE_MIDDLE);
  camX := fw_camera_x();
  camY := fw_camera_y();
  velocidad := VEL_CAMARA * dt;
  if fw_is_key_down(FW_KEY_LEFT)  then camX := camX - velocidad;
  if fw_is_key_down(FW_KEY_RIGHT) then camX := camX + velocidad;
  if fw_is_key_down(FW_KEY_UP)    then camY := camY - velocidad;
  if fw_is_key_down(FW_KEY_DOWN)  then camY := camY + velocidad;
  if fw_minimap_is_hovered() and fw_is_mouse_down(FW_MOUSE_LEFT) then
  begin
    camX := fw_minimap_mouse_x();
    camY := fw_minimap_mouse_y();
  end;
  fw_camera_set(camX, camY, 1, 0);
end;

{ Todo pradera y sin unidades encima. }
function SePuedeConstruir(col, fila: LongInt): Boolean;
var
  x, y: Single;
begin
  x := col * CASILLA;
  y := fila * CASILLA;
  if not fw_grid_area_is(mapa, col, fila, CUARTEL, CUARTEL, '.') then
    Exit(False);
  Result := fw_entity_query_rect(x, y, CUARTEL * CASILLA, CUARTEL * CASILLA, 'unidad') = 0;
end;

{ El cuartel tapa el paso: las ordenes en marcha buscan otra vuelta. }
procedure PonerCuartel(col, fila: LongInt);
var
  i: LongInt;
begin
  fw_grid_fill_area(mapa, col, fila, CUARTEL, CUARTEL, Ord('H'));
  for i := 0 to ORDENES - 1 do
    if enOrden[i] > 0 then
      fw_flow_rebuild(orden[i]);
end;

{ Las flechas del flujo que sigue la primera elegida. }
procedure DibujarFlujo;
var
  primera: FwEntity;
  o: LongInt;
begin
  primera := fw_entity_next(0, 'seleccionada');
  if primera = FW_NONE then
    Exit;
  o := Trunc(fw_entity_get(primera, 'orden')) - 1;
  if o >= 0 then
    fw_flow_draw(orden[o], fw_rgba(255, 255, 255, 120));
end;

{ Un circulo que late en el destino de cada orden en marcha. }
procedure DibujarDestinos;
var
  i, col, fila: LongInt;
  x, y, radio: Single;
begin
  for i := 0 to ORDENES - 1 do
  begin
    if enOrden[i] = 0 then
      Continue;
    col := fw_flow_target_col(orden[i]);
    fila := fw_flow_target_row(orden[i]);
    x := fw_grid_cell_x(mapa, col, fila);
    y := fw_grid_cell_y(mapa, col, fila);
    radio := 5 + 2 * Sin(fw_time() * 6);
    fw_draw_circle(x, y, radio, fw_rgb(255, 230, 120));
  end;
end;

procedure DibujarUnidades;
var
  unidad: FwEntity;
  x, y: Single;
begin
  unidad := fw_entity_next(0, 'unidad');
  while unidad <> FW_NONE do
  begin
    x := fw_entity_x(unidad);
    y := fw_entity_y(unidad);
    fw_fill_rect(x, y, LADO, LADO, fw_rgb(70, 140, 230));
    if fw_entity_has_tag(unidad, 'seleccionada') then
      fw_draw_rect(x - 1, y - 1, LADO + 2, LADO + 2, fw_rgb(140, 255, 140));
    unidad := fw_entity_next(unidad, 'unidad');
  end;
end;

{ Donde quedaria el cuartel: verde si se puede, rojo si no. }
procedure DibujarCuartel(col, fila: LongInt; sePuede: Boolean);
var
  color: FwColor;
  x, y: Single;
begin
  color := fw_rgba(255, 60, 60, 110);
  if sePuede then
    color := fw_rgba(80, 255, 80, 110);
  x := col * CASILLA;
  y := fila * CASILLA;
  fw_fill_rect(x, y, CUARTEL * CASILLA, CUARTEL * CASILLA, color);
end;

procedure DibujarInterfaz;
var
  activas, i: LongInt;
  modo: String;
begin
  fw_camera_reset();
  fw_minimap_draw(mapa, FW_NONE, 374, 194, 100, 62);

  activas := 0;
  for i := 0 to ORDENES - 1 do
    if enOrden[i] > 0 then
      Inc(activas);
  modo := '';
  if construir then
    modo := '   CONSTRUYENDO';
  fw_draw_debug_text(Format('Elegidas %d/%d   Ordenes %d%s',
                            [fw_select_count(), UNIDADES, activas, modo]), 4, 4, FW_WHITE);
  fw_draw_debug_text('Izq: elegir  Der: ir  B: construir  V: flujo', 4, 260,
                     fw_rgb(230, 230, 230));
end;

begin
  if not fw_init('23 - Estrategia en tiempo real', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX);
  CrearMapa;
  CrearUnidades;
  fw_entity_set_cell_size(32);
  fw_camera_set_bounds(0, 0, fw_grid_world_width(mapa), fw_grid_world_height(mapa));
  fw_camera_set(640, 400, 1, 0);

  while fw_frame() do
  begin
    dt := fw_delta();

    { entrada }
    if fw_was_key_pressed(FW_KEY_B)      then construir := not construir;
    if fw_was_key_pressed(FW_KEY_V)      then verFlechas := not verFlechas;
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
    MoverCamara(dt);

    { logica }
    colMouse := fw_grid_mouse_col(mapa);
    filaMouse := fw_grid_mouse_row(mapa);
    colCuartel := colMouse - 1;            { el cuartel, centrado en el mouse }
    filaCuartel := filaMouse - 1;
    sePuede := SePuedeConstruir(colCuartel, filaCuartel);
    if construir then
    begin
      click := fw_was_mouse_pressed(FW_MOUSE_LEFT) and not fw_minimap_is_hovered();
      if sePuede and click then
        PonerCuartel(colCuartel, filaCuartel);
    end
    else
    begin
      fw_select_update('unidad');
      hayElegidas := fw_select_count() > 0;
      destinoPisable := fw_grid_is(mapa, colMouse, filaMouse, PISABLE);
      if fw_was_mouse_pressed(FW_MOUSE_RIGHT) and hayElegidas and destinoPisable then
        DarOrden(colMouse, filaMouse);
    end;
    MoverUnidades(dt);

    { dibujo }
    fw_grid_draw(mapa);
    if verFlechas then
      DibujarFlujo;
    DibujarDestinos;
    DibujarUnidades;
    if construir and fw_grid_inside(mapa, colMouse, filaMouse) then
      DibujarCuartel(colCuartel, filaCuartel, sePuede);
    fw_select_draw(fw_rgb(140, 255, 140));

    { interfaz }
    DibujarInterfaz;
  end;

  fw_shutdown();
end.
