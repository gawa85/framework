/*
 * fw_backend.h - INTERNO. Contratos que debe cumplir un backend.
 *
 * Inversion de Dependencias: el nucleo de fw (src/core) solo conoce estas
 * interfaces. SDL3 es un detalle que las implementa (src/backend/sdl3).
 * Agregar otro backend (null para tests, SDL2, web...) = escribir otra
 * implementacion, sin tocar el nucleo ni la API publica (Abierto/Cerrado).
 *
 * Cada interfaz es chica y de una sola responsabilidad (Segregacion). Todas
 * reciben un puntero "self" de estado propio del backend.
 */
#ifndef FW_BACKEND_H
#define FW_BACKEND_H

#include "fw/fw_types.h"
#include <stddef.h>

/* Evento normalizado: el nucleo nunca ve SDL_Event. */
typedef enum FwEventType {
    FW_EV_NONE = 0,
    FW_EV_QUIT,
    FW_EV_WINDOW_RESIZED,  /* a, b = nuevo tamano de la ventana        */
    FW_EV_WINDOW_FOCUS,    /* a = 1 gana foco / 0 lo pierde            */
    FW_EV_KEY,             /* a = tecla, b = 1 apretada / 0 suelta     */
    FW_EV_MOUSE_MOVE,      /* fx, fy = posicion en coords logicas      */
    FW_EV_MOUSE_BUTTON,    /* a = boton, b = 1/0                       */
    FW_EV_MOUSE_WHEEL,     /* fy = delta                               */
    FW_EV_TEXT,            /* text = UTF-8                             */
    FW_EV_PAD_ADDED,       /* a = pad                                  */
    FW_EV_PAD_REMOVED,     /* a = pad                                  */
    FW_EV_PAD_BUTTON,      /* a = pad, b = boton, c = 1/0              */
    FW_EV_PAD_AXIS         /* a = pad, b = eje, fx = valor -1..1       */
} FwEventType;

typedef struct FwEvent {
    FwEventType type;
    int32_t a, b, c;
    float fx, fy;
    char text[32];
} FwEvent;

/* ---- Plataforma: ventana, eventos, reloj -------------------------------- */
typedef struct FwPlatformApi {
    FwBool  (*open)(void *self, const char *title, int32_t w, int32_t h, uint32_t flags);
    void    (*close)(void *self);
    FwBool  (*poll_event)(void *self, FwEvent *out);
    void    (*set_title)(void *self, const char *title);
    void    (*set_size)(void *self, int32_t w, int32_t h);
    void    (*get_size)(void *self, int32_t *w, int32_t *h);
    void    (*set_fullscreen)(void *self, FwBool on);
    void    (*show_cursor)(void *self, FwBool on);
    void    (*text_input)(void *self, FwBool on);
    void    (*pad_rumble)(void *self, int32_t pad, float strength, int32_t ms);
    uint64_t(*ticks_ns)(void *self);
    void    (*delay_ns)(void *self, uint64_t ns);
    /* Archivos: ruta UTF-8 (tambien en Windows). Devuelve NULL si falla. */
    void   *(*load_file)(void *self, const char *path, size_t *size);
    void    (*free_file)(void *self, void *data);
    FwBool  (*set_icon)(void *self, const void *image, int32_t size);
    FwBool  (*save_file)(void *self, const char *path, const void *data, size_t size);
    FwBool  (*file_exists)(void *self, const char *path);
    /* Carpetas: escriben en out (terminado en separador). FW_FALSE si falla. */
    FwBool  (*base_path)(void *self, char *out, size_t cap);
    FwBool  (*pref_path)(void *self, const char *org, const char *app, char *out, size_t cap);
    /* Opcional (puede ser NULL): idioma preferido del sistema, "es_AR" o "en". */
    FwBool  (*locale)(void *self, char *out, size_t cap);
    /* Opcionales: borrar un archivo; fecha y hora local {anio, mes, dia, h, min, s}. */
    FwBool  (*remove_file)(void *self, const char *path);
    FwBool  (*wall_clock)(void *self, int32_t out[6]);
    /* Opcionales: leer un pedazo de un archivo (paquetes de recursos) y listar
     * una carpeta (cb una vez por entrada; is_dir dice si es carpeta). */
    FwBool  (*read_range)(void *self, const char *path, uint64_t offset, void *out, size_t size);
    FwBool  (*list_dir)(void *self, const char *dir,
                        void (*cb)(void *ud, const char *name, FwBool is_dir), void *ud);
    /* Opcionales: avisar a una plataforma (Steam, consolas) de un logro ganado
     * o un contador nuevo. Los backends de escritorio no hacen nada. */
    void    (*achievement_unlock)(void *self, const char *id);
    void    (*stat_store)(void *self, const char *name, double value);
    /* Opcional: existe esa carpeta (para listar sin quejarse si no esta). */
    FwBool  (*dir_exists)(void *self, const char *path);
    /* Opcional: familia del mando (FW_PAD_STYLE_* de fw_prompt.h; 0 = generico). */
    int32_t (*pad_type)(void *self, int32_t pad);
    /* Opcional: crear una carpeta (y las de arriba que falten). */
    FwBool  (*make_dir)(void *self, const char *path);
    /* Opcional: lo que se puede usar del monitor de la ventana (sin la barra de tareas). */
    void    (*display_size)(void *self, int32_t *w, int32_t *h);
} FwPlatformApi;

