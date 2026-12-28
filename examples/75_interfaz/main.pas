{ Ejemplo 75 - Interfaz: texto con formato, arrastrar y soltar y layout
  
  La mochila del caballero. Los objetos se arrastran a la barra rapida de
  abajo; los de la barra se cambian de lugar arrastrandolos y se sacan
  soltandolos afuera. Un click elige un objeto y el panel de la derecha
  escribe su descripcion de a poco, con colores, negrita, iconos y letras
  que ondulan o tiemblan; el cartel del mouse tambien tiene formato.
  Todo se acomoda con recortes y anclas: Tab cambia el tamano de la
  pantalla y la interfaz se reacomoda sola.
  
    Mouse: arrastrar, click elige      Tab  otro tamano      Esc  salir
  
  Novedades: fw_rich_set_icon, fw_rich_draw, fw_rich_draw_partial,
  fw_rich_length, fw_layout_screen, fw_layout_cut_top, fw_layout_cut_bottom,
  fw_layout_cut_right, fw_layout_rest, fw_layout_inset, fw_layout_grid,
  fw_layout_anchor, fw_layout_use, fw_layout_push, fw_layout_pop,
  fw_layout_x/y/w/h, fw_drag_source, fw_drag_over, fw_drag_drop,
  fw_drag_missed, fw_drag_active, fw_drag_kind, fw_drag_value, fw_drag_x/y,
  y fw_tooltip con formato. }
program Interfaz;

uses SysUtils, fw;

const
  OBJETOS = 6;
  CASILLAS = 6;
  VACIA = -1;
  DE_MOCHILA = 1;             { tipos de lo que se arrastra }
  DE_BARRA = 2;
  LETRAS_POR_CUADRO = 2;

  ANCHOS: array[0..2] of LongInt = (480, 400, 560);
  ALTOS: array[0..2] of LongInt = (270, 300, 240);

type
  Objeto = record
    icono: PChar;             { nombre para [i=...] }
    hojaX, hojaY, hojaW, hojaH: Single;
    cartel: PChar;            { lo que dice el cartel del mouse }
    descripcion: PChar;
  end;

