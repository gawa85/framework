{ Ejemplo 38 - Hojas de sprites de Aseprite

  Un caballero camina y prueba la espada contra unos munecos de paja, en
  una sala isometrica con antorchas. Todo el arte viene de Aseprite.

    Flechas / WASD   caminar
    Espacio          atacar
    H                ver el origen y la zona de golpe
    Esc              salir

  assets/caballero.json es lo que exporta Aseprite (Archivo > Exportar hoja
  de sprites, con "Etiquetas" y "Slices"). Cada etiqueta es una animacion
  con sus tiempos por cuadro. Las que terminan en _S, _SO, _O, _NO o _N
  forman una sola animacion de 5 direcciones: el lado derecho se espeja.
  El slice "golpe" marca la punta de la espada solo en el cuadro que
  lastima: el codigo no sabe nada de cuadros ni de pixeles de la hoja.
  (assets/generar_assets.py dibuja las hojas en el mismo formato.)

  Novedades: fw_anim_load_aseprite, fw_anim_copy, fw_iso_draw_anim,
  fw_anim_slice_has, fw_anim_slice_x, fw_anim_slice_y, fw_anim_slice_w,
  fw_anim_slice_h, fw_anim_frame_changed, fw_anim_frame_index. }
program HojasAseprite;

uses SysUtils, fw;

const
  LADO_SALA       = 10;     { casillas por lado }
  NUM_MUNECOS     = 3;
  NUM_ANTORCHAS   = 4;
  VELOCIDAD       = 70;     { pixeles por segundo, en pantalla }
  TIEMPO_SACUDIDA = 0.3;    { segundos que tiembla un muneco golpeado }
  ANCHO_MUNECO    = 14;     { lo que ocupa en pantalla, en pixeles }
  ALTO_MUNECO     = 26;

type
  TMuneco = record
    col, fila: Single;
    sacudida: Single;                { segundos que le quedan temblando }
    golpes: LongInt;
  end;

var
  caballero: FwAnimator;
  caballeroX, caballeroY: Single;    { los pies, en pixeles del mundo }
  antorchas: array[0..NUM_ANTORCHAS - 1] of FwAnimator;
  munecos: array[0..NUM_MUNECOS - 1] of TMuneco;
  verAyuda: Boolean = False;         { H: origen y zona de golpe }
  antorcha: FwAnimator;
  dt: Single;
  quiereAtacar: Boolean;

{ Las antorchas son copias: comparten imagen y cuadros, cada una con su tiempo. }
procedure CrearAntorchas(antorcha: FwAnimator);
var
  i: LongInt;
begin
  for i := 0 to NUM_ANTORCHAS - 1 do
  begin
    antorchas[i] := fw_anim_copy(antorcha);
    fw_anim_play(antorchas[i], 'arder');
    fw_anim_set_speed(antorchas[i], 0.8 + 0.15 * i);   { que no titilen juntas }
  end;
end;

procedure CrearMunecos;
var
  i: LongInt;
begin
  for i := 0 to NUM_MUNECOS - 1 do
  begin
    munecos[i].col := 3.0 + 2.0 * i;
    munecos[i].fila := 3.0;
    munecos[i].sacudida := 0;
    munecos[i].golpes := 0;
  end;
end;

{ Un ataque empezado no se corta: hasta que termina, no camina. }
function EstaAtacando: Boolean;
begin
  Result := (fw_anim_current(caballero) = 'atacar') and not fw_anim_finished(caballero);
end;

{ Se mueve en pantalla y el animador elige la direccion (y el espejo). }
procedure Caminar(dt: Single);
var
  ejeX, ejeY, nuevaX, nuevaY, col, fila: Single;
  adentro: Boolean;
