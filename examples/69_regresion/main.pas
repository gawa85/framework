{ Ejemplo 69 - Pruebas visuales
  
  Una escena quieta: F5 guarda como se ve (la referencia) y F6 compara lo
  que se ve ahora contra ella. Si algo cambio (la caja se movio, un color
  vario) dice cuantos pixeles, donde, y muestra la imagen de diferencias
  (gris lo igual, magenta lo distinto). La tolerancia deja pasar cambios
  chicos de color. Es lo que hace tools/pruebas_visuales.py con partidas
  grabadas, para que un cambio en el motor no rompa algo sin que se note.
  
    F5               guardar la referencia
    F6               comparar con la referencia
    Flechas          mover la caja
    C                cambiar apenas el color del cielo
    T                tolerancia: 0, 8, 32
    Esc              salir
  
  Novedades: fw_snapshot_save, fw_snapshot_compare, fw_snapshot_diff_x,
  fw_snapshot_diff_y, fw_snapshot_diff_w, fw_snapshot_diff_h,
  fw_snapshot_max_delta (y FW_COMPARE para las pruebas sin tocar el juego). }
program Regresion;

uses SysUtils, fw;

const
  ANCHO = 480;
  ALTO  = 270;
  TOLERANCIAS: array[0..2] of LongInt = (0, 8, 32);

var
  rutaReferencia: String;
  rutaDiferencias: String;
  imagenDiferencias: FwTexture = 0;
  cajaX: LongInt = 300;
  cajaY: LongInt = 150;
  tonoCielo: LongInt = 0;
  toleranciaElegida: LongInt = 0;
  resultado: String = 'F5 guarda la referencia';
  zona: String = '';
  carpeta: String;

procedure DibujarEscena;
begin
  fw_clear(fw_rgb(40, 60 + tonoCielo, 110));
  fw_fill_rect(0, 200, ANCHO, 70, fw_rgb(50, 90, 50));
  fw_fill_circle(80, 60, 26, fw_rgb(250, 230, 150));
  fw_fill_rect(120, 140, 60, 60, fw_rgb(120, 70, 50));
  fw_fill_rect(140, 170, 16, 30, fw_rgb(60, 36, 24));
  fw_fill_rect(cajaX, cajaY, 40, 40, fw_rgb(200, 160, 60));
  fw_draw_rect(cajaX, cajaY, 40, 40, fw_rgb(90, 60, 20));
end;

procedure GuardarReferencia;
begin
  if fw_snapshot_save(rutaReferencia) then
    resultado := 'referencia guardada'
  else
    resultado := 'no se pudo guardar: ' + fw_last_error();
  zona := '';
end;

procedure Comparar;
var
  tolerancia, distintos, x, y: LongInt;
begin
  tolerancia := TOLERANCIAS[toleranciaElegida];
  distintos := fw_snapshot_compare(rutaReferencia, tolerancia, rutaDiferencias);
  zona := '';
  if distintos < 0 then
  begin
    resultado := 'error: ' + fw_last_error();
    Exit;
  end;
  if distintos = 0 then
    resultado := Format('IGUAL (cambio maximo %d)', [fw_snapshot_max_delta()])
  else
  begin
    resultado := Format('DISTINTO: %d pixeles (cambio maximo %d)',
                        [distintos, fw_snapshot_max_delta()]);
    x := fw_snapshot_diff_x();
    y := fw_snapshot_diff_y();
    zona := Format('en x %d y %d, %d x %d', [x, y, fw_snapshot_diff_w(), fw_snapshot_diff_h()]);
  end;
  if imagenDiferencias <> 0 then
    fw_texture_free(imagenDiferencias);
  imagenDiferencias := fw_texture_load(rutaDiferencias);
end;

procedure ManejarTeclas;
begin
  if fw_was_key_pressed(FW_KEY_ESCAPE) then
    fw_quit();
  if fw_was_key_pressed(FW_KEY_LEFT) then
    cajaX := cajaX - 8;
  if fw_was_key_pressed(FW_KEY_RIGHT) then
    cajaX := cajaX + 8;
  if fw_was_key_pressed(FW_KEY_UP) then
    cajaY := cajaY - 8;
  if fw_was_key_pressed(FW_KEY_DOWN) then
    cajaY := cajaY + 8;
  if fw_was_key_pressed(FW_KEY_C) then
    tonoCielo := (tonoCielo + 6) mod 30;
  if fw_was_key_pressed(FW_KEY_T) then
    toleranciaElegida := (toleranciaElegida + 1) mod 3;
end;

procedure DibujarPanel;
begin
  fw_fill_rect(0, 0, ANCHO, 40, fw_rgba(0, 0, 0, 190));
  fw_draw_debug_text(resultado, 8, 6, fw_rgb(240, 230, 200));
  fw_draw_debug_text(zona, 8, 17, fw_rgb(240, 140, 220));
  fw_draw_debug_text(Format('tolerancia %d', [TOLERANCIAS[toleranciaElegida]]), 8, 28,
                     fw_rgb(160, 160, 180));
  if imagenDiferencias <> 0 then
  begin
    fw_fill_rect(ANCHO - 126, 44, 124, 72, fw_rgb(0, 0, 0));
    fw_draw_texture_ex(imagenDiferencias, 0, 0, 0, 0, ANCHO - 124, 46, 120, 68, 0, 0, 0,
                       FW_FLIP_NONE, FW_WHITE);
  end;
  fw_draw_debug_text('F5 guardar  F6 comparar  flechas caja  C color  T tolerancia', 8, ALTO - 12,
                     fw_rgb(230, 230, 230));
end;

begin
  if not fw_init('69 - Pruebas visuales', ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_set_logical_size(ANCHO, ALTO, FW_SCALE_LETTERBOX);
  carpeta := fw_save_path('fw-ejemplos', '69_regresion');
  rutaReferencia := carpeta + 'referencia.png';
  rutaDiferencias := carpeta + 'diferencias.png';

  while fw_frame() do
  begin
    ManejarTeclas;
    DibujarEscena;
    { se captura la escena sola: el panel de arriba cambia con cada resultado }
    if fw_was_key_pressed(FW_KEY_F5) then
      GuardarReferencia;
    if fw_was_key_pressed(FW_KEY_F6) then
      Comparar;
    DibujarPanel;
  end;

  fw_shutdown();
end.
