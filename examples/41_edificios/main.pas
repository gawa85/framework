{ Ejemplo 41 - Edificios y produccion

  Una base: se colocan edificios en el campo y cada uno hace lo suyo. Las
  minas dan oro, el cuartel entrena soldados y la fabrica arma tanques.
  Las unidades salen por la puerta y se acomodan solas.

    1 / 2 / 3       colocar cuartel / mina / fabrica
    Click           colocar (o elegir un edificio)
    Click derecho   dejar de colocar
    E               entrenar (en el edificio elegido)
    X               cancelar el ultimo de la cola (devuelve el oro)
    Esc             salir

  El motor lleva el oro, que se puede hacer y por que no, y las colas
  (fw_production); la vista previa en verde o rojo (fw_grid_draw_footprint);
  y que las unidades que quedan debajo de un edificio nuevo salgan y las
  que caminaban lo rodeen (fw_crowd se entera solo de que el mapa cambio).

  Novedades: fw_production_create, fw_production_set_resource,
  fw_production_resource, fw_production_add_resource, fw_production_define,
  fw_production_require, fw_production_unlock, fw_production_unlocked,
  fw_production_can_build, fw_production_missing, fw_production_cost,
  fw_production_pay, fw_production_enqueue, fw_production_cancel,
  fw_production_update, fw_production_poll, fw_production_poll_queue,
  fw_production_progress, fw_production_queue_count, fw_grid_draw_footprint,
  fw_crowd_find_spot, fw_crowd_spot_x, fw_crowd_spot_y. }
program EdificiosYProduccion;

uses SysUtils, fw;

const
  CASILLA       = 16;      { pixeles }
  COLUMNAS      = 60;
  FILAS         = 30;
  MAX_EDIFICIOS = 40;
  MAX_UNIDADES  = 200;
  ORO_POR_MINA  = 4;       { por segundo }
  RADIO_UNIDAD  = 5;

type
  TTipoEdificio = record
    nombre: String;
    letra: Char;                     { como queda en el mapa }
    ancho, alto: LongInt;            { en casillas }
    costo: String;
    produce: String;                 { '' si no entrena nada }
  end;

  TEdificio = record
    col, fila: LongInt;
    tipo: LongInt;                   { indice en TIPOS }
  end;

const
  TIPOS: array[0..2] of TTipoEdificio = (
    (nombre: 'cuartel'; letra: 'C'; ancho: 3; alto: 3; costo: 'oro:150'; produce: 'soldado'),
    (nombre: 'mina';    letra: 'M'; ancho: 2; alto: 2; costo: 'oro:100'; produce: ''),
    (nombre: 'fabrica'; letra: 'F'; ancho: 4; alto: 3; costo: 'oro:300'; produce: 'tanque'));

var
  campo: FwGrid;
  multitud: FwCrowd;
  produccion: FwProduction;
  edificios: array[0..MAX_EDIFICIOS - 1] of TEdificio;
  numEdificios: LongInt = 0;
  unidades: array[0..MAX_UNIDADES - 1] of FwAgent;
  radios: array[0..MAX_UNIDADES - 1] of Single;
  numUnidades: LongInt = 0;
  colocando: LongInt = -1;           { tipo que se esta colocando, -1 = ninguno }
  elegido: LongInt = -1;             { edificio elegido, -1 = ninguno }
  aviso: String = '';                { por que no se pudo }
  dt: Single;
  i: LongInt;

procedure PrepararProduccion;
var
  i: LongInt;
begin
  produccion := fw_production_create(0);
  fw_production_set_resource(produccion, 'oro', 600);
  for i := 0 to 2 do
    fw_production_define(produccion, TIPOS[i].nombre, 0, TIPOS[i].costo);
  fw_production_require(produccion, 'fabrica', 'cuartel,mina');
  fw_production_define(produccion, 'soldado', 3, 'oro:50');
  fw_production_define(produccion, 'tanque', 6, 'oro:150');
end;

procedure PrepararCampo;
begin
  campo := fw_grid_create(COLUMNAS, FILAS, Ord('.'));
  fw_grid_set_cell_size(campo, CASILLA, CASILLA);
  fw_grid_set_color(campo, '.', fw_rgb(84, 116, 66));
  fw_grid_set_color(campo, 'C', fw_rgb(150, 90, 70));
  fw_grid_set_color(campo, 'M', fw_rgb(200, 170, 60));
  fw_grid_set_color(campo, 'F', fw_rgb(110, 110, 130));
  multitud := fw_crowd_create(campo, '.');
