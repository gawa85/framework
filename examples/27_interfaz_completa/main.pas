{ Ejemplo 27 - Interfaz completa

  Ventanas, listas con scroll, carteles, texto largo, iconos y marcos
  nine-slice, sobre un "mundo" con pasto y un cofre.

    Arrastrar el titulo   mover una ventana
    X de la ventana       cerrarla (la barra de abajo la vuelve a abrir)
    Rueda / flechas       recorrer la lista de misiones

  - Misiones: lista con scroll (rueda, barra o flechas) y la descripcion
    en varios renglones.
  - Tienda: botones con icono y carteles con el precio.
  - Registro: zona con scroll que se va al final con cada novedad.
  - Opciones: con o sin marco de madera (assets/marco.png, generar_marco.py).
  - El cofre del mundo tambien tiene cartel (fw_tooltip, fuera de la interfaz).

  Novedades: fw_ui_window_begin, fw_ui_list, fw_ui_scroll_begin/end,
  fw_ui_scroll_to_bottom, fw_ui_paragraph, fw_ui_image, fw_ui_button_image,
  fw_ui_tooltip, fw_tooltip, fw_ui_set_image, fw_draw_nine_slice,
  fw_draw_text_wrapped, fw_text_wrap_height. }
program InterfazCompleta;

uses SysUtils, fw;

type
  TProducto = record
    nombre: String;
    hojaX: LongInt;               { donde empieza su icono en objetos.png }
    columnas, filas: LongInt;     { tamano del icono, en casillas }
    precio: LongInt;
  end;

const
  MAX_LINEAS  = 40;     { del registro: despues se olvidan las mas viejas }
  PRODUCTOS   = 4;
  CASILLA     = 16;     { pixeles de una casilla en assets/objetos.png }
  ORO_INICIAL = 120;

  { La lista de misiones va en un solo texto, separadas por '|' }
  MISIONES = 'El pozo maldito|Lobos en el camino|La carta perdida|Hierro para la herreria|' +
             'El ladron de gallinas|Ruinas del norte|Hongos raros|El puente roto|' +
             'Escolta al mercader|La torre del mago|Cazar al jabali|El faro apagado';
  DESCRIPCIONES: array[0..11] of String = (
    'Del pozo de la aldea salen ruidos de noche. El alcalde paga bien a quien baje a ver que pasa.',
    'Una manada de lobos ataca a los viajeros. Limpia el camino del bosque antes del mercado.',
    'El cartero perdio una carta importante cerca del rio. Nadie sabe para quien era.',
    'La herrera necesita 10 barras de hierro. Las minas del este quedaron abandonadas hace anos.',
    'Alguien se lleva las gallinas de la granja. Las huellas son demasiado chicas para un zorro.',
    'Un explorador vio luces en las ruinas del norte.' + #10 +
    'Lleva antorchas: dicen que la oscuridad alli no es normal.',
    'El alquimista paga por hongos azules que solo crecen en cuevas humedas.',
    'El puente sobre el barranco se cayo. Sin madera nueva, la aldea queda aislada.',
    'Un mercader necesita escolta hasta la ciudad. Paga la mitad al salir y la mitad al llegar.',
    'La torre del mago esta cerrada hace un mes. Su aprendiz pide ayuda para entrar.',
    'Un jabali enorme destroza los cultivos. Los cazadores del pueblo no se animan.',
    'El faro de la costa se apago y los barcos no encuentran el puerto.');

  TIENDA: array[0..PRODUCTOS - 1] of TProducto = (
    (nombre: 'Espada'; hojaX:  0; columnas: 1; filas: 3; precio: 40),
    (nombre: 'Hacha';  hojaX: 16; columnas: 2; filas: 3; precio: 65),
    (nombre: 'Escudo'; hojaX: 48; columnas: 2; filas: 2; precio: 50),
    (nombre: 'Pocion'; hojaX: 80; columnas: 1; filas: 1; precio: 15));

  COFRE_X     = 300;
  COFRE_Y     = 160;
  COFRE_ANCHO = 40;
  COFRE_ALTO  = 26;
  CARTEL_ANCHO = 150;    { cartel de madera arriba del cofre, en pixeles }
  CARTEL_BORDE = 10;     { de la madera al texto: mas que el marco de 8 }
  CARTEL = 'Cofre de la aldea. Dicen que la llave esta en el fondo del pozo.';

