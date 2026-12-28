{ Ejemplo 58 - Pantalla de carga
  
  El juego anota todo lo que necesita (imagenes, sonidos, musica, una
  letra) y un paso propio: generar el mapa. El motor lo carga de a poco,
  unos milisegundos por frame, y mientras tanto se ve la pantalla de carga
  con su barra. El mapa se genera de a unas filas por frame, asi la barra
  sigue moviendose. Al terminar se muestra lo cargado.
  
    Espacio   campana            M   musica
    R         cargar todo otra vez
    Esc       salir
  
  Novedades: fw_loader_add, fw_loader_add_font, fw_loader_add_step,
  fw_loader_start, fw_loader_clear, fw_loader_set_budget,
  fw_loader_set_min_time, fw_loader_loading, fw_loader_done,
  fw_loader_progress, fw_loader_count, fw_loader_loaded,
  fw_loader_current, fw_loader_failed, fw_loader_failed_path,
  fw_loader_step_pending, fw_loader_step_done, fw_loader_texture,
  fw_loader_sound, fw_loader_music, fw_loader_font, fw_loader_draw. }
program PantallaDeCarga;

uses SysUtils, fw;

const
  ANCHO = 640;
  ALTO  = 360;
  COLUMNAS = 80;
  FILAS    = 36;
  FILAS_POR_FRAME = 2;
  PASO_MAPA = 'generar el mapa';
  CANTIDAD_IMAGENES = 6;
  IMAGENES: array[0..CANTIDAD_IMAGENES - 1] of String = (
    'assets/caballero.png', 'assets/esqueleto.png', 'assets/moneda.png',
    'assets/slime.png', 'assets/mazmorra.png', 'assets/no_existe.png');

var
  letraCarga, letra: FwFont;
  campana: FwSound;
  musica: FwMusic;
  alturas: array[0..FILAS - 1, 0..COLUMNAS - 1] of Single;
  filasHechas: LongInt = 0;
  listo: Boolean = False;

procedure PedirTodo;
var
  i: LongInt;
begin
  fw_loader_clear();
  for i := 0 to CANTIDAD_IMAGENES - 1 do
    fw_loader_add(FW_LOAD_TEXTURE, IMAGENES[i]);
  fw_loader_add(FW_LOAD_SOUND, 'assets/campana.wav');
  fw_loader_add(FW_LOAD_SOUND, 'assets/paso.wav');
  fw_loader_add(FW_LOAD_MUSIC, 'assets/musica_calma.wav');
  fw_loader_add_font('assets/DejaVuSans.ttf', 14);
  fw_loader_add_step(PASO_MAPA);
  fw_loader_set_min_time(1.5);       { que se llegue a ver }
  fw_loader_start();
  filasHechas := 0;
  listo := False;
end;

{ El paso propio: unas filas por frame, y avisa al terminar }
procedure GenerarMapa;
var
  n, col: LongInt;
begin
  for n := 1 to FILAS_POR_FRAME do
  begin
    if filasHechas = FILAS then
      Break;
    for col := 0 to COLUMNAS - 1 do
      alturas[filasHechas, col] := fw_noise_fractal(col * 0.08, filasHechas * 0.08, 4);
    Inc(filasHechas);
  end;
  if filasHechas = FILAS then
    fw_loader_step_done();
end;

{ Ya cargado: se busca cada cosa por su ruta }
procedure TomarLoCargado;
begin
  letra := fw_loader_font('assets/DejaVuSans.ttf', 14);
  campana := fw_loader_sound('assets/campana.wav');
  musica := fw_loader_music('assets/musica_calma.wav');
  listo := True;
end;

procedure DibujarMapa;
var
  fila, col: LongInt;
  altura, lado: Single;
  color: FwColor;
begin
  lado := ANCHO / COLUMNAS;
  for fila := 0 to FILAS - 1 do
    for col := 0 to COLUMNAS - 1 do
    begin
      altura := alturas[fila, col];
      color := fw_rgb(30, 60, 120);
      if altura > 0.45 then
        color := fw_rgb(70, 110, 50);
      if altura > 0.6 then
        color := fw_rgb(110, 100, 80);
      fw_fill_rect(col * lado, fila * 10, lado, 10, color);
    end;
end;

{ La imagen entera dentro de un cuadro de 64x64, sin deformarla }
procedure DibujarEntera(imagen: FwTexture; x, y: Single);
var
  ancho, alto, escala, w, h: Single;
begin
  ancho := fw_texture_width(imagen);
  alto := fw_texture_height(imagen);
  if ancho > alto then escala := 64 / ancho else escala := 64 / alto;
  w := ancho * escala;
  h := alto * escala;
  fw_draw_texture_ex(imagen, 0, 0, ancho, alto, x + (64 - w) / 2, y + (64 - h) / 2, w, h,
                     0, 0, 0, FW_FLIP_NONE, FW_WHITE);
end;

procedure DibujarLoCargado;
var
  i: LongInt;
  imagen: FwTexture;
  x: Single;
begin
  fw_clear(FW_BLACK);
  DibujarMapa;
  for i := 0 to CANTIDAD_IMAGENES - 1 do
  begin
    imagen := fw_loader_texture(IMAGENES[i]);
    x := 30.0 + i * 100.0;
    fw_fill_rect(x - 4, 96, 72, 72, fw_rgba(0, 0, 0, 150));
    if imagen <> FW_NONE then
      DibujarEntera(imagen, x, 100)
    else
      fw_draw_text(letra, 'falta', x + 12, 124, fw_rgb(230, 90, 80));
  end;
  fw_draw_text(letra, Format('cargados: %d   fallaron: %d (%s)',
               [fw_loader_loaded(), fw_loader_failed(), String(fw_loader_failed_path(0))]),
               20, 20, FW_WHITE);
  fw_draw_text(letra, 'Espacio campana   M musica   R cargar otra vez', 20, 330, FW_WHITE);
end;

begin
  if not fw_init('58 - Pantalla de carga', ANCHO, ALTO, 0) then
    Halt(1);
  letraCarga := fw_font_load('assets/DejaVuSans.ttf', 18);   { la de la pantalla, enseguida }
  fw_loader_set_budget(4);
  PedirTodo;

  while fw_frame() do
  begin
    if fw_was_key_pressed(FW_KEY_ESCAPE) then
      fw_quit();

    if fw_loader_loading() then
    begin
      if fw_loader_step_pending(PASO_MAPA) then
        GenerarMapa;
      fw_loader_draw(letraCarga, 'Cargando la cripta...');
      Continue;
    end;
    if not listo then
      TomarLoCargado;

    if fw_was_key_pressed(FW_KEY_SPACE) then
      fw_sound_play(campana);
    if fw_was_key_pressed(FW_KEY_M) then
      fw_music_play(musica, True, 0.5);
    if fw_was_key_pressed(FW_KEY_R) then
      PedirTodo;
    DibujarLoCargado;
  end;

  fw_shutdown();
end.
