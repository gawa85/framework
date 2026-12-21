{ Ejemplo 16 - Choques entre cuerpos
  Un nivel hecho solo con cuerpos (sin mapa de Tiled) para ver el modulo solo:
   - SOLIDOS: piso, escalon, cajas apiladas con gravedad, una plataforma
     que se mueve con un tween y un ascensor "solo desde arriba" con velocidad.
     Parado encima de algo que se mueve, viajas con el.
   - CONTACTOS con etiqueta: monedas (se juntan) y un enemigo (pisalo desde
     arriba; si te toca de costado volves al inicio).
   - CAPAS: el enemigo es un fantasma para las cajas (las atraviesa), pero no
     para el piso ni para vos.
  F1 muestra las cajas de colision. Novedades: fw_body_set_solid,
  fw_body_set_layers, fw_body_set_tag, fw_body_ground, fw_body_contact_*,
  fw_body_find_contact. }
program ChoquesEntreCuerpos;

uses SysUtils, fw;

const
  { Etiquetas (numeros del juego, el motor no les da significado) }
  TAG_JUGADOR = 1; TAG_ENEMIGO = 2; TAG_MONEDA = 3; TAG_MUNDO = 4; TAG_CAJA = 5; TAG_PLATAFORMA = 6;
  { Capas (bits) }
  CAPA_MUNDO = 1; CAPA_CAJAS = 2; CAPA_JUGADOR = 4; CAPA_ENEMIGOS = 8; CAPA_ITEMS = 16;
  TODAS = $FFFFFFFF;
  MONEDAS_TOTAL = 6;
  POS_MONEDAS: array[0..MONEDAS_TOTAL - 1, 0..1] of Single =
    ((24, 30), (80, 95), (130, 95), (200, 40), (270, 110), (300, 110));

var
  piso, escalon, plataforma, ascensor, enemigo, yo, otro, pisando: FwBody;
  idaVuelta: FwTween;
  cajas: array[0..2] of FwBody;
  monedas: array[0..MONEDAS_TOTAL - 1] of FwBody;
  i, k, juntadas: LongInt;
  dir: Single;
  que: String;

function Solido(x, y, w, h: Single; modo, tag: LongInt): FwBody;
begin
  Result := fw_body_create(x, y, w, h);
  fw_body_set_solid(Result, modo);
  fw_body_set_tag(Result, tag);
  fw_body_set_layers(Result, CAPA_MUNDO, TODAS);
end;

procedure Dibujar(b: FwBody; color: FwColor);
begin
  if b <> FW_NONE then
    fw_fill_rect(fw_body_x(b), fw_body_y(b), fw_body_w(b), fw_body_h(b), color);
end;

function Nombre(tag: LongInt): String;
begin
  case tag of
    TAG_MUNDO: Result := 'piso';
    TAG_CAJA: Result := 'una caja';
    TAG_PLATAFORMA: Result := 'una plataforma';
  else
    Result := '?';
  end;
end;