var
  marco: FwTexture;                    { madera para paneles y botones }
  iconos: FwTexture;                   { los objetos de la tienda }
  registro: array of String;           { lo que fue pasando }
  registroNuevo: Boolean = False;      { para bajar el scroll hasta el final }
  verMisiones: Boolean = True;         { ventanas abiertas }
  verTienda: Boolean = True;
  verRegistro: Boolean = True;
  verOpciones: Boolean = True;
  conMarco: Boolean = True;            { lo que dice la casilla de Opciones }
  marcoPuesto: Boolean = False;        { lo que tiene puesto la interfaz }
  mision: LongInt = 0;                 { la elegida en la lista (-1 ninguna) }
  oro: LongInt = ORO_INICIAL;
  aceptadas: LongInt = 0;
  ultimaCompra: LongInt = -1;          { producto de la tienda (-1 ninguno) }
  volumen: Single = 0.7;

procedure Anotar(const texto: String);
begin
  if Length(registro) = MAX_LINEAS then      { lleno: se olvida la mas vieja }
    Delete(registro, 0, 1);
  SetLength(registro, Length(registro) + 1);
  registro[High(registro)] := texto;
  registroNuevo := True;
end;

{ Marco de madera o plano: se cambia solo cuando cambia la casilla }
procedure AplicarAspecto;
var imagen: FwTexture;
begin
  if conMarco = marcoPuesto then
    Exit;
  marcoPuesto := conMarco;
  imagen := FW_NONE;                         { FW_NONE: el aspecto plano }
  if conMarco then
    imagen := marco;
  fw_ui_set_image(FW_UI_IMAGE_PANEL, imagen, 0, 0, 24, 24, 8);
  fw_ui_set_image(FW_UI_IMAGE_WIDGET, imagen, 24, 0, 16, 16, 4);
  fw_ui_set_image(FW_UI_IMAGE_HOVER, imagen, 40, 0, 16, 16, 4);
end;

{ El "mundo": pasto y un cofre con cartel propio }
{ Cartel de madera arriba del cofre: fw_draw_nine_slice estira la madera sin
  deformar las esquinas y fw_draw_text_wrapped corta el texto en renglones. }
procedure DibujarCartel;
var
  anchoTexto, alto, x, y: Single;
begin
  anchoTexto := CARTEL_ANCHO - 2 * CARTEL_BORDE;
  alto := fw_text_wrap_height(FW_NONE, CARTEL, anchoTexto) + 2 * CARTEL_BORDE;
  x := COFRE_X + COFRE_ANCHO / 2 - CARTEL_ANCHO / 2;
  y := COFRE_Y - alto - 6;
  fw_draw_nine_slice(marco, 0, 0, 24, 24, 8, x, y, CARTEL_ANCHO, alto, FW_WHITE);
  fw_draw_text_wrapped(FW_NONE, CARTEL, x + CARTEL_BORDE, y + CARTEL_BORDE, anchoTexto,
                       FW_ALIGN_CENTER, FW_WHITE);
end;

procedure DibujarMundo;
var
  i: LongInt;
  x, y: Single;
  sobreCofre: Boolean;
