{ Ejemplo 54 - Todos los recursos en un solo archivo

  La primera vez arma datos.pak con la carpeta assets/ entera (imagen,
  fuente, sonido y datos). Despues lo monta y carga todo con las rutas de
  siempre: el motor busca primero en el paquete. Para repartir el juego
  alcanza con el programa y datos.pak, sin la carpeta assets/.

    Espacio    sonido (sale del paquete)
    M          montar / desmontar el paquete
    P          armar el paquete de nuevo
    Esc        salir

  Novedades: fw_pack_build, fw_pack_mount, fw_pack_unmount,
  fw_pack_unmount_all, fw_pack_count, fw_pack_files, fw_pack_has. }
program PaqueteDeRecursos;

uses SysUtils, fw;

const
  ANCHO_PANTALLA = 640;
  ALTO_PANTALLA  = 360;
  PAQUETE        = 'datos.pak';
  RECURSOS: array[0..3] of String = (
    'assets/caballero.png',
    'assets/DejaVuSans.ttf',
    'assets/moneda.wav',
    'assets/nivel.json');

var
  letra: FwFont;
  caballero: FwTexture;
  moneda: FwSound;
  nivel: FwData;
  aviso: String = '';
  colorMoneda: FwColor;
  monedas, i: LongInt;

procedure ArmarPaquete;
var
  archivos: LongInt;
begin
  archivos := fw_pack_build('assets', PAQUETE);
  if archivos < 0 then
    aviso := 'No se pudo armar: ' + String(fw_last_error())
  else
    aviso := Format('%s armado con %d archivos', [PAQUETE, archivos]);
end;

procedure CambiarMontado;
begin
  if fw_pack_count() > 0 then
  begin
    fw_pack_unmount(PAQUETE);
    aviso := 'Desmontado: lo que se cargue sale del disco';
  end
  else if fw_pack_mount(PAQUETE) then
    aviso := Format('Montado: %d archivos', [fw_pack_files()]);
end;

{ Cada recurso y de donde saldria si se cargara ahora }
procedure DibujarOrigenes;
var
  j: LongInt;
  y: Single;
  color: FwColor;
  origen: String;
begin
  for j := 0 to High(RECURSOS) do
  begin
    if fw_pack_has(RECURSOS[j]) then
    begin
      color := fw_rgb(120, 220, 140);
      origen := 'paquete';
    end
    else
    begin
      color := fw_rgb(200, 160, 120);
      origen := 'disco';
    end;
    y := 90 + j * 24;
    fw_draw_text(letra, RECURSOS[j], 300, y, color);
    fw_draw_text(letra, origen, 520, y, color);
  end;
end;

begin
  if not fw_init('54 - Paquete de recursos', ANCHO_PANTALLA, ALTO_PANTALLA, 0) then
    Halt(1);
  if not fw_file_exists(PAQUETE) then
    ArmarPaquete;
  fw_pack_mount(PAQUETE);

  { con el paquete montado, todo esto sale de ahi (mismas rutas de siempre) }
  letra := fw_font_load('assets/DejaVuSans.ttf', 16);
  caballero := fw_texture_load('assets/caballero.png');
  moneda := fw_sound_load('assets/moneda.wav');
  nivel := fw_data_load('assets/nivel.json');
  colorMoneda := fw_rgb(240, 200, 60);
  if nivel <> 0 then
    colorMoneda := fw_rgb(Round(fw_data_get_number(nivel, 'color[0]', 240)),
                          Round(fw_data_get_number(nivel, 'color[1]', 200)),
                          Round(fw_data_get_number(nivel, 'color[2]', 60)));

  while fw_frame() do
  begin
    { entrada }
    if fw_was_key_pressed(FW_KEY_ESCAPE) then
      fw_quit();
    if fw_was_key_pressed(FW_KEY_SPACE) then
      fw_sound_play(moneda);
    if fw_was_key_pressed(FW_KEY_M) then
      CambiarMontado;
    if fw_was_key_pressed(FW_KEY_P) then
    begin
      fw_pack_unmount(PAQUETE);
      ArmarPaquete;
      fw_pack_mount(PAQUETE);
    end;

    { dibujo }
    fw_clear(fw_rgb(24, 26, 34));
    fw_draw_text(letra, fw_data_get_text(nivel, 'titulo', '?'), 40, 30, FW_WHITE);
    fw_draw_texture_ex(caballero, 0, 0, 16, 28, 60, 90, 64, 112, 0, 0, 0, FW_FLIP_NONE,
                       FW_WHITE);
    monedas := Round(fw_data_get_number(nivel, 'monedas', 0));
    for i := 0 to monedas - 1 do
      fw_fill_circle(70 + i * 30, 240, 10, colorMoneda);
    DibujarOrigenes;
    fw_draw_text(letra, Format('Paquetes montados: %d', [fw_pack_count()]), 300, 200, FW_WHITE);
    fw_draw_text(letra, aviso, 40, 290, fw_rgb(255, 230, 160));
    fw_draw_text(letra, 'Espacio sonido   M montar   P armar   Esc salir', 40, 330,
                 fw_rgb(130, 130, 140));
  end;

  fw_data_free(nivel);
  fw_pack_unmount_all();
  fw_shutdown();
end.