/* ---- Render: solo lo que el nucleo necesita; camara/escala viven arriba - */
typedef struct FwRenderApi {
    FwBool (*begin)(void *self);
    void   (*present)(void *self);
    void   (*clear)(void *self, FwColor c);
    void   (*set_logical)(void *self, int32_t w, int32_t h, int32_t mode);
    void   (*set_blend)(void *self, int32_t mode);
    void   (*set_clip)(void *self, int32_t x, int32_t y, int32_t w, int32_t h, FwBool on);
    void   (*lines)(void *self, const float *xy, int32_t count, FwColor c);    /* polilinea */
    void   (*points)(void *self, const float *xy, int32_t count, FwColor c);
    void   (*fill_rect)(void *self, float x, float y, float w, float h, FwColor c);
    void   (*triangles)(void *self, const float *xy, int32_t vertex_count, FwColor c);
    void  *(*texture_load)(void *self, const void *data, int32_t size, int32_t *w, int32_t *h);
    void  *(*texture_create)(void *self, int32_t w, int32_t h);
    void   (*texture_free)(void *self, void *tex);
    void   (*texture_filter)(void *self, void *tex, int32_t filter);
    void   (*texture_draw)(void *self, void *tex,
                           const float src[4], const float dst[4],
                           float ox, float oy, float angle, int32_t flip, FwColor tint);
    void   (*set_target)(void *self, void *tex);   /* NULL = pantalla */
    void   (*debug_text)(void *self, const char *text, float x, float y, FwColor c);
    void   (*output_size)(void *self, int32_t *w, int32_t *h);  /* area de dibujo en pixeles */
    FwBool (*screenshot)(void *self, const char *bmp_path);       /* frame actual a BMP */
    /* Textura desde pixeles 0xRRGGBBAA (fila por fila, sin relleno). */
    void  *(*texture_from_pixels)(void *self, int32_t w, int32_t h, const uint32_t *rgba);
    /* Como se mezcla la textura al dibujarla (FW_BLEND_*). */
    void   (*texture_blend)(void *self, void *tex, int32_t mode);
    /* Shaders (opcionales, pueden ser NULL). formats: FW_SHADER_FORMAT_* que
     * acepta la GPU (0 = sin shaders). create copia el codigo. use: el shader
     * para lo que se dibuje despues (NULL = el normal) y sus 64 bytes de
     * parametros (cbuffer b0, space3). */
    int32_t (*shader_formats)(void *self);
    void   *(*shader_create)(void *self, const void *code, size_t size, int32_t format);
    void    (*shader_free)(void *self, void *shader);
    FwBool  (*shader_use)(void *self, void *shader, const float params[16]);
    /* Opcional: pixeles nuevos (0xRRGGBBAA, w * h) para una textura que ya existe. */
    void    (*texture_update)(void *self, void *tex, int32_t w, int32_t h, const uint32_t *rgba);
    /* Opcionales (pruebas visuales): lo dibujado hasta ahora (malloc, 0xRRGGBBAA,
     * del tamano real de salida), una imagen a pixeles y pixeles a PNG. */
    uint32_t *(*read_pixels)(void *self, int32_t *w, int32_t *h);
    uint32_t *(*image_decode)(void *self, const void *data, int32_t size, int32_t *w, int32_t *h);
    FwBool    (*image_save)(void *self, const char *path, const uint32_t *rgba, int32_t w, int32_t h);
    /* Opcionales: detalle de pixel. set_detail: el lienzo de FW_SCALE_PIXEL tiene k veces
     * mas pixeles por lado (las medidas siguen siendo logicas). texture_detail: lo mismo
     * para una textura de destino de k veces el tamano logico. */
    void      (*set_detail)(void *self, int32_t k);
    void      (*texture_detail)(void *self, void *tex, int32_t k);
} FwRenderApi;

