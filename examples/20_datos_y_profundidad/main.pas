{ Ejemplo 20 - Datos (JSON) y orden por profundidad

  Un personaje camina por un pueblo con arboles y casas y junta monedas.

    Flechas / WASD   caminar
    F5               guardar la partida (posicion, monedas, tiempo)
    F9               cargar la partida guardada
    R                recargar assets/mundo.json sin cerrar el juego

  El mundo (arboles, casas, monedas) sale de assets/mundo.json: se edita a
  mano y R lo recarga (contenido por datos). La partida es otro .json, en la
  carpeta del usuario. Entre los arboles, el personaje pasa por delante o
  por detras segun donde tiene los pies: fw_sort_depth(y de los pies).

  Novedades: fw_data_* y fw_sort_begin / fw_sort_depth / fw_sort_end. }
program DatosYProfundidad;

uses SysUtils, fw;

const
  MAX_MONEDAS = 32;
  ANCHO_MUNDO = 640;
  ALTO_MUNDO  = 360;
  VELOCIDAD   = 80;        { pixeles por segundo }
  ALCANCE     = 10;        { pixeles: mas cerca, la moneda se junta }

var
  mundo: FwData;                           { lo que se leyo de mundo.json }
  archivoPartida: String;
  jugadorX, jugadorY: Single;              { los pies del personaje }
  tiempo: Single = 0;                      { segundos jugados }
  juntada: array[0..MAX_MONEDAS - 1] of Boolean;   { por numero de moneda }
  mensaje: String = '';
  segundosMensaje: Single = 0;             { cuanto mas se ve el mensaje }
  dt: Single;
  monedas: LongInt;

{ Un numero de un elemento de una lista: Campo(mundo, 'casas', 2, 'x') lee "casas[2].x". }
function Campo(datos: FwData; const lista: String; i: LongInt; const nombre: String): Single;
begin
  Result := fw_data_get_number(datos, Format('%s[%d].%s', [lista, i, nombre]), 0);
end;

procedure MostrarMensaje(const texto: String; segundos: Single);
begin
  mensaje := texto;
  segundosMensaje := segundos;
end;

procedure PrepararTeclas;
begin
  fw_action_bind_key('izquierda', FW_KEY_LEFT);
  fw_action_bind_key('izquierda', FW_KEY_A);
  fw_action_bind_key('derecha', FW_KEY_RIGHT);
  fw_action_bind_key('derecha', FW_KEY_D);
  fw_action_bind_key('arriba', FW_KEY_UP);
  fw_action_bind_key('arriba', FW_KEY_W);
  fw_action_bind_key('abajo', FW_KEY_DOWN);
  fw_action_bind_key('abajo', FW_KEY_S);
end;

{ Cuantas monedas hay en el mundo (las que entran en la lista). }
function ContarMonedas: LongInt;
begin
  Result := fw_data_count(mundo, 'monedas');
  if Result > MAX_MONEDAS then
    Result := MAX_MONEDAS;
end;

procedure MoverJugador(dt: Single);
var avance, direccionX, direccionY: Single;
begin
  avance := VELOCIDAD * dt;
  direccionX := fw_action_axis('izquierda', 'derecha');    { -1, 0 o 1 }
  direccionY := fw_action_axis('arriba', 'abajo');
  jugadorX := fw_clamp(jugadorX + direccionX * avance, 5, ANCHO_MUNDO - 5);
  jugadorY := fw_clamp(jugadorY + direccionY * avance, 16, ALTO_MUNDO - 5);
end;

procedure JuntarMonedas(monedas: LongInt);
var
  i: LongInt;
  x, y: Single;
begin
  for i := 0 to monedas - 1 do
  begin
    x := Campo(mundo, 'monedas', i, 'x');
    y := Campo(mundo, 'monedas', i, 'y');
    if (not juntada[i]) and (fw_distance(jugadorX, jugadorY, x, y) < ALCANCE) then
      juntada[i] := True;
  end;
