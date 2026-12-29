cmake_minimum_required(VERSION 3.20)
project(fw VERSION 0.1.0 LANGUAGES C CXX)

option(FW_BUILD_TESTS    "Compilar tests"            ON)
option(FW_BUILD_EXAMPLES "Compilar ejemplos en C"    ON)
option(FW_WITH_SDL3      "Incluir backend SDL3"      ON)

set(FW_SOURCES
    src/core/fw_core.c
    src/core/fw_error.c
    src/core/fw_handles.c
    src/core/fw_time.c
    src/core/fw_window.c
    src/core/fw_graphics.c
    src/core/fw_input.c
    src/core/fw_texture.c
    src/core/fw_util.c
    src/core/fw_audio.c
    src/core/fw_music.c
    src/core/fw_text.c
    src/core/fw_files.c
    src/core/fw_iso.c
    src/core/fw_math.c
    src/core/fw_grid.c
    src/core/fw_scene.c
    src/core/fw_particles.c
    src/core/fw_tween.c
    src/core/fw_tilemap.c
    src/core/fw_tilemap_ldtk.c
    src/core/fw_physics.c
    src/core/fw_collide_tiles.c
    src/core/fw_collide_bodies.c
    src/core/fw_action.c
    src/core/fw_anim.c
    src/core/fw_debug.c
    src/core/fw_ui.c
    src/core/fw_ui_skin.c
    src/core/fw_entity.c
    src/core/fw_spatial.c
    src/core/fw_data.c
    src/core/fw_sort.c
    src/core/fw_grid_shapes.c
    src/core/fw_fog.c
    src/core/fw_minimap.c
    src/core/fw_grid_gen.c
    src/core/fw_noise.c
    src/core/fw_flow.c
    src/core/fw_select.c
    src/core/fw_camera_ctl.c
    src/core/fw_light.c
    src/core/fw_facing.c
    src/core/fw_popup.c
    src/core/fw_inventory.c
    src/core/fw_inventory_ui.c
    src/core/fw_combat.c
    src/core/fw_stats.c
    src/core/fw_dialog.c
    src/core/fw_dialog_ui.c
    src/core/fw_quest.c
    src/core/fw_world.c
    src/core/fw_tileset.c
    src/core/fw_crowd.c
    src/core/fw_production.c
    src/core/fw_turns.c
    src/core/fw_territory.c
    src/core/fw_replay.c
    src/core/fw_post.c
    src/core/fw_decal.c
    src/core/fw_weather.c
    src/core/fw_water.c
    src/core/fw_ambience.c
    src/core/fw_audio_fx.c
    src/core/fw_audio_live.c
    src/core/fw_synth.c
    src/core/fw_expr.c
    src/core/fw_brain.c
    src/core/fw_senses.c
    src/core/fw_lang.c
    src/core/fw_savegame.c
    src/core/fw_hotreload.c
    src/core/fw_pack.c
    src/core/fw_cutscene.c
    src/core/fw_view.c
    src/core/fw_shader.c
    src/core/fw_loader.c
    src/core/fw_options.c
    src/core/fw_achievement.c
    src/core/fw_atlas.c
    src/core/fw_chunks.c
    src/core/fw_lockstep.c
    src/core/fw_editor.c
    src/core/fw_skeleton.c
    src/core/fw_video.c
    src/core/fw_mods.c
    src/core/fw_snapshot.c
    src/core/fw_bidi.c
    src/core/fw_rigid.c
    src/core/fw_effects.c
    src/core/fw_link.c
    src/core/fw_replica.c
    src/core/fw_lobby.c
    src/core/fw_fixed.c
    src/core/fw_rich.c
    src/core/fw_layout.c
    src/core/fw_drag.c
    src/core/fw_procgen.c
    src/core/fw_space.c
    src/core/fw_jobs.c
    src/core/fw_access.c
    src/core/fw_subtitles.c
    src/core/fw_score.c
    src/core/fw_rollback.c
    src/core/fw_prompt.c
    src/core/fw_speech.c
    src/core/fw_blackbox.c
    src/core/fw_console.c
    src/core/fw_rewind.c
    src/core/fw_wake.c
    src/core/fw_stance.c
    src/core/fw_shop.c
    src/core/fw_matter.c
    src/core/fw_text_wrap.c
    src/core/fw_nine_slice.c
    src/core/fw_tile_shape.c
    src/core/fw_collide_slopes.c
    src/core/fw_net.c
    src/core/fw_grid_hpa.c
    src/core/fw_profile.c
    src/core/fw_rle.c
    src/core/fw_script.c
    src/core/fw_script_api.c
    src/backend/fw_backend.c
    src/backend/null/fw_backend_null.c
    src/backend/null/fw_net_loopback.c
    src/backend/net/fw_net_sockets.c
)

if(FW_WITH_SDL3)
    find_package(SDL3 CONFIG REQUIRED)
    find_package(SDL3_image CONFIG REQUIRED)
    find_package(SDL3_mixer CONFIG REQUIRED)
    find_package(SDL3_ttf CONFIG REQUIRED)
    list(APPEND FW_SOURCES src/backend/sdl3/fw_backend_sdl3.c)
    if(WIN32)
        list(APPEND FW_SOURCES src/backend/win32/fw_speech_sapi.c)   # voz de Windows (fw_speech)
        list(APPEND FW_SOURCES src/backend/win32/fw_crash_win32.c)   # cuelgues (fw_blackbox)
    endif()
endif()

