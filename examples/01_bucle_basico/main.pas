{ Ejemplo 01 - Bucle basico
  Lo minimo de cualquier juego: iniciar, correr frames, salir.
  Por ahora corre "headless" (sin ventana): la ventana llega en el ejemplo 02. }
program BucleBasico;

uses SysUtils, fw;

begin
  if not fw_init('01 - Bucle basico', 800, 600, FW_INIT_HEADLESS) then
    Halt(1);

  fw_set_target_fps(60);

  while fw_frame() do
  begin
    if fw_frame_count() mod 60 = 0 then
      WriteLn(Format('frame %d  tiempo %.2f s  delta %.4f s',
                     [fw_frame_count(), fw_time(), fw_delta()]));

    if fw_time() >= 3.0 then           { a los 3 segundos, salir }
      fw_quit();
  end;

  WriteLn(Format('Fin: %d frames, %d FPS', [fw_frame_count(), fw_fps()]));
  fw_shutdown();
end.