begin
  ejeX := fw_axis_x();
  ejeY := fw_axis_y();
  if (ejeX = 0) and (ejeY = 0) then
  begin
    fw_anim_play(caballero, 'quieto');
    Exit;
  end;
  fw_anim_face(caballero, ejeX, ejeY);
  fw_anim_play(caballero, 'caminar');
  nuevaX := caballeroX + ejeX * VELOCIDAD * dt;
  nuevaY := caballeroY + ejeY * VELOCIDAD * dt;
  col := fw_iso_col_at(nuevaX, nuevaY);
  fila := fw_iso_row_at(nuevaX, nuevaY);
  adentro := (col > 0.3) and (fila > 0.3) and (col < LADO_SALA - 0.3) and (fila < LADO_SALA - 0.3);
  if adentro then
  begin
    caballeroX := nuevaX;
    caballeroY := nuevaY;
  end;
end;

{ El golpe cuenta una sola vez: cuando empieza el cuadro que tiene "golpe". }
procedure RevisarGolpe;
var
  i: LongInt;
  golpeX, golpeY, golpeAncho, golpeAlto, piesX, piesY: Single;
  toca: Boolean;
begin
  if not fw_anim_frame_changed(caballero) or not fw_anim_slice_has(caballero, 'golpe') then
    Exit;
  golpeX := caballeroX + fw_anim_slice_x(caballero, 'golpe');
  golpeY := caballeroY + fw_anim_slice_y(caballero, 'golpe');
  golpeAncho := fw_anim_slice_w(caballero, 'golpe');
  golpeAlto := fw_anim_slice_h(caballero, 'golpe');
  for i := 0 to NUM_MUNECOS - 1 do
  begin
    piesX := fw_iso_to_world_x(munecos[i].col, munecos[i].fila, 0);
    piesY := fw_iso_to_world_y(munecos[i].col, munecos[i].fila, 0);
    toca := fw_rects_overlap(golpeX, golpeY, golpeAncho, golpeAlto,
                             piesX - ANCHO_MUNECO / 2, piesY - ALTO_MUNECO,
                             ANCHO_MUNECO, ALTO_MUNECO);
    if toca then
    begin
      munecos[i].sacudida := TIEMPO_SACUDIDA;
      munecos[i].golpes := munecos[i].golpes + 1;
    end;
  end;
end;

procedure ActualizarMunecos(dt: Single);
var
  i: LongInt;
begin
  for i := 0 to NUM_MUNECOS - 1 do
    if munecos[i].sacudida > 0 then
      munecos[i].sacudida := munecos[i].sacudida - dt;
end;

{ Piso a cuadros y paredes al fondo, con dos antorchas en cada pared. }
procedure DibujarSala;
var
  col, fila, i: LongInt;
  color: FwColor;
begin
  for fila := 0 to LADO_SALA - 1 do
    for col := 0 to LADO_SALA - 1 do
    begin
      color := fw_rgb(92, 84, 76);
      if (col + fila) mod 2 = 1 then
        color := fw_rgb(84, 76, 70);
      fw_iso_draw_diamond(col, fila, 0, color, True);
    end;
  for i := 0 to LADO_SALA - 1 do
  begin
    fw_iso_draw_box(i, -1, 0, 1, 30, fw_rgb(70, 64, 80));
    fw_iso_draw_box(-1, i, 0, 1, 30, fw_rgb(62, 56, 72));
  end;
  fw_iso_draw_anim(antorchas[0], 3, 0, 12, FW_FLIP_NONE);
  fw_iso_draw_anim(antorchas[1], 7, 0, 12, FW_FLIP_NONE);
  fw_iso_draw_anim(antorchas[2], 0, 3, 12, FW_FLIP_NONE);
  fw_iso_draw_anim(antorchas[3], 0, 7, 12, FW_FLIP_NONE);
end;

{ Los munecos son cajas de color; el golpeado tiembla y se pone rojo. }
procedure DibujarMunecos;
var
  i: LongInt;
  temblor: Single;
  color: FwColor;
