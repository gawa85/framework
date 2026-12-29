{ Ejemplo 91 - Cuanta lluvia y que tan fuerte

  La cantidad (cuantas gotas) y la intensidad (que tan fuerte cae cada una)
  van por separado: una garua espesa es mucha lluvia floja; el aguacero que
  empieza, pocas gotas que caen con fuerza. Con mas fuerza las gotas caen
  mas rapido, son rayas mas largas, se notan mas y salpican mas.

    Arriba / abajo         mas o menos cantidad
    Derecha / izquierda    mas o menos intensidad
    1 2 3 4                garua, llovizna, aguacero, el aguacero que empieza
    Esc                    salir

  Novedades: fw_weather_set_rain_intensity, fw_weather_rain_intensity_level. }
program CuantaLluvia;

uses SysUtils, fw;

const
  ANCHO = 320;
  ALTO = 180;
  ZOOM = 4;
  CAMBIO = 1;            { segundos que tarda en llegar a lo pedido }

var
  cantidad: LongInt = 5;          { en decimos: 0 a 10 }
  intensidad: LongInt = 5;

{ De 0 a 10 }
function Acotar(valor: LongInt): LongInt;
begin
  if valor < 0 then
    Exit(0);
  if valor > 10 then
    Exit(10);
  Result := valor;
end;

procedure Pedir(nueva_cantidad, nueva_intensidad: LongInt);
begin
  cantidad := Acotar(nueva_cantidad);
  intensidad := Acotar(nueva_intensidad);
  fw_weather_set_rain(cantidad / 10.0);
  fw_weather_set_rain_intensity(intensidad / 10.0);
end;

procedure Teclas;
begin
  if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
  if fw_was_key_pressed(FW_KEY_UP) then     Pedir(cantidad + 1, intensidad);
  if fw_was_key_pressed(FW_KEY_DOWN) then   Pedir(cantidad - 1, intensidad);
  if fw_was_key_pressed(FW_KEY_RIGHT) then  Pedir(cantidad, intensidad + 1);
  if fw_was_key_pressed(FW_KEY_LEFT) then   Pedir(cantidad, intensidad - 1);
  if fw_was_key_pressed(FW_KEY_1) then      Pedir(10, 1);      { garua }
  if fw_was_key_pressed(FW_KEY_2) then      Pedir(3, 3);       { llovizna }
  if fw_was_key_pressed(FW_KEY_3) then      Pedir(10, 10);     { aguacero }
  if fw_was_key_pressed(FW_KEY_4) then      Pedir(2, 9);       { empieza }
end;

{ Un patio de noche: piso, una pared y un farol }
procedure DibujarPatio;
var
  x: LongInt;
begin
  fw_clear(fw_rgb(14, 14, 20));
  fw_fill_rect(0, 120, ANCHO, 60, fw_rgb(34, 34, 40));
  fw_fill_rect(0, 60, ANCHO, 60, fw_rgb(24, 22, 28));
  x := 0;
  while x < ANCHO do
  begin
    fw_fill_rect(x, 60, 1, 60, fw_rgb(18, 16, 22));
    x := x + 32;
  end;
  fw_fill_rect(220, 80, 3, 40, fw_rgb(40, 38, 44));
  fw_fill_rect(217, 74, 9, 7, fw_rgb(250, 190, 90));
end;

{ Una barra: lo pedido (el marco) y lo que hay ahora (lleno: llega de a poco) }
procedure DibujarBarra(nombre: PChar; pedido: LongInt; ahora, y: Single);
var
  lleno: LongInt;
  texto: AnsiString;
begin
  fw_draw_debug_text(nombre, 8, y, fw_rgb(190, 190, 210));
  fw_draw_rect(100, y, 101, 8, fw_rgb(90, 90, 110));
  lleno := Trunc(99 * ahora);
  fw_fill_rect(101, y + 1, lleno, 6, fw_rgb(120, 150, 200));
  texto := Format('%d/10', [pedido]);
  fw_draw_debug_text(PChar(texto), 210, y, fw_rgb(190, 190, 210));
end;

begin
  if not fw_init('91 - Cuanta lluvia y que tan fuerte', ANCHO * ZOOM, ALTO * ZOOM,
                 FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
  fw_weather_set_transition(CAMBIO);
  fw_weather_set_wind(-0.25);
  Pedir(cantidad, intensidad);

  while fw_frame() do
  begin
    { entrada }
    Teclas;

    { dibujo }
    DibujarPatio;
    fw_weather_draw();

    { interfaz }
    DibujarBarra('Cantidad', cantidad, fw_weather_rain_level(), 8);
    DibujarBarra('Intensidad', intensidad, fw_weather_rain_intensity_level(), 22);
    fw_draw_debug_text('1 garua 2 llovizna 3 aguacero 4 empieza', 4, ALTO - 12,
                       fw_rgb(130, 130, 150));
  end;

  fw_shutdown();
end.
