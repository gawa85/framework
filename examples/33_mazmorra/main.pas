{ Ejemplo 33 - Mazmorra isometrica (accion y rol)

  Un aventurero baja por una mazmorra hecha al azar: salas, pasillos,
  monstruos que lo persiguen cuando lo ven y botin que queda en el piso.

    Click en el piso       caminar hasta ahi (esquivando paredes)
    Click en un monstruo   ir hasta el y pegarle
    Click derecho o Q      tomar una pocion
    Escalera (amarilla)    bajar al nivel siguiente
    Esc                    salir

  Todo se dibuja con cajas de color, sin imagenes. El mapa es una grilla
  isometrica: caminos, niebla y mouse funcionan igual que en una cuadrada.
  Los monstruos solo persiguen si tienen linea de vista.

  Novedades: FW_GRID_ISO, fw_iso_draw_box, fw_grid_dungeon, fw_room_count,
  fw_room_col, fw_room_row, fw_room_cols, fw_room_rows, fw_room_center_col,
  fw_room_center_row, fw_grid_can_see, fw_random_pick. }
program Mazmorra;

uses SysUtils, fw;

const
  ANCHO_PANTALLA  = 480;        { pantalla logica }
  ALTO_PANTALLA   = 270;
  ZOOM            = 1.5;
  ANCHO_CASILLA   = 32;         { pixeles del rombo }
  ALTO_CASILLA    = 16;
  COLUMNAS        = 48;
  FILAS           = 36;
  SALAS           = 12;         { las que se intentan poner en cada nivel }
  SALA_MINIMA     = 4;          { casillas de lado }
  SALA_MAXIMA     = 8;
  PISABLE         = '.>';       { piso y escalera }
  PARED           = '#';
  RADIO_LUZ       = 6;          { casillas que alumbra el aventurero }
  ALTO_PARED      = 18;         { pixeles }
  ALTO_PARED_BAJA = 4;          { las de adelante, cerca del aventurero }
  CERCA           = 3;          { casillas }
  MAX_MONSTRUOS   = 40;
  MAX_PISO        = 64;         { objetos tirados }
  MAX_CAMINO      = 256;        { pasos }
  VIDA_MAXIMA     = 100;
  CURA            = 40;         { vida que da una pocion }
  VELOCIDAD_HEROE = 4.0;        { casillas por segundo }
  PAUSA_GOLPE     = 0.5;        { segundos entre golpes del aventurero }
  DANO_MINIMO     = 5;
  DANO_MAXIMO     = 12;
  VISION          = 8;          { casillas: mas lejos los monstruos no ven }
  BOTIN           = '45,30,25'; { pesos de oro, pocion y nada }

  RATA     = 0;
  GUARDIAN = 1;
  TIPOS_DE_MONSTRUO = 2;

  CLASE_ORO    = 0;
  CLASE_POCION = 1;

type
  TTipoDeMonstruo = record
    nombre: String;
    vida: LongInt;
    danoMinimo, danoMaximo: LongInt;
    velocidad: Single;          { casillas por segundo }
    pausaGolpe: Single;         { segundos entre golpes }
    lado: Single;               { la caja: lado en casillas }
    alto: Single;               { y alto en pixeles }
    color: FwColor;
  end;

  { Algo que camina de casilla en casilla sin saltar }
  TCaminante = record
    col, fila: Single;          { donde esta (entre dos casillas mientras camina) }
    destinoCol, destinoFila: LongInt;   { la casilla a la que va, o en la que esta }
  end;

  TMonstruo = record
    cuerpo: TCaminante;
    tipo: LongInt;
    vida: LongInt;
    espera: Single;             { segundos hasta que pueda pegar otra vez }
    vivo: Boolean;
  end;

  TObjetoEnElPiso = record
    col, fila: LongInt;
    clase: LongInt;             { CLASE_ORO o CLASE_POCION }
    cantidad: LongInt;          { monedas }
  end;

const
  TIPOS: array[0..TIPOS_DE_MONSTRUO - 1] of TTipoDeMonstruo = (
    (nombre: 'Rata de cripta';    vida: 14; danoMinimo: 2; danoMaximo: 5; velocidad: 3.0;
     pausaGolpe: 0.8; lado: 0.35; alto: 10; color: $8C6E5AFF),
    (nombre: 'Guardian de hueso'; vida: 40; danoMinimo: 4; danoMaximo: 9; velocidad: 1.6;
     pausaGolpe: 1.3; lado: 0.5;  alto: 24; color: $D8D2BEFF));

