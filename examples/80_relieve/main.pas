{ Ejemplo 80 - Relieve: luces con mapas de normales

  Una pared de ladrillos y unas piedras, dibujadas con rectangulos y
  circulos en una textura. El motor saca de su brillo el relieve (un mapa
  de normales): la antorcha ilumina el lado de cada ladrillo que la mira y
  deja en sombra el otro. Una luz azul va y viene sola.

    Mouse        mover la antorcha
    R            relieve si / no
    Arriba/Abajo altura de las luces (bajas = el relieve se marca mas)
    N            ver las normales (lo que lee la luz)
    Esc          salir

  Novedades: fw_texture_normal_map, fw_light_normals_begin,
  fw_light_normals_end, fw_light_set_height, fw_light_set_relief,
  fw_light_relief_supported. }
program Relieve;

uses SysUtils, fw;

const
  ANCHO = 320;
  ALTO = 180;
  LADRILLO_W = 32;
  LADRILLO_H = 16;
  PIEDRAS = 5;

var
  pared, paredNormales: FwTexture;
  conRelieve: Boolean = True;
  verNormales: Boolean = False;
  altura: LongInt = 40;
  orbeX: LongInt = 40;
  orbePaso: LongInt = 2;

{ Tres rectangulos, del borde oscuro al centro claro: lo claro sobresale }
procedure DibujarLadrillo(x, y: Single; brillo: LongInt);
var
  borde, medio, centro: FwColor;
begin
  borde := fw_rgb(brillo div 2, brillo div 4, brillo div 5);
  medio := fw_rgb(brillo, brillo div 2, brillo * 2 div 5);
  centro := fw_rgb(brillo, brillo * 3 div 5, brillo div 2);
  fw_fill_rect(x + 1, y + 1, LADRILLO_W - 2, LADRILLO_H - 2, borde);
  fw_fill_rect(x + 3, y + 3, LADRILLO_W - 6, LADRILLO_H - 6, medio);
  fw_fill_rect(x + 6, y + 5, LADRILLO_W - 12, LADRILLO_H - 10, centro);
end;

procedure DibujarPiedra(x, y, radio: Single);
var
  paso, gris: LongInt;
begin
  for paso := 0 to 7 do
  begin
    gris := 50 + paso * 22;
    fw_fill_circle(x, y, radio * (8 - paso) / 8, fw_rgb(gris, gris, gris - 10));
  end;
end;

{ La pared se dibuja una sola vez en una textura; de ahi sale el relieve }
procedure ArmarPared;
var
  fila, corrido, x, brillo, i: LongInt;
begin
  pared := fw_texture_create(ANCHO, ALTO);
  fw_target_set(pared);
  fw_clear(fw_rgb(28, 24, 22));
  fila := 0;
  while fila * LADRILLO_H < ALTO do
  begin
    corrido := (fila mod 2) * (LADRILLO_W div 2);
    x := -corrido;
    while x < ANCHO do
    begin
      brillo := 150 + (fila * 37 + (x + LADRILLO_W) * 13) mod 60;
      DibujarLadrillo(x, fila * LADRILLO_H, brillo);
      x := x + LADRILLO_W;
    end;
    fila := fila + 1;
  end;
  for i := 0 to PIEDRAS - 1 do
    DibujarPiedra(40.0 + i * 60, 150, 14);
  fw_target_set(FW_NONE);
  paredNormales := fw_texture_normal_map(pared, 3);
end;

procedure Teclas;
begin
  if fw_was_key_pressed(FW_KEY_ESCAPE) then
    fw_quit();
  if fw_was_key_pressed(FW_KEY_R) then
  begin
    conRelieve := not conRelieve;
    if conRelieve then
      fw_light_set_relief(1.0)
    else
      fw_light_set_relief(0.0);
  end;
  if fw_was_key_pressed(FW_KEY_N) then
    verNormales := not verNormales;
  if fw_was_key_pressed(FW_KEY_UP) and (altura < 120) then
    altura := altura + 8;
  if fw_was_key_pressed(FW_KEY_DOWN) and (altura > 8) then
    altura := altura - 8;
  fw_light_set_height(altura);
end;

procedure MoverOrbe;
begin
  orbeX := orbeX + orbePaso;
  if (orbeX <= 40) or (orbeX >= 280) then
    orbePaso := -orbePaso;
end;

procedure DibujarEscena;
begin
  fw_draw_texture(pared, 0, 0);
  fw_light_normals_begin();
  fw_draw_texture(paredNormales, 0, 0);
  fw_light_normals_end();
  fw_light_add(fw_mouse_x(), fw_mouse_y(), 130, fw_rgb(255, 190, 120));
  fw_light_add(orbeX, 60, 90, fw_rgb(90, 140, 255));
  fw_light_draw();
  fw_fill_circle(fw_mouse_x(), fw_mouse_y(), 3, fw_rgb(255, 230, 160));
  fw_fill_circle(orbeX, 60, 3, fw_rgb(180, 210, 255));
end;

procedure DibujarTextos;
var
  linea: AnsiString;
  estado: AnsiString;
begin
  if conRelieve then
    estado := 'si'
  else
    estado := 'no';
  linea := Format('relieve %s (R)  altura %d  N normales', [estado, altura]);
  fw_fill_rect(0, 0, ANCHO, 12, fw_rgba(0, 0, 0, 160));
  fw_draw_debug_text(PChar(linea), 4, 2, FW_WHITE);
  if not fw_light_relief_supported() then
    fw_draw_debug_text('esta PC no tiene shaders: sin relieve', 4, 168, fw_rgb(250, 160, 120));
end;

begin
  if not fw_init('80 - Relieve', ANCHO * 3, ALTO * 3, FW_INIT_RESIZABLE or FW_INIT_SHADERS) then
    Halt(1);
  fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
  fw_light_set_ambient(fw_rgb(30, 28, 40));
  ArmarPared;

  while fw_frame() do
  begin
    Teclas;
    MoverOrbe;
    fw_clear(FW_BLACK);
    if verNormales then
      fw_draw_texture(paredNormales, 0, 0)
    else
      DibujarEscena;
    DibujarTextos;
  end;

  fw_shutdown();
end.
