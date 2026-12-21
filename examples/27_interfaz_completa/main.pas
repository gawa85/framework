{ Ejemplo 27 - Interfaz completa: ventanas, listas con scroll, carteles,
  texto largo, iconos y marcos nine-slice.
   - Ventanas que se arrastran por el titulo y se cierran con la X (la
     barra de abajo las vuelve a abrir).
   - Misiones: lista con scroll (rueda, barra o flechas) y la descripcion
     en varios renglones.
   - Tienda: botones con icono y carteles con el precio.
   - Registro: zona con scroll que se va al final con cada novedad.
   - Opciones: con o sin marco de madera (assets/marco.png, generar_marco.py).
   - El cofre del mundo tambien tiene cartel (fw_tooltip, fuera de la interfaz).
  Novedades: fw_ui_window_begin, fw_ui_list, fw_ui_scroll_begin/end,
  fw_ui_scroll_to_bottom, fw_ui_paragraph, fw_ui_image, fw_ui_button_image,
  fw_ui_tooltip, fw_tooltip, fw_ui_set_image, fw_draw_nine_slice,
  fw_draw_text_wrapped. }
program InterfazCompleta;

uses SysUtils, fw;

const
  MISIONES = 'El pozo maldito|Lobos en el camino|La carta perdida|Hierro para la herreria|' +
    'El ladron de gallinas|Ruinas del norte|Hongos raros|El puente roto|Escolta al mercader|La torre del mago|' +
    'Cazar al jabali|El faro apagado';
  TEXTO: array[0..11] of String = (
    'Del pozo de la aldea salen ruidos de noche. El alcalde paga bien a quien baje a ver que pasa.',
    'Una manada de lobos ataca a los viajeros. Limpia el camino del bosque antes del mercado.',
    'El cartero perdio una carta importante cerca del rio. Nadie sabe para quien era.',
    'La herrera necesita 10 barras de hierro. Las minas del este quedaron abandonadas hace anos.',
    'Alguien se lleva las gallinas de la granja. Las huellas son demasiado chicas para un zorro.',
    'Un explorador vio luces en las ruinas del norte.' + #10 + 'Lleva antorchas: dicen que la oscuridad alli no es normal.',
    'El alquimista paga por hongos azules que solo crecen en cuevas humedas.',
    'El puente sobre el barranco se cayo. Sin madera nueva, la aldea queda aislada.',
    'Un mercader necesita escolta hasta la ciudad. Paga la mitad al salir y la mitad al llegar.',
    'La torre del mago esta cerrada hace un mes. Su aprendiz pide ayuda para entrar.',
    'Un jabali enorme destroza los cultivos. Los cazadores del pueblo no se animan.',
    'El faro de la costa se apago y los barcos no encuentran el puerto.');
  PRODUCTO: array[0..3] of String = ('Espada', 'Hacha', 'Escudo', 'Pocion');
  HOJA_X: array[0..3] of LongInt = (0, 16, 48, 80);
  COLS: array[0..3] of LongInt = (1, 2, 2, 1);
  FILAS: array[0..3] of LongInt = (3, 3, 2, 1);
  PRECIO: array[0..3] of LongInt = (40, 65, 50, 15);

var
  registro: array of String;
  registroNuevo: Boolean = False;
  marco, iconos, tex: FwTexture;
  verMisiones, verTienda, verRegistro, verOpciones, conMarco, marcoPuesto: Boolean;
  mision, oro, aceptadas, i: LongInt;
  volumen: Single;

