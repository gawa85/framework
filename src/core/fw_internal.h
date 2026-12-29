/*
 * fw_internal.h - INTERNO. Estado global del nucleo y herramientas comunes.
 * Nada aqui incluye SDL: el nucleo solo habla con FwBackend.
 */
#ifndef FW_INTERNAL_H
#define FW_INTERNAL_H

#include "fw/fw.h"
#include "backend/fw_backend.h"
#include <stdbool.h>

/* Subsistema del nucleo (tiempo, input, graficos...).
 * fw_core los recorre en orden: agregar uno = agregar una linea a la tabla. */
typedef struct FwSubsystem {
    const char *name;
    bool (*init)(void);                      /* puede ser NULL */
    void (*shutdown)(void);                  /* puede ser NULL */
    void (*begin_frame)(void);               /* antes de procesar eventos */
    void (*on_event)(const FwEvent *ev);     /* cada evento del frame      */
    void (*end_frame)(void);                 /* antes de presentar (opcional) */
    void (*after_events)(void);              /* ya leidos los eventos del frame */
    void (*fixed_step)(float dt);            /* cada paso de tiempo fijo (fw_set_fixed_step) */
    /* Depuracion (F1): cada subsistema aporta lo suyo, el nucleo no sabe que hay. */
    void (*debug_draw)(void);                /* en coordenadas de mundo        */
    void (*debug_text)(char *out, size_t size);  /* una linea de estado        */
    void (*draw_start)(void);                /* el frame ya se puede dibujar (despues del clear) */
} FwSubsystem;

/* La tabla de subsistemas (para fw_debug, que los recorre sin conocerlos). */
const FwSubsystem *const *fw__subsystems(int *count);
/* Tiempo fijo: true si esta activo (la simulacion corre en fixed_step, no en begin_frame) */
bool  fw__fixed_on(void);
/* Camara del mundo para dibujar depuracion encima: la reactiva y devuelve si estaba activa. */
bool fw__cam_resume(void);
void fw__cam_set_active(bool on);
uint32_t fw__pool_live_count(const void *pool);

typedef struct FwContext {
    bool              initialized;
    bool              quit_requested;
    bool              frame_open;     /* hay un frame dibujandose sin presentar */
    uint32_t          flags;
    FwBackend        *backend;
    const FwAudioApi *audio;          /* NULL si no hay audio disponible        */
    FwColor           clear_color;
    int64_t           max_frames;       /* FW_MAX_FRAMES: salir solo (pruebas)   */
    char              screenshot[260];  /* FW_SCREENSHOT: captura al salir       */
} FwContext;

extern FwContext fw__ctx;

/* Camara (fw_graphics.c): transforma coords del mundo a pantalla */
bool  fw__cam_active(void);
void  fw__cam_apply(float *x, float *y);
float fw__cam_zoom(void);
float fw__cam_rotation(void);   /* grados */

/* Isometrico (fw_iso.c): toda funcion que dibuja llama a FW_BEFORE_DRAW()
 * para que lo isometrico acumulado quede DEBAJO de lo que se dibuja despues. */
void fw__cam_clear(void);
void fw__cam_set_shake(float x, float y);   /* desplazamiento del temblor (fw_camera_ctl.c) */
int32_t fw__blend_mode(void);
void    fw__draw_fade(float alpha, FwColor color);   /* fw_scene.c: tapa la pantalla */
extern int32_t fw__iso_pending;
void fw__iso_flush(void);

/* La textura del backend detras de un handle (NULL si no es valido) */
void *fw__texture_native(FwTexture tex);
bool  fw__texture_source(FwTexture tex, void **native, float src[4]);   /* pagina y rectangulo */
void  fw__normal_map_pixels(const uint32_t *in, uint32_t *out, int32_t w, int32_t h, float strength);
bool  fw__texture_make_region(FwTexture tex, FwTexture page, int32_t x, int32_t y);   /* fw_atlas.c */
/* fw_link.c: canales internos (1..3) para replica y sala; el juego usa el 0.
 * Las funciones reciben el numero de conexion (hay dos, ver fw_link.c). */
