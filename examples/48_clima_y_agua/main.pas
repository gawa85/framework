{ Ejemplo 48 - Clima que cambia y agua que refleja
  
  Un patio de noche con charcos y barro. El caballero se refleja en el agua
  (fw_water: la imagen espejada se ondula y se tine), deja ondas al pisarla
  y huellas en el barro (fw_decal). El clima cambia de a poco: lluvia
  inclinada por el viento, niebla en bancos que se mueven y tormenta con
  relampagos que iluminan todo un instante (fw_weather).
  
    WASD / flechas   mover al caballero
    1                despejado
    2                lluvia
    3                tormenta (lluvia, viento y relampagos)
    4                niebla
    L                un relampago ahora
    Esc              salir
  
  Arte: 0x72, "16x16 DungeonTileset II" (CC0).
  
  Novedades: fw_weather_set_rain, fw_weather_set_wind, fw_weather_set_fog,
  fw_weather_set_storm, fw_weather_set_transition, fw_weather_lightning,
  fw_weather_lightning_level, fw_weather_lightning_started, fw_weather_draw,
  fw_water_setup, fw_water_set_color, fw_water_set_waves, fw_water_is_at,
  fw_water_ripple, fw_water_begin, fw_water_reflect, fw_water_end. }
program ClimaYAgua;

uses Math, fw;

const
  ANCHO_PANTALLA = 320;
  ALTO_PANTALLA  = 192;
  ZOOM_VENTANA   = 4;
  BALDOSA        = 16;
  VELOCIDAD      = 60;      { pixeles por segundo }
  EN_EL_AGUA     = 0.6;     { el agua y el barro frenan }
  CAMBIO_CLIMA   = 3;       { segundos que tarda en cambiar }
  PASO           = 0.3;     { segundos entre pisadas }
  FAROL_X        = 100;
  FAROL_PIE      = 52;

  { '~' agua, ',' barro, '.' piedra }
  PLANO =
    '....................' + #10 +
    '....................' + #10 +
    '...~~~~.......,,,...' + #10 +
    '..~~~~~~~....,,,,,..' + #10 +
    '..~~~~~~~.....,,,...' + #10 +
    '...~~~~~............' + #10 +
    '....................' + #10 +
    '..........~~~~~.....' + #10 +
    '.........~~~~~~~....' + #10 +
    '..........~~~~~.....' + #10 +
    '....................' + #10 +
    '....................' + #10;

  CLIMAS: array[0..3] of PChar = ('clima: despejado (1-4, L)', 'clima: lluvia (1-4, L)',
                                  'clima: tormenta (1-4, L)', 'clima: niebla (1-4, L)');

var
  mapa: FwGrid;
  hojaCaballero: FwTexture;
  caballero: FwAnimator;
  caballeroX: Single = 120;
  caballeroY: Single = 122;
  hastaElPaso: Single = 0;
  clima: LongInt = 0;
  cartel: Single = 0;        { segundos que queda el cartel del trueno }
  dt: Single;

procedure CambiarClima(nuevo: LongInt);
begin
  clima := nuevo;
  case clima of
    1: fw_weather_set_rain(0.5);
    2: fw_weather_set_rain(1.0);
  else
    fw_weather_set_rain(0);
  end;
  if clima = 2 then fw_weather_set_wind(-0.6) else fw_weather_set_wind(-0.15);
  case clima of
    3: fw_weather_set_fog(0.9, fw_rgb(70, 76, 92));
    2: fw_weather_set_fog(0.3, fw_rgb(70, 76, 92));
  else
    fw_weather_set_fog(0, fw_rgb(70, 76, 92));
  end;
  if clima = 2 then fw_weather_set_storm(10) else fw_weather_set_storm(0);
end;

function EnElMapa(x, y: Single; tipos: PChar): Boolean;
begin
  Result := fw_grid_is(mapa, fw_grid_col_at(mapa, x, y), fw_grid_row_at(mapa, x, y), tipos);
end;

{ Caminar: el agua deja ondas y el barro huellas }
procedure MoverCaballero(dt: Single);
var
  frena: Single;
  camina: Boolean;
begin
  if EnElMapa(caballeroX, caballeroY, '~,') then frena := EN_EL_AGUA else frena := 1;
  caballeroX := caballeroX + fw_axis_x() * VELOCIDAD * frena * dt;
  caballeroY := caballeroY + fw_axis_y() * VELOCIDAD * frena * dt;
  caballeroX := fw_clamp(caballeroX, 8, ANCHO_PANTALLA - 8);
  caballeroY := fw_clamp(caballeroY, 28, ALTO_PANTALLA - 2);
  camina := (fw_axis_x() <> 0) or (fw_axis_y() <> 0);
  if camina then fw_anim_play(caballero, 'correr') else fw_anim_play(caballero, 'quieto');

  hastaElPaso := hastaElPaso - dt;
  if camina and (hastaElPaso <= 0) then
  begin
    hastaElPaso := PASO;
    if fw_water_is_at(caballeroX, caballeroY) then
      fw_water_ripple(caballeroX, caballeroY)
    else if EnElMapa(caballeroX, caballeroY, ',') then
      fw_decal_splat(caballeroX, caballeroY, 1, fw_rgba(40, 28, 16, 200));
  end;
end;

