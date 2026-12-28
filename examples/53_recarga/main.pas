{ Ejemplo 53 - Cambiar el arte y los datos sin cerrar el juego

  Con el ejemplo abierto, edita assets/caballero.png con cualquier editor
  de imagenes y guarda: el dibujo cambia en pantalla. Lo mismo con
  assets/escena.json (el color de fondo, el titulo y las cajas): el juego
  se entera y lo vuelve a leer. Ideal mientras se hace el juego; para la
  version final se apaga.

    H          prender / apagar la recarga sola
    R          mirar ya si algo cambio
    Esc        salir

  Novedades: fw_hotreload_enable, fw_hotreload_enabled,
  fw_hotreload_set_interval, fw_hotreload_check, fw_hotreload_count,
  fw_hotreload_last, fw_watch_file, fw_watch_changed, fw_watch_forget. }
program Recarga;

uses SysUtils, fw;

const
  ANCHO_PANTALLA = 640;
  ALTO_PANTALLA  = 360;
  ESCENA         = 'assets/escena.json';
  ZOOM           = 3;

var
  letra: FwFont;
  caballero: FwTexture;
  escenaDatos: FwData = 0;    { lo que se lee de escena.json }
  ancho, alto: Single;

function ColorDe(const camino: String): FwColor;
var
  rgb: array[0..2] of LongInt;
  i: LongInt;
begin
  for i := 0 to 2 do
    rgb[i] := Round(fw_data_get_number(escenaDatos, Format('%s[%d]', [camino, i]), 255));
  Result := fw_rgb(rgb[0], rgb[1], rgb[2]);
end;

{ Si el archivo esta mal escrito se queda la escena de antes }
procedure LeerEscena;
var
  nueva: FwData;
begin
  nueva := fw_data_load(ESCENA);
  if nueva = 0 then
  begin
    fw_log(FW_LOG_WARN, fw_last_error());
    Exit;
  end;
  if escenaDatos <> 0 then
    fw_data_free(escenaDatos);
  escenaDatos := nueva;
end;

procedure DibujarCajas;
var
  i: LongInt;
  camino: String;
  x, y, anchoCaja, altoCaja: Single;
begin
  for i := 0 to fw_data_count(escenaDatos, 'cajas') - 1 do
  begin
    camino := Format('cajas[%d]', [i]);
    x := fw_data_get_number(escenaDatos, camino + '.x', 0);
    y := fw_data_get_number(escenaDatos, camino + '.y', 0);
    anchoCaja := fw_data_get_number(escenaDatos, camino + '.ancho', 10);
    altoCaja := fw_data_get_number(escenaDatos, camino + '.alto', 10);
    fw_fill_rect(x, y, anchoCaja, altoCaja, ColorDe(camino + '.color'));
  end;
end;

procedure DibujarEstado;
var
  gris: FwColor;
  linea, ultimo, sola: String;
begin
  gris := fw_rgb(150, 150, 160);
  if fw_hotreload_enabled() then sola := 'si' else sola := 'no';
  fw_draw_text(letra, 'Recarga sola: ' + sola + '   (H)', 40, 290, FW_WHITE);
  ultimo := fw_hotreload_last();
  if ultimo = '' then
    ultimo := '-';
  linea := Format('Recargas: %d   ultimo: %s', [fw_hotreload_count(), ultimo]);
  fw_draw_text(letra, linea, 40, 312, gris);
  fw_draw_text(letra, 'R: mirar ya   Esc: salir', 40, 334, gris);
end;

begin
  if not fw_init('53 - Recarga en caliente', ANCHO_PANTALLA, ALTO_PANTALLA, 0) then
    Halt(1);
  letra := fw_font_load('assets/DejaVuSans.ttf', 16);
  caballero := fw_texture_load('assets/caballero.png');   { las texturas se vigilan solas }
  LeerEscena;
  fw_watch_file(ESCENA);                                   { los datos del juego, a mano }
  fw_hotreload_set_interval(0.5);
  fw_hotreload_enable(True);

  while fw_frame() do
  begin
    { entrada }
    if fw_was_key_pressed(FW_KEY_ESCAPE) then
      fw_quit();
    if fw_was_key_pressed(FW_KEY_H) then
      fw_hotreload_enable(not fw_hotreload_enabled());
    if fw_was_key_pressed(FW_KEY_R) then
      fw_hotreload_check();
    if fw_watch_changed(ESCENA) then
      LeerEscena;

    { dibujo }
    fw_clear(ColorDe('fondo'));
    fw_draw_text(letra, fw_data_get_text(escenaDatos, 'titulo', ''), 40, 30, FW_WHITE);
    ancho := fw_texture_width(caballero) * ZOOM;
    alto := fw_texture_height(caballero) * ZOOM;
    fw_draw_texture_ex(caballero, 0, 0, fw_texture_width(caballero),
                       fw_texture_height(caballero), 40, 80, ancho, alto,
                       0, 0, 0, FW_FLIP_NONE, FW_WHITE);
    DibujarCajas;
    DibujarEstado;
  end;

  fw_watch_forget(ESCENA);
  fw_data_free(escenaDatos);
  fw_shutdown();
end.
