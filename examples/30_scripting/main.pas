{ Ejemplo 30 - Scripting con Lua

  Pelotas que rebotan por la pantalla. Como se mueven y como se dibujan lo
  decide el script assets/logica.lua, no este programa.

    Arriba    mas velocidad
    Abajo     menos velocidad

  Con el ejemplo abierto, editar logica.lua y guardarlo: se recarga solo,
  sin reiniciar. El programa le pasa la velocidad al script y el script le
  avisa cada rebote con un mensaje.

  Novedades: fw_script_load, fw_script_watch, fw_script_set_number,
  fw_script_push_number, fw_script_call, fw_script_result_number,
  fw_script_poll, fw_script_message, fw_script_reloaded. }
program Scripting;

uses SysUtils, fw;

const
  VELOCIDAD_INICIAL = 150;   { pixeles por segundo }
  ACELERACION       = 200;   { pixeles por segundo, cada segundo }

var
  velocidad: Single = VELOCIDAD_INICIAL;   { la usa el script para mover las pelotas }
  rebotes: LongInt = 0;                    { los cuenta el programa, con los avisos del script }
  pelotas: LongInt;

procedure CambiarVelocidad;
var cambio: Single;
begin
  cambio := ACELERACION * fw_delta();
  if fw_is_key_down(FW_KEY_UP) then
    velocidad := velocidad + cambio;
  if fw_is_key_down(FW_KEY_DOWN) then
  begin
    velocidad := velocidad - cambio;
    if velocidad < 0 then
      velocidad := 0;
  end;
end;

{ El script avisa cada rebote con fw_emit("rebote") }
procedure ContarRebotes;
begin
  while fw_script_poll() do
    if fw_script_message() = 'rebote' then
      Inc(rebotes);
end;

procedure DibujarInterfaz(pelotas: LongInt);
var texto: String;
begin
  texto := IntToStr(pelotas) + ' pelotas  -  ' + IntToStr(rebotes) + ' rebotes  -  velocidad ' +
           IntToStr(Round(velocidad)) + ' (arriba/abajo)';
  fw_draw_debug_text(texto, 8, 8, FW_WHITE);

  { si el script tiene un error, se ve abajo hasta que se arregla y se guarda }
  if fw_last_error() <> '' then
    fw_draw_debug_text(fw_last_error(), 8, 344, fw_rgb(255, 110, 110));
end;

begin
  if not fw_init('30 - Scripting con Lua', 640, 360, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_script_load('assets/logica.lua');
  fw_script_watch(FW_TRUE);                  { recargar al guardar }

  while fw_frame() do
  begin
    { entrada }
    CambiarVelocidad;
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();

    { logica: la hace el script }
    if fw_script_reloaded() then
      fw_log(FW_LOG_INFO, 'logica.lua recargado');
    fw_script_set_number('velocidad', velocidad);
    fw_script_push_number(fw_delta());
    fw_script_call('actualizar');            { function actualizar(dt) }
    ContarRebotes;

    { dibujo: tambien lo hace el script, y devuelve cuantas pelotas hay }
    fw_clear(fw_rgb(24, 26, 36));
    fw_script_call('dibujar');
    pelotas := Round(fw_script_result_number());

    { interfaz }
    DibujarInterfaz(pelotas);
  end;

  fw_shutdown();
end.