/* ---- Audio --------------------------------------------------------------- */
/* pcm intercalado: samples = cuadros * canales */
typedef void (*FwAudioFilter)(void *userdata, float *pcm, int32_t samples, int32_t channels, int32_t rate);

typedef struct FwAudioApi {
    FwBool (*open)(void *self);
    void   (*close)(void *self);
    void  *(*sound_load)(void *self, const char *path);
    void   (*sound_free)(void *self, void *snd);
    int32_t(*sound_play)(void *self, void *snd, float vol, float pan, float pitch, FwBool loop);
    void   (*voice_stop)(void *self, int32_t voice);
    void   (*voice_volume)(void *self, int32_t voice, float vol);
    void   (*voice_pan)(void *self, int32_t voice, float pan);   /* -1 izq .. 1 der */
    FwBool (*voice_playing)(void *self, int32_t voice);
    void   (*stop_all_sounds)(void *self);              /* no afecta la musica */
    /* Musica: FW_MUSIC_CHANNELS pistas en streaming. El backend solo reproduce;
     * fundidos, cruces y grupos de volumen los hace el nucleo (fw_music.c). */
    void  *(*music_load)(void *self, const char *path);
    void   (*music_free)(void *self, void *mus);
    void   (*music_play)(void *self, int32_t channel, void *mus, FwBool loop);
    void   (*music_stop)(void *self, int32_t channel);
    void   (*music_pause)(void *self, int32_t channel, FwBool paused);
    void   (*music_volume)(void *self, int32_t channel, float vol);
    FwBool (*music_playing)(void *self, int32_t channel);   /* sonando o en pausa (no termino) */
    void   (*master_volume)(void *self, float vol);
    /* Opcionales (pueden ser NULL): sonido hecho en memoria (mono, float -1..1)
     * y un filtro que el backend aplica a la mezcla de los efectos (no a la
     * musica) en el hilo de audio. El filtro lo escribe el nucleo (fw_audio_fx.c). */
    void  *(*sound_from_pcm)(void *self, const float *pcm, int32_t frames, int32_t rate);
    void   (*set_sfx_filter)(void *self, FwAudioFilter filter, void *userdata);
    /* Opcional: audio desde memoria (un paquete). Se queda con data (malloc) y
     * la libera con free() cuando suelta el audio. stream: musica (no decodifica todo). */
    void  *(*load_memory)(void *self, void *data, size_t size, FwBool stream);
    /* Opcional: como sound_from_pcm pero con canales intercalados (1 o 2). */
    void  *(*sound_from_pcm_channels)(void *self, const float *pcm, int32_t frames, int32_t rate, int32_t channels);
    /* Opcionales: capas de musica (fw_score.c). Hasta FW_SCORE_LAYERS pistas
     * que arrancan en el mismo instante (asi siguen juntas); audio = lo que
     * devuelve music_load o sound_load. position: segundos dentro de la vuelta
     * de la capa 0 (-1 = no sabe; el nucleo cuenta con su reloj). */
    FwBool (*layers_play)(void *self, void *const *audio, int32_t count, FwBool loop);
    void   (*layers_stop)(void *self);
    void   (*layers_pause)(void *self, FwBool paused);
    void   (*layer_volume)(void *self, int32_t layer, float vol);
    double (*layers_position)(void *self);
    /* Opcionales: un filtro sobre TODO lo que suena (efectos y musica: el
     * aturdimiento), uno para una sola voz (NULL lo saca; al reusar la pista
     * para otro sonido el backend lo saca solo) y la velocidad de todo el
     * audio (tono y tempo juntos: camara lenta). */
    void   (*set_master_filter)(void *self, FwAudioFilter filter, void *userdata);
    void   (*voice_filter)(void *self, int32_t voice, FwAudioFilter filter, void *userdata);
    void   (*set_speed)(void *self, float ratio);
} FwAudioApi;