var
  mapa: FwGrid = 0;
  niebla: FwFog = 0;
  heroe: TCaminante;
  vida: LongInt = VIDA_MAXIMA;
  oro: LongInt = 0;
  pociones: LongInt = 1;
  nivel: LongInt = 1;
  esperaHeroe: Single = 0;      { segundos hasta el proximo golpe }
  objetivo: LongInt = -1;       { el monstruo al que va a pegar; -1 ninguno }
  camino: array[0..MAX_CAMINO - 1, 0..1] of LongInt;   { columna y fila de cada paso }
  largoCamino: LongInt = 0;
  pasoActual: LongInt = 0;
  monstruos: array[0..MAX_MONSTRUOS - 1] of TMonstruo;
  cantidadMonstruos: LongInt = 0;
  piso: array[0..MAX_PISO - 1] of TObjetoEnElPiso;
  enPiso: LongInt = 0;
  aviso: String = '';           { lo ultimo que paso, arriba de todo }
  dt: Single;
  i: LongInt;

procedure Colocar(var caminante: TCaminante; col, fila: LongInt);
begin
  caminante.col := col;
  caminante.fila := fila;
  caminante.destinoCol := col;
  caminante.destinoFila := fila;
end;

{ Camina hacia su casilla de destino; verdadero cuando ya llego }
function Avanzar(var caminante: TCaminante; velocidad, dt: Single): Boolean;
var destinoCol, destinoFila, paso, col, fila: Single;
begin
  destinoCol := caminante.destinoCol;
  destinoFila := caminante.destinoFila;
  paso := velocidad * dt;
  col := fw_move_towards_x(caminante.col, caminante.fila, destinoCol, destinoFila, paso);
  fila := fw_move_towards_y(caminante.col, caminante.fila, destinoCol, destinoFila, paso);
  caminante.col := col;
  caminante.fila := fila;
  Result := (col = destinoCol) and (fila = destinoFila);
end;

{ El monstruo vivo que esta en (o va hacia) esa casilla; -1 si no hay }
function MonstruoEn(col, fila: LongInt): LongInt;
var k: LongInt;
begin
  for k := 0 to cantidadMonstruos - 1 do
    with monstruos[k] do
      if vivo and (cuerpo.destinoCol = col) and (cuerpo.destinoFila = fila) then
        Exit(k);
  Result := -1;
end;

function Ocupada(col, fila: LongInt): Boolean;
begin
  if (heroe.destinoCol = col) and (heroe.destinoFila = fila) then
    Exit(True);
  Result := MonstruoEn(col, fila) >= 0;
end;

{ El monstruo bajo el mouse, si se ve; -1 si no hay }
function MonstruoBajoElMouse: LongInt;
var col, fila: LongInt;
begin
  col := fw_grid_mouse_col(mapa);
  fila := fw_grid_mouse_row(mapa);
  if not fw_fog_is_visible(niebla, col, fila) then
    Exit(-1);
  Result := MonstruoEn(col, fila);
end;

{ Los numeros salen arriba de la cabeza }
procedure MostrarNumero(col, fila: Single; const texto: String; color: FwColor);
var x, y: Single;
begin
  x := fw_iso_to_world_x(col + 0.5, fila + 0.5, 0);
  y := fw_iso_to_world_y(col + 0.5, fila + 0.5, 30);
  fw_popup_add(x, y, texto, color);
end;

{ De 1 a 3 monstruos por sala, menos en la primera (la entrada) }
procedure PonerMonstruos;
var sala, cuantos, k, col, fila: LongInt;
    pesos: String;
begin
  cantidadMonstruos := 0;
  if nivel = 1 then pesos := '80,20' else pesos := '50,50';   { ratas y guardianes }
  for sala := 1 to fw_room_count() - 1 do
  begin
    cuantos := fw_random_int(1, 3);
    for k := 1 to cuantos do
    begin
      if cantidadMonstruos = MAX_MONSTRUOS then
        Exit;
      col := fw_room_col(sala) + fw_random_int(0, fw_room_cols(sala) - 1);
      fila := fw_room_row(sala) + fw_random_int(0, fw_room_rows(sala) - 1);
      if Ocupada(col, fila) or not fw_grid_is(mapa, col, fila, '.') then
        Continue;
      with monstruos[cantidadMonstruos] do
      begin
        Colocar(cuerpo, col, fila);
        tipo := fw_random_pick(pesos);
        vida := TIPOS[tipo].vida;
        espera := 0;
        vivo := True;
      end;
      Inc(cantidadMonstruos);
    end;
  end;
