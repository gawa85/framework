{ Ejemplo 61 - Atlas de texturas
  
  Miles de sprites de 8 imagenes distintas, mezclados: cada dibujo usa otra
  imagen que el anterior. Con las imagenes sueltas la placa de video tiene
  que cambiar de textura todo el tiempo; con el atlas las 8 estan en una
  sola textura grande y los dibujos van en tandas. El juego usa los mismos
  handles en los dos casos.
  
    A           sueltas / atlas
    + y -       mas o menos sprites
    P           ver la pagina del atlas
    Esc         salir
  
  Novedades: fw_atlas_begin, fw_atlas_add, fw_atlas_add_texture,
  fw_atlas_end, fw_atlas_page_count, fw_atlas_page, fw_texture_page. }
program AtlasDeTexturas;

uses SysUtils, fw;

const
  ANCHO = 800;
  ALTO  = 450;
  IMAGENES = 8;
  MAX_SPRITES = 20000;
  RUTAS: array[0..IMAGENES - 1] of String = (
    'assets/caballero.png', 'assets/esqueleto.png', 'assets/slime.png', 'assets/moneda.png',
    'assets/arbol.png', 'assets/bloque.png', 'assets/pasto.png', 'assets/heroe.png');
  ANCHO_CUADRO: array[0..IMAGENES - 1] of Single = (16, 16, 16, 16, 24, 32, 32, 16);

type
  TSprite = record
    x, y, vx, vy: Double;          { Double: mismas cuentas que en Python }
    imagen: LongInt;
  end;

var
  letra: FwFont;
  sueltas, delAtlas: array[0..IMAGENES - 1] of FwTexture;
  sprites: array[0..MAX_SPRITES - 1] of TSprite;
  cantidad: LongInt = 5000;
  conAtlas: Boolean = True;
  verPagina: Boolean = False;

{ Las mismas imagenes dos veces: sueltas y en un atlas }
procedure Cargar;
var
  i: LongInt;
begin
  for i := 0 to IMAGENES - 1 do
    sueltas[i] := fw_texture_load(RUTAS[i]);
  fw_atlas_begin(256);
  for i := 0 to IMAGENES - 1 do
    delAtlas[i] := fw_atlas_add(RUTAS[i]);
  fw_atlas_end();
end;

procedure PrepararSprites;
var
  i: LongInt;
begin
  for i := 0 to MAX_SPRITES - 1 do
  begin
    sprites[i].x := fw_random_float(0, ANCHO - 32);
    sprites[i].y := fw_random_float(0, ALTO - 40);
    sprites[i].vx := fw_random_float(-60, 60);
    sprites[i].vy := fw_random_float(-60, 60);
    sprites[i].imagen := i mod IMAGENES;        { mezclados: siempre cambia }
  end;
end;

procedure Mover(dt: Double);
var
  i: LongInt;
begin
  for i := 0 to cantidad - 1 do
    with sprites[i] do
    begin
      x := x + vx * dt;
      y := y + vy * dt;
      if (x < 0) or (x > ANCHO - 32) then
        vx := -vx;
      if (y < 0) or (y > ALTO - 40) then
        vy := -vy;
    end;
end;

procedure DibujarSprites;
var
  i: LongInt;
  imagen: FwTexture;
  altoImagen, anchoImagen: Single;
begin
  for i := 0 to cantidad - 1 do
  begin
    if conAtlas then
      imagen := delAtlas[sprites[i].imagen]
    else
      imagen := sueltas[sprites[i].imagen];
    altoImagen := fw_texture_height(imagen);
    anchoImagen := ANCHO_CUADRO[sprites[i].imagen];
    fw_draw_texture_ex(imagen, 0, 0, anchoImagen, altoImagen, sprites[i].x, sprites[i].y,
                       anchoImagen, altoImagen, 0, 0, 0, FW_FLIP_NONE, FW_WHITE);
  end;
end;

procedure DibujarDatos;
var
  modo: String;
begin
  fw_fill_rect(0, 0, ANCHO, 52, fw_rgba(0, 0, 0, 200));
  if conAtlas then modo := 'ATLAS' else modo := 'sueltas';
  fw_draw_text(letra, Format('%d sprites   %s   paginas del atlas: %d',
               [cantidad, modo, fw_atlas_page_count()]), 10, 6, FW_WHITE);
  if not fw_replay_is_active() then           { cambia en cada maquina: no en la repeticion }
    fw_draw_text(letra, Format('%d cuadros por segundo', [fw_fps()]), 10, 28,
                 fw_rgb(240, 220, 120));
  fw_draw_text(letra, 'A: sueltas/atlas   + -: cantidad   P: ver pagina', 440, 28,
               fw_rgb(180, 180, 180));
end;

procedure DibujarPagina;
begin
  fw_fill_rect(ANCHO - 280, 60, 272, 272, fw_rgb(60, 20, 60));
  fw_draw_texture(fw_texture_page(delAtlas[0]), ANCHO - 272, 68);
end;

begin
  if not fw_init('61 - Atlas', ANCHO, ALTO, FW_INIT_NO_VSYNC) then
    Halt(1);
  letra := fw_font_load('assets/DejaVuSans.ttf', 15);
  Cargar;
  PrepararSprites;

  while fw_frame() do
  begin
    if fw_was_key_pressed(FW_KEY_ESCAPE) then
      fw_quit();
    if fw_was_key_pressed(FW_KEY_A) then
      conAtlas := not conAtlas;
    if fw_was_key_pressed(FW_KEY_P) then
      verPagina := not verPagina;
    if fw_was_key_pressed(FW_KEY_EQUALS) or fw_was_key_pressed(FW_KEY_KP_PLUS) then
      if cantidad + 2500 > MAX_SPRITES then cantidad := MAX_SPRITES else Inc(cantidad, 2500);
    if fw_was_key_pressed(FW_KEY_MINUS) or fw_was_key_pressed(FW_KEY_KP_MINUS) then
      if cantidad - 2500 < 0 then cantidad := 0 else Dec(cantidad, 2500);
    Mover(fw_delta());

    fw_clear(fw_rgb(30, 30, 38));
    DibujarSprites;
    if verPagina then
      DibujarPagina;
    DibujarDatos;
  end;

  fw_shutdown();
end.
