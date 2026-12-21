{ Ejemplo 11 - Escenas y particulas
  Un mini juego completo: MENU -> JUEGO -> (PAUSA) -> FIN -> MENU.
  Esquiva los meteoros y junta monedas. P o Escape pausa.
  Novedades: fw_scene_go / fw_scene_current / fw_scene_entered (pantallas
  con fundido), fw_scene_push / fw_scene_pop / fw_scene_below (pausa encima
  del juego congelado), fw_emitter_* (nieve, fuego, explosiones, brillos,
  humo) y fw_set_time_scale(0) para congelar todo. }
program EscenasYParticulas;

uses SysUtils, fw;

const
  { las escenas son numeros; ESC_MENU = 0 es la inicial }
  ESC_MENU = 0; ESC_JUEGO = 1; ESC_PAUSA = 2; ESC_FIN = 3;
  METEOROS = 7;

type
  TMeteoro = record x, y, vel, radio: Single; end;

var
  met: array[0..METEOROS - 1] of TMeteoro;
  jx, jy, monX, monY, invencible, proximoFuego: Single;
  vidas, puntos, record_, flip, i: LongInt;
  slime, moneda: FwTexture;
  titulo, letra: FwFont;
  nieve, fuegoIzq, fuegoDer, boom, brillos, humo, fuegosArt: FwEmitter;
  c: FwColor;

procedure NuevoMeteoro(i: LongInt);
begin
  met[i].radio := fw_random_float(5, 11);
  met[i].x := fw_random_float(10, 310);
  met[i].y := -met[i].radio - fw_random_float(0, 160);
  met[i].vel := fw_random_float(40, 90);
end;

procedure NuevaMoneda;
begin
  monX := fw_random_float(16, 296); monY := fw_random_float(40, 150);
end;

procedure EmpezarPartida;
var i: LongInt;
begin
  jx := 152; jy := 150; vidas := 3; puntos := 0; invencible := 0; flip := FW_FLIP_NONE;
  for i := 0 to METEOROS - 1 do NuevoMeteoro(i);
  NuevaMoneda;
  fw_emitter_clear(boom); fw_emitter_clear(brillos); fw_emitter_clear(humo);
end;

procedure ActualizarJuego;
var dt, ax, ay: Single; i: LongInt;
begin
  dt := fw_delta();
  ax := fw_axis_x(); ay := fw_axis_y();
  jx := fw_clamp(jx + ax * 120 * dt, 0, 304);
  jy := fw_clamp(jy + ay * 120 * dt, 20, 164);
  if ax < 0 then flip := FW_FLIP_H;
  if ax > 0 then flip := FW_FLIP_NONE;
  if (ax <> 0) or (ay <> 0) then                 { estela de brillos al moverse }
  begin
    fw_emitter_set_position(brillos, jx + 8, jy + 14);
    fw_emitter_burst(brillos, 1);
  end;
  if invencible > 0 then invencible := invencible - dt;

  for i := 0 to METEOROS - 1 do
  begin
    met[i].y := met[i].y + met[i].vel * dt;
    if fw_random_int(0, 2) = 0 then              { un mismo emisor deja humo detras de todos }
    begin
      fw_emitter_set_position(humo, met[i].x, met[i].y - met[i].radio);
      fw_emitter_burst(humo, 1);
    end;
    if met[i].y - met[i].radio > 180 then
    begin
      NuevoMeteoro(i);
      Inc(puntos);
    end;
    if (invencible <= 0) and fw_circles_overlap(jx + 8, jy + 10, 6, met[i].x, met[i].y, met[i].radio) then
    begin
      fw_emitter_set_position(boom, met[i].x, met[i].y);
      fw_emitter_burst(boom, 60);
      NuevoMeteoro(i);
      Dec(vidas);
      invencible := 1.0;
      if vidas = 0 then fw_scene_go(ESC_FIN);
    end;
  end;
  if fw_circles_overlap(jx + 8, jy + 10, 8, monX + 8, monY + 8, 7) then
  begin
    fw_emitter_set_position(brillos, monX + 8, monY + 8);
    fw_emitter_burst(brillos, 30);
    Inc(puntos, 5);
    NuevaMoneda;
  end;
end;

procedure DibujarJuego;
var i: LongInt; r: Single;
begin
  fw_draw_texture(moneda, monX, monY);
  fw_emitter_draw(humo);
  for i := 0 to METEOROS - 1 do
  begin
    r := met[i].radio;
    fw_fill_circle(met[i].x, met[i].y, r, fw_rgb(120, 80, 60));
    fw_fill_circle(met[i].x - r * 0.3, met[i].y - r * 0.3, r * 0.4, fw_rgb(150, 105, 80));
  end;
  { parpadea mientras es invencible }
  if (invencible <= 0) or (Trunc(fw_time() * 12) mod 2 = 0) then
    fw_draw_frame(slime, 16, 16, Trunc(fw_time() * 8) mod 4, jx, jy, flip);
  fw_emitter_draw(brillos);
  fw_emitter_draw(boom);
  fw_draw_text(letra, Format('Puntos: %d', [puntos]), 6, 4, FW_WHITE);
  for i := 0 to vidas - 1 do fw_fill_circle(306 - i * 12, 11, 4, FW_RED);
