{ Ejemplo 26 - Numeros de dano e inventario con arrastrar y soltar (estilo Diablo)
   - Click sobre un esqueleto: le pegas. El dano sale flotando (fw_popup);
     los criticos salen grandes y amarillos. El arma equipada cambia el dano.
   - Al morir tira un objeto al piso: click para agarrarlo y llevalo a la
     mochila. Cada objeto ocupa su tamano en casillas (la espada 1x3).
   - Ranuras de equipo (arma, escudo, anillo, casco) que solo aceptan su tipo.
     Soltar sobre otro objeto los cambia. Soltar en el piso lo tira.
   - Click derecho en una pocion: te curas. Los esqueletos tambien pegan.
  Novedades: fw_popup_add/_ex/draw, fw_item_set_size/kind, fw_inv_create,
  fw_inv_set_layout/single/accept, fw_inv_add, fw_inv_update, fw_inv_draw,
  fw_inv_held/_x/_y, fw_inv_hold, fw_inv_release, fw_inv_hovered_item. }
program DanioEInventario;

uses SysUtils, Math, fw;

const
  { tipos (0..31) }
  K_VARIOS = 0; K_ARMA = 1; K_ESCUDO = 2; K_ANILLO = 3; K_CASCO = 4; K_POCION = 5;
  T_ESPADA = 0; T_HACHA = 1; T_ESCUDO = 2; T_POCION = 3; T_ANILLO = 4; T_CASCO = 5;
  NOMBRE: array[0..5] of String = ('Espada (6-10)', 'Hacha (9-16)', 'Escudo (-2 dano)', 'Pocion (+25 vida)', 'Anillo (+20% critico)', 'Casco (-1 dano)');
  COLS: array[0..5] of LongInt = (1, 2, 2, 1, 1, 2);
  FILAS: array[0..5] of LongInt = (3, 3, 2, 1, 1, 2);
  HOJA_X: array[0..5] of LongInt = (0, 16, 48, 80, 96, 112);
  CLASE: array[0..5] of LongInt = (K_ARMA, K_ARMA, K_ESCUDO, K_POCION, K_ANILLO, K_CASCO);
  TITULO: array[0..3] of String = ('Arma', 'Escudo', 'Anillo', 'Casco');
  ACEPTA: array[0..3] of LongInt = (K_ARMA, K_ESCUDO, K_ANILLO, K_CASCO);
  MAX_OBJ = 512;
  MAX_PISO = 64;

type
  TEsqueleto = record x, y, vida, muerto: Single; end;
  TEnElPiso = record id: LongInt; x, y: Single; end;

var
  tipoDe: array[0..MAX_OBJ - 1] of LongInt;       { cada objeto es un numero; aca su tipo }
  siguiente: LongInt = 1;
  iconos, hojaHeroe, hojaEsq: FwTexture;
  mochila: FwInventory;
  ranura: array[0..3] of FwInventory;
  esq: array[0..2] of TEsqueleto;
  piso: array[0..MAX_PISO - 1] of TEnElPiso;
  enPiso, i, j, arma, dano, bajoMouse, mano, encima, id: LongInt;
  vida, proximoGolpe, dt, mx, my, w, tx: Single;
  enPanel, hecho, critico, sobre: Boolean;
  tinte: FwColor;
  n: String;

function NuevoObjeto(tipo: LongInt): LongInt;
begin
  Result := siguiente mod MAX_OBJ;
  if Result = 0 then begin Inc(siguiente); Result := siguiente mod MAX_OBJ; end;
  Inc(siguiente);
  tipoDe[Result] := tipo;
  fw_item_set_size(Result, COLS[tipo], FILAS[tipo]);
  fw_item_set_kind(Result, CLASE[tipo]);
end;

{ Icono entrando en el rectangulo sin deformarse }
procedure Icono(obj: LongInt; x, y, w, h: Single);
var t: LongInt; sw, sh, s: Single;
begin
  t := tipoDe[obj];
  sw := COLS[t] * 16; sh := FILAS[t] * 16;
  s := Min(w / sw, h / sh);
  fw_draw_texture_ex(iconos, HOJA_X[t], 0, sw, sh, x + (w - sw * s) / 2, y + (h - sh * s) / 2, sw * s, sh * s, 0, 0, 0, FW_FLIP_NONE, FW_WHITE);
end;

function Equipado(r: FwInventory): LongInt;
var obj: LongInt;
begin
  obj := fw_inv_item(r, 0);
  if obj <> 0 then Result := tipoDe[obj] else Result := -1;
end;

