{ Ejemplo 20 - Datos (JSON) y orden por profundidad
   - El mundo (arboles, casas, monedas) sale de assets/mundo.json: se edita
     a mano y R lo recarga sin cerrar el juego (contenido por datos).
   - F5 guarda la partida y F9 la carga (posicion, monedas, tiempo) en un
     .json en la carpeta del usuario.
   - Caminando entre los arboles, el personaje pasa por delante o por detras
     segun donde tiene los pies: fw_sort_depth(y de los pies).
  Novedades: fw_data_* y fw_sort_begin / fw_sort_depth / fw_sort_end. }
program DatosYProfundidad;

uses SysUtils, fw;

const
  MAX_MONEDAS = 32;

var
  mundo, p, nuevo: FwData;
  juntada: array[0..MAX_MONEDAS - 1] of Boolean;
  partida, mensaje, c, color: String;
  x, y, tiempo, aviso, dt, mx, my, ax, ay, cx, cy, cw, ch: Single;
  total, i, k, n: LongInt;

function Num(d: FwData; const camino: String): Single;
begin
  Result := fw_data_get_number(d, camino, 0);
end;

procedure DibujarArbol(x, y: Single);
begin
  fw_fill_rect(x - 2, y - 14, 4, 14, fw_rgb(100, 70, 40));
  fw_fill_circle(x, y - 22, 12, fw_rgb(40, 120, 60));
  fw_fill_circle(x - 4, y - 25, 6, fw_rgb(60, 150, 80));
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
  partida := fw_save_path('fw-ejemplos', '20_datos') + 'partida.json';
  x := Num(mundo, 'inicio.x'); y := Num(mundo, 'inicio.y');
  tiempo := 0; aviso := 0; mensaje := '';
  for i := 0 to MAX_MONEDAS - 1 do juntada[i] := False;

  fw_action_bind_key('izq', FW_KEY_LEFT);  fw_action_bind_key('izq', FW_KEY_A);
  fw_action_bind_key('der', FW_KEY_RIGHT); fw_action_bind_key('der', FW_KEY_D);
  fw_action_bind_key('arr', FW_KEY_UP);    fw_action_bind_key('arr', FW_KEY_W);
  fw_action_bind_key('aba', FW_KEY_DOWN);  fw_action_bind_key('aba', FW_KEY_S);
  fw_camera_set_bounds(0, 0, 640, 360);

  while fw_frame() do
  begin
    dt := fw_delta();
    tiempo := tiempo + dt; aviso := aviso - dt;
    x := fw_clamp(x + fw_action_axis('izq', 'der') * 80 * dt, 5, 635);
    y := fw_clamp(y + fw_action_axis('arr', 'aba') * 80 * dt, 16, 355);
    total := fw_data_count(mundo, 'monedas');
    if total > MAX_MONEDAS then total := MAX_MONEDAS;
    for i := 0 to total - 1 do
    begin
      mx := Num(mundo, Format('monedas[%d].x', [i])); my := Num(mundo, Format('monedas[%d].y', [i]));
      if (not juntada[i]) and (fw_distance(x, y, mx, my) < 10) then juntada[i] := True;
    end;

    { Guardar: un objeto JSON armado con caminos }
    if fw_was_key_pressed(FW_KEY_F5) then
    begin
      p := fw_data_create();
      fw_data_set_number(p, 'jugador.x', x);
      fw_data_set_number(p, 'jugador.y', y);
      fw_data_set_number(p, 'tiempo', tiempo);
      fw_data_set_list(p, 'monedas_juntadas');
      for i := 0 to total - 1 do
        if juntada[i] then fw_data_set_number(p, 'monedas_juntadas[]', i);
      if fw_data_save(p, partida) then mensaje := 'Partida guardada' else mensaje := 'No se pudo guardar';
      fw_data_free(p);
      aviso := 2;
    end;
    { Cargar }
    if fw_was_key_pressed(FW_KEY_F9) then
    begin
      p := fw_data_load(partida);
      if p <> FW_NONE then
      begin
        x := fw_data_get_number(p, 'jugador.x', x);
        y := fw_data_get_number(p, 'jugador.y', y);
        tiempo := fw_data_get_number(p, 'tiempo', 0);
        for i := 0 to MAX_MONEDAS - 1 do juntada[i] := False;
        for i := 0 to fw_data_count(p, 'monedas_juntadas') - 1 do
        begin
          k := Round(fw_data_get_number(p, Format('monedas_juntadas[%d]', [i]), -1));
          if (k >= 0) and (k < MAX_MONEDAS) then juntada[k] := True;
        end;
        fw_data_free(p);
        mensaje := 'Partida cargada';
      end
      else
        mensaje := 'Todavia no hay partida guardada';
      aviso := 2;
    end;
    { Recargar el contenido }
    if fw_was_key_pressed(FW_KEY_R) then
    begin
      nuevo := fw_data_load('assets/mundo.json');
      if nuevo <> FW_NONE then
      begin
        fw_data_free(mundo); mundo := nuevo; mensaje := 'mundo.json recargado';
      end
      else
        mensaje := Copy(fw_last_error(), 1, 100);
      aviso := 3;
    end;

    fw_camera_follow(x, y, 6);
    fw_sort_begin();                            { todo lo de aca se ordena por profundidad }
    for i := 0 to fw_data_count(mundo, 'casas') - 1 do
    begin
      c := Format('casas[%d]', [i]);
      cx := Num(mundo, c + '.x'); cy := Num(mundo, c + '.y');
      cw := Num(mundo, c + '.w'); ch := Num(mundo, c + '.h');
      color := fw_data_get_text(mundo, c + '.color', '');
      fw_sort_depth(cy + ch);                   { la base de la casa }
      if color = 'rojo' then fw_fill_rect(cx, cy, cw, ch, fw_rgb(170, 70, 60))
      else if color = 'azul' then fw_fill_rect(cx, cy, cw, ch, fw_rgb(70, 100, 170))
      else fw_fill_rect(cx, cy, cw, ch, fw_rgb(150, 150, 150));
      fw_fill_triangle(cx - 4, cy, cx + cw / 2, cy - 18, cx + cw + 4, cy, fw_rgb(90, 50, 40));
      fw_fill_rect(cx + cw / 2 - 5, cy + ch - 14, 10, 14, fw_rgb(60, 40, 30));
    end;
    for i := 0 to fw_data_count(mundo, 'arboles') - 1 do
    begin
      ax := Num(mundo, Format('arboles[%d].x', [i])); ay := Num(mundo, Format('arboles[%d].y', [i]));
      fw_sort_depth(ay);                        { los pies del arbol }
      DibujarArbol(ax, ay);
    end;
    for i := 0 to total - 1 do
      if not juntada[i] then
      begin
        mx := Num(mundo, Format('monedas[%d].x', [i])); my := Num(mundo, Format('monedas[%d].y', [i]));
        fw_sort_depth(my);
        fw_fill_circle(mx, my - 3, 3, fw_rgb(250, 210, 60));
      end;
    fw_sort_depth(y);                           { los pies del personaje }
    fw_fill_rect(x - 5, y - 14, 10, 14, fw_rgb(60, 80, 200));
    fw_fill_circle(x, y - 17, 4, fw_rgb(240, 200, 160));
    fw_sort_end();

    fw_camera_reset();
    n := 0;
    for i := 0 to total - 1 do if juntada[i] then Inc(n);
    fw_draw_debug_text(Format('Monedas %d/%d   %.0f s', [n, total, tiempo]), 4, 4, FW_WHITE);
    fw_draw_debug_text('F5 guardar  F9 cargar  R recargar mundo', 4, 170, fw_rgb(230, 240, 220));
    if aviso > 0 then fw_draw_debug_text(mensaje, 4, 16, FW_YELLOW);
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
  end;

  fw_shutdown();
end.