begin
  if not fw_init('16 - Choques entre cuerpos', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX);
  fw_set_clear_color(fw_rgb(30, 34, 52));

  { Mundo: solidos quietos }
  piso := Solido(0, 164, 320, 16, FW_SOLID_FULL, TAG_MUNDO);
  escalon := Solido(230, 132, 90, 32, FW_SOLID_FULL, TAG_MUNDO);
  Solido(-10, -100, 10, 280, FW_SOLID_FULL, TAG_MUNDO);       { paredes invisibles }
  Solido(320, -100, 10, 280, FW_SOLID_FULL, TAG_MUNDO);

  { Plataforma movida con un tween (por posicion) y ascensor por velocidad }
  plataforma := Solido(60, 112, 48, 6, FW_SOLID_FULL, TAG_PLATAFORMA);
  idaVuelta := fw_tween_create(50, 160, 3, FW_EASE_IN_OUT_SINE, FW_TWEEN_PINGPONG);
  ascensor := Solido(185, 60, 36, 4, FW_SOLID_TOP, TAG_PLATAFORMA);
  fw_body_set_velocity_y(ascensor, 30);

  { Cajas: solidas y con gravedad, se apilan solas }
  for i := 0 to 2 do
  begin
    cajas[i] := fw_body_create(20 + i * 3, 60 + i * 30, 14, 14);
    fw_body_set_solid(cajas[i], FW_SOLID_FULL);
    fw_body_set_gravity(cajas[i], 900, 400);
    fw_body_set_tag(cajas[i], TAG_CAJA);
    fw_body_set_layers(cajas[i], CAPA_CAJAS, CAPA_MUNDO or CAPA_CAJAS);
  end;

  { Monedas: no solidas, solo se detectan }
  for i := 0 to MONEDAS_TOTAL - 1 do
  begin
    monedas[i] := fw_body_create(POS_MONEDAS[i, 0], POS_MONEDAS[i, 1], 6, 6);
    fw_body_set_tag(monedas[i], TAG_MONEDA);
    fw_body_set_layers(monedas[i], CAPA_ITEMS, CAPA_JUGADOR);
  end;

  { Enemigo: choca con el mundo, atraviesa las cajas }
  enemigo := fw_body_create(150, 140, 12, 12);
  fw_body_set_gravity(enemigo, 900, 400);
  fw_body_set_tag(enemigo, TAG_ENEMIGO);
  fw_body_set_layers(enemigo, CAPA_ENEMIGOS, CAPA_MUNDO or CAPA_JUGADOR);
  dir := -1;

  { Jugador }
  yo := fw_body_create(180, 140, 10, 14);
  fw_body_set_gravity(yo, 900, 400);
  fw_body_set_tag(yo, TAG_JUGADOR);
  fw_body_set_layers(yo, CAPA_JUGADOR, TODAS);
  fw_body_set_jump_assist(yo, 0.1, 0.12);
  fw_action_bind_key('izquierda', FW_KEY_LEFT);
  fw_action_bind_key('izquierda', FW_KEY_A);
  fw_action_bind_axis('izquierda', FW_AXIS_LEFT_X, -1);
  fw_action_bind_key('derecha', FW_KEY_RIGHT);
  fw_action_bind_key('derecha', FW_KEY_D);
  fw_action_bind_axis('derecha', FW_AXIS_LEFT_X, +1);
  fw_action_bind_key('saltar', FW_KEY_SPACE);
  fw_action_bind_pad('saltar', FW_PAD_A);

  juntadas := 0;

  while fw_frame() do
  begin
    { Mover las plataformas }
    fw_body_set_position(plataforma, fw_tween_value(idaVuelta), 112);
    if fw_body_y(ascensor) < 60 then fw_body_set_velocity_y(ascensor, 30);
    if fw_body_y(ascensor) > 128 then fw_body_set_velocity_y(ascensor, -30);

    { Jugador }
    fw_body_set_velocity_x(yo, fw_action_axis('izquierda', 'derecha') * 100);
    if fw_action_pressed('saltar') then fw_body_jump(yo, 300);
    if fw_action_released('saltar') then fw_body_cut_jump(yo, 0.45);

    { Monedas: las que empezamos a tocar este frame }
    for i := 0 to fw_body_contact_count(yo) - 1 do
    begin
      otro := fw_body_contact(yo, i);
      if fw_body_contact_began(yo, i) and (fw_body_tag(otro) = TAG_MONEDA) then
      begin
        for k := 0 to MONEDAS_TOTAL - 1 do
          if monedas[k] = otro then monedas[k] := FW_NONE;
        fw_body_free(otro);
        Inc(juntadas);
      end;
    end;

    { Enemigo: patrulla y se da vuelta contra las paredes }
    if enemigo <> FW_NONE then
    begin
      if fw_body_on_wall(enemigo) then dir := -dir;
      fw_body_set_velocity_x(enemigo, dir * 40);
      if fw_body_find_contact(yo, TAG_ENEMIGO) <> FW_NONE then
      begin
        if (fw_body_vy(yo) > 0) and (fw_body_y(yo) + 14 <= fw_body_y(enemigo) + 6) then
        begin
          fw_body_free(enemigo);                 { pisado }
          enemigo := FW_NONE;
          fw_body_set_velocity_y(yo, -220);
        end
        else
        begin
          fw_body_set_position(yo, 180, 140);    { tocado: al inicio }
          fw_body_set_velocity(yo, 0, 0);
        end;
      end;
    end;

    { Dibujar }
    Dibujar(piso, fw_rgb(70, 80, 110));
    Dibujar(escalon, fw_rgb(70, 80, 110));
    Dibujar(plataforma, fw_rgb(120, 200, 255));
    Dibujar(ascensor, fw_rgb(255, 200, 90));
    for i := 0 to 2 do Dibujar(cajas[i], fw_rgb(170, 110, 60));
    for i := 0 to MONEDAS_TOTAL - 1 do Dibujar(monedas[i], fw_rgb(255, 220, 40));
    Dibujar(enemigo, fw_rgba(230, 80, 90, 200));
    Dibujar(yo, fw_rgb(120, 240, 140));

    pisando := fw_body_ground(yo);
    if pisando <> FW_NONE then que := Nombre(fw_body_tag(pisando))
    else if fw_body_on_floor(yo) then que := '?'
    else que := 'nada';
    fw_draw_debug_text(Format('Monedas %d/%d   pisando: %s', [juntadas, MONEDAS_TOTAL, que]), 4, 4, FW_WHITE);
    fw_draw_debug_text('F1: cajas de colision', 4, 170, fw_rgb(150, 150, 170));
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
  end;

  fw_shutdown();
end.
