{ Ejemplo 32 - Mapas grandes: 1024 x 1024 casillas (un millon)

    Click izquierdo    el viajero va hasta ahi (por el camino mas corto)
    Click derecho      arrastrar el mapa
    Flechas            mover la camara
    Minimapa           click para ir a ese lugar
    F1                 panel de depuracion: cuanto tarda cada parte del motor

  Con un mapa asi, buscar caminos con fw_grid_find_path tarda 10-40 ms (se
  nota). fw_grid_find_path_fast tarda 1-2 ms. Arriba se ve lo que tardo la
  ultima busqueda y cuanto lleva dibujar cada frame (fw_profile_*: medir
  partes propias; aparecen tambien en el panel de F1).

  Novedades: fw_grid_find_path_fast, fw_grid_prepare_paths,
  fw_profile_begin, fw_profile_end, fw_profile_ms, fw_profile_max_ms. }
program MapasGrandes;

uses SysUtils, fw;

const
  LADO      = 1024;        { columnas y filas }
  CASILLA   = 8;           { pixeles }
  PISABLE   = '.T';        { pradera y bosque }
  MAX_PASOS = 20000;
  VELOCIDAD = 40;          { casillas por segundo }
  VELOCIDAD_CAMARA = 600;  { pixeles por segundo }

var
  mapa: FwGrid;
  caminoCol, caminoFila: array[0..MAX_PASOS - 1] of LongInt;
  pasos: LongInt = 0;          { largo del camino actual }
  avance: Single = 0;          { por que paso va el viajero (con decimales) }
  col: LongInt = LADO div 2;
  fila: LongInt = LADO div 2;
  largo: LongInt = 0;          { pasos del ultimo camino buscado }
  busquedaMs: Double = 0;      { y lo que tardo en encontrarlo }
  camX, camY: Single;
  pasoCamara: Single;
  x, y: Single;
  texto: String;
  i: LongInt;

procedure IrA(destinoCol, destinoFila: LongInt);
var inicio: Double; k: LongInt;
begin
  inicio := fw_time();
  largo := fw_grid_find_path_fast(mapa, col, fila, destinoCol, destinoFila, PISABLE, True);
  busquedaMs := (fw_time() - inicio) * 1000;

  pasos := largo;
  if pasos > MAX_PASOS then
    pasos := MAX_PASOS;
  for k := 0 to pasos - 1 do
  begin
    caminoCol[k] := fw_path_col(k);
    caminoFila[k] := fw_path_row(k);
  end;
  avance := 0;
end;

procedure Caminar;
var paso: LongInt;
begin
  if pasos = 0 then Exit;
  avance := avance + VELOCIDAD * fw_delta();
  paso := Trunc(avance);
  if paso > pasos - 1 then
    paso := pasos - 1;
  col := caminoCol[paso];
  fila := caminoFila[paso];
  if paso = pasos - 1 then
    pasos := 0;                         { llego }
end;

begin
  if not fw_init('32 - Mapas grandes', 960, 540, 0) then
    Halt(1);

  mapa := fw_grid_create(LADO, LADO, Ord('.'));
  fw_grid_generate(mapa, 2024, 0.02, '~~~...TT^');
  fw_grid_fill_area(mapa, col - 2, fila - 2, 5, 5, Ord('.'));   { claro para arrancar }
  fw_grid_set_cell_size(mapa, CASILLA, CASILLA);
  fw_grid_set_color(mapa, '~', fw_rgb(50, 90, 170));
  fw_grid_set_color(mapa, '.', fw_rgb(110, 160, 80));
  fw_grid_set_color(mapa, 'T', fw_rgb(60, 120, 60));
  fw_grid_set_color(mapa, '^', fw_rgb(120, 110, 100));

  { Arma de una vez lo que usan las busquedas rapidas (si no, la primera
    que cruza el mapa tiene un tiron). Va mientras carga el nivel. }
  fw_grid_prepare_paths(mapa, PISABLE, True);

  fw_camera_set_bounds(0, 0, fw_grid_world_width(mapa), fw_grid_world_height(mapa));
  fw_camera_set(fw_grid_cell_x(mapa, col, fila), fw_grid_cell_y(mapa, col, fila), 1, 0);

  while fw_frame() do
  begin
    { camara }
    fw_camera_drag(FW_MOUSE_RIGHT);
    camX := fw_camera_x();
    camY := fw_camera_y();
    pasoCamara := VELOCIDAD_CAMARA * fw_delta();
    if fw_is_key_down(FW_KEY_LEFT)  then camX := camX - pasoCamara;
    if fw_is_key_down(FW_KEY_RIGHT) then camX := camX + pasoCamara;
    if fw_is_key_down(FW_KEY_UP)    then camY := camY - pasoCamara;
    if fw_is_key_down(FW_KEY_DOWN)  then camY := camY + pasoCamara;
    if fw_minimap_is_hovered() and fw_is_mouse_down(FW_MOUSE_LEFT) then
    begin
      camX := fw_minimap_mouse_x();
      camY := fw_minimap_mouse_y();
    end;
    fw_camera_set(camX, camY, 1, 0);

    { viajero (un click sobre el minimapa es para la camara, no para ir) }
    if fw_was_mouse_pressed(FW_MOUSE_LEFT) and not fw_minimap_is_hovered() then
      IrA(fw_grid_mouse_col(mapa), fw_grid_mouse_row(mapa));
    Caminar;
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();

    { mundo: solo se dibujan las casillas que se ven }
    fw_profile_begin('dibujo');
    fw_clear(fw_rgb(0, 0, 0));
    fw_grid_draw(mapa);
    for i := Trunc(avance) to pasos - 1 do
      fw_grid_draw_cell(mapa, caminoCol[i], caminoFila[i], fw_rgba(255, 255, 255, 120), True);
    x := fw_grid_cell_x(mapa, col, fila);
    y := fw_grid_cell_y(mapa, col, fila);
    fw_fill_circle(x, y, 6, fw_rgb(255, 220, 60));

    { interfaz, en coordenadas de pantalla }
    fw_camera_reset();
    fw_minimap_draw(mapa, 0, 960 - 168, 540 - 168, 160, 160);
    fw_profile_end();
    texto := 'Mapa de 1024x1024.  Ultimo camino: ' + IntToStr(largo) +
             ' pasos, buscado en ' + FormatFloat('0.00', busquedaMs) + ' ms';
    fw_draw_debug_text(texto, 8, 8, FW_WHITE);
    texto := 'Dibujar: ' + FormatFloat('0.00', fw_profile_ms('dibujo')) +
             ' ms por frame (el peor: ' + FormatFloat('0.00', fw_profile_max_ms('dibujo')) + ' ms)';
    fw_draw_debug_text(texto, 8, 22, FW_WHITE);
    texto := 'Click: ir   Click derecho: arrastrar   F1: tiempos del motor';
    fw_draw_debug_text(texto, 8, 36, FW_WHITE);
  end;

  fw_shutdown();
end.
