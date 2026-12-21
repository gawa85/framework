{ Ejemplo 26 - Numeros de dano e inventario con arrastrar y soltar (estilo Diablo)

  Tres esqueletos a la izquierda y, a la derecha, el equipo y la mochila.

    Click en un esqueleto   pegarle
    Click en un objeto      agarrarlo (y otro click para soltarlo)
    Click derecho           tomar la pocion que esta bajo el mouse

  - El dano sale flotando (fw_popup); los criticos salen grandes y
    amarillos. El arma equipada cambia el dano.
  - Al morir, el esqueleto tira un objeto al piso: click para agarrarlo y
    llevarlo a la mochila. Cada objeto ocupa su tamano en casillas (la
    espada 1x3).
  - Ranuras de equipo (arma, escudo, anillo, casco) que solo aceptan su tipo.
    Soltar sobre otro objeto los cambia. Soltar en el piso lo tira.
  - Los esqueletos tambien pegan; el escudo y el casco restan dano.

  Novedades: fw_popup_add/_ex/draw, fw_item_set_size/kind, fw_inv_create,
  fw_inv_set_layout/single/accept, fw_inv_add, fw_inv_update, fw_inv_draw,
  fw_inv_held/_x/_y, fw_inv_hold, fw_inv_release, fw_inv_hovered_item. }
program DanioEInventario;

uses SysUtils, Math, fw;

const
  ANCHO_PANTALLA              = 480;    { pantalla logica }
  ALTO_PANTALLA               = 270;
  PANEL_X                     = 260;    { de aca a la derecha: equipo y mochila }
  CASILLA_HOJA                = 16;     { pixeles de una casilla en assets/objetos.png }
  CASILLA_MOCHILA             = 20;     { pixeles de una casilla de la mochila }
  MAX_OBJETOS                 = 512;    { los numeros de objeto van de 1 a 511 }
  MAX_PISO                    = 64;     { objetos tirados en el piso }
  CANTIDAD_ESQUELETOS         = 3;
  VIDA_ESQUELETO              = 40;
  REVIVE_EN                   = 3;      { segundos que tarda en volver un esqueleto }
  ALCANCE                     = 22;     { pixeles: el click le pega si cae asi de cerca }
  VIDA_MAXIMA                 = 100;
  CURA                        = 25;     { vida que da una pocion }
  PROBABILIDAD_CRITICO        = 0.15;   { un critico hace dano doble }
  PROBABILIDAD_CRITICO_ANILLO = 0.35;   { y con el anillo puesto }
  HEROE_X                     = 125;    { donde salen los numeros de dano del heroe }
  HEROE_Y                     = 190;

  { Clases: a que ranura de equipo puede ir cada objeto (0..31) }
  CLASE_VARIOS = 0;
  CLASE_ARMA   = 1;
  CLASE_ESCUDO = 2;
  CLASE_ANILLO = 3;
  CLASE_CASCO  = 4;
  CLASE_POCION = 5;

  { Tipos: lo que es cada objeto }
  ESPADA = 0;
  HACHA  = 1;
  ESCUDO = 2;
  POCION = 3;
  ANILLO = 4;
  CASCO  = 5;
  TIPOS_DE_OBJETO = 6;

type
  TTipoDeObjeto = record
    nombre: String;             { el que se ve con el mouse encima }
    hojaX: LongInt;             { donde empieza su icono en objetos.png }
    columnas, filas: LongInt;   { lo que ocupa en la mochila }
    clase: LongInt;
  end;

  TEsqueleto = record
    x, y: Single;               { los pies, en pantalla }
    vida: Single;
    reviveEn: Single;           { segundos que faltan para que vuelva; 0 o menos: vivo }
  end;

  TObjetoEnElPiso = record
    objeto: LongInt;
    x, y: Single;
  end;

