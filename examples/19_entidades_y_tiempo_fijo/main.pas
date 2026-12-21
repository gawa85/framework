{ Ejemplo 19 - Entidades, busqueda por zona y tiempo fijo (estilo estrategia)

  150 unidades en un campo grande: se eligen con un recuadro y se mandan a
  un lugar, donde forman un cuadrado sin pisarse.

    Arrastrar (izq)     elegir unidades con un recuadro
    Click derecho       las elegidas van ahi, en formacion
    Flechas / borde     mover la camara (el mouse en el borde de la pantalla)
    F1                  panel de depuracion

  Cada unidad es una ENTIDAD con la etiqueta "unidad" y valores con nombre
  ("destino_x", "destino_y"). Buscarlas por zona es rapido aunque haya miles
  (fw_entity_query_rect / _radius usan una grilla espacial). La logica corre
  a 30 pasos fijos por segundo: la partida es la misma en cualquier PC, y el
  dibujo se suaviza con fw_entity_render_x/y.

  Novedades: fw_entity_*, fw_set_fixed_step, fw_fixed_update, fw_fixed_delta. }
program EntidadesYTiempoFijo;

uses SysUtils, Math, fw;

const
  ANCHO_MUNDO       = 1600;
  ALTO_MUNDO        = 1000;
  ANCHO_PANTALLA    = 480;       { tamano logico }
  ALTO_PANTALLA     = 270;
  UNIDADES          = 150;
  LADO_UNIDAD       = 8;         { pixeles }
  SEPARACION        = 3;         { pixeles entre unidades en formacion }
  VELOCIDAD         = 70;        { pixeles por segundo }
  VELOCIDAD_CAMARA  = 300;       { pixeles por segundo }
  BORDE             = 6;         { pixeles: el mouse ahi mueve la camara }
  PASOS_POR_SEGUNDO = 30;        { de la logica }

var
  camaraX: Single = 300;
  camaraY: Single = 250;
  arrastrando: Boolean = False;  { se esta dibujando el recuadro }
  recuadroX: Single = 0;         { esquina donde empezo el recuadro }
  recuadroY: Single = 0;
  pantallaX, pantallaY, mouseX, mouseY: Single;
  e: FwEntity;

procedure CrearUnidades;
var
  i: LongInt;
  x, y: Single;
  unidad: FwEntity;
begin
  for i := 1 to UNIDADES do
  begin
    x := fw_random_float(100, 500);
    y := fw_random_float(100, 400);
    unidad := fw_entity_create(x, y, LADO_UNIDAD, LADO_UNIDAD);
    fw_entity_add_tag(unidad, 'unidad');
    fw_entity_set(unidad, 'destino_x', fw_entity_x(unidad));
    fw_entity_set(unidad, 'destino_y', fw_entity_y(unidad));
  end;
end;

{ La camara va en tiempo real, no en pasos fijos. }
procedure MoverCamara(pantallaX, pantallaY: Single);
var
  enBordeIzquierdo, enBordeDerecho, enBordeDeArriba, enBordeDeAbajo: Boolean;
  avance: Single;
begin
  enBordeIzquierdo := pantallaX < BORDE;
  enBordeDerecho := pantallaX > ANCHO_PANTALLA - BORDE;
  enBordeDeArriba := pantallaY < BORDE;
  enBordeDeAbajo := pantallaY > ALTO_PANTALLA - BORDE;

  avance := VELOCIDAD_CAMARA * fw_delta();
  if fw_is_key_down(FW_KEY_LEFT) or enBordeIzquierdo then camaraX := camaraX - avance;
  if fw_is_key_down(FW_KEY_RIGHT) or enBordeDerecho then camaraX := camaraX + avance;
  if fw_is_key_down(FW_KEY_UP) or enBordeDeArriba then camaraY := camaraY - avance;
  if fw_is_key_down(FW_KEY_DOWN) or enBordeDeAbajo then camaraY := camaraY + avance;

  { que no se vea afuera del mundo }
  camaraX := fw_clamp(camaraX, ANCHO_PANTALLA / 2, ANCHO_MUNDO - ANCHO_PANTALLA / 2);
  camaraY := fw_clamp(camaraY, ALTO_PANTALLA / 2, ALTO_MUNDO - ALTO_PANTALLA / 2);
  fw_camera_set(camaraX, camaraY, 1, 0);