end;

begin
  if not fw_init('11 - Escenas y particulas', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX);
  fw_set_clear_color(fw_rgb(16, 18, 36));

  slime  := fw_texture_load('assets/slime.png');
  moneda := fw_texture_load('assets/moneda.png');
  titulo := fw_font_load('assets/DejaVuSans-Bold.ttf', 26);
  letra  := fw_font_load('assets/DejaVuSans.ttf', 11);
  if (slime = FW_NONE) or (moneda = FW_NONE) or (titulo = FW_NONE) or (letra = FW_NONE) then
  begin
    WriteLn('Faltan archivos: ', fw_last_error());
    fw_shutdown();
    Halt(1);
  end;

  { Particulas: un preset y, si hace falta, ajustes }
  nieve := fw_emitter_create(FW_PARTICLES_SNOW);
  fw_emitter_set_position(nieve, 160, -5);
  fuegoIzq := fw_emitter_create(FW_PARTICLES_FIRE);
  fw_emitter_set_position(fuegoIzq, 40, 120);
  fuegoDer := fw_emitter_create(FW_PARTICLES_FIRE);
  fw_emitter_set_position(fuegoDer, 280, 120);
  boom := fw_emitter_create(FW_PARTICLES_EXPLOSION);
  brillos := fw_emitter_create(FW_PARTICLES_SPARKLE);
  humo := fw_emitter_create(FW_PARTICLES_SMOKE);
  fw_emitter_set_rate(humo, 0);                  { sin emision propia: lo manejamos a mano }
  fw_emitter_set_life(humo, 0.4, 0.8);
  fuegosArt := fw_emitter_create(FW_PARTICLES_EXPLOSION);
  fw_emitter_set_gravity(fuegosArt, 0, 40);
  fw_emitter_set_life(fuegosArt, 0.8, 1.4);

  record_ := 0;
  proximoFuego := 0;

  while fw_frame() do
    case fw_scene_current() of

      ESC_MENU:
      begin
        fw_emitter_draw(nieve);
        fw_fill_rect(36, 120, 8, 30, fw_rgb(90, 60, 40));      { antorchas }
        fw_fill_rect(276, 120, 8, 30, fw_rgb(90, 60, 40));
        fw_emitter_draw(fuegoIzq);
        fw_emitter_draw(fuegoDer);
        fw_draw_text_aligned(titulo, 'METEOROS', 160, 40, FW_ALIGN_CENTER, FW_YELLOW);
        if Trunc(fw_scene_time() * 2) mod 2 = 0 then
          fw_draw_text_aligned(letra, 'Enter para jugar', 160, 100, FW_ALIGN_CENTER, FW_WHITE);
        if record_ > 0 then
          fw_draw_text_aligned(letra, Format('Record: %d', [record_]), 160, 150, FW_ALIGN_CENTER, FW_GRAY);
        if fw_was_key_pressed(FW_KEY_ENTER) then fw_scene_go(ESC_JUEGO);
        if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
      end;

      ESC_JUEGO:
      begin
        if fw_scene_entered() then EmpezarPartida;  { solo al llegar desde el menu/fin }
        ActualizarJuego;
        DibujarJuego;
        if fw_was_key_pressed(FW_KEY_P) or fw_was_key_pressed(FW_KEY_ESCAPE) then
        begin
          fw_set_time_scale(0);                     { congela movimiento y particulas }
          fw_scene_push(ESC_PAUSA);
        end;
      end;

      ESC_PAUSA:
      begin
        DibujarJuego;                               { el juego de abajo, quieto }
        fw_fill_rect(0, 0, 320, 180, fw_rgba(0, 0, 0, 150));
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
          fw_scene_go(ESC_MENU);
        end;
      end;

      ESC_FIN:
      begin
        if fw_scene_entered() and (puntos > record_) then record_ := puntos;
        proximoFuego := proximoFuego - fw_delta();
        if proximoFuego <= 0 then                   { fuegos artificiales de colores }
        begin
          proximoFuego := 0.4;
          c := fw_hsv(fw_random_float(0, 360), 0.7, 1, 1);
          fw_emitter_set_colors(fuegosArt, c, c and $FFFFFF00);
          fw_emitter_set_position(fuegosArt, fw_random_float(40, 280), fw_random_float(30, 90));
          fw_emitter_burst(fuegosArt, 50);
        end;
        fw_emitter_draw(fuegosArt);
        fw_draw_text_aligned(titulo, 'FIN', 160, 50, FW_ALIGN_CENTER, FW_RED);
        fw_draw_text_aligned(letra, Format('Puntos: %d   Record: %d', [puntos, record_]), 160, 100, FW_ALIGN_CENTER, FW_WHITE);
        fw_draw_text_aligned(letra, 'Enter: volver al menu', 160, 130, FW_ALIGN_CENTER, FW_GRAY);
        if fw_was_key_pressed(FW_KEY_ENTER) then fw_scene_go(ESC_MENU);
      end;
    end;

  fw_shutdown();
end.
