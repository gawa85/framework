/* fw_core.c - Ciclo de vida y bucle principal. */
#include "fw_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

FwContext fw__ctx;

/* Subsistemas en orden de inicializacion (se apagan en orden inverso).
 * El tiempo va primero: su begin_frame hace el ritmo de FPS antes de
 * leer eventos, asi el input del frame es lo mas fresco posible.     */
extern const FwSubsystem fw__time_subsystem;
extern const FwSubsystem fw__window_subsystem;
extern const FwSubsystem fw__input_subsystem;
extern const FwSubsystem fw__texture_subsystem;
extern const FwSubsystem fw__audio_subsystem;
extern const FwSubsystem fw__music_subsystem;
extern const FwSubsystem fw__audio_live_subsystem;
extern const FwSubsystem fw__text_subsystem;
extern const FwSubsystem fw__files_subsystem;
extern const FwSubsystem fw__iso_subsystem;
extern const FwSubsystem fw__grid_subsystem;
extern const FwSubsystem fw__particles_subsystem;
extern const FwSubsystem fw__tween_subsystem;
extern const FwSubsystem fw__tilemap_subsystem;
extern const FwSubsystem fw__physics_subsystem;
extern const FwSubsystem fw__action_subsystem;
extern const FwSubsystem fw__anim_subsystem;
extern const FwSubsystem fw__data_subsystem;
extern const FwSubsystem fw__fog_subsystem;
extern const FwSubsystem fw__minimap_subsystem;
extern const FwSubsystem fw__flow_subsystem;
extern const FwSubsystem fw__select_subsystem;
extern const FwSubsystem fw__camera_ctl_subsystem;
extern const FwSubsystem fw__light_subsystem;
extern const FwSubsystem fw__popup_subsystem;
extern const FwSubsystem fw__inventory_subsystem;
extern const FwSubsystem fw__combat_subsystem;
extern const FwSubsystem fw__stats_subsystem;
extern const FwSubsystem fw__dialog_subsystem;
extern const FwSubsystem fw__quest_subsystem;
extern const FwSubsystem fw__world_subsystem;
extern const FwSubsystem fw__tileset_subsystem;
extern const FwSubsystem fw__crowd_subsystem;
extern const FwSubsystem fw__production_subsystem;
extern const FwSubsystem fw__turns_subsystem;
extern const FwSubsystem fw__territory_subsystem;
extern const FwSubsystem fw__replay_subsystem;
extern const FwSubsystem fw__post_subsystem;
extern const FwSubsystem fw__decal_subsystem;
extern const FwSubsystem fw__weather_subsystem;
extern const FwSubsystem fw__water_subsystem;
extern const FwSubsystem fw__ambience_subsystem;
extern const FwSubsystem fw__brain_subsystem;
extern const FwSubsystem fw__senses_subsystem;
extern const FwSubsystem fw__lang_subsystem;
extern const FwSubsystem fw__savegame_subsystem;
extern const FwSubsystem fw__hotreload_subsystem;
extern const FwSubsystem fw__pack_subsystem;
extern const FwSubsystem fw__cutscene_subsystem;
extern const FwSubsystem fw__view_subsystem;
extern const FwSubsystem fw__shader_subsystem;
extern const FwSubsystem fw__loader_subsystem;
extern const FwSubsystem fw__options_subsystem;
extern const FwSubsystem fw__achievement_subsystem;
extern const FwSubsystem fw__atlas_subsystem;
extern const FwSubsystem fw__chunks_subsystem;
extern const FwSubsystem fw__lockstep_subsystem;
extern const FwSubsystem fw__editor_subsystem;
extern const FwSubsystem fw__skeleton_subsystem;
extern const FwSubsystem fw__video_subsystem;
extern const FwSubsystem fw__mods_subsystem;
extern const FwSubsystem fw__rigid_subsystem;
extern const FwSubsystem fw__effects_subsystem;
extern const FwSubsystem fw__replica_subsystem;
extern const FwSubsystem fw__lobby_subsystem;
extern const FwSubsystem fw__link_subsystem;
extern const FwSubsystem fw__rich_subsystem;
extern const FwSubsystem fw__layout_subsystem;
extern const FwSubsystem fw__drag_subsystem;
extern const FwSubsystem fw__procgen_subsystem;
extern const FwSubsystem fw__space_subsystem;
extern const FwSubsystem fw__wake_subsystem;
extern const FwSubsystem fw__stance_subsystem;
extern const FwSubsystem fw__matter_subsystem;
extern const FwSubsystem fw__shop_subsystem;
extern const FwSubsystem fw__jobs_subsystem;
extern const FwSubsystem fw__access_subsystem;
extern const FwSubsystem fw__subtitles_subsystem;
extern const FwSubsystem fw__score_subsystem;
extern const FwSubsystem fw__rollback_subsystem;
extern const FwSubsystem fw__prompt_subsystem;
extern const FwSubsystem fw__speech_subsystem;
extern const FwSubsystem fw__blackbox_subsystem;
extern const FwSubsystem fw__console_subsystem;
extern const FwSubsystem fw__rewind_subsystem;
extern const FwSubsystem fw__net_subsystem;
extern const FwSubsystem fw__script_subsystem;
extern const FwSubsystem fw__profile_subsystem;
extern const FwSubsystem fw__sort_subsystem;    /* cierra el orden antes del fundido y del panel */
extern const FwSubsystem fw__entity_subsystem;   /* despues de fisica: lee posiciones */
extern const FwSubsystem fw__ui_subsystem;      /* despues de action: navega con acciones */
extern const FwSubsystem fw__scene_subsystem;   /* su fundido va encima de todo... */
extern const FwSubsystem fw__debug_subsystem;   /* ...salvo el panel de depuracion */

