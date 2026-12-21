{ Ejemplo 11 - Escenas y particulas

  Un mini juego completo: MENU -> JUEGO -> (PAUSA) -> FIN -> MENU.
  Esquiva los meteoros y junta monedas.

    Flechas / WASD / stick   mover al slime
    Enter                    jugar / volver al menu
    P o Escape               pausa
    Q (en pausa)             salir al menu

  Novedades: fw_scene_go / fw_scene_current / fw_scene_entered (pantallas
  con fundido), fw_scene_push / fw_scene_pop / fw_scene_below (pausa encima
  del juego congelado), fw_emitter_* (nieve, fuego, explosiones, brillos,
  humo) y fw_set_time_scale(0) para congelar todo. }
program EscenasYParticulas;

uses SysUtils, fw;

const
  { las escenas son numeros; MENU = 0 es la inicial }
  MENU  = 0;
  JUEGO = 1;
  PAUSA = 2;
  FIN   = 3;

  ANCHO               = 320;    { pantalla logica }
  ALTO                = 180;
  CANTIDAD_METEOROS   = 7;
  VELOCIDAD           = 120;    { del jugador, en pixeles por segundo }
  VIDAS_INICIALES     = 3;
  PUNTOS_MONEDA       = 5;
  TIEMPO_INVENCIBLE   = 1.0;    { segundos sin recibir golpes tras un choque }
  ESPERA_ENTRE_FUEGOS = 0.4;    { segundos entre fuegos artificiales }

type
  TMeteoro = record
    x, y: Single;
    velocidad: Single;          { pixeles por segundo, hacia abajo }
    radio: Single;
  end;

var
  meteoros: array[0..CANTIDAD_METEOROS - 1] of TMeteoro;
  jugadorX, jugadorY: Single;   { esquina del slime }
  flip: LongInt;                { hacia donde mira el slime }
  monedaX, monedaY: Single;
  vidas: LongInt;
  puntos: LongInt;
  mejorPuntaje: LongInt = 0;
  invencible: Single;           { segundos que le quedan sin recibir golpes }
  esperaFuegos: Single = 0;     { segundos hasta el proximo fuego artificial }

  slime: FwTexture;
  moneda: FwTexture;
  titulo: FwFont;
  letra: FwFont;

  nieve: FwEmitter;
  fuegoIzquierdo: FwEmitter;
  fuegoDerecho: FwEmitter;
  explosion: FwEmitter;
  brillos: FwEmitter;
  humo: FwEmitter;
  fuegosArtificiales: FwEmitter;

{ Arriba de la pantalla, a una altura al azar para que no caigan todos juntos. }
procedure NuevoMeteoro(var meteoro: TMeteoro);
begin
  meteoro.radio := fw_random_float(5, 11);
  meteoro.x := fw_random_float(10, 310);
  meteoro.y := -meteoro.radio - fw_random_float(0, 160);
  meteoro.velocidad := fw_random_float(40, 90);
end;

procedure NuevaMoneda;
begin
  monedaX := fw_random_float(16, 296);
  monedaY := fw_random_float(40, 150);
end;

function CargarArchivos: Boolean;
begin
  slime  := fw_texture_load('assets/slime.png');
  moneda := fw_texture_load('assets/moneda.png');
  titulo := fw_font_load('assets/DejaVuSans-Bold.ttf', 26);
  letra  := fw_font_load('assets/DejaVuSans.ttf', 11);
  Result := (slime <> FW_NONE) and (moneda <> FW_NONE) and (titulo <> FW_NONE) and
            (letra <> FW_NONE);
end;

{ Cada emisor sale de un preset y, si hace falta, se ajusta. }
procedure CrearParticulas;
begin
  nieve := fw_emitter_create(FW_PARTICLES_SNOW);
  fw_emitter_set_position(nieve, 160, -5);
  fuegoIzquierdo := fw_emitter_create(FW_PARTICLES_FIRE);
  fw_emitter_set_position(fuegoIzquierdo, 40, 120);
  fuegoDerecho := fw_emitter_create(FW_PARTICLES_FIRE);
  fw_emitter_set_position(fuegoDerecho, 280, 120);
  explosion := fw_emitter_create(FW_PARTICLES_EXPLOSION);
  brillos := fw_emitter_create(FW_PARTICLES_SPARKLE);

  humo := fw_emitter_create(FW_PARTICLES_SMOKE);
  fw_emitter_set_rate(humo, 0);           { sin emision propia: lo manejamos a mano }
  fw_emitter_set_life(humo, 0.4, 0.8);

  fuegosArtificiales := fw_emitter_create(FW_PARTICLES_EXPLOSION);
  fw_emitter_set_gravity(fuegosArtificiales, 0, 40);
  fw_emitter_set_life(fuegosArtificiales, 0.8, 1.4);
end;