const
  TIPOS: array[0..TIPOS_DE_OBJETO - 1] of TTipoDeObjeto = (
    (nombre: 'Espada (6-10)';         hojaX:   0; columnas: 1; filas: 3; clase: CLASE_ARMA),
    (nombre: 'Hacha (9-16)';          hojaX:  16; columnas: 2; filas: 3; clase: CLASE_ARMA),
    (nombre: 'Escudo (-2 dano)';      hojaX:  48; columnas: 2; filas: 2; clase: CLASE_ESCUDO),
    (nombre: 'Pocion (+25 vida)';     hojaX:  80; columnas: 1; filas: 1; clase: CLASE_POCION),
    (nombre: 'Anillo (+20% critico)'; hojaX:  96; columnas: 1; filas: 1; clase: CLASE_ANILLO),
    (nombre: 'Casco (-1 dano)';       hojaX: 112; columnas: 2; filas: 2; clase: CLASE_CASCO));

  { Ranuras de equipo: cada una acepta una sola clase }
  RANURA_ARMA   = 0;
  RANURA_ESCUDO = 1;
  RANURA_ANILLO = 2;
  RANURA_CASCO  = 3;
  CANTIDAD_RANURAS = 4;
  TITULO_RANURA: array[0..CANTIDAD_RANURAS - 1] of String = ('Arma', 'Escudo', 'Anillo', 'Casco');
  CLASE_RANURA: array[0..CANTIDAD_RANURAS - 1] of LongInt = (
    CLASE_ARMA, CLASE_ESCUDO, CLASE_ANILLO, CLASE_CASCO);

var
  tipoDe: array[0..MAX_OBJETOS - 1] of LongInt;    { cada objeto es un numero; aca su tipo }
  siguienteObjeto: LongInt = 1;
  iconos: FwTexture;                               { hoja con los iconos de los objetos }
  hojaHeroe: FwTexture;
  hojaEsqueleto: FwTexture;
  mochila: FwInventory;
  ranuras: array[0..CANTIDAD_RANURAS - 1] of FwInventory;
  esqueletos: array[0..CANTIDAD_ESQUELETOS - 1] of TEsqueleto = (
    (x: 50;  y: 100; vida: VIDA_ESQUELETO; reviveEn: 0),
    (x: 125; y: 80;  vida: VIDA_ESQUELETO; reviveEn: 0),
    (x: 200; y: 100; vida: VIDA_ESQUELETO; reviveEn: 0));
  piso: array[0..MAX_PISO - 1] of TObjetoEnElPiso;
  enPiso: LongInt = 0;                             { cuantos hay en el piso }
  vida: Single = VIDA_MAXIMA;                      { la del heroe }
  proximoGolpe: Single = 2;                        { segundos hasta que pegue un esqueleto }
  dt: Single;
  bajoMouse, i: LongInt;

{ Al llegar a MAX_OBJETOS los numeros vuelven a empezar; el 0 es "ninguno" }
function NuevoObjeto(tipo: LongInt): LongInt;
var objeto: LongInt;
begin
  objeto := siguienteObjeto mod MAX_OBJETOS;
  if objeto = 0 then
  begin
    Inc(siguienteObjeto);
    objeto := siguienteObjeto mod MAX_OBJETOS;
  end;
  Inc(siguienteObjeto);
  tipoDe[objeto] := tipo;
  fw_item_set_size(objeto, TIPOS[tipo].columnas, TIPOS[tipo].filas);
  fw_item_set_kind(objeto, TIPOS[tipo].clase);
  Result := objeto;
end;

{ El icono entra en el rectangulo, centrado y sin deformarse }
procedure DibujarIcono(objeto: LongInt; x, y, ancho, alto: Single);
var
  tipo: TTipoDeObjeto;
  anchoHoja, altoHoja, escala, anchoFinal, altoFinal, izquierda, arriba: Single;
begin
  tipo := TIPOS[tipoDe[objeto]];
  anchoHoja := tipo.columnas * CASILLA_HOJA;
  altoHoja := tipo.filas * CASILLA_HOJA;
  escala := Min(ancho / anchoHoja, alto / altoHoja);
  anchoFinal := anchoHoja * escala;
  altoFinal := altoHoja * escala;
  izquierda := x + (ancho - anchoFinal) / 2;
  arriba := y + (alto - altoFinal) / 2;
  fw_draw_texture_ex(iconos, tipo.hojaX, 0, anchoHoja, altoHoja,
                     izquierda, arriba, anchoFinal, altoFinal, 0, 0, 0, FW_FLIP_NONE, FW_WHITE);
end;

{ El tipo de lo que esta puesto en una ranura (-1 si esta vacia) }
function Equipado(ranura: LongInt): LongInt;
var objeto: LongInt;
begin
  objeto := fw_inv_item(ranuras[ranura], 0);
  if objeto = 0 then
    Exit(-1);
  Result := tipoDe[objeto];
end;

function MouseEnPanel: Boolean;
begin
  Result := fw_mouse_x() >= PANEL_X;
end;

