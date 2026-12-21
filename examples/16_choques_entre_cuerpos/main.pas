{ Ejemplo 16 - Choques entre cuerpos

  Un nivel hecho solo con cuerpos (sin mapa de Tiled) para ver el modulo solo.

    Flechas / A D / stick    caminar
    Espacio                  saltar (tambien el boton A del mando)
    F1                       ver las cajas de colision

   - SOLIDOS: piso, escalon, cajas apiladas con gravedad, una plataforma
     que se mueve con un tween y un ascensor "solo desde arriba" con velocidad.
     Parado encima de algo que se mueve, viajas con el.
   - CONTACTOS con etiqueta: monedas (se juntan) y un enemigo (pisalo desde
     arriba; si te toca de costado volves al inicio).
   - CAPAS: el enemigo es un fantasma para las cajas (las atraviesa), pero no
     para el piso ni para vos.

  Novedades: fw_body_set_solid, fw_body_set_layers, fw_body_set_tag,
  fw_body_ground, fw_body_contact_*, fw_body_find_contact. }
program ChoquesEntreCuerpos;

uses SysUtils, fw;

const
  ANCHO_VISTA    = 320;     { pixeles del mundo que entran en la pantalla }
  ALTO_VISTA     = 180;

  { Etiquetas: numeros del juego, el motor no les da significado }
  TAG_JUGADOR    = 1;
  TAG_ENEMIGO    = 2;
  TAG_MONEDA     = 3;
  TAG_MUNDO      = 4;
  TAG_CAJA       = 5;
  TAG_PLATAFORMA = 6;

  { Capas: un bit cada una. Un cuerpo esta en una capa y choca con otras. }
  CAPA_MUNDO     = 1;
  CAPA_CAJAS     = 2;
  CAPA_JUGADOR   = 4;
  CAPA_ENEMIGOS  = 8;
  CAPA_ITEMS     = 16;
  TODAS          = $FFFFFFFF;

  TOTAL_CAJAS    = 3;
  TOTAL_MONEDAS  = 6;
  GRAVEDAD       = 900;     { pixeles por segundo, cada segundo }
  CAIDA_MAXIMA   = 400;     { pixeles por segundo }
  VELOCIDAD      = 100;     { del jugador, pixeles por segundo }
  SALTO          = 300;     { pixeles por segundo, hacia arriba }
  REBOTE         = 220;     { el salto que da al pisar al enemigo }
  COYOTE         = 0.1;     { segundos para saltar despues de dejar el borde }
  BUFFER         = 0.12;    { segundos que se recuerda un salto apretado antes de caer }
  SALTO_CORTO    = 0.45;    { al soltar, la subida queda en esta parte }
  INICIO_X       = 180;     { donde aparece el jugador }
  INICIO_Y       = 140;
  ALTO_JUGADOR   = 14;
  ALTO_ENEMIGO   = 12;
  VELOCIDAD_ENEMIGO  = 40;
  VELOCIDAD_ASCENSOR = 30;
  ASCENSOR_ARRIBA    = 60;  { el ascensor va y viene entre estas alturas }
  ASCENSOR_ABAJO     = 128;
  ALTURA_PLATAFORMA  = 112;

var
  piso: FwBody;
  escalon: FwBody;
  plataforma: FwBody;                       { se mueve por posicion, con un tween }
  idaYVuelta: FwTween;                      { la x de la plataforma }
  ascensor: FwBody;                         { se mueve por velocidad }
  cajas: array[0..TOTAL_CAJAS - 1] of FwBody;
  monedas: array[0..TOTAL_MONEDAS - 1] of FwBody;   { FW_NONE = ya juntada }
  enemigo: FwBody;                          { FW_NONE = ya pisado }
  direccionEnemigo: Single = -1;            { -1 izquierda, 1 derecha }
  jugador: FwBody;
  juntadas: LongInt = 0;

function CrearSolido(x, y, ancho, alto: Single; modo, etiqueta: LongInt): FwBody;
begin
  Result := fw_body_create(x, y, ancho, alto);
  fw_body_set_solid(Result, modo);
  fw_body_set_tag(Result, etiqueta);
  fw_body_set_layers(Result, CAPA_MUNDO, TODAS);
end;

