{ Ejemplo 40 - Unidades que se esquivan

  Un campo con un rio y dos puentes. Tus tropas (azules) van a donde les
  digas; una caravana (amarilla) va y viene entre los puentes. Se cruzan,
  se esquivan y pasan por los puentes sin encimarse.

    Click / recuadro   elegir tropas
    Click derecho      mandarlas ahi
    G                  las elegidas se plantan (nadie las empuja)
    D                  ver radios y rumbos
    Esc                salir

  Cada unidad es un agente de una multitud (fw_crowd): el motor busca el
  camino, mira hacia adelante para correrse antes de chocar, se desliza
  por la orilla y, cuando llegan muchas al mismo lugar, se juntan
  alrededor en vez de empujarse para siempre. El juego solo dice a donde
  ir; la entidad de cada unidad (para elegirla con el mouse) sigue al
  agente sola.

  Novedades: fw_crowd_create, fw_crowd_update, fw_crowd_draw_debug,
  fw_agent_create, fw_agent_set_entity, fw_agent_move_to, fw_agent_arrived,
  fw_agent_set_anchored, fw_agent_x, fw_agent_y, fw_agent_vel_x,
  fw_agent_vel_y. }
program UnidadesQueSeEsquivan;

uses SysUtils, fw;

const
  CASILLA       = 16;      { pixeles por casilla }
  NUM_SOLDADOS  = 30;
  NUM_TANQUES   = 6;
  NUM_CARAVANA  = 12;
  NUM_UNIDADES  = NUM_SOLDADOS + NUM_TANQUES + NUM_CARAVANA;
  RADIO_SOLDADO = 5;       { pixeles }
  RADIO_TANQUE  = 9;
  VEL_SOLDADO   = 70;      { pixeles por segundo }
  VEL_TANQUE    = 45;
  VEL_CARAVANA  = 50;
  PISABLE       = '.=';    { pasto y puentes }
  { Los extremos del viaje de la caravana: de un puente al otro }
  CARAVANA_X: array[0..1] of Single = (30 * CASILLA, 30 * CASILLA);
  CARAVANA_Y: array[0..1] of Single = (8 * CASILLA + 8, 24 * CASILLA + 8);

type
  TUnidad = record
    agente: FwAgent;
    entidad: FwEntity;             { para elegirla con el mouse }
    radio: Single;
    esCaravana: Boolean;
    plantada: Boolean;
  end;

var
  campo: FwGrid;
  multitud: FwCrowd;
  unidades: array[0..NUM_UNIDADES - 1] of TUnidad;
  verRadios: Boolean = False;
  destinoCaravana: LongInt = 0;    { 0: puente de arriba, 1: de abajo }
  dt: Single;

procedure CrearUnidad(var unidad: TUnidad; x, y, radio, velocidad: Single; esCaravana: Boolean);
begin
  unidad.agente := fw_agent_create(multitud, x, y, radio, velocidad);
  unidad.radio := radio;
  unidad.esCaravana := esCaravana;
  unidad.plantada := False;
  unidad.entidad := fw_entity_create(0, 0, radio * 2, radio * 2);
  if not esCaravana then
    fw_entity_add_tag(unidad.entidad, 'unidad');   { solo las propias se eligen }
  fw_agent_set_entity(unidad.agente, unidad.entidad);
end;

{ Tropas a la izquierda del rio, caravana en fila sobre la orilla derecha }
procedure CrearUnidades;
var
  i, n: LongInt;
  x, y: Single;
begin
  n := 0;
  for i := 0 to NUM_SOLDADOS - 1 do
  begin
    x := 80 + (i mod 6) * 16;
    y := 200 + (i div 6) * 16;
    CrearUnidad(unidades[n], x, y, RADIO_SOLDADO, VEL_SOLDADO, False);
    n := n + 1;
  end;
  for i := 0 to NUM_TANQUES - 1 do
  begin
    x := 220 + (i mod 2) * 24;
    y := 220 + (i div 2) * 24;
    CrearUnidad(unidades[n], x, y, RADIO_TANQUE, VEL_TANQUE, False);
    n := n + 1;
  end;
  for i := 0 to NUM_CARAVANA - 1 do
  begin
    x := 560;
    y := 160 + i * 18;
    CrearUnidad(unidades[n], x, y, RADIO_SOLDADO + 1, VEL_CARAVANA, True);
    n := n + 1;
  end;
end;

{ Todas las elegidas al mismo punto: el motor las acomoda alrededor. }
procedure MandarElegidas(x, y: Single);
var
  i: LongInt;