{ El mouse apunta al cuerpo del esqueleto (que esta un poco arriba de los pies) }
function ApuntaA(const esqueleto: TEsqueleto): Boolean;
begin
  Result := fw_distance(fw_mouse_x(), fw_mouse_y(), esqueleto.x, esqueleto.y - 24) <= ALCANCE;
end;

{ Quien llama se fija antes que haya lugar }
procedure TirarAlPiso(objeto: LongInt; x, y: Single);
begin
  piso[enPiso].objeto := objeto;
  piso[enPiso].x := x;
  piso[enPiso].y := y;
  Inc(enPiso);
end;

procedure PrepararInventario;
var i: LongInt;
begin
  mochila := fw_inv_create(10, 6);
  fw_inv_set_layout(mochila, 270, 140, CASILLA_MOCHILA);
  for i := 0 to CANTIDAD_RANURAS - 1 do
  begin
    ranuras[i] := fw_inv_create(1, 1);
    fw_inv_set_layout(ranuras[i], 272 + i * 52, 40, 40);
    fw_inv_set_single(ranuras[i], True);               { un objeto, de cualquier tamano }
    fw_inv_set_accept(ranuras[i], 1 shl CLASE_RANURA[i]);
  end;
  fw_inv_add(ranuras[RANURA_ARMA], NuevoObjeto(ESPADA));
  fw_inv_add(mochila, NuevoObjeto(POCION));
  fw_inv_add(mochila, NuevoObjeto(POCION));
  fw_inv_add(mochila, NuevoObjeto(ESCUDO));
end;

procedure UsarPocion(objeto: LongInt);
begin
  if (objeto = 0) or (tipoDe[objeto] <> POCION) then
    Exit;
  fw_inv_remove(mochila, objeto);
  vida := Min(VIDA_MAXIMA, vida + CURA);
  fw_popup_add(HEROE_X, HEROE_Y, '+25', fw_rgb(90, 230, 110));
end;

{ Levanta el objeto del piso que esta bajo el mouse (el de mas arriba) }
function LevantarDelPiso: Boolean;
var i: LongInt;
begin
  for i := enPiso - 1 downto 0 do
    if fw_distance(fw_mouse_x(), fw_mouse_y(), piso[i].x, piso[i].y) < 12 then
    begin
      fw_inv_hold(piso[i].objeto);
      Dec(enPiso);
      piso[i] := piso[enPiso];             { el ultimo ocupa su lugar }
      Exit(True);
    end;
  Result := False;
end;

procedure Golpear(var esqueleto: TEsqueleto);
var
  arma, dano, objeto: LongInt;
  probabilidad: Single;
  critico: Boolean;
begin
  arma := Equipado(RANURA_ARMA);
  if arma = HACHA then
    dano := fw_random_int(9, 16)
  else if arma = ESPADA then
    dano := fw_random_int(6, 10)
  else
    dano := fw_random_int(1, 3);           { a pinas }

  probabilidad := PROBABILIDAD_CRITICO;
  if Equipado(RANURA_ANILLO) = ANILLO then
    probabilidad := PROBABILIDAD_CRITICO_ANILLO;
  critico := fw_random_float(0, 1) < probabilidad;

  if critico then
  begin
    dano := dano * 2;
    fw_popup_add_ex(esqueleto.x, esqueleto.y - 40, IntToStr(dano) + '!', FW_YELLOW, 2);
  end
  else
    fw_popup_add(esqueleto.x, esqueleto.y - 40, IntToStr(dano), FW_WHITE);

  esqueleto.vida := esqueleto.vida - dano;
  if esqueleto.vida <= 0 then
  begin
    esqueleto.reviveEn := REVIVE_EN;
    if enPiso < MAX_PISO then
    begin
      objeto := NuevoObjeto(fw_random_int(0, TIPOS_DE_OBJETO - 1));
      TirarAlPiso(objeto, esqueleto.x, esqueleto.y - 6);
    end;
  end;
end;

{ Le pega al primer esqueleto vivo que esta bajo el mouse }
function Pegar: Boolean;
var i: LongInt;
begin
  for i := 0 to CANTIDAD_ESQUELETOS - 1 do
    if (esqueletos[i].reviveEn <= 0) and ApuntaA(esqueletos[i]) then
    begin
      Golpear(esqueletos[i]);
      Exit(True);
    end;
  Result := False;
end;

