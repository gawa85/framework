"""Ejemplo 01 - Bucle basico

Lo minimo de cualquier juego: iniciar, correr frames y salir.
Corre "headless" (sin ventana): durante 3 segundos escribe en la consola
cuantos frames lleva y despues termina. La ventana llega en el ejemplo 02.
"""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

FPS_DESEADOS = 60
DURACION = 3.0          # segundos hasta salir

if not fw_init("01 - Bucle basico", 800, 600, FW_INIT_HEADLESS):
    sys.exit(1)
fw_set_target_fps(FPS_DESEADOS)

# fw_frame() espera al proximo frame; da falso cuando hay que salir
while fw_frame():
    # una linea cada 60 frames: una por segundo
    if fw_frame_count() % FPS_DESEADOS == 0:
        print(f"frame {fw_frame_count()}  tiempo {fw_time():.2f} s  delta {fw_delta():.4f} s")

    if fw_time() >= DURACION:
        fw_quit()

print(f"Fin: {fw_frame_count()} frames, {fw_fps()} FPS")
fw_shutdown()