end;

{ La partida es un objeto JSON armado con caminos ("jugador.x", ...). }
procedure GuardarPartida(monedas: LongInt);
var
  partida: FwData;
  i: LongInt;
begin
  partida := fw_data_create();
  fw_data_set_number(partida, 'jugador.x', jugadorX);
  fw_data_set_number(partida, 'jugador.y', jugadorY);
  fw_data_set_number(partida, 'tiempo', tiempo);
  fw_data_set_list(partida, 'monedas_juntadas');
  for i := 0 to monedas - 1 do
    if juntada[i] then
      fw_data_set_number(partida, 'monedas_juntadas[]', i);   { [] = agregar al final }

  if fw_data_save(partida, archivoPartida) then
    MostrarMensaje('Partida guardada', 2)
  else
    MostrarMensaje('No se pudo guardar', 2);
  fw_data_free(partida);
end;

procedure CargarPartida;
var
  partida: FwData;
  i, juntadas, moneda: LongInt;
begin
  partida := fw_data_load(archivoPartida);
  if partida = FW_NONE then
  begin
    MostrarMensaje('Todavia no hay partida guardada', 2);
    Exit;
  end;
  jugadorX := fw_data_get_number(partida, 'jugador.x', jugadorX);
  jugadorY := fw_data_get_number(partida, 'jugador.y', jugadorY);
  tiempo := fw_data_get_number(partida, 'tiempo', 0);

  for i := 0 to MAX_MONEDAS - 1 do
    juntada[i] := False;
  juntadas := fw_data_count(partida, 'monedas_juntadas');
  for i := 0 to juntadas - 1 do
  begin
    moneda := Round(fw_data_get_number(partida, Format('monedas_juntadas[%d]', [i]), -1));
    if (moneda >= 0) and (moneda < MAX_MONEDAS) then
      juntada[moneda] := True;
  end;
  fw_data_free(partida);
  MostrarMensaje('Partida cargada', 2);
end;

{ Si el archivo tiene un error, sigue el mundo de antes. }
procedure RecargarMundo;
var nuevo: FwData;
begin
  nuevo := fw_data_load('assets/mundo.json');
  if nuevo <> FW_NONE then
  begin
    fw_data_free(mundo);
    mundo := nuevo;
    MostrarMensaje('mundo.json recargado', 3);
  end
  else
    MostrarMensaje(Copy(fw_last_error(), 1, 100), 3);   { el error, hasta 100 letras }
end;

{ Con un nombre que no conoce, la casa queda gris. }
function ColorDe(const nombre: String): FwColor;
begin
  if nombre = 'rojo' then
    Result := fw_rgb(170, 70, 60)
  else if nombre = 'azul' then
    Result := fw_rgb(70, 100, 170)
  else
    Result := fw_rgb(150, 150, 150);
end;

procedure DibujarCasas;
var
  i: LongInt;
  x, y, ancho, alto: Single;
  color: FwColor;
begin
  for i := 0 to fw_data_count(mundo, 'casas') - 1 do
  begin
    x := Campo(mundo, 'casas', i, 'x');
    y := Campo(mundo, 'casas', i, 'y');
    ancho := Campo(mundo, 'casas', i, 'w');
    alto := Campo(mundo, 'casas', i, 'h');
    color := ColorDe(fw_data_get_text(mundo, Format('casas[%d].color', [i]), ''));

    fw_sort_depth(y + alto);                               { la base de la casa }
    fw_fill_rect(x, y, ancho, alto, color);
    fw_fill_triangle(x - 4, y, x + ancho / 2, y - 18, x + ancho + 4, y, fw_rgb(90, 50, 40));
    fw_fill_rect(x + ancho / 2 - 5, y + alto - 14, 10, 14, fw_rgb(60, 40, 30));   { puerta }
  end;
end;

