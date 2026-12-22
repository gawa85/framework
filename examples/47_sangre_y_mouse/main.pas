{ Ejemplo 47 - Sangre que queda y acciones con el mouse
  
  Un patio de practica: cada golpe deja su marca en el piso y nunca se
  borra (fw_decal): manchas de pixeles, cuerpos tirados, y sangre en la
  columna (una mancha suelta dibujada encima de ella). Todo se maneja con
  el mouse, con acciones que saben de tiempos: tocar, mantener, doble click,
  click con Shift, la rueda y el boton del costado.
  
    WASD             mover al caballero
    Click corto      cortar donde apunta el mouse
    Mantener click   golpe cargado (al medio segundo)
    Doble click      rodar hacia el mouse
    Shift + click    salpicar alrededor
    Click derecho    marca en la columna o un cuerpo en el piso
    Rueda            cambiar que se pinta: sangre, barro o ceniza
    Boton atras / C  limpiar todo
    Esc              salir
  
  Arte: 0x72, "16x16 DungeonTileset II" (CC0).
  
  Novedades: fw_decal_setup, fw_decal_splat, fw_decal_stamp, fw_decal_draw,
  fw_decal_make, fw_decal_clear, fw_decal_count, fw_action_bind_wheel,
  fw_action_bind_mouse_mod, fw_action_tapped, fw_action_held,
  fw_action_held_time, fw_action_double, FW_MOUSE_X1. }
program SangreYMouse;

uses Math, SysUtils, fw;

const
  ANCHO_PANTALLA  = 320;
  ALTO_PANTALLA   = 180;
  ZOOM_VENTANA    = 4;
  BALDOSA         = 16;
  VELOCIDAD       = 60;      { pixeles por segundo }
  VELOCIDAD_RODAR = 260;
  TIEMPO_RODAR    = 0.18;
  TOQUE_CORTO     = 0.25;    { segundos: si se suelta antes, es un corte }
  CARGA           = 0.5;     { segundos manteniendo para el golpe cargado }
  DOBLE_CLICK     = 0.3;

  { La columna: un rectangulo de piedra donde tambien queda sangre }
  COLUMNA_X     = 220;
  COLUMNA_Y     = 50;
  COLUMNA_ANCHO = 20;
  COLUMNA_ALTO  = 48;
  MAX_MARCAS    = 24;

  NOMBRES: array[0..2] of string = ('sangre', 'barro', 'ceniza');

var
  colores: array[0..2] of FwColor;
  hojaCaballero: FwTexture;
  caballero: FwAnimator;
  caballeroX: Single = 100;
  caballeroY: Single = 110;
  rodarX, rodarY, rodarTiempo: Single;
  pintura: LongInt = 0;              { 0 sangre, 1 barro, 2 ceniza }
  manchaColumna: FwTexture;
  marcasX, marcasY: array[0..MAX_MARCAS - 1] of Single;
  marcas: LongInt = 0;
  dt: Single;

procedure AsignarAcciones;
begin
  fw_action_bind_mouse('atacar', FW_MOUSE_LEFT);
  fw_action_bind_mouse_mod('salpicar', FW_MOUSE_LEFT, FW_KEY_LSHIFT);
  fw_action_bind_mouse('marcar', FW_MOUSE_RIGHT);
  fw_action_bind_wheel('pintura_siguiente', 1);
  fw_action_bind_wheel('pintura_anterior', -1);
  fw_action_bind_mouse('limpiar', FW_MOUSE_X1);
  fw_action_bind_key('limpiar', FW_KEY_C);
end;

function SobreLaColumna(x, y: Single): Boolean;
begin
  Result := (x >= COLUMNA_X) and (x < COLUMNA_X + COLUMNA_ANCHO) and
            (y >= COLUMNA_Y) and (y < COLUMNA_Y + COLUMNA_ALTO);
end;

{ Cada accion del mouse deja una marca distinta }
procedure UsarElMouse;
var
  x, y, angulo: Single;
  color: FwColor;
  i: LongInt;
begin
  x := fw_mouse_x();
  y := fw_mouse_y();
  color := colores[pintura];

  if fw_action_tapped('atacar', TOQUE_CORTO) then
    fw_decal_splat(x, y, 3, color);
  if fw_action_held('atacar', CARGA) then
  begin
    fw_decal_splat(x, y, 8, color);
    fw_camera_shake(3, 0.2);
  end;
  if fw_action_double('atacar', DOBLE_CLICK) then
  begin
    angulo := Round(fw_angle_to(caballeroX, caballeroY, x, y));   { grados enteros }
    rodarX := fw_dir_x(angulo);
    rodarY := fw_dir_y(angulo);
    rodarTiempo := TIEMPO_RODAR;
  end;
  if fw_action_pressed('salpicar') then
    for i := 0 to 5 do
      fw_decal_splat(x + fw_dir_x(i * 60.0) * 14, y + fw_dir_y(i * 60.0) * 14, 2, color);
  if fw_action_pressed('marcar') then
  begin
    if SobreLaColumna(x, y) and (marcas < MAX_MARCAS) then
    begin
      marcasX[marcas] := x;
      marcasY[marcas] := y;
      Inc(marcas);
    end
    else if not SobreLaColumna(x, y) then
      { un cuerpo tirado: el cuadro del caballero, girado y oscuro }
      fw_decal_stamp(hojaCaballero, 0, 0, 16, 28, x, y, 90, fw_rgb(70, 60, 60));
  end;
  if fw_action_pressed('pintura_siguiente') then pintura := (pintura + 1) mod 3;
  if fw_action_pressed('pintura_anterior') then pintura := (pintura + 2) mod 3;
  if fw_action_pressed('limpiar') then
  begin
    fw_decal_clear();
    marcas := 0;
  end;
