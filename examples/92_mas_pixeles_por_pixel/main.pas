{ Ejemplo 92 - Mas pixeles por pixel

  El juego mide 320x180, pero cada pixel logico puede tener 1, 2, 3 o 4
  pixeles de verdad por lado. Las cuentas no cambian; lo que se dibuja a
  medio pixel (el damero fino, la pelota que avanza un cuarto de pixel por
  cuadro) se ve recien con mas detalle. Asi una figura dibujada al doble,
  a escala 0.5, se ve con todo su detalle.

    1 2 3 4    pixeles de verdad por pixel logico
    Espacio    frenar la pelota (se puede cambiar en Opciones > Teclas)
    Esc        opciones: ventana, resolucion y teclas

  Novedades: fw_set_pixel_detail, fw_pixel_detail, fw_window_display_width,
  fw_window_display_height. }
program MasPixelesPorPixel;

uses SysUtils, fw;

const
  ANCHO = 320;
  ALTO = 180;
  LADO_DAMERO = 32;      { cuadritos de medio pixel por lado }
  RECORRIDO = 480;       { cuadros que tarda la pelota en cruzar }

var
  cuadro: LongInt = 0;            { cuadros que lleva andando la pelota }
  en_opciones: Boolean = False;   { el menu de opciones esta abierto }
  zoom: LongInt;

{ La ventana mas grande que entra en el monitor (de a 320x180) }
function ZoomQueEntra: LongInt;
var
  ancho_monitor, alto_monitor, veces: LongInt;
begin
  ancho_monitor := fw_window_display_width();
  alto_monitor := fw_window_display_height();
  if ancho_monitor <= 0 then
    Exit(4);
  veces := 1;
  while ((veces + 1) * ANCHO <= ancho_monitor) and ((veces + 1) * ALTO <= alto_monitor) do
    veces := veces + 1;
  Result := veces;
end;

procedure PrepararControles;
begin
  fw_action_bind_key('frenar', FW_KEY_SPACE);
  fw_action_bind_pad('frenar', FW_PAD_A);
  fw_savegame_set_folder(fw_save_path('fw-ejemplos', '92_mas_pixeles_por_pixel'));
  fw_options_add_action('frenar', 'Frenar la pelota');
  fw_options_load();
end;

procedure Teclas;
begin
  if fw_was_key_pressed(FW_KEY_1) then      fw_set_pixel_detail(1);
  if fw_was_key_pressed(FW_KEY_2) then      fw_set_pixel_detail(2);
  if fw_was_key_pressed(FW_KEY_3) then      fw_set_pixel_detail(3);
  if fw_was_key_pressed(FW_KEY_4) then      fw_set_pixel_detail(4);
  if fw_was_key_pressed(FW_KEY_ESCAPE) then en_opciones := True;
end;

{ Cuadritos de medio pixel: con un pixel de verdad por pixel logico no entran }
procedure DibujarDamero(x, y: Single);
var
  fila, col: LongInt;
begin
  fw_fill_rect(x - 2, y - 2, LADO_DAMERO div 2 + 4, LADO_DAMERO div 2 + 4, fw_rgb(40, 40, 52));
  for fila := 0 to LADO_DAMERO - 1 do
    for col := 0 to LADO_DAMERO - 1 do
      if (fila + col) mod 2 = 0 then
        fw_fill_rect(x + col * 0.5, y + fila * 0.5, 0.5, 0.5, fw_rgb(220, 210, 180));
end;

{ Una escalera de medio pixel de alto por escalon }
procedure DibujarRampa(x, y: Single);
var
  paso: LongInt;
begin
  for paso := 0 to 39 do
    fw_fill_rect(x + paso, y - paso * 0.5, 1, 0.5, fw_rgb(150, 200, 230));
end;

{ La pelota avanza un cuarto de pixel por cuadro }
procedure DibujarPelota;
var
  x: Single;
begin
  x := 40 + (cuadro mod RECORRIDO) * 0.25;
  fw_fill_rect(x, 140, 3, 3, fw_rgb(240, 120, 80));
  fw_draw_line(40, 146, 40 + RECORRIDO * 0.25, 146, fw_rgb(70, 70, 90));
end;

procedure DibujarInterfaz;
var
  detalle: LongInt;
  texto: AnsiString;
begin
  detalle := fw_pixel_detail();
  texto := Format('Detalle %d: se dibuja en %dx%d', [detalle, ANCHO * detalle, ALTO * detalle]);
  fw_draw_debug_text(PChar(texto), 8, 8, fw_rgb(220, 220, 230));
  fw_draw_debug_text('1-4 detalle Espacio frena Esc opciones', 8, ALTO - 14,
                     fw_rgb(130, 130, 150));
end;

begin
  if not fw_init('92 - Mas pixeles por pixel', ANCHO * 4, ALTO * 4, FW_INIT_RESIZABLE) then
    Halt(1);
  zoom := ZoomQueEntra;
  fw_window_set_size(ANCHO * zoom, ALTO * zoom);
  fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
  PrepararControles;

  while fw_frame() do
  begin
    { menu }
    if en_opciones then
    begin
      fw_clear(fw_rgb(16, 16, 22));
      if fw_options_menu('Opciones') then
        en_opciones := False;
      Continue;
    end;

    { entrada }
    Teclas;

    { logica }
    if not fw_action_down('frenar') then
      cuadro := cuadro + 1;

    { dibujo }
    fw_clear(fw_rgb(16, 16, 22));
    DibujarDamero(40, 40);
    DibujarRampa(120, 100);
    DibujarPelota;

    { interfaz }
    DibujarInterfaz;
  end;

  fw_shutdown();
end.