static const FwSubsystem *const k_subsystems[] = {
    &fw__time_subsystem,
    &fw__window_subsystem,
    &fw__input_subsystem,
    &fw__texture_subsystem,
    &fw__audio_subsystem,
    &fw__music_subsystem,
    &fw__audio_live_subsystem,
    &fw__text_subsystem,
    &fw__files_subsystem,
    &fw__iso_subsystem,
    &fw__grid_subsystem,
    &fw__particles_subsystem,
    &fw__tween_subsystem,
    &fw__physics_subsystem,
    &fw__tilemap_subsystem,   /* despues de physics: al cerrar, los cuerpos ya no lo usan */
    &fw__action_subsystem,
    &fw__anim_subsystem,
    &fw__data_subsystem,
    &fw__fog_subsystem,
    &fw__minimap_subsystem,
    &fw__flow_subsystem,
    &fw__select_subsystem,
    &fw__camera_ctl_subsystem,
    &fw__light_subsystem,
    &fw__popup_subsystem,
    &fw__inventory_subsystem,
    &fw__combat_subsystem,
    &fw__stats_subsystem,
    &fw__dialog_subsystem,
    &fw__quest_subsystem,
    &fw__world_subsystem,
    &fw__tileset_subsystem,
    &fw__crowd_subsystem,
    &fw__production_subsystem,
    &fw__turns_subsystem,
    &fw__territory_subsystem,
    &fw__replay_subsystem,
    &fw__decal_subsystem,
    &fw__water_subsystem,
    &fw__ambience_subsystem,
    &fw__brain_subsystem,
    &fw__senses_subsystem,
    &fw__lang_subsystem,
    &fw__savegame_subsystem,
    &fw__hotreload_subsystem,
    &fw__pack_subsystem,
    &fw__cutscene_subsystem,
    &fw__view_subsystem,
    &fw__shader_subsystem,
    &fw__loader_subsystem,
    &fw__options_subsystem,
    &fw__achievement_subsystem,
    &fw__atlas_subsystem,
    &fw__chunks_subsystem,
    &fw__lockstep_subsystem,
    &fw__editor_subsystem,
    &fw__skeleton_subsystem,
    &fw__video_subsystem,
    &fw__mods_subsystem,
    &fw__rigid_subsystem,
    &fw__effects_subsystem,
    &fw__replica_subsystem,          /* antes que link: sus fotos salen en el mismo frame */
    &fw__lobby_subsystem,
    &fw__link_subsystem,
    &fw__rich_subsystem,
    &fw__layout_subsystem,
    &fw__drag_subsystem,
    &fw__procgen_subsystem,
    &fw__space_subsystem,
    &fw__wake_subsystem,
    &fw__stance_subsystem,
    &fw__matter_subsystem,
    &fw__shop_subsystem,
    &fw__jobs_subsystem,
    &fw__net_subsystem,
    &fw__script_subsystem,
    &fw__sort_subsystem,
    &fw__entity_subsystem,
    &fw__ui_subsystem,
    &fw__scene_subsystem,
    &fw__profile_subsystem,
    &fw__weather_subsystem,   /* clima sobre el mundo, antes del retoque */
    &fw__post_subsystem,      /* al final del frame retoca todo; antes del panel de depuracion */
    &fw__subtitles_subsystem, /* subtitulos: encima del retoque */
    &fw__score_subsystem,
    &fw__rollback_subsystem,
    &fw__prompt_subsystem,
    &fw__speech_subsystem,
    &fw__blackbox_subsystem,
    &fw__access_subsystem,    /* filtro de daltonismo: toma todo lo anterior (ultimo que dibuja) */
    &fw__rewind_subsystem,
    &fw__console_subsystem,   /* encima de todo, menos el panel de depuracion */
    &fw__debug_subsystem,
};
#define SUBSYSTEM_COUNT ((int)(sizeof k_subsystems / sizeof k_subsystems[0]))