{ Solidos quietos, la plataforma y el ascensor (que solo frena desde arriba). }
procedure CrearMundo;
begin
  piso := CrearSolido(0, 164, 320, 16, FW_SOLID_FULL, TAG_MUNDO);
  escalon := CrearSolido(230, 132, 90, 32, FW_SOLID_FULL, TAG_MUNDO);
  CrearSolido(-10, -100, 10, 280, FW_SOLID_FULL, TAG_MUNDO);    { paredes invisibles }
  CrearSolido(320, -100, 10, 280, FW_SOLID_FULL, TAG_MUNDO);

  plataforma := CrearSolido(60, ALTURA_PLATAFORMA, 48, 6, FW_SOLID_FULL, TAG_PLATAFORMA);
  idaYVuelta := fw_tween_create(50, 160, 3, FW_EASE_IN_OUT_SINE, FW_TWEEN_PINGPONG);
  ascensor := CrearSolido(185, ASCENSOR_ARRIBA, 36, 4, FW_SOLID_TOP, TAG_PLATAFORMA);
  fw_body_set_velocity_y(ascensor, VELOCIDAD_ASCENSOR);
end;

{ Solidas y con gravedad: se apilan solas. }
procedure CrearCajas;
var i: LongInt;
begin
  for i := 0 to TOTAL_CAJAS - 1 do
  begin
    cajas[i] := fw_body_create(20 + i * 3, 60 + i * 30, 14, 14);
    fw_body_set_solid(cajas[i], FW_SOLID_FULL);
    fw_body_set_gravity(cajas[i], GRAVEDAD, CAIDA_MAXIMA);
    fw_body_set_tag(cajas[i], TAG_CAJA);
    fw_body_set_layers(cajas[i], CAPA_CAJAS, CAPA_MUNDO or CAPA_CAJAS);
  end;
end;

{ No son solidas: solo se detecta cuando el jugador las toca. }
procedure CrearMonedas;
const
  LUGARES: array[0..TOTAL_MONEDAS - 1, 0..1] of Single =
    ((24, 30), (80, 95), (130, 95), (200, 40), (270, 110), (300, 110));
var i: LongInt;
begin
  for i := 0 to TOTAL_MONEDAS - 1 do
  begin
    monedas[i] := fw_body_create(LUGARES[i, 0], LUGARES[i, 1], 6, 6);
    fw_body_set_tag(monedas[i], TAG_MONEDA);
    fw_body_set_layers(monedas[i], CAPA_ITEMS, CAPA_JUGADOR);
  end;
end;

{ Choca con el mundo y con el jugador, pero atraviesa las cajas. }
procedure CrearEnemigo;
begin
  enemigo := fw_body_create(150, 140, 12, ALTO_ENEMIGO);
  fw_body_set_gravity(enemigo, GRAVEDAD, CAIDA_MAXIMA);
  fw_body_set_tag(enemigo, TAG_ENEMIGO);
  fw_body_set_layers(enemigo, CAPA_ENEMIGOS, CAPA_MUNDO or CAPA_JUGADOR);
end;

procedure CrearJugador;
begin
  jugador := fw_body_create(INICIO_X, INICIO_Y, 10, ALTO_JUGADOR);
  fw_body_set_gravity(jugador, GRAVEDAD, CAIDA_MAXIMA);
  fw_body_set_tag(jugador, TAG_JUGADOR);
  fw_body_set_layers(jugador, CAPA_JUGADOR, TODAS);
  fw_body_set_jump_assist(jugador, COYOTE, BUFFER);
end;

procedure DefinirAcciones;
begin
  fw_action_bind_key('izquierda', FW_KEY_LEFT);
  fw_action_bind_key('izquierda', FW_KEY_A);
  fw_action_bind_axis('izquierda', FW_AXIS_LEFT_X, -1);

  fw_action_bind_key('derecha', FW_KEY_RIGHT);
  fw_action_bind_key('derecha', FW_KEY_D);
  fw_action_bind_axis('derecha', FW_AXIS_LEFT_X, +1);

  fw_action_bind_key('saltar', FW_KEY_SPACE);
  fw_action_bind_pad('saltar', FW_PAD_A);
end;

{ La plataforma se pone en su lugar; al ascensor se le da vuelta la velocidad. }
procedure MoverPlataformas;
begin
  fw_body_set_position(plataforma, fw_tween_value(idaYVuelta), ALTURA_PLATAFORMA);
  if fw_body_y(ascensor) < ASCENSOR_ARRIBA then
    fw_body_set_velocity_y(ascensor, VELOCIDAD_ASCENSOR);
  if fw_body_y(ascensor) > ASCENSOR_ABAJO then
    fw_body_set_velocity_y(ascensor, -VELOCIDAD_ASCENSOR);
end;

procedure MoverJugador;
begin
  fw_body_set_velocity_x(jugador, fw_action_axis('izquierda', 'derecha') * VELOCIDAD);
  if fw_action_pressed('saltar') then
    fw_body_jump(jugador, SALTO);
  if fw_action_released('saltar') then
    fw_body_cut_jump(jugador, SALTO_CORTO);
end;

