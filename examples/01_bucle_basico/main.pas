{ Ejemplo 01 - Bucle basico

  Lo minimo de cualquier juego: iniciar, correr frames y salir.
  Corre "headless" (sin ventana): durante 3 segundos escribe en la consola
  cuantos frames lleva y despues termina. La ventana llega en el ejemplo 02. }
program BucleBasico;

uses SysUtils, fw;

const
  FPS_DESEADOS = 60;
  DURACION     = 3.0;     { segundos hasta salir }

begin
  if not fw_init('01 - Bucle basico', 800, 600, FW_INIT_HEADLESS) then
    Halt(1);
  fw_set_target_fps(FPS_DESEADOS);

  { fw_frame() espera al proximo frame; da falso cuando hay que salir }
  while fw_frame() do
  begin
    { una linea cada 60 frames: una por segundo }
    if fw_frame_count() mod FPS_DESEADOS = 0 then
      WriteLn(Format('frame %d  tiempo %.2f s  delta %.4f s',
                     [fw_frame_count(), fw_time(), fw_delta()]));

    if fw_time() >= DURACION then
      fw_quit();
  end;

  WriteLn(Format('Fin: %d frames, %d FPS', [fw_frame_count(), fw_fps()]));
  fw_shutdown();
end.
