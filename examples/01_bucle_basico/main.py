"""Ejemplo 01 - Bucle basico
Lo minimo de cualquier juego: iniciar, correr frames, salir.
Por ahora corre "headless" (sin ventana): la ventana llega en el ejemplo 02.
"""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

if not fw_init("01 - Bucle basico", 800, 600, FW_INIT_HEADLESS):
    sys.exit(1)

fw_set_target_fps(60)

while fw_frame():
    if fw_frame_count() % 60 == 0:
        print(f"frame {fw_frame_count()}  tiempo {fw_time():.2f} s  delta {fw_delta():.4f} s")

    if fw_time() >= 3.0:               # a los 3 segundos, salir
        fw_quit()

print(f"Fin: {fw_frame_count()} frames, {fw_fps()} FPS")
fw_shutdown()