end;

procedure VolverALaEntrada;
begin
  Colocar(heroe, fw_room_center_col(0), fw_room_center_row(0));
  largoCamino := 0;
  objetivo := -1;
end;

procedure NivelNuevo;
var ultima: LongInt;
begin
  if mapa <> 0 then
  begin
    fw_fog_free(niebla);
    fw_grid_free(mapa);
  end;
  mapa := fw_grid_create(COLUMNAS, FILAS, Ord('#'));
  fw_grid_set_shape(mapa, FW_GRID_ISO);
  fw_grid_set_cell_size(mapa, ANCHO_CASILLA, ALTO_CASILLA);
  fw_grid_dungeon(mapa, fw_random_int(1, 100000), SALAS, SALA_MINIMA, SALA_MAXIMA,
                  PARED, '.');
  fw_grid_set_color(mapa, '.', fw_rgb(70, 64, 58));
  fw_grid_set_color(mapa, '>', fw_rgb(200, 170, 60));
  fw_grid_set_color(mapa, '#', fw_rgb(40, 36, 34));

  { la escalera, en la ultima sala: la mas lejos de la entrada }
  ultima := fw_room_count() - 1;
  fw_grid_set(mapa, fw_room_center_col(ultima), fw_room_center_row(ultima), Ord('>'));

  niebla := fw_fog_create(mapa);
  fw_fog_set_blockers(niebla, PARED);
  fw_fog_set_colors(niebla, FW_BLACK, fw_rgba(0, 0, 0, 150));
  VolverALaEntrada;
  enPiso := 0;
  PonerMonstruos;
  aviso := 'Nivel ' + IntToStr(nivel);
end;

procedure IrA(col, fila: LongInt);
var pasos, k: LongInt;
begin
  pasos := fw_grid_find_path(mapa, heroe.destinoCol, heroe.destinoFila, col, fila,
                             PISABLE, FW_TRUE);
  if pasos > MAX_CAMINO then
    pasos := MAX_CAMINO;
  for k := 0 to pasos - 1 do
  begin
    camino[k, 0] := fw_path_col(k);
    camino[k, 1] := fw_path_row(k);
  end;
  largoCamino := pasos;
  pasoActual := 0;
end;

procedure ClickIzquierdo;
var monstruo, col, fila: LongInt;
begin
  monstruo := MonstruoBajoElMouse;
  if monstruo >= 0 then
  begin
    objetivo := monstruo;
    largoCamino := 0;
    Exit;
  end;
  col := fw_grid_mouse_col(mapa);
  fila := fw_grid_mouse_row(mapa);
  if fw_fog_state(niebla, col, fila) = FW_FOG_HIDDEN then
    Exit;                       { no se camina a lo que nunca se vio }
  objetivo := -1;
  IrA(col, fila);
end;

procedure TomarPocion;
begin
  if (pociones = 0) or (vida = VIDA_MAXIMA) then
    Exit;
  Dec(pociones);
  vida := vida + CURA;
  if vida > VIDA_MAXIMA then
    vida := VIDA_MAXIMA;
  MostrarNumero(heroe.col, heroe.fila, '+40', fw_rgb(90, 230, 110));
end;

{ Al morir, un monstruo puede dejar oro o una pocion }
procedure SoltarBotin(col, fila: LongInt);
var que: LongInt;
begin
  que := fw_random_pick(BOTIN);
  if (que = 2) or (enPiso = MAX_PISO) then
    Exit;
  piso[enPiso].col := col;
  piso[enPiso].fila := fila;
  if que = 0 then piso[enPiso].clase := CLASE_ORO else piso[enPiso].clase := CLASE_POCION;
  piso[enPiso].cantidad := fw_random_int(5, 15) * nivel;
  Inc(enPiso);
end;

procedure GolpearMonstruo(indice: LongInt);
var dano: LongInt;
begin
  dano := fw_random_int(DANO_MINIMO, DANO_MAXIMO);
  with monstruos[indice] do
  begin
    MostrarNumero(cuerpo.col, cuerpo.fila, IntToStr(dano), FW_WHITE);
    vida := vida - dano;
    if vida > 0 then
      Exit;
    vivo := False;
    objetivo := -1;
    SoltarBotin(cuerpo.destinoCol, cuerpo.destinoFila);
    aviso := 'Cayo: ' + TIPOS[tipo].nombre;
  end;
