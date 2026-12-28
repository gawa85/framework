{ Ejemplo 76 - Mundo procedural: biomas, ciudades con nombre y un pueblo
  
  Todo sale de una semilla con nombre. El mundo (estilo Civilization) mezcla
  dos ruidos, altura y humedad, y una tabla de biomas; los bordes se hunden
  para que quede un continente. Las ciudades se reparten sin amontonarse y
  cada una recibe un nombre inventado a partir de nombres de verdad. El
  pueblo copia el estilo de una muestra chica (casas, puertas, calles,
  arboles) alrededor de dos calles que se dejan puestas a mano.
  
    Tab  mundo / pueblo      S  otra semilla      Esc  salir
  
  Novedades: fw_seed_text, fw_rng_create, fw_rng_seed, fw_scatter_grid,
  fw_scatter_x, fw_scatter_y, fw_grid_biomes, fw_grid_synthesize,
  fw_names_create, fw_names_make. }
program MundoProcedural;

uses SysUtils, fw;

const
  ANCHO = 480;
  ALTO = 270;
  ARRIBA = 20;              { barra de texto }
  MUNDO_COLS = 96;
  MUNDO_FILAS = 50;
  CASILLA = 5;
  PUEBLO_COLS = 60;
  PUEBLO_FILAS = 31;
  CASILLA_PUEBLO = 8;
  CIUDADES = 14;
  SEMILLAS = 4;

  { De lo mas bajo a lo mas alto; en cada renglon, de seco a humedo }
  BIOMAS = '~~~~|~~--|-aap|dppb|dpbs|mmbs|mmmn';

  SEMILLAS_NOMBRE: array[0..SEMILLAS - 1] of PChar = ('Valle Hondo', 'Costa Brava',
                                                      'Tierra Rota', 'Mar de Sal');

  LUGARES = 'Valparaiso, Valdivia, Varela, Avellaneda, Aldaba, Albarracin, Salamanca, ' +
            'Saladillo, Tandil, Tafi, Merlo, Mercedes, Junin, Jachal, Olavarria, Oran, ' +
            'Rauch, Rufino, Lobos, Lujan, Zarate, Zapala, Belen, Bragado, Chascomus';

  MUESTRA_PUEBLO = '..T....#....T.'#10 +
                   '.HHH...#.HHH..'#10 +
                   '.HdH...#.HdH..'#10 +
                   '.......#......'#10 +
                   '##############'#10 +
                   '...T...#..TT..'#10 +
                   '.HHHH..#......'#10 +
                   '.HddH..#.HHH..'#10 +
                   '.......#.HdH..'#10 +
                   '..TT...#......';

var
  mundo, pueblo, muestra: FwGrid;
  azar: FwRng;
  nombres: FwNames;
  semillaElegida: LongInt = 0;
  verPueblo: Boolean = False;
  puebloOk: Boolean = False;
  cantidadCiudades: LongInt = 0;
  ciudadCol, ciudadFila: array[0..CIUDADES - 1] of Single;
  ciudadNombre: array[0..CIUDADES - 1] of AnsiString;
  vista: AnsiString;

procedure Colores;
begin
  fw_grid_set_color(mundo, '~', fw_rgb(20, 46, 100));
  fw_grid_set_color(mundo, '-', fw_rgb(40, 86, 150));
  fw_grid_set_color(mundo, 'a', fw_rgb(214, 196, 138));
  fw_grid_set_color(mundo, 'd', fw_rgb(200, 170, 100));
  fw_grid_set_color(mundo, 'p', fw_rgb(96, 158, 70));
  fw_grid_set_color(mundo, 'b', fw_rgb(44, 112, 52));
  fw_grid_set_color(mundo, 's', fw_rgb(30, 86, 60));
  fw_grid_set_color(mundo, 'm', fw_rgb(128, 118, 108));
  fw_grid_set_color(mundo, 'n', fw_rgb(236, 236, 246));
  fw_grid_set_color(pueblo, '.', fw_rgb(84, 140, 64));
  fw_grid_set_color(pueblo, 'T', fw_rgb(36, 92, 44));
  fw_grid_set_color(pueblo, 'H', fw_rgb(150, 70, 50));
  fw_grid_set_color(pueblo, 'd', fw_rgb(90, 50, 30));
  fw_grid_set_color(pueblo, '#', fw_rgb(170, 150, 120));
  fw_grid_set_color(pueblo, '?', fw_rgb(0, 0, 0));
end;

