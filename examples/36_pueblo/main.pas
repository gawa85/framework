{ Ejemplo 36 - Pueblo y dialogos

  Un pueblo con cuatro vecinos para hablar. Las charlas tienen opciones que
  dependen de lo que ya paso (oro, misiones, si tenes espada) y lo cambian.
  Dos misiones: hierbas para la curandera y la gema del otro lado del rio.

    WASD / flechas     caminar
    E                  hablar con quien esta cerca
    En una charla      flechas o 1..9 eligen, Enter / Espacio / E siguen,
                       o con el mouse
    J                  diario de misiones

  El mapa (assets/pueblo.txt) y las charlas (assets/dialogos.json) son
  datos: se cambian sin recompilar. Las variables de las charlas y las
  misiones viven en un solo FwData, que seria la partida guardada.

  Novedades: fw_dialog_create, fw_dialog_load, fw_dialog_check_all,
  fw_dialog_set_variables, fw_dialog_start, fw_dialog_is_active,
  fw_dialog_update, fw_dialog_draw, fw_dialog_next_event, fw_quests_create,
  fw_quest_define, fw_quest_advance, fw_quest_state, fw_quest_progress,
  fw_quest_goal, fw_quest_title, fw_quest_description, fw_quest_count,
  fw_quest_id, fw_quests_next_change. }
program PuebloYDialogos;

uses SysUtils, fw;

const
  ANCHO_PANTALLA = 480;     { pantalla logica }
  ALTO_PANTALLA  = 270;
  CASILLA        = 16;      { pixeles }
  VELOCIDAD      = 80;      { pixeles por segundo }
  MEDIO_CUERPO   = 5;       { el jugador ocupa 10 x 10 pixeles }
  ALCANCE_CHARLA = 24;      { pixeles para poder hablar }
  MAX_HIERBAS    = 8;
  PISABLE        = '.,=';   { pasto, camino, puente }
  DURACION_AVISO = 3;       { segundos }
  VECINOS        = 4;

type
  TVecino = record
    nombre: String;
    letra: Char;            { donde esta en el mapa }
    nodo: String;           { donde empieza su charla }
    color: FwColor;
    x, y: Single;
  end;

var
  vecinosDelPueblo: array[0..VECINOS - 1] of TVecino;
  mapa: FwGrid;
  estado: FwData;           { variables de las charlas y misiones }
  charla: FwDialog;
  misiones: FwQuests;
  jugadorX, jugadorY: Single;
  hierbasX, hierbasY: array[0..MAX_HIERBAS - 1] of Single;
  cantidadHierbas: LongInt = 0;
  cofreX, cofreY: Single;
  cofreAbierto: Boolean = False;
  diarioAbierto: Boolean = False;
  aviso: String = '';       { cartel de arriba (misiones) }
  avisoTiempo: Single = 0;
  dt: Single;
  hablando: Boolean;
  cercano: LongInt;

procedure PrepararVecino(i: LongInt; const nombre: String; letra: Char; const nodo: String;
                         color: FwColor);
begin
  vecinosDelPueblo[i].nombre := nombre;
  vecinosDelPueblo[i].letra := letra;
  vecinosDelPueblo[i].nodo := nodo;
  vecinosDelPueblo[i].color := color;
end;

{ Las letras del mapa marcan donde va cada cosa; despues queda pasto }
procedure CargarMapa;
var fila, col, i: LongInt;
    letra: Char;
    x, y: Single;