end;

procedure DeseleccionarTodas;
var e: FwEntity;
begin
  e := fw_entity_next(0, 'seleccionada');
  while e <> FW_NONE do
  begin
    fw_entity_remove_tag(e, 'seleccionada');
    e := fw_entity_next(e, 'seleccionada');
  end;
end;

{ Al soltar el boton, quedan elegidas las unidades dentro del recuadro. }
procedure Seleccionar(mouseX, mouseY: Single);
var
  ancho, alto: Single;
  encontradas, i: LongInt;
begin
  if fw_was_mouse_pressed(FW_MOUSE_LEFT) then
  begin
    arrastrando := True;
    recuadroX := mouseX;
    recuadroY := mouseY;
  end;
  if arrastrando and fw_was_mouse_released(FW_MOUSE_LEFT) then
  begin
    arrastrando := False;
    DeseleccionarTodas;
    ancho := mouseX - recuadroX;
    alto := mouseY - recuadroY;
    encontradas := fw_entity_query_rect(recuadroX, recuadroY, ancho, alto, 'unidad');
    for i := 0 to encontradas - 1 do
      fw_entity_add_tag(fw_entity_query_result(i), 'seleccionada');
  end;
end;

{ Cada elegida recibe un lugar en un cuadrado centrado en el destino. }
procedure DarOrden(destinoX, destinoY: Single);
var
  total, porFila, i, columna, fila: LongInt;
  e: FwEntity;
begin
  total := fw_entity_count('seleccionada');
  porFila := Max(1, Ceil(Sqrt(total)));
  i := 0;
  e := fw_entity_next(0, 'seleccionada');
  while e <> FW_NONE do
  begin
    columna := i mod porFila - porFila div 2;
    fila := i div porFila - porFila div 2;
    fw_entity_set(e, 'destino_x', destinoX + columna * (LADO_UNIDAD + SEPARACION));
    fw_entity_set(e, 'destino_y', destinoY + fila * (LADO_UNIDAD + SEPARACION));
    Inc(i);
    e := fw_entity_next(e, 'seleccionada');
  end;
end;

procedure MoverUnidad(unidad: FwEntity; dt: Single);
var
  x, y, destinoX, destinoY, distancia, avance: Single;
  centroX, centroY, vecinaX, vecinaY, separacion, empuje: Single;
  vecinas, i: LongInt;
  vecina: FwEntity;
begin
  x := fw_entity_x(unidad);
  y := fw_entity_y(unidad);

  { ir hacia el destino }
  destinoX := fw_entity_get(unidad, 'destino_x');
  destinoY := fw_entity_get(unidad, 'destino_y');
  distancia := fw_distance(x, y, destinoX, destinoY);
  if distancia > 1 then
  begin
    avance := Min(VELOCIDAD * dt, distancia);    { sin pasarse }
    x := x + (destinoX - x) / distancia * avance;
    y := y + (destinoY - y) / distancia * avance;
  end;

  { separarse de las vecinas (sin esto se apilan todas en un punto) }
  centroX := x + LADO_UNIDAD / 2;
  centroY := y + LADO_UNIDAD / 2;
  vecinas := fw_entity_query_radius(centroX, centroY, LADO_UNIDAD + 1, 'unidad');
  for i := 0 to vecinas - 1 do
  begin
    vecina := fw_entity_query_result(i);
    if vecina = unidad then Continue;
    vecinaX := fw_entity_x(vecina);
    vecinaY := fw_entity_y(vecina);
    separacion := fw_distance(x, y, vecinaX, vecinaY);
    if separacion < 0.01 then
    begin
      { justo encima: no hay hacia donde empujar, se corre al azar }
      x := x + fw_random_float(-1, 1);
      Continue;
    end;
    empuje := (LADO_UNIDAD + 1 - separacion) * 0.25;
    if empuje > 0 then
    begin
      x := x + (x - vecinaX) / separacion * empuje;
      y := y + (y - vecinaY) / separacion * empuje;
    end;
  end;

  x := fw_clamp(x, 0, ANCHO_MUNDO - LADO_UNIDAD);
  y := fw_clamp(y, 0, ALTO_MUNDO - LADO_UNIDAD);
  fw_entity_set_position(unidad, x, y);