const
  OBJETOS_MOCHILA: array[0..OBJETOS - 1] of Objeto = (
    (icono: 'espada'; hojaX: 0; hojaY: 0; hojaW: 16; hojaH: 48;
     cartel: '[c=oro]Espada larga[/c]  danio [c=rojo]8-12[/c]';
     descripcion: '[c=oro][b]Espada larga[/b][/c] [i=espada]'#10'Danio [c=rojo]8-12[/c], ' +
                  'rapida.'#10'La uso el capitan de la guardia. [wave]Todavia tiene filo.[/wave]'),
    (icono: 'hacha'; hojaX: 16; hojaY: 0; hojaW: 32; hojaH: 48;
     cartel: '[c=oro]Hacha de leniador[/c]  danio [c=rojo]14-20[/c]';
     descripcion: '[c=oro][b]Hacha de leniador[/b][/c] [i=hacha]'#10'Danio [c=rojo]14-20[/c], ' +
                  '[c=gris]lenta[/c].'#10'Pesa como un cerdo y corta como dos.'),
    (icono: 'escudo'; hojaX: 48; hojaY: 0; hojaW: 32; hojaH: 32;
     cartel: '[c=azul]Escudo redondo[/c]  defensa [c=azul]+6[/c]';
     descripcion: '[c=azul][b]Escudo redondo[/b][/c] [i=escudo]'#10'Defensa [c=azul]+6[/c].' +
                  #10'[shake]Tiene una abolladura enorme.[/shake]'),
    (icono: 'pocion'; hojaX: 80; hojaY: 0; hojaW: 16; hojaH: 16;
     cartel: '[c=rojo]Pocion roja[/c]  cura [c=verde]40[/c]';
     descripcion: '[c=rojo][b]Pocion roja[/b][/c] [i=pocion]'#10'Cura [c=verde]40[/c] de ' +
                  'vida.'#10'[c=gris]Se bebe de un trago. Sabe a hierro.[/c]'),
    (icono: 'anillo'; hojaX: 96; hojaY: 0; hojaW: 16; hojaH: 16;
     cartel: '[c=violeta]Anillo de las ahogadas[/c]';
     descripcion: '[c=violeta][b]Anillo de las ahogadas[/b][/c] [i=anillo]'#10'Respirar ' +
                  'bajo el agua [c=amarillo]30 s[/c].'#10'[wave]Esta frio, aunque haga ' +
                  'calor.[/wave]'),
    (icono: 'casco'; hojaX: 112; hojaY: 0; hojaW: 32; hojaH: 32;
     cartel: '[c=gris]Yelmo cerrado[/c]  defensa [c=azul]+3[/c]';
     descripcion: '[c=gris][b]Yelmo cerrado[/b][/c] [i=casco]'#10'Defensa [c=azul]+3[/c], ' +
                  'vision [c=rojo]-20%[/c].'#10'Se escucha el propio aliento.')
  );

var
  objetosHoja: FwTexture;
  barra: array[0..CASILLAS - 1] of LongInt = (VACIA, VACIA, VACIA, VACIA, VACIA, VACIA);
  elegido: LongInt = 0;
  letras: LongInt = 0;        { maquina de escribir del panel }
  tamano: LongInt = 0;
  i: LongInt;

procedure DibujarObjeto(cual: LongInt; x, y, w, h: Single);
var
  escala, ancho, alto, izquierda, arriba: Single;
begin
  with OBJETOS_MOCHILA[cual] do
  begin
    escala := (h - 6) / hojaH;
    ancho := hojaW * escala;
    alto := hojaH * escala;
    izquierda := x + (w - ancho) / 2;
    arriba := y + (h - alto) / 2;
    fw_draw_texture_ex(objetosHoja, hojaX, hojaY, hojaW, hojaH, izquierda, arriba, ancho, alto,
                       0, 0, 0, FW_FLIP_NONE, FW_WHITE);
  end;
end;

procedure Elegir(cual: LongInt);
begin
  elegido := cual;
  letras := 0;
end;

procedure Caja(x, y, w, h: Single; resaltada: Boolean);
var
  fondo: FwColor;
begin
  fondo := fw_rgb(34, 30, 36);
  if resaltada then
    fondo := fw_rgb(70, 60, 40);
  fw_fill_rect(x + 2, y + 2, w - 4, h - 4, fondo);
  fw_draw_rect(x + 2, y + 2, w - 4, h - 4, fw_rgb(90, 80, 70));
end;

procedure BarraDeArriba;
begin
  fw_layout_cut_top(18);
  fw_fill_rect(fw_layout_x(), fw_layout_y(), fw_layout_w(), fw_layout_h(), fw_rgb(20, 16, 20));
  fw_rich_draw(0, '[c=oro]Mochila[/c] del [b]caballero[/b]  -  arrastrar a la barra',
               fw_layout_x() + 6, fw_layout_y() + 5, 0, FW_ALIGN_LEFT, FW_WHITE);
end;

procedure PanelDeDetalle;
var
  texto: PChar;
begin
  fw_layout_cut_right(170);
  fw_layout_push();
  fw_layout_use();
  fw_fill_rect(fw_layout_x(), fw_layout_y(), fw_layout_w(), fw_layout_h(), fw_rgb(24, 20, 26));
  fw_layout_inset(8);
  fw_layout_rest();
  texto := OBJETOS_MOCHILA[elegido].descripcion;
  fw_rich_draw_partial(0, texto, fw_layout_x(), fw_layout_y(), fw_layout_w(),
                       FW_ALIGN_LEFT, fw_rgb(210, 200, 190), letras);
  if letras < fw_rich_length(texto) then
    letras := letras + LETRAS_POR_CUADRO;
  fw_layout_pop();
end;

{ Algo se solto sobre la casilla k: de la mochila se copia; de la barra, se cambian }
procedure SoltarEn(k: LongInt);
var
  otra, guardado: LongInt;
begin
  if fw_drag_kind() = DE_MOCHILA then
  begin
    barra[k] := fw_drag_value();
    Exit;
  end;
  otra := fw_drag_value();
  guardado := barra[k];
  barra[k] := barra[otra];
  barra[otra] := guardado;
end;

procedure BarraRapida;
var
  k: LongInt;
  x, y, w, h: Single;
  arrastrada: Boolean;
begin
  fw_layout_cut_bottom(44);
  fw_fill_rect(fw_layout_x(), fw_layout_y(), fw_layout_w(), fw_layout_h(), fw_rgb(18, 14, 18));
  fw_layout_push();
  fw_layout_use();
  fw_layout_anchor(FW_ANCHOR_CENTER, CASILLAS * 40, 40, 0);
  fw_layout_use();
  for k := 0 to CASILLAS - 1 do
  begin
    fw_layout_grid(CASILLAS, 1, k);
    x := fw_layout_x();
    y := fw_layout_y();
    w := fw_layout_w();
    h := fw_layout_h();
    Caja(x, y, w, h, fw_drag_over(x, y, w, h));
    arrastrada := fw_drag_active() and (fw_drag_kind() = DE_BARRA) and (fw_drag_value() = k);
    if (barra[k] <> VACIA) and not arrastrada then
      DibujarObjeto(barra[k], x, y, w, h);
    if (barra[k] <> VACIA) and fw_drag_source(x, y, w, h, DE_BARRA, k) then
      Elegir(barra[k]);
    if fw_drag_drop(x, y, w, h) then
      SoltarEn(k);
  end;
  fw_layout_pop();
end;

procedure Mochila;
var
  k: LongInt;
  x, y, w, h: Single;
begin
  fw_layout_rest();
  fw_layout_inset(6);
  for k := 0 to OBJETOS - 1 do
  begin
    fw_layout_grid(3, 2, k);
    x := fw_layout_x();
    y := fw_layout_y();
    w := fw_layout_w();
    h := fw_layout_h();
    Caja(x, y, w, h, k = elegido);
    DibujarObjeto(k, x, y, w, h);
    if fw_drag_source(x, y, w, h, DE_MOCHILA, k) then
      Elegir(k);
    if fw_layout_hovered() and not fw_drag_active() then
      fw_tooltip(OBJETOS_MOCHILA[k].cartel);
  end;
end;

{ Lo que se lleva va arriba de todo; si se suelta en ningun lado, sale de la barra }
procedure LoQueSeArrastra;
begin
  if fw_drag_active() and (fw_drag_kind() = DE_MOCHILA) then
    DibujarObjeto(fw_drag_value(), fw_drag_x(), fw_drag_y(), 40, 40);
  if fw_drag_active() and (fw_drag_kind() = DE_BARRA) then
    DibujarObjeto(barra[fw_drag_value()], fw_drag_x(), fw_drag_y(), 40, 40);
  if fw_drag_missed() and (fw_drag_kind() = DE_BARRA) then
    barra[fw_drag_value()] := VACIA;
end;

begin
  if not fw_init('75 - Interfaz', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(ANCHOS[0], ALTOS[0], FW_SCALE_PIXEL);
  objetosHoja := fw_texture_load('assets/objetos.png');
  for i := 0 to OBJETOS - 1 do
    with OBJETOS_MOCHILA[i] do
      fw_rich_set_icon(icono, objetosHoja, hojaX, hojaY, hojaW, hojaH);

  while fw_frame() do
  begin
    if fw_was_key_pressed(FW_KEY_ESCAPE) then
      fw_quit();
    if fw_was_key_pressed(FW_KEY_TAB) then
    begin
      tamano := (tamano + 1) mod 3;
      fw_set_logical_size(ANCHOS[tamano], ALTOS[tamano], FW_SCALE_PIXEL);
    end;
    fw_clear(fw_rgb(12, 10, 14));
    fw_layout_screen();
    BarraDeArriba;
    BarraRapida;
    PanelDeDetalle;
    Mochila;
    LoQueSeArrastra;
  end;

  fw_shutdown();
end.