typedef struct FwLinkChannel {
    void (*message)(int32_t slot, int32_t peer, const uint8_t *data, int32_t len);
    void (*joined)(int32_t slot, int32_t peer);
    void (*gone)(int32_t slot, int32_t peer);
    void (*reset)(int32_t slot);
} FwLinkChannel;
#define FW__LINK_CHAN_REPLICA 1
#define FW__LINK_CHAN_LOBBY   2
void    fw__link_register(int32_t chan, const FwLinkChannel *handler);
bool    fw__link_send_raw(int32_t peer, int32_t chan, const void *data, int32_t len, bool reliable);
int32_t fw__link_slot(void);
void    fw__link_use(int32_t slot);                /* pruebas: cambiar de conexion */
void    fw__jobs_use_threads(const FwThreadApi *api); /* pruebas: otros hilos (NULL = ninguno) */
void    fw__link_pump_all(void);
void    fw__link_flush_all(void);
bool    fw__link_is_host(void);
int32_t fw__link_me(void);
int32_t fw__link_peer_count(void);
int32_t fw__link_peer(int32_t index);
float   fw__link_rtt(int32_t peer);                /* segundos */
bool  fw__rich_has_tags(const char *text);               /* fw_rich.c: para los carteles */
void  fw__net_pump(void);                                        /* fw_net.c: leer lo que llego ya */
void  fw__lockstep_message(int32_t peer, const char *text);      /* fw_lockstep.c: "\1L..." */
void  fw__lockstep_peer_gone(int32_t peer);
void  fw__rollback_message(int32_t peer, const char *text);      /* fw_rollback.c: "\1R..." */
void  fw__rollback_peer_gone(int32_t peer);
void  fw__input_capture(bool on);                                /* fw_input.c: la consola tapa el teclado */
bool  fw__input_game_text(void);
void  fw__console_log(int32_t level, const char *line);           /* fw_console.c */
bool  fw__record_dump(const char *path);                          /* fw_replay.c: caja negra */
void  fw__record_discard(void);
const char *fw__record_path(void);
int32_t     fw__log_tail_count(void);                             /* fw_error.c: ultimos mensajes */
const char *fw__log_tail(int32_t index);
void  fw__speech_focus(const char *text);                        /* fw_speech.c: lo elegido en fw_ui */
void  fw__speech_line(int32_t kind, const char *speaker, const char *text);   /* subtitulos, dialogos */

/* fw_replay: entrada simulada y partidas grabadas (ver fw_replay.c) */
float    fw__replay_delta(float raw);
bool     fw__replay_clock(double *t);
uint32_t fw__replay_seed(uint32_t seed);
bool     fw__replay_live(const FwEvent *ev);
void     fw__replay_inject(void (*dispatch)(const FwEvent *));
void fw__iso_queue_region(FwTexture tex, float sx, float sy, float sw, float sh,
                          float x, float y, int32_t flip, float depth, bool floor);
/* Rectangulo del mundo que se ve en pantalla (con camara, zoom y rotacion). */
void fw__view_rect(float *x0, float *y0, float *x1, float *y1);
#define FW_BEFORE_DRAW() do { if (fw__iso_pending) fw__iso_flush(); } while (0)

/* Listas de numeros en texto compacto (fw_rle.c). encode: malloc, liberar con free. */
char   *fw__rle_encode(const int32_t *values, int32_t count);
int32_t fw__rle_decode(const char *text, int32_t *out, int32_t max);
/* Lo mismo para valores 32..126 (mapas de caracteres): ".~4T2" */
bool    fw__rle_chars_ok(const int32_t *values, int32_t count);
char   *fw__rle_encode_chars(const int32_t *values, int32_t count);
int32_t fw__rle_decode_chars(const char *text, int32_t *out, int32_t max);

/* Niebla (fw_fog.c): estados crudos (NULL si no coincide el tamano) */
const uint8_t *fw__fog_states(FwFog fog, int32_t cols, int32_t rows);
void           fw__fog_mark_all(FwFog fog);

/* Tiempos (fw_profile.c): el nucleo mide cada gancho con push(indice)/pop */
void fw__prof_push(int32_t slot);
void fw__prof_pop(void);
void fw__prof_present_push(void);
void fw__prof_frame_enter(void);
void fw__prof_frame_leave(void);
void fw__prof_frame_done(void);

/* Errores y log (fw_error.c) */
void fw__set_error(const char *fmt, ...);
void fw__logf(int32_t level, const char *fmt, ...);

#define FW_CHECK_INIT(ret) \
    do { if (!fw__ctx.initialized) { fw__set_error("%s: fw no esta inicializado (llamar fw_init primero)", __func__); return ret; } } while (0)
#define FW_CHECK_INIT_VOID() \
    do { if (!fw__ctx.initialized) { fw__set_error("%s: fw no esta inicializado (llamar fw_init primero)", __func__); return; } } while (0)

