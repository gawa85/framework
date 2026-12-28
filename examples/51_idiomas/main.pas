{ Ejemplo 51 - El juego en varios idiomas
  
  Un menu en castellano, ingles y portugues. Los textos estan en
  assets/textos.json, uno por idioma, con tildes, enes y comillas (UTF-8).
  Arranca en el idioma del sistema si esta; si a un idioma le falta una
  frase, se usa la del idioma de respaldo. Los plurales ("una moneda",
  "3 monedas", "ninguna") y los huecos ({nombre}) los arma fw_lang.
  
    L          cambiar de idioma
    <- ->      menos / mas monedas
    Esc        salir
  
  Letra: DejaVu Sans (licencia libre, ver el ejemplo 07).
  
  Novedades: fw_lang_load, fw_lang_load_data, fw_lang_set, fw_lang_current,
  fw_lang_set_fallback, fw_lang_count, fw_lang_code, fw_lang_name,
  fw_lang_system, fw_lang_clear, fw_tr, fw_tr_count, fw_tr_vars, fw_tr_has,
  fw_lang_missing, fw_utf8_length. }
program Idiomas;

{$codepage utf8}  { los textos de este archivo estan en UTF-8 }

uses SysUtils, fw;

const
  ANCHO_PANTALLA = 640;
  ALTO_PANTALLA  = 360;
  MARGEN         = 40;
  OPCIONES: array[0..2] of String = ('menu.jugar', 'menu.opciones', 'menu.salir');

var
  letra, letraGrande: FwFont;
  datos: FwData;              { lo que se mete en los huecos nombre y oro }
  monedas: LongInt = 3;
  idioma: LongInt = 0;        { indice del idioma elegido }

procedure CargarTextos;
var
  extra: FwData;
begin
  fw_lang_clear();
  fw_lang_load('assets/textos.json');
  fw_lang_set_fallback('es');
  { una frase suelta tambien se puede sumar desde el codigo }
  extra := fw_data_parse('{ "en": { "extra": "Added from code" },' +
                         '  "es": { "extra": "Agregada desde el codigo" } }');
  fw_lang_load_data(extra);
  fw_data_free(extra);
end;

{ El del sistema si esta cargado; si no, el primero }
procedure ElegirIdiomaDelSistema;
var
  i: LongInt;
begin
  idioma := 0;
  for i := 0 to fw_lang_count() - 1 do
    if fw_lang_code(i) = fw_lang_system() then
      idioma := i;
  fw_lang_set(fw_lang_code(idioma));
end;

procedure CambiarIdioma;
begin
  idioma := (idioma + 1) mod fw_lang_count();
  fw_lang_set(fw_lang_code(idioma));
end;

procedure DibujarMenu;
var
  i: LongInt;
begin
  for i := 0 to 2 do
    fw_draw_text(letra, fw_tr(OPCIONES[i]), MARGEN + 20, 90 + i * 30, FW_WHITE);
end;

procedure DibujarFrases;
var
  dorado, gris: FwColor;
  nombre: UTF8String;
begin
  dorado := fw_rgb(240, 200, 90);
  fw_draw_text(letra, fw_tr_count('monedas', monedas), MARGEN, 180, dorado);
  fw_data_set_number(datos, 'oro', monedas * 10);
  fw_draw_text(letra, fw_tr_vars('saludo', datos), MARGEN, 208, FW_WHITE);

  { la clave esta solo en castellano: en los otros sale la de respaldo }
  gris := fw_rgb(160, 160, 170);
  if fw_tr_has('solo_aca') then
    fw_draw_text(letra, fw_tr('solo_aca'), MARGEN, 236, gris);
  fw_draw_text(letra, fw_tr('extra'), MARGEN, 260, gris);

  nombre := fw_data_get_text(datos, 'nombre', '');
  fw_data_set_text(datos, 'texto', nombre);
  fw_data_set_number(datos, 'letras', fw_utf8_length(nombre));
  fw_draw_text(letra, fw_tr_vars('letras', datos), MARGEN, 284, gris);
end;

{ Abajo: los idiomas cargados, el elegido resaltado }
procedure DibujarIdiomas;
var
  x: Single;
  i: LongInt;
  color: FwColor;
  texto: String;
begin
  x := MARGEN;
  for i := 0 to fw_lang_count() - 1 do
  begin
    if i = idioma then color := fw_rgb(120, 200, 255) else color := fw_rgb(90, 90, 100);
    fw_draw_text(letra, fw_lang_name(i), x, ALTO_PANTALLA - 28, color);
    x := x + fw_text_width(letra, fw_lang_name(i)) + 24;
  end;
  texto := Format('%s  (faltan: %d)', [String(fw_lang_current()), fw_lang_missing()]);
  fw_draw_text(letra, texto, ANCHO_PANTALLA - 170, ALTO_PANTALLA - 28, fw_rgb(90, 90, 100));
end;

begin
  if not fw_init('51 - Idiomas', ANCHO_PANTALLA, ALTO_PANTALLA, 0) then
    Halt(1);
  letra := fw_font_load('assets/DejaVuSans.ttf', 18);
  letraGrande := fw_font_load('assets/DejaVuSans.ttf', 30);
  datos := fw_data_create();
  fw_data_set_text(datos, 'nombre', 'Íñigo');
  CargarTextos;
  ElegirIdiomaDelSistema;

  while fw_frame() do
  begin
    { entrada }
    if fw_was_key_pressed(FW_KEY_ESCAPE) then
      fw_quit();
    if fw_was_key_pressed(FW_KEY_L) then
      CambiarIdioma;
    if fw_was_key_pressed(FW_KEY_RIGHT) then
      monedas := monedas + 1;
    if fw_was_key_pressed(FW_KEY_LEFT) and (monedas > 0) then
      monedas := monedas - 1;

    { dibujo }
    fw_clear(fw_rgb(24, 26, 34));
    fw_draw_text(letraGrande, fw_tr('titulo'), MARGEN, 30, fw_rgb(255, 230, 160));
    DibujarMenu;
    DibujarFrases;
    fw_draw_text(letra, fw_tr('ayuda'), ANCHO_PANTALLA - 330, 96, fw_rgb(130, 130, 140));
    DibujarIdiomas;
  end;

  fw_data_free(datos);
  fw_shutdown();
end.
