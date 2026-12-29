{ Ejemplo 88 - Golpe a tiempo: la animacion sigue al combate

  Un caballero (arte LPC) camina por un patio con un charco y prueba tres
  golpes: liviano, normal y pesado. Los tres usan la misma animacion de la
  hoja, pero cada uno dura lo que dicen su preparacion, su impacto y su
  vuelta: la animacion no corre sola, el golpe la pone en su momento.
  En el charco se refleja, aunque los cuadros de la hoja vengan recortados.

    Flechas / WASD   caminar
    Espacio          golpear
    1 / 2 / 3        golpe liviano / normal / pesado
    Esc              salir

  La hoja (assets/caballero.json, con el formato de Aseprite) la arma
  juegos/cripta/herramientas/armar_lpc.ps1 con piezas del LPC; los autores
  estan en assets/CREDITOS.txt.

  Novedades: fw_anim_set_progress, fw_anim_progress, fw_anim_length,
  fw_water_reflect_anim. }
program GolpeATiempo;

uses SysUtils, fw;

const
  ANCHO = 320;
  ALTO = 180;
  CASILLA = 32;      { pixeles }
  PASO = 1;          { pixeles por cuadro al caminar }
  CADA_ONDA = 18;    { cuadros entre ondas al caminar por el agua }
  FASES = 3;         { preparacion, impacto, vuelta }
  ESCALA = 2;        { pixeles de la barra por cuadro de golpe }

type
  { Cuantos cuadros (de 1/60 s) dura cada fase }
  TGolpe = record
    nombre: PChar;
    duraciones: array[0..FASES - 1] of LongInt;
  end;

const
  GOLPES: array[0..2] of TGolpe = (
    (nombre: 'liviano'; duraciones: (6, 4, 8)),
    (nombre: 'normal'; duraciones: (18, 6, 18)),
    (nombre: 'pesado'; duraciones: (48, 9, 42))
  );

  PATIO = '..........'#10 +
          '..........'#10 +
          '......~~~.'#10 +
          '.....~~~~.'#10 +
          '......~~..'#10 +
          '..........';

var
  caballero: FwAnimator;
  caballero_x: Single = 100;        { los pies, en pixeles }
  caballero_y: Single = 110;
  charco: FwGrid;                   { las casillas de agua }
  golpe_elegido: LongInt = 1;
  golpeando: Boolean = False;
  cuadros_golpe: LongInt = 0;       { cuadros desde que empezo el golpe }
  hasta_la_onda: LongInt = 0;       { cuadros hasta la proxima onda en el agua }

procedure PrepararPatio;
begin
  charco := fw_grid_from_text(PATIO);
  fw_grid_set_cell_size(charco, CASILLA, CASILLA);
  fw_water_setup(charco, '~');
  fw_water_set_color(fw_rgba(30, 50, 70, 170));
  caballero := fw_anim_load_aseprite('assets/caballero.json');
  fw_anim_play(caballero, 'quieto');
end;

{ En que fase va el golpe (0 preparacion, 1 impacto, 2 vuelta; FASES si
  termino) y cuantos cuadros lleva en esa fase }
function FaseDelGolpe(out en_la_fase: LongInt): LongInt;
var
  cuadros, fase: LongInt;
begin
  cuadros := cuadros_golpe;
  for fase := 0 to FASES - 1 do
  begin
    if cuadros < GOLPES[golpe_elegido].duraciones[fase] then
    begin
      en_la_fase := cuadros;
      Exit(fase);
    end;
    cuadros := cuadros - GOLPES[golpe_elegido].duraciones[fase];
  end;
  en_la_fase := 0;
  Result := FASES;
end;

{ -1, 0 o 1: en diagonal tambien un paso por eje, siempre pixeles enteros }
function Signo(valor: Single): LongInt;
begin
  if valor > 0 then
    Exit(1);
  if valor < 0 then
    Exit(-1);
  Result := 0;
end;

procedure Caminar;
var
  paso_x, paso_y: LongInt;
begin
  paso_x := Signo(fw_axis_x());
  paso_y := Signo(fw_axis_y());
  if (paso_x = 0) and (paso_y = 0) then
  begin
    fw_anim_play(caballero, 'quieto');
    Exit;
  end;
  fw_anim_face(caballero, paso_x, paso_y);
  fw_anim_play(caballero, 'caminar');
  caballero_x := fw_clamp(caballero_x + paso_x * PASO, 16, ANCHO - 16);
  caballero_y := fw_clamp(caballero_y + paso_y * PASO, 40, ALTO - 4);
  hasta_la_onda := hasta_la_onda - 1;
  if (hasta_la_onda <= 0) and fw_water_is_at(caballero_x, caballero_y) then
  begin
    fw_water_ripple(caballero_x, caballero_y);
    hasta_la_onda := CADA_ONDA;
  end;
end;

{ La hoja tiene 6 cuadros de golpe: 2 de preparacion, 2 de impacto y 2 de
  vuelta. Cada fase recorre su tercio de la animacion, dure lo que dure. }