{ Un click fuera del panel: tirar lo que esta en la mano, levantar o pegar }
procedure ClickEnElMundo;
begin
  if fw_inv_held() <> 0 then
  begin
    if enPiso < MAX_PISO then
      TirarAlPiso(fw_inv_release(), fw_mouse_x(), fw_mouse_y())
    else
      fw_inv_return_held();                { piso lleno: vuelve a donde estaba }
    Exit;
  end;
  if not LevantarDelPiso then
    Pegar;
end;

{ De vez en cuando pega un esqueleto al azar, si esta vivo }
procedure EsqueletosPegan(dt: Single);
var i, dano: LongInt;
begin
  proximoGolpe := proximoGolpe - dt;
  if proximoGolpe > 0 then
    Exit;
  proximoGolpe := fw_random_float(1.2, 2.5);
  i := fw_random_int(0, CANTIDAD_ESQUELETOS - 1);
  if esqueletos[i].reviveEn > 0 then
    Exit;

  dano := fw_random_int(3, 7);
  if Equipado(RANURA_ESCUDO) = ESCUDO then
    dano := dano - 2;
  if Equipado(RANURA_CASCO) = CASCO then
    dano := dano - 1;
  if dano < 1 then
    dano := 1;
  vida := vida - dano;

  fw_popup_add(HEROE_X, HEROE_Y, '-' + IntToStr(dano), FW_RED);
  if vida <= 0 then
  begin
    vida := VIDA_MAXIMA;
    fw_popup_add_ex(HEROE_X, HEROE_Y - 20, 'De nuevo!', fw_rgb(150, 200, 255), 2);
  end;
end;

procedure RevivirEsqueletos(dt: Single);
var i: LongInt;
begin
  for i := 0 to CANTIDAD_ESQUELETOS - 1 do
  begin
    if esqueletos[i].reviveEn <= 0 then
      Continue;
    esqueletos[i].reviveEn := esqueletos[i].reviveEn - dt;
    if esqueletos[i].reviveEn <= 0 then
      esqueletos[i].vida := VIDA_ESQUELETO;
  end;
end;

{ El piso, los esqueletos, el heroe y su vida }
procedure DibujarMundo;
var
  i: LongInt;
  x, y: Single;
  tinte: FwColor;
begin
  fw_clear(fw_rgb(70, 88, 60));
  for i := 0 to enPiso - 1 do
  begin
    fw_fill_circle(piso[i].x, piso[i].y + 6, 9, fw_rgba(0, 0, 0, 60));     { sombra }
    DibujarIcono(piso[i].objeto, piso[i].x - 10, piso[i].y - 12, 20, 20);
  end;

  for i := 0 to CANTIDAD_ESQUELETOS - 1 do
  begin
    if esqueletos[i].reviveEn > 0 then
      Continue;
    tinte := FW_WHITE;
    if not MouseEnPanel and ApuntaA(esqueletos[i]) then
      tinte := fw_rgb(255, 200, 200);      { rojizo: se le puede pegar }
    x := esqueletos[i].x;
    y := esqueletos[i].y;
    fw_draw_texture_ex(hojaEsqueleto, 0, 0, 24, 32, x - 24, y - 58, 48, 64,
                       0, 0, 0, FW_FLIP_NONE, tinte);
    fw_fill_rect(x - 15, y + 8, 30, 3, fw_rgb(60, 20, 20));
    fw_fill_rect(x - 15, y + 8, 30 * esqueletos[i].vida / VIDA_ESQUELETO, 3, FW_RED);
  end;

  { el heroe, de espaldas (fila 4 de la hoja: mirando al norte) }
  fw_draw_texture_ex(hojaHeroe, 0, 4 * 32, 24, 32, HEROE_X - 24, HEROE_Y - 18, 48, 64,
                     0, 0, 0, FW_FLIP_NONE, FW_WHITE);
  fw_fill_rect(10, 255, VIDA_MAXIMA, 8, fw_rgb(60, 20, 20));
  fw_fill_rect(10, 255, vida, 8, FW_RED);
  fw_draw_debug_text('Vida', 114, 255, FW_WHITE);
  fw_popup_draw();
end;

{ Equipo y mochila, con el icono de cada objeto encima de su casilla }
procedure DibujarPanel;
var
  i, objeto: LongInt;
  titulo: String;
  centro, x, y: Single;
