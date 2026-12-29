# Referencia de fw

> Generado por `tools/gen_docs.py` desde `include/fw/*.h` (`make docs`). No editar a mano.

Las funciones se llaman **igual en los tres lenguajes**:

| | C | Python | Pascal |
|---|---|---|---|
| Usar | `#include <fw/fw.h>` | `from fw import *` | `uses fw;` |
| Llamada | `fw_draw_rect(x, y, w, h, FW_WHITE);` | `fw_draw_rect(x, y, w, h, FW_WHITE)` | `fw_draw_rect(x, y, w, h, FW_WHITE);` |

Tipos:

| C | Python | Pascal |
|---|---|---|
| `int32_t` / `uint32_t` | `int` | `LongInt` / `LongWord` |
| `float` / `double` | `float` | `Single` / `Double` |
| `FwBool` | `int` (0 o 1; se usa como `bool`) | `FwBool` (`LongBool`, se usa como `Boolean`) |
| `const char *` (UTF-8) | `str` | `String` / `UTF8String` |
| `FwColor` | `int` (`0xRRGGBBAA`) | `FwColor` |
| `FwTexture`, `FwSound`, `FwBody`... (handles) | `int` (0 = ninguno) | el mismo nombre (`FW_NONE` = ninguno) |

Los handles son numeros: 0 (`FW_NONE`) significa "no hay" o "fallo"; el motivo
esta en `fw_last_error()`. Un handle liberado deja de valer (nunca apunta a otra cosa).

## Modulos

- [fw_types.h](#fw_typesh---tipos-base-y-reglas-de-abi-compartidas-por-todos-los-modulos) — 0 funciones
- [fw_core.h](#fw_coreh---ciclo-de-vida-y-bucle-principal) — 11 funciones
- [fw_window.h](#fw_windowh---ventana-y-resolucion-logica) — 17 funciones
- [fw_graphics.h](#fw_graphicsh---dibujo-2d-inmediato-primitivas-color-camara-recorte) — 21 funciones
- [fw_texture.h](#fw_textureh---imagenes-carga-dibujo-y-render-targets) — 15 funciones
- [fw_input.h](#fw_inputh---teclado-mouse-gamepads-y-texto) — 23 funciones
- [fw_audio.h](#fw_audioh---efectos-sonidos-cortos-en-memoria-y-musica-streaming) — 46 funciones
- [fw_text.h](#fw_texth---texto-fuente-de-depuracion-incorporada--fuentes-ttf) — 16 funciones
- [fw_time.h](#fw_timeh---tiempo-del-bucle-de-juego) — 16 funciones
- [fw_util.h](#fw_utilh---utilidades-chicas-que-todo-juego-termina-necesitando) — 18 funciones
- [fw_math.h](#fw_mathh---ayudas-de-movimiento-para-no-pelear-con-trigonometria) — 21 funciones
- [fw_iso.h](#fw_isoh---mundo-isometrico-el-juego-piensa-en-casillas-fw-hace-la-matematica) — 17 funciones
- [fw_grid.h](#fw_gridh---mapas-de-casillas-y-busqueda-de-caminos-a) — 70 funciones
- [fw_scene.h](#fw_sceneh---escenas-pantallas-menu---juego---game-over-con-fundido) — 10 funciones
- [fw_particles.h](#fw_particlesh---particulas-explosiones-humo-fuego-brillos-nieve) — 17 funciones
- [fw_tween.h](#fw_tweenh---animar-valores-con-curvas-suaves-tweens--easing) — 9 funciones
- [fw_tilemap.h](#fw_tilemaph---mapas-hechos-con-tiled-httpswwwmapeditororg-de) — 38 funciones
- [fw_physics.h](#fw_physicsh---cuerpos-con-fisica-simple-de-plataformas-cajas-que-no-rotan) — 33 funciones
- [fw_collision.h](#fw_collisionh---choques-y-contactos-entre-cuerpos-complementa-fw_physicsh) — 10 funciones
- [fw_action.h](#fw_actionh---acciones-el-juego-pregunta-por-saltar-no-por-teclas) — 28 funciones
- [fw_anim.h](#fw_animh---animaciones-con-nombre-sobre-una-hoja-de-sprites-cuadros-iguales) — 46 funciones
- [fw_debug.h](#fw_debugh---panel-de-depuracion-f1-por-defecto) — 3 funciones
- [fw_ui.h](#fw_uih---interfaz-paneles-botones-casillas-deslizadores-opciones-y-texto) — 30 funciones
- [fw_entity.h](#fw_entityh---entidades-las-cosas-del-juego-unidades-edificios-items) — 36 funciones
- [fw_data.h](#fw_datah---datos-estructurados-json-partidas-guardadas-y-contenido-del-juego) — 20 funciones
- [fw_sort.h](#fw_sorth---orden-de-dibujo-por-profundidad-lo-de-mas-adelante-tapa-a-lo-de-atras) — 4 funciones
- [fw_fog.h](#fw_fogh---niebla-de-guerra-que-casillas-del-mapa-ve-el-jugador) — 16 funciones
- [fw_minimap.h](#fw_minimaph---minimapa-el-mapa-entero-en-chiquito-con-la-niebla-y-lo) — 6 funciones
- [fw_flow.h](#fw_flowh---campos-de-flujo-muchas-unidades-yendo-al-mismo-lugar) — 10 funciones
- [fw_select.h](#fw_selecth---seleccion-de-unidades-al-estilo-estrategia-en-tiempo-real) — 12 funciones
- [fw_light.h](#fw_lighth---luces-y-sombras-2d-oscuridad-antorchas-linternas) — 14 funciones
- [fw_popup.h](#fw_popuph---textos-que-saltan-numeros-de-dano-10-oro-critico) — 7 funciones
- [fw_inventory.h](#fw_inventoryh---inventario-por-casillas-con-arrastrar-y-soltar-estilo-diablo) — 57 funciones
- [fw_combat.h](#fw_combath---combate-cuerpo-a-cuerpo-movimientos-por-fases-y-luchadores) — 42 funciones
- [fw_stats.h](#fw_statsh---estadisticas-con-modificadores-equipo-mejoras-maldiciones) — 13 funciones
- [fw_dialog.h](#fw_dialogh---conversaciones-con-opciones-condiciones-y-variables) — 31 funciones
- [fw_quest.h](#fw_questh---misiones-titulo-objetivo-con-contador-y-estado) — 16 funciones
- [fw_world.h](#fw_worldh---varias-zonas-niveles-interiores-cuevas-que-recuerdan-lo-que-paso) — 28 funciones
- [fw_tileset.h](#fw_tileseth---dibujar-un-fwgrid-con-imagenes-tiles-variantes-y-autotiling) — 19 funciones
- [fw_crowd.h](#fw_crowdh---muchas-unidades-que-se-mueven-sin-encimarse-estrategia-hordas) — 25 funciones
- [fw_production.h](#fw_productionh---recursos-que-se-puede-hacer-y-colas-de-produccion) — 29 funciones
- [fw_turns.h](#fw_turnsh---turnos-jugadores-y-puntos-de-movimiento) — 33 funciones
- [fw_territory.h](#fw_territoryh---territorio-de-quien-es-cada-casilla-y-que-rinde) — 30 funciones
- [fw_replay.h](#fw_replayh---entrada-simulada-y-partidas-grabadas) — 21 funciones
- [fw_post.h](#fw_posth---retoque-final-de-la-imagen-el-look-del-juego) — 9 funciones
- [fw_decal.h](#fw_decalh---marcas-que-quedan-en-el-piso-sangre-quemaduras-restos) — 7 funciones
- [fw_weather.h](#fw_weatherh---clima-y-atmosfera-lluvia-nieve-nubes-niebla-viento-y-tormenta) — 19 funciones
- [fw_water.h](#fw_waterh---agua-en-el-piso-reflejos-que-ondulan-ondas-y-brillos) — 10 funciones
- [fw_ambience.h](#fw_ambienceh---el-sonido-de-cada-lugar-zonas-con-sonidos-de-fondo-en) — 12 funciones
- [fw_brain.h](#fw_brainh---cerebros-para-la-ia-estados-con-nombre-y-cuando-cambiar) — 14 funciones
- [fw_senses.h](#fw_sensesh---lo-que-un-enemigo-ve-y-oye-y-lo-que-recuerda) — 19 funciones
- [fw_lang.h](#fw_langh---el-juego-en-varios-idiomas) — 16 funciones
- [fw_savegame.h](#fw_savegameh---partidas-guardadas-en-ranuras) — 15 funciones
- [fw_hotreload.h](#fw_hotreloadh---cambiar-el-arte-y-los-datos-sin-cerrar-el-juego) — 9 funciones
- [fw_pack.h](#fw_packh---todos-los-recursos-en-un-solo-archivo) — 13 funciones
- [fw_cutscene.h](#fw_cutsceneh---escenas-de-cine-escritas-en-texto) — 17 funciones
- [fw_view.h](#fw_viewh---varias-camaras-pantalla-dividida-retrovisor-vista-del-mapa) — 12 funciones
- [fw_shader.h](#fw_shaderh---shaders-de-pixeles-propios-con-la-gpu-de-sdl) — 11 funciones
- [fw_loader.h](#fw_loaderh---pantalla-de-carga-los-recursos-se-cargan-de-a-poco) — 23 funciones
- [fw_options.h](#fw_optionsh---opciones-del-juego-sonido-pantalla-idioma-y-controles) — 11 funciones
- [fw_achievement.h](#fw_achievementh---logros-y-contadores-del-jugador) — 22 funciones
- [fw_atlas.h](#fw_atlash---atlas-de-texturas-muchas-imagenes-chicas-en-una-grande) — 7 funciones
- [fw_chunks.h](#fw_chunksh---mundos-por-pedazos-mapas-sin-fin-o-enormes-de-a-partes) — 24 funciones
- [fw_lockstep.h](#fw_locksteph---lockstep-la-misma-partida-en-todas-las-maquinas-estrategia) — 20 funciones
- [fw_editor.h](#fw_editorh---editor-de-niveles-dentro-del-juego) — 19 funciones
- [fw_skeleton.h](#fw_skeletonh---animacion-por-huesos-esqueletos-2d) — 33 funciones
- [fw_video.h](#fw_videoh---videos-cinematicas-intros-fondos-animados) — 21 funciones
- [fw_mods.h](#fw_modsh---mods-contenido-de-los-jugadores-que-tapa-o-suma-archivos) — 13 funciones
- [fw_snapshot.h](#fw_snapshoth---pruebas-visuales-comparar-la-pantalla-con-una-referencia) — 7 funciones
- [fw_rigid.h](#fw_rigidh---fisica-de-cuerpos-rigidos-giran-se-apilan-rebotan-y-se-unen) — 74 funciones
- [fw_effects.h](#fw_effectsh---efectos-de-pantalla-listos-sin-escribir-shaders) — 8 funciones
- [fw_link.h](#fw_linkh---red-para-juegos-de-accion-conexiones-sobre-udp) — 18 funciones
- [fw_replica.h](#fw_replicah---objetos-que-el-servidor-manda-y-los-clientes-ven-con-fw_link) — 23 funciones
- [fw_lobby.h](#fw_lobbyh---sala-de-espera-antes-de-la-partida-con-fw_link) — 10 funciones
- [fw_fixed.h](#fw_fixedh---numeros-de-punto-fijo-la-misma-cuenta-da-lo-mismo-en-todas-las-maquinas) — 19 funciones
- [fw_rich.h](#fw_richh---texto-con-formato-colores-negrita-iconos-y-letras-que-se-mueven) — 8 funciones
- [fw_layout.h](#fw_layouth---acomodar-la-interfaz-sin-sacar-cuentas-de-pixeles) — 18 funciones
- [fw_drag.h](#fw_dragh---arrastrar-y-soltar-cualquier-cosa-hechizos-a-la-barra-cartas) — 12 funciones
- [fw_procgen.h](#fw_procgenh---generar-contenido-azar-por-semilla-puntos-repartidos) — 18 funciones
- [fw_space.h](#fw_spaceh---grilla-espacial-propia-que-hay-cerca-de-aca-para-miles) — 11 funciones
- [fw_jobs.h](#fw_jobsh---trabajos-en-segundo-plano-caminos-calculados-en-otros-hilos) — 12 funciones
- [fw_access.h](#fw_accessh---accesibilidad-daltonismo-letra-mas-grande-menos-temblor) — 11 funciones
- [fw_subtitles.h](#fw_subtitlesh---subtitulos-y-carteles-de-sonidos) — 13 funciones
- [fw_score.h](#fw_scoreh---musica-adaptativa-capas-que-suben-y-bajan-con-el-juego-y) — 21 funciones
- [fw_rollback.h](#fw_rollbackh---red-con-rollback-al-estilo-ggpo-juegos-de-accion-y-de) — 22 funciones
- [fw_prompt.h](#fw_prompth---iconos-de-botones-apreta-a-para-saltar-con-el-boton-que) — 15 funciones
- [fw_speech.h](#fw_speechh---lectura-en-voz-alta-con-la-voz-del-sistema-en-windows-las) — 18 funciones
- [fw_blackbox.h](#fw_blackboxh---caja-negra-cuando-el-juego-se-cae-o-se-cuelga-deja-un) — 11 funciones
- [fw_console.h](#fw_consoleh---consola-de-comandos-y-variables-ajustables-en-vivo) — 23 funciones
- [fw_rewind.h](#fw_rewindh---rebobinar-el-tiempo-volver-unos-segundos-atras-y-ver-de) — 14 funciones
- [fw_wake.h](#fw_wakeh---que-piensen-los-que-estan-cerca-con-300-enemigos-en-un-mapa) — 17 funciones
- [fw_stance.h](#fw_stanceh---posturas-de-pie-agachado-nadando-trepando) — 24 funciones
- [fw_matter.h](#fw_matterh---materia-materiales-estados-y-leyes-naturales) — 33 funciones
- [fw_shop.h](#fw_shoph---comercio-comprar-vender-y-recomprar-estilo-diablo) — 18 funciones
- [fw_net.h](#fw_neth---red-mensajes-de-texto-entre-un-servidor-y-sus-clientes-tcp) — 13 funciones
- [fw_script.h](#fw_scripth---scripting-con-lua-54-incluido-en-fwdll-sin-instalar-nada) — 18 funciones
- [fw_profile.h](#fw_profileh---cuanto-tarda-cada-cosa-para-optimizar-mapas-grandes-ia) — 4 funciones

---

## fw_types.h - Tipos base y reglas de ABI compartidas por todos los modulos.

Reglas de ABI (para que C, Python/ctypes y Pascal vean exactamente lo mismo):

```c
1. Solo tipos de tamano fijo: int32_t, uint32_t, int64_t, float, double y
   const char* (UTF-8).
2. Nada de structs por valor ni enums de C en las firmas: los "enums" son
   constantes int32 y los recursos son handles uint32 (0 = invalido).
3. Booleanos como FwBool (int32: 0 = falso, distinto de 0 = verdadero).
4. Convencion de llamada cdecl (FW_CALL). En Pascal: "cdecl; external".
5. Ningun par de identificadores publicos puede ser igual ignorando
   mayusculas (Pascal no distingue mayusculas/minusculas).
6. El usuario nunca libera memoria de la libreria: las cadenas devueltas
   pertenecen a fw y son validas hasta la proxima llamada.
```


**Exportacion de simbolos**


**Tipos primitivos**

- `FW_FALSE = 0`
- `FW_TRUE = 1`
- `FW_NONE = 0u` — handle nulo


---

## fw_core.h - Ciclo de vida y bucle principal.

Responsabilidad unica: arrancar, correr frames y apagar. Nada de dibujo.


```c
if (!fw_init("Mi juego", 800, 600, FW_INIT_DEFAULT)) return 1;
while (fw_frame()) {            // presenta, procesa eventos, limpia
    ...logica y dibujo...
}
fw_shutdown();
```

- `FW_VERSION_MAJOR = 0`
- `FW_VERSION_MINOR = 1`
- `FW_VERSION_PATCH = 0`
- `FW_INIT_DEFAULT = 0x0000u`
- `FW_INIT_RESIZABLE = 0x0001u`
- `FW_INIT_FULLSCREEN = 0x0002u`
- `FW_INIT_BORDERLESS = 0x0004u`
- `FW_INIT_NO_VSYNC = 0x0008u`
- `FW_INIT_NO_AUDIO = 0x0010u`
- `FW_INIT_HIGH_DPI = 0x0020u`
- `FW_INIT_HEADLESS = 0x0040u` — backend nulo: tests sin ventana
- `FW_INIT_SHADERS = 0x0080u` — renderer GPU: fw_shader.h
- `FW_INIT_BLACKBOX = 0x0100u` — caja negra de cuelgues: fw_blackbox.h
- `FW_LOG_DEBUG = 0`
- `FW_LOG_INFO = 1`
- `FW_LOG_WARN = 2`
- `FW_LOG_ERROR = 3`

**Ciclo de vida**

- `FwBool fw_init(const char *title, int32_t width, int32_t height, uint32_t flags)` · [ej. 01](../examples/01_bucle_basico)
- `void fw_shutdown(void)` · [ej. 01](../examples/01_bucle_basico)
- `FwBool fw_is_initialized(void)`
- `FwBool fw_frame(void)` · [ej. 01](../examples/01_bucle_basico)
- `void fw_quit(void)` — pide salir al final del frame · [ej. 01](../examples/01_bucle_basico)

**Errores y log**

- `const char *fw_last_error(void)` — "" si no hubo error · [ej. 05](../examples/05_sprites)
- `void fw_clear_error(void)`
- `void fw_log(int32_t level, const char *message)` · [ej. 30](../examples/30_scripting)
- `void fw_set_log_level(int32_t min_level)`

**Info**

- `const char *fw_version(void)` — "0.1.0"
- `const char *fw_backend_name(void)` — "sdl3", "null", ...


---

## fw_window.h - Ventana y resolucion logica.

La "resolucion logica" es la gran simplificacion: el juego dibuja siempre
en, por ej., 320x180 y fw escala/letterboxea a la ventana real.

- `FW_SCALE_STRETCH = 0` — estira, ignora aspecto
- `FW_SCALE_LETTERBOX = 1` — mantiene aspecto, bandas negras (default)
- `FW_SCALE_INTEGER = 2` — solo multiplos enteros (pixel art)
- `FW_SCALE_OVERSCAN = 3` — mantiene aspecto, recorta bordes
- `FW_SCALE_PIXEL = 4`
- `void fw_window_set_title(const char *title)`
- `void fw_window_set_size(int32_t width, int32_t height)` · [ej. 92](../examples/92_mas_pixeles_por_pixel)
- `int32_t fw_window_width(void)`
- `int32_t fw_window_height(void)`
- `void fw_window_set_fullscreen(FwBool on)` · [ej. 17](../examples/17_interfaz)
- `FwBool fw_window_is_fullscreen(void)`
- `FwBool fw_window_has_focus(void)`
- `FwBool fw_window_was_resized(void)` — en este frame
- `void fw_window_set_icon(const char *image_path)` · [ej. 05](../examples/05_sprites)
- `int32_t fw_window_display_width(void)` · [ej. 92](../examples/92_mas_pixeles_por_pixel)
- `int32_t fw_window_display_height(void)` · [ej. 92](../examples/92_mas_pixeles_por_pixel)
- `void fw_set_logical_size(int32_t width, int32_t height, int32_t scale_mode)` · [ej. 03](../examples/03_objeto_en_movimiento)
- `int32_t fw_screen_width(void)` — ancho logico de dibujo · [ej. 03](../examples/03_objeto_en_movimiento)
- `int32_t fw_screen_height(void)` — alto logico de dibujo · [ej. 03](../examples/03_objeto_en_movimiento)
- `void fw_set_pixel_detail(int32_t pixels)` · [ej. 92](../examples/92_mas_pixeles_por_pixel)
- `int32_t fw_pixel_detail(void)` · [ej. 92](../examples/92_mas_pixeles_por_pixel)
- `void fw_cursor_show(FwBool visible)`


---

## fw_graphics.h - Dibujo 2D inmediato: primitivas, color, camara, recorte.

Sin estado de "color actual": cada llamada recibe su color. Esto evita
errores tipicos y hace trivial el binding a otros lenguajes.


**Color**

- `FW_BLACK = 0x000000FFu`
- `FW_WHITE = 0xFFFFFFFFu`
- `FW_GRAY = 0x808080FFu`
- `FW_RED = 0xE63946FFu`
- `FW_GREEN = 0x2A9D8FFFu`
- `FW_BLUE = 0x457B9DFFu`
- `FW_YELLOW = 0xF4D35EFFu`
- `FW_ORANGE = 0xF4A261FFu`
- `FW_PURPLE = 0x7B2CBFFFu`
- `FW_TRANSPARENT = 0x00000000u`
- `FwColor fw_rgba(int32_t r, int32_t g, int32_t b, int32_t a)` · [ej. 09](../examples/09_isometrico)
- `FwColor fw_rgb(int32_t r, int32_t g, int32_t b)` · [ej. 02](../examples/02_ventana_y_figuras)
- `FwColor fw_hsv(float h, float s, float v, float a)` · [ej. 02](../examples/02_ventana_y_figuras)
- `FwColor fw_color_lerp(FwColor from, FwColor to, float t)` · [ej. 05](../examples/05_sprites)
- `FW_BLEND_NONE = 0`
- `FW_BLEND_ALPHA = 1` — default
- `FW_BLEND_ADD = 2`
- `FW_BLEND_MUL = 3`

**Pantalla**

- `void fw_set_clear_color(FwColor color)` — usado por fw_frame · [ej. 02](../examples/02_ventana_y_figuras)
- `void fw_clear(FwColor color)` — limpia ya mismo · [ej. 26](../examples/26_danio_e_inventario)
- `void fw_set_blend_mode(int32_t mode)`
- `FwBool fw_save_screenshot(const char *bmp_path)` — frame actual (antes de fw_frame)

**Primitivas**

- `void fw_draw_pixel(float x, float y, FwColor color)` · [ej. 02](../examples/02_ventana_y_figuras)
- `void fw_draw_line(float x1, float y1, float x2, float y2, FwColor color)` · [ej. 02](../examples/02_ventana_y_figuras)
- `void fw_draw_rect(float x, float y, float w, float h, FwColor color)` · [ej. 02](../examples/02_ventana_y_figuras)
- `void fw_fill_rect(float x, float y, float w, float h, FwColor color)` · [ej. 02](../examples/02_ventana_y_figuras)
- `void fw_draw_circle(float cx, float cy, float radius, FwColor color)` · [ej. 02](../examples/02_ventana_y_figuras)
- `void fw_fill_circle(float cx, float cy, float radius, FwColor color)` · [ej. 02](../examples/02_ventana_y_figuras)
- `void fw_fill_triangle(float x1, float y1, float x2, float y2, float x3, float y3, FwColor color)` · [ej. 02](../examples/02_ventana_y_figuras)
- `void fw_camera_set(float x, float y, float zoom, float rotation_deg)` · [ej. 09](../examples/09_isometrico)
- `void fw_camera_reset(void)` · [ej. 09](../examples/09_isometrico)
- `float fw_screen_to_world_x(float sx, float sy)` · [ej. 18](../examples/18_sonido_avanzado)
- `float fw_screen_to_world_y(float sx, float sy)` · [ej. 18](../examples/18_sonido_avanzado)

**Recorte**

- `void fw_clip_set(int32_t x, int32_t y, int32_t w, int32_t h)` · [ej. 33](../examples/33_mazmorra)
- `void fw_clip_reset(void)` · [ej. 33](../examples/33_mazmorra)


---

## fw_texture.h - Imagenes: carga, dibujo y render-targets.

- `FW_FLIP_NONE = 0`
- `FW_FLIP_V = 2`
- `FW_FILTER_NEAREST = 0` — pixel art
- `FW_FILTER_LINEAR = 1`

**Ciclo de vida**

- `FwTexture fw_texture_load(const char *path)` — png, jpg, bmp... · [ej. 05](../examples/05_sprites)
- `FwTexture fw_texture_load_memory(const void *data, int32_t size)`
- `FwTexture fw_texture_create(int32_t width, int32_t height)` — sirve de target · [ej. 57](../examples/57_shaders)
- `FwTexture fw_texture_from_pixels(int32_t width, int32_t height, const void *pixels)`
- `void fw_texture_update(FwTexture tex, const void *pixels)`
- `void fw_texture_free(FwTexture tex)` · [ej. 68](../examples/68_mods)
- `FwBool fw_texture_is_valid(FwTexture tex)`

**Propiedades**

- `int32_t fw_texture_width(FwTexture tex)` · [ej. 46](../examples/46_pixel_y_retoque)
- `int32_t fw_texture_height(FwTexture tex)` · [ej. 46](../examples/46_pixel_y_retoque)
- `void fw_texture_set_filter(FwTexture tex, int32_t filter)` · [ej. 57](../examples/57_shaders)

**Dibujo**

- `void fw_draw_texture(FwTexture tex, float x, float y)` · [ej. 05](../examples/05_sprites)
- `void fw_draw_texture_ex(FwTexture tex, float src_x, float src_y, float src_w, float src_h, float dst_x, float dst_y, float dst_w, float dst_h, float origin_x, float origin_y, float rotation_deg, int32_t flip, FwColor tint)` · [ej. 05](../examples/05_sprites)
- `void fw_draw_frame(FwTexture sheet, int32_t frame_w, int32_t frame_h, int32_t frame, float x, float y, int32_t flip)` · [ej. 05](../examples/05_sprites)
- `void fw_draw_nine_slice(FwTexture tex, float src_x, float src_y, float src_w, float src_h, float border, float x, float y, float w, float h, FwColor tint)` · [ej. 27](../examples/27_interfaz_completa)

**Render targets: dibujar dentro de una textura**

- `void fw_target_set(FwTexture tex)` — FW_NONE = pantalla · [ej. 57](../examples/57_shaders)


---

## fw_input.h - Teclado, mouse, gamepads y texto.

Modelo de consulta (polling): el estado se actualiza en fw_frame().

```c
down     = mantenido en este frame
pressed  = paso a apretado en este frame
released = paso a suelto en este frame
```

Nota Pascal: las funciones usan prefijo fw_is_/fw_was_ para no chocar con
constantes como FW_KEY_DOWN (Pascal ignora mayusculas).


**Teclas: codigos fisicos (posicion en el teclado, valores USB HID).**

- `FW_KEY_UNKNOWN = 0`
- `FW_KEY_A = 4`
- `FW_KEY_B = 5`
- `FW_KEY_C = 6`
- `FW_KEY_D = 7`
- `FW_KEY_E = 8`
- `FW_KEY_F = 9`
- `FW_KEY_G = 10`
- `FW_KEY_I = 12`
- `FW_KEY_J = 13`
- `FW_KEY_K = 14`
- `FW_KEY_L = 15`
- `FW_KEY_M = 16`
- `FW_KEY_N = 17`
- `FW_KEY_O = 18`
- `FW_KEY_P = 19`
- `FW_KEY_Q = 20`
- `FW_KEY_R = 21`
- `FW_KEY_S = 22`
- `FW_KEY_T = 23`
- `FW_KEY_U = 24`
- `FW_KEY_V = 25`
- `FW_KEY_W = 26`
- `FW_KEY_X = 27`
- `FW_KEY_Y = 28`
- `FW_KEY_Z = 29`
- `FW_KEY_1 = 30`
- `FW_KEY_2 = 31`
- `FW_KEY_3 = 32`
- `FW_KEY_4 = 33`
- `FW_KEY_5 = 34`
- `FW_KEY_6 = 35`
- `FW_KEY_7 = 36`
- `FW_KEY_8 = 37`
- `FW_KEY_9 = 38`
- `FW_KEY_0 = 39`
- `FW_KEY_ENTER = 40`
- `FW_KEY_ESCAPE = 41`
- `FW_KEY_BACKSPACE = 42`
- `FW_KEY_TAB = 43`
- `FW_KEY_SPACE = 44`
- `FW_KEY_MINUS = 45`
- `FW_KEY_EQUALS = 46`
- `FW_KEY_LEFTBRACKET = 47`
- `FW_KEY_RIGHTBRACKET = 48`
- `FW_KEY_BACKSLASH = 49`
- `FW_KEY_SEMICOLON = 51`
- `FW_KEY_APOSTROPHE = 52`
- `FW_KEY_GRAVE = 53`
- `FW_KEY_COMMA = 54`
- `FW_KEY_PERIOD = 55`
- `FW_KEY_SLASH = 56`
- `FW_KEY_CAPSLOCK = 57`
- `FW_KEY_F1 = 58`
- `FW_KEY_F2 = 59`
- `FW_KEY_F3 = 60`
- `FW_KEY_F4 = 61`
- `FW_KEY_F5 = 62`
- `FW_KEY_F6 = 63`
- `FW_KEY_F7 = 64`
- `FW_KEY_F8 = 65`
- `FW_KEY_F9 = 66`
- `FW_KEY_F10 = 67`
- `FW_KEY_F11 = 68`
- `FW_KEY_F12 = 69`
- `FW_KEY_INSERT = 73`
- `FW_KEY_HOME = 74`
- `FW_KEY_PAGEUP = 75`
- `FW_KEY_DELETE = 76`
- `FW_KEY_END = 77`
- `FW_KEY_PAGEDOWN = 78`
- `FW_KEY_RIGHT = 79`
- `FW_KEY_LEFT = 80`
- `FW_KEY_DOWN = 81`
- `FW_KEY_UP = 82`
- `FW_KEY_KP_DIVIDE = 84`
- `FW_KEY_KP_MULTIPLY = 85`
- `FW_KEY_KP_MINUS = 86`
- `FW_KEY_KP_PLUS = 87`
- `FW_KEY_KP_ENTER = 88`
- `FW_KEY_KP_1 = 89`
- `FW_KEY_KP_2 = 90`
- `FW_KEY_KP_3 = 91`
- `FW_KEY_KP_4 = 92`
- `FW_KEY_KP_5 = 93`
- `FW_KEY_KP_6 = 94`
- `FW_KEY_KP_7 = 95`
- `FW_KEY_KP_8 = 96`
- `FW_KEY_KP_9 = 97`
- `FW_KEY_KP_0 = 98`
- `FW_KEY_LCTRL = 224`
- `FW_KEY_LSHIFT = 225`
- `FW_KEY_LALT = 226`
- `FW_KEY_RCTRL = 228`
- `FW_KEY_RSHIFT = 229`
- `FW_KEY_RALT = 230`
- `FW_KEY_COUNT = 512`

**Teclado**

- `FwBool fw_is_key_down(int32_t key)` · [ej. 04](../examples/04_mover_con_teclado)
- `FwBool fw_was_key_pressed(int32_t key)` · [ej. 04](../examples/04_mover_con_teclado)
- `FwBool fw_was_key_released(int32_t key)` · [ej. 28](../examples/28_plataformas_extra)
- `int32_t fw_last_key_pressed(void)` — FW_KEY_UNKNOWN si ninguna · [ej. 15](../examples/15_acciones_y_animaciones)
- `float fw_axis_x(void)` · [ej. 04](../examples/04_mover_con_teclado)
- `float fw_axis_y(void)` · [ej. 04](../examples/04_mover_con_teclado)

**Texto (UTF-8 tipeado en este frame, para cajas de texto)**

- `void fw_text_input_start(void)` · [ej. 07](../examples/07_texto_y_menu)
- `void fw_text_input_stop(void)` · [ej. 07](../examples/07_texto_y_menu)
- `const char *fw_text_input_get(void)` — "" si nada · [ej. 07](../examples/07_texto_y_menu)

**Mouse**

- `FW_MOUSE_LEFT = 1`
- `FW_MOUSE_MIDDLE = 2`
- `FW_MOUSE_RIGHT = 3`
- `FW_MOUSE_X1 = 4` — botones del costado: atras
- `FW_MOUSE_X2 = 5` — adelante
- `float fw_mouse_x(void)` — en coordenadas logicas · [ej. 04](../examples/04_mover_con_teclado)
- `float fw_mouse_y(void)` · [ej. 04](../examples/04_mover_con_teclado)
- `float fw_mouse_dx(void)` — movimiento del frame · [ej. 07](../examples/07_texto_y_menu)
- `float fw_mouse_dy(void)` · [ej. 07](../examples/07_texto_y_menu)
- `float fw_mouse_wheel(void)` — + arriba, - abajo · [ej. 09](../examples/09_isometrico)
- `FwBool fw_is_mouse_down(int32_t button)` · [ej. 22](../examples/22_mapa_generado_y_alcance)
- `FwBool fw_was_mouse_pressed(int32_t button)` · [ej. 04](../examples/04_mover_con_teclado)
- `FwBool fw_was_mouse_released(int32_t button)` · [ej. 19](../examples/19_entidades_y_tiempo_fijo)

**Gamepads (indice 0..3, layout estandar tipo Xbox)**

- `FW_PAD_A = 0`
- `FW_PAD_B = 1`
- `FW_PAD_X = 2`
- `FW_PAD_Y = 3`
- `FW_PAD_BACK = 4`
- `FW_PAD_GUIDE = 5`
- `FW_PAD_START = 6`
- `FW_PAD_LSTICK = 7`
- `FW_PAD_RSTICK = 8`
- `FW_PAD_LSHOULDER = 9`
- `FW_PAD_RSHOULDER = 10`
- `FW_PAD_DPAD_UP = 11`
- `FW_PAD_DPAD_DOWN = 12`
- `FW_PAD_DPAD_LEFT = 13`
- `FW_PAD_DPAD_RIGHT = 14`
- `FW_AXIS_LEFT_X = 0`
- `FW_AXIS_LEFT_Y = 1`
- `FW_AXIS_RIGHT_X = 2`
- `FW_AXIS_RIGHT_Y = 3`
- `FW_AXIS_TRIGGER_L = 4`
- `FW_AXIS_TRIGGER_R = 5`
- `FwBool fw_pad_is_connected(int32_t pad)` · [ej. 04](../examples/04_mover_con_teclado)
- `FwBool fw_is_pad_down(int32_t pad, int32_t button)`
- `FwBool fw_was_pad_pressed(int32_t pad, int32_t button)` · [ej. 04](../examples/04_mover_con_teclado)
- `FwBool fw_was_pad_released(int32_t pad, int32_t button)`
- `float fw_pad_axis(int32_t pad, int32_t axis)` — -1..1, con zona muerta
- `void fw_pad_rumble(int32_t pad, float strength, int32_t duration_ms)`


---

## fw_audio.h - Efectos (sonidos cortos, en memoria) y musica (streaming).

Grupos de volumen: cada sonido pertenece a un grupo (efectos por defecto) y
el menu de opciones regula grupos enteros, aunque ya esten sonando:

```c
fw_sound_set_group(click, FW_AUDIO_UI);
fw_audio_set_group_volume(FW_AUDIO_SFX, 0.5f);
```

Variacion: para que un sonido repetido no canse (pasos, disparos):

```c
fw_sound_set_variation(paso, 0.08f, 0.15f);   // +-8% tono, +-15% volumen
fw_sound_set_max_voices(paso, 3);             // nunca mas de 3 a la vez
```

Sonido en el espacio: suena mas fuerte cerca y del lado en que esta. El
oyente sigue a la camara (o fw_audio_set_listener) y se actualiza solo:

```c
FwVoice v = fw_sound_play_at(explosion, x, y);
fw_voice_set_position(v, x, y);               // si la fuente se mueve
```

Musica: una a la vez, con fundidos o cruzando una con otra:

```c
fw_music_crossfade(musica_jefe, FW_TRUE, 2.0f);
```

La sala: eco (reverberacion) y sonido apagado (detras de una pared, bajo el
agua). Afecta a los efectos, no a la musica; los cambios se oyen suaves.
fw_ambience los cambia solo segun la zona:

```c
fw_audio_set_reverb(0.6f, 0.9f);              // cripta: mucho eco, sala grande
fw_audio_set_muffle(0.8f);                    // bajo el agua
```

Sonidos sin archivo, con una receta (ver fw_synth.c para todas las claves):

```c
FwSound gota = fw_sound_synth("wave=sine freq=700 freq_end=1500 duration=0.09");
FwSound lluvia = fw_sound_synth("wave=noise lowpass=2500 highpass=400 crackle=40 duration=2 loop");
FwSound trueno = fw_sound_synth("wave=brown lowpass=180 duration=3 release=2.5 crackle=6"
                                "|wave=noise lowpass=900 duration=0.4 volume=0.4");
```

- `FW_AUDIO_SFX = 0` — efectos (por defecto)
- `FW_AUDIO_MUSIC = 1` — musica
- `FW_AUDIO_UI = 2` — sonidos de la interfaz
- `FW_AUDIO_VOICE = 3` — dialogos
- `FW_AUDIO_GROUPS = 8` — 4..7 libres para el juego

**Volumen general y por grupo**

- `void fw_audio_set_master_volume(float volume)` — 0..1 · [ej. 06](../examples/06_sonido)
- `float fw_audio_master_volume(void)` · [ej. 06](../examples/06_sonido)
- `void fw_audio_set_group_volume(int32_t group, float volume)` · [ej. 18](../examples/18_sonido_avanzado)
- `float fw_audio_group_volume(int32_t group)`

**Oyente (para fw_sound_play_at)**

- `void fw_audio_set_listener(float x, float y)` — deja de seguir a la camara · [ej. 18](../examples/18_sonido_avanzado)
- `void fw_audio_listener_auto(void)` — vuelve a seguir a la camara · [ej. 18](../examples/18_sonido_avanzado)
- `void fw_audio_set_hearing_range(float pixels)` — mas lejos no se oye (400) · [ej. 18](../examples/18_sonido_avanzado)

**La sala (efectos, no musica)**

- `void fw_audio_set_reverb(float amount, float room)` — 0..1 cuanto eco, 0..1 tamano
- `void fw_audio_set_muffle(float amount)` — 0 claro .. 1 muy apagado
- `float fw_audio_reverb(void)` · [ej. 49](../examples/49_sonido_ambiente)
- `float fw_audio_reverb_room(void)`
- `float fw_audio_muffle(void)` · [ej. 49](../examples/49_sonido_ambiente)
- `void fw_audio_stun(float seconds, float strength)` — 0..1; 0 = se recupera ya · [ej. 87](../examples/87_sonido_en_vivo)
- `float fw_audio_stun_level(void)` · [ej. 87](../examples/87_sonido_en_vivo)
- `void fw_audio_set_ducking(int32_t trigger_group, int32_t lowered_group, float amount)` · [ej. 87](../examples/87_sonido_en_vivo)
- `float fw_audio_duck_level(void)` — 0 nada .. amount · [ej. 87](../examples/87_sonido_en_vivo)
- `void fw_audio_set_speed(float ratio)` — 0.25..4 (deja de seguir)
- `float fw_audio_speed(void)` · [ej. 87](../examples/87_sonido_en_vivo)
- `void fw_audio_follow_time_scale(FwBool on)` · [ej. 87](../examples/87_sonido_en_vivo)

**Efectos**

- `FwSound fw_sound_load(const char *path)` — wav, ogg, mp3 · [ej. 06](../examples/06_sonido)
- `FwSound fw_sound_synth(const char *recipe)` — hecho con una receta; 0 si esta mal · [ej. 49](../examples/49_sonido_ambiente)
- `FwSound fw_sound_sequence(const char *instrument, const char *notes, float bpm, int32_t steps_per_beat)` · [ej. 79](../examples/79_musica_adaptativa)
- `void fw_sound_free(FwSound sound)`
- `void fw_sound_set_group(FwSound sound, int32_t group)` · [ej. 18](../examples/18_sonido_avanzado)
- `void fw_sound_set_variation(FwSound sound, float pitch_range, float volume_range)` · [ej. 18](../examples/18_sonido_avanzado)
- `void fw_sound_set_max_voices(FwSound sound, int32_t count)` — 0 = sin limite · [ej. 18](../examples/18_sonido_avanzado)
- `FwVoice fw_sound_play(FwSound sound)` — volumen 1, centro · [ej. 18](../examples/18_sonido_avanzado)
- `FwVoice fw_sound_play_ex(FwSound sound, float volume, float pan, float pitch, FwBool loop)` — pan -1..1 · [ej. 06](../examples/06_sonido)
- `FwVoice fw_sound_play_at(FwSound sound, float x, float y)` · [ej. 18](../examples/18_sonido_avanzado)

**Control de una instancia sonando**

- `void fw_voice_stop(FwVoice voice)`
- `void fw_voice_set_volume(FwVoice voice, float volume)`
- `void fw_voice_set_position(FwVoice voice, float x, float y)` · [ej. 18](../examples/18_sonido_avanzado)
- `FwBool fw_voice_is_playing(FwVoice voice)`
- `void fw_voice_set_muffle(FwVoice voice, float amount)` — 0..1 detras de algo · [ej. 87](../examples/87_sonido_en_vivo)
- `void fw_voice_set_radio(FwVoice voice, float amount)` — 0..1 como por radio · [ej. 87](../examples/87_sonido_en_vivo)
- `void fw_sound_stop_all(void)`

**Musica (una a la vez)**

- `FwMusic fw_music_load(const char *path)` · [ej. 06](../examples/06_sonido)
- `void fw_music_free(FwMusic music)`
- `void fw_music_play(FwMusic music, FwBool loop, float fade_in_seconds)` · [ej. 06](../examples/06_sonido)
- `void fw_music_crossfade(FwMusic music, FwBool loop, float seconds)` · [ej. 18](../examples/18_sonido_avanzado)
- `void fw_music_stop(float fade_out_seconds)`
- `void fw_music_pause(void)` · [ej. 06](../examples/06_sonido)
- `void fw_music_resume(void)` · [ej. 06](../examples/06_sonido)
- `void fw_music_set_volume(float volume)` — = grupo FW_AUDIO_MUSIC · [ej. 06](../examples/06_sonido)
- `FwBool fw_music_is_playing(void)`
- `FwMusic fw_music_current(void)` — 0 si no hay


---

## fw_text.h - Texto: fuente de depuracion incorporada + fuentes TTF.

- `void fw_draw_debug_text(const char *text, float x, float y, FwColor color)` · [ej. 02](../examples/02_ventana_y_figuras)
- `FwFont fw_font_load(const char *path, float size_px)` · [ej. 07](../examples/07_texto_y_menu)
- `void fw_font_free(FwFont font)`
- `void fw_draw_text(FwFont font, const char *text, float x, float y, FwColor color)` · [ej. 07](../examples/07_texto_y_menu)
- `int32_t fw_text_width(FwFont font, const char *text)` · [ej. 07](../examples/07_texto_y_menu)
- `int32_t fw_text_height(FwFont font)` · [ej. 07](../examples/07_texto_y_menu)
- `FW_ALIGN_LEFT = 0`
- `FW_ALIGN_CENTER = 1`
- `FW_ALIGN_RIGHT = 2`
- `FW_ALIGN_START = 3`
- `FW_ALIGN_END = 4`
- `void fw_draw_text_aligned(FwFont font, const char *text, float x, float y, int32_t align, FwColor color)` · [ej. 07](../examples/07_texto_y_menu)
- `int32_t fw_draw_text_wrapped(FwFont font, const char *text, float x, float y, float max_width, int32_t align, FwColor color)` · [ej. 27](../examples/27_interfaz_completa)
- `int32_t fw_text_wrap_height(FwFont font, const char *text, float max_width)` · [ej. 27](../examples/27_interfaz_completa)
- `int32_t fw_text_line_height(FwFont font)` — alto de renglon (con interlineado) · [ej. 78](../examples/78_accesibilidad)
- `FW_TEXT_AUTO = 0`
- `FW_TEXT_LTR = 1`
- `FW_TEXT_RTL = 2`
- `void fw_font_set_direction(FwFont font, int32_t direction)` · [ej. 70](../examples/70_textos_del_mundo)
- `int32_t fw_font_direction(FwFont font)` · [ej. 70](../examples/70_textos_del_mundo)
- `FwBool fw_font_add_fallback(FwFont font, FwFont fallback)` · [ej. 70](../examples/70_textos_del_mundo)
- `void fw_font_remove_fallback(FwFont font, FwFont fallback)` · [ej. 70](../examples/70_textos_del_mundo)
- `int32_t fw_text_direction(const char *text)` · [ej. 70](../examples/70_textos_del_mundo)
- `const char *fw_text_visual(const char *text, int32_t direction)`


---

## fw_time.h - Tiempo del bucle de juego.

- `float fw_delta(void)` — segundos desde el frame anterior (acotado) · [ej. 01](../examples/01_bucle_basico)
- `float fw_delta_unscaled(void)` — igual pero sin fw_set_time_scale (menus de pausa)
- `double fw_time(void)` — segundos desde fw_init · [ej. 01](../examples/01_bucle_basico)
- `int32_t fw_fps(void)` — FPS medidos · [ej. 01](../examples/01_bucle_basico)
- `int64_t fw_frame_count(void)` · [ej. 01](../examples/01_bucle_basico)
- `void fw_set_target_fps(int32_t fps)` — 0 = sin limite (o vsync) · [ej. 01](../examples/01_bucle_basico)
- `void fw_set_time_scale(float scale)` — camara lenta / pausa (0) · [ej. 11](../examples/11_escenas_y_particulas)
- `float fw_time_scale(void)`
- `void fw_time_freeze(float seconds)` · [ej. 35](../examples/35_equipo_y_habilidades)
- `FwBool fw_time_is_frozen(void)`
- `void fw_sleep_ms(int32_t ms)` · [ej. 84](../examples/84_caja_negra)
- `void fw_set_fixed_step(int32_t steps_per_second)` — 0 = apagado · [ej. 19](../examples/19_entidades_y_tiempo_fijo)
- `FwBool fw_fixed_update(void)` · [ej. 19](../examples/19_entidades_y_tiempo_fijo)
- `float fw_fixed_delta(void)` — segundos de cada paso · [ej. 19](../examples/19_entidades_y_tiempo_fijo)
- `float fw_fixed_alpha(void)` — 0..1: cuanto del proximo paso ya paso (para suavizar el dibujo)
- `int64_t fw_fixed_tick(void)` — pasos dados desde el inicio · [ej. 19](../examples/19_entidades_y_tiempo_fijo)


---

## fw_util.h - Utilidades chicas que todo juego termina necesitando.


**Azar (generador propio, reproducible con semilla)**

- `void fw_random_seed(uint32_t seed)` · [ej. 08](../examples/08_guardar_record)
- `uint32_t fw_random_randomize(void)` · [ej. 29](../examples/29_red)
- `uint32_t fw_random_state(void)` · [ej. 31](../examples/31_partidas)
- `int32_t fw_random_int(int32_t min, int32_t max)` — inclusivo · [ej. 11](../examples/11_escenas_y_particulas)
- `float fw_random_float(float min, float max)` · [ej. 06](../examples/06_sonido)
- `int32_t fw_random_pick(const char *weights)` · [ej. 33](../examples/33_mazmorra)
- `void fw_noise_seed(uint32_t seed)`
- `float fw_noise(float x, float y)` · [ej. 24](../examples/24_luces_y_sombras)
- `float fw_noise_fractal(float x, float y, int32_t octaves)` · [ej. 58](../examples/58_pantalla_de_carga)

**Colisiones simples**

- `FwBool fw_rects_overlap(float x1, float y1, float w1, float h1, float x2, float y2, float w2, float h2)` · [ej. 13](../examples/13_plataformas)
- `FwBool fw_circles_overlap(float x1, float y1, float r1, float x2, float y2, float r2)` · [ej. 05](../examples/05_sprites)
- `FwBool fw_point_in_rect(float px, float py, float x, float y, float w, float h)` · [ej. 07](../examples/07_texto_y_menu)
- `const char *fw_base_path(void)` — carpeta del ejecutable
- `const char *fw_save_path(const char *org, const char *app)` — para guardar: la crea · [ej. 08](../examples/08_guardar_record)
- `FwBool fw_file_exists(const char *path)` · [ej. 08](../examples/08_guardar_record)
- `const char *fw_file_read_text(const char *path)` · [ej. 08](../examples/08_guardar_record)
- `FwBool fw_file_write_text(const char *path, const char *text)` — reemplaza · [ej. 08](../examples/08_guardar_record)
- `float fw_parse_number(const char *text, float fallback)` · [ej. 28](../examples/28_plataformas_extra)


---

## fw_math.h - Ayudas de movimiento para no pelear con trigonometria.

Angulos en grados: 0 = derecha, 90 = abajo (como la pantalla).
Las funciones que darian dos valores vienen en pares _x / _y.

- `float fw_lerp(float a, float b, float t)` — a + (b-a)*t · [ej. 12](../examples/12_tweens)
- `float fw_clamp(float value, float min, float max)` · [ej. 09](../examples/09_isometrico)
- `float fw_distance(float x1, float y1, float x2, float y2)` · [ej. 10](../examples/10_caminos_y_mapas)
- `float fw_angle_to(float x1, float y1, float x2, float y2)` — grados · [ej. 24](../examples/24_luces_y_sombras)
- `float fw_dir_x(float angle_deg)` — cos: paso en x para ese angulo · [ej. 24](../examples/24_luces_y_sombras)
- `float fw_dir_y(float angle_deg)` — sin · [ej. 24](../examples/24_luces_y_sombras)
- `float fw_angle_difference(float from, float to)` · [ej. 34](../examples/34_duelo)
- `float fw_rotate_towards(float angle, float target, float max_step)` · [ej. 34](../examples/34_duelo)
- `float fw_move_towards(float current, float target, float max_step)`
- `float fw_move_towards_x(float x, float y, float target_x, float target_y, float max_step)` · [ej. 09](../examples/09_isometrico)
- `float fw_move_towards_y(float x, float y, float target_x, float target_y, float max_step)` · [ej. 09](../examples/09_isometrico)
- `void fw_camera_follow(float x, float y, float speed)` · [ej. 09](../examples/09_isometrico)
- `void fw_camera_set_bounds(float x, float y, float w, float h)` · [ej. 13](../examples/13_plataformas)
- `float fw_camera_x(void)` · [ej. 09](../examples/09_isometrico)
- `float fw_camera_y(void)` · [ej. 09](../examples/09_isometrico)
- `float fw_camera_zoom(void)` · [ej. 09](../examples/09_isometrico)
- `void fw_camera_edge_scroll(float speed, float margin)` · [ej. 23](../examples/23_estrategia_tiempo_real)
- `void fw_camera_set_deadzone(float w, float h)` · [ej. 28](../examples/28_plataformas_extra)
- `void fw_camera_shake(float strength, float seconds)` · [ej. 28](../examples/28_plataformas_extra)
- `FwBool fw_camera_is_shaking(void)`
- `void fw_camera_drag(int32_t button)` · [ej. 23](../examples/23_estrategia_tiempo_real)


---

## fw_iso.h - Mundo isometrico: el juego piensa en CASILLAS, fw hace la matematica.

```c
fw_iso_setup(32, 16);                     // rombo de 32x16 px
fw_iso_draw_floor(pasto, col, row);       // piso: siempre detras
fw_iso_draw_block(cubo, col, row, 0);     // bloques: se ordenan solos
fw_iso_draw_sprite(heroe, x, y, 0, flip); // por los pies, en el centro de la casilla
fw_iso_mouse_col() / fw_iso_mouse_row()   // casilla bajo el mouse (con camara y zoom)
```

Coordenadas: col crece hacia abajo-derecha, row hacia abajo-izquierda.
Se aceptan decimales (col = 3.5) para moverse suave entre casillas.
z = altura en pixeles (sube en pantalla).

Orden de dibujo AUTOMATICO: lo isometrico se acumula y se dibuja ordenado
(atras -> adelante) apenas se dibuja otra cosa (HUD, texto...) o al final
del frame. No hace falta ordenar nada a mano.


**Configuracion**

- `void fw_iso_setup(int32_t tile_w, int32_t tile_h)` — default 32x16 · [ej. 09](../examples/09_isometrico)
- `void fw_iso_set_origin(float x, float y)` — donde cae la casilla (0,0)
- `void fw_iso_set_reveal(float col, float row, float z, float radius, float alpha)` · [ej. 44](../examples/44_capas_y_paredes)
- `float fw_iso_to_world_x(float col, float row, float z)` · [ej. 09](../examples/09_isometrico)
- `float fw_iso_to_world_y(float col, float row, float z)` · [ej. 09](../examples/09_isometrico)
- `float fw_iso_col_at(float world_x, float world_y)` — con decimales · [ej. 34](../examples/34_duelo)
- `float fw_iso_row_at(float world_x, float world_y)` · [ej. 34](../examples/34_duelo)
- `int32_t fw_iso_mouse_col(void)` · [ej. 09](../examples/09_isometrico)
- `int32_t fw_iso_mouse_row(void)` · [ej. 09](../examples/09_isometrico)
- `void fw_iso_draw_floor(FwTexture tex, float col, float row)` · [ej. 09](../examples/09_isometrico)
- `void fw_iso_draw_block(FwTexture tex, float col, float row, float z)` · [ej. 09](../examples/09_isometrico)
- `void fw_iso_draw_sprite(FwTexture tex, float col, float row, float z, int32_t flip)` · [ej. 09](../examples/09_isometrico)
- `void fw_iso_draw_frame(FwTexture sheet, int32_t frame_w, int32_t frame_h, int32_t frame, float col, float row, float z, int32_t flip)` · [ej. 09](../examples/09_isometrico)
- `void fw_iso_draw_anim(FwAnimator anim, float col, float row, float z, int32_t flip)` · [ej. 38](../examples/38_aseprite)
- `void fw_iso_draw_diamond(float col, float row, float z, FwColor color, FwBool filled)` · [ej. 09](../examples/09_isometrico)
- `void fw_iso_draw_box(float col, float row, float z, float size, float height, FwColor color)` · [ej. 33](../examples/33_mazmorra)
- `void fw_iso_flush(void)` · [ej. 38](../examples/38_aseprite)


---

## fw_grid.h - Mapas de casillas y busqueda de caminos (A*).

Un mapa se puede escribir como TEXTO (assets/mapa.txt), una letra por casilla:

```c
  ##########
  #..@...T.#        cada caracter es una casilla; vos decidis que significa
  #..####..#

FwGrid mapa = fw_grid_load("assets/mapa.txt");
if (fw_grid_is(mapa, col, fila, "#T")) ...          // hay pared o arbol?
int c = fw_grid_find_col(mapa, "@"), f = fw_grid_find_row(mapa, "@");

// Camino de (c,f) a (destino) pisando solo '.' y '@', sin diagonales:
int pasos = fw_grid_find_path(mapa, c, f, dc, df, ".@", FW_FALSE);
for (int i = 0; i < pasos; i++)  fw_path_col(i), fw_path_row(i) ...
```

El valor de cada casilla es un entero (el codigo del caracter en los mapas
de texto: en Python ord('#'), en Pascal Ord('#')). Fuera del mapa vale 0.

HEXAGONOS: el mismo mapa (columnas y filas, tambien desde texto) con
casillas hexagonales. Las filas impares van corridas media casilla:


```c
fw_grid_set_shape(mapa, FW_GRID_HEX);
fw_grid_set_cell_size(mapa, 28, 32);              // ancho y alto del hexagono
int c = fw_grid_mouse_col(mapa), f = fw_grid_mouse_row(mapa);
fw_grid_draw_cell(mapa, c, f, FW_YELLOW, FW_FALSE);
```

Caminos, vecinos, distancias y la niebla (fw_fog.h) se adaptan solos.


**Crear / cargar / liberar**

- `FwGrid fw_grid_create(int32_t cols, int32_t rows, int32_t fill)` · [ej. 22](../examples/22_mapa_generado_y_alcance)
- `FwGrid fw_grid_load(const char *path)` — texto: una fila por linea · [ej. 10](../examples/10_caminos_y_mapas)
- `FwGrid fw_grid_from_text(const char *text)` · [ej. 44](../examples/44_capas_y_paredes)
- `FwBool fw_grid_save(FwGrid grid, const char *path)` — texto como el de fw_grid_load
- `void fw_grid_free(FwGrid grid)` · [ej. 10](../examples/10_caminos_y_mapas)
- `int32_t fw_grid_cols(FwGrid grid)` · [ej. 10](../examples/10_caminos_y_mapas)
- `int32_t fw_grid_rows(FwGrid grid)` · [ej. 10](../examples/10_caminos_y_mapas)

**Casillas**

- `int32_t fw_grid_get(FwGrid grid, int32_t col, int32_t row)` · [ej. 21](../examples/21_hexagonos_y_niebla)
- `void fw_grid_set(FwGrid grid, int32_t col, int32_t row, int32_t value)` · [ej. 14](../examples/14_isometrico_tiled)
- `FwBool fw_grid_is(FwGrid grid, int32_t col, int32_t row, const char *chars)` — valor es uno de chars · [ej. 10](../examples/10_caminos_y_mapas)
- `FwBool fw_grid_inside(FwGrid grid, int32_t col, int32_t row)` · [ej. 10](../examples/10_caminos_y_mapas)
- `int32_t fw_grid_find_col(FwGrid grid, const char *chars)` · [ej. 10](../examples/10_caminos_y_mapas)
- `int32_t fw_grid_find_row(FwGrid grid, const char *chars)` · [ej. 10](../examples/10_caminos_y_mapas)
- `int32_t fw_grid_find_path(FwGrid grid, int32_t from_col, int32_t from_row, int32_t to_col, int32_t to_row, const char *walkable, FwBool diagonal)` · [ej. 10](../examples/10_caminos_y_mapas)
- `int32_t fw_grid_find_path_fast(FwGrid grid, int32_t from_col, int32_t from_row, int32_t to_col, int32_t to_row, const char *walkable, FwBool diagonal)` · [ej. 32](../examples/32_mapas_grandes)
- `void fw_grid_prepare_paths(FwGrid grid, const char *walkable, FwBool diagonal)` · [ej. 32](../examples/32_mapas_grandes)
- `void fw_grid_set_cluster_size(FwGrid grid, int32_t cells)` — 4..64, 16 por defecto
- `FwBool fw_grid_to_data(FwGrid grid, FwData data, const char *path)` · [ej. 31](../examples/31_partidas)
- `FwGrid fw_grid_from_data(FwData data, const char *path)` — mapa nuevo; 0 si falla · [ej. 31](../examples/31_partidas)
- `int32_t fw_path_col(int32_t step)` — step 0 = primer paso · [ej. 10](../examples/10_caminos_y_mapas)
- `int32_t fw_path_row(int32_t step)` · [ej. 10](../examples/10_caminos_y_mapas)

**Forma de las casillas**

- `FW_GRID_SQUARE = 0` — cuadradas (por defecto)
- `FW_GRID_HEX = 1` — hexagonos con punta arriba, filas impares corridas
- `FW_GRID_ISO = 2` — rombos isometricos, alineados con fw_iso (32x16)
- `void fw_grid_set_shape(FwGrid grid, int32_t shape)` · [ej. 21](../examples/21_hexagonos_y_niebla)
- `int32_t fw_grid_shape(FwGrid grid)`
- `void fw_grid_set_cell_size(FwGrid grid, float width, float height)` · [ej. 21](../examples/21_hexagonos_y_niebla)
- `void fw_grid_set_origin(FwGrid grid, float x, float y)` · [ej. 31](../examples/31_partidas)
- `float fw_grid_cell_x(FwGrid grid, int32_t col, int32_t row)` — centro · [ej. 21](../examples/21_hexagonos_y_niebla)
- `float fw_grid_cell_y(FwGrid grid, int32_t col, int32_t row)` · [ej. 21](../examples/21_hexagonos_y_niebla)
- `int32_t fw_grid_col_at(FwGrid grid, float x, float y)` — puede caer fuera: fw_grid_inside · [ej. 22](../examples/22_mapa_generado_y_alcance)
- `int32_t fw_grid_row_at(FwGrid grid, float x, float y)` · [ej. 22](../examples/22_mapa_generado_y_alcance)
- `int32_t fw_grid_mouse_col(FwGrid grid)` — casilla bajo el mouse (con camara) · [ej. 21](../examples/21_hexagonos_y_niebla)
- `int32_t fw_grid_mouse_row(FwGrid grid)` · [ej. 21](../examples/21_hexagonos_y_niebla)
- `void fw_grid_draw_cell(FwGrid grid, int32_t col, int32_t row, FwColor color, FwBool filled)` · [ej. 21](../examples/21_hexagonos_y_niebla)
- `int32_t fw_grid_directions(FwGrid grid)`
- `int32_t fw_grid_neighbor_col(FwGrid grid, int32_t col, int32_t row, int32_t dir)`
- `int32_t fw_grid_neighbor_row(FwGrid grid, int32_t col, int32_t row, int32_t dir)`
- `int32_t fw_grid_distance(FwGrid grid, int32_t col1, int32_t row1, int32_t col2, int32_t row2)` · [ej. 22](../examples/22_mapa_generado_y_alcance)
- `FwBool fw_grid_can_see(FwGrid grid, int32_t col1, int32_t row1, int32_t col2, int32_t row2, const char *blockers)` · [ej. 33](../examples/33_mazmorra)
- `void fw_grid_set_cost(FwGrid grid, const char *chars, int32_t cost)` — 1..1000 · [ej. 22](../examples/22_mapa_generado_y_alcance)
- `int32_t fw_grid_cost(FwGrid grid, int32_t col, int32_t row)` · [ej. 22](../examples/22_mapa_generado_y_alcance)
- `float fw_path_cost(void)` — del ultimo camino · [ej. 22](../examples/22_mapa_generado_y_alcance)
- `float fw_path_step_cost(int32_t step)` · [ej. 42](../examples/42_turnos)
- `int32_t fw_path_steps_within(float points)` · [ej. 42](../examples/42_turnos)
- `int32_t fw_grid_reach(FwGrid grid, int32_t col, int32_t row, float max_cost, const char *walkable, FwBool diagonal)` — sin el origen · [ej. 22](../examples/22_mapa_generado_y_alcance)
- `int32_t fw_reach_col(int32_t index)` · [ej. 22](../examples/22_mapa_generado_y_alcance)
- `int32_t fw_reach_row(int32_t index)` · [ej. 22](../examples/22_mapa_generado_y_alcance)
- `float fw_reach_cost(int32_t col, int32_t row)` — -1 si no llega
- `FwBool fw_reach_contains(int32_t col, int32_t row)` · [ej. 22](../examples/22_mapa_generado_y_alcance)
- `FwBool fw_grid_area_is(FwGrid grid, int32_t col, int32_t row, int32_t cols, int32_t rows, const char *chars)` · [ej. 23](../examples/23_estrategia_tiempo_real)
- `void fw_grid_fill_area(FwGrid grid, int32_t col, int32_t row, int32_t cols, int32_t rows, int32_t value)` · [ej. 23](../examples/23_estrategia_tiempo_real)
- `FwBool fw_grid_draw_footprint(FwGrid grid, int32_t col, int32_t row, int32_t cols, int32_t rows, const char *chars, FwColor ok, FwColor bad)` · [ej. 41](../examples/41_edificios)

**Colores (para fw_grid_draw y el minimapa)**

- `void fw_grid_set_color(FwGrid grid, const char *chars, FwColor color)` · [ej. 22](../examples/22_mapa_generado_y_alcance)
- `void fw_grid_draw(FwGrid grid)` — las casillas que se ven, rellenas · [ej. 22](../examples/22_mapa_generado_y_alcance)
- `float fw_grid_world_width(FwGrid grid)` — tamano del mapa en el mundo · [ej. 22](../examples/22_mapa_generado_y_alcance)
- `float fw_grid_world_height(FwGrid grid)` · [ej. 22](../examples/22_mapa_generado_y_alcance)
- `void fw_grid_generate(FwGrid grid, uint32_t seed, float scale, const char *chars)` · [ej. 22](../examples/22_mapa_generado_y_alcance)
- `void fw_grid_noise(FwGrid grid, uint32_t seed, float scale, const char *chars)` · [ej. 62](../examples/62_mundo_sin_fin)
- `void fw_grid_cave(FwGrid grid, uint32_t seed, float fill, const char *wall, const char *floor_, int32_t steps)` · [ej. 22](../examples/22_mapa_generado_y_alcance)
- `int32_t fw_grid_dungeon(FwGrid grid, uint32_t seed, int32_t rooms, int32_t min_size, int32_t max_size, const char *wall, const char *floor_)` · [ej. 33](../examples/33_mazmorra)
- `int32_t fw_room_count(void)` · [ej. 33](../examples/33_mazmorra)
- `int32_t fw_room_col(int32_t index)` — esquina de arriba a la izquierda · [ej. 33](../examples/33_mazmorra)
- `int32_t fw_room_row(int32_t index)` · [ej. 33](../examples/33_mazmorra)
- `int32_t fw_room_cols(int32_t index)` — tamano en casillas · [ej. 33](../examples/33_mazmorra)
- `int32_t fw_room_rows(int32_t index)` · [ej. 33](../examples/33_mazmorra)
- `int32_t fw_room_center_col(int32_t index)` · [ej. 33](../examples/33_mazmorra)
- `int32_t fw_room_center_row(int32_t index)` · [ej. 33](../examples/33_mazmorra)
- `int32_t fw_dungeon_reserve(int32_t cols, int32_t rows)` · [ej. 89](../examples/89_mazmorra_viva)
- `void fw_dungeon_set_corridor_width(int32_t cells)` · [ej. 89](../examples/89_mazmorra_viva)
- `int32_t fw_room_reserved(int32_t index)` · [ej. 89](../examples/89_mazmorra_viva)
- `int32_t fw_room_find_reserved(int32_t number)` · [ej. 89](../examples/89_mazmorra_viva)
- `FwBool fw_grid_stamp(FwGrid grid, FwGrid piece, int32_t col, int32_t row, const char *skip)` · [ej. 89](../examples/89_mazmorra_viva)


---

## fw_scene.h - Escenas (pantallas): menu -> juego -> game over, con fundido.

Sin callbacks: cada escena es un numero y el bucle pregunta cual toca.


```c
enum { MENU, JUEGO, FIN };                  // MENU = 0 es la inicial
while (fw_frame()) {
    switch (fw_scene_current()) {
    case MENU:
        if (fw_scene_entered()) { ...preparar el menu... }   // 1er frame
        if (fw_was_key_pressed(FW_KEY_RETURN)) fw_scene_go(JUEGO);
        break;
    case JUEGO: ...
    }
}
```

fw_scene_go cambia con un fundido (por defecto 0.4 s a negro): la escena
vieja se oscurece, se cambia a la mitad y la nueva aparece. El fundido lo
dibuja fw encima de todo. Mientras dura, fw_scene_changing() es verdadero
(para ignorar teclas).

Pausa y ventanas encima: fw_scene_push(PAUSA) apila una escena sin perder
la de abajo; fw_scene_pop() vuelve (sin fundido y sin "entered").
fw_scene_below() dice cual quedo abajo, para dibujarla congelada.

- `void fw_scene_go(int32_t scene)` — cambiar (con fundido) · [ej. 11](../examples/11_escenas_y_particulas)
- `int32_t fw_scene_current(void)` · [ej. 11](../examples/11_escenas_y_particulas)
- `int32_t fw_scene_previous(void)` — -1 si no hubo
- `FwBool fw_scene_entered(void)` — verdadero solo el 1er frame · [ej. 11](../examples/11_escenas_y_particulas)
- `float fw_scene_time(void)` — segundos desde que se entro · [ej. 11](../examples/11_escenas_y_particulas)
- `FwBool fw_scene_changing(void)` — hay un fundido en curso
- `void fw_scene_set_fade(float seconds, FwColor color)` — 0 = cambio en seco
- `void fw_scene_push(int32_t scene)` — encima, recordando la de abajo · [ej. 11](../examples/11_escenas_y_particulas)
- `void fw_scene_pop(void)` · [ej. 11](../examples/11_escenas_y_particulas)
- `int32_t fw_scene_below(void)` — -1 si no hay nada apilado · [ej. 11](../examples/11_escenas_y_particulas)


---

## fw_particles.h - Particulas: explosiones, humo, fuego, brillos, nieve.

```c
FwEmitter boom = fw_emitter_create(FW_PARTICLES_EXPLOSION);
...
fw_emitter_set_position(boom, x, y);
fw_emitter_burst(boom, 40);          // una explosion de 40 particulas
...
fw_emitter_draw(boom);               // cada frame, donde quieras en el orden
```

Emision continua (fuego, humo): fw_emitter_set_rate(e, 30) = 30 por segundo
desde la posicion (o un area: fw_emitter_set_area). Los presets ya traen una.
Las particulas se mueven solas cada frame (respetan fw_set_time_scale);
vos solo las dibujas. Coordenadas de mundo: la camara las afecta.
Angulos en grados: 0 = derecha, 90 = abajo, 270 = arriba.

- `FW_PARTICLES_BASIC = 0`
- `FW_PARTICLES_EXPLOSION = 1` — rafaga naranja hacia todos lados
- `FW_PARTICLES_SMOKE = 2` — continuo: gris que sube y se agranda
- `FW_PARTICLES_FIRE = 3` — continuo: llamas aditivas
- `FW_PARTICLES_SPARKLE = 4` — brillos chiquitos (estelas, monedas)
- `FW_PARTICLES_SNOW = 5` — continuo: copos que caen en un area
- `FwEmitter fw_emitter_create(int32_t preset)` · [ej. 11](../examples/11_escenas_y_particulas)
- `void fw_emitter_free(FwEmitter e)`
- `void fw_emitter_set_position(FwEmitter e, float x, float y)` · [ej. 11](../examples/11_escenas_y_particulas)
- `void fw_emitter_set_area(FwEmitter e, float w, float h)` — nacen al azar en w x h centrado
- `void fw_emitter_set_rate(FwEmitter e, float per_second)` — 0 = solo rafagas · [ej. 11](../examples/11_escenas_y_particulas)
- `void fw_emitter_set_direction(FwEmitter e, float angle_deg, float spread_deg)`
- `void fw_emitter_set_speed(FwEmitter e, float min, float max)` — pixeles/segundo
- `void fw_emitter_set_life(FwEmitter e, float min, float max)` — segundos · [ej. 11](../examples/11_escenas_y_particulas)
- `void fw_emitter_set_size(FwEmitter e, float start, float end)`
- `void fw_emitter_set_colors(FwEmitter e, FwColor start, FwColor end)` — con alfa · [ej. 11](../examples/11_escenas_y_particulas)
- `void fw_emitter_set_gravity(FwEmitter e, float gx, float gy)` · [ej. 11](../examples/11_escenas_y_particulas)
- `void fw_emitter_set_texture(FwEmitter e, FwTexture tex)` — FW_NONE = cuadrados
- `void fw_emitter_set_additive(FwEmitter e, FwBool additive)` — brilla al superponerse
- `void fw_emitter_burst(FwEmitter e, int32_t count)` · [ej. 11](../examples/11_escenas_y_particulas)
- `void fw_emitter_clear(FwEmitter e)` · [ej. 11](../examples/11_escenas_y_particulas)
- `int32_t fw_emitter_count(FwEmitter e)` — particulas vivas
- `void fw_emitter_draw(FwEmitter e)` · [ej. 11](../examples/11_escenas_y_particulas)


---

## fw_tween.h - Animar valores con curvas suaves (tweens / easing).

Forma rapida: un tween es un numero que va de 'from' a 'to' en 'seconds'.

```c
FwTween entrar = fw_tween_create(-100, 80, 0.8f, FW_EASE_OUT_BACK, FW_TWEEN_ONCE);
...
fw_draw_text(fuente, "Jugar", fw_tween_value(entrar), 60, FW_WHITE);
```

fw lo avanza solo cada frame (respeta fw_set_time_scale).

Forma manual: fw_ease(curva, t) con t de 0 a 1 devuelve el t "curvado":

```c
x = fw_lerp(desde, hasta, fw_ease(FW_EASE_OUT_BOUNCE, t));
```

- `FW_EASE_LINEAR = 0`
- `FW_EASE_IN_QUAD = 1` — arranca lento
- `FW_EASE_OUT_QUAD = 2` — frena al final
- `FW_EASE_IN_OUT_QUAD = 3`
- `FW_EASE_IN_CUBIC = 4`
- `FW_EASE_OUT_CUBIC = 5`
- `FW_EASE_IN_OUT_CUBIC = 6`
- `FW_EASE_IN_OUT_SINE = 7` — suave, ideal para ir y volver
- `FW_EASE_OUT_BACK = 8` — se pasa un poco y vuelve (menus)
- `FW_EASE_OUT_ELASTIC = 9` — resorte
- `FW_EASE_OUT_BOUNCE = 10` — rebota al llegar
- `FW_EASE_COUNT = 11`
- `FW_TWEEN_ONCE = 0` — llega y se queda
- `FW_TWEEN_LOOP = 1` — vuelve a empezar
- `FW_TWEEN_PINGPONG = 2` — va y vuelve
- `float fw_ease(int32_t ease, float t)` · [ej. 12](../examples/12_tweens)
- `FwTween fw_tween_create(float from, float to, float seconds, int32_t ease, int32_t repeat)` · [ej. 12](../examples/12_tweens)
- `void fw_tween_free(FwTween tween)`
- `float fw_tween_value(FwTween tween)` · [ej. 12](../examples/12_tweens)
- `float fw_tween_progress(FwTween tween)` — 0..1 sin curva
- `FwBool fw_tween_done(FwTween tween)` — termino (solo ONCE)
- `void fw_tween_restart(FwTween tween)` · [ej. 12](../examples/12_tweens)
- `void fw_tween_set_delay(FwTween tween, float seconds)` — espera antes de arrancar · [ej. 12](../examples/12_tweens)
- `void fw_tween_set_range(FwTween tween, float from, float to)` — y reinicia


---

## fw_tilemap.h - Mapas hechos con Tiled (https://www.mapeditor.org), de

cualquier tamano: se dibuja solo la parte que ve la camara.


```c
FwTilemap mapa = fw_tilemap_load("assets/nivel.tmx");
fw_camera_set_bounds(0, 0, fw_tilemap_width(mapa), fw_tilemap_height(mapa));
while (fw_frame()) {
    fw_camera_follow(jugador_x, jugador_y, 6);   // el mapa "corre"
    fw_tilemap_draw(mapa);
}
```

Soportado (lo que Tiled guarda por defecto):

```c
- mapas ortogonales .tmx, capas de tiles en formato CSV
- tilesets embebidos o externos (.tsx) con una imagen; margin/spacing
- tiles volteados (horizontal/vertical)
- capas de objetos: nombre, tipo/clase y rectangulo de cada objeto
  (puntos de inicio, monedas, meta, zonas...)
- mapas ISOMETRICOS (ver abajo)
- propiedades propias (Custom Properties) del mapa, capas, objetos y tiles
- tiles animados (Tiled: Tileset > Editor de animacion): se animan solos
- formas de tile para la fisica: rampas, escaleras, plataformas (ver abajo)
```

No soportado: mapas infinitos, capas comprimidas (base64/zlib).
En Tiled: Mapa > Propiedades > Formato de capa: CSV.

Mapas isometricos: al cargarlos fw configura fw_iso (tamano y origen), asi
fw_iso_draw_*, fw_iso_mouse_col/row y las casillas del mapa coinciden.
fw_tilemap_draw dibuja la PRIMERA capa como piso y las demas ordenadas con
los personajes (un arbol del mapa tapa al heroe que pasa por detras).
El rombo del mapa entra en el rectangulo (0, 0, width, height):

```c
fw_camera_set_bounds(0, 0, fw_tilemap_width(m), fw_tilemap_height(m));
```

Coordenadas: el mapa empieza en (0,0) del mundo; los tiles valen su "gid"
(0 = vacio), el numero que usa Tiled.

- `FwTilemap fw_tilemap_load(const char *tmx_path)` · [ej. 13](../examples/13_plataformas)
- `FwTilemap fw_tilemap_load_ldtk(const char *ldtk_path, const char *level)` · [ej. 65](../examples/65_ldtk)
- `void fw_tilemap_free(FwTilemap map)` · [ej. 65](../examples/65_ldtk)
- `int32_t fw_tilemap_width(FwTilemap map)` — en pixeles · [ej. 13](../examples/13_plataformas)
- `int32_t fw_tilemap_height(FwTilemap map)` · [ej. 13](../examples/13_plataformas)
- `int32_t fw_tilemap_cols(FwTilemap map)` — en tiles · [ej. 14](../examples/14_isometrico_tiled)
- `int32_t fw_tilemap_rows(FwTilemap map)` · [ej. 14](../examples/14_isometrico_tiled)
- `int32_t fw_tilemap_tile_width(FwTilemap map)` · [ej. 65](../examples/65_ldtk)
- `int32_t fw_tilemap_tile_height(FwTilemap map)` · [ej. 65](../examples/65_ldtk)
- `void fw_tilemap_draw(FwTilemap map)` · [ej. 13](../examples/13_plataformas)
- `void fw_tilemap_draw_layer(FwTilemap map, int32_t layer)` — iso: como piso
- `void fw_tilemap_draw_layer_sorted(FwTilemap map, int32_t layer)` — iso: ordenada con fw_iso
- `FwBool fw_tilemap_is_isometric(FwTilemap map)`
- `int32_t fw_tilemap_layer_count(FwTilemap map)` · [ej. 65](../examples/65_ldtk)
- `int32_t fw_tilemap_layer_find(FwTilemap map, const char *name)` — -1 si no esta · [ej. 13](../examples/13_plataformas)
- `const char *fw_tilemap_layer_name(FwTilemap map, int32_t layer)`
- `void fw_tilemap_layer_set_visible(FwTilemap map, int32_t layer, FwBool visible)`
- `int32_t fw_tilemap_get(FwTilemap map, int32_t layer, int32_t col, int32_t row)` · [ej. 14](../examples/14_isometrico_tiled)
- `void fw_tilemap_set(FwTilemap map, int32_t layer, int32_t col, int32_t row, int32_t gid)`
- `int32_t fw_tilemap_get_at(FwTilemap map, int32_t layer, float world_x, float world_y)` · [ej. 28](../examples/28_plataformas_extra)
- `FwGrid fw_tilemap_layer_to_grid(FwTilemap map, int32_t layer)` · [ej. 14](../examples/14_isometrico_tiled)
- `int32_t fw_tilemap_object_count(FwTilemap map)` · [ej. 13](../examples/13_plataformas)
- `int32_t fw_tilemap_object_find(FwTilemap map, const char *name)` — -1 si no esta · [ej. 13](../examples/13_plataformas)
- `const char *fw_tilemap_object_name(FwTilemap map, int32_t index)`
- `const char *fw_tilemap_object_type(FwTilemap map, int32_t index)` — "type" o "class" · [ej. 13](../examples/13_plataformas)
- `float fw_tilemap_object_x(FwTilemap map, int32_t index)` · [ej. 13](../examples/13_plataformas)
- `float fw_tilemap_object_y(FwTilemap map, int32_t index)` · [ej. 13](../examples/13_plataformas)
- `float fw_tilemap_object_w(FwTilemap map, int32_t index)` · [ej. 13](../examples/13_plataformas)
- `float fw_tilemap_object_h(FwTilemap map, int32_t index)` · [ej. 13](../examples/13_plataformas)
- `float fw_tilemap_object_col(FwTilemap map, int32_t index)` · [ej. 14](../examples/14_isometrico_tiled)
- `float fw_tilemap_object_row(FwTilemap map, int32_t index)` · [ej. 14](../examples/14_isometrico_tiled)
- `const char *fw_tilemap_property(FwTilemap map, const char *name)` · [ej. 28](../examples/28_plataformas_extra)
- `const char *fw_tilemap_layer_property(FwTilemap map, int32_t layer, const char *name)`
- `const char *fw_tilemap_object_property(FwTilemap map, int32_t index, const char *name)` · [ej. 28](../examples/28_plataformas_extra)
- `const char *fw_tilemap_tile_property(FwTilemap map, int32_t gid, const char *name)`
- `int32_t fw_tilemap_tile_frame(FwTilemap map, int32_t gid)`
- `FW_TILE_NORMAL = 0`
- `FW_TILE_SOLID = 1`
- `FW_TILE_ONEWAY = 2`
- `FW_TILE_SLOPE_UP = 3`
- `FW_TILE_SLOPE_DOWN = 4`
- `FW_TILE_SLOPE_UP_LOW = 5`
- `FW_TILE_SLOPE_UP_HIGH = 6`
- `FW_TILE_SLOPE_DOWN_HIGH = 7`
- `FW_TILE_SLOPE_DOWN_LOW = 8`
- `FW_TILE_LADDER = 9`
- `FW_TILE_EMPTY = 10`
- `void fw_tilemap_set_tile_shape(FwTilemap map, int32_t gid, int32_t shape)`
- `int32_t fw_tilemap_tile_shape(FwTilemap map, int32_t gid)` · [ej. 28](../examples/28_plataformas_extra)


---

## fw_physics.h - Cuerpos con fisica simple de plataformas (cajas que no rotan).

```c
FwBody yo = fw_body_create(x, y, 12, 14);       // caja de 12x14
fw_body_set_gravity(yo, 900, 400);              // cae; maximo 400 px/s
fw_body_set_tilemap(yo, mapa, suelo, plataformas);  // choca con esas capas
while (fw_frame()) {
    fw_body_set_velocity_x(yo, fw_axis_x() * 100);
    if (fw_body_on_floor(yo) && fw_was_key_pressed(FW_KEY_SPACE))
        fw_body_set_velocity_y(yo, -300);        // saltar
    dibujar en fw_body_x(yo), fw_body_y(yo)
}
```

fw mueve los cuerpos solo, al principio de cada frame (respeta
fw_set_time_scale), sin atravesar paredes aunque vayan rapido.
 - capa solida: cualquier tile distinto de 0 frena por todos lados
 - capa de plataformas (one-way): se atraviesan desde abajo y de costado,

```c
 y se puede parar encima; -1 = ninguna
```

Bajar de una plataforma: fw_body_drop_through(cuerpo).

Ayudas de salto (para que se sienta bien, sin programarlo en cada juego):

```c
fw_body_set_jump_assist(yo, 0.1f, 0.12f);   // coyote 0.1 s, buffer 0.12 s
if (fw_action_pressed("saltar"))  fw_body_jump(yo, 330);     // pedir salto
if (fw_action_released("saltar")) fw_body_cut_jump(yo, 0.5f); // salto corto
```

 - coyote: se puede saltar un instante despues de dejar el borde
 - buffer: un salto pedido justo antes de tocar el piso no se pierde
 - cut: soltar el boton mientras sube = salto mas bajo (altura variable)

- `FwBody fw_body_create(float x, float y, float w, float h)` · [ej. 13](../examples/13_plataformas)
- `void fw_body_free(FwBody body)` · [ej. 16](../examples/16_choques_entre_cuerpos)
- `void fw_body_set_position(FwBody body, float x, float y)` · [ej. 13](../examples/13_plataformas)
- `float fw_body_x(FwBody body)` — esquina superior izquierda · [ej. 13](../examples/13_plataformas)
- `float fw_body_y(FwBody body)` · [ej. 13](../examples/13_plataformas)
- `float fw_body_render_x(FwBody body)` — para dibujar: suavizada con tiempo fijo · [ej. 28](../examples/28_plataformas_extra)
- `float fw_body_render_y(FwBody body)` · [ej. 28](../examples/28_plataformas_extra)
- `float fw_body_w(FwBody body)` · [ej. 16](../examples/16_choques_entre_cuerpos)
- `float fw_body_h(FwBody body)` · [ej. 16](../examples/16_choques_entre_cuerpos)
- `void fw_body_set_velocity(FwBody body, float vx, float vy)` — px/segundo · [ej. 13](../examples/13_plataformas)
- `void fw_body_set_velocity_x(FwBody body, float vx)` · [ej. 13](../examples/13_plataformas)
- `void fw_body_set_velocity_y(FwBody body, float vy)` · [ej. 13](../examples/13_plataformas)
- `float fw_body_vx(FwBody body)`
- `float fw_body_vy(FwBody body)` · [ej. 16](../examples/16_choques_entre_cuerpos)
- `void fw_body_set_gravity(FwBody body, float gravity, float max_fall_speed)` · [ej. 13](../examples/13_plataformas)
- `void fw_body_set_tilemap(FwBody body, FwTilemap map, int32_t solid_layer, int32_t oneway_layer)` · [ej. 13](../examples/13_plataformas)
- `void fw_body_drop_through(FwBody body)` — atravesar la plataforma de abajo · [ej. 13](../examples/13_plataformas)
- `void fw_body_set_jump_assist(FwBody body, float coyote_seconds, float buffer_seconds)` · [ej. 15](../examples/15_acciones_y_animaciones)
- `void fw_body_jump(FwBody body, float speed)` — pide un salto (px/s hacia arriba) · [ej. 15](../examples/15_acciones_y_animaciones)
- `void fw_body_cut_jump(FwBody body, float factor)` — al soltar: vy *= factor si sube · [ej. 15](../examples/15_acciones_y_animaciones)
- `FwBool fw_body_jumped(FwBody body)` — salto este frame (sonido...)
- `void fw_body_set_ladder_layer(FwBody body, int32_t layer)`
- `FwBool fw_body_on_ladder(FwBody body)` · [ej. 28](../examples/28_plataformas_extra)
- `float fw_body_ladder_x(FwBody body)` — centro de la escalera (para centrarse)
- `void fw_body_set_climbing(FwBody body, FwBool climbing)` · [ej. 28](../examples/28_plataformas_extra)
- `FwBool fw_body_is_climbing(FwBody body)` · [ej. 28](../examples/28_plataformas_extra)
- `void fw_body_dash(FwBody body, float vx, float vy, float seconds)` · [ej. 28](../examples/28_plataformas_extra)
- `FwBool fw_body_is_dashing(FwBody body)` · [ej. 28](../examples/28_plataformas_extra)
- `FwBool fw_body_on_slope(FwBody body)` · [ej. 28](../examples/28_plataformas_extra)
- `FwBool fw_body_on_floor(FwBody body)` — apoyado (para saltar) · [ej. 13](../examples/13_plataformas)
- `FwBool fw_body_on_ceiling(FwBody body)`
- `FwBool fw_body_on_wall(FwBody body)` — choco de costado este frame · [ej. 16](../examples/16_choques_entre_cuerpos)
- `FwBool fw_body_overlaps(FwBody a, FwBody b)`


---

## fw_collision.h - Choques y contactos ENTRE cuerpos (complementa fw_physics.h).

Solidos: frenan a los demas cuerpos (paredes, cajas, plataformas moviles).

```c
fw_body_set_solid(caja, FW_SOLID_FULL);        // no se atraviesa
fw_body_set_solid(plataforma, FW_SOLID_TOP);   // solo se pisa desde arriba
```

Quien esta parado sobre un solido que se mueve, viaja con el (aunque se
lo mueva con velocidad o con fw_body_set_position, por ejemplo con un tween).

Contactos: con quien se toca este frame (solidos o no).

```c
FwBody e = fw_body_find_contact(yo, ENEMIGO);   // ENEMIGO = tu etiqueta
for (int i = 0; i < fw_body_contact_count(yo); i++)
    if (fw_body_contact_began(yo, i)) ...       // recien empezo a tocarlo
```

Capas (hasta 32, en bits): un cuerpo choca con / detecta a otro si
(su mascara & la capa del otro) != 0. Por defecto capa 1 y mascara todas.

```c
fw_body_set_layers(fantasma, CAPA_ENEMIGOS, CAPA_MUNDO | CAPA_JUGADOR);
```

- `FW_SOLID_NONE = 0` — no frena a nadie (por defecto)
- `FW_SOLID_FULL = 1` — frena por todos lados
- `FW_SOLID_TOP = 2` — solo desde arriba (one-way)
- `void fw_body_set_solid(FwBody body, int32_t mode)` · [ej. 16](../examples/16_choques_entre_cuerpos)
- `void fw_body_set_layers(FwBody body, uint32_t layer, uint32_t mask)` · [ej. 16](../examples/16_choques_entre_cuerpos)
- `void fw_body_set_tag(FwBody body, int32_t tag)` — numero libre del juego · [ej. 16](../examples/16_choques_entre_cuerpos)
- `int32_t fw_body_tag(FwBody body)` · [ej. 16](../examples/16_choques_entre_cuerpos)
- `FwBody fw_body_ground(FwBody body)` — cuerpo que pisa (0 = mapa o aire) · [ej. 16](../examples/16_choques_entre_cuerpos)
- `int32_t fw_body_contact_count(FwBody body)` · [ej. 16](../examples/16_choques_entre_cuerpos)
- `FwBody fw_body_contact(FwBody body, int32_t index)` · [ej. 16](../examples/16_choques_entre_cuerpos)
- `FwBool fw_body_contact_began(FwBody body, int32_t index)` — no lo tocaba antes · [ej. 16](../examples/16_choques_entre_cuerpos)
- `FwBody fw_body_find_contact(FwBody body, int32_t tag)` — primero con esa etiqueta · [ej. 16](../examples/16_choques_entre_cuerpos)
- `FwBool fw_body_touching(FwBody a, FwBody b)`


---

## fw_action.h - Acciones: el juego pregunta por "saltar", no por teclas.

```c
fw_action_bind_key("saltar", FW_KEY_SPACE);
fw_action_bind_key("saltar", FW_KEY_UP);
fw_action_bind_pad("saltar", FW_PAD_A);                 // cualquier joystick
fw_action_bind_key("derecha", FW_KEY_RIGHT);
fw_action_bind_axis("derecha", FW_AXIS_LEFT_X, +1);     // stick a la derecha
...
if (fw_action_pressed("saltar")) ...
float mover = fw_action_axis("izquierda", "derecha");   // -1..1
```

Con el mouse: botones (FW_MOUSE_LEFT... FW_MOUSE_X1/X2), la rueda y click
con una tecla apretada (fw_action_bind_mouse_mod("fuerte", FW_MOUSE_LEFT,
FW_KEY_LSHIFT)). Tocar o mantener: fw_action_tapped("atacar", 0.25f) es un
toque corto (al soltar) y fw_action_held("atacar", 0.4f) avisa una vez
cuando se mantuvo lo suficiente (golpe cargado); fw_action_double para el
doble click o doble toque.

Cambiar controles (menu de opciones): fw_action_listen("saltar") espera la
proxima tecla, boton del mouse o del joystick y la pone en lugar de las de
esa familia (teclado y mouse por un lado, joystick por otro); Esc cancela.
fw_action_binding_name da el nombre para mostrar ("Espacio", "Pad A") y
fw_action_get_bindings / fw_action_set_bindings lo pasan a texto para
guardarlo ("k44 p0"). fw_options.h ya hace todo eso con un menu listo.
Los estados se calculan una vez por frame, despues de leer los eventos.

- `void fw_action_bind_key(const char *action, int32_t key)` · [ej. 15](../examples/15_acciones_y_animaciones)
- `void fw_action_bind_mouse(const char *action, int32_t button)` · [ej. 47](../examples/47_sangre_y_mouse)
- `void fw_action_bind_pad(const char *action, int32_t button)` — cualquier joystick · [ej. 15](../examples/15_acciones_y_animaciones)
- `void fw_action_bind_axis(const char *action, int32_t axis, float direction)` — +1 o -1 · [ej. 15](../examples/15_acciones_y_animaciones)
- `void fw_action_bind_wheel(const char *action, float direction)` — +1 arriba, -1 abajo · [ej. 47](../examples/47_sangre_y_mouse)
- `void fw_action_bind_mouse_mod(const char *action, int32_t button, int32_t modifier_key)` · [ej. 47](../examples/47_sangre_y_mouse)
- `void fw_action_clear(const char *action)` — sin asignaciones · [ej. 15](../examples/15_acciones_y_animaciones)
- `int32_t fw_action_binding_count(const char *action)`
- `FwBool fw_action_down(const char *action)` — apretada ahora · [ej. 92](../examples/92_mas_pixeles_por_pixel)
- `FwBool fw_action_pressed(const char *action)` — recien apretada · [ej. 15](../examples/15_acciones_y_animaciones)
- `FwBool fw_action_released(const char *action)` — recien soltada · [ej. 15](../examples/15_acciones_y_animaciones)
- `float fw_action_value(const char *action)` — 0..1 (analogica con stick)
- `float fw_action_axis(const char *negative, const char *positive)` — -1..1 · [ej. 15](../examples/15_acciones_y_animaciones)
- `float fw_action_held_time(const char *action)` — segundos apretada, 0 si no · [ej. 47](../examples/47_sangre_y_mouse)
- `FwBool fw_action_held(const char *action, float seconds)` — el frame en que llega a seconds · [ej. 47](../examples/47_sangre_y_mouse)
- `FwBool fw_action_tapped(const char *action, float max_seconds)` — se solto antes de max · [ej. 47](../examples/47_sangre_y_mouse)
- `FwBool fw_action_double(const char *action, float window_seconds)` — 2da vez en la ventana · [ej. 47](../examples/47_sangre_y_mouse)
- `int32_t fw_action_count(void)`
- `const char *fw_action_name(int32_t index)`
- `const char *fw_action_binding_name(const char *action, int32_t index)` — "Espacio"
- `const char *fw_action_get_bindings(const char *action)` — texto: "k44 p0"
- `FwBool fw_action_set_bindings(const char *action, const char *text)`
- `void fw_action_listen(const char *action)`
- `const char *fw_action_listening(void)` — "" si nada
- `void fw_action_listen_cancel(void)`
- `const char *fw_key_name(int32_t key)`
- `const char *fw_mouse_button_name(int32_t button)`
- `const char *fw_pad_button_name(int32_t button)`


---

## fw_anim.h - Animaciones con nombre sobre una hoja de sprites (cuadros iguales).

```c
FwAnimator heroe = fw_anim_create(hoja, 16, 24);         // cuadros de 16x24
fw_anim_add(heroe, "quieto",   0, 1, 1, FW_TRUE);
fw_anim_add(heroe, "caminar",  0, 4, 10, FW_TRUE);         // cuadros 0..3 a 10 fps
fw_anim_add_frames(heroe, "saludo", "4,5,4,5,0", 8, FW_FALSE);  // secuencia libre
...
fw_anim_play(heroe, moviendose ? "caminar" : "quieto");  // no reinicia si ya esta
fw_anim_draw(heroe, x, y, flip);
```

El animador solo sabe QUE cuadro toca (fw_anim_frame); dibujarlo es aparte:

```c
fw_iso_draw_frame(hoja, 16, 24, fw_anim_frame(heroe), col, fila, 0, flip);
```

fw lo avanza solo cada frame (respeta fw_set_time_scale).

DIRECCIONES (rol de accion, estrategia): hoja con UNA FILA POR DIRECCION
y los cuadros de cada animacion en columnas.


```c
fw_anim_set_directions(heroe, "S,SW,W,NW,N,NE,E,SE");     // que fila es cada una
fw_anim_add_directional(heroe, "caminar", 0, 0, 4, 10, FW_TRUE); // fila 0.., col 0..3
fw_anim_add_directional(heroe, "atacar",  0, 4, 3, 12, FW_FALSE);
fw_anim_face(heroe, vx, vy);        // mira hacia donde se mueve (quieto: igual)
fw_anim_draw(heroe, x, y, FW_FLIP_NONE);
```

Con 4 direcciones ("S,W,E,N") elige la mas parecida. Si faltan las del
lado derecho ("S,SW,W,NW,N") las dibuja espejando las del izquierdo.
Con vista isometrica, pasar el movimiento EN PANTALLA (no en casillas).

ASEPRITE (Archivo > Exportar hoja de sprites, con datos JSON y etiquetas):


```c
FwAnimator heroe = fw_anim_load_aseprite("assets/heroe.json");  // y su .png al lado
fw_anim_play(heroe, "caminar");     // una etiqueta de Aseprite
fw_anim_draw(heroe, x, y, FW_FLIP_NONE);
```

- Cada etiqueta es una animacion, con la duracion de cada cuadro y su

```c
sentido (adelante, al reves, ida y vuelta). Con "repeat" no se repite.
```

- Etiquetas con sufijo de direccion (caminar_S, caminar_SW, ... o _O, _SO)

```c
forman la animacion "caminar" de varias direcciones: fw_anim_face elige
y las que faltan del lado derecho se espejan.
```

- Cuadros recortados y empaquetados: se dibujan en su lugar, sin saltar.
- Slices: la primera con pivote es el origen (los pies). Las demas son

```c
rectangulos por cuadro, por ejemplo "golpe" solo en los cuadros que
lastiman: fw_anim_slice_has(heroe, "golpe") y su rectangulo relativo
al origen (espejado si la direccion se espeja).
```

Muchos personajes iguales: fw_anim_copy comparte la imagen y los cuadros.

OTRO RELOJ: un golpe con preparacion, impacto y vuelta (fw_fighter) dura lo
que dice el combate, no lo que dice la hoja. Cada frame, antes de dibujar:

```c
fw_anim_play(heroe, "golpe");
fw_anim_set_progress(heroe, avance);     // 0..1 de todo el golpe
```

- `FwAnimator fw_anim_create(FwTexture sheet, int32_t frame_w, int32_t frame_h)` · [ej. 15](../examples/15_acciones_y_animaciones)
- `void fw_anim_free(FwAnimator anim)`
- `void fw_anim_add(FwAnimator anim, const char *name, int32_t first_frame, int32_t frame_count, float fps, FwBool loop)` · [ej. 15](../examples/15_acciones_y_animaciones)
- `void fw_anim_add_frames(FwAnimator anim, const char *name, const char *frames, float fps, FwBool loop)`
- `void fw_anim_play(FwAnimator anim, const char *name)` — si ya esta, sigue · [ej. 15](../examples/15_acciones_y_animaciones)
- `void fw_anim_restart(FwAnimator anim)` · [ej. 25](../examples/25_ocho_direcciones)
- `void fw_anim_sync(FwAnimator follower, FwAnimator leader)` · [ej. 44](../examples/44_capas_y_paredes)
- `void fw_anim_set_speed(FwAnimator anim, float multiplier)` · [ej. 38](../examples/38_aseprite)
- `void fw_anim_set_progress(FwAnimator anim, float progress)` · [ej. 88](../examples/88_golpe_a_tiempo)
- `float fw_anim_progress(FwAnimator anim)` · [ej. 88](../examples/88_golpe_a_tiempo)
- `float fw_anim_length(FwAnimator anim)` — segundos, a velocidad 1 · [ej. 88](../examples/88_golpe_a_tiempo)
- `const char *fw_anim_current(FwAnimator anim)` · [ej. 25](../examples/25_ocho_direcciones)
- `FwBool fw_anim_finished(FwAnimator anim)` — animacion sin loop que termino · [ej. 25](../examples/25_ocho_direcciones)
- `int32_t fw_anim_frame(FwAnimator anim)` — cuadro de la hoja que toca · [ej. 48](../examples/48_clima_y_agua)
- `void fw_anim_draw(FwAnimator anim, float x, float y, int32_t flip)` · [ej. 15](../examples/15_acciones_y_animaciones)
- `FwBool fw_anim_attach(FwAnimator base, FwAnimator part, int32_t depth)` · [ej. 90](../examples/90_vestir_al_portador)
- `void fw_anim_detach(FwAnimator base, FwAnimator part)`
- `void fw_anim_detach_all(FwAnimator base)` · [ej. 90](../examples/90_vestir_al_portador)
- `int32_t fw_anim_attached_count(FwAnimator base)`
- `void fw_anim_set_tint(FwAnimator anim, FwColor color)` · [ej. 44](../examples/44_capas_y_paredes)
- `FwColor fw_anim_tint(FwAnimator anim)`
- `void fw_anim_set_scale(FwAnimator anim, float scale)` · [ej. 44](../examples/44_capas_y_paredes)
- `float fw_anim_scale(FwAnimator anim)` · [ej. 44](../examples/44_capas_y_paredes)
- `void fw_anim_set_origin(FwAnimator anim, float x, float y)` — en pixeles del cuadro · [ej. 46](../examples/46_pixel_y_retoque)
- `float fw_anim_origin_x(FwAnimator anim)`
- `float fw_anim_origin_y(FwAnimator anim)`
- `int32_t fw_anim_frame_width(FwAnimator anim)`
- `int32_t fw_anim_frame_height(FwAnimator anim)`
- `void fw_anim_set_loop(FwAnimator anim, const char *name, FwBool loop)`
- `int32_t fw_anim_frame_index(FwAnimator anim)` · [ej. 38](../examples/38_aseprite)
- `FwBool fw_anim_frame_changed(FwAnimator anim)` · [ej. 38](../examples/38_aseprite)

**Aseprite y otros atlas**

- `FwAnimator fw_anim_load_aseprite(const char *json_path)` · [ej. 38](../examples/38_aseprite)
- `FwAnimator fw_anim_create_from_data(FwTexture sheet, FwData data, const char *path)`
- `FwAnimator fw_anim_copy(FwAnimator anim)` — misma hoja y animaciones, su propio tiempo · [ej. 38](../examples/38_aseprite)
- `FwBool fw_anim_slice_has(FwAnimator anim, const char *name)` — en el cuadro actual · [ej. 38](../examples/38_aseprite)
- `float fw_anim_slice_x(FwAnimator anim, const char *name)` — relativo al origen · [ej. 38](../examples/38_aseprite)
- `float fw_anim_slice_y(FwAnimator anim, const char *name)` · [ej. 38](../examples/38_aseprite)
- `float fw_anim_slice_w(FwAnimator anim, const char *name)` · [ej. 38](../examples/38_aseprite)
- `float fw_anim_slice_h(FwAnimator anim, const char *name)` · [ej. 38](../examples/38_aseprite)

**Direcciones**

- `FW_DIR_EAST = 0`
- `FW_DIR_SOUTHEAST = 1`
- `FW_DIR_SOUTH = 2`
- `FW_DIR_SOUTHWEST = 3`
- `FW_DIR_WEST = 4`
- `FW_DIR_NORTHWEST = 5`
- `FW_DIR_NORTH = 6`
- `FW_DIR_NORTHEAST = 7`
- `void fw_anim_set_directions(FwAnimator anim, const char *row_order)` — E SE S SW W NW N NE (O = W) · [ej. 25](../examples/25_ocho_direcciones)
- `void fw_anim_add_directional(FwAnimator anim, const char *name, int32_t first_row, int32_t first_col, int32_t frame_count, float fps, FwBool loop)` · [ej. 25](../examples/25_ocho_direcciones)
- `void fw_anim_face(FwAnimator anim, float dx, float dy)` — hacia ese lado · [ej. 25](../examples/25_ocho_direcciones)
- `void fw_anim_set_angle(FwAnimator anim, float degrees)` — 0 derecha, 90 abajo · [ej. 90](../examples/90_vestir_al_portador)
- `void fw_anim_set_direction(FwAnimator anim, int32_t dir)` — FW_DIR_*
- `int32_t fw_anim_direction(FwAnimator anim)` · [ej. 25](../examples/25_ocho_direcciones)
- `int32_t fw_anim_flip(FwAnimator anim)` · [ej. 25](../examples/25_ocho_direcciones)


---

## fw_debug.h - Panel de depuracion (F1 por defecto).

Muestra FPS y una linea de estado de cada parte del motor (cuerpos,
particulas, texturas, escena...) y dibuja sobre el mundo lo que cada una
aporta (por ejemplo las cajas de colision de los cuerpos).


```c
fw_debug_set_key(FW_KEY_F3);   // otra tecla; 0 = sin tecla
fw_debug_set_enabled(FW_TRUE); // prenderlo desde el codigo
```

- `void fw_debug_set_enabled(FwBool enabled)`
- `FwBool fw_debug_is_enabled(void)` · [ej. 15](../examples/15_acciones_y_animaciones)
- `void fw_debug_set_key(int32_t key)`


---

## fw_ui.h - Interfaz: paneles, botones, casillas, deslizadores, opciones y texto.

Modo inmediato: cada frame se "dibuja y pregunta" en la misma llamada, sin
crear objetos ni callbacks. El valor entra y sale (no hay punteros), asi
funciona igual desde C, Python y Pascal:


```c
fw_ui_begin("Opciones", -1, -1, 180);           // -1 = centrado
volumen = fw_ui_slider("Volumen", volumen, 0, 1);
pantalla = fw_ui_checkbox("Pantalla completa", pantalla);
dificultad = fw_ui_choice("Dificultad", dificultad, "Facil|Normal|Dificil");
nombre = fw_ui_text("Nombre", nombre, 16);
fw_ui_columns(2);
if (fw_ui_button("Aceptar")) ...
if (fw_ui_button("Volver")) ...
fw_ui_end();
```

Se maneja con mouse, teclado o joystick: las acciones "ui_arriba",
"ui_abajo", "ui_izquierda", "ui_derecha" y "ui_aceptar" (fw_action.h) vienen
asignadas a flechas, Enter/Espacio y la cruceta/A; se pueden reasignar.
Se dibuja en coordenadas de pantalla aunque haya camara.

- `FW_UI_COLOR_PANEL = 0` — fondo de los paneles
- `FW_UI_COLOR_TEXT = 1`
- `FW_UI_COLOR_WIDGET = 2` — fondo de botones y campos
- `FW_UI_COLOR_HOVER = 3` — mouse encima
- `FW_UI_COLOR_ACCENT = 4` — relleno de deslizador, tilde
- `FW_UI_COLOR_FOCUS = 5` — borde del elegido con teclado/joystick
- `FW_UI_COLOR_COUNT = 6`
- `FW_UI_IMAGE_PANEL = 0` — paneles y ventanas
- `FW_UI_IMAGE_WIDGET = 1` — botones, casillas...
- `FW_UI_IMAGE_HOVER = 2` — boton con el mouse encima o apretado
- `FW_UI_IMAGE_COUNT = 3`
- `void fw_ui_set_font(FwFont font)` — 0 = letra de depuracion · [ej. 17](../examples/17_interfaz)
- `void fw_ui_set_color(int32_t slot, FwColor color)` · [ej. 17](../examples/17_interfaz)
- `void fw_ui_set_image(int32_t slot, FwTexture tex, float src_x, float src_y, float src_w, float src_h, float border)` · [ej. 27](../examples/27_interfaz_completa)
- `void fw_ui_begin(const char *title, float x, float y, float width)` — x/y -1 = centrado · [ej. 17](../examples/17_interfaz)
- `void fw_ui_end(void)` · [ej. 17](../examples/17_interfaz)
- `void fw_ui_columns(int32_t count)` — los proximos 'count' controles van lado a lado · [ej. 17](../examples/17_interfaz)
- `float fw_ui_row_height(void)` — alto de una fila con la letra de ahora
- `void fw_ui_space(float pixels)`
- `FwBool fw_ui_window_begin(const char *title, float x, float y, float width)` · [ej. 27](../examples/27_interfaz_completa)
- `void fw_ui_scroll_begin(float height)` · [ej. 27](../examples/27_interfaz_completa)
- `void fw_ui_scroll_end(void)` · [ej. 27](../examples/27_interfaz_completa)
- `void fw_ui_scroll_to_bottom(void)` — entre begin y end: ir al final (registros, chat) · [ej. 27](../examples/27_interfaz_completa)
- `void fw_ui_label(const char *text)` · [ej. 17](../examples/17_interfaz)
- `void fw_ui_separator(void)` · [ej. 17](../examples/17_interfaz)
- `void fw_ui_progress(float value)` — barra 0..1 · [ej. 17](../examples/17_interfaz)
- `FwBool fw_ui_button(const char *text)` — true al apretarlo · [ej. 17](../examples/17_interfaz)
- `FwBool fw_ui_checkbox(const char *text, FwBool value)` · [ej. 17](../examples/17_interfaz)
- `float fw_ui_slider(const char *text, float value, float min, float max)` · [ej. 17](../examples/17_interfaz)
- `int32_t fw_ui_choice(const char *text, int32_t index, const char *options)` — "A|B|C" · [ej. 17](../examples/17_interfaz)
- `const char *fw_ui_text(const char *label, const char *value, int32_t max_chars)` · [ej. 17](../examples/17_interfaz)
- `void fw_ui_paragraph(const char *text)` · [ej. 27](../examples/27_interfaz_completa)
- `void fw_ui_image(FwTexture tex, float src_x, float src_y, float src_w, float src_h, float w, float h)` · [ej. 27](../examples/27_interfaz_completa)
- `FwBool fw_ui_button_image(FwTexture tex, float src_x, float src_y, float src_w, float src_h, const char *text)` · [ej. 27](../examples/27_interfaz_completa)
- `int32_t fw_ui_list(int32_t selected, const char *items, int32_t rows)` · [ej. 27](../examples/27_interfaz_completa)
- `void fw_ui_tooltip(const char *text)` — del ultimo control, con demora · [ej. 27](../examples/27_interfaz_completa)
- `void fw_tooltip(const char *text)` — junto al mouse, este frame (desde cualquier lado) · [ej. 27](../examples/27_interfaz_completa)
- `FwBool fw_ui_is_hovered(void)` — mouse sobre la interfaz: el juego no deberia usar el clic · [ej. 18](../examples/18_sonido_avanzado)
- `FwBool fw_ui_is_editing(void)` — escribiendo en un campo de texto
- `int32_t fw_ui_focus(void)` — indice del control elegido (-1 ninguno)
- `void fw_ui_set_focus(int32_t index)`


---

## fw_entity.h - Entidades: las "cosas" del juego (unidades, edificios, items).

Una entidad tiene posicion y tamano, etiquetas ("enemigo", "seleccionada"),
valores con nombre ("vida" = 100) y puede llevar pegados un cuerpo, un
animador o un emisor de particulas: al destruirla se libera todo junto.


```c
FwEntity u = fw_entity_create(x, y, 12, 12);
fw_entity_add_tag(u, "unidad");
fw_entity_set(u, "vida", 100);

// recorrer todas las de una etiqueta
for (FwEntity e = fw_entity_next(0, "unidad"); e; e = fw_entity_next(e, "unidad")) ...

// preguntar por zona (rapido aunque haya miles: grilla espacial)
int n = fw_entity_query_rect(x, y, w, h, "unidad");      // seleccion con recuadro
int n = fw_entity_query_radius(x, y, 80, "enemigo");     // ordenadas de cerca a lejos
for (int i = 0; i < n; i++) fw_entity_query_result(i) ...
FwEntity cerca = fw_entity_nearest(x, y, "enemigo", 200);
```

Etiqueta "" (o NULL) = todas. Destruir dentro de un recorrido es seguro:
la entidad deja de aparecer ya y se libera al empezar el proximo frame.

- `FwEntity fw_entity_create(float x, float y, float w, float h)` · [ej. 19](../examples/19_entidades_y_tiempo_fijo)
- `void fw_entity_destroy(FwEntity entity)` · [ej. 31](../examples/31_partidas)
- `FwBool fw_entity_exists(FwEntity entity)`
- `int32_t fw_entity_count(const char *tag)` · [ej. 19](../examples/19_entidades_y_tiempo_fijo)
- `void fw_entity_set_name(FwEntity entity, const char *name)` · [ej. 31](../examples/31_partidas)
- `const char *fw_entity_name(FwEntity entity)`
- `FwEntity fw_entity_find(const char *name)` · [ej. 31](../examples/31_partidas)
- `void fw_entity_set_position(FwEntity entity, float x, float y)` · [ej. 19](../examples/19_entidades_y_tiempo_fijo)
- `void fw_entity_set_size(FwEntity entity, float w, float h)`
- `float fw_entity_x(FwEntity entity)` · [ej. 19](../examples/19_entidades_y_tiempo_fijo)
- `float fw_entity_y(FwEntity entity)` · [ej. 19](../examples/19_entidades_y_tiempo_fijo)
- `float fw_entity_w(FwEntity entity)`
- `float fw_entity_h(FwEntity entity)`
- `float fw_entity_render_x(FwEntity entity)` — para dibujar: suavizada con tiempo fijo · [ej. 19](../examples/19_entidades_y_tiempo_fijo)
- `float fw_entity_render_y(FwEntity entity)` · [ej. 19](../examples/19_entidades_y_tiempo_fijo)
- `void fw_entity_add_tag(FwEntity entity, const char *tag)` · [ej. 19](../examples/19_entidades_y_tiempo_fijo)
- `void fw_entity_remove_tag(FwEntity entity, const char *tag)` · [ej. 19](../examples/19_entidades_y_tiempo_fijo)
- `FwBool fw_entity_has_tag(FwEntity entity, const char *tag)` · [ej. 19](../examples/19_entidades_y_tiempo_fijo)
- `void fw_entity_set(FwEntity entity, const char *key, float value)` · [ej. 19](../examples/19_entidades_y_tiempo_fijo)
- `float fw_entity_get(FwEntity entity, const char *key)` · [ej. 19](../examples/19_entidades_y_tiempo_fijo)
- `float fw_entity_add(FwEntity entity, const char *key, float amount)` — devuelve el nuevo valor · [ej. 31](../examples/31_partidas)
- `FwBool fw_entity_has(FwEntity entity, const char *key)`
- `void fw_entity_attach_body(FwEntity entity, FwBody body)`
- `void fw_entity_attach_anim(FwEntity entity, FwAnimator anim)`
- `void fw_entity_attach_emitter(FwEntity entity, FwEmitter emitter)` — sigue a la entidad
- `FwBody fw_entity_body(FwEntity entity)`
- `FwAnimator fw_entity_anim(FwEntity entity)`
- `FwEmitter fw_entity_emitter(FwEntity entity)`
- `FwEntity fw_entity_next(FwEntity after, const char *tag)` — after 0 = la primera · [ej. 19](../examples/19_entidades_y_tiempo_fijo)
- `int32_t fw_entity_query_rect(float x, float y, float w, float h, const char *tag)` · [ej. 19](../examples/19_entidades_y_tiempo_fijo)
- `int32_t fw_entity_query_radius(float x, float y, float radius, const char *tag)` · [ej. 19](../examples/19_entidades_y_tiempo_fijo)
- `FwEntity fw_entity_query_result(int32_t index)` · [ej. 19](../examples/19_entidades_y_tiempo_fijo)
- `FwEntity fw_entity_nearest(float x, float y, const char *tag, float max_distance)` · [ej. 37](../examples/37_zonas)
- `void fw_entity_set_cell_size(float pixels)` · [ej. 19](../examples/19_entidades_y_tiempo_fijo)
- `int32_t fw_entity_to_data(FwData data, const char *path, const char *tag)` · [ej. 31](../examples/31_partidas)
- `int32_t fw_entity_from_data(FwData data, const char *path)` — grilla espacial (64); ~ 2x el tamano tipico · [ej. 31](../examples/31_partidas)


---

## fw_data.h - Datos estructurados (JSON): partidas guardadas y contenido del juego.

Se lee y escribe con "caminos" de texto; lo que no existe se crea solo:


```c
FwData p = fw_data_create();
fw_data_set_text(p, "jugador.nombre", "Ana");
fw_data_set_number(p, "jugador.x", 120);
fw_data_set_number(p, "monedas[]", 3);            // [] = agregar al final
fw_data_save(p, "partida.json");

FwData d = fw_data_load("partida.json");
float x = fw_data_get_number(d, "jugador.x", 0);  // 0 si no esta
for (int i = 0; i < fw_data_count(d, "monedas"); i++) ...  // "monedas[2]"
fw_data_get_number(d, "cuadros[3].duracion", 0);  // en un objeto, [3] = la clave numero 3
                                                  // (sirve si la clave tiene puntos)
```

Contenido del juego (unidades, objetos, niveles) en archivos .json que se
pueden editar a mano o con cualquier herramienta, sin recompilar.

- `FW_DATA_NONE = 0` — el camino no existe
- `FW_DATA_NULL = 1`
- `FW_DATA_BOOL = 2`
- `FW_DATA_NUMBER = 3`
- `FW_DATA_TEXT = 4`
- `FW_DATA_LIST = 5`
- `FW_DATA_OBJECT = 6`
- `FwData fw_data_create(void)` · [ej. 20](../examples/20_datos_y_profundidad)
- `FwData fw_data_load(const char *path)` — 0 si falla (fw_last_error dice la linea) · [ej. 20](../examples/20_datos_y_profundidad)
- `FwData fw_data_parse(const char *json_text)` · [ej. 51](../examples/51_idiomas)
- `FwBool fw_data_save(FwData data, const char *path)` · [ej. 20](../examples/20_datos_y_profundidad)
- `const char *fw_data_to_text(FwData data)` — JSON con sangria
- `void fw_data_free(FwData data)` · [ej. 20](../examples/20_datos_y_profundidad)
- `void fw_data_set_number(FwData data, const char *path, double value)` · [ej. 20](../examples/20_datos_y_profundidad)
- `void fw_data_set_text(FwData data, const char *path, const char *value)` · [ej. 51](../examples/51_idiomas)
- `void fw_data_set_bool(FwData data, const char *path, FwBool value)` · [ej. 52](../examples/52_partidas)
- `void fw_data_set_list(FwData data, const char *path)` — lista vacia (reemplaza) · [ej. 20](../examples/20_datos_y_profundidad)
- `void fw_data_set_object(FwData data, const char *path)` — objeto vacio (reemplaza)
- `void fw_data_remove(FwData data, const char *path)`
- `FwBool fw_data_copy(FwData to, const char *to_path, FwData from, const char *from_path)` · [ej. 37](../examples/37_zonas)
- `double fw_data_get_number(FwData data, const char *path, double default_value)` · [ej. 20](../examples/20_datos_y_profundidad)
- `const char *fw_data_get_text(FwData data, const char *path, const char *default_value)` · [ej. 20](../examples/20_datos_y_profundidad)
- `FwBool fw_data_get_bool(FwData data, const char *path, FwBool default_value)` · [ej. 36](../examples/36_pueblo)
- `FwBool fw_data_has(FwData data, const char *path)`
- `int32_t fw_data_type(FwData data, const char *path)`
- `int32_t fw_data_count(FwData data, const char *path)` — elementos de lista o claves de objeto · [ej. 20](../examples/20_datos_y_profundidad)
- `const char *fw_data_key(FwData data, const char *path, int32_t index)` — nombre de la clave i


---

## fw_sort.h - Orden de dibujo por profundidad: lo de "mas adelante" tapa a lo de atras.

En una vista de arriba (rol, estrategia) un personaje tiene que pasar por
delante o por detras de un arbol segun donde tiene los pies. Sin esto,
gana el que se dibujo ultimo.


```c
fw_sort_begin();
for (cada cosa) {
    fw_sort_depth(y_de_los_pies);      // mas grande = mas adelante
    dibujar(cosa);                     // cualquier dibujo: figuras, texturas, texto
}
fw_sort_end();                          // aca se dibuja todo, ordenado
```

Con la misma profundidad se respeta el orden en que se dibujo. Si falta
fw_sort_end, el motor lo cierra al terminar el frame.

- `void fw_sort_begin(void)` · [ej. 20](../examples/20_datos_y_profundidad)
- `void fw_sort_depth(float depth)` · [ej. 20](../examples/20_datos_y_profundidad)
- `void fw_sort_end(void)` · [ej. 20](../examples/20_datos_y_profundidad)
- `FwBool fw_sort_is_active(void)`


---

## fw_fog.h - Niebla de guerra: que casillas del mapa ve el jugador.

Cada casilla esta OCULTA (nunca vista), EXPLORADA (se vio alguna vez: se
conoce el terreno pero no lo que pasa) o VISIBLE (alguien la ve ahora).


```c
FwFog niebla = fw_fog_create(mapa);         // mismo tamano y forma que el mapa
fw_fog_set_blockers(niebla, "#^");          // montanas y paredes tapan la vista

// cada frame (o cada turno):
fw_fog_begin(niebla);                       // lo visible pasa a explorado
fw_fog_reveal(niebla, col, fila, 4);        // por cada unidad: lo que ve
...dibujar el mapa y las unidades...
if (fw_fog_is_visible(niebla, c, f)) dibujar_enemigo();
fw_fog_draw(niebla);                        // tapa lo oculto y oscurece lo explorado
```

Funciona con casillas cuadradas y hexagonales (fw_grid_set_shape).

- `FW_FOG_HIDDEN = 0`
- `FW_FOG_SEEN = 1`
- `FW_FOG_VISIBLE = 2`
- `FwFog fw_fog_create(FwGrid grid)` · [ej. 21](../examples/21_hexagonos_y_niebla)
- `void fw_fog_free(FwFog fog)` · [ej. 31](../examples/31_partidas)
- `void fw_fog_set_blockers(FwFog fog, const char *chars)` — "" = nada tapa · [ej. 21](../examples/21_hexagonos_y_niebla)
- `void fw_fog_begin(FwFog fog)` · [ej. 21](../examples/21_hexagonos_y_niebla)
- `void fw_fog_reveal(FwFog fog, int32_t col, int32_t row, int32_t radius)` · [ej. 21](../examples/21_hexagonos_y_niebla)
- `void fw_fog_reveal_all(FwFog fog)`
- `void fw_fog_reset(FwFog fog)` — todo oculto · [ej. 22](../examples/22_mapa_generado_y_alcance)
- `int32_t fw_fog_state(FwFog fog, int32_t col, int32_t row)` — fuera del mapa: oculto · [ej. 21](../examples/21_hexagonos_y_niebla)
- `void fw_fog_set_state(FwFog fog, int32_t col, int32_t row, int32_t state)`
- `FwBool fw_fog_is_visible(FwFog fog, int32_t col, int32_t row)` · [ej. 33](../examples/33_mazmorra)
- `FwBool fw_fog_is_visible_at(FwFog fog, float x, float y)` — punto del mundo
- `int32_t fw_fog_count(FwFog fog, int32_t state)` · [ej. 21](../examples/21_hexagonos_y_niebla)
- `FwBool fw_fog_to_data(FwFog fog, FwData data, const char *path)` · [ej. 31](../examples/31_partidas)
- `FwBool fw_fog_from_data(FwFog fog, FwData data, const char *path)` · [ej. 31](../examples/31_partidas)
- `void fw_fog_set_colors(FwFog fog, FwColor hidden, FwColor seen)` · [ej. 33](../examples/33_mazmorra)
- `void fw_fog_draw(FwFog fog)` · [ej. 21](../examples/21_hexagonos_y_niebla)


---

## fw_minimap.h - Minimapa: el mapa entero en chiquito, con la niebla y lo

que muestra la camara. Click en el minimapa para ir a ese lugar.


```c
fw_grid_set_color(mapa, "~", fw_rgb(50, 90, 170));   // color de cada casilla
fw_grid_set_color(mapa, ".", fw_rgb(110, 160, 80));

fw_minimap_draw(mapa, niebla, 380, 180, 96, 80);    // niebla puede ser FW_NONE
if (fw_minimap_is_hovered() && fw_is_mouse_down(FW_MOUSE_LEFT))
    ir_a(fw_minimap_mouse_x(), fw_minimap_mouse_y());   // punto del mundo
```

Se dibuja en coordenadas de pantalla (no le afecta la camara) y marca lo
que mostraba la ultima camara, aunque antes se haya llamado fw_camera_reset.

MAPA ENCIMA (como en Diablo): fw_minimap_draw_overlay dibuja lo explorado
sobre el juego, sin fondo, con el punto del mundo (center_x, center_y) en el
medio de la pantalla y a escala (0.25: una casilla de 32 pixeles mide 8).
De las paredes (walls) solo se ven los bordes que dan a lo explorado, como
rayitas; las casillas con color (fw_grid_set_color) se rellenan con ese
color (con alfa queda traslucido: el agua azul, el barro marron). Lo que
nunca se vio no aparece, asi el mapa se va descubriendo solo.


```c
fw_fog_reveal(niebla, col, fila, 6);                 // al caminar
if (mapa_abierto)                                    // Tab
    fw_minimap_draw_overlay(mapa, niebla, heroe_x, heroe_y, 0.25f, "#",
                            fw_rgba(200, 180, 140, 150));
```

Con casillas que no son cuadradas, de las paredes se ve un punto.

- `void fw_minimap_draw(FwGrid grid, FwFog fog, float x, float y, float width, float height)` · [ej. 22](../examples/22_mapa_generado_y_alcance)
- `FwBool fw_minimap_is_hovered(void)` — el mouse esta sobre el ultimo minimapa · [ej. 22](../examples/22_mapa_generado_y_alcance)
- `float fw_minimap_mouse_x(void)` — punto del mundo bajo el mouse · [ej. 22](../examples/22_mapa_generado_y_alcance)
- `float fw_minimap_mouse_y(void)` · [ej. 22](../examples/22_mapa_generado_y_alcance)
- `void fw_minimap_set_colors(FwColor background, FwColor border, FwColor view)`
- `void fw_minimap_draw_overlay(FwGrid grid, FwFog fog, float center_x, float center_y, float scale, const char *walls, FwColor color)` · [ej. 97](../examples/97_mapa_encima)


---

## fw_flow.h - Campos de flujo: muchas unidades yendo al mismo lugar.

Un camino A* por unidad sale caro cuando son cien. Un campo de flujo se
calcula UNA vez por destino y le dice a cualquier punto del mapa hacia
donde ir (respetando paredes y costos del mapa, fw_grid_set_cost):


```c
FwFlow flujo = fw_flow_create(mapa);
fw_flow_build(flujo, col_destino, fila_destino, ".", FW_TRUE);
// por cada unidad, cada frame:
x += fw_flow_dir_x(flujo, x, y) * velocidad * dt;
y += fw_flow_dir_y(flujo, x, y) * velocidad * dt;
```

La direccion apunta al centro de la proxima casilla (largo 1; 0 si no hay
forma de llegar). Si el mapa cambia (un edificio nuevo), volver a llamar
fw_flow_build. Sirve en cuadradas y hexagonos.

- `FwFlow fw_flow_create(FwGrid grid)` · [ej. 23](../examples/23_estrategia_tiempo_real)
- `void fw_flow_free(FwFlow flow)`
- `FwBool fw_flow_build(FwFlow flow, int32_t target_col, int32_t target_row, const char *walkable, FwBool diagonal)` — false: destino no pisable · [ej. 23](../examples/23_estrategia_tiempo_real)
- `FwBool fw_flow_rebuild(FwFlow flow)` — mismo destino, con el mapa actual · [ej. 23](../examples/23_estrategia_tiempo_real)
- `float fw_flow_dir_x(FwFlow flow, float x, float y)` · [ej. 23](../examples/23_estrategia_tiempo_real)
- `float fw_flow_dir_y(FwFlow flow, float x, float y)` · [ej. 23](../examples/23_estrategia_tiempo_real)
- `float fw_flow_distance(FwFlow flow, float x, float y)` — costo hasta el destino; -1 = no llega · [ej. 23](../examples/23_estrategia_tiempo_real)
- `int32_t fw_flow_target_col(FwFlow flow)` · [ej. 23](../examples/23_estrategia_tiempo_real)
- `int32_t fw_flow_target_row(FwFlow flow)` · [ej. 23](../examples/23_estrategia_tiempo_real)
- `void fw_flow_draw(FwFlow flow, FwColor color)` — flechas (para depurar) · [ej. 23](../examples/23_estrategia_tiempo_real)


---

## fw_select.h - Seleccion de unidades al estilo estrategia en tiempo real.

Trabaja sobre ENTIDADES (fw_entity.h): las elegidas llevan una etiqueta
("seleccionada" por defecto) y se recorren con fw_entity_next.


```c
while (fw_frame()) {
    fw_select_update("unidad");        // mouse y teclas: ver abajo
    for (FwEntity e = fw_entity_next(0, "seleccionada"); e; e = fw_entity_next(e, "seleccionada"))
        ...dar ordenes...
    ...dibujar con la camara...
    fw_select_draw(FW_GREEN);          // el recuadro mientras se arrastra
}
```

fw_select_update hace:

```c
- click izquierdo: elige la unidad bajo el mouse (o ninguna)
- arrastrar: elige todas las del recuadro
- con Shift: suma al grupo (en un click: agrega o saca esa unidad)
- Ctrl+1..9: guarda la seleccion como grupo; 1..9: lo vuelve a elegir
```

No reacciona si el mouse esta sobre el minimapa. Usa la busqueda de
entidades: pisa el resultado del ultimo fw_entity_query_*.

- `FwBool fw_select_update(const char *selectable_tag)` — true si cambio · [ej. 23](../examples/23_estrategia_tiempo_real)
- `void fw_select_draw(FwColor color)` · [ej. 23](../examples/23_estrategia_tiempo_real)
- `FwBool fw_select_is_dragging(void)`
- `int32_t fw_select_count(void)` · [ej. 23](../examples/23_estrategia_tiempo_real)
- `void fw_select_clear(void)`
- `void fw_select_add(FwEntity entity)`
- `void fw_select_set_tag(const char *tag)` — "seleccionada"
- `void fw_select_set_group_keys(FwBool enabled)` — Ctrl+1..9 / 1..9 (si)
- `void fw_select_group_save(int32_t group)` — 1..9
- `int32_t fw_select_group_load(int32_t group)` — cuantas eligio
- `float fw_formation_x(int32_t index, int32_t count, float x, float spacing)` · [ej. 23](../examples/23_estrategia_tiempo_real)
- `float fw_formation_y(int32_t index, int32_t count, float y, float spacing)` · [ej. 23](../examples/23_estrategia_tiempo_real)


---

## fw_light.h - Luces y sombras 2D: oscuridad, antorchas, linternas.

Modo inmediato, como el dibujo: cada frame se dicen las luces y lo que
tapa, y fw_light_draw oscurece lo ya dibujado dejando ver solo lo iluminado.


```c
fw_light_set_ambient(fw_rgb(25, 25, 45));             // la noche
while (fw_frame()) {
    ...dibujar el mundo (con camara)...
    fw_light_add(jugador_x, jugador_y, 160, fw_rgb(255, 200, 140));
    fw_light_add_cone(x, y, 260, FW_WHITE, angulo, 25); // linterna
    fw_light_add_occluder_grid(mapa, "#");             // paredes que tapan
    fw_light_draw();                                   // oscurece y aplica
    fw_camera_reset(); ...interfaz (no se oscurece)...
}
```

Posiciones en el mundo (siguen a la camara). El alfa del color es la
intensidad. Las paredes se ven iluminadas de frente y tiran sombra detras.
fw_light_level dice cuanta luz hay en un punto (sigilo, enemigos que ven).

Relieve (mapas de normales): ademas de los colores, el juego dibuja las
normales de lo mismo y en el mismo lugar. Cada luz ilumina el lado de los
ladrillos, piedras y personajes que la mira y deja en sombra el otro:


```c
FwTexture piedra_n = fw_texture_normal_map(piedra, 2);  // o una hecha en otro programa
...dibujar el mundo...
fw_light_normals_begin();
...dibujar lo mismo con las normales (piedra_n en vez de piedra)...
fw_light_normals_end();
fw_light_add(...); fw_light_draw();
```

Normales como en OpenGL: rojo = derecha, verde = arriba, azul = hacia la
camara (lo que no se dibuja queda plano). Con el tinte blanco y sin girar.
fw_light_set_height: a que altura del piso estan las luces (bajas = el
relieve se marca mas). Hace falta FW_INIT_SHADERS; sin shaders se ve como
antes, sin relieve (fw_light_relief_supported).

- `void fw_light_set_ambient(FwColor color)` — FW_WHITE = sin oscuridad · [ej. 24](../examples/24_luces_y_sombras)
- `void fw_light_set_shadows(FwBool enabled)` — si · [ej. 24](../examples/24_luces_y_sombras)
- `void fw_light_add(float x, float y, float radius, FwColor color)` · [ej. 24](../examples/24_luces_y_sombras)
- `void fw_light_add_cone(float x, float y, float radius, FwColor color, float angle_deg, float spread_deg)` — spread: a cada lado · [ej. 24](../examples/24_luces_y_sombras)
- `void fw_light_add_occluder(float x, float y, float w, float h)`
- `void fw_light_add_occluder_grid(FwGrid grid, const char *chars)` · [ej. 24](../examples/24_luces_y_sombras)
- `void fw_light_draw(void)` · [ej. 24](../examples/24_luces_y_sombras)
- `float fw_light_level(float x, float y)` — 0 oscuro .. 1 pleno; luces de este frame · [ej. 24](../examples/24_luces_y_sombras)
- `void fw_light_normals_begin(void)` — lo que se dibuje son normales · [ej. 80](../examples/80_relieve)
- `void fw_light_normals_end(void)` · [ej. 80](../examples/80_relieve)
- `void fw_light_set_height(float pixels)` — altura de las luces (48) · [ej. 80](../examples/80_relieve)
- `void fw_light_set_relief(float strength)` — 0 sin relieve .. 1 (1) · [ej. 80](../examples/80_relieve)
- `FwBool fw_light_relief_supported(void)` · [ej. 80](../examples/80_relieve)
- `FwTexture fw_texture_normal_map(FwTexture tex, float strength)` — relieve del brillo · [ej. 80](../examples/80_relieve)


---

## fw_popup.h - Textos que saltan: numeros de dano, "+10 oro", "Critico!".

```c
fw_popup_add(enemigo_x, enemigo_y - 20, "-37", FW_RED);   // en el mundo
...
// cada frame, despues de dibujar el mundo y con la camara puesta:
fw_popup_draw();
```

Saltan para un costado al azar, caen con gravedad y se desvanecen. Van
con borde oscuro para leerse sobre cualquier fondo. fw los mueve solo.

- `void fw_popup_add(float x, float y, const char *text, FwColor color)` · [ej. 26](../examples/26_danio_e_inventario)
- `void fw_popup_add_ex(float x, float y, const char *text, FwColor color, float scale)` · [ej. 26](../examples/26_danio_e_inventario)
- `void fw_popup_draw(void)` · [ej. 26](../examples/26_danio_e_inventario)
- `void fw_popup_clear(void)`
- `int32_t fw_popup_count(void)`
- `void fw_popup_set_font(FwFont font)` — FW_NONE = letra de depuracion
- `void fw_popup_set_motion(float duration, float rise, float spread, float gravity)`


---

## fw_inventory.h - Inventario por casillas, con arrastrar y soltar (estilo Diablo).

Los OBJETOS son numeros tuyos (1..65535). Cada uno tiene tamano en
casillas y un tipo (0..31) para filtrar donde entra:


```c
fw_item_set_size(ESPADA, 1, 3);  fw_item_set_kind(ESPADA, ARMA);

FwInventory mochila = fw_inv_create(10, 4);
fw_inv_set_layout(mochila, 20, 120, 18);      // en pantalla: x, y, lado de casilla
fw_inv_add(mochila, ESPADA);                  // primer lugar libre

FwInventory mano = fw_inv_create(1, 1);       // ranura de equipo:
fw_inv_set_single(mano, FW_TRUE);             //   un objeto de cualquier tamano
fw_inv_set_accept(mano, 1 << ARMA);           //   solo armas

// cada frame (en coordenadas de pantalla, sin camara):
fw_inv_update(mochila); fw_inv_update(mano);  // click: agarrar / soltar / cambiar
fw_inv_draw(mochila);   fw_inv_draw(mano);    // casillas, objetos y donde caeria
...dibujar los iconos en fw_inv_item_x/y/w/h...
if (fw_inv_held()) dibujar_icono(fw_inv_held(), fw_inv_held_x(), fw_inv_held_y());
```

Lo que esta "en la mano" es uno solo y se puede llevar de un inventario a
otro. Soltar sobre UN objeto los intercambia (el otro pasa a la mano).


**Objetos**

- `void fw_item_set_size(int32_t item, int32_t cols, int32_t rows)` — 1x1 si no · [ej. 26](../examples/26_danio_e_inventario)
- `void fw_item_set_kind(int32_t item, int32_t kind)` — 0..31 · [ej. 26](../examples/26_danio_e_inventario)
- `int32_t fw_item_cols(int32_t item)`
- `int32_t fw_item_rows(int32_t item)`
- `int32_t fw_item_kind(int32_t item)`
- `void fw_item_set_durability(int32_t item, float max)` — 0: no se gasta · [ej. 90](../examples/90_vestir_al_portador)
- `void fw_item_set_durability_left(int32_t item, float left)`
- `float fw_item_durability(int32_t item)` — lo que queda · [ej. 90](../examples/90_vestir_al_portador)
- `float fw_item_max_durability(int32_t item)` · [ej. 90](../examples/90_vestir_al_portador)
- `float fw_item_condition(int32_t item)` · [ej. 98](../examples/98_tienda)
- `FwBool fw_item_is_broken(int32_t item)` · [ej. 90](../examples/90_vestir_al_portador)
- `FwBool fw_item_wear(int32_t item, float amount)` — verdadero: se rompio ahora · [ej. 90](../examples/90_vestir_al_portador)
- `float fw_item_repair(int32_t item, float amount)` — devuelve lo reparado · [ej. 90](../examples/90_vestir_al_portador)
- `void fw_item_set_prop(int32_t item, const char *name, float value)` · [ej. 99](../examples/99_forja)
- `float fw_item_add_prop(int32_t item, const char *name, float amount)` — la nueva · [ej. 99](../examples/99_forja)
- `float fw_item_prop(int32_t item, const char *name, float default_value)` · [ej. 99](../examples/99_forja)
- `FwBool fw_item_has_prop(int32_t item, const char *name)`
- `void fw_item_remove_prop(int32_t item, const char *name)`
- `int32_t fw_item_prop_count(int32_t item)` · [ej. 99](../examples/99_forja)
- `const char *fw_item_prop_name(int32_t item, int32_t index)` — "" si no hay · [ej. 99](../examples/99_forja)
- `void fw_item_clear_props(int32_t item)` — y el nombre · [ej. 99](../examples/99_forja)
- `void fw_item_set_name(int32_t item, const char *name)` — "" lo borra · [ej. 99](../examples/99_forja)
- `const char *fw_item_name(int32_t item)` — "" si no tiene · [ej. 99](../examples/99_forja)

**Inventarios**

- `FwInventory fw_inv_create(int32_t cols, int32_t rows)` · [ej. 26](../examples/26_danio_e_inventario)
- `void fw_inv_free(FwInventory inv)` · [ej. 98](../examples/98_tienda)
- `void fw_inv_set_layout(FwInventory inv, float x, float y, float cell_size)` · [ej. 26](../examples/26_danio_e_inventario)
- `void fw_inv_set_single(FwInventory inv, FwBool single)` — casilla = un objeto · [ej. 26](../examples/26_danio_e_inventario)
- `void fw_inv_set_accept(FwInventory inv, uint32_t kinds)` — bits: 1 << tipo · [ej. 26](../examples/26_danio_e_inventario)
- `FwBool fw_inv_add(FwInventory inv, int32_t item)` — primer lugar libre · [ej. 26](../examples/26_danio_e_inventario)
- `FwBool fw_inv_place(FwInventory inv, int32_t item, int32_t col, int32_t row)`
- `FwBool fw_inv_can_place(FwInventory inv, int32_t item, int32_t col, int32_t row)`
- `FwBool fw_inv_remove(FwInventory inv, int32_t item)` · [ej. 26](../examples/26_danio_e_inventario)
- `void fw_inv_clear(FwInventory inv)`
- `FwBool fw_inv_contains(FwInventory inv, int32_t item)` · [ej. 90](../examples/90_vestir_al_portador)
- `int32_t fw_inv_item_at(FwInventory inv, int32_t col, int32_t row)` — 0 = vacia
- `int32_t fw_inv_count(FwInventory inv)` · [ej. 26](../examples/26_danio_e_inventario)
- `int32_t fw_inv_item(FwInventory inv, int32_t index)` · [ej. 26](../examples/26_danio_e_inventario)
- `FwBool fw_inv_to_data(FwInventory inv, FwData data, const char *path)`
- `FwBool fw_inv_from_data(FwInventory inv, FwData data, const char *path)`
- `int32_t fw_inv_item_col(FwInventory inv, int32_t item)`
- `int32_t fw_inv_item_row(FwInventory inv, int32_t item)`
- `float fw_inv_item_x(FwInventory inv, int32_t item)` · [ej. 26](../examples/26_danio_e_inventario)
- `float fw_inv_item_y(FwInventory inv, int32_t item)` · [ej. 26](../examples/26_danio_e_inventario)
- `float fw_inv_item_w(FwInventory inv, int32_t item)` · [ej. 26](../examples/26_danio_e_inventario)
- `float fw_inv_item_h(FwInventory inv, int32_t item)` · [ej. 26](../examples/26_danio_e_inventario)

**Mouse: agarrar y soltar**

- `FW_INV_NOTHING = 0`
- `FW_INV_PICKED = 1` — agarro un objeto
- `FW_INV_PLACED = 2` — solto el de la mano
- `FW_INV_SWAPPED = 3` — solto y agarro el que estaba ahi
- `FW_INV_REJECTED = 4` — no entra (lugar ocupado, tipo, borde)
- `int32_t fw_inv_update(FwInventory inv)` — que paso con el click · [ej. 26](../examples/26_danio_e_inventario)
- `FwBool fw_inv_is_hovered(FwInventory inv)`
- `int32_t fw_inv_hovered_item(FwInventory inv)` — 0 = ninguno (tooltips) · [ej. 26](../examples/26_danio_e_inventario)
- `int32_t fw_inv_drop_result(FwInventory inv)` — que pasaria al soltar aca
- `int32_t fw_inv_held(void)` — 0 = mano vacia · [ej. 26](../examples/26_danio_e_inventario)
- `float fw_inv_held_x(void)` — donde dibujarlo · [ej. 26](../examples/26_danio_e_inventario)
- `float fw_inv_held_y(void)` · [ej. 26](../examples/26_danio_e_inventario)
- `void fw_inv_hold(int32_t item)` — agarrar del piso · [ej. 26](../examples/26_danio_e_inventario)
- `int32_t fw_inv_release(void)` — tirarlo: lo saca de la mano · [ej. 26](../examples/26_danio_e_inventario)
- `FwBool fw_inv_return_held(void)` — devolverlo a donde estaba · [ej. 26](../examples/26_danio_e_inventario)
- `void fw_inv_draw(FwInventory inv)` · [ej. 26](../examples/26_danio_e_inventario)
- `void fw_inv_set_colors(FwColor slot, FwColor item, FwColor ok, FwColor bad)` · [ej. 90](../examples/90_vestir_al_portador)


---

## fw_combat.h - Combate cuerpo a cuerpo: movimientos por fases y luchadores.

Un MOVIMIENTO (ataque, esquive, parry, salto, magia) se define una vez y
tiene tres fases: preparacion (se ve venir), activa (pega, esquiva...) y
recuperacion (no se puede hacer otra cosa). Un LUCHADOR tiene vida,
recursos que se regeneran (aguante, mana, equilibrio), hacia donde mira,
bloqueo, puntos debiles y aturdimiento. El motor lleva los tiempos solo.


```c
fw_move_set(TAJO, FW_MOVE_ATTACK, 0.25f, 0.15f, 0.35f);
fw_move_set_damage(TAJO, 20, 30);
fw_move_set_cost(TAJO, FW_RES_STAMINA, 25);
FwFighter heroe = fw_fighter_create(100);
fw_fighter_set_resource(heroe, FW_RES_STAMINA, 100, 40, 0.6f);
if (click) fw_fighter_start(heroe, TAJO);           // si no alcanza el aguante, no
if (cerca) resultado = fw_fighter_hit(heroe, jefe);  // una vez por golpe
if (resultado == FW_HIT_PARRIED) ...                // el jefe lo desvio: heroe aturdido
```

Las posiciones y angulos son del juego (pixeles, casillas...): solo se
usan para saber de que lado llega un golpe. Angulos en grados, 0 = +x,
90 = +y.

- `FW_PHASE_NONE = 0` — libre
- `FW_PHASE_WINDUP = 1` — preparando el movimiento
- `FW_PHASE_ACTIVE = 2` — pega, esquiva, desvia, esta en el aire
- `FW_PHASE_RECOVERY = 3` — terminando
- `FW_PHASE_STAGGER = 4` — aturdido: recibe golpes criticos
- `FW_MOVE_ATTACK = 0` — pega: el juego llama a fw_fighter_hit
- `FW_MOVE_DODGE = 1` — no lo toca nada
- `FW_MOVE_PARRY = 2` — desvia los golpes de adelante y aturde al atacante
- `FW_MOVE_JUMP = 3` — en el aire: los golpes bajos pasan por debajo
- `FW_MOVE_CAST = 4` — magia: el juego la lanza con fw_fighter_entered
- `FW_MOVE_MAX = 64` — numeros de movimiento: de 0 a 63
- `FW_RES_STAMINA = 0` — aguante: atacar, esquivar, bloquear
- `FW_RES_MANA = 1` — magia
- `FW_RES_POISE = 2` — equilibrio: si llega a 0, aturdido
- `FW_RES_COUNT = 3`
- `FW_HIT_NONE = 0` — no corresponde (no esta pegando, ya le pego, muerto)
- `FW_HIT_DODGED = 1` — esquivado o saltado
- `FW_HIT_PARRIED = 2` — desviado: el atacante queda aturdido
- `FW_HIT_BLOCKED = 3` — con la guardia: poco dano, gasta aguante
- `FW_HIT_TAKEN = 4` — recibido
- `FW_HIT_STAGGERED = 5` — recibido y aturdido (equilibrio o guardia rotos)
- `FW_HIT_KILLED = 6`

**Movimientos**

- `void fw_move_set(int32_t move, int32_t kind, float windup, float active, float recovery)` · [ej. 34](../examples/34_duelo)
- `void fw_move_set_cost(int32_t move, int32_t resource, float amount)` · [ej. 34](../examples/34_duelo)
- `void fw_move_set_damage(int32_t move, float damage, float poise_damage)` · [ej. 34](../examples/34_duelo)
- `void fw_move_set_low(int32_t move, FwBool low)` — barrido: se salta · [ej. 34](../examples/34_duelo)
- `void fw_move_set_unblockable(int32_t move, FwBool unblockable)` · [ej. 34](../examples/34_duelo)

**Luchadores**

- `FwFighter fw_fighter_create(float health)` · [ej. 34](../examples/34_duelo)
- `void fw_fighter_free(FwFighter fighter)` · [ej. 34](../examples/34_duelo)
- `void fw_fighter_set_position(FwFighter fighter, float x, float y)` · [ej. 34](../examples/34_duelo)
- `void fw_fighter_set_facing(FwFighter fighter, float degrees)` · [ej. 34](../examples/34_duelo)
- `float fw_fighter_facing(FwFighter fighter)` · [ej. 34](../examples/34_duelo)
- `float fw_fighter_health(FwFighter fighter)` · [ej. 34](../examples/34_duelo)
- `float fw_fighter_max_health(FwFighter fighter)` · [ej. 34](../examples/34_duelo)
- `void fw_fighter_heal(FwFighter fighter, float amount)` — hasta el maximo · [ej. 34](../examples/34_duelo)
- `FwBool fw_fighter_is_dead(FwFighter fighter)` · [ej. 34](../examples/34_duelo)
- `void fw_fighter_set_resource(FwFighter fighter, int32_t resource, float max, float regen, float delay)` · [ej. 34](../examples/34_duelo)
- `float fw_fighter_resource(FwFighter fighter, int32_t resource)` · [ej. 34](../examples/34_duelo)
- `float fw_fighter_resource_max(FwFighter fighter, int32_t resource)` · [ej. 34](../examples/34_duelo)
- `FwBool fw_fighter_spend(FwFighter fighter, int32_t resource, float amount)`
- `FwBool fw_fighter_start(FwFighter fighter, int32_t move)` · [ej. 34](../examples/34_duelo)
- `int32_t fw_fighter_phase(FwFighter fighter)` · [ej. 34](../examples/34_duelo)
- `int32_t fw_fighter_move(FwFighter fighter)` — -1 si esta libre · [ej. 34](../examples/34_duelo)
- `float fw_fighter_phase_progress(FwFighter fighter)` — 0..1 dentro de la fase · [ej. 34](../examples/34_duelo)
- `FwBool fw_fighter_entered(FwFighter fighter, int32_t phase)` — empezo en este frame · [ej. 34](../examples/34_duelo)
- `FwBool fw_fighter_is_free(FwFighter fighter)` · [ej. 34](../examples/34_duelo)
- `void fw_fighter_set_blocking(FwFighter fighter, FwBool blocking)` · [ej. 34](../examples/34_duelo)
- `FwBool fw_fighter_is_blocking(FwFighter fighter)` · [ej. 34](../examples/34_duelo)
- `void fw_fighter_set_guard(FwFighter fighter, float arc, float keep)` · [ej. 34](../examples/34_duelo)
- `void fw_fighter_set_weak_spot(FwFighter fighter, float angle, float arc, float multiplier)` · [ej. 34](../examples/34_duelo)
- `void fw_fighter_set_stagger(FwFighter fighter, float seconds, float critical)` · [ej. 34](../examples/34_duelo)
- `void fw_fighter_stagger(FwFighter fighter)` — aturdirlo ya
- `int32_t fw_fighter_hit(FwFighter attacker, FwFighter target)` · [ej. 34](../examples/34_duelo)
- `int32_t fw_fighter_damage(FwFighter target, float from_x, float from_y, float damage, float poise_damage, FwBool low)` · [ej. 34](../examples/34_duelo)
- `float fw_fighter_last_damage(FwFighter fighter)` — el ultimo recibido · [ej. 34](../examples/34_duelo)
- `float fw_fighter_last_multiplier(FwFighter fighter)` — mayor a 1: debil o critico · [ej. 34](../examples/34_duelo)
- `void fw_move_set_cooldown(int32_t move, float seconds)` · [ej. 35](../examples/35_equipo_y_habilidades)
- `float fw_fighter_cooldown(FwFighter fighter, int32_t move)` · [ej. 35](../examples/35_equipo_y_habilidades)
- `void fw_move_set_knockback(int32_t move, float distance)` · [ej. 35](../examples/35_equipo_y_habilidades)
- `void fw_fighter_push(FwFighter fighter, float dir_x, float dir_y, float distance)`
- `float fw_fighter_push_x(FwFighter fighter)` · [ej. 35](../examples/35_equipo_y_habilidades)
- `float fw_fighter_push_y(FwFighter fighter)` · [ej. 35](../examples/35_equipo_y_habilidades)
- `void fw_fighter_set_attack_multiplier(FwFighter fighter, float multiplier)` · [ej. 35](../examples/35_equipo_y_habilidades)
- `void fw_fighter_set_armor(FwFighter fighter, float reduction)` · [ej. 35](../examples/35_equipo_y_habilidades)


---

## fw_stats.h - Estadisticas con modificadores (equipo, mejoras, maldiciones).

Cada estadistica tiene un valor base. Los MODIFICADORES suman y/o
multiplican, y vienen de una FUENTE con nombre (la espada, la pocion de
fuerza): al sacarse el objeto se saca la fuente entera. Pueden durar
unos segundos (mejoras) o para siempre (equipo, seconds = 0).


```c
valor = (base + suma de 'add') * (1 + suma de 'percent')

FwStats st = fw_stats_create();
fw_stats_set_base(st, "fuerza", 10);
fw_stats_add(st, "espada", "fuerza", 5, 0, 0);       // +5 mientras la tenga
fw_stats_add(st, "furia", "fuerza", 0, 0.5f, 8);     // +50 % por 8 segundos
float fuerza = fw_stats_get(st, "fuerza");           // (10 + 5) * 1.5 = 22.5
fw_stats_remove(st, "espada");                       // se la saco
```

Volver a agregar la misma fuente y estadistica la reemplaza (renueva el
tiempo). Los tiempos corren con fw_delta (respetan pausa y camara lenta).

- `FwStats fw_stats_create(void)` · [ej. 35](../examples/35_equipo_y_habilidades)
- `void fw_stats_free(FwStats stats)` · [ej. 35](../examples/35_equipo_y_habilidades)
- `void fw_stats_set_base(FwStats stats, const char *stat, float value)` · [ej. 35](../examples/35_equipo_y_habilidades)
- `float fw_stats_base(FwStats stats, const char *stat)` — 0 si no tiene
- `float fw_stats_get(FwStats stats, const char *stat)` — con los modificadores · [ej. 35](../examples/35_equipo_y_habilidades)
- `void fw_stats_add(FwStats stats, const char *source, const char *stat, float add, float percent, float seconds)` · [ej. 35](../examples/35_equipo_y_habilidades)
- `void fw_stats_remove(FwStats stats, const char *source)` — todo lo de esa fuente · [ej. 35](../examples/35_equipo_y_habilidades)
- `FwBool fw_stats_has(FwStats stats, const char *source)`
- `float fw_stats_time_left(FwStats stats, const char *source)` — 0: para siempre o no esta · [ej. 35](../examples/35_equipo_y_habilidades)
- `int32_t fw_stats_source_count(FwStats stats)` · [ej. 35](../examples/35_equipo_y_habilidades)
- `const char *fw_stats_source_name(FwStats stats, int32_t index)` — "" fuera de rango · [ej. 35](../examples/35_equipo_y_habilidades)
- `FwBool fw_stats_to_data(FwStats stats, FwData data, const char *path)`
- `FwBool fw_stats_from_data(FwStats stats, FwData data, const char *path)`


---

## fw_dialog.h - Conversaciones con opciones, condiciones y variables.

Una conversacion es un grafo de NODOS. Cada nodo tiene quien habla, un
texto y, o bien opciones para elegir, o bien a donde sigue. Se escriben
en un .json que se edita sin recompilar:


```c
"curandera": { "speaker": "Curandera", "text": "Me faltan {faltan} hierbas.",
               "choices": [
                  { "text": "Te ayudo", "to": "acepta", "do": "hierbas = 0" },
                  { "text": "Tengo oro", "if": "oro >= 10", "to": "compra" },
                  { "text": "Chau" } ] },          // sin "to": termina
"saludo":    { "next": [ { "if": "ayudo", "to": "gracias" },
                         { "to": "curandera" } ] }  // sin texto: solo elige camino
```

Condiciones ("if"): comparaciones (== != < <= > >=) entre variables,
numeros, 'textos', true y false, unidas con && y ||, con ! y parentesis.
Una variable sola vale si no es 0, false ni vacia.
Acciones ("do", al entrar a un nodo o elegir una opcion), separadas con ;

```c
x = 5      x = 'listo'      x += 1      x -= 10      emit abrir_tienda
```

'emit' deja un evento que el juego lee con fw_dialog_next_event (para lo
que el dialogo no sabe hacer: abrir una tienda, dar un objeto).
En los textos, {x} se reemplaza por el valor de la variable x.

Las variables son un FwData: se pueden compartir entre conversaciones y
con las misiones (fw_quest.h), y se guardan con la partida.


```c
FwDialog charla = fw_dialog_create();
fw_dialog_load(charla, fw_data_load("dialogos.json"), "curandera");
fw_dialog_start(charla, "saludo");
while (fw_dialog_is_active(charla)) ... fw_dialog_update(charla); fw_dialog_draw(charla, ...);
```

- `FwDialog fw_dialog_create(void)` · [ej. 36](../examples/36_pueblo)
- `void fw_dialog_free(FwDialog dialog)` · [ej. 83](../examples/83_voz)

**Contenido**

- `FwBool fw_dialog_load(FwDialog dialog, FwData data, const char *path)` · [ej. 36](../examples/36_pueblo)
- `void fw_dialog_add_node(FwDialog dialog, const char *node, const char *speaker, const char *text)` · [ej. 83](../examples/83_voz)
- `void fw_dialog_add_choice(FwDialog dialog, const char *node, const char *text, const char *to, const char *condition, const char *actions)` · [ej. 83](../examples/83_voz)
- `void fw_dialog_add_next(FwDialog dialog, const char *node, const char *to, const char *condition)` — el primero que se cumple
- `void fw_dialog_set_actions(FwDialog dialog, const char *node, const char *actions)`
- `FwBool fw_dialog_has_node(FwDialog dialog, const char *node)`
- `int32_t fw_dialog_check_all(FwDialog dialog)` · [ej. 36](../examples/36_pueblo)

**Variables**

- `FwData fw_dialog_variables(FwDialog dialog)`
- `void fw_dialog_set_variables(FwDialog dialog, FwData variables)` — compartidas: no las libera · [ej. 36](../examples/36_pueblo)
- `FwBool fw_dialog_test(FwDialog dialog, const char *condition)` — para usar desde el juego
- `void fw_dialog_run(FwDialog dialog, const char *actions)`

**Conversacion en curso**

- `FwBool fw_dialog_start(FwDialog dialog, const char *node)` · [ej. 36](../examples/36_pueblo)
- `void fw_dialog_end(FwDialog dialog)`
- `FwBool fw_dialog_is_active(FwDialog dialog)` · [ej. 36](../examples/36_pueblo)
- `const char *fw_dialog_node(FwDialog dialog)` — "" si no hay
- `const char *fw_dialog_speaker(FwDialog dialog)`
- `const char *fw_dialog_text(FwDialog dialog)` — completo, con {x} reemplazadas
- `int32_t fw_dialog_choice_count(FwDialog dialog)`
- `const char *fw_dialog_choice_text(FwDialog dialog, int32_t index)`
- `FwBool fw_dialog_choose(FwDialog dialog, int32_t index)`
- `FwBool fw_dialog_advance(FwDialog dialog)`
- `const char *fw_dialog_next_event(FwDialog dialog)` — "" si no hay mas · [ej. 36](../examples/36_pueblo)

**Texto que se va escribiendo**

- `void fw_dialog_set_speed(FwDialog dialog, float letters_per_second)` — 0 = de una · [ej. 83](../examples/83_voz)
- `FwBool fw_dialog_is_typing(FwDialog dialog)`
- `const char *fw_dialog_visible_text(FwDialog dialog)` — lo que ya se escribio
- `FwBool fw_dialog_update(FwDialog dialog)` · [ej. 36](../examples/36_pueblo)
- `void fw_dialog_draw(FwDialog dialog, FwFont font, float x, float y, float width, float height)` · [ej. 36](../examples/36_pueblo)
- `int32_t fw_dialog_selected(FwDialog dialog)` — opcion marcada
- `void fw_dialog_set_colors(FwColor box, FwColor text, FwColor speaker, FwColor selected)`


---

## fw_quest.h - Misiones: titulo, objetivo con contador y estado.

El estado vive en un FwData (el mismo de los dialogos y la partida), en

```c
quests.<id>.state     "active", "ready" (objetivo cumplido), "done", "failed"
quests.<id>.progress  cuanto lleva
```

asi un dialogo la puede empezar o preguntar por ella:

```c
"do": "quests.hierbas.state = 'active'"
"if": "quests.hierbas.state == 'ready'"
```

y al guardar la partida se guardan las misiones.


```c
FwQuests misiones = fw_quests_create(estado);            // 0: datos propios
fw_quest_define(misiones, "hierbas", "Hierbas", "Junta hierbas del bosque", 3);
fw_quest_advance(misiones, "hierbas", 1);                // 3 de 3: queda "ready"
const char *cambio = fw_quests_next_change(misiones);    // "hierbas" (para avisar)
```

Los cambios (desde el juego o desde un dialogo) se notan al empezar el
frame siguiente: ahi el contador lleno pasa a "ready" y se avisa.

- `FW_QUEST_NONE = 0` — no empezo
- `FW_QUEST_ACTIVE = 1`
- `FW_QUEST_READY = 2` — objetivo cumplido: falta entregarla
- `FW_QUEST_DONE = 3`
- `FW_QUEST_FAILED = 4`
- `FwQuests fw_quests_create(FwData state)` · [ej. 36](../examples/36_pueblo)
- `void fw_quests_free(FwQuests quests)`
- `FwData fw_quests_data(FwQuests quests)`
- `void fw_quest_define(FwQuests quests, const char *id, const char *title, const char *description, int32_t goal)` · [ej. 36](../examples/36_pueblo)
- `FwBool fw_quest_start(FwQuests quests, const char *id)` — de nuevo si fallo
- `void fw_quest_advance(FwQuests quests, const char *id, int32_t amount)` — solo activa · [ej. 36](../examples/36_pueblo)
- `FwBool fw_quest_complete(FwQuests quests, const char *id)` — activa o lista
- `void fw_quest_fail(FwQuests quests, const char *id)`
- `int32_t fw_quest_state(FwQuests quests, const char *id)` · [ej. 36](../examples/36_pueblo)
- `int32_t fw_quest_progress(FwQuests quests, const char *id)` · [ej. 36](../examples/36_pueblo)
- `int32_t fw_quest_goal(FwQuests quests, const char *id)` · [ej. 36](../examples/36_pueblo)
- `const char *fw_quest_title(FwQuests quests, const char *id)` · [ej. 36](../examples/36_pueblo)
- `const char *fw_quest_description(FwQuests quests, const char *id)` · [ej. 36](../examples/36_pueblo)
- `int32_t fw_quest_count(FwQuests quests)` · [ej. 36](../examples/36_pueblo)
- `const char *fw_quest_id(FwQuests quests, int32_t index)` · [ej. 36](../examples/36_pueblo)
- `const char *fw_quests_next_change(FwQuests quests)` — "" si no hay mas · [ej. 36](../examples/36_pueblo)


---

## fw_world.h - Varias zonas (niveles, interiores, cuevas) que recuerdan lo que paso.

Cada zona es un mapa de texto con puntos de llegada y pasajes a otras
zonas. Al salir de una zona su mapa (con lo que se cambio), sus entidades
con la etiqueta de zona y sus marcas quedan guardadas en un FwData; al
volver aparecen como se dejaron. Ese FwData es la partida.


```c
{ "pueblo": { "map": "assets/pueblo.txt",
              "spawns": { "inicio": [3, 10], "desde_cueva": [27, 4] },
              "links": [ { "at": [28, 4], "to": "cueva", "spawn": "entrada" } ] },
  "cueva":  { ... } }

FwWorld mundo = fw_world_create(estado);        // 0: datos propios
fw_world_load(mundo, fw_data_load("zonas.json"), "");
fw_world_set_entity_tag(mundo, "zona");         // monedas, enemigos, cofres...
fw_world_enter(mundo, "pueblo", "inicio");      // al empezar o al cargar
while (fw_frame()) {
    if (fw_world_entered(mundo)) {              // primer frame en la zona
        mapa = fw_world_grid(mundo);            // colores, jugador en el spawn
        if (fw_world_first_visit(mundo)) ...    // crear sus monedas y enemigos
    }
    fw_world_take_link(mundo, col, fila);       // pisar un pasaje: fundido y cambio
}
```

Para guardar: fw_world_store y fw_data_save. Para cargar: fw_data_copy de
lo leido al mismo FwData y fw_world_restore.

- `FwWorld fw_world_create(FwData state)` · [ej. 37](../examples/37_zonas)
- `void fw_world_free(FwWorld world)`
- `FwData fw_world_data(FwWorld world)`

**Zonas**

- `FwBool fw_world_load(FwWorld world, FwData data, const char *path)` — una clave por zona · [ej. 37](../examples/37_zonas)
- `void fw_world_add_zone(FwWorld world, const char *zone, const char *map_path)`
- `void fw_world_add_spawn(FwWorld world, const char *zone, const char *spawn, int32_t col, int32_t row)`
- `void fw_world_add_link(FwWorld world, const char *zone, int32_t col, int32_t row, const char *to_zone, const char *to_spawn)`
- `int32_t fw_world_zone_count(FwWorld world)` · [ej. 37](../examples/37_zonas)
- `const char *fw_world_zone_name(FwWorld world, int32_t index)` · [ej. 37](../examples/37_zonas)
- `FwBool fw_world_visited(FwWorld world, const char *zone)` · [ej. 37](../examples/37_zonas)
- `void fw_world_set_entity_tag(FwWorld world, const char *tag)` · [ej. 37](../examples/37_zonas)
- `FwBool fw_world_enter(FwWorld world, const char *zone, const char *spawn)` · [ej. 37](../examples/37_zonas)
- `FwBool fw_world_go(FwWorld world, const char *zone, const char *spawn)`
- `void fw_world_set_fade(FwWorld world, float seconds, FwColor color)`
- `FwBool fw_world_changing(FwWorld world)` — fundido en curso: ignorar teclas · [ej. 37](../examples/37_zonas)
- `FwBool fw_world_entered(FwWorld world)` — primer frame en la zona nueva · [ej. 37](../examples/37_zonas)
- `FwBool fw_world_first_visit(FwWorld world)` — nunca se habia entrado · [ej. 37](../examples/37_zonas)
- `const char *fw_world_zone(FwWorld world)` — "" si no hay · [ej. 37](../examples/37_zonas)
- `FwGrid fw_world_grid(FwWorld world)` — el mapa de la zona (es del mundo) · [ej. 37](../examples/37_zonas)
- `int32_t fw_world_spawn_col(FwWorld world)` — donde llego; -1 si no hay · [ej. 37](../examples/37_zonas)
- `int32_t fw_world_spawn_row(FwWorld world)` · [ej. 37](../examples/37_zonas)
- `const char *fw_world_link_to(FwWorld world, int32_t col, int32_t row)`
- `FwBool fw_world_take_link(FwWorld world, int32_t col, int32_t row)` · [ej. 37](../examples/37_zonas)
- `void fw_world_mark(FwWorld world, const char *key)` · [ej. 37](../examples/37_zonas)
- `void fw_world_unmark(FwWorld world, const char *key)`
- `FwBool fw_world_is_marked(FwWorld world, const char *key)` · [ej. 37](../examples/37_zonas)
- `void fw_world_store(FwWorld world)` · [ej. 37](../examples/37_zonas)
- `FwBool fw_world_restore(FwWorld world)` · [ej. 37](../examples/37_zonas)


---

## fw_tileset.h - Dibujar un FwGrid con imagenes: tiles, variantes y autotiling.

El mapa (FwGrid) dice QUE hay en cada casilla; el tileset dice COMO se ve.
Un mismo mapa puede dibujarse con distintos tilesets (cuadrado, isometrico,
de invierno...), y un tileset sirve para muchos mapas.


```c
FwTileset terreno = fw_tileset_create(fw_texture_load("tiles.png"), 16, 16);
fw_tileset_set_tile(terreno, ".", 0);                 // pasto: cuadro 0
fw_tileset_set_variants(terreno, ",", 1, 3);           // cuadros 1..3, uno por casilla
fw_tileset_set_autotile(terreno, "~", 16, FW_AUTOTILE_EDGES, "~");  // agua con orilla
fw_tileset_set_animation(terreno, "~", 2, 3, 16);      // 2 pasos, 3 por segundo
fw_tileset_set_under(terreno, "T", '.');               // el arbol, sobre pasto
fw_tileset_set_raised(terreno, "T#", FW_TRUE);         // altos: se ordenan con los sprites
...
fw_tileset_draw(terreno, mapa);                        // solo lo que se ve
```

Los cuadros se numeran como en fw_draw_frame: de izquierda a derecha y de
arriba a abajo, en una hoja de tiles del mismo tamano.

AUTOTILING: el tile de cada casilla depende de sus vecinas. "joins" son los
valores que cuentan como iguales (las de afuera del mapa, tambien).
 - FW_AUTOTILE_EDGES: 16 tiles, uno por cada combinacion de los 4 lados.

```c
 Tile = primero + N*1 + E*2 + S*4 + O*8 (1 si ese vecino es igual).
 N es la fila de arriba (en isometrico, arriba a la derecha) y E la
 columna siguiente.
```

 - FW_AUTOTILE_BLOB: 47 tiles con esquinas (paredes, costas redondeadas).

```c
 Las 8 vecinas forman un numero (N=1, NE=2, E=4, SE=8, S=16, SO=32,
 O=64, NO=128); una esquina solo cuenta si sus dos lados tambien. Quedan
 47 numeros distintos: el tile i es fw_autotile_blob_mask(i), en orden.
```

Sirven para mapas cuadrados e isometricos (en hexagonos, solo tiles fijos).

Donde cae la imagen: centrada en la casilla y apoyada en su borde de abajo
(un arbol o una pared mas alta que la casilla crece hacia arriba).

- `FW_AUTOTILE_EDGES = 0`
- `FW_AUTOTILE_BLOB = 1`
- `FwTileset fw_tileset_create(FwTexture sheet, int32_t tile_w, int32_t tile_h)` · [ej. 39](../examples/39_tilesets)
- `void fw_tileset_free(FwTileset tileset)`
- `void fw_tileset_set_tile(FwTileset tileset, const char *chars, int32_t frame)`
- `void fw_tileset_set_variants(FwTileset tileset, const char *chars, int32_t first_frame, int32_t count)` · [ej. 39](../examples/39_tilesets)
- `FwTileset fw_tileset_load(const char *json_path)` · [ej. 44](../examples/44_capas_y_paredes)
- `void fw_tileset_set_region(FwTileset tileset, int32_t frame, float sx, float sy, float sw, float sh, float anchor_x, float anchor_y)`
- `void fw_tileset_set_variant_list(FwTileset tileset, const char *chars, const char *frames)` · [ej. 44](../examples/44_capas_y_paredes)
- `void fw_tileset_set_autotile_list(FwTileset tileset, const char *chars, const char *frames, int32_t mode, const char *joins)` · [ej. 44](../examples/44_capas_y_paredes)
- `void fw_tileset_set_autotile(FwTileset tileset, const char *chars, int32_t first_frame, int32_t mode, const char *joins)` · [ej. 39](../examples/39_tilesets)
- `void fw_tileset_set_animation(FwTileset tileset, const char *chars, int32_t steps, float fps, int32_t stride)` — stride: cuadros entre un paso y el otro · [ej. 39](../examples/39_tilesets)
- `void fw_tileset_set_under(FwTileset tileset, const char *chars, int32_t under)` — -1 = nada · [ej. 44](../examples/44_capas_y_paredes)
- `void fw_tileset_set_raised(FwTileset tileset, const char *chars, FwBool raised)` · [ej. 39](../examples/39_tilesets)
- `void fw_tileset_clear(FwTileset tileset, const char *chars)` — sin regla: no se dibuja
- `void fw_tileset_draw(FwTileset tileset, FwGrid grid)` · [ej. 39](../examples/39_tilesets)
- `FW_TILESET_ALL = 0`
- `FW_TILESET_FLOOR = 1` — pisos y lo que va debajo de lo alto
- `FW_TILESET_RAISED = 2` — solo lo alto (set_raised)
- `void fw_tileset_draw_part(FwTileset tileset, FwGrid grid, int32_t part)`
- `int32_t fw_tileset_frame(FwTileset tileset, FwGrid grid, int32_t col, int32_t row)` — -1: nada · [ej. 39](../examples/39_tilesets)
- `void fw_tileset_draw_value(FwTileset tileset, int32_t value, float x, float y, float w, float h)`
- `int32_t fw_autotile_index(FwGrid grid, int32_t col, int32_t row, int32_t mode, const char *joins)`
- `int32_t fw_autotile_blob_mask(int32_t index)` — 0..46 -> vecinas (para dibujar el tileset) · [ej. 39](../examples/39_tilesets)


---

## fw_crowd.h - Muchas unidades que se mueven sin encimarse (estrategia, hordas).

Cada unidad es un agente: un circulo con velocidad que va a donde se le
dice, esquiva a las otras antes de chocarlas (mira hacia adelante, no
solo se empuja), se desliza por las paredes del mapa y se detiene al
llegar. Las que estan quietas se corren para dejar pasar.


```c
FwCrowd multitud = fw_crowd_create(mapa, ".,");         // pisables; 0 = campo abierto
FwAgent soldado = fw_agent_create(multitud, x, y, 6, 60); // radio y pixeles por segundo
fw_agent_set_entity(soldado, entidad);                    // la entidad lo sigue (opcional)
fw_agent_move_to(soldado, destino_x, destino_y);          // con mapa: busca el camino
// o, para un grupo grande al mismo lugar, un solo campo de flujo:
fw_agent_follow(soldado, flujo);
while (fw_frame()) {
    fw_crowd_update(multitud, fw_delta());
    dibujar en fw_agent_x(soldado), fw_agent_y(soldado);
}
```

LLEGAR EN GRUPO: no entran todos en el mismo punto. Un agente tambien
llega cuando toca a otro que ya llego al mismo destino, asi el grupo se
junta alrededor en vez de empujarse para siempre. Si no avanza durante un
rato cerca del destino, se queda ahi; si se traba lejos (trafico, una
esquina), espera y vuelve a buscar el camino desde donde quedo.

SI EL MAPA CAMBIA (un edificio nuevo, un puente roto) no hay que avisar:
los que quedaron adentro salen a la casilla libre mas cercana y los que
caminaban buscan el camino otra vez.

Las posiciones son el CENTRO del agente. Las paredes salen del mapa (las
casillas que no estan en "walkable") y frenan segun su costo
(fw_grid_set_cost). En mapas cuadrados el choque con paredes es exacto;
en otras formas se revisa el centro.

- `FwCrowd fw_crowd_create(FwGrid grid, const char *walkable)` · [ej. 40](../examples/40_unidades)
- `void fw_crowd_free(FwCrowd crowd)` — y sus agentes
- `void fw_crowd_update(FwCrowd crowd, float dt)` · [ej. 40](../examples/40_unidades)
- `int32_t fw_crowd_count(FwCrowd crowd)`
- `FwAgent fw_crowd_agent_at(FwCrowd crowd, float x, float y)` — 0 si no hay
- `int32_t fw_crowd_count_in_rect(FwCrowd crowd, float x, float y, float w, float h)`
- `FwBool fw_crowd_find_spot(FwCrowd crowd, float x, float y, float radius)` · [ej. 41](../examples/41_edificios)
- `float fw_crowd_spot_x(void)` · [ej. 41](../examples/41_edificios)
- `float fw_crowd_spot_y(void)` · [ej. 41](../examples/41_edificios)
- `void fw_crowd_draw_debug(FwCrowd crowd, FwColor color)` — circulos y rumbos · [ej. 40](../examples/40_unidades)
- `FwAgent fw_agent_create(FwCrowd crowd, float x, float y, float radius, float speed)` · [ej. 40](../examples/40_unidades)
- `void fw_agent_free(FwAgent agent)`
- `float fw_agent_x(FwAgent agent)` · [ej. 40](../examples/40_unidades)
- `float fw_agent_y(FwAgent agent)` · [ej. 40](../examples/40_unidades)
- `float fw_agent_vel_x(FwAgent agent)` — para mirar hacia donde camina · [ej. 40](../examples/40_unidades)
- `float fw_agent_vel_y(FwAgent agent)` · [ej. 40](../examples/40_unidades)
- `void fw_agent_set_position(FwAgent agent, float x, float y)`
- `void fw_agent_set_speed(FwAgent agent, float speed)`
- `void fw_agent_set_anchored(FwAgent agent, FwBool anchored)` — no lo empujan · [ej. 40](../examples/40_unidades)
- `void fw_agent_set_entity(FwAgent agent, FwEntity entity)` — centrada en el agente · [ej. 40](../examples/40_unidades)
- `FwBool fw_agent_move_to(FwAgent agent, float x, float y)` — false: no hay camino · [ej. 40](../examples/40_unidades)
- `void fw_agent_follow(FwAgent agent, FwFlow flow)`
- `void fw_agent_stop(FwAgent agent)`
- `FwBool fw_agent_arrived(FwAgent agent)` — llego (o se detuvo) · [ej. 40](../examples/40_unidades)
- `FwBool fw_agent_is_moving(FwAgent agent)`


---

## fw_production.h - Recursos, que se puede hacer y colas de produccion.

Lo comun de un juego de estrategia (y de los de construir ciudades): un
catalogo de cosas con tiempo y costo, requisitos (tecnologias o edificios),
y una cola por edificio que va terminando de a una.


```c
FwProduction prod = fw_production_create(partida);     // 0: datos propios
fw_production_set_resource(prod, "oro", 500);
fw_production_define(prod, "soldado", 4, "oro:50");      // segundos y costo
fw_production_define(prod, "tanque", 9, "oro:200,acero:20");
fw_production_require(prod, "tanque", "fabrica");        // hace falta una fabrica
fw_production_unlock(prod, "fabrica");                   // al construirla (y lock si la destruyen)

fw_production_enqueue(prod, cuartel, "soldado");         // cobra; false si no alcanza
while (fw_frame()) {
    fw_production_update(prod, fw_delta());
    const char *hecho;
    while ((hecho = fw_production_poll(prod))[0])        // lo que termino
        sacar_unidad(fw_production_poll_queue(prod), hecho);
}
```

Las colas se identifican con un numero que elige el juego (el handle del
edificio, por ejemplo). Se cobra al encolar y se devuelve todo al cancelar.
Los recursos viven en el FwData, en "resources.<nombre>", asi entran en la
partida y los dialogos pueden leerlos; fw_production_to_data guarda las
colas y lo desbloqueado.

Lo desbloqueado se cuenta: dos fabricas = 2; destruir una (lock) deja 1 y
sigue habilitado. Una investigacion es un item mas: al terminar, el juego
llama fw_production_unlock con su nombre.

- `FwProduction fw_production_create(FwData store)` · [ej. 41](../examples/41_edificios)
- `void fw_production_free(FwProduction prod)`
- `void fw_production_set_resource(FwProduction prod, const char *name, float amount)` · [ej. 41](../examples/41_edificios)
- `float fw_production_resource(FwProduction prod, const char *name)` · [ej. 41](../examples/41_edificios)
- `void fw_production_add_resource(FwProduction prod, const char *name, float amount)` · [ej. 41](../examples/41_edificios)
- `FwBool fw_production_can_afford(FwProduction prod, const char *cost)` — "oro:50,comida:1"
- `FwBool fw_production_pay(FwProduction prod, const char *cost)` — false: no cobra nada · [ej. 41](../examples/41_edificios)
- `void fw_production_define(FwProduction prod, const char *item, float seconds, const char *cost)` · [ej. 41](../examples/41_edificios)
- `void fw_production_require(FwProduction prod, const char *item, const char *needs)` — "a,b" · [ej. 41](../examples/41_edificios)
- `void fw_production_unlock(FwProduction prod, const char *name)` · [ej. 41](../examples/41_edificios)
- `void fw_production_lock(FwProduction prod, const char *name)`
- `int32_t fw_production_unlocked(FwProduction prod, const char *name)` — cuantas veces · [ej. 41](../examples/41_edificios)
- `FwBool fw_production_can_build(FwProduction prod, const char *item)` · [ej. 41](../examples/41_edificios)
- `const char *fw_production_missing(FwProduction prod, const char *item)` — "" o por que no · [ej. 41](../examples/41_edificios)
- `float fw_production_time(FwProduction prod, const char *item)`
- `const char *fw_production_cost(FwProduction prod, const char *item)` · [ej. 41](../examples/41_edificios)
- `FwBool fw_production_enqueue(FwProduction prod, int32_t queue, const char *item)` · [ej. 41](../examples/41_edificios)
- `void fw_production_cancel(FwProduction prod, int32_t queue, int32_t index)` — devuelve · [ej. 41](../examples/41_edificios)
- `void fw_production_clear_queue(FwProduction prod, int32_t queue, FwBool refund)`
- `int32_t fw_production_queue_count(FwProduction prod, int32_t queue)` · [ej. 41](../examples/41_edificios)
- `const char *fw_production_queue_item(FwProduction prod, int32_t queue, int32_t index)`
- `float fw_production_progress(FwProduction prod, int32_t queue)` — 0..1 del primero · [ej. 41](../examples/41_edificios)
- `void fw_production_set_speed(FwProduction prod, int32_t queue, float multiplier)`
- `void fw_production_set_queue_limit(FwProduction prod, int32_t limit)` — 5
- `void fw_production_update(FwProduction prod, float dt)` · [ej. 41](../examples/41_edificios)
- `const char *fw_production_poll(FwProduction prod)` — "" si no hay mas · [ej. 41](../examples/41_edificios)
- `int32_t fw_production_poll_queue(FwProduction prod)` — de que cola salio · [ej. 41](../examples/41_edificios)
- `FwBool fw_production_to_data(FwProduction prod, FwData data, const char *path)`
- `FwBool fw_production_from_data(FwProduction prod, FwData data, const char *path)`


---

## fw_turns.h - Turnos, jugadores y puntos de movimiento.

Lo que tienen en comun los juegos por turnos (Civilization, tacticos,
juegos de mesa): de quien es el turno, que ronda es, y que piezas de ese
jugador todavia pueden hacer algo este turno.


```c
FwTurns turnos = fw_turns_create();
int rojo  = fw_turns_add_player(turnos, "Rojo");          // 0
int azul  = fw_turns_add_player(turnos, "Azul");          // 1
int guerrero = fw_turns_add_unit(turnos, rojo, 2);       // 2 puntos por turno

while (fw_frame()) {
    if (fw_turns_started(turnos)) ...                      // primer frame de un turno
    int pieza = fw_turns_next_unit(turnos);               // la que espera ordenes, 0 = ninguna
    if (fw_turns_spend(turnos, pieza, costo)) mover(...);   // false: no le alcanza
    if (tecla_enter || fw_turns_all_done(turnos)) fw_turns_end_turn(turnos);
}
```

Al empezar el turno de un jugador, sus piezas recuperan todos sus puntos.
Las piezas son numeros (1, 2, ...): el juego las asocia con sus entidades
o agentes. "Esperar" la manda al final de la fila de este turno; "dormir"
(fortificar, centinela) la saca de la fila en todos los turnos hasta
despertarla. Los jugadores eliminados (set_player_active false) se saltean.

Para mover por un mapa con puntos: fw_grid_find_path y despues
fw_path_steps_within(puntos) dice hasta que paso se llega (fw_grid.h).

- `FwTurns fw_turns_create(void)` · [ej. 42](../examples/42_turnos)
- `void fw_turns_free(FwTurns turns)`
- `int32_t fw_turns_add_player(FwTurns turns, const char *name)` — indice, -1 si falla · [ej. 42](../examples/42_turnos)
- `int32_t fw_turns_player_count(FwTurns turns)`
- `const char *fw_turns_player_name(FwTurns turns, int32_t player)` · [ej. 42](../examples/42_turnos)
- `void fw_turns_set_player_active(FwTurns turns, int32_t player, FwBool active)`
- `FwBool fw_turns_player_active(FwTurns turns, int32_t player)`
- `int32_t fw_turns_active_count(FwTurns turns)`
- `int32_t fw_turns_current(FwTurns turns)` — jugador que juega, -1 si no hay · [ej. 42](../examples/42_turnos)
- `int32_t fw_turns_round(FwTurns turns)` — 1, 2, ... sube cuando todos jugaron · [ej. 42](../examples/42_turnos)
- `void fw_turns_end_turn(FwTurns turns)` · [ej. 42](../examples/42_turnos)
- `FwBool fw_turns_started(FwTurns turns)` — true el frame siguiente a un cambio de turno · [ej. 42](../examples/42_turnos)
- `int32_t fw_turns_add_unit(FwTurns turns, int32_t player, float moves)` — 0 si falla · [ej. 42](../examples/42_turnos)
- `void fw_turns_remove_unit(FwTurns turns, int32_t unit)`
- `FwBool fw_turns_unit_exists(FwTurns turns, int32_t unit)`
- `int32_t fw_turns_unit_owner(FwTurns turns, int32_t unit)` — -1 si no existe · [ej. 42](../examples/42_turnos)
- `void fw_turns_set_unit_owner(FwTurns turns, int32_t unit, int32_t player)`
- `int32_t fw_turns_unit_count(FwTurns turns, int32_t player)` — -1 = de todos
- `int32_t fw_turns_unit(FwTurns turns, int32_t player, int32_t index)` — para recorrerlas
- `float fw_turns_moves(FwTurns turns, int32_t unit)` — lo que le queda · [ej. 42](../examples/42_turnos)
- `float fw_turns_max_moves(FwTurns turns, int32_t unit)` · [ej. 42](../examples/42_turnos)
- `void fw_turns_set_moves(FwTurns turns, int32_t unit, float moves)`
- `void fw_turns_set_max_moves(FwTurns turns, int32_t unit, float moves)`
- `FwBool fw_turns_spend(FwTurns turns, int32_t unit, float amount)` — false: no le alcanza · [ej. 42](../examples/42_turnos)
- `void fw_turns_finish(FwTurns turns, int32_t unit)` — gasta todo: ya hizo lo suyo
- `int32_t fw_turns_next_unit(FwTurns turns)` — del jugador actual; 0 si ninguna · [ej. 42](../examples/42_turnos)
- `int32_t fw_turns_ready_count(FwTurns turns)` · [ej. 42](../examples/42_turnos)
- `FwBool fw_turns_all_done(FwTurns turns)`
- `void fw_turns_wait(FwTurns turns, int32_t unit)` — al final de la fila · [ej. 42](../examples/42_turnos)
- `void fw_turns_set_sleeping(FwTurns turns, int32_t unit, FwBool sleeping)` · [ej. 42](../examples/42_turnos)
- `FwBool fw_turns_sleeping(FwTurns turns, int32_t unit)` · [ej. 42](../examples/42_turnos)
- `FwBool fw_turns_to_data(FwTurns turns, FwData data, const char *path)`
- `FwBool fw_turns_from_data(FwTurns turns, FwData data, const char *path)`


---

## fw_territory.h - Territorio: de quien es cada casilla y que rinde.

Ciudades (o castillos, bases) que reclaman las casillas de alrededor, con
fronteras que crecen, y lo que produce cada casilla segun su terreno. Lo
comun de Civilization, de los juegos de colonias y de los de mapa grande.


```c
FwTerritory tierra = fw_territory_create(mapa);
fw_territory_set_yield(tierra, ".", "comida:2");
fw_territory_set_yield(tierra, "b", "comida:1,produccion:2");
int roma = fw_territory_add_source(tierra, 0, col, fila, 2);   // dueno 0, radio 2
fw_territory_work_best(tierra, roma, 3, "comida:2,produccion:1");  // 3 casillas trabajadas
float comida = fw_territory_source_yield(tierra, roma, "comida");
fw_territory_set_source_radius(tierra, roma, 3);              // la frontera crece
fw_territory_draw(tierra);                                    // relleno y fronteras
```

Cada casilla es de la fuente mas cercana que la alcanza (con la distancia
"redonda" de la forma del mapa: cuadrado, hexagono o isometrico); si dos
estan a la misma distancia, se la queda la mas vieja. Se recalcula solo
cuando cambia una fuente o el mapa. La casilla de la fuente siempre se
trabaja; las demas, las que elija el juego (set_worked) o work_best.
Si una casilla trabajada deja de ser de esa fuente, se deja de trabajar.

Los rendimientos se escriben como los costos de fw_production
("comida:2,oro:1"): el juego suma lo que rinde cada ciudad a sus recursos.

- `FwTerritory fw_territory_create(FwGrid grid)` · [ej. 43](../examples/43_ciudades)
- `void fw_territory_free(FwTerritory territory)`
- `void fw_territory_set_claimable(FwTerritory territory, const char *chars)` — NULL = todas
- `int32_t fw_territory_add_source(FwTerritory territory, int32_t owner, int32_t col, int32_t row, float radius)` · [ej. 43](../examples/43_ciudades)
- `void fw_territory_remove_source(FwTerritory territory, int32_t source)`
- `int32_t fw_territory_source_count(FwTerritory territory)`
- `int32_t fw_territory_source(FwTerritory territory, int32_t index)` — para recorrerlas
- `int32_t fw_territory_source_owner(FwTerritory territory, int32_t source)` — -1 si no existe · [ej. 43](../examples/43_ciudades)
- `void fw_territory_set_source_owner(FwTerritory territory, int32_t source, int32_t owner)`
- `int32_t fw_territory_source_col(FwTerritory territory, int32_t source)` · [ej. 43](../examples/43_ciudades)
- `int32_t fw_territory_source_row(FwTerritory territory, int32_t source)` · [ej. 43](../examples/43_ciudades)
- `float fw_territory_source_radius(FwTerritory territory, int32_t source)`
- `void fw_territory_set_source_radius(FwTerritory territory, int32_t source, float radius)` · [ej. 43](../examples/43_ciudades)
- `int32_t fw_territory_source_at(FwTerritory territory, int32_t col, int32_t row)` — la que esta ahi · [ej. 43](../examples/43_ciudades)
- `int32_t fw_territory_owner(FwTerritory territory, int32_t col, int32_t row)` — -1 = de nadie · [ej. 43](../examples/43_ciudades)
- `int32_t fw_territory_claimed_by(FwTerritory territory, int32_t col, int32_t row)` — fuente, 0 = ninguna · [ej. 43](../examples/43_ciudades)
- `int32_t fw_territory_count(FwTerritory territory, int32_t owner)` — casillas · [ej. 43](../examples/43_ciudades)
- `int32_t fw_territory_source_cells(FwTerritory territory, int32_t source)`
- `void fw_territory_set_yield(FwTerritory territory, const char *chars, const char *yield)` · [ej. 43](../examples/43_ciudades)
- `float fw_territory_cell_yield(FwTerritory territory, int32_t col, int32_t row, const char *name)`
- `FwBool fw_territory_set_worked(FwTerritory territory, int32_t source, int32_t col, int32_t row, FwBool worked)` · [ej. 43](../examples/43_ciudades)
- `FwBool fw_territory_worked(FwTerritory territory, int32_t col, int32_t row)` · [ej. 43](../examples/43_ciudades)
- `int32_t fw_territory_worked_count(FwTerritory territory, int32_t source)` — sin contar el centro · [ej. 43](../examples/43_ciudades)
- `void fw_territory_work_best(FwTerritory territory, int32_t source, int32_t count, const char *weights)` · [ej. 43](../examples/43_ciudades)
- `float fw_territory_source_yield(FwTerritory territory, int32_t source, const char *name)` · [ej. 43](../examples/43_ciudades)
- `void fw_territory_set_color(FwTerritory territory, int32_t owner, FwColor color)` · [ej. 43](../examples/43_ciudades)
- `void fw_territory_draw(FwTerritory territory)` · [ej. 43](../examples/43_ciudades)
- `void fw_territory_draw_worked(FwTerritory territory, int32_t source, FwColor color)` · [ej. 43](../examples/43_ciudades)
- `FwBool fw_territory_to_data(FwTerritory territory, FwData data, const char *path)`
- `FwBool fw_territory_from_data(FwTerritory territory, FwData data, const char *path)`


---

## fw_replay.h - Entrada simulada y partidas grabadas.

SIMULAR: el juego (o una prueba) aprieta teclas y mueve el mouse por
codigo. Lo simulado entra en el proximo fw_frame por el mismo camino que
lo real: fw_is_key_down, fw_was_mouse_pressed, fw_action... no notan la
diferencia.


```c
fw_input_simulate_key_tap(FW_KEY_SPACE);         // apretar y soltar
fw_input_simulate_click(300, 200, FW_MOUSE_LEFT); // mover, apretar y soltar
```

GRABAR Y REPETIR: una partida grabada guarda, frame por frame, la entrada,
el tiempo de cada frame (fw_delta, fw_time) y las semillas de
fw_random_randomize. Repetirla da exactamente la misma partida, aunque la
PC sea mas rapida o mas lenta: sirve para reproducir un error, para
demostraciones y para probar un juego sin manos.


```c
fw_record_start("partida.rec");  ...jugar...  fw_record_stop();
fw_replay_start("partida.rec");  // la entrada real se ignora hasta el final
```

Sin tocar el juego, con variables de entorno:

```c
FW_RECORD=partida.rec   graba desde fw_init y guarda al cerrar
FW_REPLAY=partida.rec   repite desde fw_init; al terminar sale solo (y
                        guarda FW_SCREENSHOT si se pidio)
```

Una repeticion empezada a mitad del juego tiene que arrancar en el mismo
estado en que se empezo a grabar (por ejemplo, las dos al entrar al nivel).
Mientras se graba o se repite, fw_time cuenta el tiempo del juego (la suma
de los fw_delta sin escala), no el del reloj.

- `void fw_input_simulate_key(int32_t key, FwBool down)` · [ej. 45](../examples/45_grabar_partidas)
- `void fw_input_simulate_key_tap(int32_t key)` — apretada este frame, suelta el proximo
- `void fw_input_simulate_mouse_move(float x, float y)`
- `void fw_input_simulate_mouse_button(int32_t button, FwBool down)`
- `void fw_input_simulate_click(float x, float y, int32_t button)`
- `void fw_input_simulate_wheel(float amount)`
- `void fw_input_simulate_text(const char *text)` — UTF-8, hasta 31 bytes
- `void fw_input_simulate_pad_button(int32_t pad, int32_t button, FwBool down)`
- `void fw_input_simulate_pad_axis(int32_t pad, int32_t axis, float value)`
- `int32_t fw_input_simulate_pending(void)` — eventos que faltan entregar
- `FwBool fw_record_start(const char *path)` · [ej. 45](../examples/45_grabar_partidas)
- `FwBool fw_record_stop(void)` — guarda el archivo · [ej. 45](../examples/45_grabar_partidas)
- `FwBool fw_record_is_active(void)` · [ej. 45](../examples/45_grabar_partidas)
- `int64_t fw_record_frames(void)` — frames grabados hasta ahora · [ej. 45](../examples/45_grabar_partidas)
- `FwBool fw_replay_start(const char *path)` · [ej. 45](../examples/45_grabar_partidas)
- `void fw_replay_stop(void)` — vuelve la entrada real · [ej. 45](../examples/45_grabar_partidas)
- `FwBool fw_replay_is_active(void)` · [ej. 45](../examples/45_grabar_partidas)
- `FwBool fw_replay_finished(void)` — llego al final (y no se paro antes)
- `int64_t fw_replay_frame(void)` — frame actual, desde 0 · [ej. 45](../examples/45_grabar_partidas)
- `int64_t fw_replay_length(void)` — frames de la grabacion · [ej. 45](../examples/45_grabar_partidas)
- `int32_t fw_replay_live_key(void)` · [ej. 45](../examples/45_grabar_partidas)


---

## fw_post.h - Retoque final de la imagen: el "look" del juego.

Sobre todo para pixel art oscuro: una vineta que se cierra en escalones
tramados (como en una paleta corta), grano de pelicula, un tinte que tiñe
toda la escena y destellos de pantalla (un golpe, morir, curarse).


```c
fw_post_set_vignette(0.8f, fw_rgb(8, 4, 10));   // bordes casi negros
fw_post_set_grain(0.08f);
fw_post_set_tint(fw_rgb(235, 220, 200));        // calido, gastado
while (fw_frame()) {
    ...mundo, luces...
    fw_post_draw();                 // retoca lo dibujado hasta aca
    ...interfaz (queda limpia)...
    if (me_pegaron) fw_post_flash(fw_rgba(255, 0, 0, 120), 0.2f);
}
```

Si no se llama a fw_post_draw, el retoque se aplica solo al final del
frame (sobre todo, interfaz incluida). Trabaja a la resolucion logica:
con fw_set_logical_size chica, la vineta y el grano son de pixeles gordos.
El grano usa su propio azar: no cambia fw_random ni las repeticiones.

- `void fw_post_set_vignette(float strength, FwColor color)` — 0 = sin, 1 = bordes llenos · [ej. 46](../examples/46_pixel_y_retoque)
- `void fw_post_set_vignette_size(float inner)` — 0..1: donde empieza a oscurecer (0.35)
- `void fw_post_set_dither(int32_t steps)` — escalones de la vineta; 0 = suave (4)
- `void fw_post_set_grain(float amount)` — 0 = sin, 1 = mucho · [ej. 46](../examples/46_pixel_y_retoque)
- `void fw_post_set_tint(FwColor color)` — multiplica la escena; FW_WHITE = sin · [ej. 46](../examples/46_pixel_y_retoque)
- `void fw_post_flash(FwColor color, float seconds)` — el alfa del color, apagandose · [ej. 46](../examples/46_pixel_y_retoque)
- `FwBool fw_post_is_flashing(void)`
- `void fw_post_draw(void)` — aplica ya; despues de esto, el resto del frame queda limpio · [ej. 46](../examples/46_pixel_y_retoque)
- `void fw_post_reset(void)` — todo apagado


---

## fw_decal.h - Marcas que quedan en el piso: sangre, quemaduras, restos.

Todo lo que se marca se pinta UNA vez en una capa del tamano de la zona del
mundo (una textura) y despues se dibuja entera como un piso mas: mil
manchas cuestan lo mismo que una. Las marcas no se borran solas.


```c
fw_decal_setup(0, 0, ancho_mapa, alto_mapa);     // zona en pixeles del mundo
...al pegar:
fw_decal_splat(x, y, 5, fw_rgba(90, 0, 0, 220));  // mancha irregular de pixeles
fw_decal_stamp(hoja, 0, 0, 16, 16, x, y, 90, fw_rgb(60, 50, 50));   // un cuerpo tirado
...cada frame, despues del piso y antes de los personajes:
fw_decal_draw();
```

Para sangre en una pared, una columna o un objeto (que no son piso),
fw_decal_make da una mancha suelta como textura: se dibuja encima de la
pieza, a su misma profundidad con fw_sort.

Las manchas son de pixeles enteros (sirven para pixel art) y su forma sale
de un azar propio: no cambia fw_random ni las partidas grabadas. Dentro de
fw_sort_begin/end quedan debajo de todo, como el piso.

- `FwBool fw_decal_setup(float x, float y, float width, float height)` · [ej. 47](../examples/47_sangre_y_mouse)
- `void fw_decal_splat(float x, float y, float radius, FwColor color)` · [ej. 47](../examples/47_sangre_y_mouse)
- `void fw_decal_stamp(FwTexture tex, float src_x, float src_y, float src_w, float src_h, float x, float y, float angle_deg, FwColor tint)` — centrada en x, y · [ej. 47](../examples/47_sangre_y_mouse)
- `void fw_decal_draw(void)` · [ej. 47](../examples/47_sangre_y_mouse)
- `FwTexture fw_decal_make(float radius, FwColor color)` — mancha suelta (centrada); la libera el juego · [ej. 47](../examples/47_sangre_y_mouse)
- `void fw_decal_clear(void)` · [ej. 47](../examples/47_sangre_y_mouse)
- `int32_t fw_decal_count(void)` — marcas desde el ultimo setup o clear · [ej. 47](../examples/47_sangre_y_mouse)


---

## fw_weather.h - Clima y atmosfera: lluvia, nieve, nubes, niebla, viento y tormenta.

Se dibuja sobre el mundo, en coordenadas de pantalla, pero anclado al mundo:
si la camara se mueve, la lluvia y la niebla no "viajan" con ella.


```c
fw_weather_set_rain(0.7f);                       // cantidad: 0 nada .. 1 diluvio
fw_weather_set_rain_intensity(0.8f);             // fuerza: 0 garua .. 1 aguacero
fw_weather_set_wind(-0.3f);                      // inclina la lluvia, corre la niebla
fw_weather_set_fog(0.5f, fw_rgb(60, 66, 80));    // niebla tramada en bancos
fw_weather_set_storm(6);                         // ~6 relampagos por minuto
fw_weather_set_snow(0.5f);                       // copos que bajan lento y se mecen
fw_weather_set_clouds(0.6f);                     // sombras de nubes que corre el viento
...cada frame, despues del mundo y antes de la interfaz:
fw_weather_draw();
if (fw_weather_lightning_started()) ...trueno (con demora)...
luz = fw_weather_lightning_level();              // 0..1 para aclarar el ambiente
```

Cantidad e intensidad van aparte: mucha lluvia floja (garua espesa) o
pocas gotas que caen con fuerza (aguacero que empieza). La intensidad
(0.5 si no se dice) cambia la velocidad y el largo de las gotas, lo que
se notan y cuanto salpican. La nieve la lleva el viento mucho mas que a la
lluvia. Las nubes no tapan la vista: son sombras suaves que pasan por el
suelo; para que el dia se oscurezca, el juego baja su luz con
fw_weather_cloud_level().
Atmosfera que cambia: fw_weather_set_transition(8) hace que los proximos
cambios lleguen de a poco en 8 segundos (se nubla, para de llover...).
El azar es propio: no cambia fw_random y se repite igual en partidas
grabadas. Si el juego no llama a fw_weather_draw, se dibuja al final del
frame (antes de fw_post).

- `void fw_weather_set_rain(float amount)` — 0..1 · [ej. 48](../examples/48_clima_y_agua)
- `void fw_weather_set_rain_intensity(float intensity)` — 0..1 (0.5) · [ej. 91](../examples/91_cuanta_lluvia_y_que_tan_fuerte)
- `void fw_weather_set_wind(float wind)` — -1..1 · [ej. 48](../examples/48_clima_y_agua)
- `void fw_weather_set_snow(float amount)` — 0..1
- `void fw_weather_set_clouds(float amount)` — 0..1
- `float fw_weather_snow_level(void)` — valor actual
- `float fw_weather_cloud_level(void)` — valor actual
- `float fw_weather_wind_level(void)` — valor actual
- `void fw_weather_set_fog(float amount, FwColor color)` — 0..1 · [ej. 48](../examples/48_clima_y_agua)
- `void fw_weather_set_storm(float strikes_per_minute)` — 0 = sin relampagos · [ej. 48](../examples/48_clima_y_agua)
- `void fw_weather_set_transition(float seconds)` — 0 = cambios de una · [ej. 48](../examples/48_clima_y_agua)
- `void fw_weather_lightning(void)` — un relampago ahora · [ej. 48](../examples/48_clima_y_agua)
- `float fw_weather_lightning_level(void)` — 0..1 · [ej. 48](../examples/48_clima_y_agua)
- `FwBool fw_weather_lightning_started(void)` — este frame · [ej. 48](../examples/48_clima_y_agua)
- `float fw_weather_rain_level(void)` — valor actual (en transicion) · [ej. 91](../examples/91_cuanta_lluvia_y_que_tan_fuerte)
- `float fw_weather_rain_intensity_level(void)` — valor actual · [ej. 91](../examples/91_cuanta_lluvia_y_que_tan_fuerte)
- `float fw_weather_fog_level(void)`
- `void fw_weather_draw(void)` · [ej. 48](../examples/48_clima_y_agua)
- `void fw_weather_reset(void)` — despejado


---

## fw_water.h - Agua en el piso: reflejos que ondulan, ondas y brillos.

El agua son las casillas de un mapa (FwGrid cuadrado) con ciertos valores.
Lo que se dibuja entre fw_water_begin y fw_water_end va a una capa de
reflejos: al cerrar se recorta a las casillas de agua, se ondula por filas
y se tine con el color del agua. El piso de agua lo dibuja el juego (con
su tileset) antes; los personajes, despues.


```c
fw_water_setup(mapa, "~");                         // casillas de agua
fw_water_set_color(fw_rgba(40, 60, 80, 170));      // tinte y fuerza del reflejo
...cada frame, despues del piso:
fw_water_begin();
fw_water_reflect(hoja, sx, sy, 16, 28, x, y, 16, 28, flip, FW_WHITE);  // como se dibuja normal
fw_water_end();
...al pisar agua:
if (fw_water_is_at(x, pies)) fw_water_ripple(x, pies);
```

fw_water_reflect espeja hacia abajo desde el borde de abajo del dibujo (los
pies). Un personaje con animador: fw_water_reflect_anim(anim, x, y), con el
mismo (x, y) de fw_anim_draw; espeja desde el origen (los pies) con su
tinte y su escala, aunque los cuadros vengan recortados (Aseprite).
Entre begin y end tambien se puede dibujar cualquier cosa (luces, fuego) y
queda como reflejo. Usa la camara como todo lo demas.

- `FwBool fw_water_setup(FwGrid grid, const char *chars)` — 0 = sin agua · [ej. 48](../examples/48_clima_y_agua)
- `void fw_water_set_color(FwColor color)` — alfa = fuerza del reflejo · [ej. 48](../examples/48_clima_y_agua)
- `void fw_water_set_waves(float amplitude, float wavelength, float speed)` — pixeles · [ej. 48](../examples/48_clima_y_agua)
- `void fw_water_set_shimmer(float amount)` — brillos sueltos 0..1
- `FwBool fw_water_is_at(float x, float y)` · [ej. 48](../examples/48_clima_y_agua)
- `void fw_water_ripple(float x, float y)` — onda que se abre · [ej. 48](../examples/48_clima_y_agua)
- `void fw_water_begin(void)` · [ej. 48](../examples/48_clima_y_agua)
- `void fw_water_reflect(FwTexture tex, float src_x, float src_y, float src_w, float src_h, float x, float y, float w, float h, int32_t flip, FwColor tint)` · [ej. 48](../examples/48_clima_y_agua)
- `void fw_water_reflect_anim(FwAnimator anim, float x, float y)` — x, y: su origen · [ej. 88](../examples/88_golpe_a_tiempo)
- `void fw_water_end(void)` · [ej. 48](../examples/48_clima_y_agua)


---

## fw_ambience.h - El sonido de cada lugar: zonas con sonidos de fondo en

loop, sonidos sueltos al azar alrededor (una gota, un cuervo) y el eco de
la sala. Al pasar de una zona a otra todo se funde solo.


```c
fw_ambience_zone("patio", 0, 0, 640, 360);            // un rectangulo
fw_ambience_zone_cells("charcos", mapa, "~");          // o casillas del mapa
fw_ambience_loop("patio", lluvia, 0.6f);               // de fondo, mientras estes ahi
fw_ambience_random("cripta", gota, 1.5f, 4.0f, 0.7f);  // cada 1.5..4 s, en algun lugar cerca
fw_ambience_reverb("cripta", 0.6f, 0.9f);              // eco de sala grande
fw_ambience_muffle("charcos", 0.3f);
```

Donde esta el oyente (el de fw_audio: la camara o fw_audio_set_listener)
manda: si hay varias zonas encima gana la ultima creada (la mas chica,
en general: la sala adentro del patio). Afuera de todas suena la zona por
defecto (fw_ambience_set_default), si hay. Si alguna zona tiene eco o
sonido apagado, fw_ambience maneja fw_audio_set_reverb / _set_muffle.

- `FW_AMBIENCE_MAX_ZONES = 32`

**Zonas (por nombre; volver a crearla la redefine)**

- `FwBool fw_ambience_zone(const char *name, float x, float y, float w, float h)` · [ej. 49](../examples/49_sonido_ambiente)
- `FwBool fw_ambience_zone_cells(const char *name, FwGrid grid, const char *chars)` · [ej. 49](../examples/49_sonido_ambiente)
- `void fw_ambience_set_default(const char *name)` — "" = ninguna · [ej. 49](../examples/49_sonido_ambiente)
- `void fw_ambience_clear(void)` — borra todo y calla · [ej. 49](../examples/49_sonido_ambiente)

**Que suena en cada una (hasta 4 loops y 4 sueltos por zona)**

- `FwBool fw_ambience_loop(const char *zone, FwSound sound, float volume)` · [ej. 49](../examples/49_sonido_ambiente)
- `FwBool fw_ambience_random(const char *zone, FwSound sound, float min_seconds, float max_seconds, float volume)` · [ej. 49](../examples/49_sonido_ambiente)
- `void fw_ambience_reverb(const char *zone, float amount, float room)` · [ej. 49](../examples/49_sonido_ambiente)
- `void fw_ambience_muffle(const char *zone, float amount)` · [ej. 49](../examples/49_sonido_ambiente)

**Fundidos y consultas**

- `void fw_ambience_set_fade(float seconds)` — al cambiar de zona (1.5) · [ej. 49](../examples/49_sonido_ambiente)
- `const char *fw_ambience_current(void)` — "" si ninguna · [ej. 49](../examples/49_sonido_ambiente)
- `float fw_ambience_level(const char *zone)` — 0..1: cuanto suena ahora · [ej. 49](../examples/49_sonido_ambiente)
- `void fw_ambience_set_volume(float volume)` — todo el ambiente (1) · [ej. 49](../examples/49_sonido_ambiente)


---

## fw_brain.h - Cerebros para la IA: estados con nombre y cuando cambiar.

Un cerebro esta siempre en UN estado ("patrulla", "perseguir"...) y pasa
a otro cuando se cumple una condicion escrita en texto, con las mismas
reglas que los dialogos (== != < <= > >=, &&, ||, !, parentesis):


```c
FwBrain cerebro = fw_brain_create("patrulla");
fw_brain_add_transition(cerebro, "patrulla",  "perseguir", "ve");
fw_brain_add_transition(cerebro, "perseguir", "buscar",    "!ve");
fw_brain_add_transition(cerebro, "buscar",    "perseguir", "ve");
fw_brain_add_transition(cerebro, "buscar",    "patrulla",  "time > 6");
fw_brain_add_transition(cerebro, "*",         "huir",      "vida < 0.25");  // desde cualquiera

cada frame: se le cuenta lo que pasa y decide
fw_brain_set_bool(cerebro, "ve", fw_senses_sees(ojos));
fw_brain_set_number(cerebro, "vida", vida / vida_maxima);
fw_brain_update(cerebro, dt);
if (fw_brain_entered(cerebro) && fw_brain_is(cerebro, "perseguir")) gritar();
if (fw_brain_is(cerebro, "perseguir")) ir_hacia(jugador);
```

Las transiciones se revisan en el orden en que se agregaron y cambia una
sola vez por update. Variables que pone el cerebro solo: "time" (segundos
en el estado) y "random" (0..1, nuevo en cada update, de fw_random: para
decisiones al azar que se repiten igual en una partida grabada).
Las variables son un FwData (fw_brain_data): se pueden guardar o compartir.

- `FwBrain fw_brain_create(const char *initial_state)` · [ej. 50](../examples/50_sigilo)
- `void fw_brain_free(FwBrain brain)` · [ej. 50](../examples/50_sigilo)
- `FwBool fw_brain_add_transition(FwBrain brain, const char *from, const char *to, const char *condition)` — false: mal escrita · [ej. 50](../examples/50_sigilo)

**Lo que sabe**

- `void fw_brain_set_number(FwBrain brain, const char *name, double value)` · [ej. 50](../examples/50_sigilo)
- `void fw_brain_set_bool(FwBrain brain, const char *name, FwBool value)` · [ej. 50](../examples/50_sigilo)
- `double fw_brain_number(FwBrain brain, const char *name)` · [ej. 50](../examples/50_sigilo)
- `FwData fw_brain_data(FwBrain brain)` — sus variables

**Decidir**

- `void fw_brain_update(FwBrain brain, float dt)` · [ej. 50](../examples/50_sigilo)
- `void fw_brain_go(FwBrain brain, const char *state)` — a mano, ya · [ej. 50](../examples/50_sigilo)
- `const char *fw_brain_state(FwBrain brain)` · [ej. 50](../examples/50_sigilo)
- `const char *fw_brain_previous(FwBrain brain)` — "" si no hubo · [ej. 50](../examples/50_sigilo)
- `FwBool fw_brain_is(FwBrain brain, const char *state)` · [ej. 50](../examples/50_sigilo)
- `FwBool fw_brain_entered(FwBrain brain)` — cambio en el ultimo update · [ej. 50](../examples/50_sigilo)
- `float fw_brain_time(FwBrain brain)` — segundos en el estado · [ej. 50](../examples/50_sigilo)


---

## fw_senses.h - Lo que un enemigo ve y oye, y lo que recuerda.

VER: un cono hacia donde mira (alcance y angulo) que las paredes del mapa
tapan. Muy cerca (fw_senses_set_near) te nota aunque estes de espaldas.
OIR: los ruidos del mundo (fw_senses_noise: un paso, un golpe, una
puerta) llegan hasta su radio por el oido de cada uno.
RECORDAR: donde te vio u oyo por ultima vez, y hace cuanto.
SOSPECHAR: la "alerta" sube de a poco mientras te ve (mas rapido cuanto
mas cerca) y baja cuando no; recien en 1 esta seguro. Asi hay tiempo de
esconderse, como en los juegos de sigilo.


```c
FwSenses ojos = fw_senses_create(120, 90, 1);     // 120 px, 90 grados, oido normal
fw_senses_set_walls(ojos, mapa, "#");
cada frame:
fw_senses_update(ojos, x, y, mira_grados, jugador_x, jugador_y, dt);
if (fw_senses_alerted(ojos)) perseguir();
else if (fw_senses_remembers(ojos)) ir_a(fw_senses_last_x(ojos), fw_senses_last_y(ojos));

y cuando el jugador hace ruido:
fw_senses_noise(jugador_x, jugador_y, corriendo ? 120 : 40);
```

Con un cerebro (fw_brain) se conectan asi:

```c
fw_brain_set_bool(cerebro, "ve", fw_senses_sees(ojos));
fw_brain_set_number(cerebro, "alerta", fw_senses_awareness(ojos));
```

- `FwSenses fw_senses_create(float view_range, float view_angle_deg, float hearing)` · [ej. 50](../examples/50_sigilo)
- `void fw_senses_free(FwSenses senses)` · [ej. 50](../examples/50_sigilo)
- `void fw_senses_set_walls(FwSenses senses, FwGrid grid, const char *opaque)` · [ej. 50](../examples/50_sigilo)
- `void fw_senses_set_near(FwSenses senses, float radius)` — 0 = no · [ej. 50](../examples/50_sigilo)
- `void fw_senses_set_memory(FwSenses senses, float seconds)` — 8 · [ej. 50](../examples/50_sigilo)
- `void fw_senses_set_alert_speed(FwSenses senses, float rise, float fall)` — 1.5 y 0.25 por segundo · [ej. 50](../examples/50_sigilo)
- `void fw_senses_set_view(FwSenses senses, float view_range, float view_angle_deg)` · [ej. 50](../examples/50_sigilo)
- `void fw_senses_update(FwSenses senses, float x, float y, float facing_deg, float target_x, float target_y, float dt)` · [ej. 50](../examples/50_sigilo)
- `FwBool fw_senses_sees(FwSenses senses)` — lo ve ahora · [ej. 50](../examples/50_sigilo)
- `FwBool fw_senses_heard(FwSenses senses)` — oyo algo en este update · [ej. 50](../examples/50_sigilo)
- `float fw_senses_awareness(FwSenses senses)` — 0 tranquilo .. 1 seguro · [ej. 50](../examples/50_sigilo)
- `FwBool fw_senses_alerted(FwSenses senses)` — alerta en 1 · [ej. 50](../examples/50_sigilo)
- `FwBool fw_senses_remembers(FwSenses senses)` — sabe donde buscar · [ej. 50](../examples/50_sigilo)
- `float fw_senses_last_x(FwSenses senses)` — ultimo lugar visto u oido · [ej. 50](../examples/50_sigilo)
- `float fw_senses_last_y(FwSenses senses)` · [ej. 50](../examples/50_sigilo)
- `float fw_senses_last_age(FwSenses senses)` — segundos; -1 = nunca · [ej. 50](../examples/50_sigilo)
- `void fw_senses_forget(FwSenses senses)` · [ej. 50](../examples/50_sigilo)
- `void fw_senses_noise(float x, float y, float radius)` · [ej. 50](../examples/50_sigilo)
- `void fw_senses_draw(FwSenses senses, float x, float y, float facing_deg, FwColor color)` · [ej. 50](../examples/50_sigilo)


---

## fw_lang.h - El juego en varios idiomas.

Los textos van en un .json, un objeto por idioma (se pueden anidar: la
clave "menu.jugar" es "jugar" adentro de "menu"). UTF-8: tildes, eñes y
lo que haga falta, con una fuente TTF que las tenga (fw_font_load).


```c
{ "es": { "_name": "Español",
          "menu": { "jugar": "Jugar", "salir": "Salir" },
          "monedas": { "zero": "Sin monedas", "one": "Una moneda", "other": "{n} monedas" },
          "hola": "¡Hola, {nombre}!" },
  "en": { "_name": "English", "menu": { "jugar": "Play", ... }, ... } }

fw_lang_load("textos.json");
fw_lang_set(fw_lang_system());          // el del sistema, si esta (si no, el primero)
fw_draw_text(letra, fw_tr("menu.jugar"), x, y, color);
fw_draw_text(letra, fw_tr_count("monedas", 3), x, y, color);   // "3 monedas"
fw_tr_vars("hola", datos)               // {nombre} sale de un FwData
```

Si falta una clave en el idioma elegido se usa el de respaldo
(fw_lang_set_fallback, el primero cargado si no se dijo), y si tampoco
esta, la clave misma: se ve en pantalla que falta (y fw_lang_missing la
cuenta). Los textos devueltos duran hasta 8 llamadas mas a fw_tr*.

- `FwBool fw_lang_load(const char *path)` — se suma a lo cargado · [ej. 51](../examples/51_idiomas)
- `FwBool fw_lang_load_data(FwData data)` — idem, desde un FwData · [ej. 51](../examples/51_idiomas)
- `FwBool fw_lang_set(const char *code)` — false si no esta cargado · [ej. 51](../examples/51_idiomas)
- `const char *fw_lang_current(void)` · [ej. 51](../examples/51_idiomas)
- `void fw_lang_set_fallback(const char *code)` · [ej. 51](../examples/51_idiomas)
- `int32_t fw_lang_count(void)` · [ej. 51](../examples/51_idiomas)
- `const char *fw_lang_code(int32_t index)` — "es", "en"... · [ej. 51](../examples/51_idiomas)
- `const char *fw_lang_name(int32_t index)` — su "_name", o el codigo · [ej. 51](../examples/51_idiomas)
- `const char *fw_lang_system(void)` — del sistema: "es"; "" si no se sabe · [ej. 51](../examples/51_idiomas)
- `void fw_lang_clear(void)` · [ej. 51](../examples/51_idiomas)
- `const char *fw_tr(const char *key)` · [ej. 51](../examples/51_idiomas)
- `const char *fw_tr_count(const char *key, int32_t n)` — key.zero / .one / .other, {n} · [ej. 51](../examples/51_idiomas)
- `const char *fw_tr_vars(const char *key, FwData vars)` — {x} = variable x de vars · [ej. 51](../examples/51_idiomas)
- `FwBool fw_tr_has(const char *key)` — esta en el idioma o en el de respaldo · [ej. 51](../examples/51_idiomas)
- `int32_t fw_lang_missing(void)` — claves pedidas que no estaban · [ej. 51](../examples/51_idiomas)
- `int32_t fw_utf8_length(const char *text)` · [ej. 51](../examples/51_idiomas)


---

## fw_savegame.h - Partidas guardadas en ranuras.

Cada ranura es un archivo (partida_<n>.json) con lo que el juego quiera
guardar (un FwData) mas una ficha que el motor completa solo: un nombre
para mostrar, la fecha, el tiempo jugado y la version del formato.


```c
fw_savegame_set_folder(fw_save_path("yo", "mi_juego"));
...
FwData d = fw_data_create();
fw_data_set_number(d, "nivel", 3);
fw_world_store(mundo);  fw_data_copy(d, "mundo", fw_world_data(mundo), "");
fw_savegame_write(1, d, "Cripta - nivel 3");

// el menu de cargar
for (int i = 1; i <= 3; i++)
    if (fw_savegame_exists(i)) dibujar(fw_savegame_label(i), fw_savegame_date(i), ...);

FwData d = fw_savegame_read(1);      // 0 si no hay o esta roto; se libera con fw_data_free
if (fw_savegame_version(1) < 2) ...  // migrar partidas viejas
```

Se escribe primero a un .tmp y despues se renombra: si se corta la luz a
la mitad queda la partida anterior entera. El tiempo jugado lo cuenta el
motor (tiempo real, sin pausas ni camara lenta: fw_savegame_pause) y
sigue desde donde estaba al leer una partida.

Durante una repeticion (fw_replay) las ranuras viven en memoria y empiezan
vacias: la grabacion sale igual haya o no partidas en el disco, y no las toca.

- `void fw_savegame_set_folder(const char *folder)` — "" = carpeta actual · [ej. 52](../examples/52_partidas)
- `void fw_savegame_set_version(int32_t version)` — del formato (1 si no se dice) · [ej. 52](../examples/52_partidas)
- `FwBool fw_savegame_write(int32_t slot, FwData data, const char *label)` · [ej. 52](../examples/52_partidas)
- `FwData fw_savegame_read(int32_t slot)` — copia: fw_data_free · [ej. 52](../examples/52_partidas)
- `FwBool fw_savegame_exists(int32_t slot)` · [ej. 52](../examples/52_partidas)
- `FwBool fw_savegame_delete(int32_t slot)` · [ej. 52](../examples/52_partidas)
- `int32_t fw_savegame_latest(int32_t max_slot)` — la mas nueva de 0..max; -1 = ninguna · [ej. 52](../examples/52_partidas)
- `const char *fw_savegame_label(int32_t slot)` · [ej. 52](../examples/52_partidas)
- `const char *fw_savegame_date(int32_t slot)` — "2026-12-28 21:05" · [ej. 52](../examples/52_partidas)
- `float fw_savegame_playtime(int32_t slot)` — segundos jugados · [ej. 52](../examples/52_partidas)
- `int32_t fw_savegame_version(int32_t slot)`
- `float fw_savegame_clock(void)` · [ej. 52](../examples/52_partidas)
- `void fw_savegame_set_clock(float seconds)` — partida nueva: 0 · [ej. 52](../examples/52_partidas)
- `void fw_savegame_pause(FwBool paused)` — en menus no cuenta · [ej. 52](../examples/52_partidas)
- `const char *fw_format_time(float seconds)` — "1:05:09" o "4:09" · [ej. 52](../examples/52_partidas)


---

## fw_hotreload.h - Cambiar el arte y los datos sin cerrar el juego.

Con la recarga prendida, el motor mira cada medio segundo los archivos que
cargo: si guardas un PNG desde el editor de imagenes, la textura cambia en
pantalla (el mismo FwTexture: no hay que tocar el codigo). Espera a que el
archivo deje de cambiar para no leerlo a medio escribir.


```c
fw_hotreload_enable(FW_TRUE);          // mientras se hace el juego
```

Lo que carga el juego (mapas, json, niveles) se vigila a mano:


```c
fw_watch_file("assets/nivel.json");
...
if (fw_watch_changed("assets/nivel.json"))   // true una vez por cambio
    cargar_nivel();
```

fw_hotreload_check() mira ya (sin esperar): para una tecla "recargar".

- `void fw_hotreload_enable(FwBool on)` — apagada al empezar · [ej. 53](../examples/53_recarga)
- `FwBool fw_hotreload_enabled(void)` · [ej. 53](../examples/53_recarga)
- `void fw_hotreload_set_interval(float seconds)` — cada cuanto mira (0.5) · [ej. 53](../examples/53_recarga)
- `int32_t fw_hotreload_check(void)` — mira ya; cuantos cambiaron · [ej. 53](../examples/53_recarga)
- `int32_t fw_hotreload_count(void)` — recargas desde que empezo · [ej. 53](../examples/53_recarga)
- `const char *fw_hotreload_last(void)` — el ultimo archivo que cambio · [ej. 53](../examples/53_recarga)
- `FwBool fw_watch_file(const char *path)` · [ej. 53](../examples/53_recarga)
- `FwBool fw_watch_changed(const char *path)` — true una vez por cambio · [ej. 53](../examples/53_recarga)
- `void fw_watch_forget(const char *path)` · [ej. 53](../examples/53_recarga)


---

## fw_pack.h - Todos los recursos en un solo archivo.

Para repartir el juego: en vez de una carpeta assets/ con cientos de
archivos sueltos, un datos.pak. Se arma una vez:


```c
fw_pack_build("assets", "datos.pak");    // la carpeta entera, con subcarpetas
```

y el juego lo monta al arrancar. Despues se carga todo igual que siempre,
con las mismas rutas: el motor busca primero en los paquetes y si no esta,
en el disco.


```c
fw_pack_mount("datos.pak");
fw_texture_load("assets/heroe.png");     // sale del paquete
```

Sirve para texturas, sonidos, musica, fuentes, mapas, json, textos y
scripts. Si se montan varios, el ultimo gana (un parche: "parche.pak" con
solo lo que cambio). Las partidas guardadas siguen yendo al disco.

Prioridad: con fw_pack_mount_priority gana el de prioridad mas alta (si
empatan, el ultimo montado); fw_pack_mount es prioridad 0. Una carpeta
tambien se puede montar: sus archivos tapan a los del juego con la misma
ruta ("mods/rojo/assets/heroe.png" tapa "assets/heroe.png"). Es lo que
usa fw_mods.h.

- `FwBool fw_pack_mount(const char *pack_path)` · [ej. 54](../examples/54_paquete)
- `void fw_pack_unmount(const char *pack_path)` · [ej. 54](../examples/54_paquete)
- `void fw_pack_unmount_all(void)` · [ej. 54](../examples/54_paquete)
- `int32_t fw_pack_count(void)` — paquetes montados · [ej. 54](../examples/54_paquete)
- `int32_t fw_pack_files(void)` — archivos en todos · [ej. 54](../examples/54_paquete)
- `FwBool fw_pack_has(const char *path)` — esta en algun paquete · [ej. 54](../examples/54_paquete)
- `FwBool fw_pack_mount_priority(const char *pack_path, int32_t priority)`
- `FwBool fw_pack_mount_folder(const char *folder, int32_t priority)`
- `const char *fw_pack_source(const char *path)` · [ej. 68](../examples/68_mods)
- `int32_t fw_pack_list(const char *prefix)` · [ej. 68](../examples/68_mods)
- `const char *fw_pack_list_name(int32_t index)` · [ej. 68](../examples/68_mods)
- `int32_t fw_pack_build(const char *folder, const char *pack_path)` · [ej. 54](../examples/54_paquete)
- `int32_t fw_pack_build_mod(const char *folder, const char *pack_path)`


---

## fw_cutscene.h - Escenas de cine escritas en texto.

Una cinematica es una lista de pasos, uno por linea. Cada paso espera a
que termine el anterior; con & adelante arranca junto con el anterior (y
el siguiente espera a que terminen los dos).


```c
bars on 0.5                    # franjas negras de cine
camera 400 120 1.5 2           # la camara va a (400, 120) con zoom 1.5 en 2 s
text "El rey despierta..."     # subtitulo (dura segun lo largo)
& shake 4 1.2                  # a la vez: tiembla
event rugido                   # el juego lo recibe con fw_cutscene_event
wait_signal puerta             # espera a fw_cutscene_signal(c, "puerta")
text "@historia.p0" 4          # con @: un texto traducido (fw_tr)
flash 255 255 255 180 0.3
fade_out 1                     # a negro (fade_out 1 80 0 0: a rojo oscuro)
wait 0.5
fade_in 1
bars off 0.5
```

Pasos: camera X Y [ZOOM] [SEGUNDOS]   wait SEGUNDOS   text "..." [SEGUNDOS]

```c
     shake FUERZA SEGUNDOS   flash R G B A SEGUNDOS   fade_out/fade_in SEGUNDOS [R G B]
     bars on|off [SEGUNDOS]   event NOMBRE [lo que sea]   wait_signal NOMBRE
     wait_input (Espacio, Enter o click)
```

El motor la avanza solo (en tiempo real: sigue aunque el juego este en
pausa con fw_set_time_scale(0)). El juego, cada frame:


```c
if (!fw_cutscene_camera(intro))         // mientras la escena maneja la camara
    fw_camera_follow(heroe_x, heroe_y, 6);
...dibujar el mundo...
fw_camera_reset();
fw_cutscene_draw(intro);                 // franjas, subtitulo y fundido
const char *e;
while (*(e = fw_cutscene_event(intro))) ...   // "rugido"
```

fw_cutscene_skip la termina ya: los eventos que faltaban igual llegan
(el juego queda como si se hubiera visto entera) y la camara queda donde
terminaba.

- `FwCutscene fw_cutscene_create(const char *script)` — 0 si esta mal (fw_last_error: la linea)
- `FwCutscene fw_cutscene_load(const char *path)` · [ej. 55](../examples/55_cinematica)
- `void fw_cutscene_free(FwCutscene cutscene)` · [ej. 55](../examples/55_cinematica)
- `void fw_cutscene_play(FwCutscene cutscene)` — desde el principio · [ej. 55](../examples/55_cinematica)
- `void fw_cutscene_stop(FwCutscene cutscene)` — se corta (sin eventos) · [ej. 55](../examples/55_cinematica)
- `void fw_cutscene_skip(FwCutscene cutscene)` — al final (con eventos) · [ej. 55](../examples/55_cinematica)
- `FwBool fw_cutscene_playing(FwCutscene cutscene)` · [ej. 55](../examples/55_cinematica)
- `FwBool fw_cutscene_finished(FwCutscene cutscene)` — termino (o se salteo)
- `int32_t fw_cutscene_step(FwCutscene cutscene)` — paso actual, desde 0 · [ej. 55](../examples/55_cinematica)
- `int32_t fw_cutscene_step_count(FwCutscene cutscene)` · [ej. 55](../examples/55_cinematica)
- `float fw_cutscene_time(FwCutscene cutscene)` — segundos desde play · [ej. 55](../examples/55_cinematica)
- `void fw_cutscene_signal(FwCutscene cutscene, const char *name)` · [ej. 55](../examples/55_cinematica)
- `const char *fw_cutscene_event(FwCutscene cutscene)` — el proximo; "" si no hay · [ej. 55](../examples/55_cinematica)
- `FwBool fw_cutscene_camera(FwCutscene cutscene)` — true: puso la camara · [ej. 55](../examples/55_cinematica)
- `void fw_cutscene_set_font(FwCutscene cutscene, FwFont font)` · [ej. 55](../examples/55_cinematica)
- `void fw_cutscene_draw(FwCutscene cutscene)` — en coordenadas de pantalla · [ej. 55](../examples/55_cinematica)
- `const char *fw_cutscene_text(FwCutscene cutscene)` — el subtitulo de ahora ("")


---

## fw_view.h - Varias camaras: pantalla dividida, retrovisor, vista del mapa.

Una vista es un rectangulo de la pantalla con su propia camara. Entre
fw_view_begin y fw_view_end todo lo que se dibuja con camara cae adentro
de ese rectangulo (recortado), y fw_camera_follow / set / zoom / bounds
mueven la camara de esa vista, no la de las otras.


```c
fw_view_split(2, FW_FALSE);              // dos mitades, una al lado de la otra
...cada frame...
for (int i = 0; i < 2; i++) {
    fw_view_begin(i);
    fw_camera_follow(jugador_x[i], jugador_y[i], 6);
    dibujar_mundo();
    fw_view_end();
}
dibujar_hud();                           // pantalla entera, como siempre
```

Una vista nueva arranca con la camara principal (posicion, zoom y
limites) y sigue sola desde ahi. fw_view_at dice que vista hay debajo de
un punto de la pantalla (para el mouse); adentro de una vista,
fw_screen_to_world_x/y ya usan su camara.
El temblor (fw_camera_shake) vale para todas. Los efectos de pantalla
entera (luces, clima, post) se dibujan una vez, afuera de las vistas.

- `FW_MAX_VIEWS = 4`
- `void fw_view_set(int32_t view, float x, float y, float w, float h)` · [ej. 56](../examples/56_pantalla_dividida)
- `void fw_view_split(int32_t count, FwBool stacked)` — 1..4; stacked: 2 una arriba de otra · [ej. 56](../examples/56_pantalla_dividida)
- `void fw_view_clear(void)` — sin vistas
- `int32_t fw_view_count(void)` · [ej. 56](../examples/56_pantalla_dividida)
- `void fw_view_begin(int32_t view)` · [ej. 56](../examples/56_pantalla_dividida)
- `void fw_view_end(void)` · [ej. 56](../examples/56_pantalla_dividida)
- `int32_t fw_view_current(void)` — -1: ninguna
- `int32_t fw_view_at(float screen_x, float screen_y)` — -1: ninguna · [ej. 56](../examples/56_pantalla_dividida)
- `float fw_view_x(int32_t view)` · [ej. 56](../examples/56_pantalla_dividida)
- `float fw_view_y(int32_t view)` · [ej. 56](../examples/56_pantalla_dividida)
- `float fw_view_width(int32_t view)` · [ej. 56](../examples/56_pantalla_dividida)
- `float fw_view_height(int32_t view)` · [ej. 56](../examples/56_pantalla_dividida)


---

## fw_shader.h - Shaders de pixeles propios (con la GPU de SDL).

Un shader cambia el color de cada pixel que se dibuja: agua que ondula,
un golpe que pone blanco al enemigo, la pantalla entera en blanco y negro
o como un televisor viejo. Hay que pedirlo al arrancar:


```c
fw_init("Juego", 640, 360, FW_INIT_SHADERS);
FwShader ondas = fw_shader_load("assets/ondas");   // ondas.dxil / .spv / .msl
fw_shader_set(ondas, 0, 0.5f);                     // parametro p[0].x

fw_shader_begin(ondas);            // solo lo que se dibuje entre medio
fw_draw_texture(agua, x, y, FW_WHITE);
fw_shader_end();

fw_shader_screen_begin();          // toda la escena de aca...
...dibujar el mundo...
fw_shader_screen_end(viejo);       // ...pasa por el shader al terminar
```

El shader se escribe en HLSL y se compila antes (tools/shaders.py lo hace
con dxc). Tiene siempre esta forma:


```c
cbuffer Parametros : register(b0, space3) { float4 p[4]; };
Texture2D u_texture : register(t0, space2);
SamplerState u_sampler : register(s0, space2);
struct PSInput { float4 v_color : TEXCOORD0; float2 v_uv : TEXCOORD1; };
float4 main(PSInput input) : SV_Target { ... }
```

p[0], p[1] y p[2] son los 12 parametros del juego (fw_shader_set 0..11);
p[3] lo llena el motor: x = segundos (fw_time), y = ancho, z = alto de lo
que se dibuja, w = 1 si es la pantalla entera (screen_end) y 0 si no.

Sin FW_INIT_SHADERS, sin GPU o sin el archivo para esa GPU, fw_shader_load
devuelve FW_NONE y lo demas no hace nada: el juego se ve sin el efecto.

- `FW_SHADER_FORMAT_SPIRV = 0x1` — .spv  (Vulkan)
- `FW_SHADER_FORMAT_DXIL = 0x2` — .dxil (Direct3D 12)
- `FW_SHADER_FORMAT_MSL = 0x4` — .msl  (Metal)
- `FW_SHADER_PARAMS = 12`
- `FwBool fw_shader_supported(void)` · [ej. 57](../examples/57_shaders)
- `int32_t fw_shader_formats(void)` — FW_SHADER_FORMAT_*
- `FwShader fw_shader_load(const char *path)` — sin extension: la que sirva · [ej. 57](../examples/57_shaders)
- `void fw_shader_free(FwShader shader)`
- `void fw_shader_set(FwShader shader, int32_t index, float value)` — 0..11 · [ej. 57](../examples/57_shaders)
- `float fw_shader_get(FwShader shader, int32_t index)`
- `void fw_shader_begin(FwShader shader)` · [ej. 57](../examples/57_shaders)
- `void fw_shader_end(void)` · [ej. 57](../examples/57_shaders)
- `FwShader fw_shader_current(void)`
- `void fw_shader_screen_begin(void)` · [ej. 57](../examples/57_shaders)
- `void fw_shader_screen_end(FwShader shader)` · [ej. 57](../examples/57_shaders)


---

## fw_loader.h - Pantalla de carga: los recursos se cargan de a poco.

En vez de cargar todo de golpe (y que la ventana se congele), el juego
anota lo que necesita y el motor lo va cargando en cada frame, sin pasar
de unos milisegundos. Mientras tanto el juego dibuja su pantalla de carga.


```c
fw_loader_add(FW_LOAD_TEXTURE, "assets/heroe.png");
fw_loader_add(FW_LOAD_SOUND, "assets/espada.wav");
fw_loader_add_font("assets/letra.ttf", 16);
fw_loader_add_step("generar mazmorra");        // trabajo propio del juego
fw_loader_start();
while (fw_frame()) {
    if (fw_loader_loading()) {
        if (fw_loader_step_pending("generar mazmorra")) {
            generar_mazmorra();
            fw_loader_step_done();
        }
        fw_loader_draw(FW_NONE, "Cargando...");   // o una propia
        continue;
    }
    heroe = fw_loader_texture("assets/heroe.png");   // ya cargada
    ...
}
```

Lo cargado es del juego (se libera con fw_texture_free, etc.). Mientras
se graba o repite una partida (fw_replay.h) carga un recurso por frame,
asi la pantalla dura siempre lo mismo y la repeticion no cambia.
fw_loader_set_min_time evita que la pantalla aparezca y desaparezca.

- `FW_LOAD_TEXTURE = 0`
- `FW_LOAD_SOUND = 1`
- `FW_LOAD_MUSIC = 2`
- `FW_LOAD_DATA = 3`
- `FW_LOAD_LANG = 4` — textos (fw_lang_load)
- `FW_LOAD_FONT = 5` — con fw_loader_add_font
- `FW_LOAD_STEP = 6` — con fw_loader_add_step
- `void fw_loader_add(int32_t kind, const char *path)` · [ej. 58](../examples/58_pantalla_de_carga)
- `void fw_loader_add_font(const char *path, float size_px)` · [ej. 58](../examples/58_pantalla_de_carga)
- `void fw_loader_add_step(const char *name)` · [ej. 58](../examples/58_pantalla_de_carga)
- `void fw_loader_start(void)` · [ej. 58](../examples/58_pantalla_de_carga)
- `void fw_loader_clear(void)` — olvida la lista (no libera) · [ej. 58](../examples/58_pantalla_de_carga)
- `void fw_loader_set_budget(float ms)` — por frame (12); 0 = uno por frame · [ej. 58](../examples/58_pantalla_de_carga)
- `void fw_loader_set_min_time(float seconds)` — la pantalla dura al menos esto · [ej. 58](../examples/58_pantalla_de_carga)
- `FwBool fw_loader_loading(void)` — empezo y no termino · [ej. 58](../examples/58_pantalla_de_carga)
- `FwBool fw_loader_done(void)`
- `float fw_loader_progress(void)` — 0..1
- `int32_t fw_loader_count(void)`
- `int32_t fw_loader_loaded(void)` · [ej. 58](../examples/58_pantalla_de_carga)
- `const char *fw_loader_current(void)` — lo que se carga ahora ("" si nada)
- `int32_t fw_loader_failed(void)` · [ej. 58](../examples/58_pantalla_de_carga)
- `const char *fw_loader_failed_path(int32_t index)` · [ej. 58](../examples/58_pantalla_de_carga)
- `FwBool fw_loader_step_pending(const char *name)` · [ej. 58](../examples/58_pantalla_de_carga)
- `void fw_loader_step_done(void)` · [ej. 58](../examples/58_pantalla_de_carga)
- `FwTexture fw_loader_texture(const char *path)` · [ej. 58](../examples/58_pantalla_de_carga)
- `FwSound fw_loader_sound(const char *path)` · [ej. 58](../examples/58_pantalla_de_carga)
- `FwMusic fw_loader_music(const char *path)` · [ej. 58](../examples/58_pantalla_de_carga)
- `FwData fw_loader_data(const char *path)`
- `FwFont fw_loader_font(const char *path, float size_px)` · [ej. 58](../examples/58_pantalla_de_carga)
- `void fw_loader_draw(FwFont font, const char *title)` · [ej. 58](../examples/58_pantalla_de_carga)


---

## fw_options.h - Opciones del juego: sonido, pantalla, idioma y controles.

Lo que todo juego necesita, ya armado: los valores se guardan en
"opciones.json" (en la carpeta de fw_savegame_set_folder) y se aplican
solos al cargarlos o cambiarlos. Hay un menu listo hecho con fw_ui.


```c
fw_savegame_set_folder(carpeta);
fw_options_add_action("saltar", "Saltar");     // aparece en Controles
fw_options_add_action("atacar", "Atacar");
fw_options_load();                             // aplica lo guardado
...
if (en_opciones && fw_options_menu("Opciones"))  // true al cerrar
    en_opciones = false;                         // (ya se guardo)
```

Valores de siempre (0..1): "volumen", "musica", "efectos", "voces",
"pantalla_completa" (0 o 1). Con resolucion logica (fw_set_logical_size): "ventana"
(la ventana mide k veces la logica; 0 = como arranco) y, con FW_SCALE_PIXEL,
"resolucion" (k pixeles de verdad por pixel logico, ver fw_set_pixel_detail; 0 = la
del juego). Texto: "idioma". El juego puede guardar los
suyos con fw_options_set / fw_options_set_text (no salen en el menu).
Los textos del menu salen de fw_lang si existen las claves
"opciones.sonido", "opciones.volver", etc.; si no, en castellano.
Mientras se repite una partida grabada no se lee ni se escribe el archivo.

- `FwBool fw_options_load(void)` — false si no habia archivo · [ej. 59](../examples/59_opciones)
- `FwBool fw_options_save(void)`
- `void fw_options_apply(void)`
- `void fw_options_reset(void)` — todo como al principio
- `void fw_options_set(const char *name, float value)`
- `float fw_options_get(const char *name)` · [ej. 59](../examples/59_opciones)
- `void fw_options_set_text(const char *name, const char *value)`
- `const char *fw_options_get_text(const char *name)`
- `void fw_options_add_action(const char *action, const char *label)` · [ej. 59](../examples/59_opciones)
- `FwBool fw_options_menu(const char *title)` — dibuja; true el frame que se cierra · [ej. 59](../examples/59_opciones)
- `void fw_options_menu_reset(void)` — vuelve a la primera pestana · [ej. 59](../examples/59_opciones)


---

## fw_achievement.h - Logros y contadores del jugador.

Los contadores juntan lo que pasa en todas las partidas ("enemigos
muertos", "metros caminados", "mejor tiempo"); los logros se ganan a mano
o solos cuando un contador llega a la meta. Todo se guarda en logros.json
(carpeta de fw_savegame_set_folder), aparte de las partidas.


```c
fw_achievement_add("primera_sangre", "Primera sangre", "Mata a un enemigo", 1, FW_FALSE);
fw_achievement_add("carnicero", "@logros.carnicero", "@logros.carnicero_d", 100, FW_FALSE);
fw_achievement_bind_counter("carnicero", "muertes");   // se gana con 100 muertes
fw_achievement_load();
...
fw_counter_add("muertes", 1);
fw_achievement_unlock("primera_sangre");
...
fw_achievement_draw_toasts(letra);     // el aviso en la esquina, cada frame
```

Un nombre o descripcion con "@" adelante sale de fw_lang (fw_tr). Los
ocultos se ven como "???" hasta ganarlos. fw_achievement_menu muestra la
lista con fw_ui. Se guarda solo al ganar un logro y al llamar a
fw_achievement_save. En una repeticion no se lee ni escribe el archivo.
Una plataforma (Steam, consolas) puede enterarse a traves del backend.

- `void fw_counter_add(const char *name, double amount)` · [ej. 60](../examples/60_logros)
- `void fw_counter_set(const char *name, double value)`
- `void fw_counter_max(const char *name, double value)` — guarda si es mayor (record) · [ej. 60](../examples/60_logros)
- `void fw_counter_min(const char *name, double value)` — guarda si es menor (mejor tiempo) · [ej. 60](../examples/60_logros)
- `double fw_counter_get(const char *name)` · [ej. 60](../examples/60_logros)
- `FwBool fw_counter_has(const char *name)` · [ej. 60](../examples/60_logros)
- `void fw_achievement_add(const char *id, const char *name, const char *description, double goal, FwBool hidden)` · [ej. 60](../examples/60_logros)
- `void fw_achievement_bind_counter(const char *id, const char *counter)` · [ej. 60](../examples/60_logros)
- `FwBool fw_achievement_unlock(const char *id)` — true si recien se gano · [ej. 60](../examples/60_logros)
- `FwBool fw_achievement_unlocked(const char *id)`
- `float fw_achievement_progress(const char *id)` — 0..1
- `int32_t fw_achievement_count(void)` · [ej. 60](../examples/60_logros)
- `int32_t fw_achievement_unlocked_count(void)` · [ej. 60](../examples/60_logros)
- `const char *fw_achievement_id(int32_t index)`
- `const char *fw_achievement_name(const char *id)` — "???" si es oculto y no se gano
- `const char *fw_achievement_description(const char *id)`
- `const char *fw_achievement_just_unlocked(void)` — uno por llamada; "" si no hay · [ej. 60](../examples/60_logros)
- `void fw_achievement_reset(void)` — borra logros y contadores · [ej. 60](../examples/60_logros)
- `FwBool fw_achievement_load(void)` · [ej. 60](../examples/60_logros)
- `FwBool fw_achievement_save(void)`
- `void fw_achievement_draw_toasts(FwFont font)` — avisos de "logro ganado" · [ej. 60](../examples/60_logros)
- `FwBool fw_achievement_menu(const char *title)` — lista; true al cerrar · [ej. 60](../examples/60_logros)


---

## fw_atlas.h - Atlas de texturas: muchas imagenes chicas en una grande.

Dibujar desde la misma textura es mucho mas barato que saltar entre
cientos de imagenes sueltas: la placa de video recibe los dibujos en
tandas. Con el atlas el juego sigue usando sus handles de siempre; solo
que ahora cada uno es un pedazo de una textura grande (una "pagina").


```c
fw_atlas_begin(1024);                    // paginas de 1024x1024
FwTexture heroe = fw_atlas_add("assets/heroe.png");
FwTexture slime = fw_atlas_add("assets/slime.png");
fw_atlas_add_texture(arbol);              // una que ya estaba cargada
fw_atlas_end();                           // acomoda todo; los handles siguen
...
fw_draw_texture(heroe, x, y);             // igual que antes
```

Los handles se pueden usar recien despues de fw_atlas_end. Una imagen mas
grande que la pagina queda suelta. Un pedazo no sirve de destino
(fw_target_set), no se recarga sola al cambiar el archivo, y su filtro
(fw_texture_set_filter) es el de toda la pagina. Liberar una pagina deja
sin imagen a sus pedazos.

- `void fw_atlas_begin(int32_t page_size)` — 0 = 1024 · [ej. 61](../examples/61_atlas)
- `FwTexture fw_atlas_add(const char *path)` · [ej. 61](../examples/61_atlas)
- `FwTexture fw_atlas_add_texture(FwTexture tex)` — devuelve el mismo handle
- `int32_t fw_atlas_end(void)` — paginas nuevas · [ej. 61](../examples/61_atlas)
- `int32_t fw_atlas_page_count(void)` · [ej. 61](../examples/61_atlas)
- `FwTexture fw_atlas_page(int32_t index)`
- `FwTexture fw_texture_page(FwTexture tex)` — su pagina (o ella misma) · [ej. 61](../examples/61_atlas)


---

## fw_chunks.h - Mundos por pedazos: mapas sin fin o enormes, de a partes.

El mundo se corta en pedazos cuadrados (por ejemplo 32x32 casillas). Solo
estan en memoria los que rodean al jugador: al moverse se cargan los que
aparecen adelante (de a pocos por cuadro, primero los mas cercanos) y se
sueltan los que quedaron lejos. Cada pedazo es un FwGrid comun, ya puesto
en su lugar del mundo: sirve todo fw_grid (colores, caminos, vista).


```c
FwChunks mundo = fw_chunks_create(32, 16, 16, '.');   // 32x32, casillas de 16 px
fw_grid_set_color(fw_chunks_template(mundo), "~", fw_rgb(40, 80, 200));
fw_chunks_set_radius(mundo, 2, 3);                    // carga a 2, suelta a mas de 3
while (fw_frame()) {
    fw_chunks_update(mundo, jugador_x, jugador_y);
    int ev;
    while ((ev = fw_chunks_poll(mundo)) != FW_CHUNK_NONE) {
        FwGrid g = fw_chunks_event_grid(mundo);
        if (ev == FW_CHUNK_GENERATE) fw_grid_noise(g, semilla, 0.05f, "~~..TT^");
        if (ev == FW_CHUNK_UNLOADED) ... sacar los enemigos de ese pedazo
    }
    fw_chunks_draw(mundo);                             // o fw_chunks_draw_tiles
}
```

De donde sale un pedazo, en orden: lo que se cambio y se guardo
(fw_chunks_data), un archivo (fw_chunks_set_files, "mundo/%d_%d.txt"), o
el juego lo genera al recibir FW_CHUNK_GENERATE. Los generados que no se
tocan no se guardan: se vuelven a generar igual con la misma semilla.
Al cambiar casillas (fw_chunks_set o fw_grid_set sobre el pedazo) se
guarda al soltarlo. Para una partida: fw_chunks_store y guardar
fw_chunks_data; al cargar, fw_data_copy en ese FwData y fw_chunks_clear.

Coordenadas: col/row son casillas del mundo (pueden ser negativas);
cx/cy son pedazos (casilla / tamano, hacia abajo). Solo grillas cuadradas.

- `FW_CHUNK_NONE = 0`
- `FW_CHUNK_GENERATE = 1` — pedazo nuevo, vacio: el juego lo llena
- `FW_CHUNK_LOADED = 2` — pedazo listo (generado o leido)
- `FW_CHUNK_UNLOADED = 3` — se suelta: su grilla vale hasta el proximo poll
- `FwChunks fw_chunks_create(int32_t chunk_size, float cell_w, float cell_h, int32_t fill)` · [ej. 62](../examples/62_mundo_sin_fin)
- `void fw_chunks_free(FwChunks chunks)`
- `FwGrid fw_chunks_template(FwChunks chunks)` — colores y costos para todos
- `void fw_chunks_set_radius(FwChunks chunks, int32_t load, int32_t keep)` · [ej. 62](../examples/62_mundo_sin_fin)
- `void fw_chunks_set_budget(FwChunks chunks, int32_t per_update)` — 0 = todos · [ej. 62](../examples/62_mundo_sin_fin)
- `void fw_chunks_set_files(FwChunks chunks, const char *pattern)` — "" = sin archivos
- `FwData fw_chunks_data(FwChunks chunks)` — pedazos cambiados (para guardar) · [ej. 62](../examples/62_mundo_sin_fin)
- `void fw_chunks_update(FwChunks chunks, float world_x, float world_y)` · [ej. 62](../examples/62_mundo_sin_fin)
- `int32_t fw_chunks_poll(FwChunks chunks)` · [ej. 62](../examples/62_mundo_sin_fin)
- `int32_t fw_chunks_event_x(FwChunks chunks)`
- `int32_t fw_chunks_event_y(FwChunks chunks)`
- `FwGrid fw_chunks_event_grid(FwChunks chunks)` · [ej. 62](../examples/62_mundo_sin_fin)
- `int32_t fw_chunks_get(FwChunks chunks, int32_t col, int32_t row)` · [ej. 62](../examples/62_mundo_sin_fin)
- `void fw_chunks_set(FwChunks chunks, int32_t col, int32_t row, int32_t value)` · [ej. 62](../examples/62_mundo_sin_fin)
- `int32_t fw_chunks_get_at(FwChunks chunks, float world_x, float world_y)` · [ej. 62](../examples/62_mundo_sin_fin)
- `int32_t fw_chunks_col_at(FwChunks chunks, float world_x)` · [ej. 62](../examples/62_mundo_sin_fin)
- `int32_t fw_chunks_row_at(FwChunks chunks, float world_y)` · [ej. 62](../examples/62_mundo_sin_fin)
- `FwGrid fw_chunks_grid(FwChunks chunks, int32_t cx, int32_t cy)` — 0 si no esta · [ej. 62](../examples/62_mundo_sin_fin)
- `int32_t fw_chunks_count(FwChunks chunks)` — cargados · [ej. 62](../examples/62_mundo_sin_fin)
- `int32_t fw_chunks_pending(FwChunks chunks)` — esperando para cargarse · [ej. 62](../examples/62_mundo_sin_fin)
- `void fw_chunks_store(FwChunks chunks)`
- `void fw_chunks_clear(FwChunks chunks)`
- `void fw_chunks_draw(FwChunks chunks)`
- `void fw_chunks_draw_tiles(FwChunks chunks, FwTileset tileset)` · [ej. 62](../examples/62_mundo_sin_fin)


---

## fw_lockstep.h - Lockstep: la misma partida en todas las maquinas (estrategia).

En un juego de estrategia con cientos de unidades no se manda el estado
por la red: cada maquina simula la partida entera y solo viajan las
ordenes de los jugadores ("mover 3 a 120,40"). La simulacion avanza en
pasos fijos (ticks); las ordenes de un paso se ejecutan unos pasos
despues (delay), cuando ya llegaron las de todos. Si falta alguien, se
espera. Con la misma semilla y las mismas ordenes en el mismo orden,
todas las maquinas llegan al mismo estado.


```c
// servidor, con los clientes ya conectados (fw_net_host):
fw_lockstep_start(20, 3, semilla);       // 20 pasos por segundo, 3 de demora
// cliente: nada; arranca solo cuando llega el aviso del servidor
// sin red: fw_lockstep_start arranca una partida de un jugador

while (fw_frame()) {
    if (click) fw_lockstep_send("mover 120 40");      // nunca cambiar el estado aca
    while (fw_lockstep_next_tick()) {                 // 0, 1 o varios por cuadro
        for (int i = 0; i < fw_lockstep_command_count(); i++)
            ejecutar(fw_lockstep_command_player(i), fw_lockstep_command_text(i));
        simular(fw_lockstep_tick_seconds());
        fw_lockstep_checksum(resumen_del_estado());   // para detectar diferencias
    }
    dibujar(fw_lockstep_alpha());                     // entre el paso anterior y el actual
}
```

Para que todos lleguen a lo mismo la simulacion tiene que ser exacta:
numeros enteros (o siempre las mismas cuentas en el mismo orden), el
azar con fw_random_seed(fw_lockstep_seed()) y solo dentro de los pasos.
Ojo con f(fw_random_int(..), fw_random_int(..)): C y Pascal evaluan los
argumentos en otro orden que Python; sacar cada numero en su linea.
Si los resumenes no coinciden, fw_lockstep_desync_tick dice desde cuando.
Las ordenes son texto de una linea. Los mensajes del lockstep viajan por
fw_net pero el juego no los ve en fw_net_poll.

- `FW_LOCKSTEP_MAX_PLAYERS = 16`
- `FwBool fw_lockstep_start(int32_t tick_rate, int32_t delay, uint32_t seed)` · [ej. 63](../examples/63_lockstep)
- `void fw_lockstep_stop(void)`
- `FwBool fw_lockstep_running(void)` · [ej. 63](../examples/63_lockstep)
- `int32_t fw_lockstep_players(void)` · [ej. 63](../examples/63_lockstep)
- `int32_t fw_lockstep_me(void)` — mi numero de jugador (servidor = 0) · [ej. 63](../examples/63_lockstep)
- `uint32_t fw_lockstep_seed(void)` · [ej. 63](../examples/63_lockstep)
- `FwBool fw_lockstep_player_left(int32_t player)` · [ej. 63](../examples/63_lockstep)
- `void fw_lockstep_send(const char *command)` · [ej. 63](../examples/63_lockstep)
- `FwBool fw_lockstep_next_tick(void)` · [ej. 63](../examples/63_lockstep)
- `int32_t fw_lockstep_tick(void)` — el paso que se esta simulando · [ej. 63](../examples/63_lockstep)
- `float fw_lockstep_tick_seconds(void)`
- `int32_t fw_lockstep_command_count(void)` · [ej. 63](../examples/63_lockstep)
- `int32_t fw_lockstep_command_player(int32_t index)` · [ej. 63](../examples/63_lockstep)
- `const char *fw_lockstep_command_text(int32_t index)` · [ej. 63](../examples/63_lockstep)
- `void fw_lockstep_checksum(uint32_t value)` · [ej. 63](../examples/63_lockstep)
- `uint32_t fw_lockstep_mix(uint32_t hash, int32_t value)` — armar el resumen · [ej. 63](../examples/63_lockstep)
- `int32_t fw_lockstep_desync_tick(void)` — -1 si van iguales · [ej. 63](../examples/63_lockstep)
- `FwBool fw_lockstep_waiting(void)` — toca un paso y falta alguien · [ej. 63](../examples/63_lockstep)
- `int32_t fw_lockstep_waiting_for(void)` — a quien (-1 nadie) · [ej. 63](../examples/63_lockstep)
- `float fw_lockstep_alpha(void)` — 0..1 hacia el proximo paso · [ej. 63](../examples/63_lockstep)


---

## fw_editor.h - Editor de niveles dentro del juego.

Abre un FwGrid para pintarlo con el mouse mientras el juego corre: el
juego sigue dibujando su mapa como siempre y el editor pone encima la
paleta, la grilla y el cursor. Guarda en el mismo texto que lee
fw_grid_load, asi el nivel editado es el archivo del juego.


```c
fw_editor_add_brush('.', "pasto");          // la paleta: valor y nombre
fw_editor_add_brush('~', "agua");
fw_editor_set_tilesets(suelo, objetos);       // para ver las muestras (0 = colores)
...
if (fw_was_key_pressed(FW_KEY_F2)) {
    if (fw_editor_active()) fw_editor_close();
    else fw_editor_open(mapa, "assets/nivel1.txt");
}
if (fw_editor_active()) fw_editor_update();   // el editor maneja mouse, teclas y camara
else jugar();
dibujar_mapa();
fw_editor_draw();                             // arriba de todo (si esta abierto)
```

Herramientas: B lapiz, R rectangulo, F balde (relleno). Click izquierdo
pinta; click derecho toma el valor de la casilla (gotero). 1..9 elige el
pincel. Ctrl+Z deshacer, Ctrl+Y rehacer, Ctrl+S guardar, G ver la
grilla. WASD o el boton del medio mueven la camara; la rueda acerca.
Mientras esta abierto el editor es duenio de la camara.

- `FW_EDITOR_PENCIL = 0`
- `FW_EDITOR_RECT = 1`
- `FW_EDITOR_FILL = 2`
- `FwBool fw_editor_open(FwGrid grid, const char *path)` — path "" = no se guarda · [ej. 64](../examples/64_editor)
- `void fw_editor_close(void)` · [ej. 64](../examples/64_editor)
- `FwBool fw_editor_active(void)` · [ej. 64](../examples/64_editor)
- `void fw_editor_add_brush(int32_t value, const char *name)` · [ej. 64](../examples/64_editor)
- `void fw_editor_clear_brushes(void)`
- `void fw_editor_set_tilesets(FwTileset ground, FwTileset objects)` · [ej. 64](../examples/64_editor)
- `void fw_editor_update(void)` · [ej. 64](../examples/64_editor)
- `void fw_editor_draw(void)` · [ej. 64](../examples/64_editor)
- `void fw_editor_set_tool(int32_t tool)`
- `int32_t fw_editor_tool(void)`
- `void fw_editor_set_brush(int32_t index)`
- `int32_t fw_editor_brush(void)`
- `FwBool fw_editor_undo(void)`
- `FwBool fw_editor_redo(void)`
- `int32_t fw_editor_undo_count(void)`
- `FwBool fw_editor_save(void)`
- `FwBool fw_editor_changed(void)` — cambios sin guardar
- `int32_t fw_editor_hover_col(void)` — casilla bajo el mouse (-1 afuera)
- `int32_t fw_editor_hover_row(void)`


---

## fw_skeleton.h - Animacion por huesos (esqueletos 2D).

Un personaje armado con piezas (imagenes) pegadas a huesos. Cada hueso
cuelga de otro: mover el brazo mueve la mano y la espada. Las
animaciones guardan, en el tiempo, cuanto se corre, gira o estira cada
hueso respecto de su pose de reposo; el motor interpola entre llaves,
mezcla una animacion con la siguiente y dibuja las piezas en orden.

Se arma de dos formas:

```c
- fw_skeleton_load_dragonbones: lo exportado por DragonBones (formato
  JSON 5.x: archivo _ske.json + atlas _tex.json y su png).
- en codigo: add_bone, add_part, key_* (tiempos en segundos).

FwSkeleton s = fw_skeleton_load_dragonbones("caballero_ske.json", "");
fw_skeleton_play(s, "caminar", FW_TRUE);
... cada cuadro:
fw_skeleton_update(s, fw_delta());
fw_skeleton_draw(s, x, y, 1, mirando_izquierda);
if (strcmp(fw_skeleton_poll_event(s), "golpe") == 0) ...
```

Angulos en grados, en el sentido del reloj (y crece hacia abajo).

- `FwSkeleton fw_skeleton_create(void)` · [ej. 66](../examples/66_huesos)
- `FwSkeleton fw_skeleton_load_dragonbones(const char *ske_path, const char *atlas_path)` · [ej. 66](../examples/66_huesos)
- `void fw_skeleton_free(FwSkeleton skeleton)`
- `int32_t fw_skeleton_add_bone(FwSkeleton skeleton, const char *name, const char *parent, float x, float y, float rotation, float length)` · [ej. 66](../examples/66_huesos)
- `int32_t fw_skeleton_add_part(FwSkeleton skeleton, const char *name, const char *bone, FwTexture texture, float src_x, float src_y, float src_w, float src_h, float x, float y, float rotation)` · [ej. 66](../examples/66_huesos)
- `int32_t fw_skeleton_add_display(FwSkeleton skeleton, const char *part, FwTexture texture, float src_x, float src_y, float src_w, float src_h, float x, float y, float rotation)`
- `void fw_skeleton_key_move(FwSkeleton skeleton, const char *animation, const char *bone, float time, float x, float y)`
- `void fw_skeleton_key_turn(FwSkeleton skeleton, const char *animation, const char *bone, float time, float degrees)` · [ej. 66](../examples/66_huesos)
- `void fw_skeleton_key_scale(FwSkeleton skeleton, const char *animation, const char *bone, float time, float scale_x, float scale_y)` · [ej. 66](../examples/66_huesos)
- `void fw_skeleton_key_display(FwSkeleton skeleton, const char *animation, const char *part, float time, int32_t display)`
- `void fw_skeleton_add_event(FwSkeleton skeleton, const char *animation, float time, const char *name)`
- `void fw_skeleton_set_length(FwSkeleton skeleton, const char *animation, float seconds)`
- `void fw_skeleton_play(FwSkeleton skeleton, const char *animation, FwBool loop)` · [ej. 66](../examples/66_huesos)
- `void fw_skeleton_set_mix(FwSkeleton skeleton, float seconds)` — 0.15
- `void fw_skeleton_set_speed(FwSkeleton skeleton, float speed)` — 1
- `void fw_skeleton_update(FwSkeleton skeleton, float dt)` · [ej. 66](../examples/66_huesos)
- `const char *fw_skeleton_animation(FwSkeleton skeleton)` — la actual · [ej. 66](../examples/66_huesos)
- `float fw_skeleton_time(FwSkeleton skeleton)`
- `FwBool fw_skeleton_finished(FwSkeleton skeleton)` · [ej. 66](../examples/66_huesos)
- `const char *fw_skeleton_poll_event(FwSkeleton skeleton)` · [ej. 66](../examples/66_huesos)
- `int32_t fw_skeleton_animation_count(FwSkeleton skeleton)`
- `const char *fw_skeleton_animation_name(FwSkeleton skeleton, int32_t index)`
- `float fw_skeleton_animation_length(FwSkeleton skeleton, const char *animation)`
- `void fw_skeleton_draw(FwSkeleton skeleton, float x, float y, float scale, FwBool flip)` · [ej. 66](../examples/66_huesos)
- `void fw_skeleton_set_color(FwSkeleton skeleton, FwColor tint)`
- `void fw_skeleton_draw_bones(FwSkeleton skeleton, FwColor color)` — para depurar · [ej. 66](../examples/66_huesos)
- `void fw_skeleton_bone_offset(FwSkeleton skeleton, const char *bone, float x, float y, float rotation)` · [ej. 66](../examples/66_huesos)
- `void fw_skeleton_set_display(FwSkeleton skeleton, const char *part, int32_t display)` · [ej. 66](../examples/66_huesos)
- `float fw_skeleton_bone_x(FwSkeleton skeleton, const char *bone, float along)` · [ej. 66](../examples/66_huesos)
- `float fw_skeleton_bone_y(FwSkeleton skeleton, const char *bone, float along)` · [ej. 66](../examples/66_huesos)
- `float fw_skeleton_bone_rotation(FwSkeleton skeleton, const char *bone)`
- `int32_t fw_skeleton_bone_count(FwSkeleton skeleton)`
- `int32_t fw_skeleton_part_count(FwSkeleton skeleton)`


---

## fw_video.h - Videos (cinematicas, intros, fondos animados).

Lee MPEG-1 (.mpg, video y audio MP2), el formato clasico de las
cinematicas: se decodifica rapido y sin bibliotecas aparte. Cualquier
video se pasa con ffmpeg:


```c
ffmpeg -i intro.mp4 -c:v mpeg1video -q:v 4 -c:a mp2 -format mpeg intro.mpg

FwVideo v = fw_video_load("intro.mpg");
fw_video_play(v);
... cada cuadro:
fw_video_update(v, fw_delta());
fw_video_draw_fit(v, 0, 0, ancho, alto);     // entero, con bandas
if (fw_video_finished(v) || fw_was_key_pressed(FW_KEY_ESCAPE)) ...
```

El video avanza con el dt que se le da (en una repeticion queda igual).
El audio se decodifica entero al cargar y suena como un sonido del
grupo de musica; pausar o saltar lo vuelve a arrancar desde ahi.

- `FwVideo fw_video_load(const char *path)` · [ej. 67](../examples/67_video)
- `void fw_video_free(FwVideo video)`
- `void fw_video_play(FwVideo video)` — si termino, desde el principio · [ej. 67](../examples/67_video)
- `void fw_video_pause(FwVideo video)` · [ej. 67](../examples/67_video)
- `void fw_video_stop(FwVideo video)` — pausa y vuelve al principio · [ej. 67](../examples/67_video)
- `void fw_video_seek(FwVideo video, float seconds)` · [ej. 67](../examples/67_video)
- `void fw_video_set_loop(FwVideo video, FwBool loop)` · [ej. 67](../examples/67_video)
- `void fw_video_set_volume(FwVideo video, float volume)` — 0..1
- `void fw_video_update(FwVideo video, float dt)` · [ej. 67](../examples/67_video)
- `void fw_video_draw(FwVideo video, float x, float y, float w, float h)` · [ej. 67](../examples/67_video)
- `void fw_video_draw_fit(FwVideo video, float x, float y, float w, float h)` · [ej. 67](../examples/67_video)
- `FwTexture fw_video_texture(FwVideo video)` — el cuadro actual
- `FwBool fw_video_playing(FwVideo video)` · [ej. 67](../examples/67_video)
- `FwBool fw_video_finished(FwVideo video)` · [ej. 67](../examples/67_video)
- `float fw_video_time(FwVideo video)` · [ej. 67](../examples/67_video)
- `float fw_video_duration(FwVideo video)` · [ej. 67](../examples/67_video)
- `float fw_video_fps(FwVideo video)`
- `int32_t fw_video_width(FwVideo video)`
- `int32_t fw_video_height(FwVideo video)`
- `int32_t fw_video_frame(FwVideo video)` — cuadros mostrados desde el principio · [ej. 67](../examples/67_video)
- `FwBool fw_video_has_audio(FwVideo video)`


---

## fw_mods.h - Mods: contenido de los jugadores que tapa o suma archivos.

Un mod es una carpeta (o un .pak hecho con fw_pack_build_mod) adentro de
la carpeta de mods, con los archivos que cambia usando las mismas rutas
del juego:


```c
mods/rojo/mod.json             {"nombre": "Heroe rojo", "version": "1.0",
                                "autor": "...", "descripcion": "...",
                                "prioridad": 0}
mods/rojo/assets/heroe.png     tapa assets/heroe.png
mods/cueva.pak                 otro mod, empaquetado

fw_mods_scan("mods");                  // los encuentra (todos activos)
fw_mods_load_order(ruta);              // lo que eligio el jugador
fw_mods_apply();                       // los monta: el ultimo de la lista gana
fw_texture_load("assets/heroe.png");   // sale del mod si lo tapa
```

El orden de la lista es la prioridad: el de mas abajo tapa a los de
arriba. Al principio se ordenan por "prioridad" del mod.json y despues
por nombre. Lo que ya estaba cargado no cambia solo: despues de apply,
cargar de nuevo (volver al menu, reiniciar la escena).

- `int32_t fw_mods_scan(const char *folder)` — cuantos encontro · [ej. 68](../examples/68_mods)
- `int32_t fw_mod_count(void)` · [ej. 68](../examples/68_mods)
- `const char *fw_mod_id(int32_t index)` — la carpeta o el .pak sin extension · [ej. 68](../examples/68_mods)
- `const char *fw_mod_title(int32_t index)` — "nombre" del mod.json (o el id) · [ej. 68](../examples/68_mods)
- `const char *fw_mod_info(int32_t index, const char *key)` — otro campo, como texto · [ej. 68](../examples/68_mods)
- `FwBool fw_mod_is_pack(int32_t index)` · [ej. 68](../examples/68_mods)
- `FwBool fw_mod_enabled(int32_t index)` · [ej. 68](../examples/68_mods)
- `void fw_mod_set_enabled(int32_t index, FwBool enabled)` · [ej. 68](../examples/68_mods)
- `int32_t fw_mod_move(int32_t index, int32_t delta)` — -1 sube, +1 baja; da donde quedo · [ej. 68](../examples/68_mods)
- `int32_t fw_mod_find(const char *id)` — -1 si no esta
- `int32_t fw_mods_apply(void)` · [ej. 68](../examples/68_mods)
- `FwBool fw_mods_save_order(const char *path)` · [ej. 68](../examples/68_mods)
- `FwBool fw_mods_load_order(const char *path)` · [ej. 68](../examples/68_mods)


---

## fw_snapshot.h - Pruebas visuales: comparar la pantalla con una referencia.

Con una partida grabada (fw_replay) cada cuadro sale igual siempre; si
un cambio en el motor o en el juego cambia como se ve algo, la captura
de ese cuadro ya no coincide con la guardada. Asi se detecta:


```c
fw_snapshot_save("ref/nivel1.png");             // una vez, cuando esta bien
int distintos = fw_snapshot_compare("ref/nivel1.png", 0, "diferencias.png");
// 0 = igual; > 0 pixeles distintos (pintados en diferencias.png); -1 = error
```

Se llaman despues de dibujar el cuadro (antes del proximo fw_frame). Sin
tocar el juego, con variables de entorno (para tools/pruebas_visuales.py):


```c
FW_REPLAY=partida.rec FW_MAX_FRAMES=200 FW_COMPARE=ref.png juego
  -> en el cuadro 200 compara e imprime "FW_COMPARE ref.png: IGUAL" o
     "FW_COMPARE ref.png: DISTINTO 1234 pixeles" (y deja ref.png.diff.png)
FW_COMPARE_TOLERANCE=8   cuanto puede variar cada canal (0 por defecto)
FW_COMPARE_DIFF=d.png    donde dejar la imagen de diferencias
FW_SCREENSHOT=x.png      con .png la captura sale en PNG (si no, BMP)
```

- `FwBool fw_snapshot_save(const char *png_path)` · [ej. 69](../examples/69_regresion)
- `int32_t fw_snapshot_compare(const char *reference_path, int32_t tolerance, const char *diff_path)` · [ej. 69](../examples/69_regresion)
- `int32_t fw_snapshot_diff_x(void)` · [ej. 69](../examples/69_regresion)
- `int32_t fw_snapshot_diff_y(void)` · [ej. 69](../examples/69_regresion)
- `int32_t fw_snapshot_diff_w(void)` · [ej. 69](../examples/69_regresion)
- `int32_t fw_snapshot_diff_h(void)` · [ej. 69](../examples/69_regresion)
- `int32_t fw_snapshot_max_delta(void)` — el canal que mas cambio · [ej. 69](../examples/69_regresion)


---

## fw_rigid.h - Fisica de cuerpos rigidos: giran, se apilan, rebotan y se unen.

Para cajas que caen y se apilan, pelotas, autos con ruedas, puentes de
soga, pendulos, ragdolls o catapultas. (fw_body sigue siendo lo mejor para
el personaje de un plataformas: cajas que no giran, saltos con coyote...).


```c
fw_rigid_set_gravity(0, 900);
FwRigid piso = fw_rigid_box(240, 260, 480, 20, 0);   // densidad 0 = fijo
FwRigid caja = fw_rigid_box(240, 40, 24, 24, 1);
FwRigid bola = fw_rigid_circle(200, 0, 10, 1);
while (fw_frame()) {
    fw_rigid_draw(caja, relleno, borde);   // o fw_draw_texture_ex con
    ...                                    // fw_rigid_angle(caja)
}
```

Las posiciones son del CENTRO del cuerpo, en pixeles; los angulos en
grados (como fw_draw_texture_ex). La masa es densidad * area / (32 * 32):
una caja de 32x32 con densidad 1 pesa 1. fw mueve todo solo al principio
de cada frame (o en cada paso fijo con fw_set_fixed_step), con pasos
internos de 1/120 s; con la misma entrada da siempre lo mismo.

Uniones (FwJoint): unen dos cuerpos (0 = el mundo, un punto fijo).
 - pin: los dos cuerpos giran alrededor de un punto en comun (bisagras,

```c
 ruedas, pendulos). Con motor gira solo (las ruedas de un auto).
```

 - distance: mantiene la distancia entre dos puntos (una barra); con

```c
 resorte rebota; como soga solo impide alejarse.
```

 - mouse: arrastra un cuerpo hacia un punto, con fuerza limitada.
Una union con fw_joint_set_break_force se rompe si tiran demasiado.


**El mundo**

- `void fw_rigid_set_gravity(float gx, float gy)` · [ej. 71](../examples/71_fisica)
- `void fw_rigid_set_iterations(int32_t iterations)` — 8 por defecto: mas = pilas mas firmes
- `void fw_rigid_set_paused(FwBool paused)`
- `void fw_rigid_clear(void)` — borra todos los cuerpos y uniones · [ej. 71](../examples/71_fisica)
- `int32_t fw_rigid_count(void)` · [ej. 71](../examples/71_fisica)
- `int32_t fw_rigid_add_tilemap(FwTilemap map, int32_t layer)`

**Cuerpos (densidad 0 = fijo, no se mueve nunca)**

- `FW_RIGID_SHAPE_CIRCLE = 0`
- `FW_RIGID_SHAPE_POLYGON = 1`
- `FwRigid fw_rigid_box(float x, float y, float w, float h, float density)` · [ej. 71](../examples/71_fisica)
- `FwRigid fw_rigid_circle(float x, float y, float radius, float density)` · [ej. 71](../examples/71_fisica)
- `FwRigid fw_rigid_polygon(float x, float y, const char *points, float density)` · [ej. 71](../examples/71_fisica)
- `void fw_rigid_free(FwRigid body)`
- `FwBool fw_rigid_is_valid(FwRigid body)`
- `float fw_rigid_x(FwRigid body)`
- `float fw_rigid_y(FwRigid body)`
- `float fw_rigid_angle(FwRigid body)` — grados
- `void fw_rigid_set_position(FwRigid body, float x, float y)`
- `void fw_rigid_set_angle(FwRigid body, float degrees)`
- `float fw_rigid_vx(FwRigid body)`
- `float fw_rigid_vy(FwRigid body)`
- `float fw_rigid_spin(FwRigid body)` — grados por segundo
- `void fw_rigid_set_velocity(FwRigid body, float vx, float vy)` · [ej. 71](../examples/71_fisica)
- `void fw_rigid_set_spin(FwRigid body, float degrees_per_second)`
- `void fw_rigid_apply_impulse(FwRigid body, float ix, float iy, float at_x, float at_y)`
- `void fw_rigid_apply_force(FwRigid body, float fx, float fy, float at_x, float at_y)`
- `void fw_rigid_apply_torque(FwRigid body, float torque)`
- `void fw_rigid_set_friction(FwRigid body, float friction)` — 0.5 por defecto · [ej. 71](../examples/71_fisica)
- `void fw_rigid_set_bounce(FwRigid body, float restitution)` — 0..1, 0 por defecto · [ej. 71](../examples/71_fisica)
- `void fw_rigid_set_damping(FwRigid body, float linear, float angular)`
- `void fw_rigid_set_gravity_scale(FwRigid body, float scale)`
- `void fw_rigid_set_fixed_rotation(FwRigid body, FwBool fixed)`
- `void fw_rigid_set_layers(FwRigid body, uint32_t category, uint32_t mask)`
- `float fw_rigid_mass(FwRigid body)` · [ej. 71](../examples/71_fisica)
- `int32_t fw_rigid_shape(FwRigid body)` — FW_RIGID_SHAPE_CIRCLE / POLYGON
- `float fw_rigid_radius(FwRigid body)`
- `int32_t fw_rigid_point_count(FwRigid body)` — puntos del poligono
- `float fw_rigid_point_x(FwRigid body, int32_t index)` — en el mundo, ya girados
- `float fw_rigid_point_y(FwRigid body, int32_t index)`

**Choques y consultas**

- `FwBool fw_rigid_touching(FwRigid a, FwRigid b)`
- `int32_t fw_rigid_contact_count(FwRigid body)` — con cuantos se toca
- `int32_t fw_rigid_hit_count(void)` · [ej. 71](../examples/71_fisica)
- `FwRigid fw_rigid_hit_a(int32_t index)`
- `FwRigid fw_rigid_hit_b(int32_t index)`
- `float fw_rigid_hit_speed(int32_t index)` · [ej. 71](../examples/71_fisica)
- `float fw_rigid_hit_x(int32_t index)` · [ej. 71](../examples/71_fisica)
- `float fw_rigid_hit_y(int32_t index)` · [ej. 71](../examples/71_fisica)
- `FwRigid fw_rigid_at(float x, float y)` — el cuerpo en ese punto (0 = ninguno) · [ej. 71](../examples/71_fisica)
- `FwRigid fw_rigid_raycast(float x1, float y1, float x2, float y2)`
- `float fw_rigid_ray_x(void)`
- `float fw_rigid_ray_y(void)`
- `float fw_rigid_ray_normal_x(void)`
- `float fw_rigid_ray_normal_y(void)`
- `float fw_rigid_ray_fraction(void)`

**Uniones**

- `FW_JOINT_TYPE_PIN = 0`
- `FW_JOINT_TYPE_DISTANCE = 1`
- `FW_JOINT_TYPE_MOUSE = 2`
- `FwJoint fw_joint_pin(FwRigid a, FwRigid b, float x, float y)` · [ej. 71](../examples/71_fisica)
- `FwJoint fw_joint_distance(FwRigid a, float ax, float ay, FwRigid b, float bx, float by)` · [ej. 71](../examples/71_fisica)
- `FwJoint fw_joint_mouse(FwRigid body, float x, float y, float max_force)` · [ej. 71](../examples/71_fisica)
- `void fw_joint_free(FwJoint joint)` · [ej. 71](../examples/71_fisica)
- `FwBool fw_joint_is_valid(FwJoint joint)` · [ej. 71](../examples/71_fisica)
- `int32_t fw_joint_type(FwJoint joint)` · [ej. 71](../examples/71_fisica)
- `void fw_joint_set_target(FwJoint joint, float x, float y)` — mouse · [ej. 71](../examples/71_fisica)
- `void fw_joint_set_motor(FwJoint joint, float degrees_per_second, float max_torque)` · [ej. 71](../examples/71_fisica)
- `void fw_joint_set_limits(FwJoint joint, float min_degrees, float max_degrees)`
- `void fw_joint_set_length(FwJoint joint, float length)`
- `void fw_joint_set_spring(FwJoint joint, float hz, float damping)`
- `void fw_joint_set_rope(FwJoint joint, FwBool rope)`
- `void fw_joint_set_break_force(FwJoint joint, float max_force)` · [ej. 71](../examples/71_fisica)
- `FwBool fw_joint_broken(FwJoint joint)` · [ej. 71](../examples/71_fisica)
- `float fw_joint_force(FwJoint joint)` — cuanto tira ahora
- `float fw_joint_angle(FwJoint joint)` — pin: angulo de b respecto de a
- `float fw_joint_ax(FwJoint joint)` — donde esta cada punta ahora
- `float fw_joint_ay(FwJoint joint)`
- `float fw_joint_bx(FwJoint joint)`
- `float fw_joint_by(FwJoint joint)`

**Dibujo (para prototipos y depurar)**

- `void fw_rigid_draw(FwRigid body, FwColor fill, FwColor line)` · [ej. 71](../examples/71_fisica)
- `void fw_joint_draw(FwJoint joint, FwColor color)` · [ej. 71](../examples/71_fisica)
- `void fw_rigid_draw_world(FwColor line)` — todos los cuerpos y uniones · [ej. 71](../examples/71_fisica)


---

## fw_effects.h - Efectos de pantalla listos, sin escribir shaders.

El motor trae su propio shader (dentro de la DLL) con efectos que los
juegos usan siempre: el mundo en gris al morir, colores corridos al
recibir un golpe, la imagen que ondula envenenado o mareado, bordes rojos
que laten con poca vida, pixelar para una transicion y oscurecer.


```c
fw_init("Juego", 640, 360, FW_INIT_SHADERS);
fw_effects_set(FW_EFFECT_BLOOD, 1 - vida / vida_maxima);     // fijo
fw_effects_pulse(FW_EFFECT_ABERRATION, 3, 0.3f);           // al golpear: 3 px que se van en 0.3 s

fw_effects_begin();          // lo que se dibuje desde aca...
...dibujar el mundo...
fw_effects_end();            // ...pasa por los efectos; la interfaz va despues
```

Un efecto vale lo fijo o el golpe que este pasando (el mayor). Si todos
valen 0, begin y end no hacen nada (no cuesta). Sin FW_INIT_SHADERS o sin
una GPU que acepte el shader, no se ve nada y el juego sigue igual.

- `FW_EFFECT_DESATURATE = 0` — 0..1: todo en gris
- `FW_EFFECT_ABERRATION = 1` — pixeles: rojo y azul corridos
- `FW_EFFECT_WAVE = 2` — 0..1: la imagen ondula
- `FW_EFFECT_BLOOD = 3` — 0..1: bordes rojos que laten
- `FW_EFFECT_PIXELATE = 4` — pixeles: celdas grandes
- `FW_EFFECT_DARKEN = 5` — 0..1: hacia el negro
- `FW_EFFECT_COUNT = 6`
- `FwBool fw_effects_supported(void)` · [ej. 72](../examples/72_efectos)
- `void fw_effects_set(int32_t effect, float amount)` · [ej. 72](../examples/72_efectos)
- `void fw_effects_pulse(int32_t effect, float amount, float seconds)` · [ej. 72](../examples/72_efectos)
- `float fw_effects_get(int32_t effect)` — lo que vale ahora · [ej. 72](../examples/72_efectos)
- `FwBool fw_effects_active(void)` — alguno distinto de 0 · [ej. 72](../examples/72_efectos)
- `void fw_effects_clear(void)`
- `void fw_effects_begin(void)` · [ej. 72](../examples/72_efectos)
- `void fw_effects_end(void)` · [ej. 72](../examples/72_efectos)


---

## fw_link.h - Red para juegos de accion: conexiones sobre UDP.

fw_net (TCP) entrega todo en orden, pero un paquete perdido frena a los
que vienen detras: sirve para turnos y lockstep, no para un juego de
accion. fw_link usa UDP y deja elegir por mensaje:

```c
- confiable (FW_LINK_RELIABLE): llega seguro y en orden (chat, ordenes,
  "abrio la puerta"); se reenvia solo hasta que el otro confirma.
- rapido (FW_LINK_FAST): sale una vez; si se pierde no importa porque
  ya viene uno mas nuevo (posiciones, lo que se aprieta).
```

Servidor:                                  Cliente:

```c
fw_link_host(5000, 8, "Partida de Ana");   fw_link_connect("192.168.0.10", 5000);
```

Los dos, cada frame (como fw_net):

```c
while ((ev = fw_link_poll()) != FW_LINK_NONE) {
    if (ev == FW_LINK_CONNECTED)    ... fw_link_event_peer() entro
    if (ev == FW_LINK_MESSAGE)      ... fw_link_event_text() de fw_link_event_peer()
    if (ev == FW_LINK_DISCONNECTED) ... se fue, se corto o no se pudo conectar
    if (ev == FW_LINK_FOUND)        ... fw_link_discover encontro una partida
}
fw_link_send(par, "abrir 3", FW_LINK_RELIABLE);
fw_link_broadcast("pos 10 20", FW_LINK_FAST);   // servidor: a todos; cliente: al servidor
```

El servidor es siempre el par FW_LINK_SERVER (1); los clientes reciben
numeros desde 2 (fw_link_me dice el propio). Si no llega nada en 5
segundos el par se da por perdido.

Buscar partidas en la red local: fw_link_discover(5000) pregunta a toda la
red; cada servidor contesta con un FW_LINK_FOUND (fw_link_event_text = su
nombre, fw_link_event_address = "ip:puerto" para fw_link_connect(dir, 0)).

Probar con una red mala sin salir de casa: fw_link_simulate(150, 30, 10)
agrega 150 ms (+- 30) y pierde el 10% de lo que sale de esta maquina.
Para sincronizar objetos con prediccion ver fw_replica.h; para la sala de
espera, fw_lobby.h.

- `FW_LINK_NONE = 0`
- `FW_LINK_CONNECTED = 1`
- `FW_LINK_DISCONNECTED = 2`
- `FW_LINK_MESSAGE = 3`
- `FW_LINK_FOUND = 4`
- `FW_LINK_FAST = 0` — sale una vez, puede perderse
- `FW_LINK_RELIABLE = 1` — llega seguro y en orden
- `FW_LINK_SERVER = 1`
- `FW_LINK_MAX_MESSAGE = 1000` — bytes por mensaje
- `FwBool fw_link_host(int32_t port, int32_t max_peers, const char *name)` · [ej. 73](../examples/73_red_accion)
- `FwBool fw_link_connect(const char *host, int32_t port)` — port 0: host "ip:puerto" · [ej. 73](../examples/73_red_accion)
- `void fw_link_close(void)`
- `FwBool fw_link_is_host(void)` · [ej. 73](../examples/73_red_accion)
- `FwBool fw_link_is_connected(void)` — cliente: aceptado; servidor: abierto
- `int32_t fw_link_me(void)` — mi numero (servidor 1, 0 sin conexion) · [ej. 73](../examples/73_red_accion)
- `int32_t fw_link_poll(void)` · [ej. 73](../examples/73_red_accion)
- `int32_t fw_link_event_peer(void)` · [ej. 73](../examples/73_red_accion)
- `const char *fw_link_event_text(void)`
- `const char *fw_link_event_address(void)` — FW_LINK_FOUND: "ip:puerto" · [ej. 73](../examples/73_red_accion)
- `FwBool fw_link_send(int32_t peer, const char *text, int32_t mode)`
- `void fw_link_broadcast(const char *text, int32_t mode)`
- `void fw_link_kick(int32_t peer)`
- `int32_t fw_link_peer_count(void)` · [ej. 73](../examples/73_red_accion)
- `int32_t fw_link_peer(int32_t index)` · [ej. 73](../examples/73_red_accion)
- `float fw_link_ping(int32_t peer)` — ida y vuelta en ms (0 sin medir) · [ej. 73](../examples/73_red_accion)
- `FwBool fw_link_discover(int32_t port)` · [ej. 73](../examples/73_red_accion)
- `void fw_link_simulate(float lag_ms, float jitter_ms, float loss_percent)` · [ej. 73](../examples/73_red_accion)


---

## fw_replica.h - Objetos que el servidor manda y los clientes ven (con fw_link).

El servidor manda: simula todo y, unas 20 veces por segundo, manda la
foto de cada objeto (posicion, angulo y un numero de estado libre). Los
clientes no simulan a los demas: los dibujan un poco en el pasado (100 ms)
mezclando dos fotos, asi se mueven suave aunque las fotos lleguen a saltos.

Lo propio se predice: el cliente no espera al servidor para moverse. Manda
lo que aprieta en cada paso (fw_replica_send_input) y lo aplica ya. Cuando
llega una foto, parte de la posicion que dice el servidor y vuelve a
aplicar lo que el servidor todavia no proceso; si el servidor no estaba
de acuerdo (un choque, un empujon) se corrige solo.

Servidor, en cada paso fijo:

```c
for (cada par conectado)
    while (fw_replica_next_input(par))
        mover(jugador_de(par), fw_replica_input_buttons(),
              fw_replica_input_x(), fw_replica_input_y());   // un paso por entrada
fw_replica_set(id, x, y, angulo, estado);                    // cada objeto
fw_replica_remove(id);                                       // los que ya no estan
```

Cliente, en cada paso fijo (los dos con el mismo paso):

```c
fw_replica_send_input(botones, mouse_x, mouse_y);
x = fw_replica_latest_x(mio); y = fw_replica_latest_y(mio);
for (i = 0; i < fw_replica_pending_count(); i++)
    mover(&x, &y, fw_replica_pending_buttons(i), ...);       // la prediccion
```

Dibujar a los demas (los dos): fw_replica_count / fw_replica_id y
fw_replica_x / _y / _angle / _state (en el cliente, interpolados).

- `void fw_replica_set_rate(int32_t per_second)` — fotos por segundo (20)
- `void fw_replica_set_delay(float ms)` — cliente: cuanto atras dibujar (100)
- `void fw_replica_set(int32_t id, float x, float y, float angle, int32_t state)` · [ej. 73](../examples/73_red_accion)
- `void fw_replica_remove(int32_t id)` · [ej. 73](../examples/73_red_accion)
- `FwBool fw_replica_next_input(int32_t peer)` — la proxima entrada de ese par · [ej. 73](../examples/73_red_accion)
- `int32_t fw_replica_input_buttons(void)` · [ej. 73](../examples/73_red_accion)
- `float fw_replica_input_x(void)`
- `float fw_replica_input_y(void)`
- `void fw_replica_send_input(int32_t buttons, float x, float y)` · [ej. 73](../examples/73_red_accion)
- `int32_t fw_replica_pending_count(void)` — entradas que el servidor no confirmo · [ej. 73](../examples/73_red_accion)
- `int32_t fw_replica_pending_buttons(int32_t index)` · [ej. 73](../examples/73_red_accion)
- `float fw_replica_pending_x(int32_t index)`
- `float fw_replica_pending_y(int32_t index)`
- `int32_t fw_replica_count(void)` · [ej. 73](../examples/73_red_accion)
- `int32_t fw_replica_id(int32_t index)` · [ej. 73](../examples/73_red_accion)
- `FwBool fw_replica_exists(int32_t id)` · [ej. 73](../examples/73_red_accion)
- `float fw_replica_x(int32_t id)` — cliente: interpolado · [ej. 73](../examples/73_red_accion)
- `float fw_replica_y(int32_t id)` · [ej. 73](../examples/73_red_accion)
- `float fw_replica_angle(int32_t id)`
- `int32_t fw_replica_state(int32_t id)`
- `float fw_replica_latest_x(int32_t id)` — la ultima foto, sin interpolar · [ej. 73](../examples/73_red_accion)
- `float fw_replica_latest_y(int32_t id)` · [ej. 73](../examples/73_red_accion)
- `float fw_replica_latest_angle(int32_t id)`


---

## fw_lobby.h - Sala de espera antes de la partida (con fw_link).

Cada jugador tiene nombre y un "listo". El servidor lleva la lista y se la
pasa a todos cada vez que cambia; cuando quiere, arranca la partida con un
texto (el mapa, la semilla...) que les llega a todos.


```c
fw_lobby_set_name("Ana");                 // cualquiera, cuando quiera
fw_lobby_set_ready(FW_TRUE);
for (i = 0; i < fw_lobby_count(); i++) {
    int par = fw_lobby_player(i);         // el numero de fw_link (servidor = 1)
    dibujar(fw_lobby_name(par), fw_lobby_is_ready(par));
}
if (fw_link_is_host() && fw_lobby_all_ready()) fw_lobby_start("mapa 3 semilla 77");
if (fw_lobby_started()) empezar(fw_lobby_start_text());
```

- `void fw_lobby_set_name(const char *name)` · [ej. 73](../examples/73_red_accion)
- `void fw_lobby_set_ready(FwBool ready)` · [ej. 73](../examples/73_red_accion)
- `int32_t fw_lobby_count(void)` · [ej. 73](../examples/73_red_accion)
- `int32_t fw_lobby_player(int32_t index)` — numero de par · [ej. 73](../examples/73_red_accion)
- `const char *fw_lobby_name(int32_t peer)` · [ej. 73](../examples/73_red_accion)
- `FwBool fw_lobby_is_ready(int32_t peer)` · [ej. 73](../examples/73_red_accion)
- `FwBool fw_lobby_all_ready(void)` — todos listos (y al menos 2) · [ej. 73](../examples/73_red_accion)
- `void fw_lobby_start(const char *text)` — servidor · [ej. 73](../examples/73_red_accion)
- `FwBool fw_lobby_started(void)` · [ej. 73](../examples/73_red_accion)
- `const char *fw_lobby_start_text(void)`


---

## fw_fixed.h - Numeros de punto fijo: la misma cuenta da lo mismo en todas las maquinas.

Con float, dos procesadores, dos compiladores o dos lenguajes pueden
redondear distinto en la ultima cifra; en una partida en lockstep esa
diferencia crece hasta que las maquinas ven partidas distintas. Un numero
de punto fijo es un entero que cuenta 1/65536 partes (16.16): sumar,
restar y comparar son las de los enteros, y multiplicar, dividir, la raiz,
el seno y la arcotangente las hace el motor solo con enteros y tablas
fijas. El resultado es identico bit a bit en C, Python y Pascal y en
cualquier computadora.


```c
int32_t x = fw_fx_int(10);                 // 10.0
int32_t v = fw_fx_ratio(3, 2);             // 1.5, sin pasar por float
x += fw_fx_mul(v, fw_fx_cos(angulo));      // angulo en grados (tambien fijo)
dibujar(fw_fx_to_float(x), ...);           // a float solo para dibujar
fw_lockstep_checksum(fw_lockstep_mix(h, x));
```

Los rangos: de -32768 a 32767,99998. Ojo con fw_fx_from_float: el float de
entrada ya puede ser distinto entre maquinas; para constantes usar
fw_fx_int, fw_fx_ratio o fw_fx_parse("1.25").

- `FW_FX_ONE = 65536`
- `FW_FX_HALF = 32768`
- `int32_t fw_fx_int(int32_t whole)` · [ej. 74](../examples/74_punto_fijo)
- `int32_t fw_fx_ratio(int32_t numerator, int32_t denominator)` · [ej. 74](../examples/74_punto_fijo)
- `int32_t fw_fx_parse(const char *text)` — "-12.375" exacto
- `int32_t fw_fx_from_float(float value)`
- `float fw_fx_to_float(int32_t value)` · [ej. 74](../examples/74_punto_fijo)
- `int32_t fw_fx_to_int(int32_t value)` — hacia abajo
- `int32_t fw_fx_round(int32_t value)` — al entero mas cercano
- `const char *fw_fx_text(int32_t value, int32_t decimals)` · [ej. 74](../examples/74_punto_fijo)
- `int32_t fw_fx_mul(int32_t a, int32_t b)` · [ej. 74](../examples/74_punto_fijo)
- `int32_t fw_fx_div(int32_t a, int32_t b)` · [ej. 74](../examples/74_punto_fijo)
- `int32_t fw_fx_sqrt(int32_t value)`
- `int32_t fw_fx_lerp(int32_t a, int32_t b, int32_t t)`
- `int32_t fw_fx_sin(int32_t degrees)` · [ej. 74](../examples/74_punto_fijo)
- `int32_t fw_fx_cos(int32_t degrees)` · [ej. 74](../examples/74_punto_fijo)
- `int32_t fw_fx_atan2(int32_t y, int32_t x)` — grados, 0..360 · [ej. 74](../examples/74_punto_fijo)
- `int32_t fw_fx_angle_diff(int32_t from, int32_t to)` — -180..180 · [ej. 74](../examples/74_punto_fijo)
- `int32_t fw_fx_length(int32_t x, int32_t y)`
- `int32_t fw_fx_distance(int32_t x1, int32_t y1, int32_t x2, int32_t y2)` · [ej. 74](../examples/74_punto_fijo)
- `uint32_t fw_fx_signature(void)` · [ej. 74](../examples/74_punto_fijo)


---

## fw_rich.h - Texto con formato: colores, negrita, iconos y letras que se mueven.

```c
fw_rich_set_icon("oro", objetos, 96, 0, 16, 16);      // una vez
fw_rich_draw(fuente, "Danio [b]+12[/b] [c=rojo]fuego[/c] [i=oro] 30",
             x, y, 200, FW_ALIGN_LEFT, FW_WHITE);       // corta renglones a 200 px
```

Etiquetas:

```c
[c=#ff8040] [c=#ff804080] [c=oro]  ... [/c]   color (con nombre: fw_rich_set_color)
[b] ... [/b]                                  negrita
[i=nombre]                                    icono del alto del renglon
[wave] ... [/wave]   [shake] ... [/shake]      letras que ondulan / tiemblan
[[                                            un "[" de verdad
```

Lo que no es una etiqueta conocida se escribe tal cual. Colores con nombre
de fabrica: blanco, gris, rojo, verde, azul, amarillo, oro, violeta.

Maquina de escribir: fw_rich_draw_partial muestra solo las primeras
'visible' letras (un icono cuenta como una); fw_rich_length dice cuantas hay.
Los carteles de fw_tooltip / fw_ui_tooltip tambien entienden las etiquetas.
Va de izquierda a derecha (para arabe o hebreo usar fw_draw_text).

- `void fw_rich_set_icon(const char *name, FwTexture tex, float src_x, float src_y, float src_w, float src_h)` · [ej. 75](../examples/75_interfaz)
- `void fw_rich_set_color(const char *name, FwColor color)`
- `int32_t fw_rich_draw(FwFont font, const char *text, float x, float y, float max_width, int32_t align, FwColor color)` · [ej. 75](../examples/75_interfaz)
- `int32_t fw_rich_draw_partial(FwFont font, const char *text, float x, float y, float max_width, int32_t align, FwColor color, int32_t visible)` · [ej. 75](../examples/75_interfaz)
- `int32_t fw_rich_width(FwFont font, const char *text, float max_width)`
- `int32_t fw_rich_height(FwFont font, const char *text, float max_width)`
- `int32_t fw_rich_length(const char *text)` · [ej. 75](../examples/75_interfaz)
- `const char *fw_rich_plain(const char *text)` — sin etiquetas


---

## fw_layout.h - Acomodar la interfaz sin sacar cuentas de pixeles.

Dos formas, que se pueden mezclar:

1. Anclas: una caja de cierto tamano pegada a un borde o al centro de la

```c
 pantalla (o del area actual), con un margen.
   fw_layout_screen();
   fw_layout_anchor(FW_ANCHOR_BOTTOM_RIGHT, 120, 40, 8);
   dibujar_minimapa(fw_layout_x(), fw_layout_y(), fw_layout_w(), fw_layout_h());
```

2. Recortes: se parte de un area y se le van cortando tiras. Cada corte

```c
 deja el pedazo cortado como resultado (fw_layout_x/y/w/h) y achica el
 area que queda.
   fw_layout_screen();
   fw_layout_cut_top(24);      barra_de_arriba(fw_layout_x(), ...);
   fw_layout_cut_right(160);   panel_lateral(...);
   fw_layout_cut_bottom(48);   barra_rapida(...);
   fw_layout_rest();           el_mapa(...);            // lo que sobro
   fw_layout_grid(4, 2, 5);    // casilla 5 de una grilla de 4x2 en el area
```

Como todo sale del tamano de la pantalla (fw_screen_width/height), al
cambiar la ventana la interfaz se reacomoda sola. fw_layout_push/pop
guardan y recuperan el area (para cortar adentro de un panel).

- `FW_ANCHOR_TOP_LEFT = 0`
- `FW_ANCHOR_TOP = 1`
- `FW_ANCHOR_TOP_RIGHT = 2`
- `FW_ANCHOR_LEFT = 3`
- `FW_ANCHOR_CENTER = 4`
- `FW_ANCHOR_RIGHT = 5`
- `FW_ANCHOR_BOTTOM_LEFT = 6`
- `FW_ANCHOR_BOTTOM = 7`
- `FW_ANCHOR_BOTTOM_RIGHT = 8`
- `void fw_layout_screen(void)` — area = la pantalla · [ej. 75](../examples/75_interfaz)
- `void fw_layout_set(float x, float y, float w, float h)`
- `void fw_layout_anchor(int32_t anchor, float w, float h, float margin)` · [ej. 75](../examples/75_interfaz)
- `void fw_layout_cut_top(float h)` · [ej. 75](../examples/75_interfaz)
- `void fw_layout_cut_bottom(float h)` · [ej. 75](../examples/75_interfaz)
- `void fw_layout_cut_left(float w)`
- `void fw_layout_cut_right(float w)` · [ej. 75](../examples/75_interfaz)
- `void fw_layout_inset(float pixels)` — achica el area por los 4 lados · [ej. 75](../examples/75_interfaz)
- `void fw_layout_rest(void)` — resultado = el area que queda · [ej. 75](../examples/75_interfaz)
- `void fw_layout_grid(int32_t cols, int32_t rows, int32_t index)` · [ej. 75](../examples/75_interfaz)
- `void fw_layout_use(void)` — area = el ultimo resultado · [ej. 75](../examples/75_interfaz)
- `void fw_layout_push(void)` · [ej. 75](../examples/75_interfaz)
- `void fw_layout_pop(void)` · [ej. 75](../examples/75_interfaz)
- `float fw_layout_x(void)` — el ultimo resultado · [ej. 75](../examples/75_interfaz)
- `float fw_layout_y(void)` · [ej. 75](../examples/75_interfaz)
- `float fw_layout_w(void)` · [ej. 75](../examples/75_interfaz)
- `float fw_layout_h(void)` · [ej. 75](../examples/75_interfaz)
- `FwBool fw_layout_hovered(void)` — el mouse esta en el resultado · [ej. 75](../examples/75_interfaz)


---

## fw_drag.h - Arrastrar y soltar cualquier cosa (hechizos a la barra, cartas,

unidades a un grupo). Para objetos que ocupan casillas ya esta fw_inventory.

Lo que se arrastra es un par de numeros: un tipo (que es) y un valor (cual).
Modo inmediato, con rectangulos de pantalla:


```c
// cada frame, por cada cosa que se puede agarrar:
if (fw_drag_source(x, y, w, h, TIPO_HECHIZO, hechizo)) ... (fue un click, no un arrastre)
// por cada lugar donde se puede soltar:
if (fw_drag_over(x, y, w, h)) resaltar();
if (fw_drag_drop(x, y, w, h)) poner(fw_drag_kind(), fw_drag_value());
// lo que se lleva, arriba de todo:
if (fw_drag_active()) dibujar(fw_drag_value(), fw_drag_x(), fw_drag_y());
if (fw_drag_missed()) ... (se solto en ningun lado: tirarlo, devolverlo...)
```

El arrastre empieza cuando el mouse se mueve 4 pixeles con el boton
apretado; si se suelta antes, fw_drag_source devuelve true (un click).
fw_drag_from_* dicen de donde salio (para cambiar dos casillas de lugar).

- `FwBool fw_drag_source(float x, float y, float w, float h, int32_t kind, int32_t value)` · [ej. 75](../examples/75_interfaz)
- `FwBool fw_drag_over(float x, float y, float w, float h)` · [ej. 75](../examples/75_interfaz)
- `FwBool fw_drag_drop(float x, float y, float w, float h)` · [ej. 75](../examples/75_interfaz)
- `FwBool fw_drag_missed(void)` — se solto y nadie lo tomo (un frame) · [ej. 75](../examples/75_interfaz)
- `FwBool fw_drag_active(void)` · [ej. 75](../examples/75_interfaz)
- `int32_t fw_drag_kind(void)` · [ej. 75](../examples/75_interfaz)
- `int32_t fw_drag_value(void)` · [ej. 75](../examples/75_interfaz)
- `float fw_drag_x(void)` — donde dibujarlo (el mouse, con el agarre) · [ej. 75](../examples/75_interfaz)
- `float fw_drag_y(void)` · [ej. 75](../examples/75_interfaz)
- `float fw_drag_from_x(void)` — el rectangulo de donde salio
- `float fw_drag_from_y(void)`
- `void fw_drag_cancel(void)`


---

## fw_procgen.h - Generar contenido: azar por semilla, puntos repartidos,

biomas, mapas que copian el estilo de un ejemplo y nombres inventados.
(El ruido, las cuevas y las mazmorras de salas estan en fw_util.h y fw_grid.h.)

Azar propio: cada FwRng es una corriente aparte, con su semilla. Generar el
mundo con una no cambia el azar del juego (fw_random), y la misma semilla
da siempre el mismo mundo. En todas las funciones, rng 0 = fw_random.

```c
FwRng azar = fw_rng_create(fw_seed_text("Valle Hondo"));     // semilla con nombre
uint32_t s = fw_seed_mix(semilla, pedazo_x, pedazo_y);       // una por pedazo
```

Puntos repartidos (Poisson): ninguno mas cerca que min_dist de otro, sin
huecos grandes. Arboles, ciudades, cofres:

```c
int n = fw_scatter_grid(mapa, azar, ".T", 6, 12);            // 12 en tierra, a 6 casillas
for (i = 0; i < n; i++) ciudad(fw_scatter_x(i), fw_scatter_y(i));
```

Biomas (estilo Civilization): altura y humedad, cada una con su ruido, y
una tabla: un renglon por altura (de lo mas bajo a lo mas alto, separados
por "|") y en cada uno un caracter por humedad (de seco a humedo):

```c
fw_grid_biomes(mapa, semilla, 0.08, 0.7, "~~~~|,..T|..TT|^^TT|^^**");
```

island 0..1: cuanto se hunden los bordes (1 = un continente al medio).

Copiar el estilo (Wave Function Collapse): de una grilla de muestra aprende
sus bloques de 2x2 y llena el mapa solo con bloques que estan en la
muestra, encajados entre si. Las casillas que no valen free_value quedan
como estan y lo nuevo encaja con ellas:

```c
FwGrid muestra = fw_grid_from_text("####\n#..#\n#.D#\n####");
fw_grid_synthesize(pueblo, muestra, semilla, '?');
```

Solo grillas cuadradas; hasta unos 100x100 va rapido.

Nombres (cadenas de Markov): aprende de ejemplos separados por coma.

```c
FwNames n = fw_names_create("Ana,Brisa,Carmela,Delfina,...", 2);
fw_names_make(n, azar, 4, 9);                                 // "Carisa"
```

- `FwRng fw_rng_create(uint32_t seed)` · [ej. 76](../examples/76_mundo_procedural)
- `void fw_rng_free(FwRng rng)` · [ej. 77](../examples/77_multitud)
- `void fw_rng_seed(FwRng rng, uint32_t seed)` · [ej. 76](../examples/76_mundo_procedural)
- `uint32_t fw_rng_state(FwRng rng)`
- `int32_t fw_rng_int(FwRng rng, int32_t min, int32_t max)` — inclusivo
- `float fw_rng_float(FwRng rng, float min, float max)`
- `int32_t fw_rng_pick(FwRng rng, const char *weights)` — "60,30,10"
- `uint32_t fw_seed_text(const char *text)` · [ej. 76](../examples/76_mundo_procedural)
- `uint32_t fw_seed_mix(uint32_t seed, int32_t a, int32_t b)`
- `int32_t fw_scatter(FwRng rng, float x, float y, float w, float h, float min_dist, int32_t max_points)`
- `int32_t fw_scatter_grid(FwGrid grid, FwRng rng, const char *chars, float min_cells, int32_t max_points)` — en casillas · [ej. 76](../examples/76_mundo_procedural)
- `float fw_scatter_x(int32_t index)` · [ej. 76](../examples/76_mundo_procedural)
- `float fw_scatter_y(int32_t index)` · [ej. 76](../examples/76_mundo_procedural)
- `void fw_grid_biomes(FwGrid grid, uint32_t seed, float scale, float island, const char *table)` · [ej. 76](../examples/76_mundo_procedural)
- `FwBool fw_grid_synthesize(FwGrid grid, FwGrid sample, uint32_t seed, int32_t free_value)` · [ej. 76](../examples/76_mundo_procedural)
- `FwNames fw_names_create(const char *examples, int32_t order)` · [ej. 76](../examples/76_mundo_procedural)
- `void fw_names_free(FwNames names)`
- `const char *fw_names_make(FwNames names, FwRng rng, int32_t min_len, int32_t max_len)` · [ej. 76](../examples/76_mundo_procedural)


---

## fw_space.h - Grilla espacial propia: "que hay cerca de aca" para miles

de cosas, sin compararlas todas contra todas.

Las entidades (fw_entity.h) ya la usan por dentro. Esta es para lo que el
juego guarda en sus propias listas: las unidades de un RTS, las balas, los
arboles. Cada cosa es un circulo con un numero propio (id >= 0):


```c
FwSpace espacio = fw_space_create(32);              // celdas de 32 px
...en cada frame, para las que se movieron:
fw_space_set(espacio, i, x[i], y[i], 4);           // id, centro, radio
int n = fw_space_query_radius(espacio, x[i], y[i], 20);
for (k = 0; k < n; k++) empujar(i, fw_space_result(k));  // de la mas cerca a la mas lejos
```

Con 1000 unidades, comparar todas contra todas son un millon de cuentas
por frame; con la grilla son unas pocas por unidad. fw_space_query_rect
sirve para seleccionar con un rectangulo y fw_space_nearest para "el
enemigo mas cercano". Los resultados quedan hasta la proxima consulta.

- `FwSpace fw_space_create(float cell_size)` · [ej. 77](../examples/77_multitud)
- `void fw_space_free(FwSpace space)`
- `void fw_space_clear(FwSpace space)`
- `void fw_space_set(FwSpace space, int32_t id, float x, float y, float radius)` — agrega o mueve · [ej. 77](../examples/77_multitud)
- `void fw_space_remove(FwSpace space, int32_t id)`
- `FwBool fw_space_has(FwSpace space, int32_t id)`
- `int32_t fw_space_count(FwSpace space)`
- `int32_t fw_space_query_radius(FwSpace space, float x, float y, float radius)` · [ej. 77](../examples/77_multitud)
- `int32_t fw_space_query_rect(FwSpace space, float x, float y, float w, float h)`
- `int32_t fw_space_result(int32_t index)` — id, -1 fuera de rango · [ej. 77](../examples/77_multitud)
- `int32_t fw_space_nearest(FwSpace space, float x, float y, float max_distance, int32_t except_id)`


---

## fw_jobs.h - Trabajos en segundo plano: caminos calculados en otros hilos.

Mandar 500 unidades al otro lado del mapa son 500 busquedas A*: en un solo
frame congelan el juego. Pedidas como trabajos, las hacen los otros
nucleos del procesador mientras el juego sigue; cada unidad arranca cuando
su camino esta listo.


```c
FwJob t = fw_path_request(mapa, col, fila, destino_col, destino_fila, ".", true);
...en cada frame:
if (fw_job_done(t)) {
    int pasos = fw_job_path_length(t);              // 0 = no hay camino
    for (i = 0; i < pasos; i++) ir_a(fw_job_path_col(t, i), fw_job_path_row(t, i));
    fw_job_free(t);
}
```

El trabajo usa una copia del mapa del momento del pedido: cambiar el mapa
despues no lo afecta. El juego nunca es llamado desde otro hilo, asi que no
hace falta cuidar nada en C, Python ni Pascal.

Mientras se graba o repite una partida (fw_replay.h), o con
fw_jobs_set_threads(0), los trabajos se hacen en el momento del pedido:
asi la repeticion da exactamente lo mismo. fw_job_free sobre un trabajo que
todavia corre lo cancela (se descarta al terminar).

- `FwJob fw_path_request(FwGrid grid, int32_t fc, int32_t fr, int32_t tc, int32_t tr, const char *walkable, FwBool diagonal)` · [ej. 77](../examples/77_multitud)
- `FwBool fw_job_done(FwJob job)` · [ej. 77](../examples/77_multitud)
- `void fw_job_wait(FwJob job)` — espera (o lo hace ahora)
- `int32_t fw_job_path_length(FwJob job)` — -1 si no termino; 0 sin camino · [ej. 77](../examples/77_multitud)
- `int32_t fw_job_path_col(FwJob job, int32_t step)` — -1 fuera de rango · [ej. 77](../examples/77_multitud)
- `int32_t fw_job_path_row(FwJob job, int32_t step)` · [ej. 77](../examples/77_multitud)
- `float fw_job_path_cost(FwJob job)`
- `void fw_job_free(FwJob job)` · [ej. 77](../examples/77_multitud)
- `int32_t fw_jobs_pending(void)` — en cola o corriendo · [ej. 77](../examples/77_multitud)
- `void fw_jobs_wait_all(void)`
- `void fw_jobs_set_threads(int32_t count)` · [ej. 77](../examples/77_multitud)
- `int32_t fw_jobs_threads(void)` — los que hay ahora · [ej. 77](../examples/77_multitud)


---

## fw_access.h - Accesibilidad: daltonismo, letra mas grande, menos temblor

y menos destellos. Opciones del jugador que el motor aplica solo.


```c
fw_init("Juego", 640, 360, FW_INIT_SHADERS);           // el filtro usa un shader
fw_access_set_colorblind(FW_COLORBLIND_DEUTAN, 1);      // corrige los colores
fw_access_set_text_scale(1.5f);                         // toda fuente cargada, 50% mas grande
fw_access_set_shake(0);                                 // sin temblores de camara
fw_access_set_flashes(0.3f);                            // destellos y golpes de pantalla suaves
```

Daltonismo: el filtro va sobre todo el frame (interfaz incluida). Corregir
corre los colores que esa persona confunde hacia los que si distingue;
simular (fw_access_simulate_colorblind) muestra como lo ve, para que quien
hace el juego revise que nada importante dependa solo del color. Sin
FW_INIT_SHADERS o sin una GPU que acepte el shader no hace nada.

Letra: las fuentes de fw_font_load (y las que ya estaban cargadas) se
agrandan; fw_text_width y fw_text_height ya dan las medidas nuevas, asi
que la interfaz que mide antes de dibujar se acomoda sola. La letra de
depuracion no cambia.

Temblor: multiplica fw_camera_shake. Destellos: multiplica fw_post_flash
(tambien los "flash" de las escenas) y los golpes de fw_effects_pulse.
fw_options guarda todo esto y lo pone en su pestana "Accesibilidad".

- `FW_COLORBLIND_NONE = 0`
- `FW_COLORBLIND_PROTAN = 1` — no ve bien el rojo
- `FW_COLORBLIND_DEUTAN = 2` — no ve bien el verde (el mas comun)
- `FW_COLORBLIND_TRITAN = 3` — no ve bien el azul
- `void fw_access_set_colorblind(int32_t type, float strength)` — corregir; 0..1 · [ej. 78](../examples/78_accesibilidad)
- `void fw_access_simulate_colorblind(int32_t type)` — ver como lo ve · [ej. 78](../examples/78_accesibilidad)
- `int32_t fw_access_colorblind(void)`
- `FwBool fw_access_simulating(void)`
- `void fw_access_set_text_scale(float scale)` — 1 = normal (de 0.5 a 3) · [ej. 78](../examples/78_accesibilidad)
- `float fw_access_text_scale(void)`
- `void fw_access_set_shake(float amount)` — 0 = sin temblor, 1 = normal · [ej. 78](../examples/78_accesibilidad)
- `float fw_access_shake(void)`
- `void fw_access_set_flashes(float amount)` — 0 = sin destellos, 1 = normal · [ej. 78](../examples/78_accesibilidad)
- `float fw_access_flashes(void)`
- `void fw_access_reset(void)` — todo normal


---

## fw_subtitles.h - Subtitulos y carteles de sonidos.

Lo que se dice y lo que suena, escrito abajo de la pantalla, con fondo
para que se lea sobre cualquier cosa:


```c
fw_subtitle_show("Rey", "Nadie sale de la cripta.", 0);   // 0 = dura segun lo largo
fw_sound_set_caption(pasos, "[pasos]");                   // cada vez que suena...
fw_subtitles_set_captions(true);                          // ...se escribe (si el jugador quiere)
```

Los carteles de sonidos dicen de que lado vienen: "< [pasos]" si suena a
la izquierda (fw_sound_play_at o con paneo), "[pasos] >" a la derecha. Si
el mismo cartel ya esta, se renueva en vez de repetirse.

Se dibujan solos al final del frame, encima de todo (despues de fw_post),
o donde el juego llame a fw_subtitles_draw. Con una fuente propia
(fw_subtitles_set_font) siguen el tamano de letra de fw_access; los
renglones largos se cortan entre palabras. fw_options guarda si se ven.

- `void fw_subtitle_show(const char *speaker, const char *text, float seconds)` · [ej. 78](../examples/78_accesibilidad)
- `void fw_subtitle_clear(void)`
- `void fw_subtitles_set_enabled(FwBool on)` — los dialogos (si, al empezar) · [ej. 78](../examples/78_accesibilidad)
- `FwBool fw_subtitles_enabled(void)`
- `void fw_sound_set_caption(FwSound sound, const char *text)` — "" = ninguno · [ej. 78](../examples/78_accesibilidad)
- `void fw_subtitles_set_captions(FwBool on)` — los sonidos (no, al empezar) · [ej. 78](../examples/78_accesibilidad)
- `FwBool fw_subtitles_captions(void)`
- `void fw_subtitles_set_font(FwFont font)` — 0 = letra de depuracion · [ej. 78](../examples/78_accesibilidad)
- `void fw_subtitles_set_colors(FwColor text, FwColor speaker, FwColor background)`
- `void fw_subtitles_set_margin(float bottom)` — pixeles desde abajo (12)
- `void fw_subtitles_draw(void)`
- `int32_t fw_subtitles_count(void)` — renglones a la vista
- `const char *fw_subtitles_line(int32_t index)` — como se ve ("Rey: ...")


---

## fw_score.h - Musica adaptativa: capas que suben y bajan con el juego, y

cambios que caen justo en el compas.

Una pieza en capas (bajo, percusion, cuerdas, coro...) que suenan siempre
juntas; el juego decide cuales se oyen. Con la "intensidad" alcanza con
un numero de 0 a 1 (por ejemplo, cuantos enemigos te vieron):


```c
fw_score_add_layer("bajo", "musica/bajo.ogg");          // o fw_score_add_sound
fw_score_add_layer("tambores", "musica/tambores.ogg");
fw_score_add_layer("coro", "musica/coro.ogg");
fw_score_layer_range("bajo", -1, 0);                    // siempre
fw_score_layer_range("tambores", 0.2f, 0.5f);           // entra de 0.2 a 0.5
fw_score_layer_range("coro", 0.6f, 1);
fw_score_set_tempo(100, 4);                             // 100 pulsos, compas de 4
fw_score_play(2);                                       // todas juntas, en 2 s
...
fw_score_set_intensity(peligro, 1.5f);                  // las capas se acomodan en 1.5 s
if (jefe_aparece) fw_score_stinger(golpe_de_orquesta);  // suena en el proximo compas
if (fw_score_on_beat()) latir_antorchas();              // el juego sigue el ritmo
```

Las capas tienen que durar lo mismo (y mejor, compases enteros). Arrancan
en el mismo instante y no se desfasan. Con el tempo, fw_score_on_beat y
fw_score_on_bar dicen el frame en que empieza un pulso o un compas, y
fw_score_set_layer_on_bar deja un cambio para el proximo compas. Al
grabar o repetir una partida el pulso sale del reloj del juego (no del
audio), asi la repeticion da exactamente lo mismo. El volumen sigue el
grupo FW_AUDIO_MUSIC.

- `int32_t fw_score_add_layer(const char *name, const char *path)` — indice; -1 error
- `int32_t fw_score_add_sound(const char *name, FwSound sound)` — sonido hecho · [ej. 79](../examples/79_musica_adaptativa)
- `void fw_score_clear(void)`
- `int32_t fw_score_layer_count(void)`
- `void fw_score_play(float fade_in_seconds)` · [ej. 79](../examples/79_musica_adaptativa)
- `void fw_score_stop(float fade_out_seconds)`
- `void fw_score_pause(FwBool paused)` · [ej. 79](../examples/79_musica_adaptativa)
- `FwBool fw_score_playing(void)`
- `void fw_score_set_layer(const char *name, float volume, float seconds)`
- `void fw_score_set_layer_on_bar(const char *name, float volume, float seconds)`
- `float fw_score_layer(const char *name)` — volumen de ahora · [ej. 79](../examples/79_musica_adaptativa)
- `void fw_score_layer_range(const char *name, float from, float to)` — to <= from: siempre · [ej. 79](../examples/79_musica_adaptativa)
- `void fw_score_set_intensity(float intensity, float seconds)` · [ej. 79](../examples/79_musica_adaptativa)
- `float fw_score_intensity(void)`
- `void fw_score_set_tempo(float bpm, int32_t beats_per_bar)` · [ej. 79](../examples/79_musica_adaptativa)
- `double fw_score_position(void)` — segundos
- `FwBool fw_score_on_beat(void)` — en este frame empezo un pulso · [ej. 79](../examples/79_musica_adaptativa)
- `FwBool fw_score_on_bar(void)` — ...y un compas · [ej. 79](../examples/79_musica_adaptativa)
- `int32_t fw_score_beat_in_bar(void)` — 0 .. pulsos-1 · [ej. 79](../examples/79_musica_adaptativa)
- `int64_t fw_score_beats(void)` — pulsos desde que arranco
- `void fw_score_stinger(FwSound sound)` — suena al empezar el proximo compas · [ej. 79](../examples/79_musica_adaptativa)


---

## fw_rollback.h - Red con rollback (al estilo GGPO): juegos de accion y de

pelea en red sin esperar al otro.

Cada maquina simula la partida entera con los botones de todos. Lo mio se
usa ya; lo del otro todavia no llego, asi que se adivina (los mismos
botones que la ultima vez). Cuando llega y era otra cosa, el motor vuelve
al frame equivocado y lo simula de nuevo hasta el presente, en el mismo
cuadro: el jugador no ve la espera, a lo sumo un salto chico.

Para poder volver, el estado de la simulacion vive en el motor: una lista
de enteros (fw_rollback_set / fw_rollback_get). Posiciones, vidas, golpes
y el azar (fw_rollback_random) van ahi, y el juego dibuja leyendo de ahi.


```c
fw_rollback_start(2, 2, 64);                // 2 jugadores, 2 frames de demora, 64 enteros
while (fw_frame()) {
    fw_rollback_set_input(fw_rollback_me(), mis_botones());
    while (fw_rollback_next_frame()) {      // 0, 1 o varios (al corregir)
        for (int j = 0; j < 2; j++) mover(j, fw_rollback_input(j));
        ...fw_rollback_get / fw_rollback_set...
        if (!fw_rollback_resimulating()) sonar_golpes();   // sonidos una sola vez
    }
    dibujar();                               // con fw_rollback_get
}
```

En red, como fw_lockstep: el servidor llama a fw_rollback_start con los
clientes ya conectados y cada cliente arranca solo al recibir el aviso.
Sin red, todos los jugadores son de esta maquina, y fw_rollback_set_lag
hace como si los botones de uno llegaran tarde (para probar y mostrar).
Botones: un entero por jugador y frame (bits). Corre a 60 frames por
segundo (fw_rollback_set_rate). Si el otro se atrasa mas de 8 frames, se
espera (fw_rollback_waiting). Cada tanto se comparan resumenes del estado
y fw_rollback_desync_frame avisa si dos maquinas no dan lo mismo.

- `FW_ROLLBACK_MAX_PLAYERS = 4`
- `FW_ROLLBACK_MAX_AHEAD = 8`
- `FwBool fw_rollback_start(int32_t players, int32_t input_delay, int32_t state_size)` · [ej. 81](../examples/81_rollback)
- `void fw_rollback_stop(void)` · [ej. 81](../examples/81_rollback)
- `FwBool fw_rollback_running(void)` · [ej. 81](../examples/81_rollback)
- `int32_t fw_rollback_players(void)`
- `int32_t fw_rollback_me(void)` — mi jugador (servidor y sin red: 0) · [ej. 81](../examples/81_rollback)
- `void fw_rollback_set_rate(int32_t fps)` — 60; 0 = uno por cada fw_frame
- `void fw_rollback_set_lag(int32_t player, int32_t frames)` — sin red: simular demora · [ej. 81](../examples/81_rollback)
- `void fw_rollback_set_input(int32_t player, int32_t buttons)` · [ej. 81](../examples/81_rollback)
- `FwBool fw_rollback_next_frame(void)` · [ej. 81](../examples/81_rollback)
- `int32_t fw_rollback_frame(void)` — el frame que se esta simulando · [ej. 81](../examples/81_rollback)
- `int32_t fw_rollback_input(int32_t player)` — sus botones en ese frame · [ej. 81](../examples/81_rollback)
- `FwBool fw_rollback_input_guessed(int32_t player)`
- `FwBool fw_rollback_resimulating(void)` — se esta corrigiendo el pasado · [ej. 81](../examples/81_rollback)
- `void fw_rollback_set(int32_t index, int32_t value)` · [ej. 81](../examples/81_rollback)
- `int32_t fw_rollback_get(int32_t index)` · [ej. 81](../examples/81_rollback)
- `int32_t fw_rollback_random(int32_t max)` — 0..max-1, igual en todas las maquinas · [ej. 81](../examples/81_rollback)
- `int32_t fw_rollback_rollbacks(void)` — correcciones desde que arranco · [ej. 81](../examples/81_rollback)
- `int32_t fw_rollback_last_depth(void)` — frames rehechos en la ultima · [ej. 81](../examples/81_rollback)
- `int32_t fw_rollback_confirmed_frame(void)` — hasta aca no hay nada adivinado · [ej. 81](../examples/81_rollback)
- `FwBool fw_rollback_waiting(void)` · [ej. 81](../examples/81_rollback)
- `int32_t fw_rollback_desync_frame(void)` — -1 si van iguales
- `FwBool fw_rollback_player_left(int32_t player)`


---

## fw_prompt.h - Iconos de botones: "Apreta [A] para saltar" con el boton que

corresponde al mando que se esta usando.

El motor se fija con que se jugo por ultima vez (teclado y mouse, o un
mando) y de que familia es el mando (Xbox, PlayStation, Nintendo). Los
carteles muestran la tecla o el boton asignado a cada accion (fw_action)
y cambian solos al agarrar el mando o volver al teclado:


```c
fw_action_bind_key("saltar", FW_KEY_SPACE);
fw_action_bind_pad("saltar", FW_PAD_A);
...
fw_prompt_text("{saltar} Saltar   {atacar} Atacar", 8, 160, FW_WHITE);
fw_prompt_draw("saltar", x, y, 12);      // solo el icono; devuelve el ancho
if (fw_input_device_changed()) ...      // por si el juego quiere avisar
```

Los iconos se dibujan con figuras (no hacen falta imagenes): teclas con
su nombre, el mouse con el boton marcado, y en los mandos los colores y
simbolos de cada familia (A verde en Xbox, cruz celeste en PlayStation,
B abajo en Nintendo). Los botones del mando van por posicion: FW_PAD_A es
el de abajo en todos. fw_prompt_set_pad_style fuerza una familia y
fw_prompt_set_device fuerza teclado o mando (opciones del juego).

- `FW_DEVICE_AUTO = -1`
- `FW_DEVICE_KEYBOARD = 0`
- `FW_DEVICE_PAD = 1`
- `FW_PAD_STYLE_AUTO = -1`
- `FW_PAD_STYLE_GENERIC = 0`
- `FW_PAD_STYLE_XBOX = 1`
- `FW_PAD_STYLE_PLAYSTATION = 2`
- `FW_PAD_STYLE_NINTENDO = 3`
- `int32_t fw_input_device(void)` — FW_DEVICE_KEYBOARD o FW_DEVICE_PAD
- `FwBool fw_input_device_changed(void)` — cambio en este frame · [ej. 82](../examples/82_iconos_mando)
- `int32_t fw_input_last_pad(void)` — el ultimo mando que se toco
- `int32_t fw_pad_style(int32_t pad)` — FW_PAD_STYLE_* segun el mando
- `void fw_prompt_set_device(int32_t device)` — FW_DEVICE_AUTO · [ej. 82](../examples/82_iconos_mando)
- `void fw_prompt_set_pad_style(int32_t style)` — FW_PAD_STYLE_AUTO · [ej. 82](../examples/82_iconos_mando)
- `int32_t fw_prompt_device(void)` — el que se muestra · [ej. 82](../examples/82_iconos_mando)
- `int32_t fw_prompt_pad_style(void)` · [ej. 82](../examples/82_iconos_mando)
- `void fw_prompt_set_font(FwFont font)` — letras de los iconos y textos
- `const char *fw_prompt_label(const char *action)` — "Espacio", "A", "Cruz" · [ej. 82](../examples/82_iconos_mando)
- `float fw_prompt_draw(const char *action, float x, float y, float size)` · [ej. 82](../examples/82_iconos_mando)
- `float fw_prompt_draw_key(int32_t key, float x, float y, float size)`
- `float fw_prompt_draw_pad_button(int32_t button, float x, float y, float size)`
- `float fw_prompt_text(const char *text, float x, float y, FwColor color)` — "{accion}" · [ej. 82](../examples/82_iconos_mando)
- `float fw_prompt_text_width(const char *text)`


---

## fw_speech.h - Lectura en voz alta con la voz del sistema (en Windows, las

voces de SAPI que trae Windows; no hacen falta archivos).

Para quien no ve bien la pantalla: con fw_speech_set_enabled el motor lee
solo lo importante, sin que el juego haga nada mas:

```c
- el control elegido con teclado o mando en fw_ui ("Jugar, boton",
  "Musica, 80", "Subtitulos, marcado"),
- los subtitulos (fw_subtitle_show) y los dialogos (fw_dialog), con
  sus opciones.
```

fw_speech_set_auto elige cuales. Ademas el juego puede decir lo que
quiera con fw_speech_say (en cola) o fw_speech_say_now (corta lo anterior).


```c
fw_speech_set_language("es");           // una voz en castellano, si hay
fw_speech_set_enabled(1);               // o desde fw_options (Accesibilidad)
fw_speech_say_now("Nivel 2: las catacumbas");
```

Habla de fondo: el juego no se frena. Al repetir una partida grabada no
habla (pruebas), pero fw_speech_last dice que hubiera dicho. Sin voz del
sistema todo sigue andando en silencio (fw_speech_available).

- `FW_SPEECH_UI = 1`
- `FW_SPEECH_SUBTITLES = 2`
- `FW_SPEECH_DIALOG = 4`
- `FW_SPEECH_ALL = 7`
- `FwBool fw_speech_available(void)`
- `void fw_speech_set_enabled(FwBool enabled)` — lectura automatica (no) · [ej. 83](../examples/83_voz)
- `FwBool fw_speech_enabled(void)` · [ej. 83](../examples/83_voz)
- `void fw_speech_set_auto(int32_t what)` — FW_SPEECH_* (todo)
- `int32_t fw_speech_auto(void)`
- `void fw_speech_say(const char *text)` — despues de lo que esta diciendo
- `void fw_speech_say_now(const char *text)` — corta lo anterior · [ej. 83](../examples/83_voz)
- `void fw_speech_stop(void)`
- `FwBool fw_speech_speaking(void)`
- `const char *fw_speech_last(void)` — lo ultimo que dijo · [ej. 83](../examples/83_voz)
- `void fw_speech_set_rate(int32_t rate)` — -10 lento .. 10 rapido (0)
- `void fw_speech_set_volume(float volume)` — 0..1 (1)
- `int32_t fw_speech_voice_count(void)`
- `const char *fw_speech_voice_name(int32_t index)`
- `const char *fw_speech_voice_language(int32_t index)` — "es", "en"...
- `FwBool fw_speech_set_voice(int32_t index)`
- `FwBool fw_speech_set_language(const char *code)` — la primera voz de ese idioma · [ej. 83](../examples/83_voz)
- `int32_t fw_speech_voice(void)` — -1 = la del sistema


---

## fw_blackbox.h - Caja negra: cuando el juego se cae o se cuelga, deja un

informe para encontrar el error.

Con FW_INIT_BLACKBOX el motor graba la partida desde el principio (solo
la entrada: pesa poco, unos 4 MB por hora) y vigila. Si el programa se
cae (acceso invalido a memoria, division por cero, abort) o deja de
terminar frames por un rato, escribe en la carpeta de la caja negra:

```c
informe.txt  motivo, frame, la pila de llamadas (con el comando de
             addr2line para ver archivo y linea), el ultimo error, los
             ultimos mensajes del log y las notas del juego
partida.rec  la partida entera: FW_REPLAY=partida.rec la repite igual,
             hasta el momento del problema

fw_init("Mi juego", 960, 540, FW_INIT_BLACKBOX);
if (fw_blackbox_pending())               // la vez anterior termino mal
    mostrar(fw_blackbox_pending_text()), fw_blackbox_dismiss();
fw_blackbox_note("nivel", "catacumbas 2");
if (tecla_informar) fw_blackbox_report("el jugador aviso un problema");
```

La carpeta es "cajanegra" en la carpeta de trabajo (fw_blackbox_set_folder
la cambia). Repitiendo una partida no se graba otra ni hay informe pendiente.
Las pilas y la vigilancia estan en Windows; en otros sistemas el informe
sale sin pila.

Las caidas de C las atrapa el motor. En Python y Pascal los errores los
atrapa el lenguaje: envolver el juego en try y llamar a fw_blackbox_report
con el texto del error (los ejemplos muestran como).

- `FwBool fw_blackbox_start(void)` — sin FW_INIT_BLACKBOX: graba desde aca
- `void fw_blackbox_stop(void)`
- `FwBool fw_blackbox_running(void)` · [ej. 84](../examples/84_caja_negra)
- `void fw_blackbox_set_folder(const char *folder)`
- `const char *fw_blackbox_folder(void)`
- `void fw_blackbox_set_hang_seconds(float seconds)` — 10; 0 = no vigilar · [ej. 84](../examples/84_caja_negra)
- `void fw_blackbox_note(const char *key, const char *value)` — va al informe · [ej. 84](../examples/84_caja_negra)
- `FwBool fw_blackbox_report(const char *reason)` — informe ya mismo · [ej. 84](../examples/84_caja_negra)
- `FwBool fw_blackbox_pending(void)` — hay un informe de la vez anterior · [ej. 84](../examples/84_caja_negra)
- `const char *fw_blackbox_pending_text(void)` · [ej. 84](../examples/84_caja_negra)
- `void fw_blackbox_dismiss(void)` — visto: pasa a informe_visto.txt · [ej. 84](../examples/84_caja_negra)


---

## fw_console.h - Consola de comandos y variables ajustables en vivo.

Con la tecla de arriba a la izquierda (la de º o `, FW_KEY_GRAVE) se abre
una consola arriba de la pantalla. Mientras esta abierta el juego no ve el
teclado. Se escribe un comando y Enter:


```c
velocidad 2        cambia una variable (fw_cvar_add)
velocidad          muestra cuanto vale y para que sirve
dar espada 3       un comando del juego (fw_console_add_command)
ayuda  vars  limpiar  tiempo 0.5  depurar  eco hola  salir   (del motor)
```

Flechas arriba/abajo: comandos anteriores. Tab: completa. Re Pag / Av Pag
o la ruedita: mirar lo de antes. Esc: cerrar. Los avisos y errores del
motor tambien aparecen aca.

Los comandos del juego se leen despues de fw_frame, sin funciones de
vuelta (igual desde C, Python y Pascal):


```c
fw_console_add_command("dar", "dar <cosa> [cantidad]");
while (fw_console_next()) {
    if (!strcmp(fw_console_command(), "dar"))
        dar(fw_console_arg(1), (int)fw_console_arg_number(2, 1));
}
```

Las variables: numeros con minimo y maximo, o texto. Con fw_cvar_set_file
se guardan solas cuando cambian y se cargan al agregarlas. Repitiendo una
partida no se carga ni se guarda el archivo (la repeticion da siempre lo
mismo); lo escrito en la consola si se graba y se repite.

- `void fw_console_set_key(int32_t key)` — FW_KEY_GRAVE; 0 = sin tecla
- `void fw_console_set_open(FwBool open)`
- `FwBool fw_console_is_open(void)`
- `void fw_console_print(const char *text)` · [ej. 85](../examples/85_consola)
- `void fw_console_clear(void)`
- `int32_t fw_console_line_count(void)`
- `const char *fw_console_line(int32_t index)` — 0 = la mas vieja
- `void fw_console_run(const char *line)` — como si se escribiera
- `FwBool fw_console_add_command(const char *name, const char *help)` · [ej. 85](../examples/85_consola)
- `FwBool fw_console_next(void)` — hay otro comando para leer · [ej. 85](../examples/85_consola)
- `const char *fw_console_command(void)` — su nombre (= arg 0) · [ej. 85](../examples/85_consola)
- `int32_t fw_console_arg_count(void)` — contando el nombre · [ej. 85](../examples/85_consola)
- `const char *fw_console_arg(int32_t index)` — "" si no hay · [ej. 85](../examples/85_consola)
- `float fw_console_arg_number(int32_t index, float fallback)` · [ej. 85](../examples/85_consola)
- `FwBool fw_cvar_add(const char *name, float value, float min, float max, const char *help)` · [ej. 85](../examples/85_consola)
- `FwBool fw_cvar_add_text(const char *name, const char *value, const char *help)` · [ej. 85](../examples/85_consola)
- `float fw_cvar_get(const char *name)` · [ej. 85](../examples/85_consola)
- `const char *fw_cvar_get_text(const char *name)` · [ej. 85](../examples/85_consola)
- `void fw_cvar_set(const char *name, float value)` — recorta a min..max
- `void fw_cvar_set_text(const char *name, const char *value)`
- `FwBool fw_cvar_changed(const char *name)` — cambio en este frame
- `void fw_cvar_reset(const char *name)` — al valor con que se agrego
- `FwBool fw_cvar_set_file(const char *path)` — carga lo que haya; guarda al cambiar · [ej. 85](../examples/85_consola)


---

## fw_rewind.h - Rebobinar el tiempo: volver unos segundos atras y ver de

nuevo la jugada.

El juego guarda su estado en una fila de numeros por frame; el motor
guarda los ultimos segundos (y el azar de fw_random, para que lo que
pase despues de volver sea igual o distinto segun lo que haga el
jugador, nunca al azar). Para volver, se piden los numeros de antes.


```c
fw_rewind_start(5, 3);                       // 5 segundos, 3 numeros
while (fw_frame()) {
    if (fw_is_key_down(FW_KEY_R)) {
        if (fw_rewind_back(2))              // el doble de rapido
            x = fw_rewind_get(0), y = fw_rewind_get(1), vida = fw_rewind_get(2);
    } else {
        mover();
        fw_rewind_set(0, x); fw_rewind_set(1, y); fw_rewind_set(2, vida);
        fw_rewind_record();                  // despues de volver, el futuro se borra
    }
}
```

Ver de nuevo: fw_rewind_back(180) y despues fw_rewind_forward(1) cada
frame hasta fw_rewind_at_end. Para rastros y fantasmas, fw_rewind_peek
lee un frame de antes sin moverse. Lo que no este en los numeros
(particulas, sonidos) no vuelve: el juego decide que guardar.

- `FwBool fw_rewind_start(float seconds, int32_t values)` — a 60 frames por segundo · [ej. 86](../examples/86_rebobinar)
- `void fw_rewind_stop(void)`
- `FwBool fw_rewind_running(void)`
- `void fw_rewind_clear(void)` — olvida lo guardado
- `void fw_rewind_set(int32_t index, double value)` · [ej. 86](../examples/86_rebobinar)
- `double fw_rewind_get(int32_t index)` · [ej. 86](../examples/86_rebobinar)
- `void fw_rewind_record(void)` — guarda la fila (y el azar) · [ej. 86](../examples/86_rebobinar)
- `int32_t fw_rewind_back(int32_t frames)` — cuantos volvio (0 = no hay mas) · [ej. 86](../examples/86_rebobinar)
- `int32_t fw_rewind_forward(int32_t frames)` — hacia el presente · [ej. 86](../examples/86_rebobinar)
- `FwBool fw_rewind_at_end(void)` — en el ultimo guardado · [ej. 86](../examples/86_rebobinar)
- `double fw_rewind_peek(int32_t frames_ago, int32_t index)` · [ej. 86](../examples/86_rebobinar)
- `int32_t fw_rewind_count(void)` — frames guardados
- `int32_t fw_rewind_position(void)` — 0 = el mas viejo; -1 = ninguno
- `float fw_rewind_seconds(void)` — cuanto se puede volver desde aca · [ej. 86](../examples/86_rebobinar)


---

## fw_wake.h - Que piensen los que estan cerca: con 300 enemigos en un mapa

grande, solo los que estan cerca del jugador hacen todo cada frame.

Cada cosa es un numero propio (id >= 0) con un lugar. Segun la distancia
al jugador queda en uno de tres estados:

```c
FW_WAKE_AWAKE   (mas cerca que near): piensa en todos los frames;
FW_WAKE_DROWSY  (entre near y far): piensa de a ratos, un frame de cada
                'interval' (4 por defecto), repartidos para que no
                piensen todos en el mismo frame;
FW_WAKE_ASLEEP  (mas lejos que far): no piensa; queda quieto donde esta.

FwWake despertar = fw_wake_create(400, 900);      // en pixeles
fw_wake_set_always(despertar, jefe, FW_TRUE);     // un cazador: siempre piensa
...en cada frame:
fw_wake_update(despertar, heroe_x, heroe_y, fw_delta());
for (i = 0; i < n; i++) {
    if (!fw_wake_thinks(despertar, i)) continue;
    pensar(i, fw_wake_dt(despertar, i));           // el tiempo desde la ultima vez
    fw_wake_set(despertar, i, x[i], y[i]);
}
```

fw_wake_dt junta el tiempo de los frames en que no penso: el que piensa
de a ratos camina lo mismo, en pasos mas largos. Para salirse cerca de los
limites hay un margen (10 %): no cambia de estado en cada frame.
fw_wake_alert lo despierta del todo unos segundos aunque este lejos (lo
llamaron, oyo un grito, viene persiguiendo). fw_wake_add_focus suma otro
punto que despierta (otro jugador, un ruido) solo para el proximo update.

- `FW_WAKE_ASLEEP = 0`
- `FW_WAKE_DROWSY = 1`
- `FW_WAKE_AWAKE = 2`
- `FwWake fw_wake_create(float near_distance, float far_distance)` · [ej. 89](../examples/89_mazmorra_viva)
- `void fw_wake_free(FwWake wake)` · [ej. 89](../examples/89_mazmorra_viva)
- `void fw_wake_set_distances(FwWake wake, float near_distance, float far_distance)`
- `void fw_wake_set_interval(FwWake wake, int32_t frames)` — 1..60, 4 por defecto
- `void fw_wake_set(FwWake wake, int32_t id, float x, float y)` — agrega o mueve · [ej. 89](../examples/89_mazmorra_viva)
- `void fw_wake_remove(FwWake wake, int32_t id)`
- `void fw_wake_clear(FwWake wake)` · [ej. 89](../examples/89_mazmorra_viva)
- `void fw_wake_set_always(FwWake wake, int32_t id, FwBool always)` · [ej. 89](../examples/89_mazmorra_viva)
- `void fw_wake_alert(FwWake wake, int32_t id, float seconds)` · [ej. 89](../examples/89_mazmorra_viva)
- `void fw_wake_add_focus(FwWake wake, float x, float y)` — solo el proximo update
- `void fw_wake_update(FwWake wake, float x, float y, float dt)` · [ej. 89](../examples/89_mazmorra_viva)
- `FwBool fw_wake_thinks(FwWake wake, int32_t id)` — en este frame · [ej. 89](../examples/89_mazmorra_viva)
- `float fw_wake_dt(FwWake wake, int32_t id)` — tiempo a simular si piensa · [ej. 89](../examples/89_mazmorra_viva)
- `int32_t fw_wake_level(FwWake wake, int32_t id)` — FW_WAKE_*; -1 si no esta · [ej. 89](../examples/89_mazmorra_viva)
- `FwBool fw_wake_changed(FwWake wake, int32_t id)` — cambio en el ultimo update
- `int32_t fw_wake_count(FwWake wake, int32_t level)` — cuantos hay en ese estado · [ej. 89](../examples/89_mazmorra_viva)
- `void fw_wake_draw_debug(FwWake wake)` — circulos y puntos, con camara · [ej. 89](../examples/89_mazmorra_viva)


---

## fw_stance.h - Posturas: de pie, agachado, nadando, trepando.

Un juego de casillas decide como se mueve cada uno segun DONDE esta: en
agua honda se nada, en una enredadera o una pared de roca se trepa, y uno
puede agacharse donde esta parado. Cada postura dice que tan rapido se va,
cuanto aguante gasta por segundo y QUE SE PUEDE HACER: nadando o trepando
no se usa un arma de dos manos ni un arco, si una daga o magia.


```c
FwStance reglas = fw_stance_create();             // con valores de siempre
fw_stance_set_terrain(reglas, "~", FW_STANCE_SWIM);  // agua honda
fw_stance_set_terrain(reglas, "%", FW_STANCE_CLIMB); // enredadera
fw_stance_set_cover(reglas, "=");                    // murete: tapa al agachado
int32_t postura = fw_stance_at(reglas, mapa, col, fila, agachado);
velocidad *= fw_stance_speed(reglas, postura);
if (fw_stance_allows(reglas, postura, FW_CAN_TWO_HANDS)) ... golpe con el mandoble
if (fw_stance_covered(reglas, mapa, col, fila, col_tirador, fila_tirador, agachado))
    ... la flecha pega en el murete
```

Valores de siempre (se cambian con fw_stance_set_*):

```c
de pie      velocidad 1     aguante 0   todo
agachado    velocidad 0.5   aguante 0   una mano, arco, magia, bloquear
nadando     velocidad 0.45  aguante 8   una mano, magia
trepando    velocidad 0.35  aguante 6   una mano, magia
```

Lo que puede hacer cada postura es una suma de FW_CAN_*; los bits de
FW_CAN_USER en adelante son del juego.

FACILIDAD DEL TERRENO: cada letra tiene una facilidad (1 = normal). El agua
salada sostiene mas que la dulce (1.3), el cieno es espeso (0.6), una ladera
de roca se trepa mejor que una enredadera (1.6) y una pared lisa peor (0.5);
el barro tambien frena al que camina. Lo que es mas dificil que lo normal
frena aunque uno no lleve nada; lo facil cansa menos.

CARGA: lo que uno lleva encima (en kilos, o en la unidad del juego) pesa, y
no es todo o nada. Cada postura tiene una carga maxima (por la facilidad del
terreno) y un margen:

```c
FW_LOAD_EASY      hasta la maxima: comodo
FW_LOAD_STRAIN    hasta maxima * margen: se puede, pero a la mitad de
                  velocidad y con el doble de cansancio (nadando asi, al
                  acabarse el aguante uno se hunde: eso lo decide el juego)
FW_LOAD_TOO_MUCH  mas: no se puede (con placas no se nada)
```

Y el peso frena y cansa, mas en el agua que en el piso:

```c
velocidad = postura * min(facilidad, 1) * (1 - carga * freno / facilidad)
            (* 0.5 con esfuerzo; nunca menos de 0.15 de la postura)
aguante   = (postura + carga * cansancio) / facilidad   (* 2 con esfuerzo)
             carga maxima  margen  freno por kilo  cansancio por kilo
de pie      sin limite             0.008           0
agachado    sin limite             0.012           0
nadando     8             1.6      0.05            0.6
trepando    20            1.6      0.025           0.3

float facil = fw_stance_ease_at(reglas, mapa, col, fila);
if (fw_stance_load_level(reglas, postura, kilos, facil) == FW_LOAD_TOO_MUCH) ... no entra
velocidad *= fw_stance_speed_loaded(reglas, postura, kilos, facil);
```

- `FW_STANCE_STAND = 0`
- `FW_STANCE_CROUCH = 1`
- `FW_STANCE_SWIM = 2`
- `FW_STANCE_CLIMB = 3`
- `FW_STANCE_COUNT = 4`
- `FW_CAN_ONE_HAND = 1` — golpear con un arma de una mano (daga, espada corta)
- `FW_CAN_TWO_HANDS = 2` — golpear con un arma de dos manos
- `FW_CAN_BOW = 4` — tirar con arco
- `FW_CAN_CAST = 8` — hacer magia
- `FW_CAN_BLOCK = 16` — ponerse en guardia
- `FW_CAN_ROLL = 32` — rodar o esquivar
- `FW_CAN_USER = 256` — del juego: FW_CAN_USER, FW_CAN_USER * 2, ...
- `FW_CAN_ALL = (-1)`
- `FW_LOAD_EASY = 0` — comodo
- `FW_LOAD_STRAIN = 1` — se puede, con esfuerzo
- `FW_LOAD_TOO_MUCH = 2` — no se puede
- `FwStance fw_stance_create(void)` · [ej. 93](../examples/93_nadar_trepar_agacharse)
- `void fw_stance_free(FwStance rules)` · [ej. 93](../examples/93_nadar_trepar_agacharse)
- `void fw_stance_set_terrain(FwStance rules, const char *chars, int32_t stance)` · [ej. 93](../examples/93_nadar_trepar_agacharse)
- `int32_t fw_stance_terrain(FwStance rules, int32_t cell)` — -1 si no impone
- `void fw_stance_set_ease(FwStance rules, const char *chars, float ease)` · [ej. 93](../examples/93_nadar_trepar_agacharse)
- `float fw_stance_ease(FwStance rules, int32_t cell)`
- `float fw_stance_ease_at(FwStance rules, FwGrid grid, int32_t col, int32_t row)` · [ej. 93](../examples/93_nadar_trepar_agacharse)
- `void fw_stance_set_cover(FwStance rules, const char *chars)` · [ej. 93](../examples/93_nadar_trepar_agacharse)
- `void fw_stance_set_speed(FwStance rules, int32_t stance, float multiplier)`
- `void fw_stance_set_stamina(FwStance rules, int32_t stance, float per_second)` · [ej. 93](../examples/93_nadar_trepar_agacharse)
- `void fw_stance_set_allowed(FwStance rules, int32_t stance, int32_t can)`
- `float fw_stance_speed(FwStance rules, int32_t stance)`
- `float fw_stance_stamina(FwStance rules, int32_t stance)` — gasto por segundo
- `int32_t fw_stance_allowed(FwStance rules, int32_t stance)`
- `FwBool fw_stance_allows(FwStance rules, int32_t stance, int32_t can)` — todo lo pedido · [ej. 93](../examples/93_nadar_trepar_agacharse)
- `void fw_stance_set_max_load(FwStance rules, int32_t stance, float max_load, float strain)`
- `float fw_stance_max_load(FwStance rules, int32_t stance)`
- `void fw_stance_set_load_effect(FwStance rules, int32_t stance, float slowdown, float stamina)`
- `int32_t fw_stance_load_level(FwStance rules, int32_t stance, float load, float ease)` · [ej. 93](../examples/93_nadar_trepar_agacharse)
- `FwBool fw_stance_can_carry(FwStance rules, int32_t stance, float load, float ease)`
- `float fw_stance_speed_loaded(FwStance rules, int32_t stance, float load, float ease)` · [ej. 93](../examples/93_nadar_trepar_agacharse)
- `float fw_stance_stamina_loaded(FwStance rules, int32_t stance, float load, float ease)` · [ej. 93](../examples/93_nadar_trepar_agacharse)
- `int32_t fw_stance_at(FwStance rules, FwGrid grid, int32_t col, int32_t row, FwBool crouching)` · [ej. 93](../examples/93_nadar_trepar_agacharse)
- `FwBool fw_stance_covered(FwStance rules, FwGrid grid, int32_t col, int32_t row, int32_t from_col, int32_t from_row, FwBool crouching)` · [ej. 93](../examples/93_nadar_trepar_agacharse)


---

## fw_matter.h - Materia: materiales, estados y leyes naturales.

En vez de escribir cada combinacion a mano ("acero + rayo", "cuero +
fuego"), cada MATERIAL tiene unas pocas PROPIEDADES (conduce, inflamable,
se oxida...) y cada COSA (un arma, una armadura, una persona) tiene ESTADOS
entre 0 y 1 (mojado, oxidado, ardiendo, envenenado, confundido...). Las
combinaciones salen solas de cuatro tipos de regla:


```c
REGLA    causa -> estado, por segundo, segun una propiedad
         "agua" -> "wet" 1.5        "wet" -> "rust" 0.03 segun "rusts"
         "poison" -> "poisoned" 0.6 segun "living"
         La causa es algo del ambiente (fw_matter_expose) o un estado de
         la misma cosa. Con ritmo negativo, baja ("water" -> "burning" -5).
         Si la propiedad empieza con '!', cuenta 1 - propiedad
         ("cold" -> "chilled" segun "!insulate": lo que abriga, protege).
BLOQUEO  un estado frena lo que sube otro: aceitado no se oxida, mojado
         no prende fuego (lo que sube se multiplica por 1 - bloqueador).
CAMBIO   un estado cambia una propiedad: el oxido apaga el brillo, mojado
         conduce el doble, la tela mojada pesa el doble.
         valor = base * producto(1 + factor * estado [* propiedad])
SE VA    lo que baja solo por segundo (el aturdimiento pasa rapido).
```

EXPONER es estar en algo (bajo la lluvia, en una nube de veneno): cuenta por
segundo, en cada update. GOLPE es algo de un instante (un rayo, un balde de
agua, un dardo): aplica de una vez lo que esa causa haria en un segundo.

Las reglas usan las propiedades YA cambiadas: aceitado sube "flammable", y
entonces prende mas. Asi, con armadura de acero el rayo electrocuta (y
mojado, peor); el cuero prende y sigue ardiendo pegado al cuerpo; el acero
no arde pero se calienta.


```c
FwMatter leyes = fw_matter_create();
fw_matter_add_nature(leyes);                 // las leyes de base (abajo)
int espada = fw_matter_thing(leyes, "iron");
// cada cuadro:
if (llueve) fw_matter_expose(leyes, espada, "rain", 1);
fw_matter_update(leyes, dt);
float brillo = fw_matter_value(leyes, espada, "shine");   // baja con el oxido
if (fw_matter_rose(leyes, heroe, "burning", 0.5f)) ... "te prendiste fuego"
```

EL MAPA: cada letra puede ser de un material (fw_matter_set_cell) y, al
enganchar el mapa (fw_matter_attach), cada casilla es una cosa mas. Lo que
tiene una casilla alcanza a sus 4 vecinas (fw_matter_add_spread: el fuego
pasa al pasto de al lado; el agua no prende, asi que un rio lo corta), y el
viento empuja: a favor pasa el doble, en contra nada. Una casilla puede
volverse otra letra (fw_matter_add_transform): la enredadera quemada es
ceniza (ya no se trepa) y el puente quemado, agua. El mapa cambia de verdad,
asi que fw_stance y los caminos lo ven. fw_matter_hit_connected pega en
todas las casillas unidas que cumplan algo: el rayo en el rio electriza todo
el rio, pero no el charco de al lado; keep es lo que queda en cada casilla
que pasa (0.8: se debilita con la distancia; 1: llega igual a todas).

INTENSIDAD: todo lo natural tiene intensidad. Exponer y golpear reciben una
(llovizna 0.3, tormenta 1; una antorcha 0.5, un incendio 1), el viento es un
vector (largo 0.5 brisa, 1 fuerte, 2 vendaval) y lo que pasa a las vecinas
es proporcional a cuanto tiene la casilla (un fuego que se apaga contagia
menos).


```c
fw_matter_set_cell(leyes, "\"", "grass");
fw_matter_set_cell(leyes, "~", "water");
fw_matter_add_transform(leyes, "grass", "charred", 0.9f, ",");
fw_matter_attach(leyes, mapa);
fw_matter_hit(leyes, fw_matter_cell(leyes, col, fila), "fire", 1);   // una antorcha
```

GOLPEAR (fw_matter_strike): lo que rompe un golpe sale de los materiales.

```c
FW_STRIKE_CUT    el filo corta lo que es mas blando que el (madera,
                 enredadera, cuero) y casi nada lo mas duro; contra lo
                 duro se mella ("dull": corta peor hasta afilarlo)
FW_STRIKE_BLUNT  el golpe rompe lo quebradizo (vidrio, hueso, hielo,
                 piedra con mucha fuerza); casi no gasta el arma
FW_STRIKE_PIERCE la punta entra en lo blando
```

force es del juego: la fuerza de quien pega por el peso del arma. Suma al
estado "broken" del blanco (en 1 esta roto: con fw_matter_add_transform la
puerta rota es piso). Si "el arma" esta viva (un puno), en vez de mellarse
sangra. El oxido, lo quemado y el frio (en lo fragil) debilitan.

ATRIBUTOS: los estados cambian los atributos de un FwStats (fw_stats.h):

```c
fw_matter_add_stat_effect(leyes, "poisoned", "strength", -0.4f);  // -40 %
fw_matter_apply_stats(leyes, heroe, stats);   // cada cuadro: fuente "matter"
```

Para balancear, todo se puede cargar de un json (fw_matter_load):

```c
{ "materials": { "iron": { "rusts": 0.8, "shine": 0.5 } },
  "rules":   [ { "cause": "wet", "state": "rust", "rate": 0.03, "by": "rusts" } ],
  "blocks":  [ { "blocker": "oiled", "state": "rust" } ],
  "changes": [ { "property": "shine", "state": "rust", "factor": -0.9 } ],
  "fade":    { "shocked": 1 } }
```

Cargar suma; fw_matter_clear borra las reglas (no las cosas) para recargar.

LEYES DE BASE (fw_matter_add_nature), nombres en ingles:

```c
propiedades: density hardness conduct flammable absorb rusts shine noise
             insulate brittle living dries
materiales:  iron steel tempered_steel bronze silver leather cloth wood
             bone stone glass flesh grass vine water
ambiente:    water rain fire cold lightning blood mud oil poison spores
             smoke
remedios:    ground (tirarse al piso: apaga y descarga) sand antidote
             blessing fresh_air rest bandage warmth scrub (lija, piedra)
             y los de siempre: el agua apaga y lava, el fuego seca y
             abriga, casi todo se va solo con el tiempo. La madera no
             descarga: aisla (conduce poco), protege del rayo.
estados:     wet bloody muddy oiled rust hot chilled burning shocked
             stunned poisoned confused bleeding charred (quemado: ya no
             arde) frozen (el agua se congela con frio)
             dull (filo mellado) broken (roto)
el fuego (burning) pasa a las casillas vecinas como "fire"
atributos:   strength dexterity speed magic (el veneno y la sangre
             quitan fuerza; el frio, la confusion y el rayo, destreza;
             aturdido no se mueve; confundido no se concentra)
remedios:    whetstone (afilar) repair (arreglar lo roto)
```

- `FW_STRIKE_CUT = 0` — filo: espada, hacha, daga
- `FW_STRIKE_BLUNT = 1` — contundente: maza, martillo, puno
- `FW_STRIKE_PIERCE = 2` — punta: lanza, flecha, estoque
- `FwMatter fw_matter_create(void)` · [ej. 94](../examples/94_materia)
- `void fw_matter_free(FwMatter matter)` · [ej. 94](../examples/94_materia)
- `void fw_matter_add_nature(FwMatter matter)` · [ej. 94](../examples/94_materia)
- `FwBool fw_matter_load(FwMatter matter, FwData data, const char *path)` — "" = todo
- `void fw_matter_clear(FwMatter matter)` — reglas y materiales; las cosas quedan
- `void fw_matter_set_property(FwMatter matter, const char *material, const char *property, float value)` · [ej. 96](../examples/96_romper)
- `float fw_matter_property(FwMatter matter, const char *material, const char *property)`
- `void fw_matter_add_rule(FwMatter matter, const char *cause, const char *state, float rate, const char *by_property)` — "" = sin propiedad
- `void fw_matter_add_block(FwMatter matter, const char *blocker, const char *state)`
- `void fw_matter_add_change(FwMatter matter, const char *property, const char *state, float factor, const char *by_property)`
- `void fw_matter_set_fade(FwMatter matter, const char *state, float per_second)`
- `int32_t fw_matter_thing(FwMatter matter, const char *material)` — 0 si falla · [ej. 94](../examples/94_materia)
- `void fw_matter_remove(FwMatter matter, int32_t thing)` · [ej. 94](../examples/94_materia)
- `const char *fw_matter_material(FwMatter matter, int32_t thing)` — "" si no esta
- `void fw_matter_expose(FwMatter matter, int32_t thing, const char *cause, float intensity)` — hasta el proximo update · [ej. 94](../examples/94_materia)
- `void fw_matter_hit(FwMatter matter, int32_t thing, const char *cause, float intensity)` — de una vez: rayo, salpicadura · [ej. 94](../examples/94_materia)
- `void fw_matter_update(FwMatter matter, float dt)` · [ej. 94](../examples/94_materia)
- `float fw_matter_state(FwMatter matter, int32_t thing, const char *state)` · [ej. 94](../examples/94_materia)
- `void fw_matter_set_state(FwMatter matter, int32_t thing, const char *state, float value)` — curar, aceitar, mojar a mano · [ej. 94](../examples/94_materia)
- `FwBool fw_matter_rose(FwMatter matter, int32_t thing, const char *state, float level)` · [ej. 94](../examples/94_materia)
- `FwBool fw_matter_fell(FwMatter matter, int32_t thing, const char *state, float level)` · [ej. 94](../examples/94_materia)
- `float fw_matter_value(FwMatter matter, int32_t thing, const char *property)` · [ej. 94](../examples/94_materia)
- `void fw_matter_expose_all(FwMatter matter, const char *cause, float intensity)` — lluvia sobre todo · [ej. 95](../examples/95_fuego_por_casilla)
- `float fw_matter_strike(FwMatter matter, int32_t target, int32_t weapon, float force, int32_t kind)` · [ej. 96](../examples/96_romper)
- `void fw_matter_add_stat_effect(FwMatter matter, const char *state, const char *stat, float percent)`
- `void fw_matter_apply_stats(FwMatter matter, int32_t thing, FwStats stats)` · [ej. 96](../examples/96_romper)
- `void fw_matter_set_cell(FwMatter matter, const char *chars, const char *material)` — "" = de ninguno · [ej. 95](../examples/95_fuego_por_casilla)
- `void fw_matter_attach(FwMatter matter, FwGrid grid)` — 0 = soltar; rearma todo · [ej. 95](../examples/95_fuego_por_casilla)
- `int32_t fw_matter_cell(FwMatter matter, int32_t col, int32_t row)` — 0 si no hay · [ej. 95](../examples/95_fuego_por_casilla)
- `void fw_matter_add_spread(FwMatter matter, const char *state, const char *cause, float rate)`
- `void fw_matter_set_wind(FwMatter matter, float dx, float dy)` — (1, 0) = al este · [ej. 95](../examples/95_fuego_por_casilla)
- `void fw_matter_add_transform(FwMatter matter, const char *material, const char *state, float level, const char *to)` — to: una letra · [ej. 95](../examples/95_fuego_por_casilla)
- `int32_t fw_matter_hit_connected(FwMatter matter, int32_t col, int32_t row, const char *cause, float intensity, const char *property, float min_value, float keep)` — cuantas · [ej. 95](../examples/95_fuego_por_casilla)


---

## fw_shop.h - Comercio: comprar, vender y recomprar (estilo Diablo).

Una tienda tiene su mercaderia en un inventario por casillas (fw_inventory.h),
asi se dibuja y se arrastra como cualquier otro. Los precios salen del VALOR
de cada objeto (fw_item_set_value) y de las tasas de la tienda:


```c
precio  = valor x vende_a x (1 - descuento) x estado
oferta  = valor x compra_a x (1 + descuento) x estado
```

donde estado va de 0.25 (roto) a 1 (sano) segun fw_item_condition: lo gastado
vale menos. El descuento (-0.5 .. 0.5) es lo que el juego quiera: fe, fama,
regateo. Cada tienda compra solo ciertos TIPOS de objeto (fw_item_set_kind):
el herrero armas y armaduras, la curandera frascos.

Lo que se le vende queda a la venta para RECOMPRARLO al mismo precio que se
cobro (por si fue sin querer), hasta que se lo lleve otro o se renueve.


```c
fw_item_set_value(ESPADA, 120);
FwShop herrero = fw_shop_create(6, 5);
fw_shop_set_rates(herrero, 1.0f, 0.4f);        // vende al valor, paga el 40%
fw_shop_set_buys(herrero, 1 << ARMA);
fw_shop_add(herrero, ESPADA);
fw_inv_set_layout(fw_shop_stock(herrero), 20, 40, 18);
...
int32_t queda = fw_shop_buy(herrero, ESPADA, mochila, oro);   // -1: no alcanza o no entra
if (queda >= 0) oro = queda;
int32_t ahora = fw_shop_sell(herrero, ESCUDO, mochila, oro);  // -1: no lo compra
```

Con inventario FW_NONE la mano (fw_inv_held) hace de inventario: comprar deja
el objeto en la mano y vender toma el que esta en la mano. Asi se compra y se
vende arrastrando.

- `void fw_item_set_value(int32_t item, int32_t value)` · [ej. 98](../examples/98_tienda)
- `int32_t fw_item_value(int32_t item)`
- `FwShop fw_shop_create(int32_t cols, int32_t rows)` · [ej. 98](../examples/98_tienda)
- `void fw_shop_free(FwShop shop)` · [ej. 98](../examples/98_tienda)
- `FwInventory fw_shop_stock(FwShop shop)` — lo que tiene a la venta · [ej. 98](../examples/98_tienda)
- `void fw_shop_set_rates(FwShop shop, float sells_at, float buys_at)` · [ej. 98](../examples/98_tienda)
- `void fw_shop_set_discount(FwShop shop, float discount)` — -0.5 .. 0.5 · [ej. 98](../examples/98_tienda)
- `void fw_shop_set_buys(FwShop shop, uint32_t kinds)` — bits: 1 << tipo; 0 nada · [ej. 98](../examples/98_tienda)
- `FwBool fw_shop_add(FwShop shop, int32_t item)` — a la venta · [ej. 98](../examples/98_tienda)
- `FwBool fw_shop_remove(FwShop shop, int32_t item)`
- `void fw_shop_clear(FwShop shop)` — renovar: sin mercaderia · [ej. 98](../examples/98_tienda)
- `int32_t fw_shop_price(FwShop shop, int32_t item)` · [ej. 98](../examples/98_tienda)
- `int32_t fw_shop_offer(FwShop shop, int32_t item)` · [ej. 98](../examples/98_tienda)
- `FwBool fw_shop_is_buyback(FwShop shop, int32_t item)` — se lo vendio el jugador · [ej. 98](../examples/98_tienda)
- `int32_t fw_shop_buy(FwShop shop, int32_t item, FwInventory to, int32_t money)` · [ej. 98](../examples/98_tienda)
- `int32_t fw_shop_sell(FwShop shop, int32_t item, FwInventory from, int32_t money)` · [ej. 98](../examples/98_tienda)
- `FwBool fw_shop_to_data(FwShop shop, FwData data, const char *path)`
- `FwBool fw_shop_from_data(FwShop shop, FwData data, const char *path)`


---

## fw_net.h - Red: mensajes de texto entre un servidor y sus clientes (TCP).

Servidor:                                   Cliente:

```c
fw_net_host(5000, 8);                       fw_net_connect("192.168.0.10", 5000);
```

Los dos, cada frame (los eventos llegan solos, sin hilos ni callbacks):

```c
int32_t ev;
while ((ev = fw_net_poll()) != FW_NET_NONE) {
    if (ev == FW_NET_CONNECTED)    ... fw_net_event_peer() se conecto
    if (ev == FW_NET_MESSAGE)      ... fw_net_event_text() llego de fw_net_event_peer()
    if (ev == FW_NET_DISCONNECTED) ... se fue (o no se pudo conectar)
}
fw_net_send(par, "mover 3 4");      // a uno
fw_net_broadcast("turno 2");        // servidor: a todos; cliente: al servidor
```

Los mensajes llegan enteros y en orden (ideal para juegos por turnos o
lockstep de estrategia). Para datos, mandar JSON: fw_data_to_text /
fw_data_parse. El cliente ve al servidor como el par FW_NET_SERVER.

- `FW_NET_NONE = 0`
- `FW_NET_CONNECTED = 1`
- `FW_NET_DISCONNECTED = 2`
- `FW_NET_MESSAGE = 3`
- `FW_NET_SERVER = 1` — el par "servidor", visto desde un cliente
- `FW_NET_MAX_MESSAGE = 65536` — bytes por mensaje
- `FwBool fw_net_host(int32_t port, int32_t max_peers)` · [ej. 29](../examples/29_red)
- `FwBool fw_net_connect(const char *host, int32_t port)` — el resultado llega como evento · [ej. 29](../examples/29_red)
- `void fw_net_close(void)` — cierra todo · [ej. 63](../examples/63_lockstep)
- `FwBool fw_net_is_host(void)` · [ej. 29](../examples/29_red)
- `FwBool fw_net_is_connected(void)` — cliente: conectado; servidor: escuchando · [ej. 29](../examples/29_red)
- `int32_t fw_net_poll(void)` — proximo evento (FW_NET_NONE: no hay mas) · [ej. 29](../examples/29_red)
- `int32_t fw_net_event_peer(void)` · [ej. 29](../examples/29_red)
- `const char *fw_net_event_text(void)` · [ej. 29](../examples/29_red)
- `FwBool fw_net_send(int32_t peer, const char *text)` · [ej. 29](../examples/29_red)
- `void fw_net_broadcast(const char *text)` · [ej. 29](../examples/29_red)
- `void fw_net_kick(int32_t peer)` — servidor: desconectar a uno
- `int32_t fw_net_peer_count(void)` · [ej. 29](../examples/29_red)
- `int32_t fw_net_peer(int32_t index)` — id del par numero 'index' · [ej. 29](../examples/29_red)


---

## fw_script.h - Scripting con Lua 5.4 (incluido en fw.dll, sin instalar nada).

Desde Lua se puede llamar a TODAS las funciones fw_* y usar las constantes
FW_*, con los mismos nombres que en C, Python y Pascal (menos fw_init,
fw_frame, fw_shutdown y fw_script_*, que son del programa anfitrion).


```c
fw_script_load("logica.lua");          // corre el archivo
fw_script_watch(FW_TRUE);              // si se guarda de nuevo, se recarga solo
fw_script_set_number("velocidad", 200);
// cada frame:
fw_script_push_number(fw_delta());
fw_script_call("actualizar");          // function actualizar(dt) ... end
fw_script_call("dibujar");
```

El script le avisa cosas al programa con fw_emit("texto"):

```c
while (fw_script_poll()) usar(fw_script_message());
```

Un error en el script no corta el juego: se informa en el log y en
fw_last_error, y la funcion devuelve falso. Lua no tiene io/os/debug
(solo os.clock, os.time, os.date); require busca al lado del script.

- `FwBool fw_script_load(const char *path)` — corre un archivo .lua · [ej. 30](../examples/30_scripting)
- `FwBool fw_script_run(const char *code)` — corre codigo suelto
- `void fw_script_watch(FwBool enabled)` — recargar al cambiar el archivo · [ej. 30](../examples/30_scripting)
- `FwBool fw_script_reloaded(void)` — se recargo en este frame · [ej. 30](../examples/30_scripting)
- `void fw_script_reset(void)` — borra todo (Lua nuevo)
- `void fw_script_push_number(double value)` · [ej. 30](../examples/30_scripting)
- `void fw_script_push_text(const char *text)`
- `void fw_script_push_bool(FwBool value)`
- `FwBool fw_script_call(const char *function)` — falso si no existe o fallo · [ej. 30](../examples/30_scripting)
- `double fw_script_result_number(void)` — primer valor devuelto · [ej. 30](../examples/30_scripting)
- `const char *fw_script_result_text(void)`
- `FwBool fw_script_has(const char *name)`
- `void fw_script_set_number(const char *name, double value)` · [ej. 30](../examples/30_scripting)
- `void fw_script_set_text(const char *name, const char *text)`
- `double fw_script_get_number(const char *name, double fallback)`
- `const char *fw_script_get_text(const char *name)` — "" si no hay
- `FwBool fw_script_poll(void)` · [ej. 30](../examples/30_scripting)
- `const char *fw_script_message(void)` · [ej. 30](../examples/30_scripting)


---

## fw_profile.h - Cuanto tarda cada cosa (para optimizar mapas grandes, IA...).

El motor se mide solo: cada subsistema (fisica, ui, caminos...), el
dibujado final (present) y el tiempo de tu juego entre frame y frame.
Tus partes se miden encerrandolas:


```c
fw_profile_begin("ia");
pensar_unidades();
fw_profile_end();
```

F1 muestra el resumen. Desde el codigo: fw_profile_ms("ia") es el
promedio por frame (ultimos ~10 frames) y fw_profile_max_ms("ia") el peor
del ultimo segundo. Nombres del motor: "frame", "juego", "present",
"espera" (el limite de FPS) y el de cada subsistema ("physics", "ui"...).
Se pueden anidar (hasta 16) y usar hasta 32 nombres propios.

- `void fw_profile_begin(const char *name)` · [ej. 32](../examples/32_mapas_grandes)
- `void fw_profile_end(void)` · [ej. 32](../examples/32_mapas_grandes)
- `float fw_profile_ms(const char *name)` — promedio por frame; 0 si no existe · [ej. 32](../examples/32_mapas_grandes)
- `float fw_profile_max_ms(const char *name)` — peor frame del ultimo segundo · [ej. 32](../examples/32_mapas_grandes)