/* Audio: lo comparten fw_audio.c, fw_audio_fx.c, fw_synth.c y fw_ambience.c */
void    fw__fx_set(float amount, float room, float muffle);
void    fw__fx_process(void *userdata, float *pcm, int32_t samples, int32_t channels, int32_t rate);
int32_t fw__synth_render(const char *recipe, float **out_pcm, int32_t *out_rate);  /* cuadros; 0 = error */
int32_t fw__synth_sequence(const char *instrument, const char *notes, float bpm, int32_t steps_per_beat,
                           float **out_pcm, int32_t *out_rate);
void   *fw__sound_native(FwSound sound);   /* el audio del backend (NULL si no hay) */
void    fw__audio_listener(float *x, float *y);
float   fw__audio_range(void);
float   fw__audio_random(float min, float max);    /* azar del audio: no toca el del juego */
FwVoice fw__sound_play_full(FwSound sound, float volume, bool positional, float x, float y, FwBool loop);

/* Recarga en caliente (fw_hotreload.c): los modulos anotan lo que cargaron de un archivo */
enum { FW__WATCH_FILE = 0, FW__WATCH_TEXTURE = 1 };
void fw__hotreload_track(const char *path, int32_t kind, uint32_t handle);
void fw__hotreload_untrack(int32_t kind, uint32_t handle);
bool fw__texture_reload(FwTexture tex, const char *path);

/* Leer un archivo (fw_pack.c): primero los paquetes montados, despues el disco.
 * Devuelve memoria propia (se libera con fw__file_free o free) o NULL. */
void *fw__file_load(const char *path, size_t *size);
void  fw__file_free(void *data);
bool  fw__file_in_pack(const char *path);
void *fw__audio_open(const char *path, bool stream);      /* fw_audio.c: sonido o musica */
void    fw__snapshot_at_exit(const char *screenshot);   /* FW_COMPARE / FW_SCREENSHOT */
/* Texto bidireccional (fw_bidi.c): tramos de un renglon en orden visual */
typedef struct FwBidiRun { int32_t start, len; uint8_t level; uint32_t script; } FwBidiRun;
int32_t fw__bidi_runs(const char *text, int32_t direction, FwBidiRun *runs, int32_t max_runs);
int32_t fw__bidi_has_rtl(const char *text);
int32_t fw__text_resolve_align(FwFont font, const char *text, int32_t align);   /* START/END */
void    fw__rigid_simulate(float dt);                  /* fw_rigid: avanzar sin fw_frame */
FwShader fw__shader_from_memory(const void *code, size_t size, int32_t format);
/* Adonde va "la pantalla": NULL, o la captura de fw_shader_screen_begin. Los
 * modulos que dibujan un rato en una textura propia vuelven aca (no a NULL). */
void   *fw__screen_target(void);
void    fw__set_screen_target(void *native);
void   *fw__screen_base(void);                   /* NULL o el lienzo del filtro de fw_access */
void    fw__set_screen_base(void *native);
/* Dibuja una textura del backend en el destino actual, pasando por un shader
 * (fw_shader.c); w y h van a p[3] */
/* native mide w * k por h * k pixeles (k: detalle de la pantalla) y se dibuja en w por h */
void    fw__shader_draw_native(FwShader shader, void *native, int32_t w, int32_t h, int32_t k);
int32_t fw__screen_detail(void);
void    fw__set_user_detail(int32_t pixels);
bool    fw__logical_size(int32_t *w, int32_t *h, bool *pixel);
void   *fw__screen_texture(int32_t w, int32_t h);
/* fw_access: cuanto quedan los temblores y los destellos (0..1) */
float   fw__access_shake(void);
float   fw__access_flashes(void);
/* fw_text: tamano de letra (fw_access) */
void    fw__text_set_scale(float scale);
/* fw_subtitles: sono algo (para los carteles de sonidos) */
void    fw__subtitles_sound_played(FwSound sound, float pan);
void   *fw__pack_read(const char *pack_path, const char *name, size_t *size);   /* sin montarlo */
FwSound fw__sound_from_pcm(const float *pcm, int32_t frames, int32_t rate, int32_t channels);

/* Camara por vista (fw_graphics.c, la usa fw_view.c) */
size_t fw__cam_state_size(void);
void   fw__cam_store(void *out);
void   fw__cam_load(const void *in);
void   fw__cam_viewport(bool on, float x, float y, float w, float h);

/* Carpeta de las partidas (fw_savegame.c): ahi van tambien las opciones */
const char *fw__savegame_folder(void);

#endif /* FW_INTERNAL_H */