procedure Anotar(const t: String);
begin
  if Length(registro) = 40 then Delete(registro, 0, 1);
  SetLength(registro, Length(registro) + 1);
  registro[High(registro)] := t;
  registroNuevo := True;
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

  verMisiones := True; verTienda := True; verRegistro := True; verOpciones := True;
  conMarco := True; marcoPuesto := False;
  mision := 0; oro := 120; aceptadas := 0; volumen := 0.7;
  Anotar('Bienvenido a la aldea.');

  while fw_frame() do
  begin
    if conMarco <> marcoPuesto then                        { aspecto: marco de madera o plano }
    begin
      marcoPuesto := conMarco;
      if conMarco then tex := marco else tex := FW_NONE;
      fw_ui_set_image(FW_UI_IMAGE_PANEL, tex, 0, 0, 24, 24, 8);
      fw_ui_set_image(FW_UI_IMAGE_WIDGET, tex, 24, 0, 16, 16, 4);
      fw_ui_set_image(FW_UI_IMAGE_HOVER, tex, 40, 0, 16, 16, 4);
    end;

    { El "mundo": pasto y un cofre con cartel propio }
    fw_clear(fw_rgb(64, 92, 60));
    for i := 0 to 39 do
      fw_fill_circle((i * 97) mod 640, (i * 53) mod 330, 3, fw_rgb(74, 104, 66));
    fw_fill_rect(300, 160, 40, 26, fw_rgb(120, 80, 40));
    fw_fill_rect(300, 168, 40, 4, fw_rgb(220, 180, 70));
    if not fw_ui_is_hovered() and fw_point_in_rect(fw_mouse_x(), fw_mouse_y(), 300, 160, 40, 26) then
      fw_tooltip('Cofre cerrado' + #10 + 'Necesitas una llave.');

    { Misiones }
    if verMisiones and not fw_ui_window_begin('Misiones', 10, 10, 220) then verMisiones := False
    else if verMisiones then
    begin
      mision := fw_ui_list(mision, MISIONES, 6);
      fw_ui_separator();
      if mision >= 0 then fw_ui_paragraph(TEXTO[mision]);
      if fw_ui_button('Aceptar') then
      begin
        Inc(aceptadas);
        Anotar('Mision aceptada (' + IntToStr(aceptadas) + ').');
      end;
      fw_ui_tooltip('Se anota en el registro');
      fw_ui_end();
    end;

    { Tienda: botones con icono }
    if verTienda and not fw_ui_window_begin('Tienda', 410, 10, 220) then verTienda := False
    else if verTienda then
    begin
      fw_ui_label('Oro: ' + IntToStr(oro));
      fw_ui_columns(2);
      for i := 0 to 3 do
      begin
        if fw_ui_button_image(iconos, HOJA_X[i], 0, COLS[i] * 16, FILAS[i] * 16, PRODUCTO[i]) then
        begin
          if oro >= PRECIO[i] then
          begin
            oro := oro - PRECIO[i];
            Anotar('Compraste: ' + PRODUCTO[i] + '.');
          end
          else
            Anotar('No alcanza el oro para ' + PRODUCTO[i] + '.');
        end;
        fw_ui_tooltip(PRODUCTO[i] + #10 + 'Precio: ' + IntToStr(PRECIO[i]) + ' de oro');
        if i = 1 then fw_ui_columns(2);
      end;
      fw_ui_end();
    end;

    { Registro: se va al final con cada novedad }
    if verRegistro and not fw_ui_window_begin('Registro', 410, 180, 220) then verRegistro := False
    else if verRegistro then
    begin
      fw_ui_scroll_begin(90);
      for i := 0 to High(registro) do fw_ui_label(registro[i]);
      if registroNuevo then
      begin
        fw_ui_scroll_to_bottom();
        registroNuevo := False;
      end;
      fw_ui_scroll_end();
      fw_ui_end();
    end;

    { Opciones }
    if verOpciones and not fw_ui_window_begin('Opciones', 10, 240, 220) then verOpciones := False
    else if verOpciones then
    begin
      conMarco := fw_ui_checkbox('Marco de madera', conMarco);
      fw_ui_tooltip('Paneles y botones con imagenes nine-slice');
      volumen := fw_ui_slider('Volumen', volumen, 0, 1);
      fw_ui_end();
    end;

    { Barra de abajo: volver a abrir lo que se cerro }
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

    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
  end;

  fw_shutdown();
end.
