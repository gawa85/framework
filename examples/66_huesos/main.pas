{ Ejemplo 66 - Animacion por huesos
  
  El caballero viene de DragonBones (assets/caballero_ske.json + atlas):
  huesos, piezas y tres animaciones. El motor interpola las llaves, mezcla
  una animacion con la siguiente y avisa cuando pasa un "paso" o un
  "golpe". El tentaculo de la derecha esta armado en codigo: siete huesos
  encadenados y una animacion de llaves de giro. El casco mira al mouse
  (un desvio sumado a la animacion) y el arma se cambia sin tocar la
  animacion. assets/generar_caballero.py arma los archivos.
  
    A / D        caminar
    J            atacar (si la punta del arma llega, el tentaculo se encoge)
    1 / 2        espada / hacha
    Tab          ver los huesos
    Esc          salir
  
  Novedades: fw_skeleton_load_dragonbones, fw_skeleton_create,
  fw_skeleton_add_bone, fw_skeleton_add_part, fw_skeleton_key_turn,
  fw_skeleton_key_scale, fw_skeleton_play, fw_skeleton_update,
  fw_skeleton_draw, fw_skeleton_poll_event, fw_skeleton_bone_x,
  fw_skeleton_bone_offset, fw_skeleton_set_display. }
program AnimacionPorHuesos;

uses SysUtils, fw;

const
  ANCHO          = 480;
  ALTO           = 270;
  PISO           = 214;
  ESCALA         = 3;
  VELOCIDAD      = 70;
  TENTACULO_X    = 400;
  SEGMENTOS      = 7;
  LARGO_SEGMENTO = 13;
  { giro de cada llave; cada hueso del tentaculo arranca una llave mas adelante }
  ONDAS: array[0..3] of Single = (0, 14, 0, -14);

var
  caballero, tentaculo: FwSkeleton;
  caballeroX: Double = 150;          { Double: igual que en Python }
  mirandoIzquierda: Boolean = False;
  verHuesos: Boolean = False;
  pasos: LongInt = 0;
  golpesDados: LongInt = 0;
  destello: LongInt = 0;             { cuadros que queda la chispa }
  chispaX: Single = 0;
  chispaY: Single = 0;
  dt: Single;

{ El tentaculo en codigo: una cadena de huesos, cada uno con su pedazo }
procedure ArmarTentaculo;
var
  segmento: FwTexture;
  nombre, padre: String;
  i, llave: LongInt;
  largo, giro, giroLlave: Single;
begin
  segmento := fw_texture_load('assets/segmento.png');
  padre := '';
  tentaculo := fw_skeleton_create();
  for i := 0 to SEGMENTOS - 1 do
  begin
    nombre := Format('s%d', [i]);
    if i = 0 then
    begin
      largo := 0;
      giro := -90;                       { el primero apunta arriba }
    end
    else
    begin
      largo := LARGO_SEGMENTO;
      giro := 0;
    end;
    fw_skeleton_add_bone(tentaculo, nombre, padre, largo, 0, giro, LARGO_SEGMENTO);
    fw_skeleton_add_part(tentaculo, nombre, nombre, segmento, 0, 0, 16, 10, 7, 0, 0);
    for llave := 0 to 4 do
    begin
      giroLlave := ONDAS[(llave + i) mod 4];
      fw_skeleton_key_turn(tentaculo, 'ondular', nombre, llave * 0.5, giroLlave);
    end;
    padre := nombre;
  end;
  { encogerse: la base se aplasta y vuelve }
  fw_skeleton_key_scale(tentaculo, 'doler', 's0', 0, 1, 1);
  fw_skeleton_key_scale(tentaculo, 'doler', 's0', 0.125, 0.5, 1.25);
  fw_skeleton_key_scale(tentaculo, 'doler', 's0', 0.5, 1, 1);
  fw_skeleton_play(tentaculo, 'ondular', True);
end;

function Atacando: Boolean;
var
  esAtaque: Boolean;
begin
  esAtaque := fw_skeleton_animation(caballero) = 'atacar';
  Result := esAtaque and not fw_skeleton_finished(caballero);
end;

procedure MoverCaballero(paso: Single);
var
  eje: Single;
begin
  if fw_was_key_pressed(FW_KEY_J) and not Atacando then
    fw_skeleton_play(caballero, 'atacar', False);
  if Atacando then
    Exit;
  eje := fw_axis_x();
  if eje <> 0 then
  begin
    caballeroX := fw_clamp(caballeroX + Double(eje) * VELOCIDAD * paso, 40, ANCHO - 40);
    mirandoIzquierda := eje < 0;
    fw_skeleton_play(caballero, 'caminar', True);
  end
  else
    fw_skeleton_play(caballero, 'quieto', True);
