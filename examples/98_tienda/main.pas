{ Ejemplo 98 - Tienda

  Un herrero de pueblo: a la izquierda lo que vende, a la derecha la mochila.
  Un click en algo suyo lo compra; un click en algo tuyo se lo vende. Paga
  menos de lo que cobra, menos todavia por lo gastado, y no compra cualquier
  cosa: frascos no. Lo que le vendes queda a la venta al mismo precio que te
  pago, por si fue sin querer (recompra).

    Click     comprar o vender
    F         tener fe o no: el herrero es devoto y le hace precio al que reza
    R         renovar la mercaderia
    Esc       salir

  Novedades: fw_shop_create, fw_shop_stock, fw_shop_set_rates, fw_shop_set_buys,
  fw_shop_set_discount, fw_shop_add, fw_shop_clear, fw_shop_price, fw_shop_offer,
  fw_shop_is_buyback, fw_shop_buy, fw_shop_sell, fw_item_set_value. }
program Tienda;

uses SysUtils, fw;

const
  ANCHO = 320;
  ALTO = 180;
  ZOOM = 4;
  CASILLA = 16;          { pixeles }
  ORO_INICIAL = 150;
  DESCUENTO_FE = 0.2;

  ARMA = 1;
  DEFENSA = 2;
  FRASCO = 3;

type
  Objeto = record
    nombre: AnsiString;
    tipo: LongInt;
    ancho, alto: LongInt;       { casillas }
    valor: LongInt;
    durabilidad: LongInt;       { 0: no se gasta }
    gastado: LongInt;           { cuanto le falta al empezar }
    rojo, verde, azul: LongInt;
  end;

const
  CUANTOS = 7;
  OBJETOS: array[0..CUANTOS - 1] of Objeto = (
    (nombre: 'espada'; tipo: ARMA; ancho: 1; alto: 3; valor: 120;
     durabilidad: 100; gastado: 0;
     rojo: 170; verde: 175; azul: 190),
    (nombre: 'hacha'; tipo: ARMA; ancho: 2; alto: 3; valor: 160;
     durabilidad: 100; gastado: 0;
     rojo: 150; verde: 120; azul: 100),
    (nombre: 'escudo'; tipo: DEFENSA; ancho: 2; alto: 2; valor: 90;
     durabilidad: 100; gastado: 0;
     rojo: 120; verde: 90; azul: 60),
    (nombre: 'yelmo'; tipo: DEFENSA; ancho: 2; alto: 2; valor: 110;
     durabilidad: 100; gastado: 0;
     rojo: 140; verde: 140; azul: 150),
    (nombre: 'frasco'; tipo: FRASCO; ancho: 1; alto: 1; valor: 25;
     durabilidad: 0; gastado: 0;
     rojo: 170; verde: 40; azul: 50),
    (nombre: 'daga gastada'; tipo: ARMA; ancho: 1; alto: 2; valor: 60;
     durabilidad: 100; gastado: 70;
     rojo: 110; verde: 105; azul: 100),
    (nombre: 'maza vieja'; tipo: ARMA; ancho: 1; alto: 3; valor: 80;
     durabilidad: 100; gastado: 40;
     rojo: 100; verde: 100; azul: 110)
  );

var
  herrero: FwShop;
  mochila: FwInventory;
  oro: LongInt = ORO_INICIAL;
  con_fe: LongInt = 0;
  aviso: AnsiString = '';

{ Los objetos son el numero de su fila + 1 }
procedure Preparar;
var
  i, numero: LongInt;
begin
  for i := 0 to CUANTOS - 1 do
  begin
    numero := i + 1;
    fw_item_set_size(numero, OBJETOS[i].ancho, OBJETOS[i].alto);
    fw_item_set_kind(numero, OBJETOS[i].tipo);
    fw_item_set_value(numero, OBJETOS[i].valor);
    if OBJETOS[i].durabilidad > 0 then
    begin
      fw_item_set_durability(numero, OBJETOS[i].durabilidad);
      fw_item_wear(numero, OBJETOS[i].gastado);
    end;
  end;
  herrero := fw_shop_create(6, 6);
  fw_shop_set_rates(herrero, 1.0, 0.4);                         { cobra el valor, paga 40% }
  fw_shop_set_buys(herrero, (1 shl ARMA) or (1 shl DEFENSA));   { frascos no }
  fw_inv_set_layout(fw_shop_stock(herrero), 16, 40, CASILLA);
  mochila := fw_inv_create(6, 6);
  fw_inv_set_layout(mochila, 208, 40, CASILLA);
end;

{ Lo de siempre a la venta; lo gastado y el frasco ya estan en la mochila }
procedure Renovar;
var
  numero: LongInt;
begin
  fw_shop_clear(herrero);
  for numero := 1 to 4 do
    if not fw_inv_contains(mochila, numero) then
      fw_shop_add(herrero, numero);
