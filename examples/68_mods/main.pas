{ Ejemplo 68 - Mods
  
  Un juego chico (heroe, cofre, titulo, niveles) y una carpeta mods/ con
  tres mods: "rojo" y "cueva" son carpetas, "oro" es un paquete. Cada uno
  tapa archivos del juego con la misma ruta o suma archivos nuevos (la
  cueva agrega un nivel). La lista se puede ordenar: el de mas abajo gana
  cuando dos tocan el mismo archivo. Enter aplica y recarga; a la derecha
  se ve de donde sale cada cosa. assets/generar_mods.py arma todo.
  
    Arriba / Abajo   elegir un mod
    Espacio          activarlo / desactivarlo
    Q / E            subirlo / bajarlo en la lista
    Enter            aplicar (montar los mods y recargar el juego)
    S                guardar la eleccion (se lee al arrancar)
    Esc              salir
  
  Novedades: fw_mods_scan, fw_mod_title, fw_mod_info, fw_mod_set_enabled,
  fw_mod_move, fw_mods_apply, fw_mods_save_order, fw_mods_load_order,
  fw_pack_source, fw_pack_list (y fw_pack_mount_priority,
  fw_pack_mount_folder y fw_pack_build_mod por debajo). }
program Mods;

uses SysUtils, fw;

const
  ANCHO       = 480;
  ALTO        = 270;
  MAX_NIVELES = 4;
  CELDA       = 4;

var
  heroe: FwTexture = 0;
  cofre: FwTexture = 0;
  titulo: String;
  fondo: FwColor;
  cantidadNiveles: LongInt = 0;
  nombresNiveles: array[0..MAX_NIVELES - 1] of String;
  mapasNiveles: array[0..MAX_NIVELES - 1] of String;
  elegido: LongInt = 0;
  aviso: String = '';
  rutaOrden: String;

{ Lo que el juego carga: con los mods montados, sale de ellos }
procedure CargarJuego;
var
  datos: FwData;
  r, g, b, i: LongInt;
begin
  if heroe <> 0 then
    fw_texture_free(heroe);
  if cofre <> 0 then
    fw_texture_free(cofre);
  heroe := fw_texture_load('assets/heroe.png');
  cofre := fw_texture_load('assets/cofre.png');
  datos := fw_data_load('assets/juego.json');
  titulo := fw_data_get_text(datos, 'titulo', '?');
  r := Trunc(fw_data_get_number(datos, 'fondo[0]', 0));
  g := Trunc(fw_data_get_number(datos, 'fondo[1]', 0));
  b := Trunc(fw_data_get_number(datos, 'fondo[2]', 0));
  fondo := fw_rgb(r, g, b);
  fw_data_free(datos);
  { los niveles: los del juego mas los que sumen los mods }
  cantidadNiveles := fw_pack_list('niveles/');
  if cantidadNiveles > MAX_NIVELES then
    cantidadNiveles := MAX_NIVELES;
  for i := 0 to cantidadNiveles - 1 do
    nombresNiveles[i] := fw_pack_list_name(i);
  for i := 0 to cantidadNiveles - 1 do
    mapasNiveles[i] := fw_file_read_text(nombresNiveles[i]);
end;

procedure Aplicar;
var
  montados: LongInt;
begin
  montados := fw_mods_apply();
  CargarJuego;
  aviso := Format('aplicado: %d mods montados', [montados]);
end;

procedure ManejarLista;
var
  cantidad: LongInt;
begin
  cantidad := fw_mod_count();
  if fw_was_key_pressed(FW_KEY_UP) and (elegido > 0) then
    Dec(elegido);
  if fw_was_key_pressed(FW_KEY_DOWN) and (elegido < cantidad - 1) then
    Inc(elegido);
  if fw_was_key_pressed(FW_KEY_SPACE) then
    fw_mod_set_enabled(elegido, not fw_mod_enabled(elegido));
  if fw_was_key_pressed(FW_KEY_Q) then
    elegido := fw_mod_move(elegido, -1);
  if fw_was_key_pressed(FW_KEY_E) then
    elegido := fw_mod_move(elegido, 1);
  if fw_was_key_pressed(FW_KEY_ENTER) then
    Aplicar;
  if fw_was_key_pressed(FW_KEY_S) and fw_mods_save_order(rutaOrden) then
    aviso := 'eleccion guardada';
