{ Ejemplo 15 - Acciones, animaciones con nombre, ayudas de salto y depuracion

  Cuatro piezas del motor sobre el nivel del ejemplo 13.

    Flechas / A D / stick    caminar
    Espacio                  saltar (tambien el boton A del mando)
    C                        cambiar la tecla de saltar
    F1                       panel de depuracion

   - ACCIONES: el codigo pregunta por "saltar" o "derecha", no por teclas;
     cada accion junta teclado, joystick y stick.
   - ANIMACIONES con nombre: "quieto", "caminar", "aire".
   - AYUDAS DE SALTO: coyote (saltar apenas dejaste el borde), buffer (un
     salto apretado justo antes de caer no se pierde) y salto corto al soltar.
   - F1: panel de depuracion (cajas de colision y estado de cada modulo).

  Novedades: fw_action_*, fw_anim_*, fw_body_set_jump_assist / fw_body_jump /
  fw_body_cut_jump, fw_debug_is_enabled. }
program AccionesYAnimaciones;

uses SysUtils, fw;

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
  COYOTE       = 0.1;     { segundos para saltar despues de dejar el borde }
  BUFFER       = 0.12;    { segundos que se recuerda un salto apretado antes de caer }
  SALTO_CORTO  = 0.45;    { al soltar, la subida queda en esta parte }

var
  mapa: FwTilemap;
  imagenHeroe: FwTexture;               { 4 cuadros de 16x24 }
  animacion: FwAnimator;                { elige el cuadro de imagenHeroe }
  heroe: FwBody;                        { el cuerpo: gravedad y choques }
  inicioX, inicioY: Single;             { objeto "inicio" del mapa }
  direccion: Single = 0;                { -1 izquierda, 1 derecha, 0 quieto }
  espejo: LongInt = FW_FLIP_NONE;       { el dibujo mira a la derecha }
  esperandoTecla: Boolean = False;      { despues de C, hasta que se apriete otra }

{ Las acciones se definen una vez; despues el juego solo pregunta por nombre. }
procedure DefinirAcciones;
begin
  fw_action_bind_key('izquierda', FW_KEY_LEFT);
  fw_action_bind_key('izquierda', FW_KEY_A);
  fw_action_bind_pad('izquierda', FW_PAD_DPAD_LEFT);
  fw_action_bind_axis('izquierda', FW_AXIS_LEFT_X, -1);

  fw_action_bind_key('derecha', FW_KEY_RIGHT);
  fw_action_bind_key('derecha', FW_KEY_D);
  fw_action_bind_pad('derecha', FW_PAD_DPAD_RIGHT);
  fw_action_bind_axis('derecha', FW_AXIS_LEFT_X, +1);

  fw_action_bind_key('saltar', FW_KEY_SPACE);
  fw_action_bind_pad('saltar', FW_PAD_A);
end;

{ nombre, primer cuadro, cuantos cuadros, cuadros por segundo, se repite }
procedure DefinirAnimaciones;
begin
  animacion := fw_anim_create(imagenHeroe, ANCHO_CUADRO, ALTO_CUADRO);
  fw_anim_add(animacion, 'quieto', 0, 1, 1, FW_TRUE);
  fw_anim_add(animacion, 'caminar', 0, 4, 10, FW_TRUE);
  fw_anim_add(animacion, 'aire', 1, 1, 1, FW_TRUE);
end;

procedure CrearHeroe;
var inicio, suelo, plataformas: LongInt;
begin
  inicio := fw_tilemap_object_find(mapa, 'inicio');
  inicioX := fw_tilemap_object_x(mapa, inicio);
  inicioY := fw_tilemap_object_y(mapa, inicio);
  heroe := fw_body_create(inicioX, inicioY, ANCHO_HEROE, ALTO_HEROE);
  fw_body_set_gravity(heroe, GRAVEDAD, CAIDA_MAXIMA);
  suelo := fw_tilemap_layer_find(mapa, 'suelo');
  plataformas := fw_tilemap_layer_find(mapa, 'plataformas');
  fw_body_set_tilemap(heroe, mapa, suelo, plataformas);
  fw_body_set_jump_assist(heroe, COYOTE, BUFFER);