procedure DibujarArbol(x, y: Single);
begin
  fw_fill_rect(x - 2, y - 14, 4, 14, fw_rgb(100, 70, 40));
  fw_fill_circle(x, y - 22, 12, fw_rgb(40, 120, 60));
  fw_fill_circle(x - 4, y - 25, 6, fw_rgb(60, 150, 80));
end;

procedure DibujarArboles;
var
  i: LongInt;
  x, y: Single;
begin
  for i := 0 to fw_data_count(mundo, 'arboles') - 1 do
  begin
    x := Campo(mundo, 'arboles', i, 'x');
    y := Campo(mundo, 'arboles', i, 'y');
    fw_sort_depth(y);                                      { los pies del arbol }
    DibujarArbol(x, y);
  end;
end;

procedure DibujarMonedas(monedas: LongInt);
var
  i: LongInt;
  x, y: Single;
begin
  for i := 0 to monedas - 1 do
  begin
    if juntada[i] then Continue;
    x := Campo(mundo, 'monedas', i, 'x');
    y := Campo(mundo, 'monedas', i, 'y');
    fw_sort_depth(y);
    fw_fill_circle(x, y - 3, 3, fw_rgb(250, 210, 60));
  end;
end;

procedure DibujarJugador;
begin
  fw_sort_depth(jugadorY);                                 { los pies del personaje }
  fw_fill_rect(jugadorX - 5, jugadorY - 14, 10, 14, fw_rgb(60, 80, 200));
  fw_fill_circle(jugadorX, jugadorY - 17, 4, fw_rgb(240, 200, 160));
end;

procedure DibujarInterfaz(monedas: LongInt);
var i, juntadas: LongInt;
begin
  juntadas := 0;
  for i := 0 to monedas - 1 do
    if juntada[i] then
      Inc(juntadas);
  fw_draw_debug_text(Format('Monedas %d/%d   %.0f s', [juntadas, monedas, tiempo]), 4, 4, FW_WHITE);
  fw_draw_debug_text('F5 guardar  F9 cargar  R recargar mundo', 4, 170, fw_rgb(230, 240, 220));
  if segundosMensaje > 0 then
    fw_draw_debug_text(mensaje, 4, 16, FW_YELLOW);
end;

begin
  if not fw_init('20 - Datos y profundidad', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX);
  fw_set_clear_color(fw_rgb(90, 140, 70));

  mundo := fw_data_load('assets/mundo.json');
  if mundo = FW_NONE then
  begin
    WriteLn(fw_last_error());
    fw_shutdown();
    Halt(1);
  end;
  archivoPartida := fw_save_path('fw-ejemplos', '20_datos') + 'partida.json';
  jugadorX := fw_data_get_number(mundo, 'inicio.x', 100);
  jugadorY := fw_data_get_number(mundo, 'inicio.y', 100);
  FillChar(juntada, SizeOf(juntada), 0);

  PrepararTeclas;
  fw_camera_set_bounds(0, 0, ANCHO_MUNDO, ALTO_MUNDO);

  while fw_frame() do
  begin
    dt := fw_delta();
    tiempo := tiempo + dt;
    segundosMensaje := segundosMensaje - dt;

    { logica }
    MoverJugador(dt);
    monedas := ContarMonedas;
    JuntarMonedas(monedas);

    { entrada }
    if fw_was_key_pressed(FW_KEY_F5) then GuardarPartida(monedas);
    if fw_was_key_pressed(FW_KEY_F9) then CargarPartida;
    if fw_was_key_pressed(FW_KEY_R) then RecargarMundo;

    { dibujo: lo de aca adentro se ordena por profundidad }
    fw_camera_follow(jugadorX, jugadorY, 6);
    fw_sort_begin();
    DibujarCasas;
    DibujarArboles;
    DibujarMonedas(monedas);
    DibujarJugador;
    fw_sort_end();

    { interfaz, en coordenadas de pantalla }
    fw_camera_reset();
    DibujarInterfaz(monedas);
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
  end;

  fw_shutdown();
end.