end;

procedure DibujarLista;
var
  i: LongInt;
  y: Single;
  marca, tipo, version: String;
begin
  fw_draw_debug_text('MODS (el de abajo gana)', 10, 10, fw_rgb(240, 220, 160));
  for i := 0 to fw_mod_count() - 1 do
  begin
    y := 30 + i * 40;
    if i = elegido then
      fw_fill_rect(6, y - 4, 200, 36, fw_rgb(60, 54, 70));
    if fw_mod_enabled(i) then
      marca := 'x'
    else
      marca := ' ';
    version := fw_mod_info(i, 'version');
    fw_draw_debug_text(Format('[%s] %s  v%s', [marca, fw_mod_title(i), version]), 10, y, FW_WHITE);
    if fw_mod_is_pack(i) then
      tipo := 'paquete'
    else
      tipo := 'carpeta';
    fw_draw_debug_text(Format('%s (%s)', [fw_mod_id(i), tipo]), 22, y + 11, fw_rgb(150, 150, 170));
    fw_draw_debug_text(Copy(fw_mod_info(i, 'descripcion'), 1, 22), 22, y + 21,
                       fw_rgb(120, 120, 140));
  end;
end;

function Origen(const ruta: String): String;
begin
  Result := fw_pack_source(ruta);
  if Result = '' then
    Result := 'el juego';
end;

procedure DibujarJuego;
var
  i, columna, fila, k: LongInt;
  x, y, celdaX, celdaY: Single;
  mapa, nombre: String;
begin
  fw_fill_rect(220, 6, 254, 222, fondo);
  fw_draw_debug_text(titulo, 230, 14, fw_rgb(250, 240, 210));
  fw_draw_texture_ex(heroe, 0, 0, 0, 0, 236, 34, 48, 48, 0, 0, 0, FW_FLIP_NONE, FW_WHITE);
  fw_draw_texture_ex(cofre, 0, 0, 0, 0, 300, 54, 40, 28, 0, 0, 0, FW_FLIP_NONE, FW_WHITE);
  fw_draw_debug_text('heroe: ' + Origen('assets/heroe.png'), 230, 92, fw_rgb(200, 200, 210));
  fw_draw_debug_text('cofre: ' + Origen('assets/cofre.png'), 230, 103, fw_rgb(200, 200, 210));
  fw_draw_debug_text('titulo: ' + Origen('assets/juego.json'), 230, 114, fw_rgb(200, 200, 210));

  for i := 0 to cantidadNiveles - 1 do
  begin
    x := 230 + (i mod 2) * 124;
    y := 134 + (i div 2) * 46;
    nombre := Copy(nombresNiveles[i], LastDelimiter('/', nombresNiveles[i]) + 1, 64);
    fw_draw_debug_text(nombre, x, y, fw_rgb(220, 210, 180));
    mapa := mapasNiveles[i];
    columna := 0;
    fila := 0;
    for k := 1 to Length(mapa) do
    begin
      if mapa[k] = #10 then
      begin
        Inc(fila);
        columna := 0;
        Continue;
      end;
      celdaX := x + columna * CELDA;
      celdaY := y + 12 + fila * CELDA;
      if mapa[k] = '#' then
        fw_fill_rect(celdaX, celdaY, CELDA, CELDA, fw_rgb(140, 130, 120));
      Inc(columna);
    end;
  end;
end;

begin
  if not fw_init('68 - Mods', ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(ANCHO, ALTO, FW_SCALE_LETTERBOX);
  rutaOrden := fw_save_path('fw-ejemplos', '68_mods') + 'mods.txt';
  fw_mods_scan('mods');
  fw_mods_load_order(rutaOrden);
  Aplicar;

  while fw_frame() do
  begin
    if fw_was_key_pressed(FW_KEY_ESCAPE) then
      fw_quit();
    ManejarLista;

    fw_clear(fw_rgb(22, 20, 26));
    DibujarLista;
    DibujarJuego;
    fw_draw_debug_text(aviso, 230, 234, fw_rgb(150, 220, 150));
    fw_draw_debug_text('Espacio activar  Q/E mover  Enter aplicar  S guardar', 10, 254,
                       fw_rgb(150, 140, 130));
  end;

  fw_shutdown();
end.