end;

{ La esquina del edificio queda centrada en el mouse }
function ColColocar: LongInt;
begin
  Result := fw_grid_mouse_col(campo) - TIPOS[colocando].ancho div 2;
end;

function FilaColocar: LongInt;
begin
  Result := fw_grid_mouse_row(campo) - TIPOS[colocando].alto div 2;
end;

procedure Construir(numeroTipo, col, fila: LongInt);
begin
  if numEdificios = MAX_EDIFICIOS then
    Exit;
  with TIPOS[numeroTipo] do
  begin
    if not fw_grid_area_is(campo, col, fila, ancho, alto, '.') then
      Exit;
    if not fw_production_can_build(produccion, nombre) then
    begin
      aviso := nombre + ': ' + fw_production_missing(produccion, nombre);
      Exit;
    end;
    fw_production_pay(produccion, fw_production_cost(produccion, nombre));
    fw_grid_fill_area(campo, col, fila, ancho, alto, Ord(letra));
    fw_production_unlock(produccion, nombre);   { habilita lo que lo requiere }
  end;
  edificios[numEdificios].col := col;
  edificios[numEdificios].fila := fila;
  edificios[numEdificios].tipo := numeroTipo;
  numEdificios := numEdificios + 1;
  aviso := '';
end;

function EdificioBajoElMouse: LongInt;
var
  i, col, fila: LongInt;
  tipo: TTipoEdificio;
  dentroCol, dentroFila: Boolean;
begin
  col := fw_grid_mouse_col(campo);
  fila := fw_grid_mouse_row(campo);
  for i := 0 to numEdificios - 1 do
  begin
    tipo := TIPOS[edificios[i].tipo];
    dentroCol := (col >= edificios[i].col) and (col < edificios[i].col + tipo.ancho);
    dentroFila := (fila >= edificios[i].fila) and (fila < edificios[i].fila + tipo.alto);
    if dentroCol and dentroFila then
      Exit(i);
  end;
  Result := -1;
end;

{ La cola de cada edificio es su numero }
procedure Entrenar;
var
  unidad: String;
begin
  if elegido < 0 then
    Exit;
  unidad := TIPOS[edificios[elegido].tipo].produce;
  if unidad = '' then
    Exit;
  if not fw_production_enqueue(produccion, elegido, unidad) then
    aviso := unidad + ': ' + fw_production_missing(produccion, unidad);
end;

procedure Cancelar;
var
  cuantos: LongInt;
begin
  if elegido < 0 then
    Exit;
  cuantos := fw_production_queue_count(produccion, elegido);
  if cuantos > 0 then
    fw_production_cancel(produccion, elegido, cuantos - 1);
end;

{ Sale por la puerta (abajo al medio) al lugar libre mas cercano y camina
  un poco para no tapar la salida. }
procedure SacarUnidad(numeroEdificio: LongInt; const nombre: String);
var
  puertaX, puertaY, salidaX, salidaY, radio, velocidad: Single;
  unidad: FwAgent;
begin
  if numUnidades = MAX_UNIDADES then
    Exit;
  with edificios[numeroEdificio] do
  begin
    puertaX := col * CASILLA + TIPOS[tipo].ancho * CASILLA / 2;
    puertaY := (fila + TIPOS[tipo].alto) * CASILLA + RADIO_UNIDAD + 1;
  end;
  radio := RADIO_UNIDAD;
  velocidad := 60;
  if nombre[1] = 't' then
  begin
    radio := 8;
    velocidad := 40;
  end;
  if not fw_crowd_find_spot(multitud, puertaX, puertaY, radio) then
    Exit;
  salidaX := fw_crowd_spot_x();
  salidaY := fw_crowd_spot_y();
  unidad := fw_agent_create(multitud, salidaX, salidaY, radio, velocidad);
  fw_agent_move_to(unidad, puertaX, puertaY + 3 * CASILLA);
  unidades[numUnidades] := unidad;
  radios[numUnidades] := radio;
  numUnidades := numUnidades + 1;
end;

procedure Producir(dt: Single);
var
  minas: LongInt;
  hecho: String;