end;

{ Despues de C, la proxima tecla que se apriete pasa a ser la de saltar. }
procedure CambiarTeclaDeSaltar;
var tecla: LongInt;
begin
  if not esperandoTecla then
  begin
    if fw_was_key_pressed(FW_KEY_C) then
      esperandoTecla := True;
    Exit;
  end;
  tecla := fw_last_key_pressed();
  if (tecla = FW_KEY_UNKNOWN) or (tecla = FW_KEY_C) then Exit;
  fw_action_clear('saltar');
  fw_action_bind_key('saltar', tecla);
  fw_action_bind_pad('saltar', FW_PAD_A);      { el mando no se pierde }
  esperandoTecla := False;
end;

{ Solo acciones: aca no aparece ninguna tecla. }
procedure MoverHeroe;
begin
  direccion := fw_action_axis('izquierda', 'derecha');
  fw_body_set_velocity_x(heroe, direccion * VELOCIDAD);
  if direccion < 0 then espejo := FW_FLIP_H;
  if direccion > 0 then espejo := FW_FLIP_NONE;
  if fw_action_pressed('saltar') then
    fw_body_jump(heroe, SALTO);                { salta si puede, ahora o enseguida }
  if fw_action_released('saltar') then
    fw_body_cut_jump(heroe, SALTO_CORTO);
end;

{ fw_anim_play no reinicia la animacion si ya es la que se esta viendo. }
procedure ElegirAnimacion;
begin
  if not fw_body_on_floor(heroe) then
    fw_anim_play(animacion, 'aire')
  else if direccion <> 0 then
    fw_anim_play(animacion, 'caminar')
  else
    fw_anim_play(animacion, 'quieto');
end;

procedure DibujarInterfaz;
begin
  fw_camera_reset();
  fw_fill_rect(0, 166, ANCHO_VISTA, 14, fw_rgba(0, 0, 0, 140));
  if esperandoTecla then
    fw_draw_debug_text('Apreta la nueva tecla de SALTAR...', 4, 169, FW_WHITE)
  else if fw_debug_is_enabled() then   { el panel de F1 lo pone el motor solo }
    fw_draw_debug_text('F1: ocultar depuracion   C: tecla de saltar', 4, 169, FW_WHITE)
  else
    fw_draw_debug_text('F1: depuracion   C: tecla de saltar', 4, 169, FW_WHITE);
end;

begin
  if not fw_init('15 - Acciones y animaciones', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(ANCHO_VISTA, ALTO_VISTA, FW_SCALE_LETTERBOX);
  fw_set_clear_color(fw_rgb(120, 180, 230));

  mapa := fw_tilemap_load('assets/nivel.tmx');
  imagenHeroe := fw_texture_load('assets/heroe.png');
  if (mapa = FW_NONE) or (imagenHeroe = FW_NONE) then
  begin
    WriteLn('Faltan archivos: ', fw_last_error());
    fw_shutdown();
    Halt(1);
  end;
  DefinirAcciones;
  DefinirAnimaciones;
  CrearHeroe;
  fw_camera_set_bounds(0, 0, fw_tilemap_width(mapa), fw_tilemap_height(mapa));

  while fw_frame() do
  begin
    { entrada }
    CambiarTeclaDeSaltar;
    MoverHeroe;

    { logica }
    if fw_body_y(heroe) > fw_tilemap_height(mapa) then
      fw_body_set_position(heroe, inicioX, inicioY);     { se cayo en un pozo }
    ElegirAnimacion;
    fw_camera_follow(fw_body_x(heroe) + ANCHO_HEROE / 2, fw_body_y(heroe) + ALTO_HEROE / 2, 8);

    { dibujo: el dibujo es mas grande que el cuerpo, se corre para centrarlo }
    fw_tilemap_draw(mapa);
    fw_anim_draw(animacion, fw_body_x(heroe) - 3, fw_body_y(heroe) - 4, espejo);

    { interfaz }
    DibujarInterfaz;
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
  end;

  fw_shutdown();
end.
