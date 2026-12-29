{ Ejemplo 94 - Materia: oxido, fuego, rayo y veneno

  Nadie programo "acero + rayo" ni "cuero + fuego": cada material tiene
  propiedades (conduce, arde, se oxida, brilla) y cada cosa tiene estados
  (mojada, oxidada, ardiendo, envenenada). Las leyes naturales del motor
  hacen el resto. Bajo la lluvia, la espada de hierro se oxida rapido, la de
  acero lento y la templada casi nada; oxidada brilla menos y refleja menos
  la luz del brasero (aceitada no se oxida). El heroe camina por hongos que
  confunden (las flechas se invierten), un charco de veneno y un brasero:
  con cuero se prende fuego, con placas de acero no arde pero quema de
  caliente. Un rayo electrocuta mucho mas con placas, y mojado peor.
  Todo tiene remedio: el agua apaga, tirarse al piso apaga y descarga
  (la tierra se lleva la electricidad), el antidoto cura, y casi todo
  se va solo con el tiempo.
  El tiempo corre rapido: cada cuadro pasan 0.125 segundos.

    Izq Der    caminar (confundido, al reves; aturdido, no puede)
    L          lluvia si / no
    R          cae un rayo
    B          un balde de agua encima (apaga el fuego, lava)
    T          tirarse al piso (apaga el fuego, descarga el rayo)
    P          tomar un antidoto
    O          aceitar las espadas
    A          cambiar la armadura (cuero o placas de acero)
    Esc        salir

  Novedades: fw_matter_create, fw_matter_free, fw_matter_add_nature,
  fw_matter_load, fw_matter_clear, fw_matter_set_property, fw_matter_property,
  fw_matter_add_rule, fw_matter_add_block, fw_matter_add_change,
  fw_matter_set_fade, fw_matter_thing, fw_matter_remove, fw_matter_material,
  fw_matter_expose, fw_matter_hit, fw_matter_update, fw_matter_state,
  fw_matter_set_state, fw_matter_rose, fw_matter_fell, fw_matter_value. }
program Materia;

uses SysUtils, fw;

const
  ANCHO = 320;
  ALTO = 180;
  ZOOM = 4;
  PASO = 0.125;          { segundos que pasan en cada cuadro }
  PISO = 130;            { donde pisa el heroe }
  SE_VE_AVISO = 90;      { cuadros que se ve lo que paso }
  HONGOS_DESDE = 136;    { las zonas del piso, en x }
  HONGOS_HASTA = 164;
  VENENO_DESDE = 188;
  VENENO_HASTA = 216;
  BRASERO_DESDE = 268;
  BRASERO_HASTA = 296;

  METAL: array[0..2] of PChar = ('iron', 'steel', 'tempered_steel');
  NOMBRE_METAL: array[0..2] of PChar = ('hierro', 'acero', 'templado');
  MATERIAL_ARMADURA: array[0..1] of PChar = ('leather', 'steel');
  NOMBRE_ARMADURA: array[0..1] of PChar = ('cuero', 'placas');

var
  leyes: FwMatter;                { las leyes naturales }
  espadas: array[0..2] of LongInt; { las cosas: una por metal }
  armadura: LongInt = 0;
  heroe: LongInt = 0;
  tipo_armadura: LongInt = 0;     { indice en MATERIAL_ARMADURA }
  x: LongInt = 120;               { donde esta el heroe }
  llueve: LongInt = 0;
  cuadro: LongInt = 0;
  aviso_tiempo: LongInt = 0;
  aviso: AnsiString = '';

procedure Avisar(texto: AnsiString);
begin
  aviso := texto;
  aviso_tiempo := SE_VE_AVISO;
end;

function Cerca(desde, hasta: LongInt): Boolean;
begin
  Result := (x >= desde) and (x <= hasta);
end;

{ Un estado en entero, de 0 a 100 }
function Cuanto(cosa: LongInt; estado: PChar): LongInt;
var
  valor: Double;
begin
  valor := fw_matter_state(leyes, cosa, estado);
  Result := Trunc(valor * 100.0);
end;

procedure Preparar;
var
  i: LongInt;
begin
  leyes := fw_matter_create();
  fw_matter_add_nature(leyes);
  for i := 0 to 2 do
    espadas[i] := fw_matter_thing(leyes, METAL[i]);
  armadura := fw_matter_thing(leyes, MATERIAL_ARMADURA[tipo_armadura]);
  heroe := fw_matter_thing(leyes, 'flesh');
end;

{ Se saca una y se pone la otra: la nueva llega seca y limpia }
procedure CambiarArmadura;
begin
  fw_matter_remove(leyes, armadura);
  tipo_armadura := 1 - tipo_armadura;
  armadura := fw_matter_thing(leyes, MATERIAL_ARMADURA[tipo_armadura]);
end;

{ El rayo cae en la armadura, y a la persona le llega lo que conduce }
procedure Rayo;
begin
  fw_matter_hit(leyes, armadura, 'lightning', 1);
  fw_matter_hit(leyes, heroe, 'lightning', fw_matter_value(leyes, armadura, 'conduct'));