# Lua 5.4 (third_party/lua, MIT): adentro de fw.dll, para fw_script.
file(GLOB FW_LUA_SOURCES third_party/lua/*.c)
add_library(fw_lua STATIC ${FW_LUA_SOURCES})
set_target_properties(fw_lua PROPERTIES C_STANDARD 99 POSITION_INDEPENDENT_CODE ON C_VISIBILITY_PRESET hidden)
if(NOT WIN32)
    target_compile_definitions(fw_lua PRIVATE LUA_USE_POSIX)
endif()

# Linux/macOS: los programas buscan libfw (y en dist, las SDL3) al lado del ejecutable
if(APPLE)
    set(CMAKE_BUILD_RPATH "@loader_path")
elseif(UNIX)
    set(CMAKE_BUILD_RPATH "$ORIGIN")
endif()

function(fw_setup target)
    target_include_directories(${target} PUBLIC include PRIVATE src third_party/lua third_party/pl_mpeg)
    target_link_libraries(${target} PRIVATE fw_lua)
    set_target_properties(${target} PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON
                                               C_VISIBILITY_PRESET hidden)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    if(FW_WITH_SDL3)
        target_compile_definitions(${target} PRIVATE FW_HAS_SDL3)
        target_link_libraries(${target} PRIVATE SDL3::SDL3 SDL3_image::SDL3_image SDL3_mixer::SDL3_mixer SDL3_ttf::SDL3_ttf)
    endif()
    if(WIN32)
        target_link_libraries(${target} PRIVATE ws2_32 ole32 dbghelp)   # red, voz, pilas (fw_blackbox)
    else()
        target_link_libraries(${target} PRIVATE m)
    endif()
endfunction()

# Libreria compartida: la que usan Python, Pascal y C.
add_library(fw SHARED ${FW_SOURCES})
fw_setup(fw)
target_compile_definitions(fw PRIVATE FW_BUILD_DLL)
if(WIN32)
    set_target_properties(fw PROPERTIES PREFIX "")      # fw.dll, no libfw.dll (en Linux: libfw.so)
endif()
if(MINGW)
    target_link_options(fw PRIVATE -static-libgcc)      # una DLL menos que distribuir
endif()
if(FW_WITH_SDL3 AND WIN32)
    # SDL3.dll junto a fw.dll: los .exe y Python la encuentran sin tocar el PATH
    # (las dependencias de SDL3_image -png, jpeg...- se empaquetan en el paso de distribucion)
    add_custom_command(TARGET fw POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different
                       $<TARGET_FILE:SDL3::SDL3-shared> $<TARGET_FILE:SDL3_image::SDL3_image>
                       $<TARGET_FILE:SDL3_mixer::SDL3_mixer> $<TARGET_FILE:SDL3_ttf::SDL3_ttf>
                       $<TARGET_FILE_DIR:fw>)
endif()

# Libreria estatica: para tests que espian el backend null.
add_library(fw_static STATIC ${FW_SOURCES})
fw_setup(fw_static)
target_compile_definitions(fw_static PUBLIC FW_STATIC)

if(FW_BUILD_TESTS)
    enable_testing()
    add_executable(test_core tests/test_core.c)
    find_package(Threads)
    target_link_libraries(test_core PRIVATE fw_static)
    if(Threads_FOUND)                     # hilos de prueba para fw_jobs
        target_link_libraries(test_core PRIVATE Threads::Threads)
        target_compile_definitions(test_core PRIVATE FW_TEST_PTHREADS=1)
    endif()
    target_include_directories(test_core PRIVATE src)
    add_test(NAME core COMMAND test_core WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
    file(COPY tests/datos DESTINATION ${CMAKE_BINARY_DIR})   # mapas de prueba (Tiled)

    # Los headers publicos deben compilar limpios en C y C++.
    add_executable(test_headers_c tests/test_headers.c)
    add_executable(test_headers_cpp tests/test_headers.cpp)
    foreach(t test_headers_c test_headers_cpp)
        target_include_directories(${t} PRIVATE include)
        target_compile_definitions(${t} PRIVATE FW_STATIC)
        target_compile_options(${t} PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endforeach()
endif()

if(FW_BUILD_EXAMPLES)
    # Cada examples/NN_nombre/main.c genera build/NN_nombre.exe
    file(GLOB FW_EXAMPLE_MAINS CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/examples/*/main.c)
    foreach(main ${FW_EXAMPLE_MAINS})
        get_filename_component(dir ${main} DIRECTORY)
        get_filename_component(name ${dir} NAME)
        if(TRUE)
            add_executable(ej_${name} ${dir}/main.c)
            target_link_libraries(ej_${name} PRIVATE fw $<$<NOT:$<PLATFORM_ID:Windows>>:m>)   # Linux: sinf, floorf... en libm
            set_target_properties(ej_${name} PROPERTIES OUTPUT_NAME ${name})
        endif()
    endforeach()
    # Juegos de prueba: juegos/<nombre>/main.c genera build/<nombre>.exe (se corren desde su carpeta)
    file(GLOB FW_GAME_MAINS CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/juegos/*/main.c)
    foreach(main ${FW_GAME_MAINS})
        get_filename_component(dir ${main} DIRECTORY)
        get_filename_component(name ${dir} NAME)
        add_executable(juego_${name} ${dir}/main.c)
        target_link_libraries(juego_${name} PRIVATE fw $<$<NOT:$<PLATFORM_ID:Windows>>:m>)
        set_target_properties(juego_${name} PROPERTIES OUTPUT_NAME ${name})
    endforeach()
endif()