procedure TirarAlPiso(obj: LongInt; x, y: Single);
begin
  if enPiso >= MAX_PISO then Exit;
  piso[enPiso].id := obj; piso[enPiso].x := x; piso[enPiso].y := y;
  Inc(enPiso);
end;

begin
  if not fw_init('26 - Dano e inventario', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX);
  iconos := fw_texture_load('assets/objetos.png');
  hojaHeroe := fw_texture_load('assets/heroe.png');
  hojaEsq := fw_texture_load('assets/esqueleto.png');
  if (iconos = FW_NONE) or (hojaHeroe = FW_NONE) or (hojaEsq = FW_NONE) then
  begin
    WriteLn('Faltan imagenes: ', fw_last_error());
    fw_shutdown();
    Halt(1);
  end;

  mochila := fw_inv_create(10, 6);
  fw_inv_set_layout(mochila, 270, 140, 20);
  for i := 0 to 3 do
  begin
    ranura[i] := fw_inv_create(1, 1);
    fw_inv_set_layout(ranura[i], 272 + i * 52, 40, 40);
    fw_inv_set_single(ranura[i], True);                 { un objeto, de cualquier tamano }
    fw_inv_set_accept(ranura[i], 1 shl ACEPTA[i]);
  end;
  fw_inv_add(ranura[0], NuevoObjeto(T_ESPADA));
  fw_inv_add(mochila, NuevoObjeto(T_POCION));
  fw_inv_add(mochila, NuevoObjeto(T_POCION));
  fw_inv_add(mochila, NuevoObjeto(T_ESCUDO));

  for i := 0 to 2 do
  begin
    esq[i].x := 50 + i * 75; esq[i].y := 100 - 20 * Ord(i = 1);
    esq[i].vida := 40; esq[i].muerto := 0;
  end;
  enPiso := 0;
  vida := 100; proximoGolpe := 2;

  while fw_frame() do
  begin
    dt := fw_delta(); mx := fw_mouse_x(); my := fw_mouse_y();
    enPanel := mx >= 260;

    { Inventario: agarrar, soltar, cambiar }
    fw_inv_update(mochila);
    for i := 0 to 3 do fw_inv_update(ranura[i]);
    bajoMouse := fw_inv_hovered_item(mochila);
    if fw_was_mouse_pressed(FW_MOUSE_RIGHT) and (bajoMouse <> 0) and (tipoDe[bajoMouse] = T_POCION) then
    begin
      fw_inv_remove(mochila, bajoMouse);
      vida := Min(100, vida + 25);
      fw_popup_add(125, 190, '+25', fw_rgb(90, 230, 110));
    end;

    if not enPanel and fw_was_mouse_pressed(FW_MOUSE_LEFT) then
    begin
      if fw_inv_held() <> 0 then                          { tirarlo al piso }
      begin
        if enPiso < MAX_PISO then TirarAlPiso(fw_inv_release(), mx, my) else fw_inv_return_held();
      end
      else
      begin
        hecho := False;
        for i := enPiso - 1 downto 0 do                   { levantar del piso }
          if not hecho and (fw_distance(mx, my, piso[i].x, piso[i].y) < 12) then
          begin
            fw_inv_hold(piso[i].id);
            Dec(enPiso);
            piso[i] := piso[enPiso];
            hecho := True;
          end;
        for i := 0 to 2 do                                { pegar }
          with esq[i] do
          begin
            if hecho or (muerto > 0) or (fw_distance(mx, my, x, y - 24) > 22) then Continue;
            arma := Equipado(ranura[0]);
            if arma = T_HACHA then dano := fw_random_int(9, 16)
            else if arma = T_ESPADA then dano := fw_random_int(6, 10)
            else dano := fw_random_int(1, 3);
            critico := fw_random_float(0, 1) < IfThen(Equipado(ranura[2]) = T_ANILLO, 0.35, 0.15);
            if critico then
            begin
              dano := dano * 2;
              fw_popup_add_ex(x, y - 40, IntToStr(dano) + '!', FW_YELLOW, 2);
            end
            else
              fw_popup_add(x, y - 40, IntToStr(dano), FW_WHITE);
            vida := vida - dano;
            if vida <= 0 then
            begin
              muerto := 3;
              TirarAlPiso(NuevoObjeto(fw_random_int(0, 5)), x, y - 6);
            end;
            hecho := True;
          end;
      end;
    end;

    { Los esqueletos pegan de vez en cuando }
    proximoGolpe := proximoGolpe - dt;
    if proximoGolpe <= 0 then
    begin
      proximoGolpe := fw_random_float(1.2, 2.5);
      if esq[fw_random_int(0, 2)].muerto <= 0 then
      begin
        dano := fw_random_int(3, 7);
        if Equipado(ranura[1]) = T_ESCUDO then dano := dano - 2;
        if Equipado(ranura[3]) = T_CASCO then dano := dano - 1;
        if dano < 1 then dano := 1;
        vida := vida - dano;
        fw_popup_add(125, 190, '-' + IntToStr(dano), FW_RED);
        if vida <= 0 then
        begin
          vida := 100;
          fw_popup_add_ex(125, 170, 'De nuevo!', fw_rgb(150, 200, 255), 2);
        end;
      end;
    end;
    for i := 0 to 2 do
      if esq[i].muerto > 0 then
      begin
        esq[i].muerto := esq[i].muerto - dt;
        if esq[i].muerto <= 0 then esq[i].vida := 40;     { vuelve }
      end;

    { --- Dibujo --- }
    fw_clear(fw_rgb(70, 88, 60));
    for i := 0 to enPiso - 1 do
    begin
      fw_fill_circle(piso[i].x, piso[i].y + 6, 9, fw_rgba(0, 0, 0, 60));
      Icono(piso[i].id, piso[i].x - 10, piso[i].y - 12, 20, 20);
    end;
    for i := 0 to 2 do
      with esq[i] do
      begin
        if muerto > 0 then Continue;
        sobre := not enPanel and (fw_distance(mx, my, x, y - 24) <= 22);
        if sobre then tinte := fw_rgb(255, 200, 200) else tinte := FW_WHITE;
        fw_draw_texture_ex(hojaEsq, 0, 0, 24, 32, x - 24, y - 58, 48, 64, 0, 0, 0, FW_FLIP_NONE, tinte);
        fw_fill_rect(x - 15, y + 8, 30, 3, fw_rgb(60, 20, 20));
        fw_fill_rect(x - 15, y + 8, 30 * vida / 40, 3, FW_RED);
      end;
    fw_draw_texture_ex(hojaHeroe, 0, 4 * 32, 24, 32, 101, 172, 48, 64, 0, 0, 0, FW_FLIP_NONE, FW_WHITE);  { mirando al norte }
    fw_fill_rect(10, 255, 100, 8, fw_rgb(60, 20, 20));
    fw_fill_rect(10, 255, vida, 8, FW_RED);
    fw_draw_debug_text('Vida', 114, 255, FW_WHITE);
    fw_popup_draw();

    { Panel }
    fw_fill_rect(260, 0, 220, 270, fw_rgb(40, 34, 46));
    fw_draw_debug_text('Equipo', 270, 10, FW_WHITE);
    for i := 0 to 3 do
    begin
      fw_inv_draw(ranura[i]);
      fw_draw_debug_text(TITULO[i], 292 + i * 52 - fw_text_width(FW_NONE, TITULO[i]) / 2, 86, fw_rgb(170, 160, 180));
      id := fw_inv_item(ranura[i], 0);
      if id <> 0 then Icono(id, fw_inv_item_x(ranura[i], id) + 3, fw_inv_item_y(ranura[i], id) + 3, 34, 34);
    end;
    fw_draw_debug_text('Mochila', 270, 124, FW_WHITE);
    fw_inv_draw(mochila);
    for i := 0 to fw_inv_count(mochila) - 1 do
    begin
      id := fw_inv_item(mochila, i);
      Icono(id, fw_inv_item_x(mochila, id), fw_inv_item_y(mochila, id), fw_inv_item_w(mochila, id), fw_inv_item_h(mochila, id));
    end;

    { Lo que esta en la mano, y el nombre de lo que esta bajo el mouse }
    mano := fw_inv_held();
    if mano <> 0 then Icono(mano, fw_inv_held_x(), fw_inv_held_y(), COLS[tipoDe[mano]] * 20, FILAS[tipoDe[mano]] * 20);
    encima := bajoMouse;
    for j := 0 to 3 do
      if encima = 0 then encima := fw_inv_hovered_item(ranura[j]);
    if (encima <> 0) and (mano = 0) then
    begin
      n := NOMBRE[tipoDe[encima]];
      w := fw_text_width(FW_NONE, n) + 6;
      tx := Min(mx + 8, 480 - w);
      fw_fill_rect(tx, my + 10, w, 12, fw_rgba(0, 0, 0, 200));
      fw_draw_debug_text(n, tx + 3, my + 12, FW_YELLOW);
    end;
    fw_draw_debug_text('Click: pegar / agarrar', 4, 4, fw_rgb(220, 230, 210));
    fw_draw_debug_text('Der: tomar pocion', 4, 14, fw_rgb(220, 230, 210));
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
  end;

  fw_shutdown();
end.