begin
  mapa := fw_grid_load('assets/pueblo.txt');
  fw_grid_set_cell_size(mapa, CASILLA, CASILLA);
  fw_grid_set_color(mapa, '.', fw_rgb(78, 120, 60));
  fw_grid_set_color(mapa, ',', fw_rgb(150, 125, 85));
  fw_grid_set_color(mapa, '#', fw_rgb(120, 70, 50));
  fw_grid_set_color(mapa, 'T', fw_rgb(35, 70, 35));
  fw_grid_set_color(mapa, '~', fw_rgb(50, 90, 160));
  fw_grid_set_color(mapa, '=', fw_rgb(120, 90, 60));
  for fila := 0 to fw_grid_rows(mapa) - 1 do
    for col := 0 to fw_grid_cols(mapa) - 1 do
    begin
      letra := Chr(fw_grid_get(mapa, col, fila));
      x := fw_grid_cell_x(mapa, col, fila);
      y := fw_grid_cell_y(mapa, col, fila);
      for i := 0 to VECINOS - 1 do
        if vecinosDelPueblo[i].letra = letra then
        begin
          vecinosDelPueblo[i].x := x;
          vecinosDelPueblo[i].y := y;
          fw_grid_set(mapa, col, fila, Ord(','));
        end;
      if letra = '@' then
      begin
        jugadorX := x;
        jugadorY := y;
        fw_grid_set(mapa, col, fila, Ord('.'));
      end;
      if (letra = '*') and (cantidadHierbas < MAX_HIERBAS) then
      begin
        hierbasX[cantidadHierbas] := x;
        hierbasY[cantidadHierbas] := y;
        Inc(cantidadHierbas);
        fw_grid_set(mapa, col, fila, Ord('.'));
      end;
      if letra = 'C' then
      begin
        cofreX := x;
        cofreY := y;
        fw_grid_set(mapa, col, fila, Ord('.'));
      end;
    end;
end;

{ Las charlas y las misiones comparten las variables }
procedure CargarHistoria;
var libro: FwData;
begin
  estado := fw_data_create();
  fw_data_set_number(estado, 'oro', 0);
  libro := fw_data_load('assets/dialogos.json');
  charla := fw_dialog_create();
  fw_dialog_set_variables(charla, estado);
  fw_dialog_load(charla, libro, 'nodos');
  fw_data_free(libro);
  if fw_dialog_check_all(charla) > 0 then
    WriteLn('Ojo con dialogos.json: ', fw_last_error());

  misiones := fw_quests_create(estado);
  fw_quest_define(misiones, 'hierbas', 'Hierbas para la curandera',
                  'Junta hierbas en el prado del sur.', 3);
  fw_quest_define(misiones, 'gema', 'La gema del pueblo',
                  'Busca el cofre del otro lado del rio.', 1);
end;

{ Las cuatro esquinas del cuerpo tienen que caer en piso, y sin pisar a nadie }
function PuedePararse(x, y: Single): Boolean;
var esquina, col, fila, i: LongInt;
    esquinaX, esquinaY: Single;
begin
  for esquina := 0 to 3 do
  begin
    esquinaX := x - MEDIO_CUERPO + (esquina mod 2) * 2 * MEDIO_CUERPO;
    esquinaY := y - MEDIO_CUERPO + (esquina div 2) * 2 * MEDIO_CUERPO;
    col := fw_grid_col_at(mapa, esquinaX, esquinaY);
    fila := fw_grid_row_at(mapa, esquinaX, esquinaY);
    if not fw_grid_is(mapa, col, fila, PISABLE) then
      Exit(False);
  end;
  for i := 0 to VECINOS - 1 do
    if fw_distance(x, y, vecinosDelPueblo[i].x, vecinosDelPueblo[i].y) < CASILLA - 2 then
      Exit(False);
  Result := True;
end;

procedure MoverJugador(dt: Single);
var pasoX, pasoY: Single;
begin
  pasoX := fw_axis_x() * VELOCIDAD * dt;
  pasoY := fw_axis_y() * VELOCIDAD * dt;
  if PuedePararse(jugadorX + pasoX, jugadorY) then
    jugadorX := jugadorX + pasoX;
  if PuedePararse(jugadorX, jugadorY + pasoY) then
    jugadorY := jugadorY + pasoY;
end;

{ El vecino mas cercano a distancia de charla, o -1 }
function VecinoCercano: LongInt;
var i: LongInt;
    mejor, distancia: Single;
begin
  Result := -1;
  mejor := ALCANCE_CHARLA;
  for i := 0 to VECINOS - 1 do
  begin
    distancia := fw_distance(jugadorX, jugadorY, vecinosDelPueblo[i].x, vecinosDelPueblo[i].y);
    if distancia < mejor then
    begin
      mejor := distancia;
      Result := i;
    end;
  end;
end;

{ Hierbas y cofre: solo sirven con la mision empezada }
procedure RecogerCosas;
var i: LongInt;
    sobreElCofre: Boolean;