#define FW_MUSIC_CHANNELS 2
#define FW_SCORE_LAYERS   6

/* ---- Fuentes ------------------------------------------------------------- */
typedef struct FwFontApi {
    void   *(*load)(void *self, const char *path, float size_px);
    void    (*free)(void *self, void *font);
    void    (*draw)(void *self, void *font, const char *text, float x, float y, FwColor c);
    void    (*measure)(void *self, void *font, const char *text, int32_t *w, int32_t *h);
    int32_t (*line_height)(void *self, void *font);
    /* Opcional: fuente desde memoria (un paquete). Se queda con data (malloc). */
    void   *(*load_memory)(void *self, void *data, size_t size, float size_px);
    /* Opcionales: un tramo de texto con direccion (rtl) y escritura (etiqueta
     * ISO 15924 como 'Arab' en 4 bytes; 0 = que la adivine), para el texto
     * bidireccional que arma el nucleo; y fuentes de respaldo (las letras que
     * a font le faltan salen de fallback). */
    void    (*draw_run)(void *self, void *font, const char *text, float x, float y, FwColor c,
                        FwBool rtl, uint32_t script);
    void    (*measure_run)(void *self, void *font, const char *text, FwBool rtl, uint32_t script,
                           int32_t *w, int32_t *h);
    FwBool  (*add_fallback)(void *self, void *font, void *fallback);
    void    (*remove_fallback)(void *self, void *font, void *fallback);
    /* Opcional: cambiar el tamano de una fuente ya cargada (texto mas grande) */
    void    (*set_size)(void *self, void *font, float size_px);
} FwFontApi;

/* ---- Red: conexiones de flujo (TCP), siempre no bloqueantes -------------- *
 * Los sockets son numeros > 0 del backend (0 = error / nada). El nucleo arma
 * los mensajes encima (fw_net.c); aca solo se mueven bytes.               */
typedef struct FwNetApi {
    int32_t (*listen)(void *self, int32_t port);                   /* escuchar en todas las interfaces */
    int32_t (*accept)(void *self, int32_t listener);               /* 0 si no hay nadie esperando      */
    int32_t (*connect)(void *self, const char *host, int32_t port);/* empieza a conectar               */
    int32_t (*connect_status)(void *self, int32_t sock);           /* 0 esperando, 1 listo, -1 fallo   */
    int32_t (*send)(void *self, int32_t sock, const void *data, int32_t len);  /* enviados, -1 cerrado */
    int32_t (*recv)(void *self, int32_t sock, void *buf, int32_t cap);         /* leidos (0 nada), -1 cerrado */
    void    (*close)(void *self, int32_t sock);
    /* Opcionales: datagramas (UDP). udp_open(0) elige un puerto libre. Las
     * direcciones viajan como texto "ip:puerto". udp_recv devuelve los bytes
     * de un datagrama (0 nada) y escribe de donde vino. Se cierran con close.
     * host "*" en udp_send = a todos en la red local (broadcast). */
    int32_t (*udp_open)(void *self, int32_t port);
    int32_t (*udp_send)(void *self, int32_t sock, const char *addr, const void *data, int32_t len);
    int32_t (*udp_recv)(void *self, int32_t sock, void *buf, int32_t cap, char *from, int32_t from_cap);
} FwNetApi;

/* Implementacion con sockets del sistema (Winsock / POSIX): no depende de SDL,
 * la puede usar cualquier backend. self se ignora. */
extern const FwNetApi fw__net_sockets;
/* En memoria, dentro del mismo proceso (backend null / tests). */
extern const FwNetApi fw__net_loopback;

