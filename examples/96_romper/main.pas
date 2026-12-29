{ Ejemplo 96 - Romper: armas, materiales y atributos

  Que se rompe y que no sale de los materiales, no de una tabla: el filo
  corta lo mas blando que el (la enredadera, la caja) y contra la piedra se
  mella; la maza rompe lo quebradizo (el vidrio de un golpe) y la piedra con
  mucha fuerza; la reja oxidada cede antes que una nueva; con el puno el
  vidrio se rompe, pero la mano sangra. La fuerza del golpe sale de los
  atributos: fuerza por el peso del arma (y la destreza para el filo y la
  punta). Los estados cambian los atributos: envenenado pierde fuerza; una
  pocion la sube por unos segundos.

    Izq Der    elegir el blanco
    1 a 5      puno, daga, espada, hacha, maza
    Espacio    golpear
    A          afilar el arma
    V          te pega un dardo envenenado
    P          tomar una pocion de fuerza (10 segundos)
    Esc        salir

  Novedades: fw_matter_strike, fw_matter_add_stat_effect, fw_matter_apply_stats. }
program Romper;

uses SysUtils, fw;

const
  ANCHO = 320;
  ALTO = 180;
  ZOOM = 4;
  SE_VE_AVISO = 90;      { cuadros que se ve lo que paso }
  BLANCOS = 6;
  ARMAS = 5;

  NOMBRE_BLANCO: array[0..5] of PChar = ('caja', 'puerta de roble', 'reja oxidada', 'ventana',
                                         'muro', 'enredadera');
  MATERIAL_BLANCO: array[0..5] of PChar = ('wood', 'oak', 'iron', 'glass', 'stone', 'vine');
  NOMBRE_ARMA: array[0..4] of PChar = ('puno', 'daga', 'espada', 'hacha', 'maza');
  MATERIAL_ARMA: array[0..4] of PChar = ('', 'steel', 'steel', 'steel', 'iron');
  GOLPE_ARMA: array[0..4] of LongInt = (FW_STRIKE_BLUNT, FW_STRIKE_PIERCE, FW_STRIKE_CUT,
                                        FW_STRIKE_CUT, FW_STRIKE_BLUNT);
  PESO_ARMA: array[0..4] of LongInt = (10, 5, 15, 25, 30);         { en decimas de kilo }
  COLOR_BLANCO: array[0..5, 0..2] of LongInt = ((130, 95, 55), (95, 65, 40), (120, 70, 50),
                                                (150, 190, 210), (110, 105, 100), (50, 110, 60));

var
  leyes: FwMatter;
  atributos: FwStats;             { fuerza y destreza del heroe }
  heroe: LongInt = 0;
  blancos_cosas: array[0..5] of LongInt;
  armas_cosas: array[0..4] of LongInt;   { el puno es el heroe mismo }
  blanco: LongInt = 0;            { indice en NOMBRE_BLANCO }
  arma: LongInt = 4;              { indice en NOMBRE_ARMA }
  aviso_tiempo: LongInt = 0;
  aviso: AnsiString = '';

procedure Avisar(texto: AnsiString);
begin
  aviso := texto;
  aviso_tiempo := SE_VE_AVISO;
end;

function Cuanto(cosa: LongInt; estado: PChar): LongInt;
var
  valor: Double;
begin
  valor := fw_matter_state(leyes, cosa, estado);
  Result := Trunc(valor * 100.0);
end;

function Atributo(nombre: PChar): LongInt;
var
  valor: Double;
begin
  valor := fw_stats_get(atributos, nombre);
  Result := Trunc(valor + 0.5);
end;

{ El roble: madera mas dura y pesada que la comun }
procedure Preparar;
var
  i: LongInt;
begin
  leyes := fw_matter_create();
  fw_matter_add_nature(leyes);
  fw_matter_set_property(leyes, 'oak', 'hardness', 0.6);
  fw_matter_set_property(leyes, 'oak', 'density', 0.35);
  fw_matter_set_property(leyes, 'oak', 'flammable', 0.5);
  fw_matter_set_property(leyes, 'oak', 'brittle', 0.1);
  for i := 0 to BLANCOS - 1 do
    blancos_cosas[i] := fw_matter_thing(leyes, MATERIAL_BLANCO[i]);
  fw_matter_set_state(leyes, blancos_cosas[2], 'rust', 0.8);
  heroe := fw_matter_thing(leyes, 'flesh');
  armas_cosas[0] := heroe;
  for i := 1 to ARMAS - 1 do
    armas_cosas[i] := fw_matter_thing(leyes, MATERIAL_ARMA[i]);
  atributos := fw_stats_create();
  fw_stats_set_base(atributos, 'strength', 10);
  fw_stats_set_base(atributos, 'dexterity', 10);
end;

{ Fuerza por peso; el filo y la punta tambien piden destreza }
function FuerzaDelGolpe: Single;
var
  fuerza: LongInt;
begin
  fuerza := Atributo('strength');
  if GOLPE_ARMA[arma] <> FW_STRIKE_BLUNT then
    fuerza := (fuerza + Atributo('dexterity')) div 2;
  Result := fuerza * PESO_ARMA[arma] / 100.0;
end;

procedure Golpear;
var
  cosa, mellado, sangre: LongInt;
  rompio: Double;
