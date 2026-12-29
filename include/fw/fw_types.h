/*
 * fw_types.h - Tipos base y reglas de ABI compartidas por todos los modulos.
 *
 * Reglas de ABI (para que C, Python/ctypes y Pascal vean exactamente lo mismo):
 *   1. Solo tipos de tamano fijo: int32_t, uint32_t, int64_t, float, double y
 *      const char* (UTF-8).
 *   2. Nada de structs por valor ni enums de C en las firmas: los "enums" son
 *      constantes int32 y los recursos son handles uint32 (0 = invalido).
 *   3. Booleanos como FwBool (int32: 0 = falso, distinto de 0 = verdadero).
 *   4. Convencion de llamada cdecl (FW_CALL). En Pascal: "cdecl; external".
 *   5. Ningun par de identificadores publicos puede ser igual ignorando
 *      mayusculas (Pascal no distingue mayusculas/minusculas).
 *   6. El usuario nunca libera memoria de la libreria: las cadenas devueltas
 *      pertenecen a fw y son validas hasta la proxima llamada.
 */
#ifndef FW_TYPES_H
#define FW_TYPES_H

#include <stdint.h>

/* ---- Exportacion de simbolos ------------------------------------------- */
#if defined(_WIN32)
#  if defined(FW_BUILD_DLL)
#    define FW_API __declspec(dllexport)
#  elif defined(FW_STATIC)
#    define FW_API
#  else
#    define FW_API __declspec(dllimport)
#  endif
#  define FW_CALL __cdecl
#else
#  define FW_API __attribute__((visibility("default")))
#  define FW_CALL
#endif

#ifdef __cplusplus
#  define FW_EXTERN_C_BEGIN extern "C" {
#  define FW_EXTERN_C_END   }
#else
#  define FW_EXTERN_C_BEGIN
#  define FW_EXTERN_C_END
#endif

/* ---- Tipos primitivos -------------------------------------------------- */
typedef int32_t  FwBool;    /* 0 = falso, !=0 = verdadero                    */
typedef uint32_t FwColor;   /* 0xRRGGBBAA                                    */

/* ---- Handles opacos (0 = invalido) ------------------------------------- *
 * Internamente: indice (24 bits) + generacion (8 bits). Un handle liberado
 * deja de ser valido y usarlo es un no-op con error, nunca un crash.        */
typedef uint32_t FwTexture;
typedef uint32_t FwFont;
typedef uint32_t FwSound;
typedef uint32_t FwMusic;
typedef uint32_t FwVoice;   /* una instancia de sonido sonando               */
typedef uint32_t FwGrid;    /* mapa de casillas (fw_grid.h)                  */
typedef uint32_t FwEmitter; /* emisor de particulas (fw_particles.h)        */
typedef uint32_t FwTween;   /* valor animado (fw_tween.h)                    */
typedef uint32_t FwTilemap; /* mapa de Tiled (fw_tilemap.h)                  */
typedef uint32_t FwBody;    /* cuerpo con fisica (fw_physics.h)              */
typedef uint32_t FwInventory; /* inventario por casillas (fw_inventory.h)     */
typedef uint32_t FwFighter; /* luchador: vida, aguante, golpes (fw_combat.h)  */
typedef uint32_t FwStats;   /* estadisticas con modificadores (fw_stats.h)    */
typedef uint32_t FwDialog;  /* conversacion con opciones (fw_dialog.h)        */
typedef uint32_t FwQuests;  /* misiones sobre un FwData (fw_quest.h)          */
typedef uint32_t FwWorld;   /* zonas con memoria (fw_world.h)                 */
typedef uint32_t FwTileset; /* como se dibuja un mapa (fw_tileset.h)          */
typedef uint32_t FwCrowd;   /* unidades que se esquivan (fw_crowd.h)          */
typedef uint32_t FwAgent;   /* una unidad de una multitud (fw_crowd.h)        */
typedef uint32_t FwProduction; /* recursos y colas de produccion (fw_production.h) */
typedef uint32_t FwTurns;   /* turnos, jugadores y puntos (fw_turns.h)        */
typedef uint32_t FwTerritory; /* de quien es cada casilla y que rinde (fw_territory.h) */
typedef uint32_t FwFlow;    /* campo de flujo (fw_flow.h)                     */
typedef uint32_t FwFog;     /* niebla de guerra (fw_fog.h)                    */
typedef uint32_t FwData;    /* datos JSON (fw_data.h)                         */
typedef uint32_t FwEntity;  /* entidad del juego (fw_entity.h)               */
typedef uint32_t FwAnimator;/* animaciones con nombre (fw_anim.h)            */
typedef uint32_t FwBrain;   /* maquina de estados para la IA (fw_brain.h)     */
typedef uint32_t FwSenses;  /* lo que un enemigo ve y oye (fw_senses.h)       */
typedef uint32_t FwCutscene; /* una escena con guion (fw_cutscene.h)          */
typedef uint32_t FwShader;   /* un shader de pixeles (fw_shader.h)            */
typedef uint32_t FwChunks;   /* mundo por pedazos (fw_chunks.h)               */
typedef uint32_t FwSkeleton; /* esqueleto animado (fw_skeleton.h)             */
typedef uint32_t FwVideo;    /* un video MPEG-1 (fw_video.h)                  */
typedef uint32_t FwRigid;    /* cuerpo rigido que gira (fw_rigid.h)           */
typedef uint32_t FwJoint;    /* union entre cuerpos rigidos (fw_rigid.h)      */
typedef uint32_t FwRng;      /* azar propio, aparte del de fw_random (fw_procgen.h) */
typedef uint32_t FwNames;
typedef uint32_t FwJob;            /* trabajo en segundo plano (fw_jobs.h) */
typedef uint32_t FwSpace;          /* grilla espacial propia (fw_space.h) */
typedef uint32_t FwWake;           /* quien piensa segun la distancia (fw_wake.h) */
typedef uint32_t FwStance;         /* posturas segun el terreno (fw_stance.h) */
typedef uint32_t FwMatter;         /* materiales, estados y leyes naturales (fw_matter.h) */
typedef uint32_t FwShop;           /* comprar, vender y recomprar (fw_shop.h) */

#define FW_FALSE 0
#define FW_TRUE  1
#define FW_NONE  0u         /* handle nulo                                   */

#endif /* FW_TYPES_H */