procedure EmpezarPartida;
var
  i: LongInt;
begin
  jugadorX := 152;
  jugadorY := 150;
  vidas := VIDAS_INICIALES;
  puntos := 0;
  invencible := 0;
  flip := FW_FLIP_NONE;
  for i := 0 to CANTIDAD_METEOROS - 1 do
    NuevoMeteoro(meteoros[i]);
  NuevaMoneda;
  fw_emitter_clear(explosion);
  fw_emitter_clear(brillos);
  fw_emitter_clear(humo);
end;

procedure MoverJugador;
var
  ejeX, ejeY, paso: Single;
begin
  ejeX := fw_axis_x();
  ejeY := fw_axis_y();
  paso := VELOCIDAD * fw_delta();
  jugadorX := fw_clamp(jugadorX + ejeX * paso, 0, 304);
  jugadorY := fw_clamp(jugadorY + ejeY * paso, 20, 164);
  if ejeX < 0 then
    flip := FW_FLIP_H;
  if ejeX > 0 then
    flip := FW_FLIP_NONE;

  { estela de brillos al moverse }
  if (ejeX <> 0) or (ejeY <> 0) then
  begin
    fw_emitter_set_position(brillos, jugadorX + 8, jugadorY + 14);
    fw_emitter_burst(brillos, 1);
  end;
  if invencible > 0 then
    invencible := invencible - fw_delta();
end;

procedure MoverMeteoros;
var
  i: LongInt;
  choca: Boolean;
begin
  for i := 0 to CANTIDAD_METEOROS - 1 do
  begin
    meteoros[i].y := meteoros[i].y + meteoros[i].velocidad * fw_delta();

    { un mismo emisor deja humo detras de todos }
    if fw_random_int(0, 2) = 0 then
    begin
      fw_emitter_set_position(humo, meteoros[i].x, meteoros[i].y - meteoros[i].radio);
      fw_emitter_burst(humo, 1);
    end;

    { el que sale por abajo vuelve a caer y da un punto }
    if meteoros[i].y - meteoros[i].radio > ALTO then
    begin
      NuevoMeteoro(meteoros[i]);
      Inc(puntos);
    end;

    choca := fw_circles_overlap(jugadorX + 8, jugadorY + 10, 6,
                                meteoros[i].x, meteoros[i].y, meteoros[i].radio);
    if (invencible <= 0) and choca then
    begin
      fw_emitter_set_position(explosion, meteoros[i].x, meteoros[i].y);
      fw_emitter_burst(explosion, 60);
      NuevoMeteoro(meteoros[i]);
      Dec(vidas);
      invencible := TIEMPO_INVENCIBLE;
      if vidas = 0 then
        fw_scene_go(FIN);
    end;
  end;
end;

procedure JuntarMoneda;
var
  centroX, centroY: Single;
begin
  centroX := monedaX + 8;
  centroY := monedaY + 8;
  if not fw_circles_overlap(jugadorX + 8, jugadorY + 10, 8, centroX, centroY, 7) then
    Exit;
  fw_emitter_set_position(brillos, centroX, centroY);
  fw_emitter_burst(brillos, 30);
  Inc(puntos, PUNTOS_MONEDA);
  NuevaMoneda;
end;

procedure DibujarJuego;
var
  i, cuadro: LongInt;
  radio, reflejoX, reflejoY: Single;
  visible: Boolean;
begin
  fw_draw_texture(moneda, monedaX, monedaY);
  fw_emitter_draw(humo);
  for i := 0 to CANTIDAD_METEOROS - 1 do
  begin
    radio := meteoros[i].radio;
    fw_fill_circle(meteoros[i].x, meteoros[i].y, radio, fw_rgb(120, 80, 60));
    { un reflejo mas claro arriba a la izquierda }
    reflejoX := meteoros[i].x - radio * 0.3;
    reflejoY := meteoros[i].y - radio * 0.3;
    fw_fill_circle(reflejoX, reflejoY, radio * 0.4, fw_rgb(150, 105, 80));
  end;

  { parpadea mientras es invencible }
  visible := (invencible <= 0) or (Trunc(fw_time() * 12) mod 2 = 0);
  if visible then
  begin
    cuadro := Trunc(fw_time() * 8) mod 4;
    fw_draw_frame(slime, 16, 16, cuadro, jugadorX, jugadorY, flip);
  end;
  fw_emitter_draw(brillos);
  fw_emitter_draw(explosion);

  fw_draw_text(letra, Format('Puntos: %d', [puntos]), 6, 4, FW_WHITE);
  for i := 0 to vidas - 1 do
    fw_fill_circle(306 - i * 12, 11, 4, FW_RED);
end;

