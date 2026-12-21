# Linux de prueba para fw: Arch trae SDL3, SDL3_image/mixer/ttf y Free Pascal empaquetados.
#   make linux           (desde Windows o Linux, con Docker)
FROM archlinux:latest
RUN pacman -Syu --noconfirm --needed base-devel git cmake ninja python \
        sdl3 sdl3_image sdl3_mixer sdl3_ttf fpc \
 && pacman -Scc --noconfirm
# sin pantalla ni parlantes: SDL dibuja en memoria
ENV SDL_VIDEO_DRIVER=offscreen SDL_AUDIO_DRIVER=dummy
WORKDIR /fw
