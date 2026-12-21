{ Ejemplo 25 - Animaciones en 8 direcciones (estilo rol de accion)
   - assets/heroe.png: una FILA POR DIRECCION (S, SO, O, NO, N, NE, E, SE);
     columnas 0..3 caminar y 4..6 atacar (generada con generar_sprites.py).
   - assets/esqueleto.png tiene solo 5 filas (S, SO, O, NO, N): el lado
     derecho se dibuja ESPEJANDO el izquierdo. Media hoja menos de dibujo.
   - Click (o mantener) para caminar hasta ahi; WASD tambien. Click
     derecho o Espacio: atacar hacia el mouse. Se tapan bien (fw_sort).
  Novedades: fw_anim_set_directions, fw_anim_add_directional, fw_anim_face,
  fw_anim_direction, fw_anim_flip. }
program OchoDirecciones;

uses SysUtils, fw;

const
  ESQUELETOS = 6;
  DIRECCION: array[0..7] of String = ('E', 'SE', 'S', 'SO', 'O', 'NO', 'N', 'NE');

type
  TEsqueleto = record
    x, y, tx, ty, espera: Single;
    anim: FwAnimator;
  end;

var
  hojaHeroe, hojaEsq: FwTexture;
  heroe: FwAnimator;
  esq: array[0..ESQUELETOS - 1] of TEsqueleto;
  piso: FwGrid;
  i, c, f, d: LongInt;
  x, y, tx, ty, dt, mx, my, vx, vy, nx, ny: Single;
  atacando: Boolean;
  espejo: String;
  color: FwColor;