begin
  fw_clear(fw_rgb(64, 92, 60));
  for i := 0 to 39 do                        { matas de pasto, siempre en el mismo lugar }
  begin
    x := (i * 97) mod 640;
    y := (i * 53) mod 330;
    fw_fill_circle(x, y, 3, fw_rgb(74, 104, 66));
  end;
  fw_fill_rect(COFRE_X, COFRE_Y, COFRE_ANCHO, COFRE_ALTO, fw_rgb(120, 80, 40));
  fw_fill_rect(COFRE_X, COFRE_Y + 8, COFRE_ANCHO, 4, fw_rgb(220, 180, 70));
  DibujarCartel;

  { el cartel solo si el mouse no esta sobre una ventana }
  sobreCofre := fw_point_in_rect(fw_mouse_x(), fw_mouse_y(),
                                 COFRE_X, COFRE_Y, COFRE_ANCHO, COFRE_ALTO);
  if not fw_ui_is_hovered() and sobreCofre then
    fw_tooltip('Cofre cerrado' + #10 + 'Necesitas una llave.');
end;

{ fw_ui_window_begin devuelve falso cuando se cierra con la X }
procedure VentanaMisiones;
begin
  if not verMisiones then
    Exit;
  if not fw_ui_window_begin('Misiones', 10, 10, 220) then
  begin
    verMisiones := False;
    Exit;
  end;
  mision := fw_ui_list(mision, MISIONES, 6);
  fw_ui_separator();
  if mision >= 0 then
    fw_ui_paragraph(DESCRIPCIONES[mision]);
  if fw_ui_button('Aceptar') then
  begin
    Inc(aceptadas);
    Anotar('Mision aceptada (' + IntToStr(aceptadas) + ').');
  end;
  fw_ui_tooltip('Se anota en el registro');
  fw_ui_end();
end;

{ Verdadero si alcanzo el oro }
function Comprar(const producto: TProducto): Boolean;
begin
  Result := oro >= producto.precio;
  if Result then
  begin
    oro := oro - producto.precio;
    Anotar('Compraste: ' + producto.nombre + '.');
  end
  else
    Anotar('No alcanza el oro para ' + producto.nombre + '.');
end;

procedure VentanaTienda;
var
  i: LongInt;
  ancho, alto: Single;
  apretado: Boolean;
begin
  if not verTienda then
    Exit;
  if not fw_ui_window_begin('Tienda', 410, 10, 220) then
  begin
    verTienda := False;
    Exit;
  end;
  fw_ui_label('Oro: ' + IntToStr(oro));

  fw_ui_columns(2);                          { los botones van de a dos por fila }
  for i := 0 to PRODUCTOS - 1 do
  begin
    ancho := TIENDA[i].columnas * CASILLA;
    alto := TIENDA[i].filas * CASILLA;
    apretado := fw_ui_button_image(iconos, TIENDA[i].hojaX, 0, ancho, alto, TIENDA[i].nombre);
    if apretado and Comprar(TIENDA[i]) then
      ultimaCompra := i;
    fw_ui_tooltip(TIENDA[i].nombre + #10 + 'Precio: ' + IntToStr(TIENDA[i].precio) + ' de oro');
    if i = 1 then
      fw_ui_columns(2);                      { la segunda fila }
  end;

  { fw_ui_image: una imagen suelta, sin boton (alto 24, el ancho proporcional) }
  if ultimaCompra >= 0 then
  begin
    ancho := TIENDA[ultimaCompra].columnas * CASILLA;
    alto := TIENDA[ultimaCompra].filas * CASILLA;
    fw_ui_columns(2);
    fw_ui_label('Ultima compra:');
    fw_ui_image(iconos, TIENDA[ultimaCompra].hojaX, 0, ancho, alto, 0, 24);
  end;
  fw_ui_end();
end;

{ Se va al final con cada novedad }
procedure VentanaRegistro;
var i: LongInt;
begin
  if not verRegistro then
    Exit;
  if not fw_ui_window_begin('Registro', 410, 180, 220) then
  begin
    verRegistro := False;
    Exit;
  end;
  fw_ui_scroll_begin(90);
  for i := 0 to High(registro) do
    fw_ui_label(registro[i]);
  if registroNuevo then
  begin
    fw_ui_scroll_to_bottom();
    registroNuevo := False;
  end;
  fw_ui_scroll_end();
  fw_ui_end();
end;

procedure VentanaOpciones;
begin
  if not verOpciones then
    Exit;
  if not fw_ui_window_begin('Opciones', 10, 240, 220) then
  begin
    verOpciones := False;
    Exit;
  end;
  conMarco := fw_ui_checkbox('Marco de madera', conMarco);
  fw_ui_tooltip('Paneles y botones con imagenes nine-slice');
  volumen := fw_ui_slider('Volumen', volumen, 0, 1);
  fw_ui_end();
end;

{ Barra de abajo: vuelve a abrir lo que se cerro }
procedure BarraDeAbajo;
begin
  fw_ui_begin('', 240, 326, 160);
  fw_ui_columns(4);
  if fw_ui_button('M') then verMisiones := True;
  fw_ui_tooltip('Misiones');
  if fw_ui_button('T') then verTienda := True;
  fw_ui_tooltip('Tienda');
  if fw_ui_button('R') then verRegistro := True;
  fw_ui_tooltip('Registro');
  if fw_ui_button('O') then verOpciones := True;
  fw_ui_tooltip('Opciones');
  fw_ui_end();
end;

begin
  if not fw_init('27 - Interfaz completa', 1280, 720, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(640, 360, FW_SCALE_LETTERBOX);
  marco := fw_texture_load('assets/marco.png');
  iconos := fw_texture_load('assets/objetos.png');
  if (marco = FW_NONE) or (iconos = FW_NONE) then
  begin
    WriteLn('Faltan imagenes: ', fw_last_error());
    fw_shutdown();
    Halt(1);
  end;
  Anotar('Bienvenido a la aldea.');

  while fw_frame() do
  begin
    { entrada }
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();

    { dibujo }
    AplicarAspecto;
    DibujarMundo;

    { interfaz: cada ventana se dibuja y atiende sus clicks }
    VentanaMisiones;
    VentanaTienda;
    VentanaRegistro;
    VentanaOpciones;
    BarraDeAbajo;
  end;

  fw_shutdown();
end.