begin
  cosa := blancos_cosas[blanco];
  if Cuanto(cosa, 'broken') >= 100 then
  begin
    Avisar('Ya esta roto');
    Exit;
  end;
  mellado := Cuanto(armas_cosas[arma], 'dull');
  sangre := Cuanto(heroe, 'bleeding');
  rompio := fw_matter_strike(leyes, cosa, armas_cosas[arma], FuerzaDelGolpe, GOLPE_ARMA[arma]);
  if Cuanto(cosa, 'broken') >= 100 then
    Avisar(Format('Rompiste %s', [NOMBRE_BLANCO[blanco]]))
  else if (arma = 0) and (Cuanto(heroe, 'bleeding') > sangre) then
    Avisar('Te sangra la mano')
  else if Cuanto(armas_cosas[arma], 'dull') > mellado + 2 then
    Avisar(Format('La %s se mella contra %s', [NOMBRE_ARMA[arma], NOMBRE_BLANCO[blanco]]))
  else if Trunc(rompio * 1000.0) < 20 then
    Avisar('Casi nada')
  else
    Avisar(Format('Golpe: %d%% roto', [Cuanto(cosa, 'broken')]));
end;

procedure Teclas;
begin
  if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
  if fw_was_key_pressed(FW_KEY_LEFT) then   blanco := (blanco + BLANCOS - 1) mod BLANCOS;
  if fw_was_key_pressed(FW_KEY_RIGHT) then  blanco := (blanco + 1) mod BLANCOS;
  if fw_was_key_pressed(FW_KEY_1) then      arma := 0;
  if fw_was_key_pressed(FW_KEY_2) then      arma := 1;
  if fw_was_key_pressed(FW_KEY_3) then      arma := 2;
  if fw_was_key_pressed(FW_KEY_4) then      arma := 3;
  if fw_was_key_pressed(FW_KEY_5) then      arma := 4;
  if fw_was_key_pressed(FW_KEY_SPACE) then  Golpear;
  if fw_was_key_pressed(FW_KEY_A) and (arma > 0) then
  begin
    fw_matter_hit(leyes, armas_cosas[arma], 'whetstone', 1);
    Avisar('Afilada');
  end;
  if fw_was_key_pressed(FW_KEY_V) then
  begin
    fw_matter_hit(leyes, heroe, 'poison', 1);
    Avisar('Un dardo envenenado: menos fuerza');
  end;
  if fw_was_key_pressed(FW_KEY_P) then
  begin
    fw_stats_add(atributos, 'pocion', 'strength', 10, 0, 10);
    Avisar('Pocion de fuerza');
  end;
end;

procedure Actualizar;
begin
  fw_matter_update(leyes, fw_delta());
  fw_matter_apply_stats(leyes, heroe, atributos);
  if aviso_tiempo > 0 then
    aviso_tiempo := aviso_tiempo - 1;
end;

{ Cada blanco con su color; las grietas crecen con lo roto, y roto es escombro }
procedure DibujarBlancos;
var
  i, k, x, roto: LongInt;
  color: FwColor;
begin
  for i := 0 to BLANCOS - 1 do
  begin
    x := 12 + i * 50;
    roto := Cuanto(blancos_cosas[i], 'broken');
    color := fw_rgb(COLOR_BLANCO[i, 0], COLOR_BLANCO[i, 1], COLOR_BLANCO[i, 2]);
    if roto >= 100 then
    begin
      for k := 0 to 5 do
        fw_fill_rect(x + k * 7, 100 + (k * 5) mod 8, 6, 4, color);
    end
    else
    begin
      fw_fill_rect(x, 40, 40, 64, color);
      for k := 0 to roto div 15 - 1 do
        fw_draw_line(x + 6 + k * 5, 44 + k * 7, x + 20 + k * 3, 60 + k * 6,
                     fw_rgb(20, 16, 14));
    end;
    if i = blanco then
      fw_draw_line(x, 110, x + 40, 110, fw_rgb(240, 240, 240));
  end;
end;

procedure DibujarInterfaz;
var
  texto: AnsiString;
begin
  texto := Format('%s, roto %d%%', [NOMBRE_BLANCO[blanco],
                  Cuanto(blancos_cosas[blanco], 'broken')]);
  fw_draw_debug_text(PChar(texto), 4, 4, fw_rgb(220, 220, 230));
  texto := Format('fuerza %d  destreza %d  veneno %d', [Atributo('strength'),
                  Atributo('dexterity'), Cuanto(heroe, 'poisoned')]);
  fw_draw_debug_text(PChar(texto), 4, 14, fw_rgb(220, 220, 230));
  if arma = 0 then
    texto := Format('puno, la mano sangra %d', [Cuanto(heroe, 'bleeding')])
  else
    texto := Format('%s, mellada %d', [NOMBRE_ARMA[arma], Cuanto(armas_cosas[arma], 'dull')]);
  fw_draw_debug_text(PChar(texto), 4, 124, fw_rgb(220, 220, 230));
  if aviso_tiempo > 0 then
    fw_draw_debug_text(PChar(aviso), 4, 140, fw_rgb(240, 200, 120));
end;

begin
  if not fw_init('96 - Romper', ANCHO * ZOOM, ALTO * ZOOM, FW_INIT_RESIZABLE) then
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
    fw_clear(fw_rgb(18, 16, 20));
    DibujarBlancos;

    { interfaz }
    DibujarInterfaz;
  end;

  fw_stats_free(atributos);
  fw_matter_free(leyes);
  fw_shutdown();
end.