end;

procedure ComprarOVender;
var
  de_el, mio, queda, ahora: LongInt;
begin
  de_el := fw_inv_hovered_item(fw_shop_stock(herrero));
  mio := fw_inv_hovered_item(mochila);
  if de_el <> 0 then
  begin
    queda := fw_shop_buy(herrero, de_el, mochila, oro);
    if queda < 0 then
      aviso := 'no alcanza o no entra'
    else
      aviso := Format('compraste %s por %d', [OBJETOS[de_el - 1].nombre, oro - queda]);
    if queda >= 0 then
      oro := queda;
  end;
  if mio <> 0 then
  begin
    ahora := fw_shop_sell(herrero, mio, mochila, oro);
    if ahora < 0 then
      aviso := 'eso no lo compra'
    else
      aviso := Format('vendiste %s por %d', [OBJETOS[mio - 1].nombre, ahora - oro]);
    if ahora >= 0 then
      oro := ahora;
  end;
end;

procedure Teclas;
begin
  if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
  if fw_was_key_pressed(FW_KEY_R) then Renovar;
  if fw_was_key_pressed(FW_KEY_F) then
  begin
    con_fe := 1 - con_fe;
    if con_fe = 1 then
      fw_shop_set_discount(herrero, DESCUENTO_FE)
    else
      fw_shop_set_discount(herrero, 0);
  end;
  if fw_was_mouse_pressed(FW_MOUSE_LEFT) then
    ComprarOVender;
end;

{ Cada objeto: un rectangulo de su color; lo gastado, mas oscuro }
procedure DibujarObjetos(inv: FwInventory);
var
  i, numero, luz: LongInt;
  x, y: Single;
begin
  for i := 0 to fw_inv_count(inv) - 1 do
  begin
    numero := fw_inv_item(inv, i);
    luz := 40 + Trunc(60 * fw_item_condition(numero));
    x := fw_inv_item_x(inv, numero);
    y := fw_inv_item_y(inv, numero);
    with OBJETOS[numero - 1] do
      fw_fill_rect(x + 2, y + 2, fw_inv_item_w(inv, numero) - 4, fw_inv_item_h(inv, numero) - 4,
                   fw_rgb(rojo * luz div 100, verde * luz div 100, azul * luz div 100));
  end;
end;

{ Abajo: que es lo que esta bajo el mouse y cuanto vale }
procedure DibujarPrecio;
var
  de_el, mio, oferta: LongInt;
  texto, recompra: AnsiString;
begin
  de_el := fw_inv_hovered_item(fw_shop_stock(herrero));
  mio := fw_inv_hovered_item(mochila);
  if de_el <> 0 then
  begin
    recompra := '';
    if fw_shop_is_buyback(herrero, de_el) then
      recompra := ' (recompra)';
    texto := Format('%s: cuesta %d%s', [OBJETOS[de_el - 1].nombre,
                                        fw_shop_price(herrero, de_el), recompra]);
    fw_draw_debug_text(PChar(texto), 16, 152, fw_rgb(230, 210, 160));
  end;
  if mio <> 0 then
  begin
    oferta := fw_shop_offer(herrero, mio);
    if oferta > 0 then
      texto := Format('%s: te paga %d', [OBJETOS[mio - 1].nombre, oferta])
    else
      texto := Format('%s: no lo compra', [OBJETOS[mio - 1].nombre]);
    fw_draw_debug_text(PChar(texto), 16, 152, fw_rgb(160, 210, 230));
  end;
end;

procedure Dibujar;
var
  texto, fe: AnsiString;
begin
  fw_clear(fw_rgb(24, 20, 22));
  fw_draw_debug_text('el herrero', 16, 26, fw_rgb(200, 180, 150));
  fw_draw_debug_text('tu mochila', 208, 26, fw_rgb(200, 180, 150));
  fw_inv_draw(fw_shop_stock(herrero));
  fw_inv_draw(mochila);
  DibujarObjetos(fw_shop_stock(herrero));
  DibujarObjetos(mochila);
  fe := 'no';
  if con_fe = 1 then
    fe := 'si';
  texto := Format('oro %d   fe: %s', [oro, fe]);
  fw_draw_debug_text(PChar(texto), 16, 6, fw_rgb(240, 200, 90));
  DibujarPrecio;
  fw_draw_debug_text(PChar(aviso), 16, 164, fw_rgb(200, 200, 200));
end;

begin
  if not fw_init('98 - Tienda', ANCHO * ZOOM, ALTO * ZOOM, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
  Preparar;
  Renovar;
  fw_inv_add(mochila, 5);
  fw_inv_add(mochila, 6);
  fw_inv_add(mochila, 7);

  while fw_frame() do
  begin
    Teclas;
    Dibujar;
  end;

  fw_shop_free(herrero);
  fw_inv_free(mochila);
  fw_shutdown();
end.