end;

{ Lo que hay en la casilla del aventurero pasa a ser suyo }
procedure LevantarObjetos;
var k: LongInt;
begin
  for k := enPiso - 1 downto 0 do
  begin
    if (piso[k].col <> heroe.destinoCol) or (piso[k].fila <> heroe.destinoFila) then
      Continue;
    if piso[k].clase = CLASE_ORO then
    begin
      oro := oro + piso[k].cantidad;
      MostrarNumero(heroe.col, heroe.fila, '+' + IntToStr(piso[k].cantidad) + ' oro', FW_YELLOW);
    end
    else
    begin
      Inc(pociones);
      MostrarNumero(heroe.col, heroe.fila, 'pocion', fw_rgb(240, 90, 90));
    end;
    Dec(enPiso);
    piso[k] := piso[enPiso];    { el ultimo ocupa su lugar }
  end;
end;

{ Cada vez que el aventurero llega a una casilla decide que hace }
procedure DecidirHeroe;
var distancia, col, fila: LongInt;
begin
  LevantarObjetos;
  if fw_grid_is(mapa, heroe.destinoCol, heroe.destinoFila, '>') then
  begin
    Inc(nivel);
    NivelNuevo;
    Exit;
  end;
  if objetivo >= 0 then
  begin
    with monstruos[objetivo].cuerpo do
    begin
      distancia := fw_grid_distance(mapa, heroe.destinoCol, heroe.destinoFila,
                                    destinoCol, destinoFila);
      if distancia <= 1 then
      begin
        if esperaHeroe <= 0 then
        begin
          GolpearMonstruo(objetivo);
          esperaHeroe := PAUSA_GOLPE;
        end;
        Exit;
      end;
      IrA(destinoCol, destinoFila);    { se movio }
    end;
  end;
  if pasoActual >= largoCamino then
    Exit;
  col := camino[pasoActual, 0];
  fila := camino[pasoActual, 1];
  if Ocupada(col, fila) then
  begin
    largoCamino := 0;           { alguien se puso en el medio }
    Exit;
  end;
  heroe.destinoCol := col;
  heroe.destinoFila := fila;
  Inc(pasoActual);
end;

procedure ActualizarHeroe(dt: Single);
begin
  esperaHeroe := esperaHeroe - dt;
  if Avanzar(heroe, VELOCIDAD_HEROE, dt) then
    DecidirHeroe;
end;

procedure PegarAlHeroe(const monstruo: TMonstruo);
var dano: LongInt;
begin
  dano := fw_random_int(TIPOS[monstruo.tipo].danoMinimo, TIPOS[monstruo.tipo].danoMaximo);
  MostrarNumero(heroe.col, heroe.fila, '-' + IntToStr(dano), FW_RED);
  vida := vida - dano;
  if vida > 0 then
    Exit;
  vida := VIDA_MAXIMA;
  oro := oro div 2;
  VolverALaEntrada;
  aviso := 'Caiste: perdiste la mitad del oro';
end;

{ Pega si esta al lado; si ve al aventurero, da un paso hacia el }
procedure ActualizarMonstruo(var monstruo: TMonstruo; dt: Single);
var col, fila, distancia, pasos, siguienteCol, siguienteFila: LongInt;
begin
  monstruo.espera := monstruo.espera - dt;
  if not Avanzar(monstruo.cuerpo, TIPOS[monstruo.tipo].velocidad, dt) then
    Exit;
  col := monstruo.cuerpo.destinoCol;
  fila := monstruo.cuerpo.destinoFila;
  distancia := fw_grid_distance(mapa, col, fila, heroe.destinoCol, heroe.destinoFila);
  if distancia <= 1 then
  begin
    if monstruo.espera <= 0 then
    begin
      PegarAlHeroe(monstruo);
      monstruo.espera := TIPOS[monstruo.tipo].pausaGolpe;
    end;
    Exit;
  end;
  if distancia > VISION then
    Exit;
  if not fw_grid_can_see(mapa, col, fila, heroe.destinoCol, heroe.destinoFila, PARED) then
    Exit;
  pasos := fw_grid_find_path(mapa, col, fila, heroe.destinoCol, heroe.destinoFila,
                             PISABLE, FW_TRUE);
  if pasos = 0 then
    Exit;
  siguienteCol := fw_path_col(0);
  siguienteFila := fw_path_row(0);
  if Ocupada(siguienteCol, siguienteFila) then
    Exit;
  monstruo.cuerpo.destinoCol := siguienteCol;
  monstruo.cuerpo.destinoFila := siguienteFila;
