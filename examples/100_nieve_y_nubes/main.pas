{ Ejemplo 100 - Nieve y nubes

  Un campo de dia. La nieve cae lenta, se mece y el viento la lleva mucho
  mas que a la lluvia. Las nubes no tapan la vista: son sombras grandes y
  suaves que el viento arrastra por el suelo. Todo llega de a poco.

    Arriba / abajo         mas o menos nieve
    Derecha / izquierda    el viento, hacia un lado o el otro
    N / M                  mas o menos nubes
    1 2 3 4                despejado, nublado, nevada, ventisca
    Esc                    salir

  Novedades: fw_weather_set_snow, fw_weather_set_clouds, fw_weather_snow_level,
  fw_weather_cloud_level, fw_weather_wind_level. }
program NieveYNubes;

uses SysUtils, fw;

const
  ANCHO = 320;
  ALTO = 180;
  ZOOM = 4;
  CAMBIO = 1;            { segundos que tarda en llegar a lo pedido }

var
  nieve: LongInt = 4;             { en decimos: 0 a 10 }
  nubes: LongInt = 5;
  viento: LongInt = 2;            { en decimos: -10 a 10 }
  texto: AnsiString;

{ Entre un minimo y un maximo }
function Acotar(valor, minimo, maximo: LongInt): LongInt;
begin
  if valor < minimo then
    Exit(minimo);
  if valor > maximo then
    Exit(maximo);
  Result := valor;
end;

procedure Pedir(nueva_nieve, nuevas_nubes, nuevo_viento: LongInt);
begin
  nieve := Acotar(nueva_nieve, 0, 10);
  nubes := Acotar(nuevas_nubes, 0, 10);
  viento := Acotar(nuevo_viento, -10, 10);
  fw_weather_set_snow(nieve / 10.0);
  fw_weather_set_clouds(nubes / 10.0);
  fw_weather_set_wind(viento / 10.0);
end;

procedure Teclas;
begin
  if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
  if fw_was_key_pressed(FW_KEY_UP) then     Pedir(nieve + 1, nubes, viento);
  if fw_was_key_pressed(FW_KEY_DOWN) then   Pedir(nieve - 1, nubes, viento);
  if fw_was_key_pressed(FW_KEY_RIGHT) then  Pedir(nieve, nubes, viento + 1);
  if fw_was_key_pressed(FW_KEY_LEFT) then   Pedir(nieve, nubes, viento - 1);
  if fw_was_key_pressed(FW_KEY_N) then      Pedir(nieve, nubes + 1, viento);
  if fw_was_key_pressed(FW_KEY_M) then      Pedir(nieve, nubes - 1, viento);
  if fw_was_key_pressed(FW_KEY_1) then      Pedir(0, 1, 1);        { despejado }
  if fw_was_key_pressed(FW_KEY_2) then      Pedir(0, 9, 3);        { nublado }
  if fw_was_key_pressed(FW_KEY_3) then      Pedir(7, 8, 1);        { nevada }
  if fw_was_key_pressed(FW_KEY_4) then      Pedir(10, 10, -9);     { ventisca }
end;

{ Un campo de dia: pasto, un camino y una casa }
procedure DibujarCampo;
var
  x: LongInt;
begin
  fw_clear(fw_rgb(96, 112, 80));
  fw_fill_rect(0, 100, ANCHO, 16, fw_rgb(140, 124, 96));
  x := 0;
  while x < ANCHO do
  begin
    fw_fill_rect(x + 6, 60 + (x div 24) mod 3 * 14, 2, 2, fw_rgb(70, 86, 58));
    x := x + 24;
  end;
  fw_fill_rect(200, 50, 60, 40, fw_rgb(150, 136, 120));
  fw_fill_rect(196, 40, 68, 12, fw_rgb(110, 60, 50));
  fw_fill_rect(224, 70, 12, 20, fw_rgb(70, 50, 40));
end;

{ Una barra: lo pedido (el numero) y lo que hay ahora (lleno: llega de a poco) }
procedure DibujarBarra(nombre: PChar; pedido: LongInt; ahora, y: Single);
var
  lleno: LongInt;
  numero: AnsiString;
begin
  fw_fill_rect(4, y - 2, 236, 12, fw_rgba(0, 0, 0, 120));
  fw_draw_debug_text(nombre, 8, y, fw_rgb(230, 230, 240));
  fw_draw_rect(100, y, 101, 8, fw_rgb(200, 200, 220));
  lleno := Trunc(99 * ahora);
  fw_fill_rect(101, y + 1, lleno, 6, fw_rgb(220, 226, 240));
  numero := Format('%d/10', [pedido]);
  fw_draw_debug_text(PChar(numero), 206, y, fw_rgb(230, 230, 240));
end;

begin
  if not fw_init('100 - Nieve y nubes', ANCHO * ZOOM, ALTO * ZOOM, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
  fw_weather_set_transition(CAMBIO);
  Pedir(nieve, nubes, viento);

  while fw_frame() do
  begin
    { entrada }
    Teclas;

    { dibujo }
    DibujarCampo;
    fw_weather_draw();

    { interfaz }
    DibujarBarra('Nieve', nieve, fw_weather_snow_level(), 8);
    DibujarBarra('Nubes', nubes, fw_weather_cloud_level(), 22);
    texto := Format('Viento %d/10', [viento]);
    fw_draw_debug_text(PChar(texto), 8, 36, fw_rgb(230, 230, 240));
    fw_draw_debug_text('1 sol 2 nublado 3 nevada 4 ventisca', 4, ALTO - 12,
                       fw_rgb(30, 34, 30));
  end;

  fw_shutdown();
end.