begin
  fw_fill_rect(PANEL_X, 0, ANCHO_PANTALLA - PANEL_X, ALTO_PANTALLA, fw_rgb(40, 34, 46));
  fw_draw_debug_text('Equipo', 270, 10, FW_WHITE);
  for i := 0 to CANTIDAD_RANURAS - 1 do
  begin
    fw_inv_draw(ranuras[i]);
    titulo := TITULO_RANURA[i];
    centro := 292 + i * 52;
    fw_draw_debug_text(titulo, centro - fw_text_width(FW_NONE, titulo) / 2, 86,
                       fw_rgb(170, 160, 180));
    objeto := fw_inv_item(ranuras[i], 0);
    if objeto <> 0 then
    begin
      x := fw_inv_item_x(ranuras[i], objeto);
      y := fw_inv_item_y(ranuras[i], objeto);
      DibujarIcono(objeto, x + 3, y + 3, 34, 34);
    end;
  end;

  fw_draw_debug_text('Mochila', 270, 124, FW_WHITE);
  fw_inv_draw(mochila);
  for i := 0 to fw_inv_count(mochila) - 1 do
  begin
    objeto := fw_inv_item(mochila, i);
    DibujarIcono(objeto, fw_inv_item_x(mochila, objeto), fw_inv_item_y(mochila, objeto),
                 fw_inv_item_w(mochila, objeto), fw_inv_item_h(mochila, objeto));
  end;
end;

{ El nombre en un recuadro junto al mouse, sin salirse por la derecha }
procedure DibujarNombre(objeto: LongInt);
var
  nombre: String;
  ancho, x, y: Single;
begin
  nombre := TIPOS[tipoDe[objeto]].nombre;
  ancho := fw_text_width(FW_NONE, nombre) + 6;
  x := Min(fw_mouse_x() + 8, ANCHO_PANTALLA - ancho);
  y := fw_mouse_y();
  fw_fill_rect(x, y + 10, ancho, 12, fw_rgba(0, 0, 0, 200));
  fw_draw_debug_text(nombre, x + 3, y + 12, FW_YELLOW);
end;

{ Lo que esta en la mano, o si no el nombre de lo que esta bajo el mouse }
procedure DibujarMano(bajoMouse: LongInt);
var
  enLaMano, encima, i: LongInt;
  ancho, alto: Single;
begin
  enLaMano := fw_inv_held();
  if enLaMano <> 0 then
  begin
    ancho := TIPOS[tipoDe[enLaMano]].columnas * CASILLA_MOCHILA;
    alto := TIPOS[tipoDe[enLaMano]].filas * CASILLA_MOCHILA;
    DibujarIcono(enLaMano, fw_inv_held_x(), fw_inv_held_y(), ancho, alto);
    Exit;
  end;

  encima := bajoMouse;
  i := 0;
  while (i < CANTIDAD_RANURAS) and (encima = 0) do
  begin
    encima := fw_inv_hovered_item(ranuras[i]);
    Inc(i);
  end;
  if encima <> 0 then
    DibujarNombre(encima);
end;

begin
  if not fw_init('26 - Dano e inventario', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(ANCHO_PANTALLA, ALTO_PANTALLA, FW_SCALE_LETTERBOX);
  iconos := fw_texture_load('assets/objetos.png');
  hojaHeroe := fw_texture_load('assets/heroe.png');
  hojaEsqueleto := fw_texture_load('assets/esqueleto.png');
  if (iconos = FW_NONE) or (hojaHeroe = FW_NONE) or (hojaEsqueleto = FW_NONE) then
  begin
    WriteLn('Faltan imagenes: ', fw_last_error());
    fw_shutdown();
    Halt(1);
  end;
  PrepararInventario;

  while fw_frame() do
  begin
    dt := fw_delta();

    { entrada: primero el inventario (agarrar, soltar, cambiar) }
    fw_inv_update(mochila);
    for i := 0 to CANTIDAD_RANURAS - 1 do
      fw_inv_update(ranuras[i]);
    bajoMouse := fw_inv_hovered_item(mochila);
    if fw_was_mouse_pressed(FW_MOUSE_RIGHT) then
      UsarPocion(bajoMouse);
    if not MouseEnPanel and fw_was_mouse_pressed(FW_MOUSE_LEFT) then
      ClickEnElMundo;
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();

    { logica }
    EsqueletosPegan(dt);
    RevivirEsqueletos(dt);

    { dibujo }
    DibujarMundo;

    { interfaz }
    DibujarPanel;
    DibujarMano(bajoMouse);
    fw_draw_debug_text('Click: pegar / agarrar', 4, 4, fw_rgb(220, 230, 210));
    fw_draw_debug_text('Der: tomar pocion', 4, 14, fw_rgb(220, 230, 210));
  end;

  fw_shutdown();
end.