begin
  for i := 0 to NUM_UNIDADES - 1 do
    if fw_entity_has_tag(unidades[i].entidad, 'seleccionada') and not unidades[i].plantada then
      fw_agent_move_to(unidades[i].agente, x, y);
end;

procedure PlantarElegidas;
var
  i: LongInt;
begin
  for i := 0 to NUM_UNIDADES - 1 do
  begin
    if not fw_entity_has_tag(unidades[i].entidad, 'seleccionada') then
      Continue;
    unidades[i].plantada := not unidades[i].plantada;
    fw_agent_set_anchored(unidades[i].agente, unidades[i].plantada);
  end;
end;

{ Cuando llegaron todas, la caravana sale para el otro puente. }
procedure MoverCaravana;
var
  i: LongInt;
  llegaron: Boolean;
begin
  llegaron := True;
  for i := 0 to NUM_UNIDADES - 1 do
    if unidades[i].esCaravana and not fw_agent_arrived(unidades[i].agente) then
      llegaron := False;
  if not llegaron then
    Exit;
  destinoCaravana := 1 - destinoCaravana;
  for i := 0 to NUM_UNIDADES - 1 do
    if unidades[i].esCaravana then
      fw_agent_move_to(unidades[i].agente, CARAVANA_X[destinoCaravana],
                       CARAVANA_Y[destinoCaravana]);
end;

procedure PrepararCampo;
begin
  fw_grid_set_cell_size(campo, CASILLA, CASILLA);
  fw_grid_set_color(campo, '.', fw_rgb(78, 112, 64));
  fw_grid_set_color(campo, '~', fw_rgb(50, 92, 160));
  fw_grid_set_color(campo, '=', fw_rgb(130, 100, 70));
  fw_grid_set_color(campo, '#', fw_rgb(110, 108, 104));
end;

{ Un circulo por unidad con una raya hacia donde camina. }
procedure DibujarUnidades;
var
  i: LongInt;
  x, y, rumboX, rumboY: Single;
  color: FwColor;
begin
  for i := 0 to NUM_UNIDADES - 1 do
  begin
    x := fw_agent_x(unidades[i].agente);
    y := fw_agent_y(unidades[i].agente);
    color := fw_rgb(90, 140, 230);
    if unidades[i].esCaravana then
      color := fw_rgb(230, 200, 80);
    if unidades[i].plantada then
      color := fw_rgb(160, 110, 230);
    fw_fill_circle(x, y, unidades[i].radio, color);
    rumboX := fw_agent_vel_x(unidades[i].agente) * 0.15;
    rumboY := fw_agent_vel_y(unidades[i].agente) * 0.15;
    fw_draw_line(x, y, x + rumboX, y + rumboY, fw_rgb(20, 20, 30));
    if fw_entity_has_tag(unidades[i].entidad, 'seleccionada') then
      fw_draw_circle(x, y, unidades[i].radio + 2, fw_rgb(140, 255, 140));
  end;
end;

procedure DibujarInterfaz;
begin
  fw_draw_debug_text('Elegidas: ' + IntToStr(fw_select_count()), 6, 6, FW_WHITE);
  fw_draw_debug_text('Click: elegir  Der: mandar  G: plantar  D: radios', 6, 528,
                     fw_rgb(230, 230, 230));
end;

begin
  if not fw_init('40 - Unidades que se esquivan', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(960, 540, FW_SCALE_LETTERBOX);

  campo := fw_grid_load('assets/campo.txt');
  if campo = FW_NONE then
  begin
    WriteLn('Falta el mapa: ', fw_last_error());
    fw_shutdown();
    Halt(1);
  end;
  PrepararCampo;
  multitud := fw_crowd_create(campo, PISABLE);
  CrearUnidades;

  while fw_frame() do
  begin
    dt := fw_delta();

    { entrada }
    fw_select_update('unidad');
    if fw_was_mouse_pressed(FW_MOUSE_RIGHT) then
      MandarElegidas(fw_mouse_x(), fw_mouse_y());
    if fw_was_key_pressed(FW_KEY_G) then PlantarElegidas;
    if fw_was_key_pressed(FW_KEY_D) then verRadios := not verRadios;
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();

    { logica }
    MoverCaravana;
    fw_crowd_update(multitud, dt);

    { dibujo }
    fw_grid_draw(campo);
    DibujarUnidades;
    if verRadios then
      fw_crowd_draw_debug(multitud, fw_rgba(255, 255, 255, 160));
    fw_select_draw(fw_rgb(140, 255, 140));

    { interfaz }
    DibujarInterfaz;
  end;

  fw_shutdown();
end.
