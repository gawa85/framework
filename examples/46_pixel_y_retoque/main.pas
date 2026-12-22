{ Ejemplo 46 - Pixel art de verdad y retoque final

  Un caballero en un sotano oscuro, con una espada que le gira alrededor.
  Con FW_SCALE_PIXEL todo se dibuja en un lienzo chico (320x180) y se
  agranda entero al final: la espada girada y la luz quedan en pixeles
  gruesos, como en los juegos de pixel art. Con P se compara contra
  FW_SCALE_INTEGER, que agranda igual pero dibuja a la resolucion de la
  ventana (los giros salen finos). El retoque (fw_post) le da el clima:
  vineta en escalones tramados, grano, un tinte y destellos.

    Flechas / WASD   mover al caballero
    P                lienzo pixel si / no
    V                vineta si / no
    G                grano si / no
    T                tinte calido si / no
    F                destello (como un golpe)
    Esc              salir

  Arte: 0x72, "16x16 DungeonTileset II" (CC0).

  Novedades: FW_SCALE_PIXEL, fw_post_set_vignette, fw_post_set_grain,
  fw_post_set_tint, fw_post_flash, fw_post_draw. }
program PixelYRetoque;

uses Math, fw;

const
  ANCHO_PANTALLA = 320;      { el lienzo }
  ALTO_PANTALLA  = 180;
  ZOOM_VENTANA   = 4;
  BALDOSA        = 16;
  VELOCIDAD      = 60;       { pixeles por segundo }
  RADIO_ESPADA   = 20;
  GIRO_ESPADA    = 140;      { grados por segundo }

var
  espada: FwTexture;
  caballero: FwAnimator;
  caballeroX: Single = ANCHO_PANTALLA / 2;
  caballeroY: Single = ALTO_PANTALLA / 2;
  anguloEspada: Single = 0;
  pixel: Boolean = True;
  vineta: Boolean = True;
  grano: Boolean = True;
  tinte: Boolean = True;
  dt: Single;

{ Lo que se puede prender y apagar: se aplica cada vez que cambia algo }
procedure AplicarAjustes;
begin
  if pixel then
    fw_set_logical_size(ANCHO_PANTALLA, ALTO_PANTALLA, FW_SCALE_PIXEL)
  else
    fw_set_logical_size(ANCHO_PANTALLA, ALTO_PANTALLA, FW_SCALE_INTEGER);
  if vineta then
    fw_post_set_vignette(0.9, fw_rgb(6, 2, 10))
  else
    fw_post_set_vignette(0, fw_rgb(6, 2, 10));
  if grano then
    fw_post_set_grain(0.08)
  else
    fw_post_set_grain(0);
  if tinte then
    fw_post_set_tint(fw_rgb(255, 225, 190))
  else
    fw_post_set_tint(FW_WHITE);
end;

procedure MoverCaballero(dt: Single);
begin
  caballeroX := caballeroX + fw_axis_x() * VELOCIDAD * dt;
  caballeroY := caballeroY + fw_axis_y() * VELOCIDAD * dt;
  caballeroX := fw_clamp(caballeroX, BALDOSA, ANCHO_PANTALLA - BALDOSA);
  caballeroY := fw_clamp(caballeroY, BALDOSA * 2, ALTO_PANTALLA - BALDOSA);
  if (fw_axis_x() <> 0) or (fw_axis_y() <> 0) then
    fw_anim_play(caballero, 'correr')
  else
    fw_anim_play(caballero, 'quieto');
end;

{ Un piso de piedras: dos tonos alternados }
procedure DibujarPiso;
var
  fila, col: LongInt;
  color: FwColor;
begin
  for fila := 0 to ALTO_PANTALLA div BALDOSA do
    for col := 0 to ANCHO_PANTALLA div BALDOSA - 1 do
    begin
      if (col + fila) mod 2 = 1 then
        color := fw_rgb(70, 58, 52)
      else
        color := fw_rgb(60, 50, 46);
      fw_fill_rect(col * BALDOSA, fila * BALDOSA, BALDOSA - 1, BALDOSA - 1, color);
    end;
end;

{ La espada gira alrededor del caballero, apuntando hacia afuera }
procedure DibujarEspada;
var
  x, y, ancho, alto, izquierda, arriba: Single;
begin
  x := caballeroX + fw_dir_x(anguloEspada) * RADIO_ESPADA;
  y := caballeroY - 12 + fw_dir_y(anguloEspada) * RADIO_ESPADA;
  ancho := fw_texture_width(espada);
  alto := fw_texture_height(espada);
  izquierda := Floor(x - ancho / 2);          { en pixeles enteros }
  arriba := Floor(y - alto / 2);
  fw_draw_texture_ex(espada, 0, 0, ancho, alto, izquierda, arriba, ancho, alto,
                     ancho / 2, alto / 2, anguloEspada + 90, FW_FLIP_NONE, FW_WHITE);
end;

procedure DibujarLuces;
begin
  fw_light_add(caballeroX, caballeroY - 10, 90, fw_rgba(255, 200, 140, 255));
  fw_light_add(40, 40, 50, fw_rgba(90, 120, 255, 200));
  fw_light_draw();
end;

procedure DibujarInterfaz;
begin
  if pixel then
    fw_draw_debug_text('P lienzo pixel: si', 4, 4, FW_WHITE)
  else
    fw_draw_debug_text('P lienzo pixel: no', 4, 4, FW_WHITE);
  fw_draw_debug_text('V vineta  G grano  T tinte  F destello', 4, ALTO_PANTALLA - 12,
                     fw_rgb(170, 170, 180));
end;

begin
  if not fw_init('46 - Pixel art y retoque', ANCHO_PANTALLA * ZOOM_VENTANA,
                 ALTO_PANTALLA * ZOOM_VENTANA, 0) then
    Halt(1);
  espada := fw_texture_load('assets/espada.png');
  caballero := fw_anim_create(fw_texture_load('assets/caballero.png'), 16, 28);
  fw_anim_add(caballero, 'quieto', 0, 4, 6, True);
  fw_anim_add(caballero, 'correr', 4, 4, 12, True);
  fw_anim_set_origin(caballero, 8, 28);
  fw_light_set_ambient(fw_rgb(20, 16, 30));
  AplicarAjustes;

  while fw_frame() do
  begin
    dt := fw_delta();

    { entrada }
    if fw_was_key_pressed(FW_KEY_ESCAPE) then
      fw_quit();
    if fw_was_key_pressed(FW_KEY_P) then begin pixel := not pixel; AplicarAjustes; end;
    if fw_was_key_pressed(FW_KEY_V) then begin vineta := not vineta; AplicarAjustes; end;
    if fw_was_key_pressed(FW_KEY_G) then begin grano := not grano; AplicarAjustes; end;
    if fw_was_key_pressed(FW_KEY_T) then begin tinte := not tinte; AplicarAjustes; end;
    if fw_was_key_pressed(FW_KEY_F) then
      fw_post_flash(fw_rgba(200, 30, 30, 140), 0.3);

    { logica }
    MoverCaballero(dt);
    anguloEspada := Round(fw_time() * GIRO_ESPADA);   { grados enteros, del reloj }

    { dibujo }
    fw_clear(FW_BLACK);
    DibujarPiso;
    fw_anim_draw(caballero, caballeroX, caballeroY, FW_FLIP_NONE);
    DibujarEspada;
    DibujarLuces;
    fw_post_draw();                 { el retoque, antes de la interfaz }

    { interfaz }
    DibujarInterfaz;
  end;

  fw_shutdown();
end.
