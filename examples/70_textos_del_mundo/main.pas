{ Ejemplo 70 - Textos del mundo
  
  El menu de la cripta en espanol, arabe, hebreo y japones, con los textos
  en assets/textos.json. El arabe y el hebreo se escriben de derecha a
  izquierda: el motor parte cada renglon en tramos (los numeros y el nombre
  "Aria" siguen de izquierda a derecha), une las letras arabes y, con
  FW_ALIGN_START, alinea a la derecha. Al japones no lo tiene DejaVuSans:
  esas letras salen de la fuente de respaldo (un recorte de Noto Sans JP).
  
    Tab / Izquierda / Derecha   cambiar de idioma
    Arriba / Abajo              elegir en el menu
    D                           direccion: auto, forzar izquierda, forzar derecha
    R                           sacar o poner el respaldo japones
    Esc                         salir
  
  Novedades: fw_font_add_fallback, fw_font_remove_fallback,
  fw_font_set_direction, fw_font_direction, fw_text_direction,
  fw_text_visual, FW_ALIGN_START, FW_ALIGN_END, FW_TEXT_AUTO, FW_TEXT_LTR,
  FW_TEXT_RTL. }
program TextosDelMundo;

uses SysUtils, fw;

const
  ANCHO       = 480;
  ALTO        = 270;
  IDIOMAS     = 4;
  OPCIONES    = 3;
  MARGEN      = 40;
  ANCHO_TEXTO = ANCHO - MARGEN * 2;
  NOMBRES_DIRECCION: array[0..2] of String = ('auto', 'izquierda', 'derecha');

var
  textos: FwData;
  fuenteTitulo: FwFont;
  fuenteTexto: FwFont;
  japonesaTitulo: FwFont;
  japonesaTexto: FwFont;
  idioma: LongInt = 0;
  elegido: LongInt = 0;
  direccion: LongInt = FW_TEXT_AUTO;
  conRespaldo: Boolean = True;

{ Un texto del idioma, por ejemplo campo = 'menu[1]' }
function Texto(numeroIdioma: LongInt; const campo: String): String;
begin
  Result := fw_data_get_text(textos, Format('idiomas[%d].%s', [numeroIdioma, campo]), '?');
end;

procedure PonerRespaldo(poner: Boolean);
begin
  if poner then
  begin
    fw_font_add_fallback(fuenteTitulo, japonesaTitulo);
    fw_font_add_fallback(fuenteTexto, japonesaTexto);
  end
  else
  begin
    fw_font_remove_fallback(fuenteTitulo, japonesaTitulo);
    fw_font_remove_fallback(fuenteTexto, japonesaTexto);
  end;
  conRespaldo := poner;
end;

procedure CambiarDireccion;
begin
  direccion := (direccion + 1) mod 3;
  fw_font_set_direction(fuenteTitulo, direccion);
  fw_font_set_direction(fuenteTexto, direccion);
end;

procedure ManejarTeclas;
begin
  if fw_was_key_pressed(FW_KEY_ESCAPE) then
    fw_quit();
  if fw_was_key_pressed(FW_KEY_TAB) or fw_was_key_pressed(FW_KEY_RIGHT) then
    idioma := (idioma + 1) mod IDIOMAS;
  if fw_was_key_pressed(FW_KEY_LEFT) then
    idioma := (idioma + IDIOMAS - 1) mod IDIOMAS;
  if fw_was_key_pressed(FW_KEY_UP) and (elegido > 0) then
    Dec(elegido);
  if fw_was_key_pressed(FW_KEY_DOWN) and (elegido < OPCIONES - 1) then
    Inc(elegido);
  if fw_was_key_pressed(FW_KEY_D) then
    CambiarDireccion;
  if fw_was_key_pressed(FW_KEY_R) then
    PonerRespaldo(not conRespaldo);
end;

procedure DibujarIdiomas;
var
  i, ancho: LongInt;
  x: Single;
  nombre: String;
begin
  x := 12;
  for i := 0 to IDIOMAS - 1 do
  begin
    nombre := Texto(i, 'nombre');
    ancho := fw_text_width(fuenteTexto, nombre);
    if i = idioma then
      fw_fill_rect(x - 4, 6, ancho + 8, 20, fw_rgb(90, 60, 40));
    fw_draw_text(fuenteTexto, nombre, x, 8, fw_rgb(230, 220, 200));
    x := x + ancho + 24;
  end;
end;

procedure DibujarMenu;
var
  i: LongInt;
  y: Single;
  color: FwColor;
  opcion: String;
begin
  fw_draw_text_aligned(fuenteTitulo, Texto(idioma, 'titulo'), ANCHO div 2, 40, FW_ALIGN_CENTER,
                       fw_rgb(240, 200, 120));
  for i := 0 to OPCIONES - 1 do
  begin
    y := 84 + i * 24;
    if i = elegido then
      fw_fill_rect(MARGEN - 6, y - 2, ANCHO_TEXTO + 12, 22, fw_rgb(60, 44, 36));
    if i = elegido then
      color := fw_rgb(255, 240, 200)
    else
      color := fw_rgb(180, 170, 160);
    opcion := Texto(idioma, Format('menu[%d]', [i]));
    fw_draw_text_wrapped(fuenteTexto, opcion, MARGEN, y, ANCHO_TEXTO, FW_ALIGN_START, color);
  end;
  fw_draw_rect(MARGEN - 6, 162, ANCHO_TEXTO + 12, 64, fw_rgb(80, 70, 60));
  fw_draw_text_wrapped(fuenteTexto, Texto(idioma, 'parrafo'), MARGEN, 168, ANCHO_TEXTO,
                       FW_ALIGN_START, fw_rgb(210, 200, 190));
end;

procedure DibujarAyuda;
var
  parrafo, lectura, nombreDireccion, respaldo, linea: String;
begin
  parrafo := Texto(idioma, 'parrafo');
  if fw_text_direction(parrafo) = FW_TEXT_RTL then
    lectura := 'der. a izq.'
  else
    lectura := 'izq. a der.';
  nombreDireccion := NOMBRES_DIRECCION[fw_font_direction(fuenteTexto)];
  if conRespaldo then
    respaldo := 'si'
  else
    respaldo := 'no';
  linea := Format('se lee de %s  D direccion: %s  R respaldo: %s',
                  [lectura, nombreDireccion, respaldo]);
  fw_draw_debug_text(linea, 8, ALTO - 24, fw_rgb(150, 140, 130));
  fw_draw_debug_text('Tab idioma   Arriba/Abajo menu   Esc salir', 8, ALTO - 12,
                     fw_rgb(150, 140, 130));
end;

begin
  if not fw_init('70 - Textos del mundo', ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(ANCHO, ALTO, FW_SCALE_LETTERBOX);
  textos := fw_data_load('assets/textos.json');
  fuenteTitulo := fw_font_load('assets/DejaVuSans.ttf', 26);
  fuenteTexto := fw_font_load('assets/DejaVuSans.ttf', 13);
  japonesaTitulo := fw_font_load('assets/NotoSansJP-recorte.ttf', 26);
  japonesaTexto := fw_font_load('assets/NotoSansJP-recorte.ttf', 13);
  PonerRespaldo(True);

  while fw_frame() do
  begin
    ManejarTeclas;
    fw_clear(fw_rgb(24, 20, 22));
    DibujarIdiomas;
    DibujarMenu;
    DibujarAyuda;
  end;

  fw_data_free(textos);
  fw_shutdown();
end.