end;

procedure Balde;
begin
  fw_matter_hit(leyes, armadura, 'water', 1);
  fw_matter_hit(leyes, heroe, 'water', 1);
end;

{ Rodar por el piso: la tierra apaga el fuego y se lleva la electricidad }
procedure TirarseAlPiso;
begin
  fw_matter_hit(leyes, armadura, 'ground', 1);
  fw_matter_hit(leyes, heroe, 'ground', 1);
end;

procedure Caminar;
var
  hacia: LongInt;
begin
  if Cuanto(heroe, 'stunned') >= 30 then
    Exit;
  hacia := 0;
  if fw_is_key_down(FW_KEY_LEFT) then  hacia := -1;
  if fw_is_key_down(FW_KEY_RIGHT) then hacia := 1;
  if Cuanto(heroe, 'confused') >= 50 then
    hacia := -hacia;
  x := x + hacia;
  if x < 110 then x := 110;
  if x > 304 then x := 304;
end;

procedure Teclas;
var
  i: LongInt;
begin
  if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
  if fw_was_key_pressed(FW_KEY_L) then      llueve := 1 - llueve;
  if fw_was_key_pressed(FW_KEY_R) then      Rayo;
  if fw_was_key_pressed(FW_KEY_B) then      Balde;
  if fw_was_key_pressed(FW_KEY_T) then      TirarseAlPiso;
  if fw_was_key_pressed(FW_KEY_P) then      fw_matter_hit(leyes, heroe, 'antidote', 1);
  if fw_was_key_pressed(FW_KEY_A) then      CambiarArmadura;
  if fw_was_key_pressed(FW_KEY_O) then
    for i := 0 to 2 do
      fw_matter_set_state(leyes, espadas[i], 'oiled', 1);
  Caminar;
end;

{ Lo que tiene cerca cada cosa: lluvia, hongos, veneno, fuego }
procedure Exponer;
var
  i: LongInt;
begin
  if llueve <> 0 then
  begin
    for i := 0 to 2 do
      fw_matter_expose(leyes, espadas[i], 'rain', 1);
    fw_matter_expose(leyes, armadura, 'rain', 1);
    fw_matter_expose(leyes, heroe, 'rain', 1);
  end;
  if Cerca(HONGOS_DESDE, HONGOS_HASTA) then
    fw_matter_expose(leyes, heroe, 'spores', 1);
  if Cerca(VENENO_DESDE, VENENO_HASTA) then
    fw_matter_expose(leyes, heroe, 'poison', 1);
  if Cerca(BRASERO_DESDE, BRASERO_HASTA) then
  begin
    fw_matter_expose(leyes, armadura, 'fire', 1);
    fw_matter_expose(leyes, heroe, 'fire', 0.3);
  end;
end;

{ Lo que acaba de pasar, en palabras }
procedure Contar;
var
  i: LongInt;
begin
  if fw_matter_rose(leyes, armadura, 'burning', 0.5) then
    Avisar(Format('La armadura de %s se prende fuego', [NOMBRE_ARMADURA[tipo_armadura]]));
  if fw_matter_fell(leyes, armadura, 'burning', 0.5) then
    Avisar('Se apaga el fuego');
  if fw_matter_rose(leyes, armadura, 'hot', 0.5) then
    Avisar(Format('La armadura de %s quema de caliente', [NOMBRE_ARMADURA[tipo_armadura]]));
  if fw_matter_rose(leyes, heroe, 'stunned', 0.3) then
    Avisar('El rayo te aturde');
  if fw_matter_rose(leyes, heroe, 'confused', 0.5) then
    Avisar('Confundido: las flechas van al reves');
  if fw_matter_rose(leyes, heroe, 'poisoned', 0.5) then
    Avisar('Envenenado');
  if fw_matter_fell(leyes, heroe, 'poisoned', 0.5) then
    Avisar('El veneno se va');
  if fw_matter_fell(leyes, heroe, 'shocked', 0.1) then
    Avisar('Descargado');
  for i := 0 to 2 do
    if fw_matter_rose(leyes, espadas[i], 'rust', 0.3) then
      Avisar(Format('La espada de %s se oxida', [NOMBRE_METAL[i]]));
end;

procedure Actualizar;
begin
  cuadro := cuadro + 1;
  Exponer;
  fw_matter_update(leyes, PASO);
  Contar;
  if aviso_tiempo > 0 then
    aviso_tiempo := aviso_tiempo - 1;
end;

procedure DibujarLluvia;
var
  i, gota_x, gota_y: LongInt;
begin
  if llueve = 0 then
    Exit;
  for i := 0 to 39 do
  begin
    gota_x := (i * 37 + cuadro * 3) mod ANCHO;
    gota_y := (i * 53 + cuadro * 7) mod 150;
    fw_draw_line(gota_x, gota_y, gota_x - 2, gota_y + 6, fw_rgb(90, 100, 130));
  end;
end;

{ El brillo pinta la hoja; el oxido la tine de rojizo; con el brasero, refleja }
procedure DibujarEspadas;
var
  i, brillo, oxido, hoja_x: LongInt;
  valor: Double;
  texto: AnsiString;