const FwSubsystem *const *fw__subsystems(int *count) { *count = SUBSYSTEM_COUNT; return k_subsystems; }

#define STR2(x) #x
#define STR(x)  STR2(x)

/* ---- Eleccion de backend (Inversion de Dependencias) --------------------- */
static FwBackend *create_backend(uint32_t flags)
{
    const char *forced = getenv("FW_BACKEND");
    if ((flags & FW_INIT_HEADLESS) || (forced && strcmp(forced, "null") == 0))
        return fw_backend_null_create();
#ifdef FW_HAS_SDL3
    return fw_backend_sdl3_create();
#else
    fw__set_error("fw_init: compilado sin backend SDL3 (solo disponible FW_INIT_HEADLESS)");
    return NULL;
#endif
}

static void shutdown_subsystems(int count)
{
    for (int i = count - 1; i >= 0; i--)
        if (k_subsystems[i]->shutdown) k_subsystems[i]->shutdown();
}

FW_API FwBool FW_CALL fw_init(const char *title, int32_t width, int32_t height, uint32_t flags)
{
    if (fw__ctx.initialized) {
        fw__set_error("fw_init: fw ya esta inicializado");
        return FW_FALSE;
    }
    if (width <= 0 || height <= 0) {
        fw__set_error("fw_init: tamano de ventana invalido (%d x %d)", (int)width, (int)height);
        return FW_FALSE;
    }
    if (!title) title = "fw";

    memset(&fw__ctx, 0, sizeof fw__ctx);
    fw__ctx.flags = flags;
    fw__ctx.clear_color = FW_BLACK;
    fw_camera_reset();

    /* Opciones para pruebas automaticas (sin tocar el codigo del juego) */
    const char *mf = getenv("FW_MAX_FRAMES");
    if (mf) fw__ctx.max_frames = atoll(mf);
    const char *ss = getenv("FW_SCREENSHOT");
    if (ss) snprintf(fw__ctx.screenshot, sizeof fw__ctx.screenshot, "%s", ss);

    FwBackend *b = create_backend(flags);
    if (!b) return FW_FALSE;
    fw__ctx.backend = b;

    if (!b->platform->open(b->self, title, width, height, flags)) {
        /* el backend ya dejo el detalle en fw_last_error */
        fw_backend_destroy(b);
        fw__ctx.backend = NULL;
        return FW_FALSE;
    }

    /* El audio es opcional: si falla, el juego sigue sin sonido. */
    if (b->audio && !(flags & FW_INIT_NO_AUDIO)) {
        if (b->audio->open(b->self)) fw__ctx.audio = b->audio;
        else fw__logf(FW_LOG_WARN, "audio no disponible, se continua sin sonido");
    }

    fw__ctx.initialized = true;   /* los subsistemas pueden usar la API */
    for (int i = 0; i < SUBSYSTEM_COUNT; i++) {
        if (k_subsystems[i]->init && !k_subsystems[i]->init()) {
            fw__ctx.initialized = false;
            shutdown_subsystems(i);
            if (fw__ctx.audio) fw__ctx.audio->close(b->self);
            b->platform->close(b->self);
            fw_backend_destroy(b);
            memset(&fw__ctx, 0, sizeof fw__ctx);
            return FW_FALSE;
        }
    }

    fw__logf(FW_LOG_INFO, "fw %s iniciado (backend %s, %dx%d)", fw_version(), b->name, (int)width, (int)height);
    return FW_TRUE;
}