/* ---- Hilos: para trabajos en segundo plano (fw_jobs.c) ------------------- *
 * Primitivas sueltas, sin self (no dependen de la ventana). El nucleo nunca
 * llama al juego desde otro hilo: solo corre cuentas propias (caminos).
 * signal es un semaforo: post suma uno, wait espera hasta ms (FW_FALSE si
 * vencio). Un backend sin hilos deja la tabla en NULL y todo corre en el
 * hilo principal, en el momento del pedido.                              */
typedef struct FwThreadApi {
    int32_t (*cpu_count)(void);
    void   *(*start)(int (*fn)(void *data), void *data, const char *name);
    void    (*join)(void *thread);
    void   *(*mutex_create)(void);
    void    (*lock)(void *mutex);
    void    (*unlock)(void *mutex);
    void    (*mutex_free)(void *mutex);
    void   *(*signal_create)(void);
    void    (*signal_post)(void *signal);
    FwBool  (*signal_wait)(void *signal, int32_t ms);
    void    (*signal_free)(void *signal);
} FwThreadApi;

/* ---- Backend completo: composicion de interfaces ------------------------ */
/* ---- Voz del sistema (lectura en voz alta) -------------------------------- *
 * Texto UTF-8; say no espera (habla de fondo). interrupt: corta lo que se
 * estaba diciendo; si no, va en cola. rate -10..10, volume 0..100. Las voces
 * se cuentan desde 0; voice_language: "es", "en"... ("" si no se sabe). */
typedef struct FwSpeechApi {
    FwBool      (*open)(void *self);
    void        (*close)(void *self);
    FwBool      (*say)(void *self, const char *text, FwBool interrupt);
    void        (*stop)(void *self);
    FwBool      (*speaking)(void *self);
    void        (*set_rate)(void *self, int32_t rate);
    void        (*set_volume)(void *self, int32_t volume);
    int32_t     (*voice_count)(void *self);
    const char *(*voice_name)(void *self, int32_t index);
    const char *(*voice_language)(void *self, int32_t index);
    FwBool      (*set_voice)(void *self, int32_t index);
} FwSpeechApi;

/* ---- Cuelgues (caja negra) ------------------------------------------------ *
 * Opcional. install: cuando el programa se cae (excepcion no atendida,
 * abort) llama a fn en ese hilo, con el motivo y la pila ya en texto, y
 * despues deja seguir el cierre normal. watch_*: un hilo vigila que
 * watch_kick se llame; si pasan 'seconds' sin eso, llama a fn (desde el hilo
 * vigilante) con la pila del hilo principal. stack_here: la pila de ahora. */
typedef void (*FwCrashFn)(void *ud, const char *reason, const char *stack);
typedef struct FwCrashApi {
    void    (*install)(void *self, FwCrashFn fn, void *ud);
    void    (*uninstall)(void *self);
    FwBool  (*watch_start)(void *self, double seconds, FwCrashFn fn, void *ud);
    void    (*watch_kick)(void *self);
    void    (*watch_stop)(void *self);
    int32_t (*stack_here)(void *self, char *out, int32_t cap);
} FwCrashApi;

typedef struct FwBackend {
    const char          *name;
    void               (*destroy)(struct FwBackend *self_backend); /* libera todo */
    void                *self;       /* estado privado del backend */
    const FwPlatformApi *platform;
    const FwRenderApi   *render;
    const FwAudioApi    *audio;      /* puede ser NULL (FW_INIT_NO_AUDIO)  */
    const FwFontApi     *font;       /* puede ser NULL (sin SDL_ttf)        */
    const FwNetApi      *net;        /* puede ser NULL (sin red)            */
    const FwThreadApi   *threads;    /* puede ser NULL (todo en un hilo)    */
    const FwSpeechApi   *speech;     /* puede ser NULL (sin voz del sistema) */
    const FwCrashApi    *crash;      /* puede ser NULL (sin caja negra)      */
} FwBackend;

/* Fabricas: cada backend expone una sola funcion. */
FwBackend *fw_backend_sdl3_create(void);
FwBackend *fw_backend_null_create(void);
void       fw_backend_destroy(FwBackend *backend);   /* llama a backend->destroy */

#endif /* FW_BACKEND_H */