begin
  for i := 0 to 2 do
  begin
    valor := fw_matter_value(leyes, espadas[i], 'shine');
    brillo := Trunc(valor * 100.0);
    oxido := Cuanto(espadas[i], 'rust');
    hoja_x := 24 + i * 26;
    fw_fill_rect(hoja_x - 6, 112, 16, 4, fw_rgb(90, 70, 50));
    fw_fill_rect(hoja_x, 116, 4, 14, fw_rgb(70, 50, 36));
    fw_fill_rect(hoja_x, 50, 4, 62,
                 fw_rgb(60 + brillo + oxido div 2, 60 + brillo - oxido div 4,
                        70 + brillo - oxido div 2));
    fw_fill_rect(hoja_x + 1, 54, 1, brillo div 2, fw_rgb(255, 220, 160));   { el reflejo }
    texto := Format('%-8s oxido %d', [NOMBRE_METAL[i], oxido]);
    fw_draw_debug_text(PChar(texto), 4, 136 + i * 10, fw_rgb(200, 170, 140));
  end;
end;

procedure DibujarPiso;
var
  llama: LongInt;
begin
  fw_fill_rect(106, PISO + 14, 210, 4, fw_rgb(50, 46, 44));
  fw_fill_rect(HONGOS_DESDE, PISO + 10, HONGOS_HASTA - HONGOS_DESDE, 4, fw_rgb(150, 90, 160));
  fw_fill_rect(VENENO_DESDE, PISO + 12, VENENO_HASTA - VENENO_DESDE, 2, fw_rgb(80, 160, 60));
  llama := 6 + cuadro mod 4;
  fw_fill_rect(BRASERO_DESDE + 8, PISO + 6, 12, 8, fw_rgb(80, 70, 60));
  fw_fill_rect(BRASERO_DESDE + 10, PISO + 6 - llama, 8, llama, fw_rgb(240, 140, 40));
end;

{ El color dice como esta: ardiendo, electrizado, envenenado }
procedure DibujarHeroe;
var
  piel, color_armadura: FwColor;
begin
  piel := fw_rgb(220, 190, 150);
  if Cuanto(heroe, 'poisoned') >= 50 then piel := fw_rgb(150, 190, 120);
  if tipo_armadura = 0 then
    color_armadura := fw_rgb(110, 80, 50)
  else
    color_armadura := fw_rgb(150, 150, 160);
  if Cuanto(armadura, 'hot') >= 50 then     color_armadura := fw_rgb(200, 90, 60);
  if Cuanto(armadura, 'burning') >= 50 then color_armadura := fw_rgb(250, 150, 40);
  if Cuanto(heroe, 'shocked') >= 30 then    color_armadura := fw_rgb(250, 250, 150);
  fw_fill_rect(x - 3, PISO - 22, 6, 6, piel);
  fw_fill_rect(x - 5, PISO - 16, 10, 16, color_armadura);
  fw_fill_rect(x - 4, PISO, 3, 14, color_armadura);
  fw_fill_rect(x + 1, PISO, 3, 14, color_armadura);
  if Cuanto(heroe, 'confused') >= 50 then
    fw_draw_debug_text('?', x - 3, PISO - 32, fw_rgb(240, 220, 120));
end;

procedure DibujarInterfaz;
var
  texto: AnsiString;
begin
  texto := Format('%s  mojada %d  calor %d  fuego %d',
                  [NOMBRE_ARMADURA[tipo_armadura], Cuanto(armadura, 'wet'), Cuanto(armadura, 'hot'),
                   Cuanto(armadura, 'burning')]);
  fw_draw_debug_text(PChar(texto), 4, 4, fw_rgb(220, 220, 230));
  texto := Format('heroe  rayo %d  aturdido %d', [Cuanto(heroe, 'shocked'),
                  Cuanto(heroe, 'stunned')]);
  fw_draw_debug_text(PChar(texto), 4, 14, fw_rgb(220, 220, 230));
  texto := Format('veneno %d  confundido %d', [Cuanto(heroe, 'poisoned'),
                  Cuanto(heroe, 'confused')]);
  fw_draw_debug_text(PChar(texto), 4, 24, fw_rgb(220, 220, 230));
  if llueve <> 0 then
    fw_draw_debug_text('lluvia', ANCHO - 52, 14, fw_rgb(140, 160, 220));
  if aviso_tiempo > 0 then
    fw_draw_debug_text(PChar(aviso), 4, ALTO - 12, fw_rgb(240, 200, 120));
end;

begin
  if not fw_init('94 - Materia', ANCHO * ZOOM, ALTO * ZOOM, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
  Preparar;

  while fw_frame() do
  begin
    { entrada }
    Teclas;

    { logica }
    Actualizar;

    { dibujo }
    fw_clear(fw_rgb(16, 14, 20));
    DibujarPiso;
    DibujarEspadas;
    DibujarHeroe;
    DibujarLluvia;

    { interfaz }
    DibujarInterfaz;
  end;

  fw_matter_free(leyes);
  fw_shutdown();
end.