begin
  for i := 0 to NUM_MUNECOS - 1 do
  begin
    temblor := 0;
    color := fw_rgb(200, 170, 90);
    if munecos[i].sacudida > 0 then
    begin
      temblor := fw_random_float(-0.05, 0.05);
      color := fw_rgb(230, 90, 70);
    end;
    fw_iso_draw_box(munecos[i].col - 0.5 + temblor, munecos[i].fila - 0.5, 0, 0.4, 24, color);
  end;
end;

{ El caballero, ordenado con todo lo demas por la profundidad de sus pies. }
procedure DibujarCaballero;
var
  col, fila: Single;
begin
  col := fw_iso_col_at(caballeroX, caballeroY);
  fila := fw_iso_row_at(caballeroX, caballeroY);
  fw_iso_draw_anim(caballero, col - 0.5, fila - 0.5, 0, FW_FLIP_NONE);
end;

procedure DibujarAyuda;
var
  x, y, ancho, alto: Single;
begin
  fw_draw_circle(caballeroX, caballeroY, 2, fw_rgb(90, 200, 255));
  if fw_anim_slice_has(caballero, 'golpe') then
  begin
    x := caballeroX + fw_anim_slice_x(caballero, 'golpe');
    y := caballeroY + fw_anim_slice_y(caballero, 'golpe');
    ancho := fw_anim_slice_w(caballero, 'golpe');
    alto := fw_anim_slice_h(caballero, 'golpe');
    fw_draw_rect(x, y, ancho, alto, fw_rgb(255, 60, 60));
  end;
end;

procedure DibujarInterfaz;
var
  i: LongInt;
begin
  fw_draw_debug_text('Animacion: ' + fw_anim_current(caballero) + '  cuadro '
                     + IntToStr(fw_anim_frame_index(caballero)), 4, 4, FW_WHITE);
  for i := 0 to NUM_MUNECOS - 1 do
    fw_draw_debug_text('Muneco ' + IntToStr(i + 1) + ': ' + IntToStr(munecos[i].golpes) + ' golpes',
                       4, 16 + 10 * i, fw_rgb(230, 210, 150));
  fw_draw_debug_text('Espacio: atacar  H: ver golpe', 4, 170, fw_rgb(220, 220, 230));
end;

begin
  if not fw_init('38 - Hojas de Aseprite', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX);
  fw_iso_setup(32, 16);

  caballero := fw_anim_load_aseprite('assets/caballero.json');
  antorcha := fw_anim_load_aseprite('assets/antorcha.json');
  if (caballero = FW_NONE) or (antorcha = FW_NONE) then
  begin
    WriteLn('Faltan las hojas: ', fw_last_error());
    fw_shutdown();
    Halt(1);
  end;
  CrearAntorchas(antorcha);
  CrearMunecos;
  caballeroX := fw_iso_to_world_x(5, 7, 0);
  caballeroY := fw_iso_to_world_y(5, 7, 0);
  fw_anim_play(caballero, 'quieto');

  while fw_frame() do
  begin
    dt := fw_delta();

    { entrada }
    if fw_was_key_pressed(FW_KEY_H) then verAyuda := not verAyuda;
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
    quiereAtacar := fw_was_key_pressed(FW_KEY_SPACE);

    { logica }
    if not EstaAtacando then
    begin
      if quiereAtacar then
      begin
        fw_anim_play(caballero, 'atacar');
        fw_anim_restart(caballero);
      end
      else
        Caminar(dt);
    end;
    RevisarGolpe;
    ActualizarMunecos(dt);

    { dibujo }
    fw_clear(fw_rgb(24, 20, 28));
    fw_camera_follow(caballeroX, caballeroY - 16, 6);
    DibujarSala;
    DibujarMunecos;
    DibujarCaballero;
    fw_iso_flush();
    if verAyuda then
      DibujarAyuda;

    { interfaz }
    fw_camera_reset();
    DibujarInterfaz;
  end;

  fw_shutdown();
end.