begin
  if not fw_init('25 - Ocho direcciones', 960, 540, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX);

  hojaHeroe := fw_texture_load('assets/heroe.png');
  hojaEsq := fw_texture_load('assets/esqueleto.png');
  if (hojaHeroe = FW_NONE) or (hojaEsq = FW_NONE) then
  begin
    WriteLn('Faltan imagenes: ', fw_last_error());
    fw_shutdown();
    Halt(1);
  end;

  heroe := fw_anim_create(hojaHeroe, 24, 32);
  fw_anim_set_directions(heroe, 'S,SO,O,NO,N,NE,E,SE');
  fw_anim_add_directional(heroe, 'quieto', 0, 0, 1, 1, True);
  fw_anim_add_directional(heroe, 'caminar', 0, 0, 4, 9, True);
  fw_anim_add_directional(heroe, 'atacar', 0, 4, 3, 14, False);
  fw_anim_play(heroe, 'quieto');

  for i := 0 to ESQUELETOS - 1 do
    with esq[i] do
    begin
      x := fw_random_float(60, 580); tx := x;
      y := fw_random_float(60, 420); ty := y;
      espera := fw_random_float(0, 2);
      anim := fw_anim_create(hojaEsq, 24, 32);
      fw_anim_set_directions(anim, 'S,SO,O,NO,N');           { el resto, espejado }
      fw_anim_add_directional(anim, 'quieto', 0, 0, 1, 1, True);
      fw_anim_add_directional(anim, 'caminar', 0, 0, 4, 6, True);
    end;

  { Piso a cuadros con una grilla de colores }
  piso := fw_grid_create(40, 30, Ord('.'));
  fw_grid_set_cell_size(piso, 16, 16);
  for f := 0 to 29 do
    for c := 0 to 39 do
      if (c + f) mod 2 = 1 then fw_grid_set(piso, c, f, Ord(','));
  fw_grid_set_color(piso, '.', fw_rgb(86, 110, 70));
  fw_grid_set_color(piso, ',', fw_rgb(80, 102, 64));
  fw_camera_set_bounds(0, 0, 640, 480);

  x := 320; y := 240; tx := x; ty := y;

  while fw_frame() do
  begin
    dt := fw_delta();
    mx := fw_screen_to_world_x(fw_mouse_x(), fw_mouse_y()); my := fw_screen_to_world_y(fw_mouse_x(), fw_mouse_y());
    atacando := (fw_anim_current(heroe) = 'atacar') and not fw_anim_finished(heroe);

    if not atacando and (fw_was_mouse_pressed(FW_MOUSE_RIGHT) or fw_was_key_pressed(FW_KEY_SPACE)) then
    begin
      fw_anim_face(heroe, mx - x, my - y);                   { atacar hacia el mouse }
      fw_anim_play(heroe, 'atacar');
      fw_anim_restart(heroe);
      tx := x; ty := y;
      atacando := True;
    end;
    if not atacando then
    begin
      if fw_is_mouse_down(FW_MOUSE_LEFT) then begin tx := mx; ty := my; end;
      vx := fw_axis_x(); vy := fw_axis_y();
      if (vx <> 0) or (vy <> 0) then begin tx := x + vx * 20; ty := y + vy * 20; end;
      nx := fw_move_towards_x(x, y, tx, ty, 80 * dt); ny := fw_move_towards_y(x, y, tx, ty, 80 * dt);
      fw_anim_face(heroe, nx - x, ny - y);                   { mira hacia donde camina }
      if (nx <> x) or (ny <> y) then fw_anim_play(heroe, 'caminar') else fw_anim_play(heroe, 'quieto');
      x := fw_clamp(nx, 12, 628); y := fw_clamp(ny, 30, 476);
    end;

    for i := 0 to ESQUELETOS - 1 do
      with esq[i] do
      begin
        espera := espera - dt;
        if espera > 0 then begin fw_anim_play(anim, 'quieto'); Continue; end;
        nx := fw_move_towards_x(x, y, tx, ty, 30 * dt); ny := fw_move_towards_y(x, y, tx, ty, 30 * dt);
        fw_anim_face(anim, nx - x, ny - y);
        fw_anim_play(anim, 'caminar');
        x := nx; y := ny;
        if (nx = tx) and (ny = ty) then                       { llego: descansa y elige otro lugar }
        begin
          espera := fw_random_float(0.5, 2.5);
          tx := fw_clamp(x + fw_random_float(-120, 120), 20, 620);
          ty := fw_clamp(y + fw_random_float(-90, 90), 40, 470);
        end;
      end;

    fw_camera_follow(x, y - 12, 6);
    fw_grid_draw(piso);
    if fw_is_mouse_down(FW_MOUSE_LEFT) then fw_draw_circle(tx, ty, 4, fw_rgba(255, 255, 255, 120));
    fw_sort_begin();                                         { los pies mandan }
    for i := 0 to ESQUELETOS - 1 do
    begin
      fw_sort_depth(esq[i].y);
      fw_anim_draw(esq[i].anim, esq[i].x - 12, esq[i].y - 29, FW_FLIP_NONE);  { el espejo lo pone el animador }
    end;
    fw_sort_depth(y);
    fw_anim_draw(heroe, x - 12, y - 29, FW_FLIP_NONE);
    fw_sort_end();

    { Brujula: hacia donde mira el heroe }
    fw_camera_reset();
    fw_fill_circle(290, 150, 22, fw_rgba(0, 0, 0, 120));
    for d := 0 to 7 do
    begin
      if d = fw_anim_direction(heroe) then color := fw_rgb(255, 220, 90) else color := fw_rgba(255, 255, 255, 70);
      fw_draw_line(290, 150, 290 + fw_dir_x(d * 45) * 18, 150 + fw_dir_y(d * 45) * 18, color);
    end;
    fw_draw_debug_text('Heroe mira ' + DIRECCION[fw_anim_direction(heroe)], 4, 4, FW_WHITE);
    if fw_anim_flip(esq[0].anim) <> 0 then espejo := ' (espejado)' else espejo := '';
    fw_draw_debug_text('Esqueleto: ' + DIRECCION[fw_anim_direction(esq[0].anim)] + espejo, 4, 14, fw_rgb(230, 225, 200));
    fw_draw_debug_text('Click: ir  Der/Espacio: atacar', 4, 170, fw_rgb(220, 230, 210));
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
  end;

  fw_shutdown();
end.