{ Solo cuentan las monedas que el jugador empezo a tocar en este frame. }
procedure JuntarMonedas;
var i, k: LongInt; otro: FwBody;
begin
  for i := 0 to fw_body_contact_count(jugador) - 1 do
  begin
    otro := fw_body_contact(jugador, i);
    if not fw_body_contact_began(jugador, i) or (fw_body_tag(otro) <> TAG_MONEDA) then
      Continue;
    for k := 0 to TOTAL_MONEDAS - 1 do
      if monedas[k] = otro then
        monedas[k] := FW_NONE;
    fw_body_free(otro);
    Inc(juntadas);
  end;
end;

{ Patrulla y se da vuelta contra las paredes. Pisado desde arriba, se va;
  si toca al jugador de costado, el jugador vuelve al inicio. }
procedure MoverEnemigo;
var cayendo: Boolean; pies, mitadEnemigo: Single;
begin
  if enemigo = FW_NONE then Exit;
  if fw_body_on_wall(enemigo) then
    direccionEnemigo := -direccionEnemigo;
  fw_body_set_velocity_x(enemigo, direccionEnemigo * VELOCIDAD_ENEMIGO);
  if fw_body_find_contact(jugador, TAG_ENEMIGO) = FW_NONE then Exit;

  cayendo := fw_body_vy(jugador) > 0;
  pies := fw_body_y(jugador) + ALTO_JUGADOR;
  mitadEnemigo := fw_body_y(enemigo) + ALTO_ENEMIGO / 2;
  if cayendo and (pies <= mitadEnemigo) then
  begin
    fw_body_free(enemigo);                          { pisado }
    enemigo := FW_NONE;
    fw_body_set_velocity_y(jugador, -REBOTE);
  end
  else
  begin
    fw_body_set_position(jugador, INICIO_X, INICIO_Y);
    fw_body_set_velocity(jugador, 0, 0);
  end;
end;

procedure DibujarCuerpo(cuerpo: FwBody; color: FwColor);
begin
  if cuerpo = FW_NONE then Exit;
  fw_fill_rect(fw_body_x(cuerpo), fw_body_y(cuerpo), fw_body_w(cuerpo), fw_body_h(cuerpo), color);
end;

procedure DibujarMundo;
var i: LongInt;
begin
  DibujarCuerpo(piso, fw_rgb(70, 80, 110));
  DibujarCuerpo(escalon, fw_rgb(70, 80, 110));
  DibujarCuerpo(plataforma, fw_rgb(120, 200, 255));
  DibujarCuerpo(ascensor, fw_rgb(255, 200, 90));
  for i := 0 to TOTAL_CAJAS - 1 do
    DibujarCuerpo(cajas[i], fw_rgb(170, 110, 60));
  for i := 0 to TOTAL_MONEDAS - 1 do
    DibujarCuerpo(monedas[i], fw_rgb(255, 220, 40));
  DibujarCuerpo(enemigo, fw_rgba(230, 80, 90, 200));
  DibujarCuerpo(jugador, fw_rgb(120, 240, 140));
end;

function NombreDe(etiqueta: LongInt): String;
begin
  case etiqueta of
    TAG_MUNDO:      Result := 'piso';
    TAG_CAJA:       Result := 'una caja';
    TAG_PLATAFORMA: Result := 'una plataforma';
  else
    Result := '?';
  end;
end;

{ fw_body_ground dice sobre que cuerpo esta parado; "?" si esta en el piso
  pero no sobre un cuerpo. }
function QuePisa: String;
var pisando: FwBody;
begin
  pisando := fw_body_ground(jugador);
  if pisando <> FW_NONE then
    Exit(NombreDe(fw_body_tag(pisando)));
  if fw_body_on_floor(jugador) then
    Exit('?');
  Result := 'nada';
end;

procedure DibujarInterfaz;
begin
  fw_draw_debug_text(Format('Monedas %d/%d   pisando: %s', [juntadas, TOTAL_MONEDAS, QuePisa]),
                     4, 4, FW_WHITE);
  fw_draw_debug_text('F1: cajas de colision', 4, 170, fw_rgb(150, 150, 170));
end;

begin
  if not fw_init('16 - Choques entre cuerpos', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(ANCHO_VISTA, ALTO_VISTA, FW_SCALE_LETTERBOX);
  fw_set_clear_color(fw_rgb(30, 34, 52));

  CrearMundo;
  CrearCajas;
  CrearMonedas;
  CrearEnemigo;
  CrearJugador;
  DefinirAcciones;

  while fw_frame() do
  begin
    { logica }
    MoverPlataformas;
    MoverJugador;
    JuntarMonedas;
    MoverEnemigo;

    { dibujo }
    DibujarMundo;

    { interfaz }
    DibujarInterfaz;
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
  end;

  fw_shutdown();
end.