end;

procedure SeguirConLaCamara;
var x, y: Single;
begin
  x := fw_iso_to_world_x(heroe.col + 0.5, heroe.fila + 0.5, 0);
  y := fw_iso_to_world_y(heroe.col + 0.5, heroe.fila + 0.5, 0);
  fw_camera_set(x, y, ZOOM, 0);
end;

{ Las paredes que ya se vieron: mas oscuras si ahora no se ven. Las que
  estan delante del aventurero y cerca van bajas: si no, lo taparian. }
procedure DibujarParedes;
var col, fila, estado, profundidadHeroe, distancia: LongInt;
    color: FwColor;
    alto: Single;
    delante: Boolean;
begin
  profundidadHeroe := heroe.destinoCol + heroe.destinoFila;
  for fila := 0 to FILAS - 1 do
    for col := 0 to COLUMNAS - 1 do
    begin
      if not fw_grid_is(mapa, col, fila, PARED) then
        Continue;
      estado := fw_fog_state(niebla, col, fila);
      if estado = FW_FOG_HIDDEN then
        Continue;
      color := fw_rgb(120, 104, 92);
      if estado = FW_FOG_SEEN then
        color := fw_rgb(50, 44, 40);
      alto := ALTO_PARED;
      delante := col + fila > profundidadHeroe;
      distancia := fw_grid_distance(mapa, col, fila, heroe.destinoCol, heroe.destinoFila);
      if delante and (distancia <= CERCA) then
        alto := ALTO_PARED_BAJA;
      fw_iso_draw_box(col, fila, 0, 1, alto, color);
    end;
end;

procedure DibujarObjetos;
var k: LongInt;
begin
  for k := 0 to enPiso - 1 do
  begin
    if fw_fog_state(niebla, piso[k].col, piso[k].fila) = FW_FOG_HIDDEN then
      Continue;
    if piso[k].clase = CLASE_ORO then
      fw_iso_draw_box(piso[k].col, piso[k].fila, 0, 0.25, 4, fw_rgb(240, 200, 60))
    else
      fw_iso_draw_box(piso[k].col, piso[k].fila, 0, 0.2, 8, fw_rgb(220, 50, 60));
  end;
end;

{ Solo los que se ven: la niebla los tapa }
procedure DibujarMonstruos;
var k, bajoElMouse: LongInt;
    color: FwColor;
begin
  bajoElMouse := MonstruoBajoElMouse;
  for k := 0 to cantidadMonstruos - 1 do
    with monstruos[k] do
    begin
      if not vivo then
        Continue;
      if not fw_fog_is_visible(niebla, cuerpo.destinoCol, cuerpo.destinoFila) then
        Continue;
      color := TIPOS[tipo].color;
      if (k = bajoElMouse) or (k = objetivo) then
        color := fw_color_lerp(color, fw_rgb(255, 80, 80), 0.5);    { rojizo: se le pega }
      fw_iso_draw_box(cuerpo.col, cuerpo.fila, 0, TIPOS[tipo].lado, TIPOS[tipo].alto, color);
    end;
end;

{ Arriba de los monstruos heridos que se ven }
procedure DibujarBarrasDeVida;
var k: LongInt;
    x, y, lleno: Single;
begin
  for k := 0 to cantidadMonstruos - 1 do
    with monstruos[k] do
    begin
      if not vivo or (vida = TIPOS[tipo].vida) then
        Continue;
      if not fw_fog_is_visible(niebla, cuerpo.destinoCol, cuerpo.destinoFila) then
        Continue;
      x := fw_iso_to_world_x(cuerpo.col + 0.5, cuerpo.fila + 0.5, 0);
      y := fw_iso_to_world_y(cuerpo.col + 0.5, cuerpo.fila + 0.5, TIPOS[tipo].alto + 6);
      lleno := 16 * vida / TIPOS[tipo].vida;
      fw_fill_rect(x - 8, y, 16, 2, fw_rgb(60, 20, 20));
      fw_fill_rect(x - 8, y, lleno, 2, FW_RED);
    end;
end;