procedure Golpear;
var
  fase, en_la_fase, largo_fase, hecho: LongInt;
begin
  cuadros_golpe := cuadros_golpe + 1;
  fase := FaseDelGolpe(en_la_fase);
  if fase = FASES then
  begin
    golpeando := False;
    fw_anim_play(caballero, 'quieto');
    Exit;
  end;
  largo_fase := GOLPES[golpe_elegido].duraciones[fase];
  hecho := fase * largo_fase + en_la_fase;        { en partes de largo_fase }
  fw_anim_set_progress(caballero, hecho / (FASES * largo_fase));
end;

procedure Teclas;
begin
  if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
  if fw_was_key_pressed(FW_KEY_1) then      golpe_elegido := 0;
  if fw_was_key_pressed(FW_KEY_2) then      golpe_elegido := 1;
  if fw_was_key_pressed(FW_KEY_3) then      golpe_elegido := 2;
  if fw_was_key_pressed(FW_KEY_SPACE) and not golpeando then
  begin
    golpeando := True;
    cuadros_golpe := 0;
    fw_anim_play(caballero, 'golpe');
    fw_anim_restart(caballero);
  end;
end;

procedure DibujarPatio;
var
  fila, col: LongInt;
  piso: FwColor;
begin
  for fila := 0 to fw_grid_rows(charco) - 1 do
    for col := 0 to fw_grid_cols(charco) - 1 do
    begin
      piso := fw_rgb(46, 44, 50);
      if (col + fila) mod 2 = 1 then
        piso := fw_rgb(40, 38, 44);
      if fw_grid_is(charco, col, fila, '~') then
        piso := fw_rgb(18, 26, 36);
      fw_fill_rect(col * CASILLA, fila * CASILLA, CASILLA, CASILLA, piso);
    end;
end;

procedure DibujarCaballero;
var
  fase, en_la_fase: LongInt;
  tinte: FwColor;
begin
  fase := FaseDelGolpe(en_la_fase);
  tinte := FW_WHITE;
  if golpeando and (fase = 1) then
    tinte := fw_rgb(255, 225, 190);                 { el impacto destella }
  fw_anim_set_tint(caballero, tinte);
  fw_water_begin();
  fw_water_reflect_anim(caballero, caballero_x, caballero_y);
  fw_water_end();
  fw_anim_draw(caballero, caballero_x, caballero_y, FW_FLIP_NONE);
end;

{ Las tres fases del golpe elegido, a escala, y por donde va }
procedure DibujarFases;
const
  COLORES: array[0..FASES - 1] of array[0..2] of Byte = ((90, 110, 160), (230, 170, 80),
                                                         (90, 140, 100));
var
  x, fase, largo: LongInt;
begin
  x := 8;
  for fase := 0 to FASES - 1 do
  begin
    largo := GOLPES[golpe_elegido].duraciones[fase];
    fw_fill_rect(x, 20, largo * ESCALA, 6,
                 fw_rgb(COLORES[fase][0], COLORES[fase][1], COLORES[fase][2]));
    x := x + largo * ESCALA;
  end;
  if golpeando then
    fw_fill_rect(8 + cuadros_golpe * ESCALA, 17, 1, 12, FW_WHITE);
end;

procedure DibujarTextos;
var
  linea: AnsiString;
  cuenta: Double;
  porcentaje, largo_ms: LongInt;
begin
  with GOLPES[golpe_elegido] do
    linea := Format('golpe %s: %d + %d + %d cuadros', [nombre, duraciones[0], duraciones[1], duraciones[2]]);
  fw_draw_debug_text(PChar(linea), 8, 6, FW_WHITE);
  cuenta := fw_anim_progress(caballero) * 100.0;    { en Double, como en C y en Python }
  cuenta := cuenta + 0.5;
  porcentaje := Trunc(cuenta);
  cuenta := fw_anim_length(caballero) * 1000.0;
  cuenta := cuenta + 0.5;
  largo_ms := Trunc(cuenta);
  linea := Format('%s %d%%  (en la hoja dura %d ms)',
                  [fw_anim_current(caballero), porcentaje, largo_ms]);
  fw_draw_debug_text(PChar(linea), 8, 32, fw_rgb(170, 180, 200));
  fw_draw_debug_text('Espacio golpe   1 2 3 cambia el golpe', 8, ALTO - 12,
                     fw_rgb(150, 160, 180));
end;

begin
  if not fw_init('88 - Golpe a tiempo', ANCHO * 3, ALTO * 3, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
  PrepararPatio;

  while fw_frame() do
  begin
    { entrada }
    Teclas;
    { logica }
    if golpeando then
      Golpear
    else
      Caminar;
    { dibujo }
    fw_clear(fw_rgb(20, 20, 24));
    DibujarPatio;
    DibujarCaballero;
    { interfaz }
    DibujarFases;
    DibujarTextos;
  end;

  fw_grid_free(charco);
  fw_shutdown();
end.