procedure EscenaMenu;
begin
  fw_emitter_draw(nieve);
  fw_fill_rect(36, 120, 8, 30, fw_rgb(90, 60, 40));       { antorchas }
  fw_fill_rect(276, 120, 8, 30, fw_rgb(90, 60, 40));
  fw_emitter_draw(fuegoIzquierdo);
  fw_emitter_draw(fuegoDerecho);
  fw_draw_text_aligned(titulo, 'METEOROS', 160, 40, FW_ALIGN_CENTER, FW_YELLOW);

  { parpadea: medio segundo si, medio segundo no }
  if Trunc(fw_scene_time() * 2) mod 2 = 0 then
    fw_draw_text_aligned(letra, 'Enter para jugar', 160, 100, FW_ALIGN_CENTER, FW_WHITE);
  if mejorPuntaje > 0 then
    fw_draw_text_aligned(letra, Format('Record: %d', [mejorPuntaje]), 160, 150,
                         FW_ALIGN_CENTER, FW_GRAY);

  if fw_was_key_pressed(FW_KEY_ENTER)  then fw_scene_go(JUEGO);
  if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
end;

procedure EscenaJuego;
begin
  { solo al llegar desde el menu o el fin, no al volver de la pausa }
  if fw_scene_entered() then
    EmpezarPartida;
  MoverJugador;
  MoverMeteoros;
  JuntarMoneda;
  DibujarJuego;

  if fw_was_key_pressed(FW_KEY_P) or fw_was_key_pressed(FW_KEY_ESCAPE) then
  begin
    fw_set_time_scale(0);               { congela movimiento y particulas }
    fw_scene_push(PAUSA);
  end;
end;

procedure EscenaPausa;
begin
  if fw_scene_below() = JUEGO then      { la escena que quedo abajo de la pausa }
    DibujarJuego;                       { congelada: fw_set_time_scale(0) }
  fw_fill_rect(0, 0, ANCHO, ALTO, fw_rgba(0, 0, 0, 150));
  fw_draw_text_aligned(titulo, 'PAUSA', 160, 60, FW_ALIGN_CENTER, FW_WHITE);
  fw_draw_text_aligned(letra, 'P: seguir   Q: salir al menu', 160, 105, FW_ALIGN_CENTER, FW_GRAY);

  if fw_was_key_pressed(FW_KEY_P) or fw_was_key_pressed(FW_KEY_ESCAPE) then
  begin
    fw_set_time_scale(1);
    fw_scene_pop();
  end
  else if fw_was_key_pressed(FW_KEY_Q) then
  begin
    fw_set_time_scale(1);
    fw_scene_go(MENU);
  end;
end;

{ Un fuego artificial de un color al azar, en un lugar al azar. }
procedure LanzarFuegoArtificial;
var
  color, apagado: FwColor;
begin
  color := fw_hsv(fw_random_float(0, 360), 0.7, 1, 1);
  apagado := color and $FFFFFF00;               { el mismo color, transparente }
  fw_emitter_set_colors(fuegosArtificiales, color, apagado);
  fw_emitter_set_position(fuegosArtificiales, fw_random_float(40, 280), fw_random_float(30, 90));
  fw_emitter_burst(fuegosArtificiales, 50);
end;

procedure EscenaFin;
var
  texto: String;
begin
  if fw_scene_entered() and (puntos > mejorPuntaje) then
    mejorPuntaje := puntos;

  esperaFuegos := esperaFuegos - fw_delta();
  if esperaFuegos <= 0 then
  begin
    esperaFuegos := ESPERA_ENTRE_FUEGOS;
    LanzarFuegoArtificial;
  end;
  fw_emitter_draw(fuegosArtificiales);

  texto := Format('Puntos: %d   Record: %d', [puntos, mejorPuntaje]);
  fw_draw_text_aligned(titulo, 'FIN', 160, 50, FW_ALIGN_CENTER, FW_RED);
  fw_draw_text_aligned(letra, texto, 160, 100, FW_ALIGN_CENTER, FW_WHITE);
  fw_draw_text_aligned(letra, 'Enter: volver al menu', 160, 130, FW_ALIGN_CENTER, FW_GRAY);

  if fw_was_key_pressed(FW_KEY_ENTER) then fw_scene_go(MENU);
end;

begin
  if not fw_init('11 - Escenas y particulas', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(ANCHO, ALTO, FW_SCALE_LETTERBOX);
  fw_set_clear_color(fw_rgb(16, 18, 36));

  if not CargarArchivos then
  begin
    WriteLn('Faltan archivos: ', fw_last_error());
    fw_shutdown();
    Halt(1);
  end;
  CrearParticulas;

  { cada frame corre solo la escena actual }
  while fw_frame() do
    case fw_scene_current() of
      MENU:  EscenaMenu;
      JUEGO: EscenaJuego;
      PAUSA: EscenaPausa;
      FIN:   EscenaFin;
    end;

  fw_shutdown();
end.
