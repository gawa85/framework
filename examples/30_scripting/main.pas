{ Ejemplo 30 - Scripting con Lua.
  La logica de las pelotas esta en assets/logica.lua. Con el ejemplo abierto,
  editar ese archivo y guardarlo: se recarga solo, sin reiniciar.
  Arriba/abajo cambian la velocidad, que el programa le pasa al script.
  Novedades: fw_script_load, fw_script_watch, fw_script_set_number,
  fw_script_push_number, fw_script_call, fw_script_result_number,
  fw_script_poll, fw_script_message, fw_script_reloaded. }
program Scripting;

uses SysUtils, fw;

var
  velocidad: Single;
  rebotes: LongInt;

begin
  if not fw_init('30 - Scripting con Lua', 640, 360, FW_INIT_RESIZABLE) then
    Halt(1);
  fw_script_load('assets/logica.lua');
  fw_script_watch(FW_TRUE);                    { recargar al guardar }
  velocidad := 150;
  rebotes := 0;

  while fw_frame() do
  begin
    if fw_is_key_down(FW_KEY_UP) then velocidad := velocidad + 200 * fw_delta();
    if fw_is_key_down(FW_KEY_DOWN) then
    begin
      velocidad := velocidad - 200 * fw_delta();
      if velocidad < 0 then velocidad := 0;
    end;
    fw_script_set_number('velocidad', velocidad);

    fw_script_push_number(fw_delta());
    fw_script_call('actualizar');              { function actualizar(dt) }
    while fw_script_poll() do                  { fw_emit("rebote") en Lua }
      if fw_script_message() = 'rebote' then Inc(rebotes);

    fw_clear(fw_rgb(24, 26, 36));
    fw_script_call('dibujar');
    fw_draw_debug_text(IntToStr(Round(fw_script_result_number())) + ' pelotas  -  ' + IntToStr(rebotes) +
                       ' rebotes  -  velocidad ' + IntToStr(Round(velocidad)) + ' (arriba/abajo)', 8, 8, FW_WHITE);
    if fw_script_reloaded() then fw_log(FW_LOG_INFO, 'logica.lua recargado');
    if fw_last_error() <> '' then fw_draw_debug_text(fw_last_error(), 8, 344, fw_rgb(255, 110, 110));
    if fw_was_key_pressed(FW_KEY_ESCAPE) then fw_quit();
  end;

  fw_shutdown();
end.