end;

procedure MoverCaballero(dt: Single);
begin
  if rodarTiempo > 0 then
  begin
    rodarTiempo := rodarTiempo - dt;
    caballeroX := caballeroX + rodarX * VELOCIDAD_RODAR * dt;
    caballeroY := caballeroY + rodarY * VELOCIDAD_RODAR * dt;
  end
  else
  begin
    caballeroX := caballeroX + fw_axis_x() * VELOCIDAD * dt;
    caballeroY := caballeroY + fw_axis_y() * VELOCIDAD * dt;
  end;
  caballeroX := fw_clamp(caballeroX, BALDOSA, ANCHO_PANTALLA - BALDOSA);
  caballeroY := fw_clamp(caballeroY, BALDOSA * 2, ALTO_PANTALLA - BALDOSA);
  if (fw_axis_x() <> 0) or (fw_axis_y() <> 0) then
    fw_anim_play(caballero, 'correr')
  else
    fw_anim_play(caballero, 'quieto');
end;

procedure DibujarPiso;
var
  fila, col: LongInt;
  color: FwColor;
begin
  for fila := 0 to ALTO_PANTALLA div BALDOSA do
    for col := 0 to ANCHO_PANTALLA div BALDOSA - 1 do
    begin
      if (col + fila) mod 2 = 1 then
        color := fw_rgb(70, 64, 56)
      else
        color := fw_rgb(62, 56, 50);
      fw_fill_rect(col * BALDOSA, fila * BALDOSA, BALDOSA - 1, BALDOSA - 1, color);
    end;
end;

{ La columna y la sangre pegada en ella }
procedure DibujarColumna;
var
  lado: Single;
  i: LongInt;
begin
  fw_fill_rect(COLUMNA_X, COLUMNA_Y, COLUMNA_ANCHO, COLUMNA_ALTO, fw_rgb(96, 90, 84));
  fw_fill_rect(COLUMNA_X, COLUMNA_Y, 3, COLUMNA_ALTO, fw_rgb(120, 112, 104));
  fw_fill_rect(COLUMNA_X - 2, COLUMNA_Y + COLUMNA_ALTO - 4, COLUMNA_ANCHO + 4, 4, fw_rgb(80, 74, 70));
  lado := fw_texture_width(manchaColumna);
  fw_clip_set(COLUMNA_X, COLUMNA_Y, COLUMNA_ANCHO, COLUMNA_ALTO);   { no se sale de la piedra }
  for i := 0 to marcas - 1 do
    fw_draw_texture(manchaColumna, marcasX[i] - lado / 2, marcasY[i] - lado / 2);
  fw_clip_reset();
end;

procedure DibujarInterfaz;
var
  carga: Single;
begin
  fw_draw_debug_text(PChar(Format('pintura: %s (rueda)   marcas: %d',
                     [NOMBRES[pintura], fw_decal_count()])), 4, 4, FW_WHITE);
  carga := fw_action_held_time('atacar') / CARGA;
  if carga > 0 then
  begin
    fw_fill_rect(fw_mouse_x() - 8, fw_mouse_y() + 8, 16, 2, fw_rgb(40, 30, 30));
    fw_fill_rect(fw_mouse_x() - 8, fw_mouse_y() + 8, Floor(16 * fw_clamp(carga, 0, 1)), 2,
                 fw_rgb(220, 60, 50));
  end;
  fw_draw_debug_text('corto/mantener/doble  shift  derecho  C', 4, ALTO_PANTALLA - 12,
                     fw_rgb(170, 170, 180));
end;

begin
  if not fw_init('47 - Sangre y mouse', ANCHO_PANTALLA * ZOOM_VENTANA,
                 ALTO_PANTALLA * ZOOM_VENTANA, 0) then
    Halt(1);
  fw_set_logical_size(ANCHO_PANTALLA, ALTO_PANTALLA, FW_SCALE_PIXEL);
  colores[0] := fw_rgba(110, 8, 12, 230);
  colores[1] := fw_rgba(60, 42, 24, 220);
  colores[2] := fw_rgba(40, 40, 44, 200);
  hojaCaballero := fw_texture_load('assets/caballero.png');
  caballero := fw_anim_create(hojaCaballero, 16, 28);
  fw_anim_add(caballero, 'quieto', 0, 4, 6, True);
  fw_anim_add(caballero, 'correr', 4, 4, 12, True);
  fw_anim_set_origin(caballero, 8, 28);
  fw_decal_setup(0, 0, ANCHO_PANTALLA, ALTO_PANTALLA);
  manchaColumna := fw_decal_make(4, fw_rgba(100, 6, 10, 235));
  AsignarAcciones;
  fw_post_set_vignette(0.8, fw_rgb(8, 2, 4));

  while fw_frame() do
  begin
    dt := fw_delta();

    { entrada }
    if fw_was_key_pressed(FW_KEY_ESCAPE) then
      fw_quit();
    UsarElMouse;

    { logica }
    MoverCaballero(dt);

    { dibujo }
    fw_clear(FW_BLACK);
    DibujarPiso;
    fw_decal_draw();                { todas las marcas: una sola textura }
    DibujarColumna;
    fw_anim_draw(caballero, Round(caballeroX), Round(caballeroY), FW_FLIP_NONE);
    fw_post_draw();

    { interfaz }
    DibujarInterfaz;
  end;

  fw_shutdown();
end.
