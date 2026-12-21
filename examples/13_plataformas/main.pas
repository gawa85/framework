{ Ejemplo 13 - Plataformas con un mapa de Tiled
  El nivel (assets/nivel.tmx) es mucho mas grande que la pantalla: la camara
  sigue al heroe y el mapa "corre", sin salirse de los bordes. Se puede
  abrir y editar con Tiled (https://www.mapeditor.org).
  Capas: "fondo" (decoracion), "suelo" (solido), "plataformas" (se suben
  desde abajo); objetos: "inicio", monedas (tipo "moneda") y "meta".
  Controles: flechas/WASD o stick, Espacio/Arriba para saltar,
  Abajo + Espacio para bajar de una plataforma, R para reiniciar.
  Novedades: fw_tilemap_* (Tiled), fw_body_* (gravedad, choques, plataformas),
  fw_camera_set_bounds, fondo con paralaje y fw_tween para el cartel final. }
program JuegoDePlataformas;

uses SysUtils, Math, fw;

const
  MAX_MONEDAS = 64;

var
  mapa: FwTilemap;
  heroe, moneda: FwTexture;
  yo: FwBody;
  brillos: FwEmitter;
  cartel: FwTween;
  suelo, plataformas, ini, meta, total, juntadas, i, flip, cuadro, capa: LongInt;
  monX, monY: array[0..MAX_MONEDAS - 1] of Single;
  juntada: array[0..MAX_MONEDAS - 1] of Boolean;
  ancho, alto, ax, x, y, camX, camY, vel, base, desplaz, cy: Single;
  gano, reiniciar, saltar: Boolean;
  color: FwColor;

begin
  if not fw_init('13 - Plataformas', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX);
  fw_set_clear_color(fw_rgb(120, 180, 230));

  mapa   := fw_tilemap_load('assets/nivel.tmx');
  heroe  := fw_texture_load('assets/heroe.png');    { 4 cuadros 16x24 }
  moneda := fw_texture_load('assets/moneda.png');
  if (mapa = FW_NONE) or (heroe = FW_NONE) or (moneda = FW_NONE) then
  begin
    WriteLn('Faltan archivos: ', fw_last_error());
    fw_shutdown();
    Halt(1);
  end;
  suelo := fw_tilemap_layer_find(mapa, 'suelo');
  plataformas := fw_tilemap_layer_find(mapa, 'plataformas');
  ancho := fw_tilemap_width(mapa); alto := fw_tilemap_height(mapa);

  { Objetos del mapa }
  ini := fw_tilemap_object_find(mapa, 'inicio');
  meta := fw_tilemap_object_find(mapa, 'meta');
  total := 0;
  for i := 0 to fw_tilemap_object_count(mapa) - 1 do
    if (fw_tilemap_object_type(mapa, i) = 'moneda') and (total < MAX_MONEDAS) then
    begin
      monX[total] := fw_tilemap_object_x(mapa, i);
      monY[total] := fw_tilemap_object_y(mapa, i);
      Inc(total);
    end;

  { El heroe es un cuerpo de 10x20 que choca con "suelo" y "plataformas" }
  yo := fw_body_create(0, 0, 10, 20);
  fw_body_set_gravity(yo, 900, 400);
  fw_body_set_tilemap(yo, mapa, suelo, plataformas);

  brillos := fw_emitter_create(FW_PARTICLES_SPARKLE);
  cartel := fw_tween_create(-40, 70, 0.9, FW_EASE_OUT_BOUNCE, FW_TWEEN_ONCE);

  fw_camera_set_bounds(0, 0, ancho, alto);    { la camara no muestra fuera del mapa }
  flip := FW_FLIP_NONE;
  reiniciar := True;
  gano := False; juntadas := 0;

  while fw_frame() do
  begin
    if reiniciar or fw_was_key_pressed(FW_KEY_R) then
    begin
      reiniciar := False;
      fw_body_set_position(yo, fw_tilemap_object_x(mapa, ini), fw_tilemap_object_y(mapa, ini));
      fw_body_set_velocity(yo, 0, 0);
      for i := 0 to total - 1 do juntada[i] := False;
      juntadas := 0; gano := False;
      fw_camera_set(fw_body_x(yo), fw_body_y(yo), 1, 0);
    end;

    { --- Control: fw se encarga de la gravedad y los choques --- }
    if gano then ax := 0 else ax := fw_axis_x();
    fw_body_set_velocity_x(yo, ax * 110);
    if ax < 0 then flip := FW_FLIP_H;
    if ax > 0 then flip := FW_FLIP_NONE;
    saltar := fw_was_key_pressed(FW_KEY_SPACE) or fw_was_key_pressed(FW_KEY_UP) or
              fw_was_key_pressed(FW_KEY_W) or fw_was_pad_pressed(0, FW_PAD_A);
    if saltar and fw_body_on_floor(yo) and not gano then
    begin
      if fw_axis_y() > 0.5 then fw_body_drop_through(yo)     { abajo + saltar: bajar }
      else fw_body_set_velocity_y(yo, -330);
    end;
    x := fw_body_x(yo); y := fw_body_y(yo);
    if y > alto then reiniciar := True;                       { se cayo en un pozo }

    { --- Monedas y meta --- }
    for i := 0 to total - 1 do
      if not juntada[i] and fw_rects_overlap(x, y, 10, 20, monX[i] + 2, monY[i] + 2, 12, 12) then
      begin
        juntada[i] := True;
        Inc(juntadas);
        fw_emitter_set_position(brillos, monX[i] + 8, monY[i] + 8);
        fw_emitter_burst(brillos, 25);
      end;
    if not gano and fw_rects_overlap(x, y, 10, 20, fw_tilemap_object_x(mapa, meta), fw_tilemap_object_y(mapa, meta),
                                     fw_tilemap_object_w(mapa, meta), fw_tilemap_object_h(mapa, meta)) then
    begin
      gano := True;
      fw_tween_restart(cartel);
    end;

    { --- Camara: sigue al heroe; los limites los pone fw --- }
    fw_camera_follow(x + 5, y + 10, 8);

    { --- Fondo con paralaje: colinas que se mueven mas lento que el mapa --- }
    camX := fw_camera_x(); camY := fw_camera_y();
    fw_camera_reset();
    for capa := 0 to 1 do
    begin
      if capa = 0 then begin vel := 0.2; color := fw_rgb(150, 190, 220); end   { lejos = mas lento }
      else begin vel := 0.45; color := fw_rgb(110, 170, 120); end;
      base := 150 + capa * 20 - (camY - alto / 2) * vel * 0.3;
      desplaz := FMod(camX * vel, 120.0);
      for i := -1 to 4 do
        fw_fill_circle(i * 120 - desplaz + capa * 50, base, 70 - capa * 20, color);
    end;
    fw_camera_set(camX, camY, 1, 0);                          { volver a la camara del mundo }

    { --- Mundo --- }
    fw_tilemap_draw(mapa);                                    { solo dibuja lo visible }
    for i := 0 to total - 1 do
      if not juntada[i] then
        fw_draw_texture(moneda, monX[i], monY[i] + Sin(fw_time() * 4 + i) * 2);
    if not fw_body_on_floor(yo) then cuadro := 1
    else if ax <> 0 then cuadro := Trunc(fw_time() * 10) mod 4
    else cuadro := 0;
    fw_draw_frame(heroe, 16, 24, cuadro, x - 3, y - 4, flip);
    fw_emitter_draw(brillos);

    { --- HUD --- }
    fw_camera_reset();
    fw_fill_rect(0, 0, 320, 14, fw_rgba(0, 0, 0, 120));
    fw_draw_debug_text(Format('Monedas: %d/%d', [juntadas, total]), 4, 3, FW_WHITE);
    if gano then
    begin
      cy := fw_tween_value(cartel);
      fw_fill_rect(60, cy, 200, 34, fw_rgba(0, 0, 0, 170));
      fw_draw_debug_text('LLEGASTE A LA META!', 84, cy + 8, FW_YELLOW);
      fw_draw_debug_text('R: jugar de nuevo', 92, cy + 20, FW_WHITE);
    end;
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
  end;

  fw_shutdown();
end.
