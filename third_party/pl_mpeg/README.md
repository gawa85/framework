# pl_mpeg

Decodificador de video MPEG-1 y audio MPEG-1 Layer II (MP2) en un solo
header, de Dominic Szablewski: https://github.com/phoboslab/pl_mpeg

Licencia MIT (ver `LICENSE`).
Lo usa `src/core/fw_video.c` (fw_video_*).

Para pasar cualquier video a este formato:

    ffmpeg -i entrada.mp4 -c:v mpeg1video -q:v 4 -c:a mp2 -format mpeg salida.mpg