procedure ArmarMundo(semilla: Cardinal);
var
  i: LongInt;
begin
  fw_grid_biomes(mundo, semilla, 0.07, 0.8, BIOMAS);
  fw_rng_seed(azar, semilla);
  cantidadCiudades := fw_scatter_grid(mundo, azar, 'pdb', 9, CIUDADES);
  for i := 0 to cantidadCiudades - 1 do
  begin
    ciudadCol[i] := fw_scatter_x(i);
    ciudadFila[i] := fw_scatter_y(i);
  end;
  for i := 0 to cantidadCiudades - 1 do
    ciudadNombre[i] := fw_names_make(nombres, azar, 4, 9);
end;

{ Dos calles puestas a mano; el resto lo completa la muestra }
procedure ArmarPueblo(semilla: Cardinal);
var
  fila, col: LongInt;
begin
  for fila := 0 to PUEBLO_FILAS - 1 do
    for col := 0 to PUEBLO_COLS - 1 do
      fw_grid_set(pueblo, col, fila, Ord('?'));
  for col := 0 to PUEBLO_COLS - 1 do
    fw_grid_set(pueblo, col, 15, Ord('#'));
  for fila := 0 to PUEBLO_FILAS - 1 do
    fw_grid_set(pueblo, 22, fila, Ord('#'));
  puebloOk := fw_grid_synthesize(pueblo, muestra, semilla, Ord('?'));
end;

procedure ArmarTodo;
var
  semilla: Cardinal;
begin
  semilla := fw_seed_text(SEMILLAS_NOMBRE[semillaElegida]);
  ArmarMundo(semilla);
  ArmarPueblo(semilla);
end;

procedure DibujarMundo;
var
  i: LongInt;
  x, y: Single;
begin
  fw_grid_draw(mundo);
  for i := 0 to cantidadCiudades - 1 do
  begin
    x := ciudadCol[i] * CASILLA + CASILLA / 2.0;
    y := ARRIBA + ciudadFila[i] * CASILLA + CASILLA / 2.0;
    fw_fill_rect(x - 2, y - 2, 5, 5, fw_rgb(250, 230, 120));
    fw_draw_rect(x - 3, y - 3, 7, 7, fw_rgb(40, 20, 10));
    fw_draw_debug_text(PChar(ciudadNombre[i]), x + 6, y - 2, fw_rgb(0, 0, 0));
    fw_draw_debug_text(PChar(ciudadNombre[i]), x + 5, y - 3, FW_WHITE);
  end;
end;

begin
  if not fw_init('76 - Mundo procedural', ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
  mundo := fw_grid_create(MUNDO_COLS, MUNDO_FILAS, Ord('~'));
  fw_grid_set_cell_size(mundo, CASILLA, CASILLA);
  fw_grid_set_origin(mundo, 0, ARRIBA);
  pueblo := fw_grid_create(PUEBLO_COLS, PUEBLO_FILAS, Ord('?'));
  fw_grid_set_cell_size(pueblo, CASILLA_PUEBLO, CASILLA_PUEBLO);
  fw_grid_set_origin(pueblo, 0, ARRIBA);
  muestra := fw_grid_from_text(MUESTRA_PUEBLO);
  azar := fw_rng_create(1);
  nombres := fw_names_create(LUGARES, 2);
  Colores;
  ArmarTodo;

  while fw_frame() do
  begin
    if fw_was_key_pressed(FW_KEY_ESCAPE) then
      fw_quit();
    if fw_was_key_pressed(FW_KEY_TAB) then
      verPueblo := not verPueblo;
    if fw_was_key_pressed(FW_KEY_S) then
    begin
      semillaElegida := (semillaElegida + 1) mod SEMILLAS;
      ArmarTodo;
    end;
    fw_clear(fw_rgb(10, 12, 18));
    if verPueblo then
      fw_grid_draw(pueblo)
    else
      DibujarMundo;
    vista := 'mundo';
    if verPueblo and puebloOk then
      vista := 'pueblo';
    if verPueblo and not puebloOk then
      vista := 'pueblo (no encajo)';
    fw_draw_debug_text(PChar(Format('semilla "%s" (%s)   %s   Tab  S',
                       [String(SEMILLAS_NOMBRE[semillaElegida]),
                        IntToHex(Int64(fw_seed_text(SEMILLAS_NOMBRE[semillaElegida])), 8),
                        vista])), 6, 6, FW_WHITE);
  end;

  fw_shutdown();
end.
