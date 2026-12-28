{ Ejemplo 72 - Efectos de pantalla listos
  
  Un caballero en una sala con antorchas y los efectos que el motor trae
  hechos (sin escribir ni compilar shaders): golpe con los colores
  corridos, veneno que hace ondular todo, bordes rojos con poca vida, el
  mundo en gris al morir y una transicion pixelada. Los golpes se van
  solos; los fijos quedan hasta apagarlos. Las barras de la derecha
  muestran cuanto vale cada efecto (la interfaz no pasa por los efectos).
  
    1    golpe (aberracion)       4    muerto (gris y oscuro)
    2    veneno (ondas)           5    transicion (pixelar)
    3    poca vida (sangre)       Esc  salir
  
  Novedades: fw_effects_begin, fw_effects_end, fw_effects_set,
  fw_effects_pulse, fw_effects_get, fw_effects_active, fw_effects_clear,
  fw_effects_supported, FW_EFFECT_* (y FW_INIT_SHADERS). }
program Efectos;

uses SysUtils, fw;

const
  ANCHO = 480;
  ALTO  = 270;
  CELDA = 30;
  NOMBRES: array[0..FW_EFFECT_COUNT - 1] of String =
    ('gris', 'aberracion', 'ondas', 'sangre', 'pixelar', 'oscuro');
  MAXIMOS: array[0..FW_EFFECT_COUNT - 1] of Single = (1, 4, 1, 1, 16, 1);

var
  caballero: FwTexture;
  cuadros: LongInt = 0;
  pocaVida: Boolean = False;
  muerto: Boolean = False;
  opciones: LongInt;

procedure ManejarTeclas;
begin
  if fw_was_key_pressed(FW_KEY_ESCAPE) then
    fw_quit();
  if fw_was_key_pressed(FW_KEY_1) then
    fw_effects_pulse(FW_EFFECT_ABERRATION, 4, 0.5);
  if fw_was_key_pressed(FW_KEY_2) then
    fw_effects_pulse(FW_EFFECT_WAVE, 1, 4);
  if fw_was_key_pressed(FW_KEY_3) then
  begin
    pocaVida := not pocaVida;
    if pocaVida then
      fw_effects_set(FW_EFFECT_BLOOD, 0.85)
    else
      fw_effects_set(FW_EFFECT_BLOOD, 0);
  end;
  if fw_was_key_pressed(FW_KEY_4) then
  begin
    muerto := not muerto;
    if muerto then
    begin
      fw_effects_set(FW_EFFECT_DESATURATE, 1);
      fw_effects_set(FW_EFFECT_DARKEN, 0.25);
    end
    else
    begin
      fw_effects_set(FW_EFFECT_DESATURATE, 0);
      fw_effects_set(FW_EFFECT_DARKEN, 0);
    end;
  end;
  if fw_was_key_pressed(FW_KEY_5) then
    fw_effects_pulse(FW_EFFECT_PIXELATE, 16, 1);
end;

procedure DibujarSala;
var
  fila, col, i, llama: LongInt;
  oscura: Boolean;
  color: FwColor;
  x: Single;
begin
  fw_clear(fw_rgb(20, 16, 22));
  for fila := 0 to ALTO div CELDA - 1 do
    for col := 0 to 320 div CELDA do
    begin
      oscura := (fila + col) mod 2 = 0;
      if oscura then
        color := fw_rgb(54, 44, 52)
      else
        color := fw_rgb(66, 54, 60);
      fw_fill_rect(col * CELDA, 60 + fila * CELDA, CELDA, CELDA, color);
    end;
  fw_fill_rect(0, 0, 330, 60, fw_rgb(40, 34, 44));
  for i := 0 to 2 do
  begin
    x := 50 + i * 110;
    llama := (cuadros div 6 + i) mod 3;              { titila: 0, 1, 2 }
    fw_fill_circle(x, 34, 22 + llama, fw_rgba(255, 140, 40, 50));
    fw_fill_rect(x - 3, 30, 6, 16, fw_rgb(90, 60, 30));
    fw_fill_circle(x, 26, 6 + llama, fw_rgb(255, 190, 80));
  end;
end;

procedure DibujarCaballero;
var
  cuadro, paso: LongInt;
  x: Single;
begin
  cuadro := (cuadros div 8) mod 4;
  paso := cuadros mod 240;                           { va y vuelve }
  if paso < 120 then
    x := 80 + paso
  else
    x := 80 + 240 - paso;
  fw_fill_circle(x + 24, 200, 18, fw_rgba(0, 0, 0, 90));
  fw_draw_texture_ex(caballero, cuadro * 16, 0, 16, 28, x, 100, 48, 84, 0, 0, 0, FW_FLIP_NONE,
                     FW_WHITE);
end;

procedure DibujarPanel;
var
  soporte, estado: String;
  i: LongInt;
  y, valor, parte, ancho: Single;
begin
  fw_fill_rect(330, 0, 150, ALTO, fw_rgb(14, 12, 16));
  if fw_effects_supported() then
    soporte := 'efectos: si'
  else
    soporte := 'efectos: no (sin GPU)';
  fw_draw_debug_text(soporte, 340, 10, fw_rgb(200, 190, 170));
  for i := 0 to FW_EFFECT_COUNT - 1 do
  begin
    y := 34 + i * 26;
    valor := fw_effects_get(i);
    parte := valor / MAXIMOS[i];
    if parte < 1 then
      ancho := 128 * parte
    else
      ancho := 128;
    fw_draw_debug_text(NOMBRES[i], 340, y, fw_rgb(170, 160, 150));
    fw_fill_rect(340, y + 10, 128, 6, fw_rgb(40, 36, 44));
    fw_fill_rect(340, y + 10, ancho, 6, fw_rgb(220, 120, 60));
  end;
  fw_draw_debug_text('1 golpe  2 veneno', 340, 200, fw_rgb(150, 140, 130));
  fw_draw_debug_text('3 poca vida', 340, 212, fw_rgb(150, 140, 130));
  fw_draw_debug_text('4 muerto', 340, 224, fw_rgb(150, 140, 130));
  fw_draw_debug_text('5 transicion', 340, 236, fw_rgb(150, 140, 130));
  if fw_effects_active() then
    estado := 'activos'
  else
    estado := 'apagados';
  fw_draw_debug_text(estado, 340, 254, fw_rgb(120, 200, 140));
end;

begin
  opciones := FW_INIT_RESIZABLE or FW_INIT_SHADERS;
  if not fw_init('72 - Efectos de pantalla', ANCHO * 2, ALTO * 2, opciones) then
    Halt(1);
  fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
  caballero := fw_texture_load('assets/caballero.png');

  while fw_frame() do
  begin
    ManejarTeclas;
    Inc(cuadros);
    fw_effects_begin();
    DibujarSala;
    DibujarCaballero;
    fw_effects_end();
    DibujarPanel;
  end;

  fw_shutdown();
end.