end;

{ El casco mira al mouse: un giro que se suma a lo que haga la animacion }
procedure MirarAlMouse;
var
  cascoX, cascoY, angulo, giro: Single;
begin
  cascoX := fw_skeleton_bone_x(caballero, 'cabeza', 0);
  cascoY := fw_skeleton_bone_y(caballero, 'cabeza', 0);
  angulo := fw_angle_to(cascoX, cascoY, fw_mouse_x(), fw_mouse_y());
  if mirandoIzquierda then
    angulo := 180 - angulo;
  giro := fw_clamp(fw_angle_difference(0, angulo), -25, 25);
  fw_skeleton_bone_offset(caballero, 'cabeza', 0, 0, giro);
end;

{ Los avisos de la animacion: pasos y el momento del golpe }
procedure LeerAvisos;
var
  aviso: String;
  distancia: Single;
begin
  aviso := fw_skeleton_poll_event(caballero);
  while aviso <> '' do
  begin
    if aviso = 'paso' then
      Inc(pasos);
    if aviso = 'golpe' then
    begin
      chispaX := fw_skeleton_bone_x(caballero, 'arma', 1);
      chispaY := fw_skeleton_bone_y(caballero, 'arma', 1);
      destello := 12;
      distancia := chispaX - TENTACULO_X;
      if (distancia > -50) and (distancia < 50) then
      begin
        Inc(golpesDados);
        fw_skeleton_play(tentaculo, 'doler', False);
      end;
    end;
    aviso := fw_skeleton_poll_event(caballero);
  end;
  if (fw_skeleton_animation(tentaculo) = 'doler') and fw_skeleton_finished(tentaculo) then
    fw_skeleton_play(tentaculo, 'ondular', True);
end;

procedure Dibujar;
begin
  fw_clear(fw_rgb(26, 22, 30));
  fw_fill_rect(0, PISO, ANCHO, ALTO - PISO, fw_rgb(44, 36, 40));
  fw_draw_line(0, PISO, ANCHO, PISO, fw_rgb(80, 64, 66));
  fw_skeleton_draw(tentaculo, TENTACULO_X, PISO, ESCALA - 1, False);
  fw_skeleton_draw(caballero, caballeroX, PISO, ESCALA, mirandoIzquierda);
  if verHuesos then
  begin
    fw_skeleton_draw_bones(caballero, fw_rgb(255, 230, 60));
    fw_skeleton_draw_bones(tentaculo, fw_rgb(120, 255, 120));
  end;
  if destello > 0 then
    fw_fill_circle(chispaX, chispaY, destello * 0.5, fw_rgb(255, 240, 160));

  fw_draw_debug_text(Format('animacion %-8s  pasos %d  golpes %d',
                     [fw_skeleton_animation(caballero), pasos, golpesDados]),
                     6, 6, fw_rgb(230, 220, 200));
  fw_draw_debug_text('A/D caminar  J atacar  1/2 arma  Tab huesos', 6, ALTO - 14,
                     fw_rgb(150, 140, 130));
end;

begin
  if not fw_init('66 - Animacion por huesos', ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(ANCHO, ALTO, FW_SCALE_LETTERBOX);
  caballero := fw_skeleton_load_dragonbones('assets/caballero_ske.json', '');
  if caballero = 0 then
  begin
    WriteLn('No se pudo cargar el caballero: ', fw_last_error());
    fw_shutdown();
    Halt(1);
  end;
  ArmarTentaculo;

  while fw_frame() do
  begin
    dt := fw_delta();
    if fw_was_key_pressed(FW_KEY_ESCAPE) then
      fw_quit();
    if fw_was_key_pressed(FW_KEY_TAB) then
      verHuesos := not verHuesos;
    if fw_was_key_pressed(FW_KEY_1) then
      fw_skeleton_set_display(caballero, 'arma', 0);
    if fw_was_key_pressed(FW_KEY_2) then
      fw_skeleton_set_display(caballero, 'arma', 1);
    MoverCaballero(dt);
    fw_skeleton_update(caballero, dt);
    fw_skeleton_update(tentaculo, dt);
    MirarAlMouse;
    LeerAvisos;
    if destello > 0 then
      Dec(destello);
    Dibujar;
  end;

  fw_shutdown();
end.