procedure DibujarPiso;
var
  fila, col, tipo: LongInt;
  color: FwColor;
begin
  for fila := 0 to fw_grid_rows(mapa) - 1 do
    for col := 0 to fw_grid_cols(mapa) - 1 do
    begin
      tipo := fw_grid_get(mapa, col, fila);
      if (col + fila) mod 2 = 1 then color := fw_rgb(64, 62, 66) else color := fw_rgb(56, 54, 60);
      if tipo = Ord('~') then color := fw_rgb(30, 42, 62);
      if tipo = Ord(',') then color := fw_rgb(58, 44, 30);
      fw_fill_rect(col * BALDOSA, fila * BALDOSA, BALDOSA, BALDOSA, color);
      if tipo = Ord('.') then
        fw_fill_rect(col * BALDOSA, fila * BALDOSA + BALDOSA - 1, BALDOSA, 1, fw_rgb(40, 38, 44));
    end;
end;

{ Un farol: un poste y una llama }
procedure DibujarFarol(x, pie: Single);
begin
  fw_fill_rect(x - 1, pie - 30, 3, 30, fw_rgb(30, 28, 32));
  fw_fill_rect(x - 3, pie - 36, 7, 6, fw_rgb(250, 190, 90));
end;

{ Lo que se ve en el agua: el caballero y el farol, espejados }
procedure DibujarReflejos;
begin
  fw_water_begin();
  fw_water_reflect(hojaCaballero, fw_anim_frame(caballero) * 16.0, 0, 16, 28,
                   Round(caballeroX) - 8, Round(caballeroY) - 28, 16, 28, FW_FLIP_NONE, FW_WHITE);
  fw_fill_rect(FAROL_X - 1, FAROL_PIE, 3, 30, fw_rgb(30, 28, 32));          { el farol, al reves }
  fw_fill_rect(FAROL_X - 3, FAROL_PIE + 30, 7, 6, fw_rgb(250, 190, 90));
  fw_water_end();
end;

procedure DibujarLuces;
var
  relampago: Single;
  luz: LongInt;
begin
  { el relampago aclara la noche }
  relampago := fw_weather_lightning_level();
  luz := Trunc(44 + 170 * relampago);
  fw_light_set_ambient(fw_rgb(luz, luz, Trunc(Min(255, luz * 1.3))));
  fw_light_add(FAROL_X, FAROL_PIE - 33, 80, fw_rgba(255, 180, 100, 255));
  fw_light_add(caballeroX, caballeroY - 10, 50, fw_rgba(150, 150, 190, 160));
  fw_light_draw();
end;

procedure DibujarInterfaz;
begin
  fw_draw_debug_text(CLIMAS[clima], 4, 4, FW_WHITE);
  if cartel > 0 then
    fw_draw_debug_text('TRUENO', ANCHO_PANTALLA - 52, 4, fw_rgb(220, 220, 255));
end;

begin
  if not fw_init('48 - Clima y agua', ANCHO_PANTALLA * ZOOM_VENTANA,
                 ALTO_PANTALLA * ZOOM_VENTANA, 0) then
    Halt(1);
  fw_set_logical_size(ANCHO_PANTALLA, ALTO_PANTALLA, FW_SCALE_PIXEL);
  mapa := fw_grid_from_text(PLANO);
  fw_grid_set_cell_size(mapa, BALDOSA, BALDOSA);
  hojaCaballero := fw_texture_load('assets/caballero.png');
  caballero := fw_anim_create(hojaCaballero, 16, 28);
  fw_anim_add(caballero, 'quieto', 0, 4, 6, True);
  fw_anim_add(caballero, 'correr', 4, 4, 12, True);
  fw_anim_set_origin(caballero, 8, 28);

  fw_water_setup(mapa, '~');
  fw_water_set_color(fw_rgba(150, 175, 215, 190));
  fw_water_set_waves(1, 6, 4);
  fw_decal_setup(0, 0, ANCHO_PANTALLA, ALTO_PANTALLA);
  fw_weather_set_transition(CAMBIO_CLIMA);
  CambiarClima(1);
  fw_post_set_vignette(0.8, fw_rgb(4, 4, 10));

  while fw_frame() do
  begin
    dt := fw_delta();

    { entrada }
    if fw_was_key_pressed(FW_KEY_ESCAPE) then
      fw_quit();
    if fw_was_key_pressed(FW_KEY_1) then CambiarClima(0);
    if fw_was_key_pressed(FW_KEY_2) then CambiarClima(1);
    if fw_was_key_pressed(FW_KEY_3) then CambiarClima(2);
    if fw_was_key_pressed(FW_KEY_4) then CambiarClima(3);
    if fw_was_key_pressed(FW_KEY_L) then fw_weather_lightning();

    { logica }
    MoverCaballero(dt);
    if fw_weather_lightning_started() then cartel := 1;
    cartel := cartel - dt;

    { dibujo }
    fw_clear(FW_BLACK);
    DibujarPiso;
    fw_decal_draw();
    DibujarReflejos;
    DibujarFarol(FAROL_X, FAROL_PIE);
    fw_anim_draw(caballero, Round(caballeroX), Round(caballeroY), FW_FLIP_NONE);
    DibujarLuces;
    fw_weather_draw();
    fw_post_draw();

    { interfaz }
    DibujarInterfaz;
  end;

  fw_shutdown();
end.