begin
  if fw_quest_state(misiones, 'hierbas') = FW_QUEST_ACTIVE then
    for i := cantidadHierbas - 1 downto 0 do
    begin
      if fw_distance(jugadorX, jugadorY, hierbasX[i], hierbasY[i]) > 10 then
        Continue;
      fw_quest_advance(misiones, 'hierbas', 1);
      fw_popup_add(hierbasX[i], hierbasY[i] - 8, '+1 hierba', FW_GREEN);
      Dec(cantidadHierbas);
      hierbasX[i] := hierbasX[cantidadHierbas];         { la ultima ocupa su lugar }
      hierbasY[i] := hierbasY[cantidadHierbas];
    end;
  sobreElCofre := fw_distance(jugadorX, jugadorY, cofreX, cofreY) < 12;
  if sobreElCofre and not cofreAbierto and (fw_quest_state(misiones, 'gema') = FW_QUEST_ACTIVE) then
  begin
    cofreAbierto := True;
    fw_quest_advance(misiones, 'gema', 1);
    fw_popup_add(cofreX, cofreY - 8, 'La gema!', FW_YELLOW);
  end;
end;

procedure MostrarAviso(const texto: String);
begin
  aviso := texto;
  avisoTiempo := DURACION_AVISO;
end;

{ Lo que la charla no sabe hacer sola lo pide con 'emit' }
procedure AtenderEventos;
var evento: String;
begin
  evento := fw_dialog_next_event(charla);
  while evento <> '' do
  begin
    if evento = 'abrir_puente' then
      vecinosDelPueblo[2].y := vecinosDelPueblo[2].y - CASILLA;   { el guardia se corre }
    if evento = 'fiesta' then
      MostrarAviso('Fiesta en el pueblo!');
    evento := fw_dialog_next_event(charla);
  end;
end;

{ Las misiones avisan cuando cambian (por el juego o por una charla) }
procedure AvisarMisiones;
var cambio, titulo, texto: String;
    estadoMision: LongInt;
begin
  cambio := fw_quests_next_change(misiones);
  while cambio <> '' do
  begin
    estadoMision := fw_quest_state(misiones, cambio);
    titulo := fw_quest_title(misiones, cambio);
    texto := '';
    if estadoMision = FW_QUEST_ACTIVE then
      texto := 'Mision nueva: ' + titulo;
    if estadoMision = FW_QUEST_READY then
      texto := 'Listo! Volve a entregarla';
    if estadoMision = FW_QUEST_DONE then
      texto := 'Mision cumplida: ' + titulo;
    if texto <> '' then
      MostrarAviso(texto);
    cambio := fw_quests_next_change(misiones);
  end;
end;

procedure DibujarMundo;
var i: LongInt;
    colorCofre: FwColor;
    ancho: Single;
begin
  fw_clear(FW_BLACK);
  fw_grid_draw(mapa);
  for i := 0 to cantidadHierbas - 1 do
  begin
    fw_fill_circle(hierbasX[i], hierbasY[i], 4, fw_rgb(60, 190, 70));
    fw_fill_circle(hierbasX[i], hierbasY[i] - 2, 2, FW_WHITE);
  end;
  colorCofre := fw_rgb(150, 100, 40);
  if cofreAbierto then
    colorCofre := fw_rgb(70, 50, 30);
  fw_fill_rect(cofreX - 6, cofreY - 4, 12, 9, colorCofre);
  for i := 0 to VECINOS - 1 do
    with vecinosDelPueblo[i] do
    begin
      fw_fill_rect(x - 6, y - 7, 12, 14, color);
      ancho := fw_text_width(FW_NONE, nombre);
      fw_draw_debug_text(nombre, x - ancho / 2, y - 18, FW_WHITE);
    end;
  fw_fill_rect(jugadorX - MEDIO_CUERPO, jugadorY - MEDIO_CUERPO, 10, 10, fw_rgb(60, 140, 255));
  fw_popup_draw();
end;

{ Las misiones con su estado y, si tienen contador, cuanto falta }
procedure DibujarDiario;
const
  NOMBRE_ESTADO: array[0..4] of String = ('', 'en curso', 'para entregar', 'cumplida', 'fallida');
var x, y: Single;
    i, estadoMision, anotadas: LongInt;
    mision, titulo, texto: String;