{ Piso y niebla primero; las cajas se ordenan solas por profundidad }
procedure DibujarMazmorra;
var col, fila: LongInt;
begin
  fw_clear(FW_BLACK);
  fw_grid_draw(mapa);
  fw_fog_draw(niebla);

  col := fw_grid_mouse_col(mapa);
  fila := fw_grid_mouse_row(mapa);
  if fw_fog_state(niebla, col, fila) <> FW_FOG_HIDDEN then
    fw_iso_draw_diamond(col, fila, 0, fw_rgba(255, 255, 255, 120), FW_FALSE);

  DibujarParedes;
  DibujarObjetos;
  DibujarMonstruos;
  fw_iso_draw_box(heroe.col, heroe.fila, 0, 0.4, 22, fw_rgb(70, 120, 230));
  DibujarBarrasDeVida;          { dibujar otra cosa vacia la cola de cajas antes }
  fw_popup_draw();
end;

{ Un circulo rojo lleno hasta la altura de la vida: se recorta con fw_clip_set }
procedure DibujarOrbeDeVida;
const
  RADIO    = 26;
  CENTRO_X = 34;
  CENTRO_Y = ALTO_PANTALLA - 34;
var altoLleno: LongInt;
    texto: String;
    anchoTexto: Single;
begin
  altoLleno := 2 * RADIO * vida div VIDA_MAXIMA;
  fw_fill_circle(CENTRO_X, CENTRO_Y, RADIO, fw_rgb(50, 10, 14));
  fw_clip_set(CENTRO_X - RADIO, CENTRO_Y + RADIO - altoLleno, 2 * RADIO, altoLleno);
  fw_fill_circle(CENTRO_X, CENTRO_Y, RADIO, fw_rgb(200, 30, 40));
  fw_clip_reset();
  fw_draw_circle(CENTRO_X, CENTRO_Y, RADIO, fw_rgb(150, 130, 100));
  texto := IntToStr(vida);
  anchoTexto := fw_text_width(FW_NONE, texto);
  fw_draw_debug_text(texto, CENTRO_X - anchoTexto / 2, CENTRO_Y - 4, FW_WHITE);
end;

procedure DibujarInterfaz;
var monstruo: LongInt;
    texto, nombre: String;
    x: Single;
begin
  fw_camera_reset();
  DibujarOrbeDeVida;
  texto := 'Nivel ' + IntToStr(nivel) + '   Oro ' + IntToStr(oro) +
           '   Pociones ' + IntToStr(pociones) + ' (Q)';
  fw_draw_debug_text(texto, 72, ALTO_PANTALLA - 14, FW_WHITE);
  fw_draw_debug_text(aviso, 8, 8, fw_rgb(230, 210, 160));

  monstruo := MonstruoBajoElMouse;
  if monstruo >= 0 then
  begin
    nombre := TIPOS[monstruos[monstruo].tipo].nombre;
    x := (ANCHO_PANTALLA - fw_text_width(FW_NONE, nombre)) / 2;
    fw_draw_debug_text(nombre, x, 24, fw_rgb(255, 140, 140));
  end;
end;

begin
  if not fw_init('33 - Mazmorra isometrica', ANCHO_PANTALLA * 2, ALTO_PANTALLA * 2, 0) then
    Halt(1);
  fw_set_logical_size(ANCHO_PANTALLA, ALTO_PANTALLA, FW_SCALE_LETTERBOX);
  fw_iso_setup(ANCHO_CASILLA, ALTO_CASILLA);      { el mismo rombo que la grilla }
  fw_random_randomize();
  NivelNuevo;

  while fw_frame() do
  begin
    dt := fw_delta();

    { camara: antes de leer el mouse, que se pasa al mundo con ella }
    SeguirConLaCamara;

    { entrada }
    if fw_was_mouse_pressed(FW_MOUSE_LEFT) then ClickIzquierdo;
    if fw_was_mouse_pressed(FW_MOUSE_RIGHT) then TomarPocion;
    if fw_was_key_pressed(FW_KEY_Q) then TomarPocion;
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();

    { logica }
    ActualizarHeroe(dt);
    for i := 0 to cantidadMonstruos - 1 do
      if monstruos[i].vivo then
        ActualizarMonstruo(monstruos[i], dt);
    fw_fog_begin(niebla);
    fw_fog_reveal(niebla, heroe.destinoCol, heroe.destinoFila, RADIO_LUZ);

    { dibujo }
    DibujarMazmorra;

    { interfaz }
    DibujarInterfaz;
  end;

  fw_shutdown();
end.
