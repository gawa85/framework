{ Ejemplo 13 - Plataformas con un mapa de Tiled

  El nivel (assets/nivel.tmx) es mucho mas grande que la pantalla: la camara
  sigue al heroe y el mapa "corre", sin salirse de los bordes.

    Flechas / WASD / stick    caminar
    Espacio / Arriba / W      saltar (tambien el boton A del mando)
    Abajo + Espacio           bajar de una plataforma
    R                         reiniciar

  El mapa se abre y se edita con Tiled (https://www.mapeditor.org).
  Capas: "fondo" (decoracion), "suelo" (solido), "plataformas" (se suben
  desde abajo); objetos: "inicio", monedas (tipo "moneda") y "meta".

  Novedades: fw_tilemap_* (Tiled), fw_body_* (gravedad, choques, plataformas),
  fw_camera_set_bounds, fondo con paralaje y fw_tween_* para el cartel final. }
program JuegoDePlataformas;

uses SysUtils, Math, fw;

const
  ANCHO_VISTA  = 320;     { pixeles del mundo que entran en la pantalla }
  ALTO_VISTA   = 180;
  ANCHO_HEROE  = 10;      { el cuerpo que choca, mas chico que el dibujo }
  ALTO_HEROE   = 20;
  ANCHO_CUADRO = 16;      { cada cuadro de heroe.png }
  ALTO_CUADRO  = 24;
  GRAVEDAD     = 900;     { pixeles por segundo, cada segundo }
  CAIDA_MAXIMA = 400;     { pixeles por segundo }
  VELOCIDAD    = 110;     { pixeles por segundo }
  SALTO        = 330;     { pixeles por segundo, hacia arriba }
  MAX_MONEDAS  = 64;

var
  mapa: FwTilemap;
  imagenHeroe: FwTexture;               { 4 cuadros de 16x24 }
  imagenMoneda: FwTexture;
  heroe: FwBody;                        { el cuerpo: gravedad y choques }
  brillos: FwEmitter;                   { chispas al juntar una moneda }
  cartel: FwTween;                      { altura del cartel de la meta }
  altoMapa: Single;                     { en pixeles }
  inicio: LongInt;                      { objeto "inicio" del mapa }
  meta: LongInt;                        { objeto "meta" del mapa }
  monedaX, monedaY: array[0..MAX_MONEDAS - 1] of Single;
  juntada: array[0..MAX_MONEDAS - 1] of Boolean;
  totalMonedas: LongInt = 0;
  juntadas: LongInt = 0;
  gano: Boolean = False;
  direccion: Single = 0;                { -1 izquierda, 1 derecha, 0 quieto }
  espejo: LongInt = FW_FLIP_NONE;       { el dibujo mira a la derecha }
  suelo, plataformas: LongInt;
  hayQueReiniciar: Boolean;

procedure BuscarMonedas;
var i: LongInt;
begin
  totalMonedas := 0;
  for i := 0 to fw_tilemap_object_count(mapa) - 1 do
  begin
    if totalMonedas >= MAX_MONEDAS then Break;
    if fw_tilemap_object_type(mapa, i) <> 'moneda' then Continue;
    monedaX[totalMonedas] := fw_tilemap_object_x(mapa, i);
    monedaY[totalMonedas] := fw_tilemap_object_y(mapa, i);
    Inc(totalMonedas);
  end;
end;

procedure ReiniciarNivel;
var inicioX, inicioY: Single; i: LongInt;
begin
  inicioX := fw_tilemap_object_x(mapa, inicio);
  inicioY := fw_tilemap_object_y(mapa, inicio);
  fw_body_set_position(heroe, inicioX, inicioY);
  fw_body_set_velocity(heroe, 0, 0);
  for i := 0 to totalMonedas - 1 do
    juntada[i] := False;
  juntadas := 0;
  gano := False;
  fw_camera_set(fw_body_x(heroe), fw_body_y(heroe), 1, 0);
end;

{ fw se encarga de la gravedad y los choques: aca solo se da la velocidad }
procedure MoverHeroe;
var saltar: Boolean;
begin
  if gano then direccion := 0
  else direccion := fw_axis_x();
  fw_body_set_velocity_x(heroe, direccion * VELOCIDAD);
  if direccion < 0 then espejo := FW_FLIP_H;
  if direccion > 0 then espejo := FW_FLIP_NONE;

  saltar := fw_was_key_pressed(FW_KEY_SPACE) or fw_was_key_pressed(FW_KEY_UP) or
            fw_was_key_pressed(FW_KEY_W) or fw_was_pad_pressed(0, FW_PAD_A);
  if not saltar or not fw_body_on_floor(heroe) or gano then Exit;
  if fw_axis_y() > 0.5 then
    fw_body_drop_through(heroe)           { abajo + saltar: bajar }
  else
    fw_body_set_velocity_y(heroe, -SALTO);
end;

{ Las monedas son de 16x16; se toca solo el centro, de 12x12. }
procedure JuntarMonedas;
var x, y, centroX, centroY: Single; i: LongInt;
begin
  x := fw_body_x(heroe);
  y := fw_body_y(heroe);
  for i := 0 to totalMonedas - 1 do
  begin
    if juntada[i] then Continue;
    centroX := monedaX[i] + 2;
    centroY := monedaY[i] + 2;
    if not fw_rects_overlap(x, y, ANCHO_HEROE, ALTO_HEROE, centroX, centroY, 12, 12) then
      Continue;
    juntada[i] := True;
    Inc(juntadas);
    fw_emitter_set_position(brillos, monedaX[i] + 8, monedaY[i] + 8);
    fw_emitter_burst(brillos, 25);
  end;
end;

procedure RevisarMeta;
var metaX, metaY, metaAncho, metaAlto: Single;
begin
  if gano then Exit;
  metaX := fw_tilemap_object_x(mapa, meta);
  metaY := fw_tilemap_object_y(mapa, meta);
  metaAncho := fw_tilemap_object_w(mapa, meta);
  metaAlto := fw_tilemap_object_h(mapa, meta);
  if fw_rects_overlap(fw_body_x(heroe), fw_body_y(heroe), ANCHO_HEROE, ALTO_HEROE,
                      metaX, metaY, metaAncho, metaAlto) then
  begin
    gano := True;
    fw_tween_restart(cartel);
  end;
end;

{ Dos filas de colinas que se mueven mas lento que el mapa: parecen lejos.
  Se dibujan en coordenadas de pantalla y despues se vuelve a la camara. }
procedure DibujarFondo;
var
  camX, camY, lentitud, base, corrimiento: Single;
  color: FwColor;
  capa, i: LongInt;
begin
  camX := fw_camera_x();
  camY := fw_camera_y();
  fw_camera_reset();
  for capa := 0 to 1 do
  begin
    if capa = 0 then
    begin
      lentitud := 0.2;                      { lejos = mas lento }
      color := fw_rgb(150, 190, 220);
    end
    else
    begin
      lentitud := 0.45;
      color := fw_rgb(110, 170, 120);
    end;
    base := 150 + capa * 20 - (camY - altoMapa / 2) * lentitud * 0.3;
    corrimiento := FMod(camX * lentitud, 120.0);
    for i := -1 to 4 do
      fw_fill_circle(i * 120 - corrimiento + capa * 50, base, 70 - capa * 20, color);
  end;
  fw_camera_set(camX, camY, 1, 0);
end;

function ElegirCuadro: LongInt;
begin
  if not fw_body_on_floor(heroe) then
    Exit(1);                                { en el aire }
  if direccion = 0 then
    Exit(0);                                { quieto }
  Result := Trunc(fw_time() * 10) mod 4;    { caminando: 10 cuadros por segundo }
end;

procedure DibujarMundo;
var x, y, flotar: Single; i: LongInt;
begin
  fw_tilemap_draw(mapa);                    { solo dibuja lo visible }
  for i := 0 to totalMonedas - 1 do
  begin
    if juntada[i] then Continue;
    flotar := Sin(fw_time() * 4 + i) * 2;
    fw_draw_texture(imagenMoneda, monedaX[i], monedaY[i] + flotar);
  end;
  { el dibujo es mas grande que el cuerpo: se corre para que quede centrado }
  x := fw_body_x(heroe) - 3;
  y := fw_body_y(heroe) - 4;
  fw_draw_frame(imagenHeroe, ANCHO_CUADRO, ALTO_CUADRO, ElegirCuadro, x, y, espejo);
  fw_emitter_draw(brillos);
end;

procedure DibujarInterfaz;
var cartelY: Single;
begin
  fw_camera_reset();
  fw_fill_rect(0, 0, ANCHO_VISTA, 14, fw_rgba(0, 0, 0, 120));
  fw_draw_debug_text(Format('Monedas: %d/%d', [juntadas, totalMonedas]), 4, 3, FW_WHITE);
  if not gano then Exit;
  cartelY := fw_tween_value(cartel);
  fw_fill_rect(60, cartelY, 200, 34, fw_rgba(0, 0, 0, 170));
  fw_draw_debug_text('LLEGASTE A LA META!', 84, cartelY + 8, FW_YELLOW);
  fw_draw_debug_text('R: jugar de nuevo', 92, cartelY + 20, FW_WHITE);
end;

begin
  if not fw_init('13 - Plataformas', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(ANCHO_VISTA, ALTO_VISTA, FW_SCALE_LETTERBOX);
  fw_set_clear_color(fw_rgb(120, 180, 230));

  mapa := fw_tilemap_load('assets/nivel.tmx');
  imagenHeroe := fw_texture_load('assets/heroe.png');
  imagenMoneda := fw_texture_load('assets/moneda.png');
  if (mapa = FW_NONE) or (imagenHeroe = FW_NONE) or (imagenMoneda = FW_NONE) then
  begin
    WriteLn('Faltan archivos: ', fw_last_error());
    fw_shutdown();
    Halt(1);
  end;
  altoMapa := fw_tilemap_height(mapa);
  inicio := fw_tilemap_object_find(mapa, 'inicio');
  meta := fw_tilemap_object_find(mapa, 'meta');
  BuscarMonedas;

  { el heroe choca con la capa "suelo" y se sube a "plataformas" desde abajo }
  heroe := fw_body_create(0, 0, ANCHO_HEROE, ALTO_HEROE);
  fw_body_set_gravity(heroe, GRAVEDAD, CAIDA_MAXIMA);
  suelo := fw_tilemap_layer_find(mapa, 'suelo');
  plataformas := fw_tilemap_layer_find(mapa, 'plataformas');
  fw_body_set_tilemap(heroe, mapa, suelo, plataformas);

  brillos := fw_emitter_create(FW_PARTICLES_SPARKLE);
  cartel := fw_tween_create(-40, 70, 0.9, FW_EASE_OUT_BOUNCE, FW_TWEEN_ONCE);

  { la camara no muestra nada fuera del mapa }
  fw_camera_set_bounds(0, 0, fw_tilemap_width(mapa), altoMapa);
  hayQueReiniciar := True;

  while fw_frame() do
  begin
    { entrada }
    if hayQueReiniciar or fw_was_key_pressed(FW_KEY_R) then
    begin
      hayQueReiniciar := False;
      ReiniciarNivel;
    end;
    MoverHeroe;

    { logica }
    if fw_body_y(heroe) > altoMapa then
      hayQueReiniciar := True;              { se cayo en un pozo }
    JuntarMonedas;
    RevisarMeta;
    fw_camera_follow(fw_body_x(heroe) + ANCHO_HEROE / 2, fw_body_y(heroe) + ALTO_HEROE / 2, 8);

    { dibujo }
    DibujarFondo;
    DibujarMundo;

    { interfaz }
    DibujarInterfaz;
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
  end;

  fw_shutdown();
end.
