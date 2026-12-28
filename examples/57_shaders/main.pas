{ Ejemplo 57 - Shaders de pixeles

  Tres shaders escritos en HLSL (assets/*.hlsl) y compilados con
  tools/shaders.py: el lago ondula, el caballero se pone rojo al recibir
  un golpe y la pantalla entera puede verse como un televisor viejo.
  Sin GPU que los acepte el ejemplo anda igual, sin los efectos.

    1         ondas en el lago (prender / apagar)
    Espacio   golpe al caballero
    3         televisor viejo
    B         blanco y negro (con el televisor)
    Esc       salir

  Novedades: FW_INIT_SHADERS, fw_shader_supported, fw_shader_formats,
  fw_shader_load, fw_shader_free, fw_shader_set, fw_shader_get,
  fw_shader_begin, fw_shader_end, fw_shader_current,
  fw_shader_screen_begin, fw_shader_screen_end. }
program Shaders;

uses SysUtils, fw;

const
  ANCHO = 640;
  ALTO  = 360;
  DURACION_GOLPE = 0.4;

var
  letra: FwFont;
  caballero, lago: FwTexture;
  ondas, golpe, televisor: FwShader;
  conOndas: Boolean = True;
  conTelevisor: Boolean = True;
  enGris: Boolean = False;
  tiempoGolpe: Single = 0;

{ El lago es una textura: se dibuja una vez con franjas de agua }
function ArmarLago: FwTexture;
var
  i: LongInt;
  franja: FwColor;
begin
  Result := fw_texture_create(360, 140);
  fw_target_set(Result);
  fw_clear(fw_rgb(30, 60, 110));
  for i := 0 to 13 do
  begin
    if i mod 2 = 0 then franja := fw_rgb(40, 80, 140) else franja := fw_rgb(34, 68, 124);
    fw_fill_rect(0, i * 10, 360, 10, franja);
  end;
  fw_fill_circle(90, 70, 18, fw_rgb(230, 230, 180));      { la luna reflejada }
  fw_target_set(FW_NONE);
end;

procedure DibujarLago;
begin
  if conOndas then
    fw_shader_begin(ondas);
  fw_draw_texture(lago, 140, 170);
  fw_shader_end();
end;

{ El golpe se va apagando: el parametro 0 dice cuanto rojo }
procedure DibujarCaballero;
var
  cuanto: Single;
begin
  cuanto := tiempoGolpe / DURACION_GOLPE;
  fw_shader_set(golpe, 0, cuanto);
  if cuanto > 0 then
    fw_shader_begin(golpe);
  fw_draw_texture_ex(caballero, 0, 0, 16, 28, 290, 70, 64, 112, 0, 0, 0, FW_FLIP_NONE, FW_WHITE);
  fw_shader_end();
end;

procedure DibujarAyuda;
var
  estado: String;
begin
  if fw_shader_supported() then estado := 'con shaders' else estado := 'SIN shaders (se ve normal)';
  fw_draw_text(letra, estado + '   1 ondas   Espacio golpe   3 televisor   B gris',
               12, 10, fw_rgb(240, 230, 200));
end;

begin
  if not fw_init('57 - Shaders', ANCHO, ALTO, FW_INIT_SHADERS) then
    Halt(1);
  letra := fw_font_load('assets/DejaVuSans.ttf', 14);
  caballero := fw_texture_load('assets/caballero.png');
  fw_texture_set_filter(caballero, FW_FILTER_NEAREST);
  lago := ArmarLago;
  ondas := fw_shader_load('assets/ondas');
  golpe := fw_shader_load('assets/golpe');
  televisor := fw_shader_load('assets/televisor');
  fw_shader_set(ondas, 0, 1.0);
  fw_shader_set(golpe, 4, 1.0);              { p[1] = rojo: 4, 5, 6 }
  fw_shader_set(golpe, 5, 0.1);
  fw_shader_set(golpe, 6, 0.1);

  while fw_frame() do
  begin
    { entrada }
    if fw_was_key_pressed(FW_KEY_ESCAPE) then
      fw_quit();
    if fw_was_key_pressed(FW_KEY_1) then
      conOndas := not conOndas;
    if fw_was_key_pressed(FW_KEY_3) then
      conTelevisor := not conTelevisor;
    if fw_was_key_pressed(FW_KEY_B) then
    begin
      enGris := not enGris;
      if enGris then fw_shader_set(televisor, 0, 1.0) else fw_shader_set(televisor, 0, 0.0);
    end;
    if fw_was_key_pressed(FW_KEY_SPACE) then
      tiempoGolpe := DURACION_GOLPE;
    tiempoGolpe := fw_clamp(tiempoGolpe - fw_delta(), 0, DURACION_GOLPE);

    { dibujo: la escena pasa entera por el televisor }
    if conTelevisor then
      fw_shader_screen_begin();
    fw_clear(fw_rgb(20, 24, 20));
    fw_fill_rect(0, 150, ANCHO, ALTO - 150, fw_rgb(40, 60, 30));
    DibujarLago;
    DibujarCaballero;
    DibujarAyuda;
    fw_shader_screen_end(televisor);
  end;

  fw_shutdown();
end.