begin
  minas := fw_production_unlocked(produccion, 'mina');
  fw_production_add_resource(produccion, 'oro', minas * ORO_POR_MINA * dt);
  fw_production_update(produccion, dt);
  hecho := fw_production_poll(produccion);
  while hecho <> '' do
  begin
    SacarUnidad(fw_production_poll_queue(produccion), hecho);
    hecho := fw_production_poll(produccion);
  end;
end;

procedure DibujarEdificios;
var
  i: LongInt;
  x, y, ancho, alto, progreso: Single;
  borde: FwColor;
begin
  for i := 0 to numEdificios - 1 do
  begin
    x := edificios[i].col * CASILLA;
    y := edificios[i].fila * CASILLA;
    ancho := TIPOS[edificios[i].tipo].ancho * CASILLA;
    alto := TIPOS[edificios[i].tipo].alto * CASILLA;
    borde := fw_rgb(30, 30, 30);
    if i = elegido then
      borde := fw_rgb(140, 255, 140);
    fw_draw_rect(x, y, ancho, alto, borde);
    fw_draw_debug_text(TIPOS[edificios[i].tipo].nombre, x + 3, y + 3, FW_WHITE);
    if fw_production_queue_count(produccion, i) > 0 then   { barra de progreso }
    begin
      progreso := fw_production_progress(produccion, i);
      fw_fill_rect(x + 2, y + alto - 6, (ancho - 4) * progreso, 4, fw_rgb(120, 230, 120));
      fw_draw_debug_text(IntToStr(fw_production_queue_count(produccion, i)), x + ancho - 10, y + 3,
                         fw_rgb(255, 230, 120));
    end;
  end;
end;

procedure DibujarUnidades;
var
  i: LongInt;
begin
  for i := 0 to numUnidades - 1 do
    fw_fill_circle(fw_agent_x(unidades[i]), fw_agent_y(unidades[i]), radios[i],
                   fw_rgb(90, 140, 230));
end;

procedure DibujarInterfaz;
var
  texto: String;
begin
  fw_fill_rect(0, 480, 960, 60, fw_rgb(30, 30, 36));
  texto := Format('Oro: %d   Minas: %d   Unidades: %d',
                  [Trunc(fw_production_resource(produccion, 'oro')),
                   fw_production_unlocked(produccion, 'mina'), numUnidades]);
  fw_draw_debug_text(texto, 8, 488, fw_rgb(255, 230, 120));
  fw_draw_debug_text('1 cuartel 150  2 mina 100  3 fabrica 300  E entrenar  X cancelar',
                     8, 504, FW_WHITE);
  fw_draw_debug_text(aviso, 8, 520, fw_rgb(255, 140, 120));
end;

begin
  if not fw_init('41 - Edificios y produccion', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(960, 540, FW_SCALE_LETTERBOX);
  PrepararProduccion;
  PrepararCampo;
  Construir(0, 10, 8);                 { un cuartel y una mina para empezar }
  Construir(1, 20, 8);

  while fw_frame() do
  begin
    dt := fw_delta();

    { entrada }
    for i := 0 to 2 do
      if fw_was_key_pressed(FW_KEY_1 + i) then
        colocando := i;
    if fw_was_mouse_pressed(FW_MOUSE_RIGHT) then colocando := -1;
    if fw_was_key_pressed(FW_KEY_E) then Entrenar;
    if fw_was_key_pressed(FW_KEY_X) then Cancelar;
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
    if fw_was_mouse_pressed(FW_MOUSE_LEFT) then
    begin
      if colocando >= 0 then
        Construir(colocando, ColColocar, FilaColocar)
      else
        elegido := EdificioBajoElMouse;
    end;

    { logica }
    Producir(dt);
    fw_crowd_update(multitud, dt);

    { dibujo }
    fw_grid_draw(campo);
    DibujarEdificios;
    DibujarUnidades;
    if colocando >= 0 then
      fw_grid_draw_footprint(campo, ColColocar, FilaColocar, TIPOS[colocando].ancho,
                             TIPOS[colocando].alto, '.', fw_rgba(80, 255, 80, 110),
                             fw_rgba(255, 60, 60, 130));

    { interfaz }
    DibujarInterfaz;
  end;

  fw_shutdown();
end.