end;

{ Se dibuja entre el paso anterior y el actual, para que no salte. }
procedure DibujarUnidades;
var
  e: FwEntity;
  x, y: Single;
begin
  e := fw_entity_next(0, 'unidad');
  while e <> FW_NONE do
  begin
    x := fw_entity_render_x(e);
    y := fw_entity_render_y(e);
    fw_fill_rect(x, y, LADO_UNIDAD, LADO_UNIDAD, fw_rgb(90, 170, 240));
    if fw_entity_has_tag(e, 'seleccionada') then
      fw_draw_rect(x - 1, y - 1, LADO_UNIDAD + 2, LADO_UNIDAD + 2, fw_rgb(120, 255, 120));
    e := fw_entity_next(e, 'unidad');
  end;
end;

procedure DibujarRecuadro(mouseX, mouseY: Single);
var x, y, ancho, alto: Single;
begin
  x := Min(recuadroX, mouseX);
  y := Min(recuadroY, mouseY);
  ancho := Abs(mouseX - recuadroX);
  alto := Abs(mouseY - recuadroY);
  fw_draw_rect(x, y, ancho, alto, fw_rgb(120, 255, 120));
end;

procedure DibujarInterfaz;
var seleccionadas, unidades: LongInt;
begin
  seleccionadas := fw_entity_count('seleccionada');
  unidades := fw_entity_count('unidad');
  fw_draw_debug_text(Format('Seleccionadas %d/%d   paso %d',
                     [seleccionadas, unidades, fw_fixed_tick()]), 4, 4, FW_WHITE);
  fw_draw_debug_text('Izq: seleccionar  Der: mover  Borde: camara  F1', 4, 260,
                     fw_rgb(200, 220, 200));
end;

begin
  if not fw_init('19 - Entidades y tiempo fijo', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(ANCHO_PANTALLA, ALTO_PANTALLA, FW_SCALE_LETTERBOX);
  fw_set_clear_color(fw_rgb(34, 52, 36));
  fw_set_fixed_step(PASOS_POR_SEGUNDO);
  fw_entity_set_cell_size(32);                { la grilla que acelera las busquedas }

  CrearUnidades;
  fw_camera_set_bounds(0, 0, ANCHO_MUNDO, ALTO_MUNDO);

  while fw_frame() do
  begin
    { entrada }
    pantallaX := fw_mouse_x();
    pantallaY := fw_mouse_y();
    MoverCamara(pantallaX, pantallaY);
    mouseX := fw_screen_to_world_x(pantallaX, pantallaY);
    mouseY := fw_screen_to_world_y(pantallaX, pantallaY);
    Seleccionar(mouseX, mouseY);
    if fw_was_mouse_pressed(FW_MOUSE_RIGHT) then DarOrden(mouseX, mouseY);

    { logica: en pasos fijos, 0, 1 o varios por frame }
    while fw_fixed_update() do
    begin
      e := fw_entity_next(0, 'unidad');
      while e <> FW_NONE do
      begin
        MoverUnidad(e, fw_fixed_delta());
        e := fw_entity_next(e, 'unidad');
      end;
    end;

    { dibujo }
    DibujarUnidades;
    if arrastrando then
      DibujarRecuadro(mouseX, mouseY);
    fw_draw_rect(0, 0, ANCHO_MUNDO, ALTO_MUNDO, fw_rgb(80, 110, 80));

    { interfaz, en coordenadas de pantalla }
    fw_camera_reset();
    DibujarInterfaz;
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
  end;

  fw_shutdown();
end.