begin
  x := 90;
  y := 40;
  fw_fill_rect(x, y, 300, 130, fw_rgba(20, 18, 30, 235));
  fw_draw_rect(x, y, 300, 130, fw_rgb(240, 200, 110));
  fw_draw_debug_text('DIARIO', x + 8, y + 8, fw_rgb(240, 200, 110));
  y := y + 24;
  anotadas := 0;
  for i := 0 to fw_quest_count(misiones) - 1 do
  begin
    mision := fw_quest_id(misiones, i);
    estadoMision := fw_quest_state(misiones, mision);
    if estadoMision = FW_QUEST_NONE then
      Continue;
    titulo := fw_quest_title(misiones, mision);
    fw_draw_debug_text(titulo + ' (' + NOMBRE_ESTADO[estadoMision] + ')', x + 8, y, FW_WHITE);
    y := y + 11;
    texto := fw_quest_description(misiones, mision);
    if fw_quest_goal(misiones, mision) > 1 then
      texto := texto + ' ' + IntToStr(fw_quest_progress(misiones, mision)) + '/' +
               IntToStr(fw_quest_goal(misiones, mision));
    fw_draw_debug_text(texto, x + 16, y, fw_rgb(190, 185, 170));
    y := y + 16;
    Inc(anotadas);
  end;
  if anotadas = 0 then
    fw_draw_debug_text('Nada todavia. Habla con la gente.', x + 8, y, fw_rgb(190, 185, 170));
end;

procedure DibujarInterfaz;
var oro, ancho, x: Single;
    espada: String;
    cerca: LongInt;
begin
  oro := fw_data_get_number(estado, 'oro', 0);
  espada := 'no';
  if fw_data_get_bool(estado, 'espada', False) then
    espada := 'si';
  fw_fill_rect(0, 256, ANCHO_PANTALLA, 14, FW_BLACK);
  fw_draw_debug_text('Oro ' + FormatFloat('0', oro) + '   Espada: ' + espada, 6, 259,
                     fw_rgb(240, 210, 120));
  fw_draw_debug_text('E: hablar   J: diario', 300, 259, fw_rgb(160, 160, 160));
  cerca := VecinoCercano;
  if (cerca >= 0) and not fw_dialog_is_active(charla) then
    with vecinosDelPueblo[cerca] do
      fw_draw_debug_text('E', x - 4, y - 30, FW_YELLOW);
  if avisoTiempo > 0 then
  begin
    ancho := fw_text_width(FW_NONE, aviso);
    x := (ANCHO_PANTALLA - ancho) / 2;
    fw_fill_rect(x - 8, 6, ancho + 16, 18, fw_rgba(20, 18, 30, 220));
    fw_draw_debug_text(aviso, x, 11, fw_rgb(255, 230, 140));
  end;
  if diarioAbierto then
    DibujarDiario;
  fw_dialog_draw(charla, FW_NONE, 8, 160, ANCHO_PANTALLA - 16, 92);
end;

begin
  if not fw_init('36 - Pueblo y dialogos', ANCHO_PANTALLA * 2, ALTO_PANTALLA * 2, 0) then
    Halt(1);
  fw_set_logical_size(ANCHO_PANTALLA, ALTO_PANTALLA, FW_SCALE_LETTERBOX);
  PrepararVecino(0, 'Curandera', 'c', 'curandera', fw_rgb(170, 90, 200));
  PrepararVecino(1, 'Herrero',   'h', 'herrero',   fw_rgb(90, 90, 100));
  PrepararVecino(2, 'Guardia',   'g', 'guardia',   fw_rgb(200, 60, 60));
  PrepararVecino(3, 'Alcalde',   'a', 'alcalde',   fw_rgb(230, 190, 60));
  CargarMapa;
  CargarHistoria;

  while fw_frame() do
  begin
    dt := fw_delta();

    { entrada: mientras hay charla, la caja se queda con las teclas }
    hablando := fw_dialog_update(charla);
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
    if not hablando then
    begin
      cercano := VecinoCercano;
      if fw_was_key_pressed(FW_KEY_J) then diarioAbierto := not diarioAbierto;
      if fw_was_key_pressed(FW_KEY_E) and (cercano >= 0) then
      begin
        diarioAbierto := False;
        fw_dialog_start(charla, vecinosDelPueblo[cercano].nodo);
      end;
    end;

    { logica }
    if not hablando then
      MoverJugador(dt);
    RecogerCosas;
    AtenderEventos;
    AvisarMisiones;
    avisoTiempo := avisoTiempo - dt;

    { dibujo }
    DibujarMundo;

    { interfaz }
    DibujarInterfaz;
  end;

  fw_shutdown();
end.