FW_API void FW_CALL fw_shutdown(void)
{
    if (!fw__ctx.initialized) return;
    FwBackend *b = fw__ctx.backend;
    shutdown_subsystems(SUBSYSTEM_COUNT);
    if (fw__ctx.audio) fw__ctx.audio->close(b->self);
    b->platform->close(b->self);
    fw_backend_destroy(b);
    memset(&fw__ctx, 0, sizeof fw__ctx);
}

FW_API FwBool FW_CALL fw_is_initialized(void) { return fw__ctx.initialized ? FW_TRUE : FW_FALSE; }

/* Un evento a todos los subsistemas que escuchan */
static void dispatch_event(const FwEvent *ev)
{
    if (ev->type == FW_EV_QUIT) fw__ctx.quit_requested = true;
    for (int i = 0; i < SUBSYSTEM_COUNT; i++)
        if (k_subsystems[i]->on_event) { fw__prof_push(i); k_subsystems[i]->on_event(ev); fw__prof_pop(); }
}

FW_API FwBool FW_CALL fw_frame(void)
{
    FW_CHECK_INIT(FW_FALSE);
    FwBackend *b = fw__ctx.backend;

    fw__prof_frame_enter();
    if (fw__ctx.frame_open) {
        for (int i = 0; i < SUBSYSTEM_COUNT; i++)
            if (k_subsystems[i]->end_frame) { fw__prof_push(i); k_subsystems[i]->end_frame(); fw__prof_pop(); }
        if (fw__ctx.max_frames > 0 && fw_frame_count() >= fw__ctx.max_frames) {
            fw__snapshot_at_exit(fw__ctx.screenshot);
            fw__ctx.quit_requested = true;
        }
        fw__prof_present_push();
        b->render->present(b->self);
        fw__prof_pop();
        fw__ctx.frame_open = false;
        fw__prof_frame_done();
    }
    if (fw__ctx.quit_requested) return FW_FALSE;

    for (int i = 0; i < SUBSYSTEM_COUNT; i++)
        if (k_subsystems[i]->begin_frame) { fw__prof_push(i); k_subsystems[i]->begin_frame(); fw__prof_pop(); }

    /* los reales (se graban, o se ignoran si se repite una partida), despues
       los simulados y los de la repeticion: todos por el mismo camino */
    FwEvent ev;
    while (b->platform->poll_event(b->self, &ev))
        if (fw__replay_live(&ev)) dispatch_event(&ev);
    fw__replay_inject(dispatch_event);
    if (fw__ctx.quit_requested) return FW_FALSE;
    for (int i = 0; i < SUBSYSTEM_COUNT; i++)
        if (k_subsystems[i]->after_events) { fw__prof_push(i); k_subsystems[i]->after_events(); fw__prof_pop(); }

    if (!b->render->begin(b->self)) {
        fw__set_error("fw_frame: el backend no pudo comenzar el frame");
        return FW_FALSE;
    }
    b->render->clear(b->self, fw__ctx.clear_color);
    for (int i = 0; i < SUBSYSTEM_COUNT; i++)
        if (k_subsystems[i]->draw_start) { fw__prof_push(i); k_subsystems[i]->draw_start(); fw__prof_pop(); }
    fw__ctx.frame_open = true;
    fw__prof_frame_leave();
    return FW_TRUE;
}

FW_API void FW_CALL fw_quit(void)
{
    FW_CHECK_INIT_VOID();
    fw__ctx.quit_requested = true;
}

FW_API const char *FW_CALL fw_version(void)
{
    return STR(FW_VERSION_MAJOR) "." STR(FW_VERSION_MINOR) "." STR(FW_VERSION_PATCH);
}

FW_API const char *FW_CALL fw_backend_name(void)
{
    return fw__ctx.backend ? fw__ctx.backend->name : "";
}
