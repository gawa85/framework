/* fw_script_api.c - GENERADO por tools/gen_bindings.py: no editar.
 * Cada fw_* de la API publica como funcion global de Lua, y cada FW_* como constante. */
#include "fw/fw.h"
#include "lua.h"
#include "lauxlib.h"

void fw__script_open_api(lua_State *L);

static FwBool arg_bool(lua_State *L, int i)   /* acepta true/false o numeros */
{
    return lua_isnumber(L, i) ? lua_tonumber(L, i) != 0 : lua_toboolean(L, i);
}

static int l_fw_is_initialized(lua_State *L)
{ FwBool r = fw_is_initialized(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_quit(lua_State *L)
{ (void)L; fw_quit(); return 0; }
static int l_fw_last_error(lua_State *L)
{ const char *r = fw_last_error(); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_clear_error(lua_State *L)
{ (void)L; fw_clear_error(); return 0; }
static int l_fw_log(lua_State *L)
{ fw_log((int32_t)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); return 0; }
static int l_fw_set_log_level(lua_State *L)
{ fw_set_log_level((int32_t)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_version(lua_State *L)
{ const char *r = fw_version(); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_backend_name(lua_State *L)
{ const char *r = fw_backend_name(); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_window_set_title(lua_State *L)
{ fw_window_set_title(luaL_optstring(L, 1, NULL)); return 0; }
static int l_fw_window_set_size(lua_State *L)
{ fw_window_set_size((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_window_width(lua_State *L)
{ int32_t r = fw_window_width(); lua_pushinteger(L, r); return 1; }
static int l_fw_window_height(lua_State *L)
{ int32_t r = fw_window_height(); lua_pushinteger(L, r); return 1; }
static int l_fw_window_set_fullscreen(lua_State *L)
{ fw_window_set_fullscreen(arg_bool(L, 1)); return 0; }
static int l_fw_window_is_fullscreen(lua_State *L)
{ FwBool r = fw_window_is_fullscreen(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_window_has_focus(lua_State *L)
{ FwBool r = fw_window_has_focus(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_window_was_resized(lua_State *L)
{ FwBool r = fw_window_was_resized(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_window_set_icon(lua_State *L)
{ fw_window_set_icon(luaL_optstring(L, 1, NULL)); return 0; }
static int l_fw_window_display_width(lua_State *L)
{ int32_t r = fw_window_display_width(); lua_pushinteger(L, r); return 1; }
static int l_fw_window_display_height(lua_State *L)
{ int32_t r = fw_window_display_height(); lua_pushinteger(L, r); return 1; }
static int l_fw_set_logical_size(lua_State *L)
{ fw_set_logical_size((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3)); return 0; }
static int l_fw_screen_width(lua_State *L)
{ int32_t r = fw_screen_width(); lua_pushinteger(L, r); return 1; }
static int l_fw_screen_height(lua_State *L)
{ int32_t r = fw_screen_height(); lua_pushinteger(L, r); return 1; }
static int l_fw_set_pixel_detail(lua_State *L)
{ fw_set_pixel_detail((int32_t)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_pixel_detail(lua_State *L)
{ int32_t r = fw_pixel_detail(); lua_pushinteger(L, r); return 1; }
static int l_fw_cursor_show(lua_State *L)
{ fw_cursor_show(arg_bool(L, 1)); return 0; }
static int l_fw_rgba(lua_State *L)
{ FwColor r = fw_rgba((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3), (int32_t)luaL_checkinteger(L, 4)); lua_pushinteger(L, r); return 1; }
static int l_fw_rgb(lua_State *L)
{ FwColor r = fw_rgb((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3)); lua_pushinteger(L, r); return 1; }
static int l_fw_hsv(lua_State *L)
{ FwColor r = fw_hsv((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4)); lua_pushinteger(L, r); return 1; }
static int l_fw_color_lerp(lua_State *L)
{ FwColor r = fw_color_lerp((FwColor)luaL_checkinteger(L, 1), (FwColor)luaL_checkinteger(L, 2), (float)luaL_checknumber(L, 3)); lua_pushinteger(L, r); return 1; }
static int l_fw_set_clear_color(lua_State *L)
{ fw_set_clear_color((FwColor)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_clear(lua_State *L)
{ fw_clear((FwColor)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_set_blend_mode(lua_State *L)
{ fw_set_blend_mode((int32_t)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_save_screenshot(lua_State *L)
{ FwBool r = fw_save_screenshot(luaL_optstring(L, 1, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_draw_pixel(lua_State *L)
{ fw_draw_pixel((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (FwColor)luaL_checkinteger(L, 3)); return 0; }
static int l_fw_draw_line(lua_State *L)
{ fw_draw_line((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (FwColor)luaL_checkinteger(L, 5)); return 0; }
static int l_fw_draw_rect(lua_State *L)
{ fw_draw_rect((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (FwColor)luaL_checkinteger(L, 5)); return 0; }
static int l_fw_fill_rect(lua_State *L)
{ fw_fill_rect((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (FwColor)luaL_checkinteger(L, 5)); return 0; }
static int l_fw_draw_circle(lua_State *L)
{ fw_draw_circle((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (FwColor)luaL_checkinteger(L, 4)); return 0; }
static int l_fw_fill_circle(lua_State *L)
{ fw_fill_circle((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (FwColor)luaL_checkinteger(L, 4)); return 0; }
static int l_fw_fill_triangle(lua_State *L)
{ fw_fill_triangle((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5), (float)luaL_checknumber(L, 6), (FwColor)luaL_checkinteger(L, 7)); return 0; }
static int l_fw_camera_set(lua_State *L)
{ fw_camera_set((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4)); return 0; }
static int l_fw_camera_reset(lua_State *L)
{ (void)L; fw_camera_reset(); return 0; }
static int l_fw_screen_to_world_x(lua_State *L)
{ float r = fw_screen_to_world_x((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2)); lua_pushnumber(L, r); return 1; }
static int l_fw_screen_to_world_y(lua_State *L)
{ float r = fw_screen_to_world_y((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2)); lua_pushnumber(L, r); return 1; }
static int l_fw_clip_set(lua_State *L)
{ fw_clip_set((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3), (int32_t)luaL_checkinteger(L, 4)); return 0; }
static int l_fw_clip_reset(lua_State *L)
{ (void)L; fw_clip_reset(); return 0; }
static int l_fw_texture_load(lua_State *L)
{ FwTexture r = fw_texture_load(luaL_optstring(L, 1, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_texture_create(lua_State *L)
{ FwTexture r = fw_texture_create((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_texture_free(lua_State *L)
{ fw_texture_free((FwTexture)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_texture_is_valid(lua_State *L)
{ FwBool r = fw_texture_is_valid((FwTexture)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_texture_width(lua_State *L)
{ int32_t r = fw_texture_width((FwTexture)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_texture_height(lua_State *L)
{ int32_t r = fw_texture_height((FwTexture)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_texture_set_filter(lua_State *L)
{ fw_texture_set_filter((FwTexture)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_draw_texture(lua_State *L)
{ fw_draw_texture((FwTexture)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_draw_texture_ex(lua_State *L)
{ fw_draw_texture_ex((FwTexture)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5), (float)luaL_checknumber(L, 6), (float)luaL_checknumber(L, 7), (float)luaL_checknumber(L, 8), (float)luaL_checknumber(L, 9), (float)luaL_checknumber(L, 10), (float)luaL_checknumber(L, 11), (float)luaL_checknumber(L, 12), (int32_t)luaL_checkinteger(L, 13), (FwColor)luaL_checkinteger(L, 14)); return 0; }
static int l_fw_draw_frame(lua_State *L)
{ fw_draw_frame((FwTexture)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3), (int32_t)luaL_checkinteger(L, 4), (float)luaL_checknumber(L, 5), (float)luaL_checknumber(L, 6), (int32_t)luaL_checkinteger(L, 7)); return 0; }
static int l_fw_draw_nine_slice(lua_State *L)
{ fw_draw_nine_slice((FwTexture)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5), (float)luaL_checknumber(L, 6), (float)luaL_checknumber(L, 7), (float)luaL_checknumber(L, 8), (float)luaL_checknumber(L, 9), (float)luaL_checknumber(L, 10), (FwColor)luaL_checkinteger(L, 11)); return 0; }
static int l_fw_target_set(lua_State *L)
{ fw_target_set((FwTexture)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_is_key_down(lua_State *L)
{ FwBool r = fw_is_key_down((int32_t)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_was_key_pressed(lua_State *L)
{ FwBool r = fw_was_key_pressed((int32_t)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_was_key_released(lua_State *L)
{ FwBool r = fw_was_key_released((int32_t)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_last_key_pressed(lua_State *L)
{ int32_t r = fw_last_key_pressed(); lua_pushinteger(L, r); return 1; }
static int l_fw_axis_x(lua_State *L)
{ float r = fw_axis_x(); lua_pushnumber(L, r); return 1; }
static int l_fw_axis_y(lua_State *L)
{ float r = fw_axis_y(); lua_pushnumber(L, r); return 1; }
static int l_fw_text_input_start(lua_State *L)
{ (void)L; fw_text_input_start(); return 0; }
static int l_fw_text_input_stop(lua_State *L)
{ (void)L; fw_text_input_stop(); return 0; }
static int l_fw_text_input_get(lua_State *L)
{ const char *r = fw_text_input_get(); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_mouse_x(lua_State *L)
{ float r = fw_mouse_x(); lua_pushnumber(L, r); return 1; }
static int l_fw_mouse_y(lua_State *L)
{ float r = fw_mouse_y(); lua_pushnumber(L, r); return 1; }
static int l_fw_mouse_dx(lua_State *L)
{ float r = fw_mouse_dx(); lua_pushnumber(L, r); return 1; }
static int l_fw_mouse_dy(lua_State *L)
{ float r = fw_mouse_dy(); lua_pushnumber(L, r); return 1; }
static int l_fw_mouse_wheel(lua_State *L)
{ float r = fw_mouse_wheel(); lua_pushnumber(L, r); return 1; }
static int l_fw_is_mouse_down(lua_State *L)
{ FwBool r = fw_is_mouse_down((int32_t)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_was_mouse_pressed(lua_State *L)
{ FwBool r = fw_was_mouse_pressed((int32_t)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_was_mouse_released(lua_State *L)
{ FwBool r = fw_was_mouse_released((int32_t)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_pad_is_connected(lua_State *L)
{ FwBool r = fw_pad_is_connected((int32_t)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_is_pad_down(lua_State *L)
{ FwBool r = fw_is_pad_down((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_was_pad_pressed(lua_State *L)
{ FwBool r = fw_was_pad_pressed((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_was_pad_released(lua_State *L)
{ FwBool r = fw_was_pad_released((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_pad_axis(lua_State *L)
{ float r = fw_pad_axis((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushnumber(L, r); return 1; }
static int l_fw_pad_rumble(lua_State *L)
{ fw_pad_rumble((int32_t)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (int32_t)luaL_checkinteger(L, 3)); return 0; }
static int l_fw_audio_set_master_volume(lua_State *L)
{ fw_audio_set_master_volume((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_audio_master_volume(lua_State *L)
{ float r = fw_audio_master_volume(); lua_pushnumber(L, r); return 1; }
static int l_fw_audio_set_group_volume(lua_State *L)
{ fw_audio_set_group_volume((int32_t)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_audio_group_volume(lua_State *L)
{ float r = fw_audio_group_volume((int32_t)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_audio_set_listener(lua_State *L)
{ fw_audio_set_listener((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_audio_listener_auto(lua_State *L)
{ (void)L; fw_audio_listener_auto(); return 0; }
static int l_fw_audio_set_hearing_range(lua_State *L)
{ fw_audio_set_hearing_range((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_audio_set_reverb(lua_State *L)
{ fw_audio_set_reverb((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_audio_set_muffle(lua_State *L)
{ fw_audio_set_muffle((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_audio_reverb(lua_State *L)
{ float r = fw_audio_reverb(); lua_pushnumber(L, r); return 1; }
static int l_fw_audio_reverb_room(lua_State *L)
{ float r = fw_audio_reverb_room(); lua_pushnumber(L, r); return 1; }
static int l_fw_audio_muffle(lua_State *L)
{ float r = fw_audio_muffle(); lua_pushnumber(L, r); return 1; }
static int l_fw_audio_stun(lua_State *L)
{ fw_audio_stun((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_audio_stun_level(lua_State *L)
{ float r = fw_audio_stun_level(); lua_pushnumber(L, r); return 1; }
static int l_fw_audio_set_ducking(lua_State *L)
{ fw_audio_set_ducking((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_audio_duck_level(lua_State *L)
{ float r = fw_audio_duck_level(); lua_pushnumber(L, r); return 1; }
static int l_fw_audio_set_speed(lua_State *L)
{ fw_audio_set_speed((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_audio_speed(lua_State *L)
{ float r = fw_audio_speed(); lua_pushnumber(L, r); return 1; }
static int l_fw_audio_follow_time_scale(lua_State *L)
{ fw_audio_follow_time_scale(arg_bool(L, 1)); return 0; }
static int l_fw_sound_load(lua_State *L)
{ FwSound r = fw_sound_load(luaL_optstring(L, 1, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_sound_synth(lua_State *L)
{ FwSound r = fw_sound_synth(luaL_optstring(L, 1, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_sound_sequence(lua_State *L)
{ FwSound r = fw_sound_sequence(luaL_optstring(L, 1, NULL), luaL_optstring(L, 2, NULL), (float)luaL_checknumber(L, 3), (int32_t)luaL_checkinteger(L, 4)); lua_pushinteger(L, r); return 1; }
static int l_fw_sound_free(lua_State *L)
{ fw_sound_free((FwSound)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_sound_set_group(lua_State *L)
{ fw_sound_set_group((FwSound)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_sound_set_variation(lua_State *L)
{ fw_sound_set_variation((FwSound)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_sound_set_max_voices(lua_State *L)
{ fw_sound_set_max_voices((FwSound)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_sound_play(lua_State *L)
{ FwVoice r = fw_sound_play((FwSound)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_sound_play_ex(lua_State *L)
{ FwVoice r = fw_sound_play_ex((FwSound)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), arg_bool(L, 5)); lua_pushinteger(L, r); return 1; }
static int l_fw_sound_play_at(lua_State *L)
{ FwVoice r = fw_sound_play_at((FwSound)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); lua_pushinteger(L, r); return 1; }
static int l_fw_voice_stop(lua_State *L)
{ fw_voice_stop((FwVoice)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_voice_set_volume(lua_State *L)
{ fw_voice_set_volume((FwVoice)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_voice_set_position(lua_State *L)
{ fw_voice_set_position((FwVoice)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_voice_is_playing(lua_State *L)
{ FwBool r = fw_voice_is_playing((FwVoice)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_voice_set_muffle(lua_State *L)
{ fw_voice_set_muffle((FwVoice)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_voice_set_radio(lua_State *L)
{ fw_voice_set_radio((FwVoice)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_sound_stop_all(lua_State *L)
{ (void)L; fw_sound_stop_all(); return 0; }
static int l_fw_music_load(lua_State *L)
{ FwMusic r = fw_music_load(luaL_optstring(L, 1, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_music_free(lua_State *L)
{ fw_music_free((FwMusic)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_music_play(lua_State *L)
{ fw_music_play((FwMusic)luaL_checkinteger(L, 1), arg_bool(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_music_crossfade(lua_State *L)
{ fw_music_crossfade((FwMusic)luaL_checkinteger(L, 1), arg_bool(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_music_stop(lua_State *L)
{ fw_music_stop((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_music_pause(lua_State *L)
{ (void)L; fw_music_pause(); return 0; }
static int l_fw_music_resume(lua_State *L)
{ (void)L; fw_music_resume(); return 0; }
static int l_fw_music_set_volume(lua_State *L)
{ fw_music_set_volume((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_music_is_playing(lua_State *L)
{ FwBool r = fw_music_is_playing(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_music_current(lua_State *L)
{ FwMusic r = fw_music_current(); lua_pushinteger(L, r); return 1; }
static int l_fw_draw_debug_text(lua_State *L)
{ fw_draw_debug_text(luaL_optstring(L, 1, NULL), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (FwColor)luaL_checkinteger(L, 4)); return 0; }
static int l_fw_font_load(lua_State *L)
{ FwFont r = fw_font_load(luaL_optstring(L, 1, NULL), (float)luaL_checknumber(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_font_free(lua_State *L)
{ fw_font_free((FwFont)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_draw_text(lua_State *L)
{ fw_draw_text((FwFont)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (FwColor)luaL_checkinteger(L, 5)); return 0; }
static int l_fw_text_width(lua_State *L)
{ int32_t r = fw_text_width((FwFont)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_text_height(lua_State *L)
{ int32_t r = fw_text_height((FwFont)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_draw_text_aligned(lua_State *L)
{ fw_draw_text_aligned((FwFont)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (int32_t)luaL_checkinteger(L, 5), (FwColor)luaL_checkinteger(L, 6)); return 0; }
static int l_fw_draw_text_wrapped(lua_State *L)
{ int32_t r = fw_draw_text_wrapped((FwFont)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5), (int32_t)luaL_checkinteger(L, 6), (FwColor)luaL_checkinteger(L, 7)); lua_pushinteger(L, r); return 1; }
static int l_fw_text_wrap_height(lua_State *L)
{ int32_t r = fw_text_wrap_height((FwFont)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), (float)luaL_checknumber(L, 3)); lua_pushinteger(L, r); return 1; }
static int l_fw_text_line_height(lua_State *L)
{ int32_t r = fw_text_line_height((FwFont)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_font_set_direction(lua_State *L)
{ fw_font_set_direction((FwFont)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_font_direction(lua_State *L)
{ int32_t r = fw_font_direction((FwFont)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_font_add_fallback(lua_State *L)
{ FwBool r = fw_font_add_fallback((FwFont)luaL_checkinteger(L, 1), (FwFont)luaL_checkinteger(L, 2)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_font_remove_fallback(lua_State *L)
{ fw_font_remove_fallback((FwFont)luaL_checkinteger(L, 1), (FwFont)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_text_direction(lua_State *L)
{ int32_t r = fw_text_direction(luaL_optstring(L, 1, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_text_visual(lua_State *L)
{ const char *r = fw_text_visual(luaL_optstring(L, 1, NULL), (int32_t)luaL_checkinteger(L, 2)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_delta(lua_State *L)
{ float r = fw_delta(); lua_pushnumber(L, r); return 1; }
static int l_fw_delta_unscaled(lua_State *L)
{ float r = fw_delta_unscaled(); lua_pushnumber(L, r); return 1; }
static int l_fw_time(lua_State *L)
{ double r = fw_time(); lua_pushnumber(L, r); return 1; }
static int l_fw_fps(lua_State *L)
{ int32_t r = fw_fps(); lua_pushinteger(L, r); return 1; }
static int l_fw_frame_count(lua_State *L)
{ int64_t r = fw_frame_count(); lua_pushinteger(L, r); return 1; }
static int l_fw_set_target_fps(lua_State *L)
{ fw_set_target_fps((int32_t)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_set_time_scale(lua_State *L)
{ fw_set_time_scale((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_time_scale(lua_State *L)
{ float r = fw_time_scale(); lua_pushnumber(L, r); return 1; }
static int l_fw_time_freeze(lua_State *L)
{ fw_time_freeze((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_time_is_frozen(lua_State *L)
{ FwBool r = fw_time_is_frozen(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_sleep_ms(lua_State *L)
{ fw_sleep_ms((int32_t)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_set_fixed_step(lua_State *L)
{ fw_set_fixed_step((int32_t)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_fixed_update(lua_State *L)
{ FwBool r = fw_fixed_update(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_fixed_delta(lua_State *L)
{ float r = fw_fixed_delta(); lua_pushnumber(L, r); return 1; }
static int l_fw_fixed_alpha(lua_State *L)
{ float r = fw_fixed_alpha(); lua_pushnumber(L, r); return 1; }
static int l_fw_fixed_tick(lua_State *L)
{ int64_t r = fw_fixed_tick(); lua_pushinteger(L, r); return 1; }
static int l_fw_random_seed(lua_State *L)
{ fw_random_seed((uint32_t)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_random_randomize(lua_State *L)
{ uint32_t r = fw_random_randomize(); lua_pushinteger(L, r); return 1; }
static int l_fw_random_state(lua_State *L)
{ uint32_t r = fw_random_state(); lua_pushinteger(L, r); return 1; }
static int l_fw_random_int(lua_State *L)
{ int32_t r = fw_random_int((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_random_float(lua_State *L)
{ float r = fw_random_float((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2)); lua_pushnumber(L, r); return 1; }
static int l_fw_random_pick(lua_State *L)
{ int32_t r = fw_random_pick(luaL_optstring(L, 1, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_noise_seed(lua_State *L)
{ fw_noise_seed((uint32_t)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_noise(lua_State *L)
{ float r = fw_noise((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2)); lua_pushnumber(L, r); return 1; }
static int l_fw_noise_fractal(lua_State *L)
{ float r = fw_noise_fractal((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (int32_t)luaL_checkinteger(L, 3)); lua_pushnumber(L, r); return 1; }
static int l_fw_rects_overlap(lua_State *L)
{ FwBool r = fw_rects_overlap((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5), (float)luaL_checknumber(L, 6), (float)luaL_checknumber(L, 7), (float)luaL_checknumber(L, 8)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_circles_overlap(lua_State *L)
{ FwBool r = fw_circles_overlap((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5), (float)luaL_checknumber(L, 6)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_point_in_rect(lua_State *L)
{ FwBool r = fw_point_in_rect((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5), (float)luaL_checknumber(L, 6)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_base_path(lua_State *L)
{ const char *r = fw_base_path(); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_save_path(lua_State *L)
{ const char *r = fw_save_path(luaL_optstring(L, 1, NULL), luaL_optstring(L, 2, NULL)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_file_exists(lua_State *L)
{ FwBool r = fw_file_exists(luaL_optstring(L, 1, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_file_read_text(lua_State *L)
{ const char *r = fw_file_read_text(luaL_optstring(L, 1, NULL)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_file_write_text(lua_State *L)
{ FwBool r = fw_file_write_text(luaL_optstring(L, 1, NULL), luaL_optstring(L, 2, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_parse_number(lua_State *L)
{ float r = fw_parse_number(luaL_optstring(L, 1, NULL), (float)luaL_checknumber(L, 2)); lua_pushnumber(L, r); return 1; }
static int l_fw_lerp(lua_State *L)
{ float r = fw_lerp((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); lua_pushnumber(L, r); return 1; }
static int l_fw_clamp(lua_State *L)
{ float r = fw_clamp((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); lua_pushnumber(L, r); return 1; }
static int l_fw_distance(lua_State *L)
{ float r = fw_distance((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4)); lua_pushnumber(L, r); return 1; }
static int l_fw_angle_to(lua_State *L)
{ float r = fw_angle_to((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4)); lua_pushnumber(L, r); return 1; }
static int l_fw_dir_x(lua_State *L)
{ float r = fw_dir_x((float)luaL_checknumber(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_dir_y(lua_State *L)
{ float r = fw_dir_y((float)luaL_checknumber(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_angle_difference(lua_State *L)
{ float r = fw_angle_difference((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2)); lua_pushnumber(L, r); return 1; }
static int l_fw_rotate_towards(lua_State *L)
{ float r = fw_rotate_towards((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); lua_pushnumber(L, r); return 1; }
static int l_fw_move_towards(lua_State *L)
{ float r = fw_move_towards((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); lua_pushnumber(L, r); return 1; }
static int l_fw_move_towards_x(lua_State *L)
{ float r = fw_move_towards_x((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5)); lua_pushnumber(L, r); return 1; }
static int l_fw_move_towards_y(lua_State *L)
{ float r = fw_move_towards_y((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5)); lua_pushnumber(L, r); return 1; }
static int l_fw_camera_follow(lua_State *L)
{ fw_camera_follow((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_camera_set_bounds(lua_State *L)
{ fw_camera_set_bounds((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4)); return 0; }
static int l_fw_camera_x(lua_State *L)
{ float r = fw_camera_x(); lua_pushnumber(L, r); return 1; }
static int l_fw_camera_y(lua_State *L)
{ float r = fw_camera_y(); lua_pushnumber(L, r); return 1; }
static int l_fw_camera_zoom(lua_State *L)
{ float r = fw_camera_zoom(); lua_pushnumber(L, r); return 1; }
static int l_fw_camera_edge_scroll(lua_State *L)
{ fw_camera_edge_scroll((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_camera_set_deadzone(lua_State *L)
{ fw_camera_set_deadzone((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_camera_shake(lua_State *L)
{ fw_camera_shake((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_camera_is_shaking(lua_State *L)
{ FwBool r = fw_camera_is_shaking(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_camera_drag(lua_State *L)
{ fw_camera_drag((int32_t)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_iso_setup(lua_State *L)
{ fw_iso_setup((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_iso_set_origin(lua_State *L)
{ fw_iso_set_origin((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_iso_set_reveal(lua_State *L)
{ fw_iso_set_reveal((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5)); return 0; }
static int l_fw_iso_to_world_x(lua_State *L)
{ float r = fw_iso_to_world_x((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); lua_pushnumber(L, r); return 1; }
static int l_fw_iso_to_world_y(lua_State *L)
{ float r = fw_iso_to_world_y((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); lua_pushnumber(L, r); return 1; }
static int l_fw_iso_col_at(lua_State *L)
{ float r = fw_iso_col_at((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2)); lua_pushnumber(L, r); return 1; }
static int l_fw_iso_row_at(lua_State *L)
{ float r = fw_iso_row_at((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2)); lua_pushnumber(L, r); return 1; }
static int l_fw_iso_mouse_col(lua_State *L)
{ int32_t r = fw_iso_mouse_col(); lua_pushinteger(L, r); return 1; }
static int l_fw_iso_mouse_row(lua_State *L)
{ int32_t r = fw_iso_mouse_row(); lua_pushinteger(L, r); return 1; }
static int l_fw_iso_draw_floor(lua_State *L)
{ fw_iso_draw_floor((FwTexture)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_iso_draw_block(lua_State *L)
{ fw_iso_draw_block((FwTexture)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4)); return 0; }
static int l_fw_iso_draw_sprite(lua_State *L)
{ fw_iso_draw_sprite((FwTexture)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (int32_t)luaL_checkinteger(L, 5)); return 0; }
static int l_fw_iso_draw_frame(lua_State *L)
{ fw_iso_draw_frame((FwTexture)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3), (int32_t)luaL_checkinteger(L, 4), (float)luaL_checknumber(L, 5), (float)luaL_checknumber(L, 6), (float)luaL_checknumber(L, 7), (int32_t)luaL_checkinteger(L, 8)); return 0; }
static int l_fw_iso_draw_anim(lua_State *L)
{ fw_iso_draw_anim((FwAnimator)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (int32_t)luaL_checkinteger(L, 5)); return 0; }
static int l_fw_iso_draw_diamond(lua_State *L)
{ fw_iso_draw_diamond((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (FwColor)luaL_checkinteger(L, 4), arg_bool(L, 5)); return 0; }
static int l_fw_iso_draw_box(lua_State *L)
{ fw_iso_draw_box((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5), (FwColor)luaL_checkinteger(L, 6)); return 0; }
static int l_fw_iso_flush(lua_State *L)
{ (void)L; fw_iso_flush(); return 0; }
static int l_fw_grid_create(lua_State *L)
{ FwGrid r = fw_grid_create((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3)); lua_pushinteger(L, r); return 1; }
static int l_fw_grid_load(lua_State *L)
{ FwGrid r = fw_grid_load(luaL_optstring(L, 1, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_grid_from_text(lua_State *L)
{ FwGrid r = fw_grid_from_text(luaL_optstring(L, 1, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_grid_save(lua_State *L)
{ FwBool r = fw_grid_save((FwGrid)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_grid_free(lua_State *L)
{ fw_grid_free((FwGrid)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_grid_cols(lua_State *L)
{ int32_t r = fw_grid_cols((FwGrid)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_grid_rows(lua_State *L)
{ int32_t r = fw_grid_rows((FwGrid)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_grid_get(lua_State *L)
{ int32_t r = fw_grid_get((FwGrid)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3)); lua_pushinteger(L, r); return 1; }
static int l_fw_grid_set(lua_State *L)
{ fw_grid_set((FwGrid)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3), (int32_t)luaL_checkinteger(L, 4)); return 0; }
static int l_fw_grid_is(lua_State *L)
{ FwBool r = fw_grid_is((FwGrid)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3), luaL_optstring(L, 4, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_grid_inside(lua_State *L)
{ FwBool r = fw_grid_inside((FwGrid)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_grid_find_col(lua_State *L)
{ int32_t r = fw_grid_find_col((FwGrid)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_grid_find_row(lua_State *L)
{ int32_t r = fw_grid_find_row((FwGrid)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_grid_find_path(lua_State *L)
{ int32_t r = fw_grid_find_path((FwGrid)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3), (int32_t)luaL_checkinteger(L, 4), (int32_t)luaL_checkinteger(L, 5), luaL_optstring(L, 6, NULL), arg_bool(L, 7)); lua_pushinteger(L, r); return 1; }
static int l_fw_grid_find_path_fast(lua_State *L)
{ int32_t r = fw_grid_find_path_fast((FwGrid)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3), (int32_t)luaL_checkinteger(L, 4), (int32_t)luaL_checkinteger(L, 5), luaL_optstring(L, 6, NULL), arg_bool(L, 7)); lua_pushinteger(L, r); return 1; }
static int l_fw_grid_prepare_paths(lua_State *L)
{ fw_grid_prepare_paths((FwGrid)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), arg_bool(L, 3)); return 0; }
static int l_fw_grid_set_cluster_size(lua_State *L)
{ fw_grid_set_cluster_size((FwGrid)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_grid_to_data(lua_State *L)
{ FwBool r = fw_grid_to_data((FwGrid)luaL_checkinteger(L, 1), (FwData)luaL_checkinteger(L, 2), luaL_optstring(L, 3, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_grid_from_data(lua_State *L)
{ FwGrid r = fw_grid_from_data((FwData)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_path_col(lua_State *L)
{ int32_t r = fw_path_col((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_path_row(lua_State *L)
{ int32_t r = fw_path_row((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_grid_set_shape(lua_State *L)
{ fw_grid_set_shape((FwGrid)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_grid_shape(lua_State *L)
{ int32_t r = fw_grid_shape((FwGrid)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_grid_set_cell_size(lua_State *L)
{ fw_grid_set_cell_size((FwGrid)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_grid_set_origin(lua_State *L)
{ fw_grid_set_origin((FwGrid)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_grid_cell_x(lua_State *L)
{ float r = fw_grid_cell_x((FwGrid)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3)); lua_pushnumber(L, r); return 1; }
static int l_fw_grid_cell_y(lua_State *L)
{ float r = fw_grid_cell_y((FwGrid)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3)); lua_pushnumber(L, r); return 1; }
static int l_fw_grid_col_at(lua_State *L)
{ int32_t r = fw_grid_col_at((FwGrid)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); lua_pushinteger(L, r); return 1; }
static int l_fw_grid_row_at(lua_State *L)
{ int32_t r = fw_grid_row_at((FwGrid)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); lua_pushinteger(L, r); return 1; }
static int l_fw_grid_mouse_col(lua_State *L)
{ int32_t r = fw_grid_mouse_col((FwGrid)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_grid_mouse_row(lua_State *L)
{ int32_t r = fw_grid_mouse_row((FwGrid)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_grid_draw_cell(lua_State *L)
{ fw_grid_draw_cell((FwGrid)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3), (FwColor)luaL_checkinteger(L, 4), arg_bool(L, 5)); return 0; }
static int l_fw_grid_directions(lua_State *L)
{ int32_t r = fw_grid_directions((FwGrid)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_grid_neighbor_col(lua_State *L)
{ int32_t r = fw_grid_neighbor_col((FwGrid)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3), (int32_t)luaL_checkinteger(L, 4)); lua_pushinteger(L, r); return 1; }
static int l_fw_grid_neighbor_row(lua_State *L)
{ int32_t r = fw_grid_neighbor_row((FwGrid)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3), (int32_t)luaL_checkinteger(L, 4)); lua_pushinteger(L, r); return 1; }
static int l_fw_grid_distance(lua_State *L)
{ int32_t r = fw_grid_distance((FwGrid)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3), (int32_t)luaL_checkinteger(L, 4), (int32_t)luaL_checkinteger(L, 5)); lua_pushinteger(L, r); return 1; }
static int l_fw_grid_can_see(lua_State *L)
{ FwBool r = fw_grid_can_see((FwGrid)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3), (int32_t)luaL_checkinteger(L, 4), (int32_t)luaL_checkinteger(L, 5), luaL_optstring(L, 6, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_grid_set_cost(lua_State *L)
{ fw_grid_set_cost((FwGrid)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), (int32_t)luaL_checkinteger(L, 3)); return 0; }
static int l_fw_grid_cost(lua_State *L)
{ int32_t r = fw_grid_cost((FwGrid)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3)); lua_pushinteger(L, r); return 1; }
static int l_fw_path_cost(lua_State *L)
{ float r = fw_path_cost(); lua_pushnumber(L, r); return 1; }
static int l_fw_path_step_cost(lua_State *L)
{ float r = fw_path_step_cost((int32_t)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_path_steps_within(lua_State *L)
{ int32_t r = fw_path_steps_within((float)luaL_checknumber(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_grid_reach(lua_State *L)
{ int32_t r = fw_grid_reach((FwGrid)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3), (float)luaL_checknumber(L, 4), luaL_optstring(L, 5, NULL), arg_bool(L, 6)); lua_pushinteger(L, r); return 1; }
static int l_fw_reach_col(lua_State *L)
{ int32_t r = fw_reach_col((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_reach_row(lua_State *L)
{ int32_t r = fw_reach_row((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_reach_cost(lua_State *L)
{ float r = fw_reach_cost((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushnumber(L, r); return 1; }
static int l_fw_reach_contains(lua_State *L)
{ FwBool r = fw_reach_contains((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_grid_area_is(lua_State *L)
{ FwBool r = fw_grid_area_is((FwGrid)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3), (int32_t)luaL_checkinteger(L, 4), (int32_t)luaL_checkinteger(L, 5), luaL_optstring(L, 6, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_grid_fill_area(lua_State *L)
{ fw_grid_fill_area((FwGrid)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3), (int32_t)luaL_checkinteger(L, 4), (int32_t)luaL_checkinteger(L, 5), (int32_t)luaL_checkinteger(L, 6)); return 0; }
static int l_fw_grid_draw_footprint(lua_State *L)
{ FwBool r = fw_grid_draw_footprint((FwGrid)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3), (int32_t)luaL_checkinteger(L, 4), (int32_t)luaL_checkinteger(L, 5), luaL_optstring(L, 6, NULL), (FwColor)luaL_checkinteger(L, 7), (FwColor)luaL_checkinteger(L, 8)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_grid_set_color(lua_State *L)
{ fw_grid_set_color((FwGrid)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), (FwColor)luaL_checkinteger(L, 3)); return 0; }
static int l_fw_grid_draw(lua_State *L)
{ fw_grid_draw((FwGrid)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_grid_world_width(lua_State *L)
{ float r = fw_grid_world_width((FwGrid)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_grid_world_height(lua_State *L)
{ float r = fw_grid_world_height((FwGrid)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_grid_generate(lua_State *L)
{ fw_grid_generate((FwGrid)luaL_checkinteger(L, 1), (uint32_t)luaL_checkinteger(L, 2), (float)luaL_checknumber(L, 3), luaL_optstring(L, 4, NULL)); return 0; }
static int l_fw_grid_noise(lua_State *L)
{ fw_grid_noise((FwGrid)luaL_checkinteger(L, 1), (uint32_t)luaL_checkinteger(L, 2), (float)luaL_checknumber(L, 3), luaL_optstring(L, 4, NULL)); return 0; }
static int l_fw_grid_cave(lua_State *L)
{ fw_grid_cave((FwGrid)luaL_checkinteger(L, 1), (uint32_t)luaL_checkinteger(L, 2), (float)luaL_checknumber(L, 3), luaL_optstring(L, 4, NULL), luaL_optstring(L, 5, NULL), (int32_t)luaL_checkinteger(L, 6)); return 0; }
static int l_fw_grid_dungeon(lua_State *L)
{ int32_t r = fw_grid_dungeon((FwGrid)luaL_checkinteger(L, 1), (uint32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3), (int32_t)luaL_checkinteger(L, 4), (int32_t)luaL_checkinteger(L, 5), luaL_optstring(L, 6, NULL), luaL_optstring(L, 7, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_room_count(lua_State *L)
{ int32_t r = fw_room_count(); lua_pushinteger(L, r); return 1; }
static int l_fw_room_col(lua_State *L)
{ int32_t r = fw_room_col((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_room_row(lua_State *L)
{ int32_t r = fw_room_row((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_room_cols(lua_State *L)
{ int32_t r = fw_room_cols((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_room_rows(lua_State *L)
{ int32_t r = fw_room_rows((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_room_center_col(lua_State *L)
{ int32_t r = fw_room_center_col((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_room_center_row(lua_State *L)
{ int32_t r = fw_room_center_row((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_dungeon_reserve(lua_State *L)
{ int32_t r = fw_dungeon_reserve((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_dungeon_set_corridor_width(lua_State *L)
{ fw_dungeon_set_corridor_width((int32_t)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_room_reserved(lua_State *L)
{ int32_t r = fw_room_reserved((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_room_find_reserved(lua_State *L)
{ int32_t r = fw_room_find_reserved((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_grid_stamp(lua_State *L)
{ FwBool r = fw_grid_stamp((FwGrid)luaL_checkinteger(L, 1), (FwGrid)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3), (int32_t)luaL_checkinteger(L, 4), luaL_optstring(L, 5, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_scene_go(lua_State *L)
{ fw_scene_go((int32_t)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_scene_current(lua_State *L)
{ int32_t r = fw_scene_current(); lua_pushinteger(L, r); return 1; }
static int l_fw_scene_previous(lua_State *L)
{ int32_t r = fw_scene_previous(); lua_pushinteger(L, r); return 1; }
static int l_fw_scene_entered(lua_State *L)
{ FwBool r = fw_scene_entered(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_scene_time(lua_State *L)
{ float r = fw_scene_time(); lua_pushnumber(L, r); return 1; }
static int l_fw_scene_changing(lua_State *L)
{ FwBool r = fw_scene_changing(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_scene_set_fade(lua_State *L)
{ fw_scene_set_fade((float)luaL_checknumber(L, 1), (FwColor)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_scene_push(lua_State *L)
{ fw_scene_push((int32_t)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_scene_pop(lua_State *L)
{ (void)L; fw_scene_pop(); return 0; }
static int l_fw_scene_below(lua_State *L)
{ int32_t r = fw_scene_below(); lua_pushinteger(L, r); return 1; }
static int l_fw_emitter_create(lua_State *L)
{ FwEmitter r = fw_emitter_create((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_emitter_free(lua_State *L)
{ fw_emitter_free((FwEmitter)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_emitter_set_position(lua_State *L)
{ fw_emitter_set_position((FwEmitter)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_emitter_set_area(lua_State *L)
{ fw_emitter_set_area((FwEmitter)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_emitter_set_rate(lua_State *L)
{ fw_emitter_set_rate((FwEmitter)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_emitter_set_direction(lua_State *L)
{ fw_emitter_set_direction((FwEmitter)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_emitter_set_speed(lua_State *L)
{ fw_emitter_set_speed((FwEmitter)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_emitter_set_life(lua_State *L)
{ fw_emitter_set_life((FwEmitter)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_emitter_set_size(lua_State *L)
{ fw_emitter_set_size((FwEmitter)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_emitter_set_colors(lua_State *L)
{ fw_emitter_set_colors((FwEmitter)luaL_checkinteger(L, 1), (FwColor)luaL_checkinteger(L, 2), (FwColor)luaL_checkinteger(L, 3)); return 0; }
static int l_fw_emitter_set_gravity(lua_State *L)
{ fw_emitter_set_gravity((FwEmitter)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_emitter_set_texture(lua_State *L)
{ fw_emitter_set_texture((FwEmitter)luaL_checkinteger(L, 1), (FwTexture)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_emitter_set_additive(lua_State *L)
{ fw_emitter_set_additive((FwEmitter)luaL_checkinteger(L, 1), arg_bool(L, 2)); return 0; }
static int l_fw_emitter_burst(lua_State *L)
{ fw_emitter_burst((FwEmitter)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_emitter_clear(lua_State *L)
{ fw_emitter_clear((FwEmitter)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_emitter_count(lua_State *L)
{ int32_t r = fw_emitter_count((FwEmitter)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_emitter_draw(lua_State *L)
{ fw_emitter_draw((FwEmitter)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_ease(lua_State *L)
{ float r = fw_ease((int32_t)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); lua_pushnumber(L, r); return 1; }
static int l_fw_tween_create(lua_State *L)
{ FwTween r = fw_tween_create((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (int32_t)luaL_checkinteger(L, 4), (int32_t)luaL_checkinteger(L, 5)); lua_pushinteger(L, r); return 1; }
static int l_fw_tween_free(lua_State *L)
{ fw_tween_free((FwTween)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_tween_value(lua_State *L)
{ float r = fw_tween_value((FwTween)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_tween_progress(lua_State *L)
{ float r = fw_tween_progress((FwTween)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_tween_done(lua_State *L)
{ FwBool r = fw_tween_done((FwTween)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_tween_restart(lua_State *L)
{ fw_tween_restart((FwTween)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_tween_set_delay(lua_State *L)
{ fw_tween_set_delay((FwTween)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_tween_set_range(lua_State *L)
{ fw_tween_set_range((FwTween)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_tilemap_load(lua_State *L)
{ FwTilemap r = fw_tilemap_load(luaL_optstring(L, 1, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_tilemap_load_ldtk(lua_State *L)
{ FwTilemap r = fw_tilemap_load_ldtk(luaL_optstring(L, 1, NULL), luaL_optstring(L, 2, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_tilemap_free(lua_State *L)
{ fw_tilemap_free((FwTilemap)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_tilemap_width(lua_State *L)
{ int32_t r = fw_tilemap_width((FwTilemap)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_tilemap_height(lua_State *L)
{ int32_t r = fw_tilemap_height((FwTilemap)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_tilemap_cols(lua_State *L)
{ int32_t r = fw_tilemap_cols((FwTilemap)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_tilemap_rows(lua_State *L)
{ int32_t r = fw_tilemap_rows((FwTilemap)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_tilemap_tile_width(lua_State *L)
{ int32_t r = fw_tilemap_tile_width((FwTilemap)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_tilemap_tile_height(lua_State *L)
{ int32_t r = fw_tilemap_tile_height((FwTilemap)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_tilemap_draw(lua_State *L)
{ fw_tilemap_draw((FwTilemap)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_tilemap_draw_layer(lua_State *L)
{ fw_tilemap_draw_layer((FwTilemap)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_tilemap_draw_layer_sorted(lua_State *L)
{ fw_tilemap_draw_layer_sorted((FwTilemap)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_tilemap_is_isometric(lua_State *L)
{ FwBool r = fw_tilemap_is_isometric((FwTilemap)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_tilemap_layer_count(lua_State *L)
{ int32_t r = fw_tilemap_layer_count((FwTilemap)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_tilemap_layer_find(lua_State *L)
{ int32_t r = fw_tilemap_layer_find((FwTilemap)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_tilemap_layer_name(lua_State *L)
{ const char *r = fw_tilemap_layer_name((FwTilemap)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_tilemap_layer_set_visible(lua_State *L)
{ fw_tilemap_layer_set_visible((FwTilemap)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), arg_bool(L, 3)); return 0; }
static int l_fw_tilemap_get(lua_State *L)
{ int32_t r = fw_tilemap_get((FwTilemap)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3), (int32_t)luaL_checkinteger(L, 4)); lua_pushinteger(L, r); return 1; }
static int l_fw_tilemap_set(lua_State *L)
{ fw_tilemap_set((FwTilemap)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3), (int32_t)luaL_checkinteger(L, 4), (int32_t)luaL_checkinteger(L, 5)); return 0; }
static int l_fw_tilemap_get_at(lua_State *L)
{ int32_t r = fw_tilemap_get_at((FwTilemap)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4)); lua_pushinteger(L, r); return 1; }
static int l_fw_tilemap_layer_to_grid(lua_State *L)
{ FwGrid r = fw_tilemap_layer_to_grid((FwTilemap)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_tilemap_object_count(lua_State *L)
{ int32_t r = fw_tilemap_object_count((FwTilemap)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_tilemap_object_find(lua_State *L)
{ int32_t r = fw_tilemap_object_find((FwTilemap)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_tilemap_object_name(lua_State *L)
{ const char *r = fw_tilemap_object_name((FwTilemap)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_tilemap_object_type(lua_State *L)
{ const char *r = fw_tilemap_object_type((FwTilemap)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_tilemap_object_x(lua_State *L)
{ float r = fw_tilemap_object_x((FwTilemap)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushnumber(L, r); return 1; }
static int l_fw_tilemap_object_y(lua_State *L)
{ float r = fw_tilemap_object_y((FwTilemap)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushnumber(L, r); return 1; }
static int l_fw_tilemap_object_w(lua_State *L)
{ float r = fw_tilemap_object_w((FwTilemap)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushnumber(L, r); return 1; }
static int l_fw_tilemap_object_h(lua_State *L)
{ float r = fw_tilemap_object_h((FwTilemap)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushnumber(L, r); return 1; }
static int l_fw_tilemap_object_col(lua_State *L)
{ float r = fw_tilemap_object_col((FwTilemap)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushnumber(L, r); return 1; }
static int l_fw_tilemap_object_row(lua_State *L)
{ float r = fw_tilemap_object_row((FwTilemap)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushnumber(L, r); return 1; }
static int l_fw_tilemap_property(lua_State *L)
{ const char *r = fw_tilemap_property((FwTilemap)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_tilemap_layer_property(lua_State *L)
{ const char *r = fw_tilemap_layer_property((FwTilemap)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), luaL_optstring(L, 3, NULL)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_tilemap_object_property(lua_State *L)
{ const char *r = fw_tilemap_object_property((FwTilemap)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), luaL_optstring(L, 3, NULL)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_tilemap_tile_property(lua_State *L)
{ const char *r = fw_tilemap_tile_property((FwTilemap)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), luaL_optstring(L, 3, NULL)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_tilemap_tile_frame(lua_State *L)
{ int32_t r = fw_tilemap_tile_frame((FwTilemap)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_tilemap_set_tile_shape(lua_State *L)
{ fw_tilemap_set_tile_shape((FwTilemap)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3)); return 0; }
static int l_fw_tilemap_tile_shape(lua_State *L)
{ int32_t r = fw_tilemap_tile_shape((FwTilemap)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_body_create(lua_State *L)
{ FwBody r = fw_body_create((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4)); lua_pushinteger(L, r); return 1; }
static int l_fw_body_free(lua_State *L)
{ fw_body_free((FwBody)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_body_set_position(lua_State *L)
{ fw_body_set_position((FwBody)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_body_x(lua_State *L)
{ float r = fw_body_x((FwBody)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_body_y(lua_State *L)
{ float r = fw_body_y((FwBody)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_body_render_x(lua_State *L)
{ float r = fw_body_render_x((FwBody)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_body_render_y(lua_State *L)
{ float r = fw_body_render_y((FwBody)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_body_w(lua_State *L)
{ float r = fw_body_w((FwBody)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_body_h(lua_State *L)
{ float r = fw_body_h((FwBody)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_body_set_velocity(lua_State *L)
{ fw_body_set_velocity((FwBody)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_body_set_velocity_x(lua_State *L)
{ fw_body_set_velocity_x((FwBody)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_body_set_velocity_y(lua_State *L)
{ fw_body_set_velocity_y((FwBody)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_body_vx(lua_State *L)
{ float r = fw_body_vx((FwBody)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_body_vy(lua_State *L)
{ float r = fw_body_vy((FwBody)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_body_set_gravity(lua_State *L)
{ fw_body_set_gravity((FwBody)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_body_set_tilemap(lua_State *L)
{ fw_body_set_tilemap((FwBody)luaL_checkinteger(L, 1), (FwTilemap)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3), (int32_t)luaL_checkinteger(L, 4)); return 0; }
static int l_fw_body_drop_through(lua_State *L)
{ fw_body_drop_through((FwBody)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_body_set_jump_assist(lua_State *L)
{ fw_body_set_jump_assist((FwBody)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_body_jump(lua_State *L)
{ fw_body_jump((FwBody)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_body_cut_jump(lua_State *L)
{ fw_body_cut_jump((FwBody)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_body_jumped(lua_State *L)
{ FwBool r = fw_body_jumped((FwBody)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_body_set_ladder_layer(lua_State *L)
{ fw_body_set_ladder_layer((FwBody)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_body_on_ladder(lua_State *L)
{ FwBool r = fw_body_on_ladder((FwBody)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_body_ladder_x(lua_State *L)
{ float r = fw_body_ladder_x((FwBody)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_body_set_climbing(lua_State *L)
{ fw_body_set_climbing((FwBody)luaL_checkinteger(L, 1), arg_bool(L, 2)); return 0; }
static int l_fw_body_is_climbing(lua_State *L)
{ FwBool r = fw_body_is_climbing((FwBody)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_body_dash(lua_State *L)
{ fw_body_dash((FwBody)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4)); return 0; }
static int l_fw_body_is_dashing(lua_State *L)
{ FwBool r = fw_body_is_dashing((FwBody)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_body_on_slope(lua_State *L)
{ FwBool r = fw_body_on_slope((FwBody)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_body_on_floor(lua_State *L)
{ FwBool r = fw_body_on_floor((FwBody)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_body_on_ceiling(lua_State *L)
{ FwBool r = fw_body_on_ceiling((FwBody)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_body_on_wall(lua_State *L)
{ FwBool r = fw_body_on_wall((FwBody)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_body_overlaps(lua_State *L)
{ FwBool r = fw_body_overlaps((FwBody)luaL_checkinteger(L, 1), (FwBody)luaL_checkinteger(L, 2)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_body_set_solid(lua_State *L)
{ fw_body_set_solid((FwBody)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_body_set_layers(lua_State *L)
{ fw_body_set_layers((FwBody)luaL_checkinteger(L, 1), (uint32_t)luaL_checkinteger(L, 2), (uint32_t)luaL_checkinteger(L, 3)); return 0; }
static int l_fw_body_set_tag(lua_State *L)
{ fw_body_set_tag((FwBody)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_body_tag(lua_State *L)
{ int32_t r = fw_body_tag((FwBody)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_body_ground(lua_State *L)
{ FwBody r = fw_body_ground((FwBody)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_body_contact_count(lua_State *L)
{ int32_t r = fw_body_contact_count((FwBody)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_body_contact(lua_State *L)
{ FwBody r = fw_body_contact((FwBody)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_body_contact_began(lua_State *L)
{ FwBool r = fw_body_contact_began((FwBody)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_body_find_contact(lua_State *L)
{ FwBody r = fw_body_find_contact((FwBody)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_body_touching(lua_State *L)
{ FwBool r = fw_body_touching((FwBody)luaL_checkinteger(L, 1), (FwBody)luaL_checkinteger(L, 2)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_action_bind_key(lua_State *L)
{ fw_action_bind_key(luaL_optstring(L, 1, NULL), (int32_t)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_action_bind_mouse(lua_State *L)
{ fw_action_bind_mouse(luaL_optstring(L, 1, NULL), (int32_t)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_action_bind_pad(lua_State *L)
{ fw_action_bind_pad(luaL_optstring(L, 1, NULL), (int32_t)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_action_bind_axis(lua_State *L)
{ fw_action_bind_axis(luaL_optstring(L, 1, NULL), (int32_t)luaL_checkinteger(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_action_bind_wheel(lua_State *L)
{ fw_action_bind_wheel(luaL_optstring(L, 1, NULL), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_action_bind_mouse_mod(lua_State *L)
{ fw_action_bind_mouse_mod(luaL_optstring(L, 1, NULL), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3)); return 0; }
static int l_fw_action_clear(lua_State *L)
{ fw_action_clear(luaL_optstring(L, 1, NULL)); return 0; }
static int l_fw_action_binding_count(lua_State *L)
{ int32_t r = fw_action_binding_count(luaL_optstring(L, 1, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_action_down(lua_State *L)
{ FwBool r = fw_action_down(luaL_optstring(L, 1, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_action_pressed(lua_State *L)
{ FwBool r = fw_action_pressed(luaL_optstring(L, 1, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_action_released(lua_State *L)
{ FwBool r = fw_action_released(luaL_optstring(L, 1, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_action_value(lua_State *L)
{ float r = fw_action_value(luaL_optstring(L, 1, NULL)); lua_pushnumber(L, r); return 1; }
static int l_fw_action_axis(lua_State *L)
{ float r = fw_action_axis(luaL_optstring(L, 1, NULL), luaL_optstring(L, 2, NULL)); lua_pushnumber(L, r); return 1; }
static int l_fw_action_held_time(lua_State *L)
{ float r = fw_action_held_time(luaL_optstring(L, 1, NULL)); lua_pushnumber(L, r); return 1; }
static int l_fw_action_held(lua_State *L)
{ FwBool r = fw_action_held(luaL_optstring(L, 1, NULL), (float)luaL_checknumber(L, 2)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_action_tapped(lua_State *L)
{ FwBool r = fw_action_tapped(luaL_optstring(L, 1, NULL), (float)luaL_checknumber(L, 2)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_action_double(lua_State *L)
{ FwBool r = fw_action_double(luaL_optstring(L, 1, NULL), (float)luaL_checknumber(L, 2)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_action_count(lua_State *L)
{ int32_t r = fw_action_count(); lua_pushinteger(L, r); return 1; }
static int l_fw_action_name(lua_State *L)
{ const char *r = fw_action_name((int32_t)luaL_checkinteger(L, 1)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_action_binding_name(lua_State *L)
{ const char *r = fw_action_binding_name(luaL_optstring(L, 1, NULL), (int32_t)luaL_checkinteger(L, 2)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_action_get_bindings(lua_State *L)
{ const char *r = fw_action_get_bindings(luaL_optstring(L, 1, NULL)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_action_set_bindings(lua_State *L)
{ FwBool r = fw_action_set_bindings(luaL_optstring(L, 1, NULL), luaL_optstring(L, 2, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_action_listen(lua_State *L)
{ fw_action_listen(luaL_optstring(L, 1, NULL)); return 0; }
static int l_fw_action_listening(lua_State *L)
{ const char *r = fw_action_listening(); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_action_listen_cancel(lua_State *L)
{ (void)L; fw_action_listen_cancel(); return 0; }
static int l_fw_key_name(lua_State *L)
{ const char *r = fw_key_name((int32_t)luaL_checkinteger(L, 1)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_mouse_button_name(lua_State *L)
{ const char *r = fw_mouse_button_name((int32_t)luaL_checkinteger(L, 1)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_pad_button_name(lua_State *L)
{ const char *r = fw_pad_button_name((int32_t)luaL_checkinteger(L, 1)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_anim_create(lua_State *L)
{ FwAnimator r = fw_anim_create((FwTexture)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3)); lua_pushinteger(L, r); return 1; }
static int l_fw_anim_free(lua_State *L)
{ fw_anim_free((FwAnimator)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_anim_add(lua_State *L)
{ fw_anim_add((FwAnimator)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), (int32_t)luaL_checkinteger(L, 3), (int32_t)luaL_checkinteger(L, 4), (float)luaL_checknumber(L, 5), arg_bool(L, 6)); return 0; }
static int l_fw_anim_add_frames(lua_State *L)
{ fw_anim_add_frames((FwAnimator)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), luaL_optstring(L, 3, NULL), (float)luaL_checknumber(L, 4), arg_bool(L, 5)); return 0; }
static int l_fw_anim_play(lua_State *L)
{ fw_anim_play((FwAnimator)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); return 0; }
static int l_fw_anim_restart(lua_State *L)
{ fw_anim_restart((FwAnimator)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_anim_sync(lua_State *L)
{ fw_anim_sync((FwAnimator)luaL_checkinteger(L, 1), (FwAnimator)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_anim_set_speed(lua_State *L)
{ fw_anim_set_speed((FwAnimator)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_anim_set_progress(lua_State *L)
{ fw_anim_set_progress((FwAnimator)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_anim_progress(lua_State *L)
{ float r = fw_anim_progress((FwAnimator)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_anim_length(lua_State *L)
{ float r = fw_anim_length((FwAnimator)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_anim_current(lua_State *L)
{ const char *r = fw_anim_current((FwAnimator)luaL_checkinteger(L, 1)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_anim_finished(lua_State *L)
{ FwBool r = fw_anim_finished((FwAnimator)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_anim_frame(lua_State *L)
{ int32_t r = fw_anim_frame((FwAnimator)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_anim_draw(lua_State *L)
{ fw_anim_draw((FwAnimator)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (int32_t)luaL_checkinteger(L, 4)); return 0; }
static int l_fw_anim_attach(lua_State *L)
{ FwBool r = fw_anim_attach((FwAnimator)luaL_checkinteger(L, 1), (FwAnimator)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_anim_detach(lua_State *L)
{ fw_anim_detach((FwAnimator)luaL_checkinteger(L, 1), (FwAnimator)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_anim_detach_all(lua_State *L)
{ fw_anim_detach_all((FwAnimator)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_anim_attached_count(lua_State *L)
{ int32_t r = fw_anim_attached_count((FwAnimator)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_anim_set_tint(lua_State *L)
{ fw_anim_set_tint((FwAnimator)luaL_checkinteger(L, 1), (FwColor)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_anim_tint(lua_State *L)
{ FwColor r = fw_anim_tint((FwAnimator)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_anim_set_scale(lua_State *L)
{ fw_anim_set_scale((FwAnimator)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_anim_scale(lua_State *L)
{ float r = fw_anim_scale((FwAnimator)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_anim_set_origin(lua_State *L)
{ fw_anim_set_origin((FwAnimator)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_anim_origin_x(lua_State *L)
{ float r = fw_anim_origin_x((FwAnimator)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_anim_origin_y(lua_State *L)
{ float r = fw_anim_origin_y((FwAnimator)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_anim_frame_width(lua_State *L)
{ int32_t r = fw_anim_frame_width((FwAnimator)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_anim_frame_height(lua_State *L)
{ int32_t r = fw_anim_frame_height((FwAnimator)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_anim_set_loop(lua_State *L)
{ fw_anim_set_loop((FwAnimator)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), arg_bool(L, 3)); return 0; }
static int l_fw_anim_frame_index(lua_State *L)
{ int32_t r = fw_anim_frame_index((FwAnimator)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_anim_frame_changed(lua_State *L)
{ FwBool r = fw_anim_frame_changed((FwAnimator)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_anim_load_aseprite(lua_State *L)
{ FwAnimator r = fw_anim_load_aseprite(luaL_optstring(L, 1, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_anim_create_from_data(lua_State *L)
{ FwAnimator r = fw_anim_create_from_data((FwTexture)luaL_checkinteger(L, 1), (FwData)luaL_checkinteger(L, 2), luaL_optstring(L, 3, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_anim_copy(lua_State *L)
{ FwAnimator r = fw_anim_copy((FwAnimator)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_anim_slice_has(lua_State *L)
{ FwBool r = fw_anim_slice_has((FwAnimator)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_anim_slice_x(lua_State *L)
{ float r = fw_anim_slice_x((FwAnimator)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushnumber(L, r); return 1; }
static int l_fw_anim_slice_y(lua_State *L)
{ float r = fw_anim_slice_y((FwAnimator)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushnumber(L, r); return 1; }
static int l_fw_anim_slice_w(lua_State *L)
{ float r = fw_anim_slice_w((FwAnimator)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushnumber(L, r); return 1; }
static int l_fw_anim_slice_h(lua_State *L)
{ float r = fw_anim_slice_h((FwAnimator)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushnumber(L, r); return 1; }
static int l_fw_anim_set_directions(lua_State *L)
{ fw_anim_set_directions((FwAnimator)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); return 0; }
static int l_fw_anim_add_directional(lua_State *L)
{ fw_anim_add_directional((FwAnimator)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), (int32_t)luaL_checkinteger(L, 3), (int32_t)luaL_checkinteger(L, 4), (int32_t)luaL_checkinteger(L, 5), (float)luaL_checknumber(L, 6), arg_bool(L, 7)); return 0; }
static int l_fw_anim_face(lua_State *L)
{ fw_anim_face((FwAnimator)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_anim_set_angle(lua_State *L)
{ fw_anim_set_angle((FwAnimator)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_anim_set_direction(lua_State *L)
{ fw_anim_set_direction((FwAnimator)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_anim_direction(lua_State *L)
{ int32_t r = fw_anim_direction((FwAnimator)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_anim_flip(lua_State *L)
{ int32_t r = fw_anim_flip((FwAnimator)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_debug_set_enabled(lua_State *L)
{ fw_debug_set_enabled(arg_bool(L, 1)); return 0; }
static int l_fw_debug_is_enabled(lua_State *L)
{ FwBool r = fw_debug_is_enabled(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_debug_set_key(lua_State *L)
{ fw_debug_set_key((int32_t)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_ui_set_font(lua_State *L)
{ fw_ui_set_font((FwFont)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_ui_set_color(lua_State *L)
{ fw_ui_set_color((int32_t)luaL_checkinteger(L, 1), (FwColor)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_ui_set_image(lua_State *L)
{ fw_ui_set_image((int32_t)luaL_checkinteger(L, 1), (FwTexture)luaL_checkinteger(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5), (float)luaL_checknumber(L, 6), (float)luaL_checknumber(L, 7)); return 0; }
static int l_fw_ui_begin(lua_State *L)
{ fw_ui_begin(luaL_optstring(L, 1, NULL), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4)); return 0; }
static int l_fw_ui_end(lua_State *L)
{ (void)L; fw_ui_end(); return 0; }
static int l_fw_ui_columns(lua_State *L)
{ fw_ui_columns((int32_t)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_ui_row_height(lua_State *L)
{ float r = fw_ui_row_height(); lua_pushnumber(L, r); return 1; }
static int l_fw_ui_space(lua_State *L)
{ fw_ui_space((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_ui_window_begin(lua_State *L)
{ FwBool r = fw_ui_window_begin(luaL_optstring(L, 1, NULL), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_ui_scroll_begin(lua_State *L)
{ fw_ui_scroll_begin((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_ui_scroll_end(lua_State *L)
{ (void)L; fw_ui_scroll_end(); return 0; }
static int l_fw_ui_scroll_to_bottom(lua_State *L)
{ (void)L; fw_ui_scroll_to_bottom(); return 0; }
static int l_fw_ui_label(lua_State *L)
{ fw_ui_label(luaL_optstring(L, 1, NULL)); return 0; }
static int l_fw_ui_separator(lua_State *L)
{ (void)L; fw_ui_separator(); return 0; }
static int l_fw_ui_progress(lua_State *L)
{ fw_ui_progress((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_ui_button(lua_State *L)
{ FwBool r = fw_ui_button(luaL_optstring(L, 1, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_ui_checkbox(lua_State *L)
{ FwBool r = fw_ui_checkbox(luaL_optstring(L, 1, NULL), arg_bool(L, 2)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_ui_slider(lua_State *L)
{ float r = fw_ui_slider(luaL_optstring(L, 1, NULL), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4)); lua_pushnumber(L, r); return 1; }
static int l_fw_ui_choice(lua_State *L)
{ int32_t r = fw_ui_choice(luaL_optstring(L, 1, NULL), (int32_t)luaL_checkinteger(L, 2), luaL_optstring(L, 3, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_ui_text(lua_State *L)
{ const char *r = fw_ui_text(luaL_optstring(L, 1, NULL), luaL_optstring(L, 2, NULL), (int32_t)luaL_checkinteger(L, 3)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_ui_paragraph(lua_State *L)
{ fw_ui_paragraph(luaL_optstring(L, 1, NULL)); return 0; }
static int l_fw_ui_image(lua_State *L)
{ fw_ui_image((FwTexture)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5), (float)luaL_checknumber(L, 6), (float)luaL_checknumber(L, 7)); return 0; }
static int l_fw_ui_button_image(lua_State *L)
{ FwBool r = fw_ui_button_image((FwTexture)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5), luaL_optstring(L, 6, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_ui_list(lua_State *L)
{ int32_t r = fw_ui_list((int32_t)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), (int32_t)luaL_checkinteger(L, 3)); lua_pushinteger(L, r); return 1; }
static int l_fw_ui_tooltip(lua_State *L)
{ fw_ui_tooltip(luaL_optstring(L, 1, NULL)); return 0; }
static int l_fw_tooltip(lua_State *L)
{ fw_tooltip(luaL_optstring(L, 1, NULL)); return 0; }
static int l_fw_ui_is_hovered(lua_State *L)
{ FwBool r = fw_ui_is_hovered(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_ui_is_editing(lua_State *L)
{ FwBool r = fw_ui_is_editing(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_ui_focus(lua_State *L)
{ int32_t r = fw_ui_focus(); lua_pushinteger(L, r); return 1; }
static int l_fw_ui_set_focus(lua_State *L)
{ fw_ui_set_focus((int32_t)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_entity_create(lua_State *L)
{ FwEntity r = fw_entity_create((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4)); lua_pushinteger(L, r); return 1; }
static int l_fw_entity_destroy(lua_State *L)
{ fw_entity_destroy((FwEntity)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_entity_exists(lua_State *L)
{ FwBool r = fw_entity_exists((FwEntity)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_entity_count(lua_State *L)
{ int32_t r = fw_entity_count(luaL_optstring(L, 1, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_entity_set_name(lua_State *L)
{ fw_entity_set_name((FwEntity)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); return 0; }
static int l_fw_entity_name(lua_State *L)
{ const char *r = fw_entity_name((FwEntity)luaL_checkinteger(L, 1)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_entity_find(lua_State *L)
{ FwEntity r = fw_entity_find(luaL_optstring(L, 1, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_entity_set_position(lua_State *L)
{ fw_entity_set_position((FwEntity)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_entity_set_size(lua_State *L)
{ fw_entity_set_size((FwEntity)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_entity_x(lua_State *L)
{ float r = fw_entity_x((FwEntity)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_entity_y(lua_State *L)
{ float r = fw_entity_y((FwEntity)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_entity_w(lua_State *L)
{ float r = fw_entity_w((FwEntity)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_entity_h(lua_State *L)
{ float r = fw_entity_h((FwEntity)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_entity_render_x(lua_State *L)
{ float r = fw_entity_render_x((FwEntity)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_entity_render_y(lua_State *L)
{ float r = fw_entity_render_y((FwEntity)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_entity_add_tag(lua_State *L)
{ fw_entity_add_tag((FwEntity)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); return 0; }
static int l_fw_entity_remove_tag(lua_State *L)
{ fw_entity_remove_tag((FwEntity)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); return 0; }
static int l_fw_entity_has_tag(lua_State *L)
{ FwBool r = fw_entity_has_tag((FwEntity)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_entity_set(lua_State *L)
{ fw_entity_set((FwEntity)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_entity_get(lua_State *L)
{ float r = fw_entity_get((FwEntity)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushnumber(L, r); return 1; }
static int l_fw_entity_add(lua_State *L)
{ float r = fw_entity_add((FwEntity)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), (float)luaL_checknumber(L, 3)); lua_pushnumber(L, r); return 1; }
static int l_fw_entity_has(lua_State *L)
{ FwBool r = fw_entity_has((FwEntity)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_entity_attach_body(lua_State *L)
{ fw_entity_attach_body((FwEntity)luaL_checkinteger(L, 1), (FwBody)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_entity_attach_anim(lua_State *L)
{ fw_entity_attach_anim((FwEntity)luaL_checkinteger(L, 1), (FwAnimator)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_entity_attach_emitter(lua_State *L)
{ fw_entity_attach_emitter((FwEntity)luaL_checkinteger(L, 1), (FwEmitter)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_entity_body(lua_State *L)
{ FwBody r = fw_entity_body((FwEntity)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_entity_anim(lua_State *L)
{ FwAnimator r = fw_entity_anim((FwEntity)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_entity_emitter(lua_State *L)
{ FwEmitter r = fw_entity_emitter((FwEntity)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_entity_next(lua_State *L)
{ FwEntity r = fw_entity_next((FwEntity)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_entity_query_rect(lua_State *L)
{ int32_t r = fw_entity_query_rect((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), luaL_optstring(L, 5, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_entity_query_radius(lua_State *L)
{ int32_t r = fw_entity_query_radius((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), luaL_optstring(L, 4, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_entity_query_result(lua_State *L)
{ FwEntity r = fw_entity_query_result((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_entity_nearest(lua_State *L)
{ FwEntity r = fw_entity_nearest((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), luaL_optstring(L, 3, NULL), (float)luaL_checknumber(L, 4)); lua_pushinteger(L, r); return 1; }
static int l_fw_entity_set_cell_size(lua_State *L)
{ fw_entity_set_cell_size((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_entity_to_data(lua_State *L)
{ int32_t r = fw_entity_to_data((FwData)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), luaL_optstring(L, 3, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_entity_from_data(lua_State *L)
{ int32_t r = fw_entity_from_data((FwData)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_data_create(lua_State *L)
{ FwData r = fw_data_create(); lua_pushinteger(L, r); return 1; }
static int l_fw_data_load(lua_State *L)
{ FwData r = fw_data_load(luaL_optstring(L, 1, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_data_parse(lua_State *L)
{ FwData r = fw_data_parse(luaL_optstring(L, 1, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_data_save(lua_State *L)
{ FwBool r = fw_data_save((FwData)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_data_to_text(lua_State *L)
{ const char *r = fw_data_to_text((FwData)luaL_checkinteger(L, 1)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_data_free(lua_State *L)
{ fw_data_free((FwData)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_data_set_number(lua_State *L)
{ fw_data_set_number((FwData)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), luaL_checknumber(L, 3)); return 0; }
static int l_fw_data_set_text(lua_State *L)
{ fw_data_set_text((FwData)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), luaL_optstring(L, 3, NULL)); return 0; }
static int l_fw_data_set_bool(lua_State *L)
{ fw_data_set_bool((FwData)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), arg_bool(L, 3)); return 0; }
static int l_fw_data_set_list(lua_State *L)
{ fw_data_set_list((FwData)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); return 0; }
static int l_fw_data_set_object(lua_State *L)
{ fw_data_set_object((FwData)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); return 0; }
static int l_fw_data_remove(lua_State *L)
{ fw_data_remove((FwData)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); return 0; }
static int l_fw_data_copy(lua_State *L)
{ FwBool r = fw_data_copy((FwData)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), (FwData)luaL_checkinteger(L, 3), luaL_optstring(L, 4, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_data_get_number(lua_State *L)
{ double r = fw_data_get_number((FwData)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), luaL_checknumber(L, 3)); lua_pushnumber(L, r); return 1; }
static int l_fw_data_get_text(lua_State *L)
{ const char *r = fw_data_get_text((FwData)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), luaL_optstring(L, 3, NULL)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_data_get_bool(lua_State *L)
{ FwBool r = fw_data_get_bool((FwData)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), arg_bool(L, 3)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_data_has(lua_State *L)
{ FwBool r = fw_data_has((FwData)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_data_type(lua_State *L)
{ int32_t r = fw_data_type((FwData)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_data_count(lua_State *L)
{ int32_t r = fw_data_count((FwData)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_data_key(lua_State *L)
{ const char *r = fw_data_key((FwData)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), (int32_t)luaL_checkinteger(L, 3)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_sort_begin(lua_State *L)
{ (void)L; fw_sort_begin(); return 0; }
static int l_fw_sort_depth(lua_State *L)
{ fw_sort_depth((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_sort_end(lua_State *L)
{ (void)L; fw_sort_end(); return 0; }
static int l_fw_sort_is_active(lua_State *L)
{ FwBool r = fw_sort_is_active(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_fog_create(lua_State *L)
{ FwFog r = fw_fog_create((FwGrid)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_fog_free(lua_State *L)
{ fw_fog_free((FwFog)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_fog_set_blockers(lua_State *L)
{ fw_fog_set_blockers((FwFog)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); return 0; }
static int l_fw_fog_begin(lua_State *L)
{ fw_fog_begin((FwFog)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_fog_reveal(lua_State *L)
{ fw_fog_reveal((FwFog)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3), (int32_t)luaL_checkinteger(L, 4)); return 0; }
static int l_fw_fog_reveal_all(lua_State *L)
{ fw_fog_reveal_all((FwFog)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_fog_reset(lua_State *L)
{ fw_fog_reset((FwFog)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_fog_state(lua_State *L)
{ int32_t r = fw_fog_state((FwFog)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3)); lua_pushinteger(L, r); return 1; }
static int l_fw_fog_set_state(lua_State *L)
{ fw_fog_set_state((FwFog)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3), (int32_t)luaL_checkinteger(L, 4)); return 0; }
static int l_fw_fog_is_visible(lua_State *L)
{ FwBool r = fw_fog_is_visible((FwFog)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_fog_is_visible_at(lua_State *L)
{ FwBool r = fw_fog_is_visible_at((FwFog)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_fog_count(lua_State *L)
{ int32_t r = fw_fog_count((FwFog)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_fog_to_data(lua_State *L)
{ FwBool r = fw_fog_to_data((FwFog)luaL_checkinteger(L, 1), (FwData)luaL_checkinteger(L, 2), luaL_optstring(L, 3, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_fog_from_data(lua_State *L)
{ FwBool r = fw_fog_from_data((FwFog)luaL_checkinteger(L, 1), (FwData)luaL_checkinteger(L, 2), luaL_optstring(L, 3, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_fog_set_colors(lua_State *L)
{ fw_fog_set_colors((FwFog)luaL_checkinteger(L, 1), (FwColor)luaL_checkinteger(L, 2), (FwColor)luaL_checkinteger(L, 3)); return 0; }
static int l_fw_fog_draw(lua_State *L)
{ fw_fog_draw((FwFog)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_minimap_draw(lua_State *L)
{ fw_minimap_draw((FwGrid)luaL_checkinteger(L, 1), (FwFog)luaL_checkinteger(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5), (float)luaL_checknumber(L, 6)); return 0; }
static int l_fw_minimap_is_hovered(lua_State *L)
{ FwBool r = fw_minimap_is_hovered(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_minimap_mouse_x(lua_State *L)
{ float r = fw_minimap_mouse_x(); lua_pushnumber(L, r); return 1; }
static int l_fw_minimap_mouse_y(lua_State *L)
{ float r = fw_minimap_mouse_y(); lua_pushnumber(L, r); return 1; }
static int l_fw_minimap_set_colors(lua_State *L)
{ fw_minimap_set_colors((FwColor)luaL_checkinteger(L, 1), (FwColor)luaL_checkinteger(L, 2), (FwColor)luaL_checkinteger(L, 3)); return 0; }
static int l_fw_minimap_draw_overlay(lua_State *L)
{ fw_minimap_draw_overlay((FwGrid)luaL_checkinteger(L, 1), (FwFog)luaL_checkinteger(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5), luaL_optstring(L, 6, NULL), (FwColor)luaL_checkinteger(L, 7)); return 0; }
static int l_fw_flow_create(lua_State *L)
{ FwFlow r = fw_flow_create((FwGrid)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_flow_free(lua_State *L)
{ fw_flow_free((FwFlow)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_flow_build(lua_State *L)
{ FwBool r = fw_flow_build((FwFlow)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3), luaL_optstring(L, 4, NULL), arg_bool(L, 5)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_flow_rebuild(lua_State *L)
{ FwBool r = fw_flow_rebuild((FwFlow)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_flow_dir_x(lua_State *L)
{ float r = fw_flow_dir_x((FwFlow)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); lua_pushnumber(L, r); return 1; }
static int l_fw_flow_dir_y(lua_State *L)
{ float r = fw_flow_dir_y((FwFlow)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); lua_pushnumber(L, r); return 1; }
static int l_fw_flow_distance(lua_State *L)
{ float r = fw_flow_distance((FwFlow)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); lua_pushnumber(L, r); return 1; }
static int l_fw_flow_target_col(lua_State *L)
{ int32_t r = fw_flow_target_col((FwFlow)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_flow_target_row(lua_State *L)
{ int32_t r = fw_flow_target_row((FwFlow)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_flow_draw(lua_State *L)
{ fw_flow_draw((FwFlow)luaL_checkinteger(L, 1), (FwColor)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_select_update(lua_State *L)
{ FwBool r = fw_select_update(luaL_optstring(L, 1, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_select_draw(lua_State *L)
{ fw_select_draw((FwColor)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_select_is_dragging(lua_State *L)
{ FwBool r = fw_select_is_dragging(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_select_count(lua_State *L)
{ int32_t r = fw_select_count(); lua_pushinteger(L, r); return 1; }
static int l_fw_select_clear(lua_State *L)
{ (void)L; fw_select_clear(); return 0; }
static int l_fw_select_add(lua_State *L)
{ fw_select_add((FwEntity)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_select_set_tag(lua_State *L)
{ fw_select_set_tag(luaL_optstring(L, 1, NULL)); return 0; }
static int l_fw_select_set_group_keys(lua_State *L)
{ fw_select_set_group_keys(arg_bool(L, 1)); return 0; }
static int l_fw_select_group_save(lua_State *L)
{ fw_select_group_save((int32_t)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_select_group_load(lua_State *L)
{ int32_t r = fw_select_group_load((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_formation_x(lua_State *L)
{ float r = fw_formation_x((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4)); lua_pushnumber(L, r); return 1; }
static int l_fw_formation_y(lua_State *L)
{ float r = fw_formation_y((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4)); lua_pushnumber(L, r); return 1; }
static int l_fw_light_set_ambient(lua_State *L)
{ fw_light_set_ambient((FwColor)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_light_set_shadows(lua_State *L)
{ fw_light_set_shadows(arg_bool(L, 1)); return 0; }
static int l_fw_light_add(lua_State *L)
{ fw_light_add((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (FwColor)luaL_checkinteger(L, 4)); return 0; }
static int l_fw_light_add_cone(lua_State *L)
{ fw_light_add_cone((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (FwColor)luaL_checkinteger(L, 4), (float)luaL_checknumber(L, 5), (float)luaL_checknumber(L, 6)); return 0; }
static int l_fw_light_add_occluder(lua_State *L)
{ fw_light_add_occluder((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4)); return 0; }
static int l_fw_light_add_occluder_grid(lua_State *L)
{ fw_light_add_occluder_grid((FwGrid)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); return 0; }
static int l_fw_light_draw(lua_State *L)
{ (void)L; fw_light_draw(); return 0; }
static int l_fw_light_level(lua_State *L)
{ float r = fw_light_level((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2)); lua_pushnumber(L, r); return 1; }
static int l_fw_light_normals_begin(lua_State *L)
{ (void)L; fw_light_normals_begin(); return 0; }
static int l_fw_light_normals_end(lua_State *L)
{ (void)L; fw_light_normals_end(); return 0; }
static int l_fw_light_set_height(lua_State *L)
{ fw_light_set_height((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_light_set_relief(lua_State *L)
{ fw_light_set_relief((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_light_relief_supported(lua_State *L)
{ FwBool r = fw_light_relief_supported(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_texture_normal_map(lua_State *L)
{ FwTexture r = fw_texture_normal_map((FwTexture)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_popup_add(lua_State *L)
{ fw_popup_add((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), luaL_optstring(L, 3, NULL), (FwColor)luaL_checkinteger(L, 4)); return 0; }
static int l_fw_popup_add_ex(lua_State *L)
{ fw_popup_add_ex((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), luaL_optstring(L, 3, NULL), (FwColor)luaL_checkinteger(L, 4), (float)luaL_checknumber(L, 5)); return 0; }
static int l_fw_popup_draw(lua_State *L)
{ (void)L; fw_popup_draw(); return 0; }
static int l_fw_popup_clear(lua_State *L)
{ (void)L; fw_popup_clear(); return 0; }
static int l_fw_popup_count(lua_State *L)
{ int32_t r = fw_popup_count(); lua_pushinteger(L, r); return 1; }
static int l_fw_popup_set_font(lua_State *L)
{ fw_popup_set_font((FwFont)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_popup_set_motion(lua_State *L)
{ fw_popup_set_motion((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4)); return 0; }
static int l_fw_item_set_size(lua_State *L)
{ fw_item_set_size((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3)); return 0; }
static int l_fw_item_set_kind(lua_State *L)
{ fw_item_set_kind((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_item_cols(lua_State *L)
{ int32_t r = fw_item_cols((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_item_rows(lua_State *L)
{ int32_t r = fw_item_rows((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_item_kind(lua_State *L)
{ int32_t r = fw_item_kind((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_item_set_durability(lua_State *L)
{ fw_item_set_durability((int32_t)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_item_set_durability_left(lua_State *L)
{ fw_item_set_durability_left((int32_t)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_item_durability(lua_State *L)
{ float r = fw_item_durability((int32_t)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_item_max_durability(lua_State *L)
{ float r = fw_item_max_durability((int32_t)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_item_condition(lua_State *L)
{ float r = fw_item_condition((int32_t)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_item_is_broken(lua_State *L)
{ FwBool r = fw_item_is_broken((int32_t)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_item_wear(lua_State *L)
{ FwBool r = fw_item_wear((int32_t)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_item_repair(lua_State *L)
{ float r = fw_item_repair((int32_t)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); lua_pushnumber(L, r); return 1; }
static int l_fw_item_set_prop(lua_State *L)
{ fw_item_set_prop((int32_t)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_item_add_prop(lua_State *L)
{ float r = fw_item_add_prop((int32_t)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), (float)luaL_checknumber(L, 3)); lua_pushnumber(L, r); return 1; }
static int l_fw_item_prop(lua_State *L)
{ float r = fw_item_prop((int32_t)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), (float)luaL_checknumber(L, 3)); lua_pushnumber(L, r); return 1; }
static int l_fw_item_has_prop(lua_State *L)
{ FwBool r = fw_item_has_prop((int32_t)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_item_remove_prop(lua_State *L)
{ fw_item_remove_prop((int32_t)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); return 0; }
static int l_fw_item_prop_count(lua_State *L)
{ int32_t r = fw_item_prop_count((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_item_prop_name(lua_State *L)
{ const char *r = fw_item_prop_name((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_item_clear_props(lua_State *L)
{ fw_item_clear_props((int32_t)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_item_set_name(lua_State *L)
{ fw_item_set_name((int32_t)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); return 0; }
static int l_fw_item_name(lua_State *L)
{ const char *r = fw_item_name((int32_t)luaL_checkinteger(L, 1)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_inv_create(lua_State *L)
{ FwInventory r = fw_inv_create((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_inv_free(lua_State *L)
{ fw_inv_free((FwInventory)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_inv_set_layout(lua_State *L)
{ fw_inv_set_layout((FwInventory)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4)); return 0; }
static int l_fw_inv_set_single(lua_State *L)
{ fw_inv_set_single((FwInventory)luaL_checkinteger(L, 1), arg_bool(L, 2)); return 0; }
static int l_fw_inv_set_accept(lua_State *L)
{ fw_inv_set_accept((FwInventory)luaL_checkinteger(L, 1), (uint32_t)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_inv_add(lua_State *L)
{ FwBool r = fw_inv_add((FwInventory)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_inv_place(lua_State *L)
{ FwBool r = fw_inv_place((FwInventory)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3), (int32_t)luaL_checkinteger(L, 4)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_inv_can_place(lua_State *L)
{ FwBool r = fw_inv_can_place((FwInventory)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3), (int32_t)luaL_checkinteger(L, 4)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_inv_remove(lua_State *L)
{ FwBool r = fw_inv_remove((FwInventory)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_inv_clear(lua_State *L)
{ fw_inv_clear((FwInventory)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_inv_contains(lua_State *L)
{ FwBool r = fw_inv_contains((FwInventory)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_inv_item_at(lua_State *L)
{ int32_t r = fw_inv_item_at((FwInventory)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3)); lua_pushinteger(L, r); return 1; }
static int l_fw_inv_count(lua_State *L)
{ int32_t r = fw_inv_count((FwInventory)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_inv_item(lua_State *L)
{ int32_t r = fw_inv_item((FwInventory)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_inv_to_data(lua_State *L)
{ FwBool r = fw_inv_to_data((FwInventory)luaL_checkinteger(L, 1), (FwData)luaL_checkinteger(L, 2), luaL_optstring(L, 3, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_inv_from_data(lua_State *L)
{ FwBool r = fw_inv_from_data((FwInventory)luaL_checkinteger(L, 1), (FwData)luaL_checkinteger(L, 2), luaL_optstring(L, 3, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_inv_item_col(lua_State *L)
{ int32_t r = fw_inv_item_col((FwInventory)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_inv_item_row(lua_State *L)
{ int32_t r = fw_inv_item_row((FwInventory)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_inv_item_x(lua_State *L)
{ float r = fw_inv_item_x((FwInventory)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushnumber(L, r); return 1; }
static int l_fw_inv_item_y(lua_State *L)
{ float r = fw_inv_item_y((FwInventory)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushnumber(L, r); return 1; }
static int l_fw_inv_item_w(lua_State *L)
{ float r = fw_inv_item_w((FwInventory)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushnumber(L, r); return 1; }
static int l_fw_inv_item_h(lua_State *L)
{ float r = fw_inv_item_h((FwInventory)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushnumber(L, r); return 1; }
static int l_fw_inv_update(lua_State *L)
{ int32_t r = fw_inv_update((FwInventory)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_inv_is_hovered(lua_State *L)
{ FwBool r = fw_inv_is_hovered((FwInventory)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_inv_hovered_item(lua_State *L)
{ int32_t r = fw_inv_hovered_item((FwInventory)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_inv_drop_result(lua_State *L)
{ int32_t r = fw_inv_drop_result((FwInventory)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_inv_held(lua_State *L)
{ int32_t r = fw_inv_held(); lua_pushinteger(L, r); return 1; }
static int l_fw_inv_held_x(lua_State *L)
{ float r = fw_inv_held_x(); lua_pushnumber(L, r); return 1; }
static int l_fw_inv_held_y(lua_State *L)
{ float r = fw_inv_held_y(); lua_pushnumber(L, r); return 1; }
static int l_fw_inv_hold(lua_State *L)
{ fw_inv_hold((int32_t)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_inv_release(lua_State *L)
{ int32_t r = fw_inv_release(); lua_pushinteger(L, r); return 1; }
static int l_fw_inv_return_held(lua_State *L)
{ FwBool r = fw_inv_return_held(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_inv_draw(lua_State *L)
{ fw_inv_draw((FwInventory)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_inv_set_colors(lua_State *L)
{ fw_inv_set_colors((FwColor)luaL_checkinteger(L, 1), (FwColor)luaL_checkinteger(L, 2), (FwColor)luaL_checkinteger(L, 3), (FwColor)luaL_checkinteger(L, 4)); return 0; }
static int l_fw_move_set(lua_State *L)
{ fw_move_set((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5)); return 0; }
static int l_fw_move_set_cost(lua_State *L)
{ fw_move_set_cost((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_move_set_damage(lua_State *L)
{ fw_move_set_damage((int32_t)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_move_set_low(lua_State *L)
{ fw_move_set_low((int32_t)luaL_checkinteger(L, 1), arg_bool(L, 2)); return 0; }
static int l_fw_move_set_unblockable(lua_State *L)
{ fw_move_set_unblockable((int32_t)luaL_checkinteger(L, 1), arg_bool(L, 2)); return 0; }
static int l_fw_fighter_create(lua_State *L)
{ FwFighter r = fw_fighter_create((float)luaL_checknumber(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_fighter_free(lua_State *L)
{ fw_fighter_free((FwFighter)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_fighter_set_position(lua_State *L)
{ fw_fighter_set_position((FwFighter)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_fighter_set_facing(lua_State *L)
{ fw_fighter_set_facing((FwFighter)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_fighter_facing(lua_State *L)
{ float r = fw_fighter_facing((FwFighter)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_fighter_health(lua_State *L)
{ float r = fw_fighter_health((FwFighter)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_fighter_max_health(lua_State *L)
{ float r = fw_fighter_max_health((FwFighter)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_fighter_heal(lua_State *L)
{ fw_fighter_heal((FwFighter)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_fighter_is_dead(lua_State *L)
{ FwBool r = fw_fighter_is_dead((FwFighter)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_fighter_set_resource(lua_State *L)
{ fw_fighter_set_resource((FwFighter)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5)); return 0; }
static int l_fw_fighter_resource(lua_State *L)
{ float r = fw_fighter_resource((FwFighter)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushnumber(L, r); return 1; }
static int l_fw_fighter_resource_max(lua_State *L)
{ float r = fw_fighter_resource_max((FwFighter)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushnumber(L, r); return 1; }
static int l_fw_fighter_spend(lua_State *L)
{ FwBool r = fw_fighter_spend((FwFighter)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (float)luaL_checknumber(L, 3)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_fighter_start(lua_State *L)
{ FwBool r = fw_fighter_start((FwFighter)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_fighter_phase(lua_State *L)
{ int32_t r = fw_fighter_phase((FwFighter)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_fighter_move(lua_State *L)
{ int32_t r = fw_fighter_move((FwFighter)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_fighter_phase_progress(lua_State *L)
{ float r = fw_fighter_phase_progress((FwFighter)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_fighter_entered(lua_State *L)
{ FwBool r = fw_fighter_entered((FwFighter)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_fighter_is_free(lua_State *L)
{ FwBool r = fw_fighter_is_free((FwFighter)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_fighter_set_blocking(lua_State *L)
{ fw_fighter_set_blocking((FwFighter)luaL_checkinteger(L, 1), arg_bool(L, 2)); return 0; }
static int l_fw_fighter_is_blocking(lua_State *L)
{ FwBool r = fw_fighter_is_blocking((FwFighter)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_fighter_set_guard(lua_State *L)
{ fw_fighter_set_guard((FwFighter)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_fighter_set_weak_spot(lua_State *L)
{ fw_fighter_set_weak_spot((FwFighter)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4)); return 0; }
static int l_fw_fighter_set_stagger(lua_State *L)
{ fw_fighter_set_stagger((FwFighter)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_fighter_stagger(lua_State *L)
{ fw_fighter_stagger((FwFighter)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_fighter_hit(lua_State *L)
{ int32_t r = fw_fighter_hit((FwFighter)luaL_checkinteger(L, 1), (FwFighter)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_fighter_damage(lua_State *L)
{ int32_t r = fw_fighter_damage((FwFighter)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5), arg_bool(L, 6)); lua_pushinteger(L, r); return 1; }
static int l_fw_fighter_last_damage(lua_State *L)
{ float r = fw_fighter_last_damage((FwFighter)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_fighter_last_multiplier(lua_State *L)
{ float r = fw_fighter_last_multiplier((FwFighter)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_move_set_cooldown(lua_State *L)
{ fw_move_set_cooldown((int32_t)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_fighter_cooldown(lua_State *L)
{ float r = fw_fighter_cooldown((FwFighter)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushnumber(L, r); return 1; }
static int l_fw_move_set_knockback(lua_State *L)
{ fw_move_set_knockback((int32_t)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_fighter_push(lua_State *L)
{ fw_fighter_push((FwFighter)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4)); return 0; }
static int l_fw_fighter_push_x(lua_State *L)
{ float r = fw_fighter_push_x((FwFighter)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_fighter_push_y(lua_State *L)
{ float r = fw_fighter_push_y((FwFighter)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_fighter_set_attack_multiplier(lua_State *L)
{ fw_fighter_set_attack_multiplier((FwFighter)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_fighter_set_armor(lua_State *L)
{ fw_fighter_set_armor((FwFighter)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_stats_create(lua_State *L)
{ FwStats r = fw_stats_create(); lua_pushinteger(L, r); return 1; }
static int l_fw_stats_free(lua_State *L)
{ fw_stats_free((FwStats)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_stats_set_base(lua_State *L)
{ fw_stats_set_base((FwStats)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_stats_base(lua_State *L)
{ float r = fw_stats_base((FwStats)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushnumber(L, r); return 1; }
static int l_fw_stats_get(lua_State *L)
{ float r = fw_stats_get((FwStats)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushnumber(L, r); return 1; }
static int l_fw_stats_add(lua_State *L)
{ fw_stats_add((FwStats)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), luaL_optstring(L, 3, NULL), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5), (float)luaL_checknumber(L, 6)); return 0; }
static int l_fw_stats_remove(lua_State *L)
{ fw_stats_remove((FwStats)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); return 0; }
static int l_fw_stats_has(lua_State *L)
{ FwBool r = fw_stats_has((FwStats)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_stats_time_left(lua_State *L)
{ float r = fw_stats_time_left((FwStats)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushnumber(L, r); return 1; }
static int l_fw_stats_source_count(lua_State *L)
{ int32_t r = fw_stats_source_count((FwStats)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_stats_source_name(lua_State *L)
{ const char *r = fw_stats_source_name((FwStats)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_stats_to_data(lua_State *L)
{ FwBool r = fw_stats_to_data((FwStats)luaL_checkinteger(L, 1), (FwData)luaL_checkinteger(L, 2), luaL_optstring(L, 3, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_stats_from_data(lua_State *L)
{ FwBool r = fw_stats_from_data((FwStats)luaL_checkinteger(L, 1), (FwData)luaL_checkinteger(L, 2), luaL_optstring(L, 3, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_dialog_create(lua_State *L)
{ FwDialog r = fw_dialog_create(); lua_pushinteger(L, r); return 1; }
static int l_fw_dialog_free(lua_State *L)
{ fw_dialog_free((FwDialog)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_dialog_load(lua_State *L)
{ FwBool r = fw_dialog_load((FwDialog)luaL_checkinteger(L, 1), (FwData)luaL_checkinteger(L, 2), luaL_optstring(L, 3, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_dialog_add_node(lua_State *L)
{ fw_dialog_add_node((FwDialog)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), luaL_optstring(L, 3, NULL), luaL_optstring(L, 4, NULL)); return 0; }
static int l_fw_dialog_add_choice(lua_State *L)
{ fw_dialog_add_choice((FwDialog)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), luaL_optstring(L, 3, NULL), luaL_optstring(L, 4, NULL), luaL_optstring(L, 5, NULL), luaL_optstring(L, 6, NULL)); return 0; }
static int l_fw_dialog_add_next(lua_State *L)
{ fw_dialog_add_next((FwDialog)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), luaL_optstring(L, 3, NULL), luaL_optstring(L, 4, NULL)); return 0; }
static int l_fw_dialog_set_actions(lua_State *L)
{ fw_dialog_set_actions((FwDialog)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), luaL_optstring(L, 3, NULL)); return 0; }
static int l_fw_dialog_has_node(lua_State *L)
{ FwBool r = fw_dialog_has_node((FwDialog)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_dialog_check_all(lua_State *L)
{ int32_t r = fw_dialog_check_all((FwDialog)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_dialog_variables(lua_State *L)
{ FwData r = fw_dialog_variables((FwDialog)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_dialog_set_variables(lua_State *L)
{ fw_dialog_set_variables((FwDialog)luaL_checkinteger(L, 1), (FwData)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_dialog_test(lua_State *L)
{ FwBool r = fw_dialog_test((FwDialog)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_dialog_run(lua_State *L)
{ fw_dialog_run((FwDialog)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); return 0; }
static int l_fw_dialog_start(lua_State *L)
{ FwBool r = fw_dialog_start((FwDialog)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_dialog_end(lua_State *L)
{ fw_dialog_end((FwDialog)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_dialog_is_active(lua_State *L)
{ FwBool r = fw_dialog_is_active((FwDialog)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_dialog_node(lua_State *L)
{ const char *r = fw_dialog_node((FwDialog)luaL_checkinteger(L, 1)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_dialog_speaker(lua_State *L)
{ const char *r = fw_dialog_speaker((FwDialog)luaL_checkinteger(L, 1)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_dialog_text(lua_State *L)
{ const char *r = fw_dialog_text((FwDialog)luaL_checkinteger(L, 1)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_dialog_choice_count(lua_State *L)
{ int32_t r = fw_dialog_choice_count((FwDialog)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_dialog_choice_text(lua_State *L)
{ const char *r = fw_dialog_choice_text((FwDialog)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_dialog_choose(lua_State *L)
{ FwBool r = fw_dialog_choose((FwDialog)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_dialog_advance(lua_State *L)
{ FwBool r = fw_dialog_advance((FwDialog)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_dialog_next_event(lua_State *L)
{ const char *r = fw_dialog_next_event((FwDialog)luaL_checkinteger(L, 1)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_dialog_set_speed(lua_State *L)
{ fw_dialog_set_speed((FwDialog)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_dialog_is_typing(lua_State *L)
{ FwBool r = fw_dialog_is_typing((FwDialog)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_dialog_visible_text(lua_State *L)
{ const char *r = fw_dialog_visible_text((FwDialog)luaL_checkinteger(L, 1)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_dialog_update(lua_State *L)
{ FwBool r = fw_dialog_update((FwDialog)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_dialog_draw(lua_State *L)
{ fw_dialog_draw((FwDialog)luaL_checkinteger(L, 1), (FwFont)luaL_checkinteger(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5), (float)luaL_checknumber(L, 6)); return 0; }
static int l_fw_dialog_selected(lua_State *L)
{ int32_t r = fw_dialog_selected((FwDialog)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_dialog_set_colors(lua_State *L)
{ fw_dialog_set_colors((FwColor)luaL_checkinteger(L, 1), (FwColor)luaL_checkinteger(L, 2), (FwColor)luaL_checkinteger(L, 3), (FwColor)luaL_checkinteger(L, 4)); return 0; }
static int l_fw_quests_create(lua_State *L)
{ FwQuests r = fw_quests_create((FwData)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_quests_free(lua_State *L)
{ fw_quests_free((FwQuests)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_quests_data(lua_State *L)
{ FwData r = fw_quests_data((FwQuests)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_quest_define(lua_State *L)
{ fw_quest_define((FwQuests)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), luaL_optstring(L, 3, NULL), luaL_optstring(L, 4, NULL), (int32_t)luaL_checkinteger(L, 5)); return 0; }
static int l_fw_quest_start(lua_State *L)
{ FwBool r = fw_quest_start((FwQuests)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_quest_advance(lua_State *L)
{ fw_quest_advance((FwQuests)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), (int32_t)luaL_checkinteger(L, 3)); return 0; }
static int l_fw_quest_complete(lua_State *L)
{ FwBool r = fw_quest_complete((FwQuests)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_quest_fail(lua_State *L)
{ fw_quest_fail((FwQuests)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); return 0; }
static int l_fw_quest_state(lua_State *L)
{ int32_t r = fw_quest_state((FwQuests)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_quest_progress(lua_State *L)
{ int32_t r = fw_quest_progress((FwQuests)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_quest_goal(lua_State *L)
{ int32_t r = fw_quest_goal((FwQuests)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_quest_title(lua_State *L)
{ const char *r = fw_quest_title((FwQuests)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_quest_description(lua_State *L)
{ const char *r = fw_quest_description((FwQuests)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_quest_count(lua_State *L)
{ int32_t r = fw_quest_count((FwQuests)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_quest_id(lua_State *L)
{ const char *r = fw_quest_id((FwQuests)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_quests_next_change(lua_State *L)
{ const char *r = fw_quests_next_change((FwQuests)luaL_checkinteger(L, 1)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_world_create(lua_State *L)
{ FwWorld r = fw_world_create((FwData)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_world_free(lua_State *L)
{ fw_world_free((FwWorld)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_world_data(lua_State *L)
{ FwData r = fw_world_data((FwWorld)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_world_load(lua_State *L)
{ FwBool r = fw_world_load((FwWorld)luaL_checkinteger(L, 1), (FwData)luaL_checkinteger(L, 2), luaL_optstring(L, 3, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_world_add_zone(lua_State *L)
{ fw_world_add_zone((FwWorld)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), luaL_optstring(L, 3, NULL)); return 0; }
static int l_fw_world_add_spawn(lua_State *L)
{ fw_world_add_spawn((FwWorld)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), luaL_optstring(L, 3, NULL), (int32_t)luaL_checkinteger(L, 4), (int32_t)luaL_checkinteger(L, 5)); return 0; }
static int l_fw_world_add_link(lua_State *L)
{ fw_world_add_link((FwWorld)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), (int32_t)luaL_checkinteger(L, 3), (int32_t)luaL_checkinteger(L, 4), luaL_optstring(L, 5, NULL), luaL_optstring(L, 6, NULL)); return 0; }
static int l_fw_world_zone_count(lua_State *L)
{ int32_t r = fw_world_zone_count((FwWorld)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_world_zone_name(lua_State *L)
{ const char *r = fw_world_zone_name((FwWorld)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_world_visited(lua_State *L)
{ FwBool r = fw_world_visited((FwWorld)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_world_set_entity_tag(lua_State *L)
{ fw_world_set_entity_tag((FwWorld)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); return 0; }
static int l_fw_world_enter(lua_State *L)
{ FwBool r = fw_world_enter((FwWorld)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), luaL_optstring(L, 3, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_world_go(lua_State *L)
{ FwBool r = fw_world_go((FwWorld)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), luaL_optstring(L, 3, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_world_set_fade(lua_State *L)
{ fw_world_set_fade((FwWorld)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (FwColor)luaL_checkinteger(L, 3)); return 0; }
static int l_fw_world_changing(lua_State *L)
{ FwBool r = fw_world_changing((FwWorld)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_world_entered(lua_State *L)
{ FwBool r = fw_world_entered((FwWorld)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_world_first_visit(lua_State *L)
{ FwBool r = fw_world_first_visit((FwWorld)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_world_zone(lua_State *L)
{ const char *r = fw_world_zone((FwWorld)luaL_checkinteger(L, 1)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_world_grid(lua_State *L)
{ FwGrid r = fw_world_grid((FwWorld)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_world_spawn_col(lua_State *L)
{ int32_t r = fw_world_spawn_col((FwWorld)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_world_spawn_row(lua_State *L)
{ int32_t r = fw_world_spawn_row((FwWorld)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_world_link_to(lua_State *L)
{ const char *r = fw_world_link_to((FwWorld)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_world_take_link(lua_State *L)
{ FwBool r = fw_world_take_link((FwWorld)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_world_mark(lua_State *L)
{ fw_world_mark((FwWorld)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); return 0; }
static int l_fw_world_unmark(lua_State *L)
{ fw_world_unmark((FwWorld)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); return 0; }
static int l_fw_world_is_marked(lua_State *L)
{ FwBool r = fw_world_is_marked((FwWorld)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_world_store(lua_State *L)
{ fw_world_store((FwWorld)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_world_restore(lua_State *L)
{ FwBool r = fw_world_restore((FwWorld)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_tileset_create(lua_State *L)
{ FwTileset r = fw_tileset_create((FwTexture)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3)); lua_pushinteger(L, r); return 1; }
static int l_fw_tileset_free(lua_State *L)
{ fw_tileset_free((FwTileset)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_tileset_set_tile(lua_State *L)
{ fw_tileset_set_tile((FwTileset)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), (int32_t)luaL_checkinteger(L, 3)); return 0; }
static int l_fw_tileset_set_variants(lua_State *L)
{ fw_tileset_set_variants((FwTileset)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), (int32_t)luaL_checkinteger(L, 3), (int32_t)luaL_checkinteger(L, 4)); return 0; }
static int l_fw_tileset_load(lua_State *L)
{ FwTileset r = fw_tileset_load(luaL_optstring(L, 1, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_tileset_set_region(lua_State *L)
{ fw_tileset_set_region((FwTileset)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5), (float)luaL_checknumber(L, 6), (float)luaL_checknumber(L, 7), (float)luaL_checknumber(L, 8)); return 0; }
static int l_fw_tileset_set_variant_list(lua_State *L)
{ fw_tileset_set_variant_list((FwTileset)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), luaL_optstring(L, 3, NULL)); return 0; }
static int l_fw_tileset_set_autotile_list(lua_State *L)
{ fw_tileset_set_autotile_list((FwTileset)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), luaL_optstring(L, 3, NULL), (int32_t)luaL_checkinteger(L, 4), luaL_optstring(L, 5, NULL)); return 0; }
static int l_fw_tileset_set_autotile(lua_State *L)
{ fw_tileset_set_autotile((FwTileset)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), (int32_t)luaL_checkinteger(L, 3), (int32_t)luaL_checkinteger(L, 4), luaL_optstring(L, 5, NULL)); return 0; }
static int l_fw_tileset_set_animation(lua_State *L)
{ fw_tileset_set_animation((FwTileset)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), (int32_t)luaL_checkinteger(L, 3), (float)luaL_checknumber(L, 4), (int32_t)luaL_checkinteger(L, 5)); return 0; }
static int l_fw_tileset_set_under(lua_State *L)
{ fw_tileset_set_under((FwTileset)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), (int32_t)luaL_checkinteger(L, 3)); return 0; }
static int l_fw_tileset_set_raised(lua_State *L)
{ fw_tileset_set_raised((FwTileset)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), arg_bool(L, 3)); return 0; }
static int l_fw_tileset_clear(lua_State *L)
{ fw_tileset_clear((FwTileset)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); return 0; }
static int l_fw_tileset_draw(lua_State *L)
{ fw_tileset_draw((FwTileset)luaL_checkinteger(L, 1), (FwGrid)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_tileset_draw_part(lua_State *L)
{ fw_tileset_draw_part((FwTileset)luaL_checkinteger(L, 1), (FwGrid)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3)); return 0; }
static int l_fw_tileset_frame(lua_State *L)
{ int32_t r = fw_tileset_frame((FwTileset)luaL_checkinteger(L, 1), (FwGrid)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3), (int32_t)luaL_checkinteger(L, 4)); lua_pushinteger(L, r); return 1; }
static int l_fw_tileset_draw_value(lua_State *L)
{ fw_tileset_draw_value((FwTileset)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5), (float)luaL_checknumber(L, 6)); return 0; }
static int l_fw_autotile_index(lua_State *L)
{ int32_t r = fw_autotile_index((FwGrid)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3), (int32_t)luaL_checkinteger(L, 4), luaL_optstring(L, 5, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_autotile_blob_mask(lua_State *L)
{ int32_t r = fw_autotile_blob_mask((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_crowd_create(lua_State *L)
{ FwCrowd r = fw_crowd_create((FwGrid)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_crowd_free(lua_State *L)
{ fw_crowd_free((FwCrowd)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_crowd_update(lua_State *L)
{ fw_crowd_update((FwCrowd)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_crowd_count(lua_State *L)
{ int32_t r = fw_crowd_count((FwCrowd)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_crowd_agent_at(lua_State *L)
{ FwAgent r = fw_crowd_agent_at((FwCrowd)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); lua_pushinteger(L, r); return 1; }
static int l_fw_crowd_count_in_rect(lua_State *L)
{ int32_t r = fw_crowd_count_in_rect((FwCrowd)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5)); lua_pushinteger(L, r); return 1; }
static int l_fw_crowd_find_spot(lua_State *L)
{ FwBool r = fw_crowd_find_spot((FwCrowd)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_crowd_spot_x(lua_State *L)
{ float r = fw_crowd_spot_x(); lua_pushnumber(L, r); return 1; }
static int l_fw_crowd_spot_y(lua_State *L)
{ float r = fw_crowd_spot_y(); lua_pushnumber(L, r); return 1; }
static int l_fw_crowd_draw_debug(lua_State *L)
{ fw_crowd_draw_debug((FwCrowd)luaL_checkinteger(L, 1), (FwColor)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_agent_create(lua_State *L)
{ FwAgent r = fw_agent_create((FwCrowd)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5)); lua_pushinteger(L, r); return 1; }
static int l_fw_agent_free(lua_State *L)
{ fw_agent_free((FwAgent)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_agent_x(lua_State *L)
{ float r = fw_agent_x((FwAgent)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_agent_y(lua_State *L)
{ float r = fw_agent_y((FwAgent)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_agent_vel_x(lua_State *L)
{ float r = fw_agent_vel_x((FwAgent)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_agent_vel_y(lua_State *L)
{ float r = fw_agent_vel_y((FwAgent)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_agent_set_position(lua_State *L)
{ fw_agent_set_position((FwAgent)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_agent_set_speed(lua_State *L)
{ fw_agent_set_speed((FwAgent)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_agent_set_anchored(lua_State *L)
{ fw_agent_set_anchored((FwAgent)luaL_checkinteger(L, 1), arg_bool(L, 2)); return 0; }
static int l_fw_agent_set_entity(lua_State *L)
{ fw_agent_set_entity((FwAgent)luaL_checkinteger(L, 1), (FwEntity)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_agent_move_to(lua_State *L)
{ FwBool r = fw_agent_move_to((FwAgent)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_agent_follow(lua_State *L)
{ fw_agent_follow((FwAgent)luaL_checkinteger(L, 1), (FwFlow)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_agent_stop(lua_State *L)
{ fw_agent_stop((FwAgent)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_agent_arrived(lua_State *L)
{ FwBool r = fw_agent_arrived((FwAgent)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_agent_is_moving(lua_State *L)
{ FwBool r = fw_agent_is_moving((FwAgent)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_production_create(lua_State *L)
{ FwProduction r = fw_production_create((FwData)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_production_free(lua_State *L)
{ fw_production_free((FwProduction)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_production_set_resource(lua_State *L)
{ fw_production_set_resource((FwProduction)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_production_resource(lua_State *L)
{ float r = fw_production_resource((FwProduction)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushnumber(L, r); return 1; }
static int l_fw_production_add_resource(lua_State *L)
{ fw_production_add_resource((FwProduction)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_production_can_afford(lua_State *L)
{ FwBool r = fw_production_can_afford((FwProduction)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_production_pay(lua_State *L)
{ FwBool r = fw_production_pay((FwProduction)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_production_define(lua_State *L)
{ fw_production_define((FwProduction)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), (float)luaL_checknumber(L, 3), luaL_optstring(L, 4, NULL)); return 0; }
static int l_fw_production_require(lua_State *L)
{ fw_production_require((FwProduction)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), luaL_optstring(L, 3, NULL)); return 0; }
static int l_fw_production_unlock(lua_State *L)
{ fw_production_unlock((FwProduction)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); return 0; }
static int l_fw_production_lock(lua_State *L)
{ fw_production_lock((FwProduction)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); return 0; }
static int l_fw_production_unlocked(lua_State *L)
{ int32_t r = fw_production_unlocked((FwProduction)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_production_can_build(lua_State *L)
{ FwBool r = fw_production_can_build((FwProduction)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_production_missing(lua_State *L)
{ const char *r = fw_production_missing((FwProduction)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_production_time(lua_State *L)
{ float r = fw_production_time((FwProduction)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushnumber(L, r); return 1; }
static int l_fw_production_cost(lua_State *L)
{ const char *r = fw_production_cost((FwProduction)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_production_enqueue(lua_State *L)
{ FwBool r = fw_production_enqueue((FwProduction)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), luaL_optstring(L, 3, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_production_cancel(lua_State *L)
{ fw_production_cancel((FwProduction)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3)); return 0; }
static int l_fw_production_clear_queue(lua_State *L)
{ fw_production_clear_queue((FwProduction)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), arg_bool(L, 3)); return 0; }
static int l_fw_production_queue_count(lua_State *L)
{ int32_t r = fw_production_queue_count((FwProduction)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_production_queue_item(lua_State *L)
{ const char *r = fw_production_queue_item((FwProduction)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_production_progress(lua_State *L)
{ float r = fw_production_progress((FwProduction)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushnumber(L, r); return 1; }
static int l_fw_production_set_speed(lua_State *L)
{ fw_production_set_speed((FwProduction)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_production_set_queue_limit(lua_State *L)
{ fw_production_set_queue_limit((FwProduction)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_production_update(lua_State *L)
{ fw_production_update((FwProduction)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_production_poll(lua_State *L)
{ const char *r = fw_production_poll((FwProduction)luaL_checkinteger(L, 1)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_production_poll_queue(lua_State *L)
{ int32_t r = fw_production_poll_queue((FwProduction)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_production_to_data(lua_State *L)
{ FwBool r = fw_production_to_data((FwProduction)luaL_checkinteger(L, 1), (FwData)luaL_checkinteger(L, 2), luaL_optstring(L, 3, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_production_from_data(lua_State *L)
{ FwBool r = fw_production_from_data((FwProduction)luaL_checkinteger(L, 1), (FwData)luaL_checkinteger(L, 2), luaL_optstring(L, 3, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_turns_create(lua_State *L)
{ FwTurns r = fw_turns_create(); lua_pushinteger(L, r); return 1; }
static int l_fw_turns_free(lua_State *L)
{ fw_turns_free((FwTurns)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_turns_add_player(lua_State *L)
{ int32_t r = fw_turns_add_player((FwTurns)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_turns_player_count(lua_State *L)
{ int32_t r = fw_turns_player_count((FwTurns)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_turns_player_name(lua_State *L)
{ const char *r = fw_turns_player_name((FwTurns)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_turns_set_player_active(lua_State *L)
{ fw_turns_set_player_active((FwTurns)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), arg_bool(L, 3)); return 0; }
static int l_fw_turns_player_active(lua_State *L)
{ FwBool r = fw_turns_player_active((FwTurns)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_turns_active_count(lua_State *L)
{ int32_t r = fw_turns_active_count((FwTurns)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_turns_current(lua_State *L)
{ int32_t r = fw_turns_current((FwTurns)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_turns_round(lua_State *L)
{ int32_t r = fw_turns_round((FwTurns)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_turns_end_turn(lua_State *L)
{ fw_turns_end_turn((FwTurns)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_turns_started(lua_State *L)
{ FwBool r = fw_turns_started((FwTurns)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_turns_add_unit(lua_State *L)
{ int32_t r = fw_turns_add_unit((FwTurns)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (float)luaL_checknumber(L, 3)); lua_pushinteger(L, r); return 1; }
static int l_fw_turns_remove_unit(lua_State *L)
{ fw_turns_remove_unit((FwTurns)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_turns_unit_exists(lua_State *L)
{ FwBool r = fw_turns_unit_exists((FwTurns)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_turns_unit_owner(lua_State *L)
{ int32_t r = fw_turns_unit_owner((FwTurns)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_turns_set_unit_owner(lua_State *L)
{ fw_turns_set_unit_owner((FwTurns)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3)); return 0; }
static int l_fw_turns_unit_count(lua_State *L)
{ int32_t r = fw_turns_unit_count((FwTurns)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_turns_unit(lua_State *L)
{ int32_t r = fw_turns_unit((FwTurns)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3)); lua_pushinteger(L, r); return 1; }
static int l_fw_turns_moves(lua_State *L)
{ float r = fw_turns_moves((FwTurns)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushnumber(L, r); return 1; }
static int l_fw_turns_max_moves(lua_State *L)
{ float r = fw_turns_max_moves((FwTurns)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushnumber(L, r); return 1; }
static int l_fw_turns_set_moves(lua_State *L)
{ fw_turns_set_moves((FwTurns)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_turns_set_max_moves(lua_State *L)
{ fw_turns_set_max_moves((FwTurns)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_turns_spend(lua_State *L)
{ FwBool r = fw_turns_spend((FwTurns)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (float)luaL_checknumber(L, 3)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_turns_finish(lua_State *L)
{ fw_turns_finish((FwTurns)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_turns_next_unit(lua_State *L)
{ int32_t r = fw_turns_next_unit((FwTurns)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_turns_ready_count(lua_State *L)
{ int32_t r = fw_turns_ready_count((FwTurns)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_turns_all_done(lua_State *L)
{ FwBool r = fw_turns_all_done((FwTurns)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_turns_wait(lua_State *L)
{ fw_turns_wait((FwTurns)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_turns_set_sleeping(lua_State *L)
{ fw_turns_set_sleeping((FwTurns)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), arg_bool(L, 3)); return 0; }
static int l_fw_turns_sleeping(lua_State *L)
{ FwBool r = fw_turns_sleeping((FwTurns)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_turns_to_data(lua_State *L)
{ FwBool r = fw_turns_to_data((FwTurns)luaL_checkinteger(L, 1), (FwData)luaL_checkinteger(L, 2), luaL_optstring(L, 3, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_turns_from_data(lua_State *L)
{ FwBool r = fw_turns_from_data((FwTurns)luaL_checkinteger(L, 1), (FwData)luaL_checkinteger(L, 2), luaL_optstring(L, 3, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_territory_create(lua_State *L)
{ FwTerritory r = fw_territory_create((FwGrid)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_territory_free(lua_State *L)
{ fw_territory_free((FwTerritory)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_territory_set_claimable(lua_State *L)
{ fw_territory_set_claimable((FwTerritory)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); return 0; }
static int l_fw_territory_add_source(lua_State *L)
{ int32_t r = fw_territory_add_source((FwTerritory)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3), (int32_t)luaL_checkinteger(L, 4), (float)luaL_checknumber(L, 5)); lua_pushinteger(L, r); return 1; }
static int l_fw_territory_remove_source(lua_State *L)
{ fw_territory_remove_source((FwTerritory)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_territory_source_count(lua_State *L)
{ int32_t r = fw_territory_source_count((FwTerritory)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_territory_source(lua_State *L)
{ int32_t r = fw_territory_source((FwTerritory)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_territory_source_owner(lua_State *L)
{ int32_t r = fw_territory_source_owner((FwTerritory)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_territory_set_source_owner(lua_State *L)
{ fw_territory_set_source_owner((FwTerritory)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3)); return 0; }
static int l_fw_territory_source_col(lua_State *L)
{ int32_t r = fw_territory_source_col((FwTerritory)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_territory_source_row(lua_State *L)
{ int32_t r = fw_territory_source_row((FwTerritory)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_territory_source_radius(lua_State *L)
{ float r = fw_territory_source_radius((FwTerritory)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushnumber(L, r); return 1; }
static int l_fw_territory_set_source_radius(lua_State *L)
{ fw_territory_set_source_radius((FwTerritory)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_territory_source_at(lua_State *L)
{ int32_t r = fw_territory_source_at((FwTerritory)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3)); lua_pushinteger(L, r); return 1; }
static int l_fw_territory_owner(lua_State *L)
{ int32_t r = fw_territory_owner((FwTerritory)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3)); lua_pushinteger(L, r); return 1; }
static int l_fw_territory_claimed_by(lua_State *L)
{ int32_t r = fw_territory_claimed_by((FwTerritory)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3)); lua_pushinteger(L, r); return 1; }
static int l_fw_territory_count(lua_State *L)
{ int32_t r = fw_territory_count((FwTerritory)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_territory_source_cells(lua_State *L)
{ int32_t r = fw_territory_source_cells((FwTerritory)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_territory_set_yield(lua_State *L)
{ fw_territory_set_yield((FwTerritory)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), luaL_optstring(L, 3, NULL)); return 0; }
static int l_fw_territory_cell_yield(lua_State *L)
{ float r = fw_territory_cell_yield((FwTerritory)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3), luaL_optstring(L, 4, NULL)); lua_pushnumber(L, r); return 1; }
static int l_fw_territory_set_worked(lua_State *L)
{ FwBool r = fw_territory_set_worked((FwTerritory)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3), (int32_t)luaL_checkinteger(L, 4), arg_bool(L, 5)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_territory_worked(lua_State *L)
{ FwBool r = fw_territory_worked((FwTerritory)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_territory_worked_count(lua_State *L)
{ int32_t r = fw_territory_worked_count((FwTerritory)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_territory_work_best(lua_State *L)
{ fw_territory_work_best((FwTerritory)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3), luaL_optstring(L, 4, NULL)); return 0; }
static int l_fw_territory_source_yield(lua_State *L)
{ float r = fw_territory_source_yield((FwTerritory)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), luaL_optstring(L, 3, NULL)); lua_pushnumber(L, r); return 1; }
static int l_fw_territory_set_color(lua_State *L)
{ fw_territory_set_color((FwTerritory)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (FwColor)luaL_checkinteger(L, 3)); return 0; }
static int l_fw_territory_draw(lua_State *L)
{ fw_territory_draw((FwTerritory)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_territory_draw_worked(lua_State *L)
{ fw_territory_draw_worked((FwTerritory)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (FwColor)luaL_checkinteger(L, 3)); return 0; }
static int l_fw_territory_to_data(lua_State *L)
{ FwBool r = fw_territory_to_data((FwTerritory)luaL_checkinteger(L, 1), (FwData)luaL_checkinteger(L, 2), luaL_optstring(L, 3, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_territory_from_data(lua_State *L)
{ FwBool r = fw_territory_from_data((FwTerritory)luaL_checkinteger(L, 1), (FwData)luaL_checkinteger(L, 2), luaL_optstring(L, 3, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_input_simulate_key(lua_State *L)
{ fw_input_simulate_key((int32_t)luaL_checkinteger(L, 1), arg_bool(L, 2)); return 0; }
static int l_fw_input_simulate_key_tap(lua_State *L)
{ fw_input_simulate_key_tap((int32_t)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_input_simulate_mouse_move(lua_State *L)
{ fw_input_simulate_mouse_move((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_input_simulate_mouse_button(lua_State *L)
{ fw_input_simulate_mouse_button((int32_t)luaL_checkinteger(L, 1), arg_bool(L, 2)); return 0; }
static int l_fw_input_simulate_click(lua_State *L)
{ fw_input_simulate_click((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (int32_t)luaL_checkinteger(L, 3)); return 0; }
static int l_fw_input_simulate_wheel(lua_State *L)
{ fw_input_simulate_wheel((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_input_simulate_text(lua_State *L)
{ fw_input_simulate_text(luaL_optstring(L, 1, NULL)); return 0; }
static int l_fw_input_simulate_pad_button(lua_State *L)
{ fw_input_simulate_pad_button((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), arg_bool(L, 3)); return 0; }
static int l_fw_input_simulate_pad_axis(lua_State *L)
{ fw_input_simulate_pad_axis((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_input_simulate_pending(lua_State *L)
{ int32_t r = fw_input_simulate_pending(); lua_pushinteger(L, r); return 1; }
static int l_fw_record_start(lua_State *L)
{ FwBool r = fw_record_start(luaL_optstring(L, 1, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_record_stop(lua_State *L)
{ FwBool r = fw_record_stop(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_record_is_active(lua_State *L)
{ FwBool r = fw_record_is_active(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_record_frames(lua_State *L)
{ int64_t r = fw_record_frames(); lua_pushinteger(L, r); return 1; }
static int l_fw_replay_start(lua_State *L)
{ FwBool r = fw_replay_start(luaL_optstring(L, 1, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_replay_stop(lua_State *L)
{ (void)L; fw_replay_stop(); return 0; }
static int l_fw_replay_is_active(lua_State *L)
{ FwBool r = fw_replay_is_active(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_replay_finished(lua_State *L)
{ FwBool r = fw_replay_finished(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_replay_frame(lua_State *L)
{ int64_t r = fw_replay_frame(); lua_pushinteger(L, r); return 1; }
static int l_fw_replay_length(lua_State *L)
{ int64_t r = fw_replay_length(); lua_pushinteger(L, r); return 1; }
static int l_fw_replay_live_key(lua_State *L)
{ int32_t r = fw_replay_live_key(); lua_pushinteger(L, r); return 1; }
static int l_fw_post_set_vignette(lua_State *L)
{ fw_post_set_vignette((float)luaL_checknumber(L, 1), (FwColor)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_post_set_vignette_size(lua_State *L)
{ fw_post_set_vignette_size((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_post_set_dither(lua_State *L)
{ fw_post_set_dither((int32_t)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_post_set_grain(lua_State *L)
{ fw_post_set_grain((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_post_set_tint(lua_State *L)
{ fw_post_set_tint((FwColor)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_post_flash(lua_State *L)
{ fw_post_flash((FwColor)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_post_is_flashing(lua_State *L)
{ FwBool r = fw_post_is_flashing(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_post_draw(lua_State *L)
{ (void)L; fw_post_draw(); return 0; }
static int l_fw_post_reset(lua_State *L)
{ (void)L; fw_post_reset(); return 0; }
static int l_fw_decal_setup(lua_State *L)
{ FwBool r = fw_decal_setup((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_decal_splat(lua_State *L)
{ fw_decal_splat((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (FwColor)luaL_checkinteger(L, 4)); return 0; }
static int l_fw_decal_stamp(lua_State *L)
{ fw_decal_stamp((FwTexture)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5), (float)luaL_checknumber(L, 6), (float)luaL_checknumber(L, 7), (float)luaL_checknumber(L, 8), (FwColor)luaL_checkinteger(L, 9)); return 0; }
static int l_fw_decal_draw(lua_State *L)
{ (void)L; fw_decal_draw(); return 0; }
static int l_fw_decal_make(lua_State *L)
{ FwTexture r = fw_decal_make((float)luaL_checknumber(L, 1), (FwColor)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_decal_clear(lua_State *L)
{ (void)L; fw_decal_clear(); return 0; }
static int l_fw_decal_count(lua_State *L)
{ int32_t r = fw_decal_count(); lua_pushinteger(L, r); return 1; }
static int l_fw_weather_set_rain(lua_State *L)
{ fw_weather_set_rain((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_weather_set_rain_intensity(lua_State *L)
{ fw_weather_set_rain_intensity((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_weather_set_wind(lua_State *L)
{ fw_weather_set_wind((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_weather_set_snow(lua_State *L)
{ fw_weather_set_snow((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_weather_set_clouds(lua_State *L)
{ fw_weather_set_clouds((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_weather_snow_level(lua_State *L)
{ float r = fw_weather_snow_level(); lua_pushnumber(L, r); return 1; }
static int l_fw_weather_cloud_level(lua_State *L)
{ float r = fw_weather_cloud_level(); lua_pushnumber(L, r); return 1; }
static int l_fw_weather_wind_level(lua_State *L)
{ float r = fw_weather_wind_level(); lua_pushnumber(L, r); return 1; }
static int l_fw_weather_set_fog(lua_State *L)
{ fw_weather_set_fog((float)luaL_checknumber(L, 1), (FwColor)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_weather_set_storm(lua_State *L)
{ fw_weather_set_storm((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_weather_set_transition(lua_State *L)
{ fw_weather_set_transition((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_weather_lightning(lua_State *L)
{ (void)L; fw_weather_lightning(); return 0; }
static int l_fw_weather_lightning_level(lua_State *L)
{ float r = fw_weather_lightning_level(); lua_pushnumber(L, r); return 1; }
static int l_fw_weather_lightning_started(lua_State *L)
{ FwBool r = fw_weather_lightning_started(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_weather_rain_level(lua_State *L)
{ float r = fw_weather_rain_level(); lua_pushnumber(L, r); return 1; }
static int l_fw_weather_rain_intensity_level(lua_State *L)
{ float r = fw_weather_rain_intensity_level(); lua_pushnumber(L, r); return 1; }
static int l_fw_weather_fog_level(lua_State *L)
{ float r = fw_weather_fog_level(); lua_pushnumber(L, r); return 1; }
static int l_fw_weather_draw(lua_State *L)
{ (void)L; fw_weather_draw(); return 0; }
static int l_fw_weather_reset(lua_State *L)
{ (void)L; fw_weather_reset(); return 0; }
static int l_fw_water_setup(lua_State *L)
{ FwBool r = fw_water_setup((FwGrid)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_water_set_color(lua_State *L)
{ fw_water_set_color((FwColor)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_water_set_waves(lua_State *L)
{ fw_water_set_waves((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_water_set_shimmer(lua_State *L)
{ fw_water_set_shimmer((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_water_is_at(lua_State *L)
{ FwBool r = fw_water_is_at((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_water_ripple(lua_State *L)
{ fw_water_ripple((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_water_begin(lua_State *L)
{ (void)L; fw_water_begin(); return 0; }
static int l_fw_water_reflect(lua_State *L)
{ fw_water_reflect((FwTexture)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5), (float)luaL_checknumber(L, 6), (float)luaL_checknumber(L, 7), (float)luaL_checknumber(L, 8), (float)luaL_checknumber(L, 9), (int32_t)luaL_checkinteger(L, 10), (FwColor)luaL_checkinteger(L, 11)); return 0; }
static int l_fw_water_reflect_anim(lua_State *L)
{ fw_water_reflect_anim((FwAnimator)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_water_end(lua_State *L)
{ (void)L; fw_water_end(); return 0; }
static int l_fw_ambience_zone(lua_State *L)
{ FwBool r = fw_ambience_zone(luaL_optstring(L, 1, NULL), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_ambience_zone_cells(lua_State *L)
{ FwBool r = fw_ambience_zone_cells(luaL_optstring(L, 1, NULL), (FwGrid)luaL_checkinteger(L, 2), luaL_optstring(L, 3, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_ambience_set_default(lua_State *L)
{ fw_ambience_set_default(luaL_optstring(L, 1, NULL)); return 0; }
static int l_fw_ambience_clear(lua_State *L)
{ (void)L; fw_ambience_clear(); return 0; }
static int l_fw_ambience_loop(lua_State *L)
{ FwBool r = fw_ambience_loop(luaL_optstring(L, 1, NULL), (FwSound)luaL_checkinteger(L, 2), (float)luaL_checknumber(L, 3)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_ambience_random(lua_State *L)
{ FwBool r = fw_ambience_random(luaL_optstring(L, 1, NULL), (FwSound)luaL_checkinteger(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_ambience_reverb(lua_State *L)
{ fw_ambience_reverb(luaL_optstring(L, 1, NULL), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_ambience_muffle(lua_State *L)
{ fw_ambience_muffle(luaL_optstring(L, 1, NULL), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_ambience_set_fade(lua_State *L)
{ fw_ambience_set_fade((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_ambience_current(lua_State *L)
{ const char *r = fw_ambience_current(); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_ambience_level(lua_State *L)
{ float r = fw_ambience_level(luaL_optstring(L, 1, NULL)); lua_pushnumber(L, r); return 1; }
static int l_fw_ambience_set_volume(lua_State *L)
{ fw_ambience_set_volume((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_brain_create(lua_State *L)
{ FwBrain r = fw_brain_create(luaL_optstring(L, 1, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_brain_free(lua_State *L)
{ fw_brain_free((FwBrain)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_brain_add_transition(lua_State *L)
{ FwBool r = fw_brain_add_transition((FwBrain)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), luaL_optstring(L, 3, NULL), luaL_optstring(L, 4, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_brain_set_number(lua_State *L)
{ fw_brain_set_number((FwBrain)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), luaL_checknumber(L, 3)); return 0; }
static int l_fw_brain_set_bool(lua_State *L)
{ fw_brain_set_bool((FwBrain)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), arg_bool(L, 3)); return 0; }
static int l_fw_brain_number(lua_State *L)
{ double r = fw_brain_number((FwBrain)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushnumber(L, r); return 1; }
static int l_fw_brain_data(lua_State *L)
{ FwData r = fw_brain_data((FwBrain)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_brain_update(lua_State *L)
{ fw_brain_update((FwBrain)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_brain_go(lua_State *L)
{ fw_brain_go((FwBrain)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); return 0; }
static int l_fw_brain_state(lua_State *L)
{ const char *r = fw_brain_state((FwBrain)luaL_checkinteger(L, 1)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_brain_previous(lua_State *L)
{ const char *r = fw_brain_previous((FwBrain)luaL_checkinteger(L, 1)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_brain_is(lua_State *L)
{ FwBool r = fw_brain_is((FwBrain)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_brain_entered(lua_State *L)
{ FwBool r = fw_brain_entered((FwBrain)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_brain_time(lua_State *L)
{ float r = fw_brain_time((FwBrain)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_senses_create(lua_State *L)
{ FwSenses r = fw_senses_create((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); lua_pushinteger(L, r); return 1; }
static int l_fw_senses_free(lua_State *L)
{ fw_senses_free((FwSenses)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_senses_set_walls(lua_State *L)
{ fw_senses_set_walls((FwSenses)luaL_checkinteger(L, 1), (FwGrid)luaL_checkinteger(L, 2), luaL_optstring(L, 3, NULL)); return 0; }
static int l_fw_senses_set_near(lua_State *L)
{ fw_senses_set_near((FwSenses)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_senses_set_memory(lua_State *L)
{ fw_senses_set_memory((FwSenses)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_senses_set_alert_speed(lua_State *L)
{ fw_senses_set_alert_speed((FwSenses)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_senses_set_view(lua_State *L)
{ fw_senses_set_view((FwSenses)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_senses_update(lua_State *L)
{ fw_senses_update((FwSenses)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5), (float)luaL_checknumber(L, 6), (float)luaL_checknumber(L, 7)); return 0; }
static int l_fw_senses_sees(lua_State *L)
{ FwBool r = fw_senses_sees((FwSenses)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_senses_heard(lua_State *L)
{ FwBool r = fw_senses_heard((FwSenses)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_senses_awareness(lua_State *L)
{ float r = fw_senses_awareness((FwSenses)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_senses_alerted(lua_State *L)
{ FwBool r = fw_senses_alerted((FwSenses)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_senses_remembers(lua_State *L)
{ FwBool r = fw_senses_remembers((FwSenses)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_senses_last_x(lua_State *L)
{ float r = fw_senses_last_x((FwSenses)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_senses_last_y(lua_State *L)
{ float r = fw_senses_last_y((FwSenses)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_senses_last_age(lua_State *L)
{ float r = fw_senses_last_age((FwSenses)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_senses_forget(lua_State *L)
{ fw_senses_forget((FwSenses)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_senses_noise(lua_State *L)
{ fw_senses_noise((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_senses_draw(lua_State *L)
{ fw_senses_draw((FwSenses)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (FwColor)luaL_checkinteger(L, 5)); return 0; }
static int l_fw_lang_load(lua_State *L)
{ FwBool r = fw_lang_load(luaL_optstring(L, 1, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_lang_load_data(lua_State *L)
{ FwBool r = fw_lang_load_data((FwData)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_lang_set(lua_State *L)
{ FwBool r = fw_lang_set(luaL_optstring(L, 1, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_lang_current(lua_State *L)
{ const char *r = fw_lang_current(); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_lang_set_fallback(lua_State *L)
{ fw_lang_set_fallback(luaL_optstring(L, 1, NULL)); return 0; }
static int l_fw_lang_count(lua_State *L)
{ int32_t r = fw_lang_count(); lua_pushinteger(L, r); return 1; }
static int l_fw_lang_code(lua_State *L)
{ const char *r = fw_lang_code((int32_t)luaL_checkinteger(L, 1)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_lang_name(lua_State *L)
{ const char *r = fw_lang_name((int32_t)luaL_checkinteger(L, 1)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_lang_system(lua_State *L)
{ const char *r = fw_lang_system(); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_lang_clear(lua_State *L)
{ (void)L; fw_lang_clear(); return 0; }
static int l_fw_tr(lua_State *L)
{ const char *r = fw_tr(luaL_optstring(L, 1, NULL)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_tr_count(lua_State *L)
{ const char *r = fw_tr_count(luaL_optstring(L, 1, NULL), (int32_t)luaL_checkinteger(L, 2)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_tr_vars(lua_State *L)
{ const char *r = fw_tr_vars(luaL_optstring(L, 1, NULL), (FwData)luaL_checkinteger(L, 2)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_tr_has(lua_State *L)
{ FwBool r = fw_tr_has(luaL_optstring(L, 1, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_lang_missing(lua_State *L)
{ int32_t r = fw_lang_missing(); lua_pushinteger(L, r); return 1; }
static int l_fw_utf8_length(lua_State *L)
{ int32_t r = fw_utf8_length(luaL_optstring(L, 1, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_savegame_set_folder(lua_State *L)
{ fw_savegame_set_folder(luaL_optstring(L, 1, NULL)); return 0; }
static int l_fw_savegame_set_version(lua_State *L)
{ fw_savegame_set_version((int32_t)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_savegame_write(lua_State *L)
{ FwBool r = fw_savegame_write((int32_t)luaL_checkinteger(L, 1), (FwData)luaL_checkinteger(L, 2), luaL_optstring(L, 3, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_savegame_read(lua_State *L)
{ FwData r = fw_savegame_read((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_savegame_exists(lua_State *L)
{ FwBool r = fw_savegame_exists((int32_t)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_savegame_delete(lua_State *L)
{ FwBool r = fw_savegame_delete((int32_t)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_savegame_latest(lua_State *L)
{ int32_t r = fw_savegame_latest((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_savegame_label(lua_State *L)
{ const char *r = fw_savegame_label((int32_t)luaL_checkinteger(L, 1)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_savegame_date(lua_State *L)
{ const char *r = fw_savegame_date((int32_t)luaL_checkinteger(L, 1)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_savegame_playtime(lua_State *L)
{ float r = fw_savegame_playtime((int32_t)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_savegame_version(lua_State *L)
{ int32_t r = fw_savegame_version((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_savegame_clock(lua_State *L)
{ float r = fw_savegame_clock(); lua_pushnumber(L, r); return 1; }
static int l_fw_savegame_set_clock(lua_State *L)
{ fw_savegame_set_clock((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_savegame_pause(lua_State *L)
{ fw_savegame_pause(arg_bool(L, 1)); return 0; }
static int l_fw_format_time(lua_State *L)
{ const char *r = fw_format_time((float)luaL_checknumber(L, 1)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_hotreload_enable(lua_State *L)
{ fw_hotreload_enable(arg_bool(L, 1)); return 0; }
static int l_fw_hotreload_enabled(lua_State *L)
{ FwBool r = fw_hotreload_enabled(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_hotreload_set_interval(lua_State *L)
{ fw_hotreload_set_interval((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_hotreload_check(lua_State *L)
{ int32_t r = fw_hotreload_check(); lua_pushinteger(L, r); return 1; }
static int l_fw_hotreload_count(lua_State *L)
{ int32_t r = fw_hotreload_count(); lua_pushinteger(L, r); return 1; }
static int l_fw_hotreload_last(lua_State *L)
{ const char *r = fw_hotreload_last(); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_watch_file(lua_State *L)
{ FwBool r = fw_watch_file(luaL_optstring(L, 1, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_watch_changed(lua_State *L)
{ FwBool r = fw_watch_changed(luaL_optstring(L, 1, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_watch_forget(lua_State *L)
{ fw_watch_forget(luaL_optstring(L, 1, NULL)); return 0; }
static int l_fw_pack_mount(lua_State *L)
{ FwBool r = fw_pack_mount(luaL_optstring(L, 1, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_pack_unmount(lua_State *L)
{ fw_pack_unmount(luaL_optstring(L, 1, NULL)); return 0; }
static int l_fw_pack_unmount_all(lua_State *L)
{ (void)L; fw_pack_unmount_all(); return 0; }
static int l_fw_pack_count(lua_State *L)
{ int32_t r = fw_pack_count(); lua_pushinteger(L, r); return 1; }
static int l_fw_pack_files(lua_State *L)
{ int32_t r = fw_pack_files(); lua_pushinteger(L, r); return 1; }
static int l_fw_pack_has(lua_State *L)
{ FwBool r = fw_pack_has(luaL_optstring(L, 1, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_pack_mount_priority(lua_State *L)
{ FwBool r = fw_pack_mount_priority(luaL_optstring(L, 1, NULL), (int32_t)luaL_checkinteger(L, 2)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_pack_mount_folder(lua_State *L)
{ FwBool r = fw_pack_mount_folder(luaL_optstring(L, 1, NULL), (int32_t)luaL_checkinteger(L, 2)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_pack_source(lua_State *L)
{ const char *r = fw_pack_source(luaL_optstring(L, 1, NULL)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_pack_list(lua_State *L)
{ int32_t r = fw_pack_list(luaL_optstring(L, 1, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_pack_list_name(lua_State *L)
{ const char *r = fw_pack_list_name((int32_t)luaL_checkinteger(L, 1)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_pack_build(lua_State *L)
{ int32_t r = fw_pack_build(luaL_optstring(L, 1, NULL), luaL_optstring(L, 2, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_pack_build_mod(lua_State *L)
{ int32_t r = fw_pack_build_mod(luaL_optstring(L, 1, NULL), luaL_optstring(L, 2, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_cutscene_create(lua_State *L)
{ FwCutscene r = fw_cutscene_create(luaL_optstring(L, 1, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_cutscene_load(lua_State *L)
{ FwCutscene r = fw_cutscene_load(luaL_optstring(L, 1, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_cutscene_free(lua_State *L)
{ fw_cutscene_free((FwCutscene)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_cutscene_play(lua_State *L)
{ fw_cutscene_play((FwCutscene)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_cutscene_stop(lua_State *L)
{ fw_cutscene_stop((FwCutscene)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_cutscene_skip(lua_State *L)
{ fw_cutscene_skip((FwCutscene)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_cutscene_playing(lua_State *L)
{ FwBool r = fw_cutscene_playing((FwCutscene)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_cutscene_finished(lua_State *L)
{ FwBool r = fw_cutscene_finished((FwCutscene)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_cutscene_step(lua_State *L)
{ int32_t r = fw_cutscene_step((FwCutscene)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_cutscene_step_count(lua_State *L)
{ int32_t r = fw_cutscene_step_count((FwCutscene)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_cutscene_time(lua_State *L)
{ float r = fw_cutscene_time((FwCutscene)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_cutscene_signal(lua_State *L)
{ fw_cutscene_signal((FwCutscene)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); return 0; }
static int l_fw_cutscene_event(lua_State *L)
{ const char *r = fw_cutscene_event((FwCutscene)luaL_checkinteger(L, 1)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_cutscene_camera(lua_State *L)
{ FwBool r = fw_cutscene_camera((FwCutscene)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_cutscene_set_font(lua_State *L)
{ fw_cutscene_set_font((FwCutscene)luaL_checkinteger(L, 1), (FwFont)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_cutscene_draw(lua_State *L)
{ fw_cutscene_draw((FwCutscene)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_cutscene_text(lua_State *L)
{ const char *r = fw_cutscene_text((FwCutscene)luaL_checkinteger(L, 1)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_view_set(lua_State *L)
{ fw_view_set((int32_t)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5)); return 0; }
static int l_fw_view_split(lua_State *L)
{ fw_view_split((int32_t)luaL_checkinteger(L, 1), arg_bool(L, 2)); return 0; }
static int l_fw_view_clear(lua_State *L)
{ (void)L; fw_view_clear(); return 0; }
static int l_fw_view_count(lua_State *L)
{ int32_t r = fw_view_count(); lua_pushinteger(L, r); return 1; }
static int l_fw_view_begin(lua_State *L)
{ fw_view_begin((int32_t)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_view_end(lua_State *L)
{ (void)L; fw_view_end(); return 0; }
static int l_fw_view_current(lua_State *L)
{ int32_t r = fw_view_current(); lua_pushinteger(L, r); return 1; }
static int l_fw_view_at(lua_State *L)
{ int32_t r = fw_view_at((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_view_x(lua_State *L)
{ float r = fw_view_x((int32_t)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_view_y(lua_State *L)
{ float r = fw_view_y((int32_t)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_view_width(lua_State *L)
{ float r = fw_view_width((int32_t)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_view_height(lua_State *L)
{ float r = fw_view_height((int32_t)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_shader_supported(lua_State *L)
{ FwBool r = fw_shader_supported(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_shader_formats(lua_State *L)
{ int32_t r = fw_shader_formats(); lua_pushinteger(L, r); return 1; }
static int l_fw_shader_load(lua_State *L)
{ FwShader r = fw_shader_load(luaL_optstring(L, 1, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_shader_free(lua_State *L)
{ fw_shader_free((FwShader)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_shader_set(lua_State *L)
{ fw_shader_set((FwShader)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_shader_get(lua_State *L)
{ float r = fw_shader_get((FwShader)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushnumber(L, r); return 1; }
static int l_fw_shader_begin(lua_State *L)
{ fw_shader_begin((FwShader)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_shader_end(lua_State *L)
{ (void)L; fw_shader_end(); return 0; }
static int l_fw_shader_current(lua_State *L)
{ FwShader r = fw_shader_current(); lua_pushinteger(L, r); return 1; }
static int l_fw_shader_screen_begin(lua_State *L)
{ (void)L; fw_shader_screen_begin(); return 0; }
static int l_fw_shader_screen_end(lua_State *L)
{ fw_shader_screen_end((FwShader)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_loader_add(lua_State *L)
{ fw_loader_add((int32_t)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); return 0; }
static int l_fw_loader_add_font(lua_State *L)
{ fw_loader_add_font(luaL_optstring(L, 1, NULL), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_loader_add_step(lua_State *L)
{ fw_loader_add_step(luaL_optstring(L, 1, NULL)); return 0; }
static int l_fw_loader_start(lua_State *L)
{ (void)L; fw_loader_start(); return 0; }
static int l_fw_loader_clear(lua_State *L)
{ (void)L; fw_loader_clear(); return 0; }
static int l_fw_loader_set_budget(lua_State *L)
{ fw_loader_set_budget((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_loader_set_min_time(lua_State *L)
{ fw_loader_set_min_time((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_loader_loading(lua_State *L)
{ FwBool r = fw_loader_loading(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_loader_done(lua_State *L)
{ FwBool r = fw_loader_done(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_loader_progress(lua_State *L)
{ float r = fw_loader_progress(); lua_pushnumber(L, r); return 1; }
static int l_fw_loader_count(lua_State *L)
{ int32_t r = fw_loader_count(); lua_pushinteger(L, r); return 1; }
static int l_fw_loader_loaded(lua_State *L)
{ int32_t r = fw_loader_loaded(); lua_pushinteger(L, r); return 1; }
static int l_fw_loader_current(lua_State *L)
{ const char *r = fw_loader_current(); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_loader_failed(lua_State *L)
{ int32_t r = fw_loader_failed(); lua_pushinteger(L, r); return 1; }
static int l_fw_loader_failed_path(lua_State *L)
{ const char *r = fw_loader_failed_path((int32_t)luaL_checkinteger(L, 1)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_loader_step_pending(lua_State *L)
{ FwBool r = fw_loader_step_pending(luaL_optstring(L, 1, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_loader_step_done(lua_State *L)
{ (void)L; fw_loader_step_done(); return 0; }
static int l_fw_loader_texture(lua_State *L)
{ FwTexture r = fw_loader_texture(luaL_optstring(L, 1, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_loader_sound(lua_State *L)
{ FwSound r = fw_loader_sound(luaL_optstring(L, 1, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_loader_music(lua_State *L)
{ FwMusic r = fw_loader_music(luaL_optstring(L, 1, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_loader_data(lua_State *L)
{ FwData r = fw_loader_data(luaL_optstring(L, 1, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_loader_font(lua_State *L)
{ FwFont r = fw_loader_font(luaL_optstring(L, 1, NULL), (float)luaL_checknumber(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_loader_draw(lua_State *L)
{ fw_loader_draw((FwFont)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); return 0; }
static int l_fw_options_load(lua_State *L)
{ FwBool r = fw_options_load(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_options_save(lua_State *L)
{ FwBool r = fw_options_save(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_options_apply(lua_State *L)
{ (void)L; fw_options_apply(); return 0; }
static int l_fw_options_reset(lua_State *L)
{ (void)L; fw_options_reset(); return 0; }
static int l_fw_options_set(lua_State *L)
{ fw_options_set(luaL_optstring(L, 1, NULL), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_options_get(lua_State *L)
{ float r = fw_options_get(luaL_optstring(L, 1, NULL)); lua_pushnumber(L, r); return 1; }
static int l_fw_options_set_text(lua_State *L)
{ fw_options_set_text(luaL_optstring(L, 1, NULL), luaL_optstring(L, 2, NULL)); return 0; }
static int l_fw_options_get_text(lua_State *L)
{ const char *r = fw_options_get_text(luaL_optstring(L, 1, NULL)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_options_add_action(lua_State *L)
{ fw_options_add_action(luaL_optstring(L, 1, NULL), luaL_optstring(L, 2, NULL)); return 0; }
static int l_fw_options_menu(lua_State *L)
{ FwBool r = fw_options_menu(luaL_optstring(L, 1, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_options_menu_reset(lua_State *L)
{ (void)L; fw_options_menu_reset(); return 0; }
static int l_fw_counter_add(lua_State *L)
{ fw_counter_add(luaL_optstring(L, 1, NULL), luaL_checknumber(L, 2)); return 0; }
static int l_fw_counter_set(lua_State *L)
{ fw_counter_set(luaL_optstring(L, 1, NULL), luaL_checknumber(L, 2)); return 0; }
static int l_fw_counter_max(lua_State *L)
{ fw_counter_max(luaL_optstring(L, 1, NULL), luaL_checknumber(L, 2)); return 0; }
static int l_fw_counter_min(lua_State *L)
{ fw_counter_min(luaL_optstring(L, 1, NULL), luaL_checknumber(L, 2)); return 0; }
static int l_fw_counter_get(lua_State *L)
{ double r = fw_counter_get(luaL_optstring(L, 1, NULL)); lua_pushnumber(L, r); return 1; }
static int l_fw_counter_has(lua_State *L)
{ FwBool r = fw_counter_has(luaL_optstring(L, 1, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_achievement_add(lua_State *L)
{ fw_achievement_add(luaL_optstring(L, 1, NULL), luaL_optstring(L, 2, NULL), luaL_optstring(L, 3, NULL), luaL_checknumber(L, 4), arg_bool(L, 5)); return 0; }
static int l_fw_achievement_bind_counter(lua_State *L)
{ fw_achievement_bind_counter(luaL_optstring(L, 1, NULL), luaL_optstring(L, 2, NULL)); return 0; }
static int l_fw_achievement_unlock(lua_State *L)
{ FwBool r = fw_achievement_unlock(luaL_optstring(L, 1, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_achievement_unlocked(lua_State *L)
{ FwBool r = fw_achievement_unlocked(luaL_optstring(L, 1, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_achievement_progress(lua_State *L)
{ float r = fw_achievement_progress(luaL_optstring(L, 1, NULL)); lua_pushnumber(L, r); return 1; }
static int l_fw_achievement_count(lua_State *L)
{ int32_t r = fw_achievement_count(); lua_pushinteger(L, r); return 1; }
static int l_fw_achievement_unlocked_count(lua_State *L)
{ int32_t r = fw_achievement_unlocked_count(); lua_pushinteger(L, r); return 1; }
static int l_fw_achievement_id(lua_State *L)
{ const char *r = fw_achievement_id((int32_t)luaL_checkinteger(L, 1)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_achievement_name(lua_State *L)
{ const char *r = fw_achievement_name(luaL_optstring(L, 1, NULL)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_achievement_description(lua_State *L)
{ const char *r = fw_achievement_description(luaL_optstring(L, 1, NULL)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_achievement_just_unlocked(lua_State *L)
{ const char *r = fw_achievement_just_unlocked(); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_achievement_reset(lua_State *L)
{ (void)L; fw_achievement_reset(); return 0; }
static int l_fw_achievement_load(lua_State *L)
{ FwBool r = fw_achievement_load(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_achievement_save(lua_State *L)
{ FwBool r = fw_achievement_save(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_achievement_draw_toasts(lua_State *L)
{ fw_achievement_draw_toasts((FwFont)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_achievement_menu(lua_State *L)
{ FwBool r = fw_achievement_menu(luaL_optstring(L, 1, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_atlas_begin(lua_State *L)
{ fw_atlas_begin((int32_t)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_atlas_add(lua_State *L)
{ FwTexture r = fw_atlas_add(luaL_optstring(L, 1, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_atlas_add_texture(lua_State *L)
{ FwTexture r = fw_atlas_add_texture((FwTexture)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_atlas_end(lua_State *L)
{ int32_t r = fw_atlas_end(); lua_pushinteger(L, r); return 1; }
static int l_fw_atlas_page_count(lua_State *L)
{ int32_t r = fw_atlas_page_count(); lua_pushinteger(L, r); return 1; }
static int l_fw_atlas_page(lua_State *L)
{ FwTexture r = fw_atlas_page((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_texture_page(lua_State *L)
{ FwTexture r = fw_texture_page((FwTexture)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_chunks_create(lua_State *L)
{ FwChunks r = fw_chunks_create((int32_t)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (int32_t)luaL_checkinteger(L, 4)); lua_pushinteger(L, r); return 1; }
static int l_fw_chunks_free(lua_State *L)
{ fw_chunks_free((FwChunks)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_chunks_template(lua_State *L)
{ FwGrid r = fw_chunks_template((FwChunks)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_chunks_set_radius(lua_State *L)
{ fw_chunks_set_radius((FwChunks)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3)); return 0; }
static int l_fw_chunks_set_budget(lua_State *L)
{ fw_chunks_set_budget((FwChunks)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_chunks_set_files(lua_State *L)
{ fw_chunks_set_files((FwChunks)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); return 0; }
static int l_fw_chunks_data(lua_State *L)
{ FwData r = fw_chunks_data((FwChunks)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_chunks_update(lua_State *L)
{ fw_chunks_update((FwChunks)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_chunks_poll(lua_State *L)
{ int32_t r = fw_chunks_poll((FwChunks)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_chunks_event_x(lua_State *L)
{ int32_t r = fw_chunks_event_x((FwChunks)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_chunks_event_y(lua_State *L)
{ int32_t r = fw_chunks_event_y((FwChunks)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_chunks_event_grid(lua_State *L)
{ FwGrid r = fw_chunks_event_grid((FwChunks)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_chunks_get(lua_State *L)
{ int32_t r = fw_chunks_get((FwChunks)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3)); lua_pushinteger(L, r); return 1; }
static int l_fw_chunks_set(lua_State *L)
{ fw_chunks_set((FwChunks)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3), (int32_t)luaL_checkinteger(L, 4)); return 0; }
static int l_fw_chunks_get_at(lua_State *L)
{ int32_t r = fw_chunks_get_at((FwChunks)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); lua_pushinteger(L, r); return 1; }
static int l_fw_chunks_col_at(lua_State *L)
{ int32_t r = fw_chunks_col_at((FwChunks)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_chunks_row_at(lua_State *L)
{ int32_t r = fw_chunks_row_at((FwChunks)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_chunks_grid(lua_State *L)
{ FwGrid r = fw_chunks_grid((FwChunks)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3)); lua_pushinteger(L, r); return 1; }
static int l_fw_chunks_count(lua_State *L)
{ int32_t r = fw_chunks_count((FwChunks)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_chunks_pending(lua_State *L)
{ int32_t r = fw_chunks_pending((FwChunks)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_chunks_store(lua_State *L)
{ fw_chunks_store((FwChunks)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_chunks_clear(lua_State *L)
{ fw_chunks_clear((FwChunks)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_chunks_draw(lua_State *L)
{ fw_chunks_draw((FwChunks)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_chunks_draw_tiles(lua_State *L)
{ fw_chunks_draw_tiles((FwChunks)luaL_checkinteger(L, 1), (FwTileset)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_lockstep_start(lua_State *L)
{ FwBool r = fw_lockstep_start((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (uint32_t)luaL_checkinteger(L, 3)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_lockstep_stop(lua_State *L)
{ (void)L; fw_lockstep_stop(); return 0; }
static int l_fw_lockstep_running(lua_State *L)
{ FwBool r = fw_lockstep_running(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_lockstep_players(lua_State *L)
{ int32_t r = fw_lockstep_players(); lua_pushinteger(L, r); return 1; }
static int l_fw_lockstep_me(lua_State *L)
{ int32_t r = fw_lockstep_me(); lua_pushinteger(L, r); return 1; }
static int l_fw_lockstep_seed(lua_State *L)
{ uint32_t r = fw_lockstep_seed(); lua_pushinteger(L, r); return 1; }
static int l_fw_lockstep_player_left(lua_State *L)
{ FwBool r = fw_lockstep_player_left((int32_t)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_lockstep_send(lua_State *L)
{ fw_lockstep_send(luaL_optstring(L, 1, NULL)); return 0; }
static int l_fw_lockstep_next_tick(lua_State *L)
{ FwBool r = fw_lockstep_next_tick(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_lockstep_tick(lua_State *L)
{ int32_t r = fw_lockstep_tick(); lua_pushinteger(L, r); return 1; }
static int l_fw_lockstep_tick_seconds(lua_State *L)
{ float r = fw_lockstep_tick_seconds(); lua_pushnumber(L, r); return 1; }
static int l_fw_lockstep_command_count(lua_State *L)
{ int32_t r = fw_lockstep_command_count(); lua_pushinteger(L, r); return 1; }
static int l_fw_lockstep_command_player(lua_State *L)
{ int32_t r = fw_lockstep_command_player((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_lockstep_command_text(lua_State *L)
{ const char *r = fw_lockstep_command_text((int32_t)luaL_checkinteger(L, 1)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_lockstep_checksum(lua_State *L)
{ fw_lockstep_checksum((uint32_t)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_lockstep_mix(lua_State *L)
{ uint32_t r = fw_lockstep_mix((uint32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_lockstep_desync_tick(lua_State *L)
{ int32_t r = fw_lockstep_desync_tick(); lua_pushinteger(L, r); return 1; }
static int l_fw_lockstep_waiting(lua_State *L)
{ FwBool r = fw_lockstep_waiting(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_lockstep_waiting_for(lua_State *L)
{ int32_t r = fw_lockstep_waiting_for(); lua_pushinteger(L, r); return 1; }
static int l_fw_lockstep_alpha(lua_State *L)
{ float r = fw_lockstep_alpha(); lua_pushnumber(L, r); return 1; }
static int l_fw_editor_open(lua_State *L)
{ FwBool r = fw_editor_open((FwGrid)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_editor_close(lua_State *L)
{ (void)L; fw_editor_close(); return 0; }
static int l_fw_editor_active(lua_State *L)
{ FwBool r = fw_editor_active(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_editor_add_brush(lua_State *L)
{ fw_editor_add_brush((int32_t)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); return 0; }
static int l_fw_editor_clear_brushes(lua_State *L)
{ (void)L; fw_editor_clear_brushes(); return 0; }
static int l_fw_editor_set_tilesets(lua_State *L)
{ fw_editor_set_tilesets((FwTileset)luaL_checkinteger(L, 1), (FwTileset)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_editor_update(lua_State *L)
{ (void)L; fw_editor_update(); return 0; }
static int l_fw_editor_draw(lua_State *L)
{ (void)L; fw_editor_draw(); return 0; }
static int l_fw_editor_set_tool(lua_State *L)
{ fw_editor_set_tool((int32_t)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_editor_tool(lua_State *L)
{ int32_t r = fw_editor_tool(); lua_pushinteger(L, r); return 1; }
static int l_fw_editor_set_brush(lua_State *L)
{ fw_editor_set_brush((int32_t)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_editor_brush(lua_State *L)
{ int32_t r = fw_editor_brush(); lua_pushinteger(L, r); return 1; }
static int l_fw_editor_undo(lua_State *L)
{ FwBool r = fw_editor_undo(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_editor_redo(lua_State *L)
{ FwBool r = fw_editor_redo(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_editor_undo_count(lua_State *L)
{ int32_t r = fw_editor_undo_count(); lua_pushinteger(L, r); return 1; }
static int l_fw_editor_save(lua_State *L)
{ FwBool r = fw_editor_save(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_editor_changed(lua_State *L)
{ FwBool r = fw_editor_changed(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_editor_hover_col(lua_State *L)
{ int32_t r = fw_editor_hover_col(); lua_pushinteger(L, r); return 1; }
static int l_fw_editor_hover_row(lua_State *L)
{ int32_t r = fw_editor_hover_row(); lua_pushinteger(L, r); return 1; }
static int l_fw_skeleton_create(lua_State *L)
{ FwSkeleton r = fw_skeleton_create(); lua_pushinteger(L, r); return 1; }
static int l_fw_skeleton_load_dragonbones(lua_State *L)
{ FwSkeleton r = fw_skeleton_load_dragonbones(luaL_optstring(L, 1, NULL), luaL_optstring(L, 2, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_skeleton_free(lua_State *L)
{ fw_skeleton_free((FwSkeleton)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_skeleton_add_bone(lua_State *L)
{ int32_t r = fw_skeleton_add_bone((FwSkeleton)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), luaL_optstring(L, 3, NULL), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5), (float)luaL_checknumber(L, 6), (float)luaL_checknumber(L, 7)); lua_pushinteger(L, r); return 1; }
static int l_fw_skeleton_add_part(lua_State *L)
{ int32_t r = fw_skeleton_add_part((FwSkeleton)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), luaL_optstring(L, 3, NULL), (FwTexture)luaL_checkinteger(L, 4), (float)luaL_checknumber(L, 5), (float)luaL_checknumber(L, 6), (float)luaL_checknumber(L, 7), (float)luaL_checknumber(L, 8), (float)luaL_checknumber(L, 9), (float)luaL_checknumber(L, 10), (float)luaL_checknumber(L, 11)); lua_pushinteger(L, r); return 1; }
static int l_fw_skeleton_add_display(lua_State *L)
{ int32_t r = fw_skeleton_add_display((FwSkeleton)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), (FwTexture)luaL_checkinteger(L, 3), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5), (float)luaL_checknumber(L, 6), (float)luaL_checknumber(L, 7), (float)luaL_checknumber(L, 8), (float)luaL_checknumber(L, 9), (float)luaL_checknumber(L, 10)); lua_pushinteger(L, r); return 1; }
static int l_fw_skeleton_key_move(lua_State *L)
{ fw_skeleton_key_move((FwSkeleton)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), luaL_optstring(L, 3, NULL), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5), (float)luaL_checknumber(L, 6)); return 0; }
static int l_fw_skeleton_key_turn(lua_State *L)
{ fw_skeleton_key_turn((FwSkeleton)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), luaL_optstring(L, 3, NULL), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5)); return 0; }
static int l_fw_skeleton_key_scale(lua_State *L)
{ fw_skeleton_key_scale((FwSkeleton)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), luaL_optstring(L, 3, NULL), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5), (float)luaL_checknumber(L, 6)); return 0; }
static int l_fw_skeleton_key_display(lua_State *L)
{ fw_skeleton_key_display((FwSkeleton)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), luaL_optstring(L, 3, NULL), (float)luaL_checknumber(L, 4), (int32_t)luaL_checkinteger(L, 5)); return 0; }
static int l_fw_skeleton_add_event(lua_State *L)
{ fw_skeleton_add_event((FwSkeleton)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), (float)luaL_checknumber(L, 3), luaL_optstring(L, 4, NULL)); return 0; }
static int l_fw_skeleton_set_length(lua_State *L)
{ fw_skeleton_set_length((FwSkeleton)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_skeleton_play(lua_State *L)
{ fw_skeleton_play((FwSkeleton)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), arg_bool(L, 3)); return 0; }
static int l_fw_skeleton_set_mix(lua_State *L)
{ fw_skeleton_set_mix((FwSkeleton)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_skeleton_set_speed(lua_State *L)
{ fw_skeleton_set_speed((FwSkeleton)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_skeleton_update(lua_State *L)
{ fw_skeleton_update((FwSkeleton)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_skeleton_animation(lua_State *L)
{ const char *r = fw_skeleton_animation((FwSkeleton)luaL_checkinteger(L, 1)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_skeleton_time(lua_State *L)
{ float r = fw_skeleton_time((FwSkeleton)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_skeleton_finished(lua_State *L)
{ FwBool r = fw_skeleton_finished((FwSkeleton)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_skeleton_poll_event(lua_State *L)
{ const char *r = fw_skeleton_poll_event((FwSkeleton)luaL_checkinteger(L, 1)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_skeleton_animation_count(lua_State *L)
{ int32_t r = fw_skeleton_animation_count((FwSkeleton)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_skeleton_animation_name(lua_State *L)
{ const char *r = fw_skeleton_animation_name((FwSkeleton)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_skeleton_animation_length(lua_State *L)
{ float r = fw_skeleton_animation_length((FwSkeleton)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushnumber(L, r); return 1; }
static int l_fw_skeleton_draw(lua_State *L)
{ fw_skeleton_draw((FwSkeleton)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), arg_bool(L, 5)); return 0; }
static int l_fw_skeleton_set_color(lua_State *L)
{ fw_skeleton_set_color((FwSkeleton)luaL_checkinteger(L, 1), (FwColor)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_skeleton_draw_bones(lua_State *L)
{ fw_skeleton_draw_bones((FwSkeleton)luaL_checkinteger(L, 1), (FwColor)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_skeleton_bone_offset(lua_State *L)
{ fw_skeleton_bone_offset((FwSkeleton)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5)); return 0; }
static int l_fw_skeleton_set_display(lua_State *L)
{ fw_skeleton_set_display((FwSkeleton)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), (int32_t)luaL_checkinteger(L, 3)); return 0; }
static int l_fw_skeleton_bone_x(lua_State *L)
{ float r = fw_skeleton_bone_x((FwSkeleton)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), (float)luaL_checknumber(L, 3)); lua_pushnumber(L, r); return 1; }
static int l_fw_skeleton_bone_y(lua_State *L)
{ float r = fw_skeleton_bone_y((FwSkeleton)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), (float)luaL_checknumber(L, 3)); lua_pushnumber(L, r); return 1; }
static int l_fw_skeleton_bone_rotation(lua_State *L)
{ float r = fw_skeleton_bone_rotation((FwSkeleton)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushnumber(L, r); return 1; }
static int l_fw_skeleton_bone_count(lua_State *L)
{ int32_t r = fw_skeleton_bone_count((FwSkeleton)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_skeleton_part_count(lua_State *L)
{ int32_t r = fw_skeleton_part_count((FwSkeleton)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_video_load(lua_State *L)
{ FwVideo r = fw_video_load(luaL_optstring(L, 1, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_video_free(lua_State *L)
{ fw_video_free((FwVideo)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_video_play(lua_State *L)
{ fw_video_play((FwVideo)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_video_pause(lua_State *L)
{ fw_video_pause((FwVideo)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_video_stop(lua_State *L)
{ fw_video_stop((FwVideo)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_video_seek(lua_State *L)
{ fw_video_seek((FwVideo)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_video_set_loop(lua_State *L)
{ fw_video_set_loop((FwVideo)luaL_checkinteger(L, 1), arg_bool(L, 2)); return 0; }
static int l_fw_video_set_volume(lua_State *L)
{ fw_video_set_volume((FwVideo)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_video_update(lua_State *L)
{ fw_video_update((FwVideo)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_video_draw(lua_State *L)
{ fw_video_draw((FwVideo)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5)); return 0; }
static int l_fw_video_draw_fit(lua_State *L)
{ fw_video_draw_fit((FwVideo)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5)); return 0; }
static int l_fw_video_texture(lua_State *L)
{ FwTexture r = fw_video_texture((FwVideo)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_video_playing(lua_State *L)
{ FwBool r = fw_video_playing((FwVideo)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_video_finished(lua_State *L)
{ FwBool r = fw_video_finished((FwVideo)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_video_time(lua_State *L)
{ float r = fw_video_time((FwVideo)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_video_duration(lua_State *L)
{ float r = fw_video_duration((FwVideo)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_video_fps(lua_State *L)
{ float r = fw_video_fps((FwVideo)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_video_width(lua_State *L)
{ int32_t r = fw_video_width((FwVideo)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_video_height(lua_State *L)
{ int32_t r = fw_video_height((FwVideo)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_video_frame(lua_State *L)
{ int32_t r = fw_video_frame((FwVideo)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_video_has_audio(lua_State *L)
{ FwBool r = fw_video_has_audio((FwVideo)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_mods_scan(lua_State *L)
{ int32_t r = fw_mods_scan(luaL_optstring(L, 1, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_mod_count(lua_State *L)
{ int32_t r = fw_mod_count(); lua_pushinteger(L, r); return 1; }
static int l_fw_mod_id(lua_State *L)
{ const char *r = fw_mod_id((int32_t)luaL_checkinteger(L, 1)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_mod_title(lua_State *L)
{ const char *r = fw_mod_title((int32_t)luaL_checkinteger(L, 1)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_mod_info(lua_State *L)
{ const char *r = fw_mod_info((int32_t)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_mod_is_pack(lua_State *L)
{ FwBool r = fw_mod_is_pack((int32_t)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_mod_enabled(lua_State *L)
{ FwBool r = fw_mod_enabled((int32_t)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_mod_set_enabled(lua_State *L)
{ fw_mod_set_enabled((int32_t)luaL_checkinteger(L, 1), arg_bool(L, 2)); return 0; }
static int l_fw_mod_move(lua_State *L)
{ int32_t r = fw_mod_move((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_mod_find(lua_State *L)
{ int32_t r = fw_mod_find(luaL_optstring(L, 1, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_mods_apply(lua_State *L)
{ int32_t r = fw_mods_apply(); lua_pushinteger(L, r); return 1; }
static int l_fw_mods_save_order(lua_State *L)
{ FwBool r = fw_mods_save_order(luaL_optstring(L, 1, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_mods_load_order(lua_State *L)
{ FwBool r = fw_mods_load_order(luaL_optstring(L, 1, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_snapshot_save(lua_State *L)
{ FwBool r = fw_snapshot_save(luaL_optstring(L, 1, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_snapshot_compare(lua_State *L)
{ int32_t r = fw_snapshot_compare(luaL_optstring(L, 1, NULL), (int32_t)luaL_checkinteger(L, 2), luaL_optstring(L, 3, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_snapshot_diff_x(lua_State *L)
{ int32_t r = fw_snapshot_diff_x(); lua_pushinteger(L, r); return 1; }
static int l_fw_snapshot_diff_y(lua_State *L)
{ int32_t r = fw_snapshot_diff_y(); lua_pushinteger(L, r); return 1; }
static int l_fw_snapshot_diff_w(lua_State *L)
{ int32_t r = fw_snapshot_diff_w(); lua_pushinteger(L, r); return 1; }
static int l_fw_snapshot_diff_h(lua_State *L)
{ int32_t r = fw_snapshot_diff_h(); lua_pushinteger(L, r); return 1; }
static int l_fw_snapshot_max_delta(lua_State *L)
{ int32_t r = fw_snapshot_max_delta(); lua_pushinteger(L, r); return 1; }
static int l_fw_rigid_set_gravity(lua_State *L)
{ fw_rigid_set_gravity((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_rigid_set_iterations(lua_State *L)
{ fw_rigid_set_iterations((int32_t)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_rigid_set_paused(lua_State *L)
{ fw_rigid_set_paused(arg_bool(L, 1)); return 0; }
static int l_fw_rigid_clear(lua_State *L)
{ (void)L; fw_rigid_clear(); return 0; }
static int l_fw_rigid_count(lua_State *L)
{ int32_t r = fw_rigid_count(); lua_pushinteger(L, r); return 1; }
static int l_fw_rigid_add_tilemap(lua_State *L)
{ int32_t r = fw_rigid_add_tilemap((FwTilemap)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_rigid_box(lua_State *L)
{ FwRigid r = fw_rigid_box((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5)); lua_pushinteger(L, r); return 1; }
static int l_fw_rigid_circle(lua_State *L)
{ FwRigid r = fw_rigid_circle((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4)); lua_pushinteger(L, r); return 1; }
static int l_fw_rigid_polygon(lua_State *L)
{ FwRigid r = fw_rigid_polygon((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), luaL_optstring(L, 3, NULL), (float)luaL_checknumber(L, 4)); lua_pushinteger(L, r); return 1; }
static int l_fw_rigid_free(lua_State *L)
{ fw_rigid_free((FwRigid)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_rigid_is_valid(lua_State *L)
{ FwBool r = fw_rigid_is_valid((FwRigid)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_rigid_x(lua_State *L)
{ float r = fw_rigid_x((FwRigid)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_rigid_y(lua_State *L)
{ float r = fw_rigid_y((FwRigid)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_rigid_angle(lua_State *L)
{ float r = fw_rigid_angle((FwRigid)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_rigid_set_position(lua_State *L)
{ fw_rigid_set_position((FwRigid)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_rigid_set_angle(lua_State *L)
{ fw_rigid_set_angle((FwRigid)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_rigid_vx(lua_State *L)
{ float r = fw_rigid_vx((FwRigid)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_rigid_vy(lua_State *L)
{ float r = fw_rigid_vy((FwRigid)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_rigid_spin(lua_State *L)
{ float r = fw_rigid_spin((FwRigid)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_rigid_set_velocity(lua_State *L)
{ fw_rigid_set_velocity((FwRigid)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_rigid_set_spin(lua_State *L)
{ fw_rigid_set_spin((FwRigid)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_rigid_apply_impulse(lua_State *L)
{ fw_rigid_apply_impulse((FwRigid)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5)); return 0; }
static int l_fw_rigid_apply_force(lua_State *L)
{ fw_rigid_apply_force((FwRigid)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5)); return 0; }
static int l_fw_rigid_apply_torque(lua_State *L)
{ fw_rigid_apply_torque((FwRigid)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_rigid_set_friction(lua_State *L)
{ fw_rigid_set_friction((FwRigid)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_rigid_set_bounce(lua_State *L)
{ fw_rigid_set_bounce((FwRigid)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_rigid_set_damping(lua_State *L)
{ fw_rigid_set_damping((FwRigid)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_rigid_set_gravity_scale(lua_State *L)
{ fw_rigid_set_gravity_scale((FwRigid)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_rigid_set_fixed_rotation(lua_State *L)
{ fw_rigid_set_fixed_rotation((FwRigid)luaL_checkinteger(L, 1), arg_bool(L, 2)); return 0; }
static int l_fw_rigid_set_layers(lua_State *L)
{ fw_rigid_set_layers((FwRigid)luaL_checkinteger(L, 1), (uint32_t)luaL_checkinteger(L, 2), (uint32_t)luaL_checkinteger(L, 3)); return 0; }
static int l_fw_rigid_mass(lua_State *L)
{ float r = fw_rigid_mass((FwRigid)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_rigid_shape(lua_State *L)
{ int32_t r = fw_rigid_shape((FwRigid)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_rigid_radius(lua_State *L)
{ float r = fw_rigid_radius((FwRigid)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_rigid_point_count(lua_State *L)
{ int32_t r = fw_rigid_point_count((FwRigid)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_rigid_point_x(lua_State *L)
{ float r = fw_rigid_point_x((FwRigid)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushnumber(L, r); return 1; }
static int l_fw_rigid_point_y(lua_State *L)
{ float r = fw_rigid_point_y((FwRigid)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushnumber(L, r); return 1; }
static int l_fw_rigid_touching(lua_State *L)
{ FwBool r = fw_rigid_touching((FwRigid)luaL_checkinteger(L, 1), (FwRigid)luaL_checkinteger(L, 2)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_rigid_contact_count(lua_State *L)
{ int32_t r = fw_rigid_contact_count((FwRigid)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_rigid_hit_count(lua_State *L)
{ int32_t r = fw_rigid_hit_count(); lua_pushinteger(L, r); return 1; }
static int l_fw_rigid_hit_a(lua_State *L)
{ FwRigid r = fw_rigid_hit_a((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_rigid_hit_b(lua_State *L)
{ FwRigid r = fw_rigid_hit_b((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_rigid_hit_speed(lua_State *L)
{ float r = fw_rigid_hit_speed((int32_t)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_rigid_hit_x(lua_State *L)
{ float r = fw_rigid_hit_x((int32_t)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_rigid_hit_y(lua_State *L)
{ float r = fw_rigid_hit_y((int32_t)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_rigid_at(lua_State *L)
{ FwRigid r = fw_rigid_at((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_rigid_raycast(lua_State *L)
{ FwRigid r = fw_rigid_raycast((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4)); lua_pushinteger(L, r); return 1; }
static int l_fw_rigid_ray_x(lua_State *L)
{ float r = fw_rigid_ray_x(); lua_pushnumber(L, r); return 1; }
static int l_fw_rigid_ray_y(lua_State *L)
{ float r = fw_rigid_ray_y(); lua_pushnumber(L, r); return 1; }
static int l_fw_rigid_ray_normal_x(lua_State *L)
{ float r = fw_rigid_ray_normal_x(); lua_pushnumber(L, r); return 1; }
static int l_fw_rigid_ray_normal_y(lua_State *L)
{ float r = fw_rigid_ray_normal_y(); lua_pushnumber(L, r); return 1; }
static int l_fw_rigid_ray_fraction(lua_State *L)
{ float r = fw_rigid_ray_fraction(); lua_pushnumber(L, r); return 1; }
static int l_fw_joint_pin(lua_State *L)
{ FwJoint r = fw_joint_pin((FwRigid)luaL_checkinteger(L, 1), (FwRigid)luaL_checkinteger(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4)); lua_pushinteger(L, r); return 1; }
static int l_fw_joint_distance(lua_State *L)
{ FwJoint r = fw_joint_distance((FwRigid)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (FwRigid)luaL_checkinteger(L, 4), (float)luaL_checknumber(L, 5), (float)luaL_checknumber(L, 6)); lua_pushinteger(L, r); return 1; }
static int l_fw_joint_mouse(lua_State *L)
{ FwJoint r = fw_joint_mouse((FwRigid)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4)); lua_pushinteger(L, r); return 1; }
static int l_fw_joint_free(lua_State *L)
{ fw_joint_free((FwJoint)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_joint_is_valid(lua_State *L)
{ FwBool r = fw_joint_is_valid((FwJoint)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_joint_type(lua_State *L)
{ int32_t r = fw_joint_type((FwJoint)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_joint_set_target(lua_State *L)
{ fw_joint_set_target((FwJoint)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_joint_set_motor(lua_State *L)
{ fw_joint_set_motor((FwJoint)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_joint_set_limits(lua_State *L)
{ fw_joint_set_limits((FwJoint)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_joint_set_length(lua_State *L)
{ fw_joint_set_length((FwJoint)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_joint_set_spring(lua_State *L)
{ fw_joint_set_spring((FwJoint)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_joint_set_rope(lua_State *L)
{ fw_joint_set_rope((FwJoint)luaL_checkinteger(L, 1), arg_bool(L, 2)); return 0; }
static int l_fw_joint_set_break_force(lua_State *L)
{ fw_joint_set_break_force((FwJoint)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_joint_broken(lua_State *L)
{ FwBool r = fw_joint_broken((FwJoint)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_joint_force(lua_State *L)
{ float r = fw_joint_force((FwJoint)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_joint_angle(lua_State *L)
{ float r = fw_joint_angle((FwJoint)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_joint_ax(lua_State *L)
{ float r = fw_joint_ax((FwJoint)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_joint_ay(lua_State *L)
{ float r = fw_joint_ay((FwJoint)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_joint_bx(lua_State *L)
{ float r = fw_joint_bx((FwJoint)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_joint_by(lua_State *L)
{ float r = fw_joint_by((FwJoint)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_rigid_draw(lua_State *L)
{ fw_rigid_draw((FwRigid)luaL_checkinteger(L, 1), (FwColor)luaL_checkinteger(L, 2), (FwColor)luaL_checkinteger(L, 3)); return 0; }
static int l_fw_joint_draw(lua_State *L)
{ fw_joint_draw((FwJoint)luaL_checkinteger(L, 1), (FwColor)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_rigid_draw_world(lua_State *L)
{ fw_rigid_draw_world((FwColor)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_effects_supported(lua_State *L)
{ FwBool r = fw_effects_supported(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_effects_set(lua_State *L)
{ fw_effects_set((int32_t)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_effects_pulse(lua_State *L)
{ fw_effects_pulse((int32_t)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_effects_get(lua_State *L)
{ float r = fw_effects_get((int32_t)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_effects_active(lua_State *L)
{ FwBool r = fw_effects_active(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_effects_clear(lua_State *L)
{ (void)L; fw_effects_clear(); return 0; }
static int l_fw_effects_begin(lua_State *L)
{ (void)L; fw_effects_begin(); return 0; }
static int l_fw_effects_end(lua_State *L)
{ (void)L; fw_effects_end(); return 0; }
static int l_fw_link_host(lua_State *L)
{ FwBool r = fw_link_host((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), luaL_optstring(L, 3, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_link_connect(lua_State *L)
{ FwBool r = fw_link_connect(luaL_optstring(L, 1, NULL), (int32_t)luaL_checkinteger(L, 2)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_link_close(lua_State *L)
{ (void)L; fw_link_close(); return 0; }
static int l_fw_link_is_host(lua_State *L)
{ FwBool r = fw_link_is_host(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_link_is_connected(lua_State *L)
{ FwBool r = fw_link_is_connected(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_link_me(lua_State *L)
{ int32_t r = fw_link_me(); lua_pushinteger(L, r); return 1; }
static int l_fw_link_poll(lua_State *L)
{ int32_t r = fw_link_poll(); lua_pushinteger(L, r); return 1; }
static int l_fw_link_event_peer(lua_State *L)
{ int32_t r = fw_link_event_peer(); lua_pushinteger(L, r); return 1; }
static int l_fw_link_event_text(lua_State *L)
{ const char *r = fw_link_event_text(); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_link_event_address(lua_State *L)
{ const char *r = fw_link_event_address(); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_link_send(lua_State *L)
{ FwBool r = fw_link_send((int32_t)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), (int32_t)luaL_checkinteger(L, 3)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_link_broadcast(lua_State *L)
{ fw_link_broadcast(luaL_optstring(L, 1, NULL), (int32_t)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_link_kick(lua_State *L)
{ fw_link_kick((int32_t)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_link_peer_count(lua_State *L)
{ int32_t r = fw_link_peer_count(); lua_pushinteger(L, r); return 1; }
static int l_fw_link_peer(lua_State *L)
{ int32_t r = fw_link_peer((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_link_ping(lua_State *L)
{ float r = fw_link_ping((int32_t)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_link_discover(lua_State *L)
{ FwBool r = fw_link_discover((int32_t)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_link_simulate(lua_State *L)
{ fw_link_simulate((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_replica_set_rate(lua_State *L)
{ fw_replica_set_rate((int32_t)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_replica_set_delay(lua_State *L)
{ fw_replica_set_delay((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_replica_set(lua_State *L)
{ fw_replica_set((int32_t)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (int32_t)luaL_checkinteger(L, 5)); return 0; }
static int l_fw_replica_remove(lua_State *L)
{ fw_replica_remove((int32_t)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_replica_next_input(lua_State *L)
{ FwBool r = fw_replica_next_input((int32_t)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_replica_input_buttons(lua_State *L)
{ int32_t r = fw_replica_input_buttons(); lua_pushinteger(L, r); return 1; }
static int l_fw_replica_input_x(lua_State *L)
{ float r = fw_replica_input_x(); lua_pushnumber(L, r); return 1; }
static int l_fw_replica_input_y(lua_State *L)
{ float r = fw_replica_input_y(); lua_pushnumber(L, r); return 1; }
static int l_fw_replica_send_input(lua_State *L)
{ fw_replica_send_input((int32_t)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_replica_pending_count(lua_State *L)
{ int32_t r = fw_replica_pending_count(); lua_pushinteger(L, r); return 1; }
static int l_fw_replica_pending_buttons(lua_State *L)
{ int32_t r = fw_replica_pending_buttons((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_replica_pending_x(lua_State *L)
{ float r = fw_replica_pending_x((int32_t)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_replica_pending_y(lua_State *L)
{ float r = fw_replica_pending_y((int32_t)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_replica_count(lua_State *L)
{ int32_t r = fw_replica_count(); lua_pushinteger(L, r); return 1; }
static int l_fw_replica_id(lua_State *L)
{ int32_t r = fw_replica_id((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_replica_exists(lua_State *L)
{ FwBool r = fw_replica_exists((int32_t)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_replica_x(lua_State *L)
{ float r = fw_replica_x((int32_t)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_replica_y(lua_State *L)
{ float r = fw_replica_y((int32_t)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_replica_angle(lua_State *L)
{ float r = fw_replica_angle((int32_t)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_replica_state(lua_State *L)
{ int32_t r = fw_replica_state((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_replica_latest_x(lua_State *L)
{ float r = fw_replica_latest_x((int32_t)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_replica_latest_y(lua_State *L)
{ float r = fw_replica_latest_y((int32_t)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_replica_latest_angle(lua_State *L)
{ float r = fw_replica_latest_angle((int32_t)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_lobby_set_name(lua_State *L)
{ fw_lobby_set_name(luaL_optstring(L, 1, NULL)); return 0; }
static int l_fw_lobby_set_ready(lua_State *L)
{ fw_lobby_set_ready(arg_bool(L, 1)); return 0; }
static int l_fw_lobby_count(lua_State *L)
{ int32_t r = fw_lobby_count(); lua_pushinteger(L, r); return 1; }
static int l_fw_lobby_player(lua_State *L)
{ int32_t r = fw_lobby_player((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_lobby_name(lua_State *L)
{ const char *r = fw_lobby_name((int32_t)luaL_checkinteger(L, 1)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_lobby_is_ready(lua_State *L)
{ FwBool r = fw_lobby_is_ready((int32_t)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_lobby_all_ready(lua_State *L)
{ FwBool r = fw_lobby_all_ready(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_lobby_start(lua_State *L)
{ fw_lobby_start(luaL_optstring(L, 1, NULL)); return 0; }
static int l_fw_lobby_started(lua_State *L)
{ FwBool r = fw_lobby_started(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_lobby_start_text(lua_State *L)
{ const char *r = fw_lobby_start_text(); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_fx_int(lua_State *L)
{ int32_t r = fw_fx_int((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_fx_ratio(lua_State *L)
{ int32_t r = fw_fx_ratio((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_fx_parse(lua_State *L)
{ int32_t r = fw_fx_parse(luaL_optstring(L, 1, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_fx_from_float(lua_State *L)
{ int32_t r = fw_fx_from_float((float)luaL_checknumber(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_fx_to_float(lua_State *L)
{ float r = fw_fx_to_float((int32_t)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_fx_to_int(lua_State *L)
{ int32_t r = fw_fx_to_int((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_fx_round(lua_State *L)
{ int32_t r = fw_fx_round((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_fx_text(lua_State *L)
{ const char *r = fw_fx_text((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_fx_mul(lua_State *L)
{ int32_t r = fw_fx_mul((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_fx_div(lua_State *L)
{ int32_t r = fw_fx_div((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_fx_sqrt(lua_State *L)
{ int32_t r = fw_fx_sqrt((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_fx_lerp(lua_State *L)
{ int32_t r = fw_fx_lerp((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3)); lua_pushinteger(L, r); return 1; }
static int l_fw_fx_sin(lua_State *L)
{ int32_t r = fw_fx_sin((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_fx_cos(lua_State *L)
{ int32_t r = fw_fx_cos((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_fx_atan2(lua_State *L)
{ int32_t r = fw_fx_atan2((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_fx_angle_diff(lua_State *L)
{ int32_t r = fw_fx_angle_diff((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_fx_length(lua_State *L)
{ int32_t r = fw_fx_length((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_fx_distance(lua_State *L)
{ int32_t r = fw_fx_distance((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3), (int32_t)luaL_checkinteger(L, 4)); lua_pushinteger(L, r); return 1; }
static int l_fw_fx_signature(lua_State *L)
{ uint32_t r = fw_fx_signature(); lua_pushinteger(L, r); return 1; }
static int l_fw_rich_set_icon(lua_State *L)
{ fw_rich_set_icon(luaL_optstring(L, 1, NULL), (FwTexture)luaL_checkinteger(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5), (float)luaL_checknumber(L, 6)); return 0; }
static int l_fw_rich_set_color(lua_State *L)
{ fw_rich_set_color(luaL_optstring(L, 1, NULL), (FwColor)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_rich_draw(lua_State *L)
{ int32_t r = fw_rich_draw((FwFont)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5), (int32_t)luaL_checkinteger(L, 6), (FwColor)luaL_checkinteger(L, 7)); lua_pushinteger(L, r); return 1; }
static int l_fw_rich_draw_partial(lua_State *L)
{ int32_t r = fw_rich_draw_partial((FwFont)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5), (int32_t)luaL_checkinteger(L, 6), (FwColor)luaL_checkinteger(L, 7), (int32_t)luaL_checkinteger(L, 8)); lua_pushinteger(L, r); return 1; }
static int l_fw_rich_width(lua_State *L)
{ int32_t r = fw_rich_width((FwFont)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), (float)luaL_checknumber(L, 3)); lua_pushinteger(L, r); return 1; }
static int l_fw_rich_height(lua_State *L)
{ int32_t r = fw_rich_height((FwFont)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), (float)luaL_checknumber(L, 3)); lua_pushinteger(L, r); return 1; }
static int l_fw_rich_length(lua_State *L)
{ int32_t r = fw_rich_length(luaL_optstring(L, 1, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_rich_plain(lua_State *L)
{ const char *r = fw_rich_plain(luaL_optstring(L, 1, NULL)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_layout_screen(lua_State *L)
{ (void)L; fw_layout_screen(); return 0; }
static int l_fw_layout_set(lua_State *L)
{ fw_layout_set((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4)); return 0; }
static int l_fw_layout_anchor(lua_State *L)
{ fw_layout_anchor((int32_t)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4)); return 0; }
static int l_fw_layout_cut_top(lua_State *L)
{ fw_layout_cut_top((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_layout_cut_bottom(lua_State *L)
{ fw_layout_cut_bottom((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_layout_cut_left(lua_State *L)
{ fw_layout_cut_left((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_layout_cut_right(lua_State *L)
{ fw_layout_cut_right((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_layout_inset(lua_State *L)
{ fw_layout_inset((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_layout_rest(lua_State *L)
{ (void)L; fw_layout_rest(); return 0; }
static int l_fw_layout_grid(lua_State *L)
{ fw_layout_grid((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3)); return 0; }
static int l_fw_layout_use(lua_State *L)
{ (void)L; fw_layout_use(); return 0; }
static int l_fw_layout_push(lua_State *L)
{ (void)L; fw_layout_push(); return 0; }
static int l_fw_layout_pop(lua_State *L)
{ (void)L; fw_layout_pop(); return 0; }
static int l_fw_layout_x(lua_State *L)
{ float r = fw_layout_x(); lua_pushnumber(L, r); return 1; }
static int l_fw_layout_y(lua_State *L)
{ float r = fw_layout_y(); lua_pushnumber(L, r); return 1; }
static int l_fw_layout_w(lua_State *L)
{ float r = fw_layout_w(); lua_pushnumber(L, r); return 1; }
static int l_fw_layout_h(lua_State *L)
{ float r = fw_layout_h(); lua_pushnumber(L, r); return 1; }
static int l_fw_layout_hovered(lua_State *L)
{ FwBool r = fw_layout_hovered(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_drag_source(lua_State *L)
{ FwBool r = fw_drag_source((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (int32_t)luaL_checkinteger(L, 5), (int32_t)luaL_checkinteger(L, 6)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_drag_over(lua_State *L)
{ FwBool r = fw_drag_over((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_drag_drop(lua_State *L)
{ FwBool r = fw_drag_drop((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_drag_missed(lua_State *L)
{ FwBool r = fw_drag_missed(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_drag_active(lua_State *L)
{ FwBool r = fw_drag_active(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_drag_kind(lua_State *L)
{ int32_t r = fw_drag_kind(); lua_pushinteger(L, r); return 1; }
static int l_fw_drag_value(lua_State *L)
{ int32_t r = fw_drag_value(); lua_pushinteger(L, r); return 1; }
static int l_fw_drag_x(lua_State *L)
{ float r = fw_drag_x(); lua_pushnumber(L, r); return 1; }
static int l_fw_drag_y(lua_State *L)
{ float r = fw_drag_y(); lua_pushnumber(L, r); return 1; }
static int l_fw_drag_from_x(lua_State *L)
{ float r = fw_drag_from_x(); lua_pushnumber(L, r); return 1; }
static int l_fw_drag_from_y(lua_State *L)
{ float r = fw_drag_from_y(); lua_pushnumber(L, r); return 1; }
static int l_fw_drag_cancel(lua_State *L)
{ (void)L; fw_drag_cancel(); return 0; }
static int l_fw_rng_create(lua_State *L)
{ FwRng r = fw_rng_create((uint32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_rng_free(lua_State *L)
{ fw_rng_free((FwRng)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_rng_seed(lua_State *L)
{ fw_rng_seed((FwRng)luaL_checkinteger(L, 1), (uint32_t)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_rng_state(lua_State *L)
{ uint32_t r = fw_rng_state((FwRng)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_rng_int(lua_State *L)
{ int32_t r = fw_rng_int((FwRng)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3)); lua_pushinteger(L, r); return 1; }
static int l_fw_rng_float(lua_State *L)
{ float r = fw_rng_float((FwRng)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); lua_pushnumber(L, r); return 1; }
static int l_fw_rng_pick(lua_State *L)
{ int32_t r = fw_rng_pick((FwRng)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_seed_text(lua_State *L)
{ uint32_t r = fw_seed_text(luaL_optstring(L, 1, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_seed_mix(lua_State *L)
{ uint32_t r = fw_seed_mix((uint32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3)); lua_pushinteger(L, r); return 1; }
static int l_fw_scatter(lua_State *L)
{ int32_t r = fw_scatter((FwRng)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5), (float)luaL_checknumber(L, 6), (int32_t)luaL_checkinteger(L, 7)); lua_pushinteger(L, r); return 1; }
static int l_fw_scatter_grid(lua_State *L)
{ int32_t r = fw_scatter_grid((FwGrid)luaL_checkinteger(L, 1), (FwRng)luaL_checkinteger(L, 2), luaL_optstring(L, 3, NULL), (float)luaL_checknumber(L, 4), (int32_t)luaL_checkinteger(L, 5)); lua_pushinteger(L, r); return 1; }
static int l_fw_scatter_x(lua_State *L)
{ float r = fw_scatter_x((int32_t)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_scatter_y(lua_State *L)
{ float r = fw_scatter_y((int32_t)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_grid_biomes(lua_State *L)
{ fw_grid_biomes((FwGrid)luaL_checkinteger(L, 1), (uint32_t)luaL_checkinteger(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), luaL_optstring(L, 5, NULL)); return 0; }
static int l_fw_grid_synthesize(lua_State *L)
{ FwBool r = fw_grid_synthesize((FwGrid)luaL_checkinteger(L, 1), (FwGrid)luaL_checkinteger(L, 2), (uint32_t)luaL_checkinteger(L, 3), (int32_t)luaL_checkinteger(L, 4)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_names_create(lua_State *L)
{ FwNames r = fw_names_create(luaL_optstring(L, 1, NULL), (int32_t)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_names_free(lua_State *L)
{ fw_names_free((FwNames)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_names_make(lua_State *L)
{ const char *r = fw_names_make((FwNames)luaL_checkinteger(L, 1), (FwRng)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3), (int32_t)luaL_checkinteger(L, 4)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_space_create(lua_State *L)
{ FwSpace r = fw_space_create((float)luaL_checknumber(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_space_free(lua_State *L)
{ fw_space_free((FwSpace)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_space_clear(lua_State *L)
{ fw_space_clear((FwSpace)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_space_set(lua_State *L)
{ fw_space_set((FwSpace)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5)); return 0; }
static int l_fw_space_remove(lua_State *L)
{ fw_space_remove((FwSpace)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_space_has(lua_State *L)
{ FwBool r = fw_space_has((FwSpace)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_space_count(lua_State *L)
{ int32_t r = fw_space_count((FwSpace)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_space_query_radius(lua_State *L)
{ int32_t r = fw_space_query_radius((FwSpace)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4)); lua_pushinteger(L, r); return 1; }
static int l_fw_space_query_rect(lua_State *L)
{ int32_t r = fw_space_query_rect((FwSpace)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (float)luaL_checknumber(L, 5)); lua_pushinteger(L, r); return 1; }
static int l_fw_space_result(lua_State *L)
{ int32_t r = fw_space_result((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_space_nearest(lua_State *L)
{ int32_t r = fw_space_nearest((FwSpace)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), (int32_t)luaL_checkinteger(L, 5)); lua_pushinteger(L, r); return 1; }
static int l_fw_path_request(lua_State *L)
{ FwJob r = fw_path_request((FwGrid)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3), (int32_t)luaL_checkinteger(L, 4), (int32_t)luaL_checkinteger(L, 5), luaL_optstring(L, 6, NULL), arg_bool(L, 7)); lua_pushinteger(L, r); return 1; }
static int l_fw_job_done(lua_State *L)
{ FwBool r = fw_job_done((FwJob)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_job_wait(lua_State *L)
{ fw_job_wait((FwJob)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_job_path_length(lua_State *L)
{ int32_t r = fw_job_path_length((FwJob)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_job_path_col(lua_State *L)
{ int32_t r = fw_job_path_col((FwJob)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_job_path_row(lua_State *L)
{ int32_t r = fw_job_path_row((FwJob)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_job_path_cost(lua_State *L)
{ float r = fw_job_path_cost((FwJob)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_job_free(lua_State *L)
{ fw_job_free((FwJob)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_jobs_pending(lua_State *L)
{ int32_t r = fw_jobs_pending(); lua_pushinteger(L, r); return 1; }
static int l_fw_jobs_wait_all(lua_State *L)
{ (void)L; fw_jobs_wait_all(); return 0; }
static int l_fw_jobs_set_threads(lua_State *L)
{ fw_jobs_set_threads((int32_t)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_jobs_threads(lua_State *L)
{ int32_t r = fw_jobs_threads(); lua_pushinteger(L, r); return 1; }
static int l_fw_access_set_colorblind(lua_State *L)
{ fw_access_set_colorblind((int32_t)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_access_simulate_colorblind(lua_State *L)
{ fw_access_simulate_colorblind((int32_t)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_access_colorblind(lua_State *L)
{ int32_t r = fw_access_colorblind(); lua_pushinteger(L, r); return 1; }
static int l_fw_access_simulating(lua_State *L)
{ FwBool r = fw_access_simulating(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_access_set_text_scale(lua_State *L)
{ fw_access_set_text_scale((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_access_text_scale(lua_State *L)
{ float r = fw_access_text_scale(); lua_pushnumber(L, r); return 1; }
static int l_fw_access_set_shake(lua_State *L)
{ fw_access_set_shake((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_access_shake(lua_State *L)
{ float r = fw_access_shake(); lua_pushnumber(L, r); return 1; }
static int l_fw_access_set_flashes(lua_State *L)
{ fw_access_set_flashes((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_access_flashes(lua_State *L)
{ float r = fw_access_flashes(); lua_pushnumber(L, r); return 1; }
static int l_fw_access_reset(lua_State *L)
{ (void)L; fw_access_reset(); return 0; }
static int l_fw_subtitle_show(lua_State *L)
{ fw_subtitle_show(luaL_optstring(L, 1, NULL), luaL_optstring(L, 2, NULL), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_subtitle_clear(lua_State *L)
{ (void)L; fw_subtitle_clear(); return 0; }
static int l_fw_subtitles_set_enabled(lua_State *L)
{ fw_subtitles_set_enabled(arg_bool(L, 1)); return 0; }
static int l_fw_subtitles_enabled(lua_State *L)
{ FwBool r = fw_subtitles_enabled(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_sound_set_caption(lua_State *L)
{ fw_sound_set_caption((FwSound)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); return 0; }
static int l_fw_subtitles_set_captions(lua_State *L)
{ fw_subtitles_set_captions(arg_bool(L, 1)); return 0; }
static int l_fw_subtitles_captions(lua_State *L)
{ FwBool r = fw_subtitles_captions(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_subtitles_set_font(lua_State *L)
{ fw_subtitles_set_font((FwFont)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_subtitles_set_colors(lua_State *L)
{ fw_subtitles_set_colors((FwColor)luaL_checkinteger(L, 1), (FwColor)luaL_checkinteger(L, 2), (FwColor)luaL_checkinteger(L, 3)); return 0; }
static int l_fw_subtitles_set_margin(lua_State *L)
{ fw_subtitles_set_margin((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_subtitles_draw(lua_State *L)
{ (void)L; fw_subtitles_draw(); return 0; }
static int l_fw_subtitles_count(lua_State *L)
{ int32_t r = fw_subtitles_count(); lua_pushinteger(L, r); return 1; }
static int l_fw_subtitles_line(lua_State *L)
{ const char *r = fw_subtitles_line((int32_t)luaL_checkinteger(L, 1)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_score_add_layer(lua_State *L)
{ int32_t r = fw_score_add_layer(luaL_optstring(L, 1, NULL), luaL_optstring(L, 2, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_score_add_sound(lua_State *L)
{ int32_t r = fw_score_add_sound(luaL_optstring(L, 1, NULL), (FwSound)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_score_clear(lua_State *L)
{ (void)L; fw_score_clear(); return 0; }
static int l_fw_score_layer_count(lua_State *L)
{ int32_t r = fw_score_layer_count(); lua_pushinteger(L, r); return 1; }
static int l_fw_score_play(lua_State *L)
{ fw_score_play((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_score_stop(lua_State *L)
{ fw_score_stop((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_score_pause(lua_State *L)
{ fw_score_pause(arg_bool(L, 1)); return 0; }
static int l_fw_score_playing(lua_State *L)
{ FwBool r = fw_score_playing(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_score_set_layer(lua_State *L)
{ fw_score_set_layer(luaL_optstring(L, 1, NULL), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_score_set_layer_on_bar(lua_State *L)
{ fw_score_set_layer_on_bar(luaL_optstring(L, 1, NULL), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_score_layer(lua_State *L)
{ float r = fw_score_layer(luaL_optstring(L, 1, NULL)); lua_pushnumber(L, r); return 1; }
static int l_fw_score_layer_range(lua_State *L)
{ fw_score_layer_range(luaL_optstring(L, 1, NULL), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_score_set_intensity(lua_State *L)
{ fw_score_set_intensity((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_score_intensity(lua_State *L)
{ float r = fw_score_intensity(); lua_pushnumber(L, r); return 1; }
static int l_fw_score_set_tempo(lua_State *L)
{ fw_score_set_tempo((float)luaL_checknumber(L, 1), (int32_t)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_score_position(lua_State *L)
{ double r = fw_score_position(); lua_pushnumber(L, r); return 1; }
static int l_fw_score_on_beat(lua_State *L)
{ FwBool r = fw_score_on_beat(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_score_on_bar(lua_State *L)
{ FwBool r = fw_score_on_bar(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_score_beat_in_bar(lua_State *L)
{ int32_t r = fw_score_beat_in_bar(); lua_pushinteger(L, r); return 1; }
static int l_fw_score_beats(lua_State *L)
{ int64_t r = fw_score_beats(); lua_pushinteger(L, r); return 1; }
static int l_fw_score_stinger(lua_State *L)
{ fw_score_stinger((FwSound)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_rollback_start(lua_State *L)
{ FwBool r = fw_rollback_start((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_rollback_stop(lua_State *L)
{ (void)L; fw_rollback_stop(); return 0; }
static int l_fw_rollback_running(lua_State *L)
{ FwBool r = fw_rollback_running(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_rollback_players(lua_State *L)
{ int32_t r = fw_rollback_players(); lua_pushinteger(L, r); return 1; }
static int l_fw_rollback_me(lua_State *L)
{ int32_t r = fw_rollback_me(); lua_pushinteger(L, r); return 1; }
static int l_fw_rollback_set_rate(lua_State *L)
{ fw_rollback_set_rate((int32_t)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_rollback_set_lag(lua_State *L)
{ fw_rollback_set_lag((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_rollback_set_input(lua_State *L)
{ fw_rollback_set_input((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_rollback_next_frame(lua_State *L)
{ FwBool r = fw_rollback_next_frame(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_rollback_frame(lua_State *L)
{ int32_t r = fw_rollback_frame(); lua_pushinteger(L, r); return 1; }
static int l_fw_rollback_input(lua_State *L)
{ int32_t r = fw_rollback_input((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_rollback_input_guessed(lua_State *L)
{ FwBool r = fw_rollback_input_guessed((int32_t)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_rollback_resimulating(lua_State *L)
{ FwBool r = fw_rollback_resimulating(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_rollback_set(lua_State *L)
{ fw_rollback_set((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_rollback_get(lua_State *L)
{ int32_t r = fw_rollback_get((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_rollback_random(lua_State *L)
{ int32_t r = fw_rollback_random((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_rollback_rollbacks(lua_State *L)
{ int32_t r = fw_rollback_rollbacks(); lua_pushinteger(L, r); return 1; }
static int l_fw_rollback_last_depth(lua_State *L)
{ int32_t r = fw_rollback_last_depth(); lua_pushinteger(L, r); return 1; }
static int l_fw_rollback_confirmed_frame(lua_State *L)
{ int32_t r = fw_rollback_confirmed_frame(); lua_pushinteger(L, r); return 1; }
static int l_fw_rollback_waiting(lua_State *L)
{ FwBool r = fw_rollback_waiting(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_rollback_desync_frame(lua_State *L)
{ int32_t r = fw_rollback_desync_frame(); lua_pushinteger(L, r); return 1; }
static int l_fw_rollback_player_left(lua_State *L)
{ FwBool r = fw_rollback_player_left((int32_t)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_input_device(lua_State *L)
{ int32_t r = fw_input_device(); lua_pushinteger(L, r); return 1; }
static int l_fw_input_device_changed(lua_State *L)
{ FwBool r = fw_input_device_changed(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_input_last_pad(lua_State *L)
{ int32_t r = fw_input_last_pad(); lua_pushinteger(L, r); return 1; }
static int l_fw_pad_style(lua_State *L)
{ int32_t r = fw_pad_style((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_prompt_set_device(lua_State *L)
{ fw_prompt_set_device((int32_t)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_prompt_set_pad_style(lua_State *L)
{ fw_prompt_set_pad_style((int32_t)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_prompt_device(lua_State *L)
{ int32_t r = fw_prompt_device(); lua_pushinteger(L, r); return 1; }
static int l_fw_prompt_pad_style(lua_State *L)
{ int32_t r = fw_prompt_pad_style(); lua_pushinteger(L, r); return 1; }
static int l_fw_prompt_set_font(lua_State *L)
{ fw_prompt_set_font((FwFont)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_prompt_label(lua_State *L)
{ const char *r = fw_prompt_label(luaL_optstring(L, 1, NULL)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_prompt_draw(lua_State *L)
{ float r = fw_prompt_draw(luaL_optstring(L, 1, NULL), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4)); lua_pushnumber(L, r); return 1; }
static int l_fw_prompt_draw_key(lua_State *L)
{ float r = fw_prompt_draw_key((int32_t)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4)); lua_pushnumber(L, r); return 1; }
static int l_fw_prompt_draw_pad_button(lua_State *L)
{ float r = fw_prompt_draw_pad_button((int32_t)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4)); lua_pushnumber(L, r); return 1; }
static int l_fw_prompt_text(lua_State *L)
{ float r = fw_prompt_text(luaL_optstring(L, 1, NULL), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (FwColor)luaL_checkinteger(L, 4)); lua_pushnumber(L, r); return 1; }
static int l_fw_prompt_text_width(lua_State *L)
{ float r = fw_prompt_text_width(luaL_optstring(L, 1, NULL)); lua_pushnumber(L, r); return 1; }
static int l_fw_speech_available(lua_State *L)
{ FwBool r = fw_speech_available(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_speech_set_enabled(lua_State *L)
{ fw_speech_set_enabled(arg_bool(L, 1)); return 0; }
static int l_fw_speech_enabled(lua_State *L)
{ FwBool r = fw_speech_enabled(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_speech_set_auto(lua_State *L)
{ fw_speech_set_auto((int32_t)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_speech_auto(lua_State *L)
{ int32_t r = fw_speech_auto(); lua_pushinteger(L, r); return 1; }
static int l_fw_speech_say(lua_State *L)
{ fw_speech_say(luaL_optstring(L, 1, NULL)); return 0; }
static int l_fw_speech_say_now(lua_State *L)
{ fw_speech_say_now(luaL_optstring(L, 1, NULL)); return 0; }
static int l_fw_speech_stop(lua_State *L)
{ (void)L; fw_speech_stop(); return 0; }
static int l_fw_speech_speaking(lua_State *L)
{ FwBool r = fw_speech_speaking(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_speech_last(lua_State *L)
{ const char *r = fw_speech_last(); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_speech_set_rate(lua_State *L)
{ fw_speech_set_rate((int32_t)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_speech_set_volume(lua_State *L)
{ fw_speech_set_volume((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_speech_voice_count(lua_State *L)
{ int32_t r = fw_speech_voice_count(); lua_pushinteger(L, r); return 1; }
static int l_fw_speech_voice_name(lua_State *L)
{ const char *r = fw_speech_voice_name((int32_t)luaL_checkinteger(L, 1)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_speech_voice_language(lua_State *L)
{ const char *r = fw_speech_voice_language((int32_t)luaL_checkinteger(L, 1)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_speech_set_voice(lua_State *L)
{ FwBool r = fw_speech_set_voice((int32_t)luaL_checkinteger(L, 1)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_speech_set_language(lua_State *L)
{ FwBool r = fw_speech_set_language(luaL_optstring(L, 1, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_speech_voice(lua_State *L)
{ int32_t r = fw_speech_voice(); lua_pushinteger(L, r); return 1; }
static int l_fw_blackbox_start(lua_State *L)
{ FwBool r = fw_blackbox_start(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_blackbox_stop(lua_State *L)
{ (void)L; fw_blackbox_stop(); return 0; }
static int l_fw_blackbox_running(lua_State *L)
{ FwBool r = fw_blackbox_running(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_blackbox_set_folder(lua_State *L)
{ fw_blackbox_set_folder(luaL_optstring(L, 1, NULL)); return 0; }
static int l_fw_blackbox_folder(lua_State *L)
{ const char *r = fw_blackbox_folder(); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_blackbox_set_hang_seconds(lua_State *L)
{ fw_blackbox_set_hang_seconds((float)luaL_checknumber(L, 1)); return 0; }
static int l_fw_blackbox_note(lua_State *L)
{ fw_blackbox_note(luaL_optstring(L, 1, NULL), luaL_optstring(L, 2, NULL)); return 0; }
static int l_fw_blackbox_report(lua_State *L)
{ FwBool r = fw_blackbox_report(luaL_optstring(L, 1, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_blackbox_pending(lua_State *L)
{ FwBool r = fw_blackbox_pending(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_blackbox_pending_text(lua_State *L)
{ const char *r = fw_blackbox_pending_text(); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_blackbox_dismiss(lua_State *L)
{ (void)L; fw_blackbox_dismiss(); return 0; }
static int l_fw_console_set_key(lua_State *L)
{ fw_console_set_key((int32_t)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_console_set_open(lua_State *L)
{ fw_console_set_open(arg_bool(L, 1)); return 0; }
static int l_fw_console_is_open(lua_State *L)
{ FwBool r = fw_console_is_open(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_console_print(lua_State *L)
{ fw_console_print(luaL_optstring(L, 1, NULL)); return 0; }
static int l_fw_console_clear(lua_State *L)
{ (void)L; fw_console_clear(); return 0; }
static int l_fw_console_line_count(lua_State *L)
{ int32_t r = fw_console_line_count(); lua_pushinteger(L, r); return 1; }
static int l_fw_console_line(lua_State *L)
{ const char *r = fw_console_line((int32_t)luaL_checkinteger(L, 1)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_console_run(lua_State *L)
{ fw_console_run(luaL_optstring(L, 1, NULL)); return 0; }
static int l_fw_console_add_command(lua_State *L)
{ FwBool r = fw_console_add_command(luaL_optstring(L, 1, NULL), luaL_optstring(L, 2, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_console_next(lua_State *L)
{ FwBool r = fw_console_next(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_console_command(lua_State *L)
{ const char *r = fw_console_command(); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_console_arg_count(lua_State *L)
{ int32_t r = fw_console_arg_count(); lua_pushinteger(L, r); return 1; }
static int l_fw_console_arg(lua_State *L)
{ const char *r = fw_console_arg((int32_t)luaL_checkinteger(L, 1)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_console_arg_number(lua_State *L)
{ float r = fw_console_arg_number((int32_t)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); lua_pushnumber(L, r); return 1; }
static int l_fw_cvar_add(lua_State *L)
{ FwBool r = fw_cvar_add(luaL_optstring(L, 1, NULL), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4), luaL_optstring(L, 5, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_cvar_add_text(lua_State *L)
{ FwBool r = fw_cvar_add_text(luaL_optstring(L, 1, NULL), luaL_optstring(L, 2, NULL), luaL_optstring(L, 3, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_cvar_get(lua_State *L)
{ float r = fw_cvar_get(luaL_optstring(L, 1, NULL)); lua_pushnumber(L, r); return 1; }
static int l_fw_cvar_get_text(lua_State *L)
{ const char *r = fw_cvar_get_text(luaL_optstring(L, 1, NULL)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_cvar_set(lua_State *L)
{ fw_cvar_set(luaL_optstring(L, 1, NULL), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_cvar_set_text(lua_State *L)
{ fw_cvar_set_text(luaL_optstring(L, 1, NULL), luaL_optstring(L, 2, NULL)); return 0; }
static int l_fw_cvar_changed(lua_State *L)
{ FwBool r = fw_cvar_changed(luaL_optstring(L, 1, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_cvar_reset(lua_State *L)
{ fw_cvar_reset(luaL_optstring(L, 1, NULL)); return 0; }
static int l_fw_cvar_set_file(lua_State *L)
{ FwBool r = fw_cvar_set_file(luaL_optstring(L, 1, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_rewind_start(lua_State *L)
{ FwBool r = fw_rewind_start((float)luaL_checknumber(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_rewind_stop(lua_State *L)
{ (void)L; fw_rewind_stop(); return 0; }
static int l_fw_rewind_running(lua_State *L)
{ FwBool r = fw_rewind_running(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_rewind_clear(lua_State *L)
{ (void)L; fw_rewind_clear(); return 0; }
static int l_fw_rewind_set(lua_State *L)
{ fw_rewind_set((int32_t)luaL_checkinteger(L, 1), luaL_checknumber(L, 2)); return 0; }
static int l_fw_rewind_get(lua_State *L)
{ double r = fw_rewind_get((int32_t)luaL_checkinteger(L, 1)); lua_pushnumber(L, r); return 1; }
static int l_fw_rewind_record(lua_State *L)
{ (void)L; fw_rewind_record(); return 0; }
static int l_fw_rewind_back(lua_State *L)
{ int32_t r = fw_rewind_back((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_rewind_forward(lua_State *L)
{ int32_t r = fw_rewind_forward((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_rewind_at_end(lua_State *L)
{ FwBool r = fw_rewind_at_end(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_rewind_peek(lua_State *L)
{ double r = fw_rewind_peek((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushnumber(L, r); return 1; }
static int l_fw_rewind_count(lua_State *L)
{ int32_t r = fw_rewind_count(); lua_pushinteger(L, r); return 1; }
static int l_fw_rewind_position(lua_State *L)
{ int32_t r = fw_rewind_position(); lua_pushinteger(L, r); return 1; }
static int l_fw_rewind_seconds(lua_State *L)
{ float r = fw_rewind_seconds(); lua_pushnumber(L, r); return 1; }
static int l_fw_wake_create(lua_State *L)
{ FwWake r = fw_wake_create((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_wake_free(lua_State *L)
{ fw_wake_free((FwWake)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_wake_set_distances(lua_State *L)
{ fw_wake_set_distances((FwWake)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_wake_set_interval(lua_State *L)
{ fw_wake_set_interval((FwWake)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_wake_set(lua_State *L)
{ fw_wake_set((FwWake)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4)); return 0; }
static int l_fw_wake_remove(lua_State *L)
{ fw_wake_remove((FwWake)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_wake_clear(lua_State *L)
{ fw_wake_clear((FwWake)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_wake_set_always(lua_State *L)
{ fw_wake_set_always((FwWake)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), arg_bool(L, 3)); return 0; }
static int l_fw_wake_alert(lua_State *L)
{ fw_wake_alert((FwWake)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_wake_add_focus(lua_State *L)
{ fw_wake_add_focus((FwWake)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_wake_update(lua_State *L)
{ fw_wake_update((FwWake)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4)); return 0; }
static int l_fw_wake_thinks(lua_State *L)
{ FwBool r = fw_wake_thinks((FwWake)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_wake_dt(lua_State *L)
{ float r = fw_wake_dt((FwWake)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushnumber(L, r); return 1; }
static int l_fw_wake_level(lua_State *L)
{ int32_t r = fw_wake_level((FwWake)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_wake_changed(lua_State *L)
{ FwBool r = fw_wake_changed((FwWake)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_wake_count(lua_State *L)
{ int32_t r = fw_wake_count((FwWake)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_wake_draw_debug(lua_State *L)
{ fw_wake_draw_debug((FwWake)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_stance_create(lua_State *L)
{ FwStance r = fw_stance_create(); lua_pushinteger(L, r); return 1; }
static int l_fw_stance_free(lua_State *L)
{ fw_stance_free((FwStance)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_stance_set_terrain(lua_State *L)
{ fw_stance_set_terrain((FwStance)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), (int32_t)luaL_checkinteger(L, 3)); return 0; }
static int l_fw_stance_terrain(lua_State *L)
{ int32_t r = fw_stance_terrain((FwStance)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_stance_set_ease(lua_State *L)
{ fw_stance_set_ease((FwStance)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_stance_ease(lua_State *L)
{ float r = fw_stance_ease((FwStance)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushnumber(L, r); return 1; }
static int l_fw_stance_ease_at(lua_State *L)
{ float r = fw_stance_ease_at((FwStance)luaL_checkinteger(L, 1), (FwGrid)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3), (int32_t)luaL_checkinteger(L, 4)); lua_pushnumber(L, r); return 1; }
static int l_fw_stance_set_cover(lua_State *L)
{ fw_stance_set_cover((FwStance)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); return 0; }
static int l_fw_stance_set_speed(lua_State *L)
{ fw_stance_set_speed((FwStance)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_stance_set_stamina(lua_State *L)
{ fw_stance_set_stamina((FwStance)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_stance_set_allowed(lua_State *L)
{ fw_stance_set_allowed((FwStance)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3)); return 0; }
static int l_fw_stance_speed(lua_State *L)
{ float r = fw_stance_speed((FwStance)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushnumber(L, r); return 1; }
static int l_fw_stance_stamina(lua_State *L)
{ float r = fw_stance_stamina((FwStance)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushnumber(L, r); return 1; }
static int l_fw_stance_allowed(lua_State *L)
{ int32_t r = fw_stance_allowed((FwStance)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_stance_allows(lua_State *L)
{ FwBool r = fw_stance_allows((FwStance)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_stance_set_max_load(lua_State *L)
{ fw_stance_set_max_load((FwStance)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4)); return 0; }
static int l_fw_stance_max_load(lua_State *L)
{ float r = fw_stance_max_load((FwStance)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushnumber(L, r); return 1; }
static int l_fw_stance_set_load_effect(lua_State *L)
{ fw_stance_set_load_effect((FwStance)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4)); return 0; }
static int l_fw_stance_load_level(lua_State *L)
{ int32_t r = fw_stance_load_level((FwStance)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4)); lua_pushinteger(L, r); return 1; }
static int l_fw_stance_can_carry(lua_State *L)
{ FwBool r = fw_stance_can_carry((FwStance)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_stance_speed_loaded(lua_State *L)
{ float r = fw_stance_speed_loaded((FwStance)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4)); lua_pushnumber(L, r); return 1; }
static int l_fw_stance_stamina_loaded(lua_State *L)
{ float r = fw_stance_stamina_loaded((FwStance)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4)); lua_pushnumber(L, r); return 1; }
static int l_fw_stance_at(lua_State *L)
{ int32_t r = fw_stance_at((FwStance)luaL_checkinteger(L, 1), (FwGrid)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3), (int32_t)luaL_checkinteger(L, 4), arg_bool(L, 5)); lua_pushinteger(L, r); return 1; }
static int l_fw_stance_covered(lua_State *L)
{ FwBool r = fw_stance_covered((FwStance)luaL_checkinteger(L, 1), (FwGrid)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3), (int32_t)luaL_checkinteger(L, 4), (int32_t)luaL_checkinteger(L, 5), (int32_t)luaL_checkinteger(L, 6), arg_bool(L, 7)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_matter_create(lua_State *L)
{ FwMatter r = fw_matter_create(); lua_pushinteger(L, r); return 1; }
static int l_fw_matter_free(lua_State *L)
{ fw_matter_free((FwMatter)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_matter_add_nature(lua_State *L)
{ fw_matter_add_nature((FwMatter)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_matter_load(lua_State *L)
{ FwBool r = fw_matter_load((FwMatter)luaL_checkinteger(L, 1), (FwData)luaL_checkinteger(L, 2), luaL_optstring(L, 3, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_matter_clear(lua_State *L)
{ fw_matter_clear((FwMatter)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_matter_set_property(lua_State *L)
{ fw_matter_set_property((FwMatter)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), luaL_optstring(L, 3, NULL), (float)luaL_checknumber(L, 4)); return 0; }
static int l_fw_matter_property(lua_State *L)
{ float r = fw_matter_property((FwMatter)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), luaL_optstring(L, 3, NULL)); lua_pushnumber(L, r); return 1; }
static int l_fw_matter_add_rule(lua_State *L)
{ fw_matter_add_rule((FwMatter)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), luaL_optstring(L, 3, NULL), (float)luaL_checknumber(L, 4), luaL_optstring(L, 5, NULL)); return 0; }
static int l_fw_matter_add_block(lua_State *L)
{ fw_matter_add_block((FwMatter)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), luaL_optstring(L, 3, NULL)); return 0; }
static int l_fw_matter_add_change(lua_State *L)
{ fw_matter_add_change((FwMatter)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), luaL_optstring(L, 3, NULL), (float)luaL_checknumber(L, 4), luaL_optstring(L, 5, NULL)); return 0; }
static int l_fw_matter_set_fade(lua_State *L)
{ fw_matter_set_fade((FwMatter)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_matter_thing(lua_State *L)
{ int32_t r = fw_matter_thing((FwMatter)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushinteger(L, r); return 1; }
static int l_fw_matter_remove(lua_State *L)
{ fw_matter_remove((FwMatter)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_matter_material(lua_State *L)
{ const char *r = fw_matter_material((FwMatter)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_matter_expose(lua_State *L)
{ fw_matter_expose((FwMatter)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), luaL_optstring(L, 3, NULL), (float)luaL_checknumber(L, 4)); return 0; }
static int l_fw_matter_hit(lua_State *L)
{ fw_matter_hit((FwMatter)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), luaL_optstring(L, 3, NULL), (float)luaL_checknumber(L, 4)); return 0; }
static int l_fw_matter_update(lua_State *L)
{ fw_matter_update((FwMatter)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_matter_state(lua_State *L)
{ float r = fw_matter_state((FwMatter)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), luaL_optstring(L, 3, NULL)); lua_pushnumber(L, r); return 1; }
static int l_fw_matter_set_state(lua_State *L)
{ fw_matter_set_state((FwMatter)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), luaL_optstring(L, 3, NULL), (float)luaL_checknumber(L, 4)); return 0; }
static int l_fw_matter_rose(lua_State *L)
{ FwBool r = fw_matter_rose((FwMatter)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), luaL_optstring(L, 3, NULL), (float)luaL_checknumber(L, 4)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_matter_fell(lua_State *L)
{ FwBool r = fw_matter_fell((FwMatter)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), luaL_optstring(L, 3, NULL), (float)luaL_checknumber(L, 4)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_matter_value(lua_State *L)
{ float r = fw_matter_value((FwMatter)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), luaL_optstring(L, 3, NULL)); lua_pushnumber(L, r); return 1; }
static int l_fw_matter_expose_all(lua_State *L)
{ fw_matter_expose_all((FwMatter)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_matter_strike(lua_State *L)
{ float r = fw_matter_strike((FwMatter)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3), (float)luaL_checknumber(L, 4), (int32_t)luaL_checkinteger(L, 5)); lua_pushnumber(L, r); return 1; }
static int l_fw_matter_add_stat_effect(lua_State *L)
{ fw_matter_add_stat_effect((FwMatter)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), luaL_optstring(L, 3, NULL), (float)luaL_checknumber(L, 4)); return 0; }
static int l_fw_matter_apply_stats(lua_State *L)
{ fw_matter_apply_stats((FwMatter)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (FwStats)luaL_checkinteger(L, 3)); return 0; }
static int l_fw_matter_set_cell(lua_State *L)
{ fw_matter_set_cell((FwMatter)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), luaL_optstring(L, 3, NULL)); return 0; }
static int l_fw_matter_attach(lua_State *L)
{ fw_matter_attach((FwMatter)luaL_checkinteger(L, 1), (FwGrid)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_matter_cell(lua_State *L)
{ int32_t r = fw_matter_cell((FwMatter)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3)); lua_pushinteger(L, r); return 1; }
static int l_fw_matter_add_spread(lua_State *L)
{ fw_matter_add_spread((FwMatter)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), luaL_optstring(L, 3, NULL), (float)luaL_checknumber(L, 4)); return 0; }
static int l_fw_matter_set_wind(lua_State *L)
{ fw_matter_set_wind((FwMatter)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_matter_add_transform(lua_State *L)
{ fw_matter_add_transform((FwMatter)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL), luaL_optstring(L, 3, NULL), (float)luaL_checknumber(L, 4), luaL_optstring(L, 5, NULL)); return 0; }
static int l_fw_matter_hit_connected(lua_State *L)
{ int32_t r = fw_matter_hit_connected((FwMatter)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (int32_t)luaL_checkinteger(L, 3), luaL_optstring(L, 4, NULL), (float)luaL_checknumber(L, 5), luaL_optstring(L, 6, NULL), (float)luaL_checknumber(L, 7), (float)luaL_checknumber(L, 8)); lua_pushinteger(L, r); return 1; }
static int l_fw_item_set_value(lua_State *L)
{ fw_item_set_value((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_item_value(lua_State *L)
{ int32_t r = fw_item_value((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_shop_create(lua_State *L)
{ FwShop r = fw_shop_create((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_shop_free(lua_State *L)
{ fw_shop_free((FwShop)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_shop_stock(lua_State *L)
{ FwInventory r = fw_shop_stock((FwShop)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_shop_set_rates(lua_State *L)
{ fw_shop_set_rates((FwShop)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3)); return 0; }
static int l_fw_shop_set_discount(lua_State *L)
{ fw_shop_set_discount((FwShop)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2)); return 0; }
static int l_fw_shop_set_buys(lua_State *L)
{ fw_shop_set_buys((FwShop)luaL_checkinteger(L, 1), (uint32_t)luaL_checkinteger(L, 2)); return 0; }
static int l_fw_shop_add(lua_State *L)
{ FwBool r = fw_shop_add((FwShop)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_shop_remove(lua_State *L)
{ FwBool r = fw_shop_remove((FwShop)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_shop_clear(lua_State *L)
{ fw_shop_clear((FwShop)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_shop_price(lua_State *L)
{ int32_t r = fw_shop_price((FwShop)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_shop_offer(lua_State *L)
{ int32_t r = fw_shop_offer((FwShop)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushinteger(L, r); return 1; }
static int l_fw_shop_is_buyback(lua_State *L)
{ FwBool r = fw_shop_is_buyback((FwShop)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_shop_buy(lua_State *L)
{ int32_t r = fw_shop_buy((FwShop)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (FwInventory)luaL_checkinteger(L, 3), (int32_t)luaL_checkinteger(L, 4)); lua_pushinteger(L, r); return 1; }
static int l_fw_shop_sell(lua_State *L)
{ int32_t r = fw_shop_sell((FwShop)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2), (FwInventory)luaL_checkinteger(L, 3), (int32_t)luaL_checkinteger(L, 4)); lua_pushinteger(L, r); return 1; }
static int l_fw_shop_to_data(lua_State *L)
{ FwBool r = fw_shop_to_data((FwShop)luaL_checkinteger(L, 1), (FwData)luaL_checkinteger(L, 2), luaL_optstring(L, 3, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_shop_from_data(lua_State *L)
{ FwBool r = fw_shop_from_data((FwShop)luaL_checkinteger(L, 1), (FwData)luaL_checkinteger(L, 2), luaL_optstring(L, 3, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_net_host(lua_State *L)
{ FwBool r = fw_net_host((int32_t)luaL_checkinteger(L, 1), (int32_t)luaL_checkinteger(L, 2)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_net_connect(lua_State *L)
{ FwBool r = fw_net_connect(luaL_optstring(L, 1, NULL), (int32_t)luaL_checkinteger(L, 2)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_net_close(lua_State *L)
{ (void)L; fw_net_close(); return 0; }
static int l_fw_net_is_host(lua_State *L)
{ FwBool r = fw_net_is_host(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_net_is_connected(lua_State *L)
{ FwBool r = fw_net_is_connected(); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_net_poll(lua_State *L)
{ int32_t r = fw_net_poll(); lua_pushinteger(L, r); return 1; }
static int l_fw_net_event_peer(lua_State *L)
{ int32_t r = fw_net_event_peer(); lua_pushinteger(L, r); return 1; }
static int l_fw_net_event_text(lua_State *L)
{ const char *r = fw_net_event_text(); lua_pushstring(L, r ? r : ""); return 1; }
static int l_fw_net_send(lua_State *L)
{ FwBool r = fw_net_send((int32_t)luaL_checkinteger(L, 1), luaL_optstring(L, 2, NULL)); lua_pushboolean(L, r != 0); return 1; }
static int l_fw_net_broadcast(lua_State *L)
{ fw_net_broadcast(luaL_optstring(L, 1, NULL)); return 0; }
static int l_fw_net_kick(lua_State *L)
{ fw_net_kick((int32_t)luaL_checkinteger(L, 1)); return 0; }
static int l_fw_net_peer_count(lua_State *L)
{ int32_t r = fw_net_peer_count(); lua_pushinteger(L, r); return 1; }
static int l_fw_net_peer(lua_State *L)
{ int32_t r = fw_net_peer((int32_t)luaL_checkinteger(L, 1)); lua_pushinteger(L, r); return 1; }
static int l_fw_profile_begin(lua_State *L)
{ fw_profile_begin(luaL_optstring(L, 1, NULL)); return 0; }
static int l_fw_profile_end(lua_State *L)
{ (void)L; fw_profile_end(); return 0; }
static int l_fw_profile_ms(lua_State *L)
{ float r = fw_profile_ms(luaL_optstring(L, 1, NULL)); lua_pushnumber(L, r); return 1; }
static int l_fw_profile_max_ms(lua_State *L)
{ float r = fw_profile_max_ms(luaL_optstring(L, 1, NULL)); lua_pushnumber(L, r); return 1; }

static const luaL_Reg k_funcs[] = {
    { "fw_is_initialized", l_fw_is_initialized },
    { "fw_quit", l_fw_quit },
    { "fw_last_error", l_fw_last_error },
    { "fw_clear_error", l_fw_clear_error },
    { "fw_log", l_fw_log },
    { "fw_set_log_level", l_fw_set_log_level },
    { "fw_version", l_fw_version },
    { "fw_backend_name", l_fw_backend_name },
    { "fw_window_set_title", l_fw_window_set_title },
    { "fw_window_set_size", l_fw_window_set_size },
    { "fw_window_width", l_fw_window_width },
    { "fw_window_height", l_fw_window_height },
    { "fw_window_set_fullscreen", l_fw_window_set_fullscreen },
    { "fw_window_is_fullscreen", l_fw_window_is_fullscreen },
    { "fw_window_has_focus", l_fw_window_has_focus },
    { "fw_window_was_resized", l_fw_window_was_resized },
    { "fw_window_set_icon", l_fw_window_set_icon },
    { "fw_window_display_width", l_fw_window_display_width },
    { "fw_window_display_height", l_fw_window_display_height },
    { "fw_set_logical_size", l_fw_set_logical_size },
    { "fw_screen_width", l_fw_screen_width },
    { "fw_screen_height", l_fw_screen_height },
    { "fw_set_pixel_detail", l_fw_set_pixel_detail },
    { "fw_pixel_detail", l_fw_pixel_detail },
    { "fw_cursor_show", l_fw_cursor_show },
    { "fw_rgba", l_fw_rgba },
    { "fw_rgb", l_fw_rgb },
    { "fw_hsv", l_fw_hsv },
    { "fw_color_lerp", l_fw_color_lerp },
    { "fw_set_clear_color", l_fw_set_clear_color },
    { "fw_clear", l_fw_clear },
    { "fw_set_blend_mode", l_fw_set_blend_mode },
    { "fw_save_screenshot", l_fw_save_screenshot },
    { "fw_draw_pixel", l_fw_draw_pixel },
    { "fw_draw_line", l_fw_draw_line },
    { "fw_draw_rect", l_fw_draw_rect },
    { "fw_fill_rect", l_fw_fill_rect },
    { "fw_draw_circle", l_fw_draw_circle },
    { "fw_fill_circle", l_fw_fill_circle },
    { "fw_fill_triangle", l_fw_fill_triangle },
    { "fw_camera_set", l_fw_camera_set },
    { "fw_camera_reset", l_fw_camera_reset },
    { "fw_screen_to_world_x", l_fw_screen_to_world_x },
    { "fw_screen_to_world_y", l_fw_screen_to_world_y },
    { "fw_clip_set", l_fw_clip_set },
    { "fw_clip_reset", l_fw_clip_reset },
    { "fw_texture_load", l_fw_texture_load },
    { "fw_texture_create", l_fw_texture_create },
    { "fw_texture_free", l_fw_texture_free },
    { "fw_texture_is_valid", l_fw_texture_is_valid },
    { "fw_texture_width", l_fw_texture_width },
    { "fw_texture_height", l_fw_texture_height },
    { "fw_texture_set_filter", l_fw_texture_set_filter },
    { "fw_draw_texture", l_fw_draw_texture },
    { "fw_draw_texture_ex", l_fw_draw_texture_ex },
    { "fw_draw_frame", l_fw_draw_frame },
    { "fw_draw_nine_slice", l_fw_draw_nine_slice },
    { "fw_target_set", l_fw_target_set },
    { "fw_is_key_down", l_fw_is_key_down },
    { "fw_was_key_pressed", l_fw_was_key_pressed },
    { "fw_was_key_released", l_fw_was_key_released },
    { "fw_last_key_pressed", l_fw_last_key_pressed },
    { "fw_axis_x", l_fw_axis_x },
    { "fw_axis_y", l_fw_axis_y },
    { "fw_text_input_start", l_fw_text_input_start },
    { "fw_text_input_stop", l_fw_text_input_stop },
    { "fw_text_input_get", l_fw_text_input_get },
    { "fw_mouse_x", l_fw_mouse_x },
    { "fw_mouse_y", l_fw_mouse_y },
    { "fw_mouse_dx", l_fw_mouse_dx },
    { "fw_mouse_dy", l_fw_mouse_dy },
    { "fw_mouse_wheel", l_fw_mouse_wheel },
    { "fw_is_mouse_down", l_fw_is_mouse_down },
    { "fw_was_mouse_pressed", l_fw_was_mouse_pressed },
    { "fw_was_mouse_released", l_fw_was_mouse_released },
    { "fw_pad_is_connected", l_fw_pad_is_connected },
    { "fw_is_pad_down", l_fw_is_pad_down },
    { "fw_was_pad_pressed", l_fw_was_pad_pressed },
    { "fw_was_pad_released", l_fw_was_pad_released },
    { "fw_pad_axis", l_fw_pad_axis },
    { "fw_pad_rumble", l_fw_pad_rumble },
    { "fw_audio_set_master_volume", l_fw_audio_set_master_volume },
    { "fw_audio_master_volume", l_fw_audio_master_volume },
    { "fw_audio_set_group_volume", l_fw_audio_set_group_volume },
    { "fw_audio_group_volume", l_fw_audio_group_volume },
    { "fw_audio_set_listener", l_fw_audio_set_listener },
    { "fw_audio_listener_auto", l_fw_audio_listener_auto },
    { "fw_audio_set_hearing_range", l_fw_audio_set_hearing_range },
    { "fw_audio_set_reverb", l_fw_audio_set_reverb },
    { "fw_audio_set_muffle", l_fw_audio_set_muffle },
    { "fw_audio_reverb", l_fw_audio_reverb },
    { "fw_audio_reverb_room", l_fw_audio_reverb_room },
    { "fw_audio_muffle", l_fw_audio_muffle },
    { "fw_audio_stun", l_fw_audio_stun },
    { "fw_audio_stun_level", l_fw_audio_stun_level },
    { "fw_audio_set_ducking", l_fw_audio_set_ducking },
    { "fw_audio_duck_level", l_fw_audio_duck_level },
    { "fw_audio_set_speed", l_fw_audio_set_speed },
    { "fw_audio_speed", l_fw_audio_speed },
    { "fw_audio_follow_time_scale", l_fw_audio_follow_time_scale },
    { "fw_sound_load", l_fw_sound_load },
    { "fw_sound_synth", l_fw_sound_synth },
    { "fw_sound_sequence", l_fw_sound_sequence },
    { "fw_sound_free", l_fw_sound_free },
    { "fw_sound_set_group", l_fw_sound_set_group },
    { "fw_sound_set_variation", l_fw_sound_set_variation },
    { "fw_sound_set_max_voices", l_fw_sound_set_max_voices },
    { "fw_sound_play", l_fw_sound_play },
    { "fw_sound_play_ex", l_fw_sound_play_ex },
    { "fw_sound_play_at", l_fw_sound_play_at },
    { "fw_voice_stop", l_fw_voice_stop },
    { "fw_voice_set_volume", l_fw_voice_set_volume },
    { "fw_voice_set_position", l_fw_voice_set_position },
    { "fw_voice_is_playing", l_fw_voice_is_playing },
    { "fw_voice_set_muffle", l_fw_voice_set_muffle },
    { "fw_voice_set_radio", l_fw_voice_set_radio },
    { "fw_sound_stop_all", l_fw_sound_stop_all },
    { "fw_music_load", l_fw_music_load },
    { "fw_music_free", l_fw_music_free },
    { "fw_music_play", l_fw_music_play },
    { "fw_music_crossfade", l_fw_music_crossfade },
    { "fw_music_stop", l_fw_music_stop },
    { "fw_music_pause", l_fw_music_pause },
    { "fw_music_resume", l_fw_music_resume },
    { "fw_music_set_volume", l_fw_music_set_volume },
    { "fw_music_is_playing", l_fw_music_is_playing },
    { "fw_music_current", l_fw_music_current },
    { "fw_draw_debug_text", l_fw_draw_debug_text },
    { "fw_font_load", l_fw_font_load },
    { "fw_font_free", l_fw_font_free },
    { "fw_draw_text", l_fw_draw_text },
    { "fw_text_width", l_fw_text_width },
    { "fw_text_height", l_fw_text_height },
    { "fw_draw_text_aligned", l_fw_draw_text_aligned },
    { "fw_draw_text_wrapped", l_fw_draw_text_wrapped },
    { "fw_text_wrap_height", l_fw_text_wrap_height },
    { "fw_text_line_height", l_fw_text_line_height },
    { "fw_font_set_direction", l_fw_font_set_direction },
    { "fw_font_direction", l_fw_font_direction },
    { "fw_font_add_fallback", l_fw_font_add_fallback },
    { "fw_font_remove_fallback", l_fw_font_remove_fallback },
    { "fw_text_direction", l_fw_text_direction },
    { "fw_text_visual", l_fw_text_visual },
    { "fw_delta", l_fw_delta },
    { "fw_delta_unscaled", l_fw_delta_unscaled },
    { "fw_time", l_fw_time },
    { "fw_fps", l_fw_fps },
    { "fw_frame_count", l_fw_frame_count },
    { "fw_set_target_fps", l_fw_set_target_fps },
    { "fw_set_time_scale", l_fw_set_time_scale },
    { "fw_time_scale", l_fw_time_scale },
    { "fw_time_freeze", l_fw_time_freeze },
    { "fw_time_is_frozen", l_fw_time_is_frozen },
    { "fw_sleep_ms", l_fw_sleep_ms },
    { "fw_set_fixed_step", l_fw_set_fixed_step },
    { "fw_fixed_update", l_fw_fixed_update },
    { "fw_fixed_delta", l_fw_fixed_delta },
    { "fw_fixed_alpha", l_fw_fixed_alpha },
    { "fw_fixed_tick", l_fw_fixed_tick },
    { "fw_random_seed", l_fw_random_seed },
    { "fw_random_randomize", l_fw_random_randomize },
    { "fw_random_state", l_fw_random_state },
    { "fw_random_int", l_fw_random_int },
    { "fw_random_float", l_fw_random_float },
    { "fw_random_pick", l_fw_random_pick },
    { "fw_noise_seed", l_fw_noise_seed },
    { "fw_noise", l_fw_noise },
    { "fw_noise_fractal", l_fw_noise_fractal },
    { "fw_rects_overlap", l_fw_rects_overlap },
    { "fw_circles_overlap", l_fw_circles_overlap },
    { "fw_point_in_rect", l_fw_point_in_rect },
    { "fw_base_path", l_fw_base_path },
    { "fw_save_path", l_fw_save_path },
    { "fw_file_exists", l_fw_file_exists },
    { "fw_file_read_text", l_fw_file_read_text },
    { "fw_file_write_text", l_fw_file_write_text },
    { "fw_parse_number", l_fw_parse_number },
    { "fw_lerp", l_fw_lerp },
    { "fw_clamp", l_fw_clamp },
    { "fw_distance", l_fw_distance },
    { "fw_angle_to", l_fw_angle_to },
    { "fw_dir_x", l_fw_dir_x },
    { "fw_dir_y", l_fw_dir_y },
    { "fw_angle_difference", l_fw_angle_difference },
    { "fw_rotate_towards", l_fw_rotate_towards },
    { "fw_move_towards", l_fw_move_towards },
    { "fw_move_towards_x", l_fw_move_towards_x },
    { "fw_move_towards_y", l_fw_move_towards_y },
    { "fw_camera_follow", l_fw_camera_follow },
    { "fw_camera_set_bounds", l_fw_camera_set_bounds },
    { "fw_camera_x", l_fw_camera_x },
    { "fw_camera_y", l_fw_camera_y },
    { "fw_camera_zoom", l_fw_camera_zoom },
    { "fw_camera_edge_scroll", l_fw_camera_edge_scroll },
    { "fw_camera_set_deadzone", l_fw_camera_set_deadzone },
    { "fw_camera_shake", l_fw_camera_shake },
    { "fw_camera_is_shaking", l_fw_camera_is_shaking },
    { "fw_camera_drag", l_fw_camera_drag },
    { "fw_iso_setup", l_fw_iso_setup },
    { "fw_iso_set_origin", l_fw_iso_set_origin },
    { "fw_iso_set_reveal", l_fw_iso_set_reveal },
    { "fw_iso_to_world_x", l_fw_iso_to_world_x },
    { "fw_iso_to_world_y", l_fw_iso_to_world_y },
    { "fw_iso_col_at", l_fw_iso_col_at },
    { "fw_iso_row_at", l_fw_iso_row_at },
    { "fw_iso_mouse_col", l_fw_iso_mouse_col },
    { "fw_iso_mouse_row", l_fw_iso_mouse_row },
    { "fw_iso_draw_floor", l_fw_iso_draw_floor },
    { "fw_iso_draw_block", l_fw_iso_draw_block },
    { "fw_iso_draw_sprite", l_fw_iso_draw_sprite },
    { "fw_iso_draw_frame", l_fw_iso_draw_frame },
    { "fw_iso_draw_anim", l_fw_iso_draw_anim },
    { "fw_iso_draw_diamond", l_fw_iso_draw_diamond },
    { "fw_iso_draw_box", l_fw_iso_draw_box },
    { "fw_iso_flush", l_fw_iso_flush },
    { "fw_grid_create", l_fw_grid_create },
    { "fw_grid_load", l_fw_grid_load },
    { "fw_grid_from_text", l_fw_grid_from_text },
    { "fw_grid_save", l_fw_grid_save },
    { "fw_grid_free", l_fw_grid_free },
    { "fw_grid_cols", l_fw_grid_cols },
    { "fw_grid_rows", l_fw_grid_rows },
    { "fw_grid_get", l_fw_grid_get },
    { "fw_grid_set", l_fw_grid_set },
    { "fw_grid_is", l_fw_grid_is },
    { "fw_grid_inside", l_fw_grid_inside },
    { "fw_grid_find_col", l_fw_grid_find_col },
    { "fw_grid_find_row", l_fw_grid_find_row },
    { "fw_grid_find_path", l_fw_grid_find_path },
    { "fw_grid_find_path_fast", l_fw_grid_find_path_fast },
    { "fw_grid_prepare_paths", l_fw_grid_prepare_paths },
    { "fw_grid_set_cluster_size", l_fw_grid_set_cluster_size },
    { "fw_grid_to_data", l_fw_grid_to_data },
    { "fw_grid_from_data", l_fw_grid_from_data },
    { "fw_path_col", l_fw_path_col },
    { "fw_path_row", l_fw_path_row },
    { "fw_grid_set_shape", l_fw_grid_set_shape },
    { "fw_grid_shape", l_fw_grid_shape },
    { "fw_grid_set_cell_size", l_fw_grid_set_cell_size },
    { "fw_grid_set_origin", l_fw_grid_set_origin },
    { "fw_grid_cell_x", l_fw_grid_cell_x },
    { "fw_grid_cell_y", l_fw_grid_cell_y },
    { "fw_grid_col_at", l_fw_grid_col_at },
    { "fw_grid_row_at", l_fw_grid_row_at },
    { "fw_grid_mouse_col", l_fw_grid_mouse_col },
    { "fw_grid_mouse_row", l_fw_grid_mouse_row },
    { "fw_grid_draw_cell", l_fw_grid_draw_cell },
    { "fw_grid_directions", l_fw_grid_directions },
    { "fw_grid_neighbor_col", l_fw_grid_neighbor_col },
    { "fw_grid_neighbor_row", l_fw_grid_neighbor_row },
    { "fw_grid_distance", l_fw_grid_distance },
    { "fw_grid_can_see", l_fw_grid_can_see },
    { "fw_grid_set_cost", l_fw_grid_set_cost },
    { "fw_grid_cost", l_fw_grid_cost },
    { "fw_path_cost", l_fw_path_cost },
    { "fw_path_step_cost", l_fw_path_step_cost },
    { "fw_path_steps_within", l_fw_path_steps_within },
    { "fw_grid_reach", l_fw_grid_reach },
    { "fw_reach_col", l_fw_reach_col },
    { "fw_reach_row", l_fw_reach_row },
    { "fw_reach_cost", l_fw_reach_cost },
    { "fw_reach_contains", l_fw_reach_contains },
    { "fw_grid_area_is", l_fw_grid_area_is },
    { "fw_grid_fill_area", l_fw_grid_fill_area },
    { "fw_grid_draw_footprint", l_fw_grid_draw_footprint },
    { "fw_grid_set_color", l_fw_grid_set_color },
    { "fw_grid_draw", l_fw_grid_draw },
    { "fw_grid_world_width", l_fw_grid_world_width },
    { "fw_grid_world_height", l_fw_grid_world_height },
    { "fw_grid_generate", l_fw_grid_generate },
    { "fw_grid_noise", l_fw_grid_noise },
    { "fw_grid_cave", l_fw_grid_cave },
    { "fw_grid_dungeon", l_fw_grid_dungeon },
    { "fw_room_count", l_fw_room_count },
    { "fw_room_col", l_fw_room_col },
    { "fw_room_row", l_fw_room_row },
    { "fw_room_cols", l_fw_room_cols },
    { "fw_room_rows", l_fw_room_rows },
    { "fw_room_center_col", l_fw_room_center_col },
    { "fw_room_center_row", l_fw_room_center_row },
    { "fw_dungeon_reserve", l_fw_dungeon_reserve },
    { "fw_dungeon_set_corridor_width", l_fw_dungeon_set_corridor_width },
    { "fw_room_reserved", l_fw_room_reserved },
    { "fw_room_find_reserved", l_fw_room_find_reserved },
    { "fw_grid_stamp", l_fw_grid_stamp },
    { "fw_scene_go", l_fw_scene_go },
    { "fw_scene_current", l_fw_scene_current },
    { "fw_scene_previous", l_fw_scene_previous },
    { "fw_scene_entered", l_fw_scene_entered },
    { "fw_scene_time", l_fw_scene_time },
    { "fw_scene_changing", l_fw_scene_changing },
    { "fw_scene_set_fade", l_fw_scene_set_fade },
    { "fw_scene_push", l_fw_scene_push },
    { "fw_scene_pop", l_fw_scene_pop },
    { "fw_scene_below", l_fw_scene_below },
    { "fw_emitter_create", l_fw_emitter_create },
    { "fw_emitter_free", l_fw_emitter_free },
    { "fw_emitter_set_position", l_fw_emitter_set_position },
    { "fw_emitter_set_area", l_fw_emitter_set_area },
    { "fw_emitter_set_rate", l_fw_emitter_set_rate },
    { "fw_emitter_set_direction", l_fw_emitter_set_direction },
    { "fw_emitter_set_speed", l_fw_emitter_set_speed },
    { "fw_emitter_set_life", l_fw_emitter_set_life },
    { "fw_emitter_set_size", l_fw_emitter_set_size },
    { "fw_emitter_set_colors", l_fw_emitter_set_colors },
    { "fw_emitter_set_gravity", l_fw_emitter_set_gravity },
    { "fw_emitter_set_texture", l_fw_emitter_set_texture },
    { "fw_emitter_set_additive", l_fw_emitter_set_additive },
    { "fw_emitter_burst", l_fw_emitter_burst },
    { "fw_emitter_clear", l_fw_emitter_clear },
    { "fw_emitter_count", l_fw_emitter_count },
    { "fw_emitter_draw", l_fw_emitter_draw },
    { "fw_ease", l_fw_ease },
    { "fw_tween_create", l_fw_tween_create },
    { "fw_tween_free", l_fw_tween_free },
    { "fw_tween_value", l_fw_tween_value },
    { "fw_tween_progress", l_fw_tween_progress },
    { "fw_tween_done", l_fw_tween_done },
    { "fw_tween_restart", l_fw_tween_restart },
    { "fw_tween_set_delay", l_fw_tween_set_delay },
    { "fw_tween_set_range", l_fw_tween_set_range },
    { "fw_tilemap_load", l_fw_tilemap_load },
    { "fw_tilemap_load_ldtk", l_fw_tilemap_load_ldtk },
    { "fw_tilemap_free", l_fw_tilemap_free },
    { "fw_tilemap_width", l_fw_tilemap_width },
    { "fw_tilemap_height", l_fw_tilemap_height },
    { "fw_tilemap_cols", l_fw_tilemap_cols },
    { "fw_tilemap_rows", l_fw_tilemap_rows },
    { "fw_tilemap_tile_width", l_fw_tilemap_tile_width },
    { "fw_tilemap_tile_height", l_fw_tilemap_tile_height },
    { "fw_tilemap_draw", l_fw_tilemap_draw },
    { "fw_tilemap_draw_layer", l_fw_tilemap_draw_layer },
    { "fw_tilemap_draw_layer_sorted", l_fw_tilemap_draw_layer_sorted },
    { "fw_tilemap_is_isometric", l_fw_tilemap_is_isometric },
    { "fw_tilemap_layer_count", l_fw_tilemap_layer_count },
    { "fw_tilemap_layer_find", l_fw_tilemap_layer_find },
    { "fw_tilemap_layer_name", l_fw_tilemap_layer_name },
    { "fw_tilemap_layer_set_visible", l_fw_tilemap_layer_set_visible },
    { "fw_tilemap_get", l_fw_tilemap_get },
    { "fw_tilemap_set", l_fw_tilemap_set },
    { "fw_tilemap_get_at", l_fw_tilemap_get_at },
    { "fw_tilemap_layer_to_grid", l_fw_tilemap_layer_to_grid },
    { "fw_tilemap_object_count", l_fw_tilemap_object_count },
    { "fw_tilemap_object_find", l_fw_tilemap_object_find },
    { "fw_tilemap_object_name", l_fw_tilemap_object_name },
    { "fw_tilemap_object_type", l_fw_tilemap_object_type },
    { "fw_tilemap_object_x", l_fw_tilemap_object_x },
    { "fw_tilemap_object_y", l_fw_tilemap_object_y },
    { "fw_tilemap_object_w", l_fw_tilemap_object_w },
    { "fw_tilemap_object_h", l_fw_tilemap_object_h },
    { "fw_tilemap_object_col", l_fw_tilemap_object_col },
    { "fw_tilemap_object_row", l_fw_tilemap_object_row },
    { "fw_tilemap_property", l_fw_tilemap_property },
    { "fw_tilemap_layer_property", l_fw_tilemap_layer_property },
    { "fw_tilemap_object_property", l_fw_tilemap_object_property },
    { "fw_tilemap_tile_property", l_fw_tilemap_tile_property },
    { "fw_tilemap_tile_frame", l_fw_tilemap_tile_frame },
    { "fw_tilemap_set_tile_shape", l_fw_tilemap_set_tile_shape },
    { "fw_tilemap_tile_shape", l_fw_tilemap_tile_shape },
    { "fw_body_create", l_fw_body_create },
    { "fw_body_free", l_fw_body_free },
    { "fw_body_set_position", l_fw_body_set_position },
    { "fw_body_x", l_fw_body_x },
    { "fw_body_y", l_fw_body_y },
    { "fw_body_render_x", l_fw_body_render_x },
    { "fw_body_render_y", l_fw_body_render_y },
    { "fw_body_w", l_fw_body_w },
    { "fw_body_h", l_fw_body_h },
    { "fw_body_set_velocity", l_fw_body_set_velocity },
    { "fw_body_set_velocity_x", l_fw_body_set_velocity_x },
    { "fw_body_set_velocity_y", l_fw_body_set_velocity_y },
    { "fw_body_vx", l_fw_body_vx },
    { "fw_body_vy", l_fw_body_vy },
    { "fw_body_set_gravity", l_fw_body_set_gravity },
    { "fw_body_set_tilemap", l_fw_body_set_tilemap },
    { "fw_body_drop_through", l_fw_body_drop_through },
    { "fw_body_set_jump_assist", l_fw_body_set_jump_assist },
    { "fw_body_jump", l_fw_body_jump },
    { "fw_body_cut_jump", l_fw_body_cut_jump },
    { "fw_body_jumped", l_fw_body_jumped },
    { "fw_body_set_ladder_layer", l_fw_body_set_ladder_layer },
    { "fw_body_on_ladder", l_fw_body_on_ladder },
    { "fw_body_ladder_x", l_fw_body_ladder_x },
    { "fw_body_set_climbing", l_fw_body_set_climbing },
    { "fw_body_is_climbing", l_fw_body_is_climbing },
    { "fw_body_dash", l_fw_body_dash },
    { "fw_body_is_dashing", l_fw_body_is_dashing },
    { "fw_body_on_slope", l_fw_body_on_slope },
    { "fw_body_on_floor", l_fw_body_on_floor },
    { "fw_body_on_ceiling", l_fw_body_on_ceiling },
    { "fw_body_on_wall", l_fw_body_on_wall },
    { "fw_body_overlaps", l_fw_body_overlaps },
    { "fw_body_set_solid", l_fw_body_set_solid },
    { "fw_body_set_layers", l_fw_body_set_layers },
    { "fw_body_set_tag", l_fw_body_set_tag },
    { "fw_body_tag", l_fw_body_tag },
    { "fw_body_ground", l_fw_body_ground },
    { "fw_body_contact_count", l_fw_body_contact_count },
    { "fw_body_contact", l_fw_body_contact },
    { "fw_body_contact_began", l_fw_body_contact_began },
    { "fw_body_find_contact", l_fw_body_find_contact },
    { "fw_body_touching", l_fw_body_touching },
    { "fw_action_bind_key", l_fw_action_bind_key },
    { "fw_action_bind_mouse", l_fw_action_bind_mouse },
    { "fw_action_bind_pad", l_fw_action_bind_pad },
    { "fw_action_bind_axis", l_fw_action_bind_axis },
    { "fw_action_bind_wheel", l_fw_action_bind_wheel },
    { "fw_action_bind_mouse_mod", l_fw_action_bind_mouse_mod },
    { "fw_action_clear", l_fw_action_clear },
    { "fw_action_binding_count", l_fw_action_binding_count },
    { "fw_action_down", l_fw_action_down },
    { "fw_action_pressed", l_fw_action_pressed },
    { "fw_action_released", l_fw_action_released },
    { "fw_action_value", l_fw_action_value },
    { "fw_action_axis", l_fw_action_axis },
    { "fw_action_held_time", l_fw_action_held_time },
    { "fw_action_held", l_fw_action_held },
    { "fw_action_tapped", l_fw_action_tapped },
    { "fw_action_double", l_fw_action_double },
    { "fw_action_count", l_fw_action_count },
    { "fw_action_name", l_fw_action_name },
    { "fw_action_binding_name", l_fw_action_binding_name },
    { "fw_action_get_bindings", l_fw_action_get_bindings },
    { "fw_action_set_bindings", l_fw_action_set_bindings },
    { "fw_action_listen", l_fw_action_listen },
    { "fw_action_listening", l_fw_action_listening },
    { "fw_action_listen_cancel", l_fw_action_listen_cancel },
    { "fw_key_name", l_fw_key_name },
    { "fw_mouse_button_name", l_fw_mouse_button_name },
    { "fw_pad_button_name", l_fw_pad_button_name },
    { "fw_anim_create", l_fw_anim_create },
    { "fw_anim_free", l_fw_anim_free },
    { "fw_anim_add", l_fw_anim_add },
    { "fw_anim_add_frames", l_fw_anim_add_frames },
    { "fw_anim_play", l_fw_anim_play },
    { "fw_anim_restart", l_fw_anim_restart },
    { "fw_anim_sync", l_fw_anim_sync },
    { "fw_anim_set_speed", l_fw_anim_set_speed },
    { "fw_anim_set_progress", l_fw_anim_set_progress },
    { "fw_anim_progress", l_fw_anim_progress },
    { "fw_anim_length", l_fw_anim_length },
    { "fw_anim_current", l_fw_anim_current },
    { "fw_anim_finished", l_fw_anim_finished },
    { "fw_anim_frame", l_fw_anim_frame },
    { "fw_anim_draw", l_fw_anim_draw },
    { "fw_anim_attach", l_fw_anim_attach },
    { "fw_anim_detach", l_fw_anim_detach },
    { "fw_anim_detach_all", l_fw_anim_detach_all },
    { "fw_anim_attached_count", l_fw_anim_attached_count },
    { "fw_anim_set_tint", l_fw_anim_set_tint },
    { "fw_anim_tint", l_fw_anim_tint },
    { "fw_anim_set_scale", l_fw_anim_set_scale },
    { "fw_anim_scale", l_fw_anim_scale },
    { "fw_anim_set_origin", l_fw_anim_set_origin },
    { "fw_anim_origin_x", l_fw_anim_origin_x },
    { "fw_anim_origin_y", l_fw_anim_origin_y },
    { "fw_anim_frame_width", l_fw_anim_frame_width },
    { "fw_anim_frame_height", l_fw_anim_frame_height },
    { "fw_anim_set_loop", l_fw_anim_set_loop },
    { "fw_anim_frame_index", l_fw_anim_frame_index },
    { "fw_anim_frame_changed", l_fw_anim_frame_changed },
    { "fw_anim_load_aseprite", l_fw_anim_load_aseprite },
    { "fw_anim_create_from_data", l_fw_anim_create_from_data },
    { "fw_anim_copy", l_fw_anim_copy },
    { "fw_anim_slice_has", l_fw_anim_slice_has },
    { "fw_anim_slice_x", l_fw_anim_slice_x },
    { "fw_anim_slice_y", l_fw_anim_slice_y },
    { "fw_anim_slice_w", l_fw_anim_slice_w },
    { "fw_anim_slice_h", l_fw_anim_slice_h },
    { "fw_anim_set_directions", l_fw_anim_set_directions },
    { "fw_anim_add_directional", l_fw_anim_add_directional },
    { "fw_anim_face", l_fw_anim_face },
    { "fw_anim_set_angle", l_fw_anim_set_angle },
    { "fw_anim_set_direction", l_fw_anim_set_direction },
    { "fw_anim_direction", l_fw_anim_direction },
    { "fw_anim_flip", l_fw_anim_flip },
    { "fw_debug_set_enabled", l_fw_debug_set_enabled },
    { "fw_debug_is_enabled", l_fw_debug_is_enabled },
    { "fw_debug_set_key", l_fw_debug_set_key },
    { "fw_ui_set_font", l_fw_ui_set_font },
    { "fw_ui_set_color", l_fw_ui_set_color },
    { "fw_ui_set_image", l_fw_ui_set_image },
    { "fw_ui_begin", l_fw_ui_begin },
    { "fw_ui_end", l_fw_ui_end },
    { "fw_ui_columns", l_fw_ui_columns },
    { "fw_ui_row_height", l_fw_ui_row_height },
    { "fw_ui_space", l_fw_ui_space },
    { "fw_ui_window_begin", l_fw_ui_window_begin },
    { "fw_ui_scroll_begin", l_fw_ui_scroll_begin },
    { "fw_ui_scroll_end", l_fw_ui_scroll_end },
    { "fw_ui_scroll_to_bottom", l_fw_ui_scroll_to_bottom },
    { "fw_ui_label", l_fw_ui_label },
    { "fw_ui_separator", l_fw_ui_separator },
    { "fw_ui_progress", l_fw_ui_progress },
    { "fw_ui_button", l_fw_ui_button },
    { "fw_ui_checkbox", l_fw_ui_checkbox },
    { "fw_ui_slider", l_fw_ui_slider },
    { "fw_ui_choice", l_fw_ui_choice },
    { "fw_ui_text", l_fw_ui_text },
    { "fw_ui_paragraph", l_fw_ui_paragraph },
    { "fw_ui_image", l_fw_ui_image },
    { "fw_ui_button_image", l_fw_ui_button_image },
    { "fw_ui_list", l_fw_ui_list },
    { "fw_ui_tooltip", l_fw_ui_tooltip },
    { "fw_tooltip", l_fw_tooltip },
    { "fw_ui_is_hovered", l_fw_ui_is_hovered },
    { "fw_ui_is_editing", l_fw_ui_is_editing },
    { "fw_ui_focus", l_fw_ui_focus },
    { "fw_ui_set_focus", l_fw_ui_set_focus },
    { "fw_entity_create", l_fw_entity_create },
    { "fw_entity_destroy", l_fw_entity_destroy },
    { "fw_entity_exists", l_fw_entity_exists },
    { "fw_entity_count", l_fw_entity_count },
    { "fw_entity_set_name", l_fw_entity_set_name },
    { "fw_entity_name", l_fw_entity_name },
    { "fw_entity_find", l_fw_entity_find },
    { "fw_entity_set_position", l_fw_entity_set_position },
    { "fw_entity_set_size", l_fw_entity_set_size },
    { "fw_entity_x", l_fw_entity_x },
    { "fw_entity_y", l_fw_entity_y },
    { "fw_entity_w", l_fw_entity_w },
    { "fw_entity_h", l_fw_entity_h },
    { "fw_entity_render_x", l_fw_entity_render_x },
    { "fw_entity_render_y", l_fw_entity_render_y },
    { "fw_entity_add_tag", l_fw_entity_add_tag },
    { "fw_entity_remove_tag", l_fw_entity_remove_tag },
    { "fw_entity_has_tag", l_fw_entity_has_tag },
    { "fw_entity_set", l_fw_entity_set },
    { "fw_entity_get", l_fw_entity_get },
    { "fw_entity_add", l_fw_entity_add },
    { "fw_entity_has", l_fw_entity_has },
    { "fw_entity_attach_body", l_fw_entity_attach_body },
    { "fw_entity_attach_anim", l_fw_entity_attach_anim },
    { "fw_entity_attach_emitter", l_fw_entity_attach_emitter },
    { "fw_entity_body", l_fw_entity_body },
    { "fw_entity_anim", l_fw_entity_anim },
    { "fw_entity_emitter", l_fw_entity_emitter },
    { "fw_entity_next", l_fw_entity_next },
    { "fw_entity_query_rect", l_fw_entity_query_rect },
    { "fw_entity_query_radius", l_fw_entity_query_radius },
    { "fw_entity_query_result", l_fw_entity_query_result },
    { "fw_entity_nearest", l_fw_entity_nearest },
    { "fw_entity_set_cell_size", l_fw_entity_set_cell_size },
    { "fw_entity_to_data", l_fw_entity_to_data },
    { "fw_entity_from_data", l_fw_entity_from_data },
    { "fw_data_create", l_fw_data_create },
    { "fw_data_load", l_fw_data_load },
    { "fw_data_parse", l_fw_data_parse },
    { "fw_data_save", l_fw_data_save },
    { "fw_data_to_text", l_fw_data_to_text },
    { "fw_data_free", l_fw_data_free },
    { "fw_data_set_number", l_fw_data_set_number },
    { "fw_data_set_text", l_fw_data_set_text },
    { "fw_data_set_bool", l_fw_data_set_bool },
    { "fw_data_set_list", l_fw_data_set_list },
    { "fw_data_set_object", l_fw_data_set_object },
    { "fw_data_remove", l_fw_data_remove },
    { "fw_data_copy", l_fw_data_copy },
    { "fw_data_get_number", l_fw_data_get_number },
    { "fw_data_get_text", l_fw_data_get_text },
    { "fw_data_get_bool", l_fw_data_get_bool },
    { "fw_data_has", l_fw_data_has },
    { "fw_data_type", l_fw_data_type },
    { "fw_data_count", l_fw_data_count },
    { "fw_data_key", l_fw_data_key },
    { "fw_sort_begin", l_fw_sort_begin },
    { "fw_sort_depth", l_fw_sort_depth },
    { "fw_sort_end", l_fw_sort_end },
    { "fw_sort_is_active", l_fw_sort_is_active },
    { "fw_fog_create", l_fw_fog_create },
    { "fw_fog_free", l_fw_fog_free },
    { "fw_fog_set_blockers", l_fw_fog_set_blockers },
    { "fw_fog_begin", l_fw_fog_begin },
    { "fw_fog_reveal", l_fw_fog_reveal },
    { "fw_fog_reveal_all", l_fw_fog_reveal_all },
    { "fw_fog_reset", l_fw_fog_reset },
    { "fw_fog_state", l_fw_fog_state },
    { "fw_fog_set_state", l_fw_fog_set_state },
    { "fw_fog_is_visible", l_fw_fog_is_visible },
    { "fw_fog_is_visible_at", l_fw_fog_is_visible_at },
    { "fw_fog_count", l_fw_fog_count },
    { "fw_fog_to_data", l_fw_fog_to_data },
    { "fw_fog_from_data", l_fw_fog_from_data },
    { "fw_fog_set_colors", l_fw_fog_set_colors },
    { "fw_fog_draw", l_fw_fog_draw },
    { "fw_minimap_draw", l_fw_minimap_draw },
    { "fw_minimap_is_hovered", l_fw_minimap_is_hovered },
    { "fw_minimap_mouse_x", l_fw_minimap_mouse_x },
    { "fw_minimap_mouse_y", l_fw_minimap_mouse_y },
    { "fw_minimap_set_colors", l_fw_minimap_set_colors },
    { "fw_minimap_draw_overlay", l_fw_minimap_draw_overlay },
    { "fw_flow_create", l_fw_flow_create },
    { "fw_flow_free", l_fw_flow_free },
    { "fw_flow_build", l_fw_flow_build },
    { "fw_flow_rebuild", l_fw_flow_rebuild },
    { "fw_flow_dir_x", l_fw_flow_dir_x },
    { "fw_flow_dir_y", l_fw_flow_dir_y },
    { "fw_flow_distance", l_fw_flow_distance },
    { "fw_flow_target_col", l_fw_flow_target_col },
    { "fw_flow_target_row", l_fw_flow_target_row },
    { "fw_flow_draw", l_fw_flow_draw },
    { "fw_select_update", l_fw_select_update },
    { "fw_select_draw", l_fw_select_draw },
    { "fw_select_is_dragging", l_fw_select_is_dragging },
    { "fw_select_count", l_fw_select_count },
    { "fw_select_clear", l_fw_select_clear },
    { "fw_select_add", l_fw_select_add },
    { "fw_select_set_tag", l_fw_select_set_tag },
    { "fw_select_set_group_keys", l_fw_select_set_group_keys },
    { "fw_select_group_save", l_fw_select_group_save },
    { "fw_select_group_load", l_fw_select_group_load },
    { "fw_formation_x", l_fw_formation_x },
    { "fw_formation_y", l_fw_formation_y },
    { "fw_light_set_ambient", l_fw_light_set_ambient },
    { "fw_light_set_shadows", l_fw_light_set_shadows },
    { "fw_light_add", l_fw_light_add },
    { "fw_light_add_cone", l_fw_light_add_cone },
    { "fw_light_add_occluder", l_fw_light_add_occluder },
    { "fw_light_add_occluder_grid", l_fw_light_add_occluder_grid },
    { "fw_light_draw", l_fw_light_draw },
    { "fw_light_level", l_fw_light_level },
    { "fw_light_normals_begin", l_fw_light_normals_begin },
    { "fw_light_normals_end", l_fw_light_normals_end },
    { "fw_light_set_height", l_fw_light_set_height },
    { "fw_light_set_relief", l_fw_light_set_relief },
    { "fw_light_relief_supported", l_fw_light_relief_supported },
    { "fw_texture_normal_map", l_fw_texture_normal_map },
    { "fw_popup_add", l_fw_popup_add },
    { "fw_popup_add_ex", l_fw_popup_add_ex },
    { "fw_popup_draw", l_fw_popup_draw },
    { "fw_popup_clear", l_fw_popup_clear },
    { "fw_popup_count", l_fw_popup_count },
    { "fw_popup_set_font", l_fw_popup_set_font },
    { "fw_popup_set_motion", l_fw_popup_set_motion },
    { "fw_item_set_size", l_fw_item_set_size },
    { "fw_item_set_kind", l_fw_item_set_kind },
    { "fw_item_cols", l_fw_item_cols },
    { "fw_item_rows", l_fw_item_rows },
    { "fw_item_kind", l_fw_item_kind },
    { "fw_item_set_durability", l_fw_item_set_durability },
    { "fw_item_set_durability_left", l_fw_item_set_durability_left },
    { "fw_item_durability", l_fw_item_durability },
    { "fw_item_max_durability", l_fw_item_max_durability },
    { "fw_item_condition", l_fw_item_condition },
    { "fw_item_is_broken", l_fw_item_is_broken },
    { "fw_item_wear", l_fw_item_wear },
    { "fw_item_repair", l_fw_item_repair },
    { "fw_item_set_prop", l_fw_item_set_prop },
    { "fw_item_add_prop", l_fw_item_add_prop },
    { "fw_item_prop", l_fw_item_prop },
    { "fw_item_has_prop", l_fw_item_has_prop },
    { "fw_item_remove_prop", l_fw_item_remove_prop },
    { "fw_item_prop_count", l_fw_item_prop_count },
    { "fw_item_prop_name", l_fw_item_prop_name },
    { "fw_item_clear_props", l_fw_item_clear_props },
    { "fw_item_set_name", l_fw_item_set_name },
    { "fw_item_name", l_fw_item_name },
    { "fw_inv_create", l_fw_inv_create },
    { "fw_inv_free", l_fw_inv_free },
    { "fw_inv_set_layout", l_fw_inv_set_layout },
    { "fw_inv_set_single", l_fw_inv_set_single },
    { "fw_inv_set_accept", l_fw_inv_set_accept },
    { "fw_inv_add", l_fw_inv_add },
    { "fw_inv_place", l_fw_inv_place },
    { "fw_inv_can_place", l_fw_inv_can_place },
    { "fw_inv_remove", l_fw_inv_remove },
    { "fw_inv_clear", l_fw_inv_clear },
    { "fw_inv_contains", l_fw_inv_contains },
    { "fw_inv_item_at", l_fw_inv_item_at },
    { "fw_inv_count", l_fw_inv_count },
    { "fw_inv_item", l_fw_inv_item },
    { "fw_inv_to_data", l_fw_inv_to_data },
    { "fw_inv_from_data", l_fw_inv_from_data },
    { "fw_inv_item_col", l_fw_inv_item_col },
    { "fw_inv_item_row", l_fw_inv_item_row },
    { "fw_inv_item_x", l_fw_inv_item_x },
    { "fw_inv_item_y", l_fw_inv_item_y },
    { "fw_inv_item_w", l_fw_inv_item_w },
    { "fw_inv_item_h", l_fw_inv_item_h },
    { "fw_inv_update", l_fw_inv_update },
    { "fw_inv_is_hovered", l_fw_inv_is_hovered },
    { "fw_inv_hovered_item", l_fw_inv_hovered_item },
    { "fw_inv_drop_result", l_fw_inv_drop_result },
    { "fw_inv_held", l_fw_inv_held },
    { "fw_inv_held_x", l_fw_inv_held_x },
    { "fw_inv_held_y", l_fw_inv_held_y },
    { "fw_inv_hold", l_fw_inv_hold },
    { "fw_inv_release", l_fw_inv_release },
    { "fw_inv_return_held", l_fw_inv_return_held },
    { "fw_inv_draw", l_fw_inv_draw },
    { "fw_inv_set_colors", l_fw_inv_set_colors },
    { "fw_move_set", l_fw_move_set },
    { "fw_move_set_cost", l_fw_move_set_cost },
    { "fw_move_set_damage", l_fw_move_set_damage },
    { "fw_move_set_low", l_fw_move_set_low },
    { "fw_move_set_unblockable", l_fw_move_set_unblockable },
    { "fw_fighter_create", l_fw_fighter_create },
    { "fw_fighter_free", l_fw_fighter_free },
    { "fw_fighter_set_position", l_fw_fighter_set_position },
    { "fw_fighter_set_facing", l_fw_fighter_set_facing },
    { "fw_fighter_facing", l_fw_fighter_facing },
    { "fw_fighter_health", l_fw_fighter_health },
    { "fw_fighter_max_health", l_fw_fighter_max_health },
    { "fw_fighter_heal", l_fw_fighter_heal },
    { "fw_fighter_is_dead", l_fw_fighter_is_dead },
    { "fw_fighter_set_resource", l_fw_fighter_set_resource },
    { "fw_fighter_resource", l_fw_fighter_resource },
    { "fw_fighter_resource_max", l_fw_fighter_resource_max },
    { "fw_fighter_spend", l_fw_fighter_spend },
    { "fw_fighter_start", l_fw_fighter_start },
    { "fw_fighter_phase", l_fw_fighter_phase },
    { "fw_fighter_move", l_fw_fighter_move },
    { "fw_fighter_phase_progress", l_fw_fighter_phase_progress },
    { "fw_fighter_entered", l_fw_fighter_entered },
    { "fw_fighter_is_free", l_fw_fighter_is_free },
    { "fw_fighter_set_blocking", l_fw_fighter_set_blocking },
    { "fw_fighter_is_blocking", l_fw_fighter_is_blocking },
    { "fw_fighter_set_guard", l_fw_fighter_set_guard },
    { "fw_fighter_set_weak_spot", l_fw_fighter_set_weak_spot },
    { "fw_fighter_set_stagger", l_fw_fighter_set_stagger },
    { "fw_fighter_stagger", l_fw_fighter_stagger },
    { "fw_fighter_hit", l_fw_fighter_hit },
    { "fw_fighter_damage", l_fw_fighter_damage },
    { "fw_fighter_last_damage", l_fw_fighter_last_damage },
    { "fw_fighter_last_multiplier", l_fw_fighter_last_multiplier },
    { "fw_move_set_cooldown", l_fw_move_set_cooldown },
    { "fw_fighter_cooldown", l_fw_fighter_cooldown },
    { "fw_move_set_knockback", l_fw_move_set_knockback },
    { "fw_fighter_push", l_fw_fighter_push },
    { "fw_fighter_push_x", l_fw_fighter_push_x },
    { "fw_fighter_push_y", l_fw_fighter_push_y },
    { "fw_fighter_set_attack_multiplier", l_fw_fighter_set_attack_multiplier },
    { "fw_fighter_set_armor", l_fw_fighter_set_armor },
    { "fw_stats_create", l_fw_stats_create },
    { "fw_stats_free", l_fw_stats_free },
    { "fw_stats_set_base", l_fw_stats_set_base },
    { "fw_stats_base", l_fw_stats_base },
    { "fw_stats_get", l_fw_stats_get },
    { "fw_stats_add", l_fw_stats_add },
    { "fw_stats_remove", l_fw_stats_remove },
    { "fw_stats_has", l_fw_stats_has },
    { "fw_stats_time_left", l_fw_stats_time_left },
    { "fw_stats_source_count", l_fw_stats_source_count },
    { "fw_stats_source_name", l_fw_stats_source_name },
    { "fw_stats_to_data", l_fw_stats_to_data },
    { "fw_stats_from_data", l_fw_stats_from_data },
    { "fw_dialog_create", l_fw_dialog_create },
    { "fw_dialog_free", l_fw_dialog_free },
    { "fw_dialog_load", l_fw_dialog_load },
    { "fw_dialog_add_node", l_fw_dialog_add_node },
    { "fw_dialog_add_choice", l_fw_dialog_add_choice },
    { "fw_dialog_add_next", l_fw_dialog_add_next },
    { "fw_dialog_set_actions", l_fw_dialog_set_actions },
    { "fw_dialog_has_node", l_fw_dialog_has_node },
    { "fw_dialog_check_all", l_fw_dialog_check_all },
    { "fw_dialog_variables", l_fw_dialog_variables },
    { "fw_dialog_set_variables", l_fw_dialog_set_variables },
    { "fw_dialog_test", l_fw_dialog_test },
    { "fw_dialog_run", l_fw_dialog_run },
    { "fw_dialog_start", l_fw_dialog_start },
    { "fw_dialog_end", l_fw_dialog_end },
    { "fw_dialog_is_active", l_fw_dialog_is_active },
    { "fw_dialog_node", l_fw_dialog_node },
    { "fw_dialog_speaker", l_fw_dialog_speaker },
    { "fw_dialog_text", l_fw_dialog_text },
    { "fw_dialog_choice_count", l_fw_dialog_choice_count },
    { "fw_dialog_choice_text", l_fw_dialog_choice_text },
    { "fw_dialog_choose", l_fw_dialog_choose },
    { "fw_dialog_advance", l_fw_dialog_advance },
    { "fw_dialog_next_event", l_fw_dialog_next_event },
    { "fw_dialog_set_speed", l_fw_dialog_set_speed },
    { "fw_dialog_is_typing", l_fw_dialog_is_typing },
    { "fw_dialog_visible_text", l_fw_dialog_visible_text },
    { "fw_dialog_update", l_fw_dialog_update },
    { "fw_dialog_draw", l_fw_dialog_draw },
    { "fw_dialog_selected", l_fw_dialog_selected },
    { "fw_dialog_set_colors", l_fw_dialog_set_colors },
    { "fw_quests_create", l_fw_quests_create },
    { "fw_quests_free", l_fw_quests_free },
    { "fw_quests_data", l_fw_quests_data },
    { "fw_quest_define", l_fw_quest_define },
    { "fw_quest_start", l_fw_quest_start },
    { "fw_quest_advance", l_fw_quest_advance },
    { "fw_quest_complete", l_fw_quest_complete },
    { "fw_quest_fail", l_fw_quest_fail },
    { "fw_quest_state", l_fw_quest_state },
    { "fw_quest_progress", l_fw_quest_progress },
    { "fw_quest_goal", l_fw_quest_goal },
    { "fw_quest_title", l_fw_quest_title },
    { "fw_quest_description", l_fw_quest_description },
    { "fw_quest_count", l_fw_quest_count },
    { "fw_quest_id", l_fw_quest_id },
    { "fw_quests_next_change", l_fw_quests_next_change },
    { "fw_world_create", l_fw_world_create },
    { "fw_world_free", l_fw_world_free },
    { "fw_world_data", l_fw_world_data },
    { "fw_world_load", l_fw_world_load },
    { "fw_world_add_zone", l_fw_world_add_zone },
    { "fw_world_add_spawn", l_fw_world_add_spawn },
    { "fw_world_add_link", l_fw_world_add_link },
    { "fw_world_zone_count", l_fw_world_zone_count },
    { "fw_world_zone_name", l_fw_world_zone_name },
    { "fw_world_visited", l_fw_world_visited },
    { "fw_world_set_entity_tag", l_fw_world_set_entity_tag },
    { "fw_world_enter", l_fw_world_enter },
    { "fw_world_go", l_fw_world_go },
    { "fw_world_set_fade", l_fw_world_set_fade },
    { "fw_world_changing", l_fw_world_changing },
    { "fw_world_entered", l_fw_world_entered },
    { "fw_world_first_visit", l_fw_world_first_visit },
    { "fw_world_zone", l_fw_world_zone },
    { "fw_world_grid", l_fw_world_grid },
    { "fw_world_spawn_col", l_fw_world_spawn_col },
    { "fw_world_spawn_row", l_fw_world_spawn_row },
    { "fw_world_link_to", l_fw_world_link_to },
    { "fw_world_take_link", l_fw_world_take_link },
    { "fw_world_mark", l_fw_world_mark },
    { "fw_world_unmark", l_fw_world_unmark },
    { "fw_world_is_marked", l_fw_world_is_marked },
    { "fw_world_store", l_fw_world_store },
    { "fw_world_restore", l_fw_world_restore },
    { "fw_tileset_create", l_fw_tileset_create },
    { "fw_tileset_free", l_fw_tileset_free },
    { "fw_tileset_set_tile", l_fw_tileset_set_tile },
    { "fw_tileset_set_variants", l_fw_tileset_set_variants },
    { "fw_tileset_load", l_fw_tileset_load },
    { "fw_tileset_set_region", l_fw_tileset_set_region },
    { "fw_tileset_set_variant_list", l_fw_tileset_set_variant_list },
    { "fw_tileset_set_autotile_list", l_fw_tileset_set_autotile_list },
    { "fw_tileset_set_autotile", l_fw_tileset_set_autotile },
    { "fw_tileset_set_animation", l_fw_tileset_set_animation },
    { "fw_tileset_set_under", l_fw_tileset_set_under },
    { "fw_tileset_set_raised", l_fw_tileset_set_raised },
    { "fw_tileset_clear", l_fw_tileset_clear },
    { "fw_tileset_draw", l_fw_tileset_draw },
    { "fw_tileset_draw_part", l_fw_tileset_draw_part },
    { "fw_tileset_frame", l_fw_tileset_frame },
    { "fw_tileset_draw_value", l_fw_tileset_draw_value },
    { "fw_autotile_index", l_fw_autotile_index },
    { "fw_autotile_blob_mask", l_fw_autotile_blob_mask },
    { "fw_crowd_create", l_fw_crowd_create },
    { "fw_crowd_free", l_fw_crowd_free },
    { "fw_crowd_update", l_fw_crowd_update },
    { "fw_crowd_count", l_fw_crowd_count },
    { "fw_crowd_agent_at", l_fw_crowd_agent_at },
    { "fw_crowd_count_in_rect", l_fw_crowd_count_in_rect },
    { "fw_crowd_find_spot", l_fw_crowd_find_spot },
    { "fw_crowd_spot_x", l_fw_crowd_spot_x },
    { "fw_crowd_spot_y", l_fw_crowd_spot_y },
    { "fw_crowd_draw_debug", l_fw_crowd_draw_debug },
    { "fw_agent_create", l_fw_agent_create },
    { "fw_agent_free", l_fw_agent_free },
    { "fw_agent_x", l_fw_agent_x },
    { "fw_agent_y", l_fw_agent_y },
    { "fw_agent_vel_x", l_fw_agent_vel_x },
    { "fw_agent_vel_y", l_fw_agent_vel_y },
    { "fw_agent_set_position", l_fw_agent_set_position },
    { "fw_agent_set_speed", l_fw_agent_set_speed },
    { "fw_agent_set_anchored", l_fw_agent_set_anchored },
    { "fw_agent_set_entity", l_fw_agent_set_entity },
    { "fw_agent_move_to", l_fw_agent_move_to },
    { "fw_agent_follow", l_fw_agent_follow },
    { "fw_agent_stop", l_fw_agent_stop },
    { "fw_agent_arrived", l_fw_agent_arrived },
    { "fw_agent_is_moving", l_fw_agent_is_moving },
    { "fw_production_create", l_fw_production_create },
    { "fw_production_free", l_fw_production_free },
    { "fw_production_set_resource", l_fw_production_set_resource },
    { "fw_production_resource", l_fw_production_resource },
    { "fw_production_add_resource", l_fw_production_add_resource },
    { "fw_production_can_afford", l_fw_production_can_afford },
    { "fw_production_pay", l_fw_production_pay },
    { "fw_production_define", l_fw_production_define },
    { "fw_production_require", l_fw_production_require },
    { "fw_production_unlock", l_fw_production_unlock },
    { "fw_production_lock", l_fw_production_lock },
    { "fw_production_unlocked", l_fw_production_unlocked },
    { "fw_production_can_build", l_fw_production_can_build },
    { "fw_production_missing", l_fw_production_missing },
    { "fw_production_time", l_fw_production_time },
    { "fw_production_cost", l_fw_production_cost },
    { "fw_production_enqueue", l_fw_production_enqueue },
    { "fw_production_cancel", l_fw_production_cancel },
    { "fw_production_clear_queue", l_fw_production_clear_queue },
    { "fw_production_queue_count", l_fw_production_queue_count },
    { "fw_production_queue_item", l_fw_production_queue_item },
    { "fw_production_progress", l_fw_production_progress },
    { "fw_production_set_speed", l_fw_production_set_speed },
    { "fw_production_set_queue_limit", l_fw_production_set_queue_limit },
    { "fw_production_update", l_fw_production_update },
    { "fw_production_poll", l_fw_production_poll },
    { "fw_production_poll_queue", l_fw_production_poll_queue },
    { "fw_production_to_data", l_fw_production_to_data },
    { "fw_production_from_data", l_fw_production_from_data },
    { "fw_turns_create", l_fw_turns_create },
    { "fw_turns_free", l_fw_turns_free },
    { "fw_turns_add_player", l_fw_turns_add_player },
    { "fw_turns_player_count", l_fw_turns_player_count },
    { "fw_turns_player_name", l_fw_turns_player_name },
    { "fw_turns_set_player_active", l_fw_turns_set_player_active },
    { "fw_turns_player_active", l_fw_turns_player_active },
    { "fw_turns_active_count", l_fw_turns_active_count },
    { "fw_turns_current", l_fw_turns_current },
    { "fw_turns_round", l_fw_turns_round },
    { "fw_turns_end_turn", l_fw_turns_end_turn },
    { "fw_turns_started", l_fw_turns_started },
    { "fw_turns_add_unit", l_fw_turns_add_unit },
    { "fw_turns_remove_unit", l_fw_turns_remove_unit },
    { "fw_turns_unit_exists", l_fw_turns_unit_exists },
    { "fw_turns_unit_owner", l_fw_turns_unit_owner },
    { "fw_turns_set_unit_owner", l_fw_turns_set_unit_owner },
    { "fw_turns_unit_count", l_fw_turns_unit_count },
    { "fw_turns_unit", l_fw_turns_unit },
    { "fw_turns_moves", l_fw_turns_moves },
    { "fw_turns_max_moves", l_fw_turns_max_moves },
    { "fw_turns_set_moves", l_fw_turns_set_moves },
    { "fw_turns_set_max_moves", l_fw_turns_set_max_moves },
    { "fw_turns_spend", l_fw_turns_spend },
    { "fw_turns_finish", l_fw_turns_finish },
    { "fw_turns_next_unit", l_fw_turns_next_unit },
    { "fw_turns_ready_count", l_fw_turns_ready_count },
    { "fw_turns_all_done", l_fw_turns_all_done },
    { "fw_turns_wait", l_fw_turns_wait },
    { "fw_turns_set_sleeping", l_fw_turns_set_sleeping },
    { "fw_turns_sleeping", l_fw_turns_sleeping },
    { "fw_turns_to_data", l_fw_turns_to_data },
    { "fw_turns_from_data", l_fw_turns_from_data },
    { "fw_territory_create", l_fw_territory_create },
    { "fw_territory_free", l_fw_territory_free },
    { "fw_territory_set_claimable", l_fw_territory_set_claimable },
    { "fw_territory_add_source", l_fw_territory_add_source },
    { "fw_territory_remove_source", l_fw_territory_remove_source },
    { "fw_territory_source_count", l_fw_territory_source_count },
    { "fw_territory_source", l_fw_territory_source },
    { "fw_territory_source_owner", l_fw_territory_source_owner },
    { "fw_territory_set_source_owner", l_fw_territory_set_source_owner },
    { "fw_territory_source_col", l_fw_territory_source_col },
    { "fw_territory_source_row", l_fw_territory_source_row },
    { "fw_territory_source_radius", l_fw_territory_source_radius },
    { "fw_territory_set_source_radius", l_fw_territory_set_source_radius },
    { "fw_territory_source_at", l_fw_territory_source_at },
    { "fw_territory_owner", l_fw_territory_owner },
    { "fw_territory_claimed_by", l_fw_territory_claimed_by },
    { "fw_territory_count", l_fw_territory_count },
    { "fw_territory_source_cells", l_fw_territory_source_cells },
    { "fw_territory_set_yield", l_fw_territory_set_yield },
    { "fw_territory_cell_yield", l_fw_territory_cell_yield },
    { "fw_territory_set_worked", l_fw_territory_set_worked },
    { "fw_territory_worked", l_fw_territory_worked },
    { "fw_territory_worked_count", l_fw_territory_worked_count },
    { "fw_territory_work_best", l_fw_territory_work_best },
    { "fw_territory_source_yield", l_fw_territory_source_yield },
    { "fw_territory_set_color", l_fw_territory_set_color },
    { "fw_territory_draw", l_fw_territory_draw },
    { "fw_territory_draw_worked", l_fw_territory_draw_worked },
    { "fw_territory_to_data", l_fw_territory_to_data },
    { "fw_territory_from_data", l_fw_territory_from_data },
    { "fw_input_simulate_key", l_fw_input_simulate_key },
    { "fw_input_simulate_key_tap", l_fw_input_simulate_key_tap },
    { "fw_input_simulate_mouse_move", l_fw_input_simulate_mouse_move },
    { "fw_input_simulate_mouse_button", l_fw_input_simulate_mouse_button },
    { "fw_input_simulate_click", l_fw_input_simulate_click },
    { "fw_input_simulate_wheel", l_fw_input_simulate_wheel },
    { "fw_input_simulate_text", l_fw_input_simulate_text },
    { "fw_input_simulate_pad_button", l_fw_input_simulate_pad_button },
    { "fw_input_simulate_pad_axis", l_fw_input_simulate_pad_axis },
    { "fw_input_simulate_pending", l_fw_input_simulate_pending },
    { "fw_record_start", l_fw_record_start },
    { "fw_record_stop", l_fw_record_stop },
    { "fw_record_is_active", l_fw_record_is_active },
    { "fw_record_frames", l_fw_record_frames },
    { "fw_replay_start", l_fw_replay_start },
    { "fw_replay_stop", l_fw_replay_stop },
    { "fw_replay_is_active", l_fw_replay_is_active },
    { "fw_replay_finished", l_fw_replay_finished },
    { "fw_replay_frame", l_fw_replay_frame },
    { "fw_replay_length", l_fw_replay_length },
    { "fw_replay_live_key", l_fw_replay_live_key },
    { "fw_post_set_vignette", l_fw_post_set_vignette },
    { "fw_post_set_vignette_size", l_fw_post_set_vignette_size },
    { "fw_post_set_dither", l_fw_post_set_dither },
    { "fw_post_set_grain", l_fw_post_set_grain },
    { "fw_post_set_tint", l_fw_post_set_tint },
    { "fw_post_flash", l_fw_post_flash },
    { "fw_post_is_flashing", l_fw_post_is_flashing },
    { "fw_post_draw", l_fw_post_draw },
    { "fw_post_reset", l_fw_post_reset },
    { "fw_decal_setup", l_fw_decal_setup },
    { "fw_decal_splat", l_fw_decal_splat },
    { "fw_decal_stamp", l_fw_decal_stamp },
    { "fw_decal_draw", l_fw_decal_draw },
    { "fw_decal_make", l_fw_decal_make },
    { "fw_decal_clear", l_fw_decal_clear },
    { "fw_decal_count", l_fw_decal_count },
    { "fw_weather_set_rain", l_fw_weather_set_rain },
    { "fw_weather_set_rain_intensity", l_fw_weather_set_rain_intensity },
    { "fw_weather_set_wind", l_fw_weather_set_wind },
    { "fw_weather_set_snow", l_fw_weather_set_snow },
    { "fw_weather_set_clouds", l_fw_weather_set_clouds },
    { "fw_weather_snow_level", l_fw_weather_snow_level },
    { "fw_weather_cloud_level", l_fw_weather_cloud_level },
    { "fw_weather_wind_level", l_fw_weather_wind_level },
    { "fw_weather_set_fog", l_fw_weather_set_fog },
    { "fw_weather_set_storm", l_fw_weather_set_storm },
    { "fw_weather_set_transition", l_fw_weather_set_transition },
    { "fw_weather_lightning", l_fw_weather_lightning },
    { "fw_weather_lightning_level", l_fw_weather_lightning_level },
    { "fw_weather_lightning_started", l_fw_weather_lightning_started },
    { "fw_weather_rain_level", l_fw_weather_rain_level },
    { "fw_weather_rain_intensity_level", l_fw_weather_rain_intensity_level },
    { "fw_weather_fog_level", l_fw_weather_fog_level },
    { "fw_weather_draw", l_fw_weather_draw },
    { "fw_weather_reset", l_fw_weather_reset },
    { "fw_water_setup", l_fw_water_setup },
    { "fw_water_set_color", l_fw_water_set_color },
    { "fw_water_set_waves", l_fw_water_set_waves },
    { "fw_water_set_shimmer", l_fw_water_set_shimmer },
    { "fw_water_is_at", l_fw_water_is_at },
    { "fw_water_ripple", l_fw_water_ripple },
    { "fw_water_begin", l_fw_water_begin },
    { "fw_water_reflect", l_fw_water_reflect },
    { "fw_water_reflect_anim", l_fw_water_reflect_anim },
    { "fw_water_end", l_fw_water_end },
    { "fw_ambience_zone", l_fw_ambience_zone },
    { "fw_ambience_zone_cells", l_fw_ambience_zone_cells },
    { "fw_ambience_set_default", l_fw_ambience_set_default },
    { "fw_ambience_clear", l_fw_ambience_clear },
    { "fw_ambience_loop", l_fw_ambience_loop },
    { "fw_ambience_random", l_fw_ambience_random },
    { "fw_ambience_reverb", l_fw_ambience_reverb },
    { "fw_ambience_muffle", l_fw_ambience_muffle },
    { "fw_ambience_set_fade", l_fw_ambience_set_fade },
    { "fw_ambience_current", l_fw_ambience_current },
    { "fw_ambience_level", l_fw_ambience_level },
    { "fw_ambience_set_volume", l_fw_ambience_set_volume },
    { "fw_brain_create", l_fw_brain_create },
    { "fw_brain_free", l_fw_brain_free },
    { "fw_brain_add_transition", l_fw_brain_add_transition },
    { "fw_brain_set_number", l_fw_brain_set_number },
    { "fw_brain_set_bool", l_fw_brain_set_bool },
    { "fw_brain_number", l_fw_brain_number },
    { "fw_brain_data", l_fw_brain_data },
    { "fw_brain_update", l_fw_brain_update },
    { "fw_brain_go", l_fw_brain_go },
    { "fw_brain_state", l_fw_brain_state },
    { "fw_brain_previous", l_fw_brain_previous },
    { "fw_brain_is", l_fw_brain_is },
    { "fw_brain_entered", l_fw_brain_entered },
    { "fw_brain_time", l_fw_brain_time },
    { "fw_senses_create", l_fw_senses_create },
    { "fw_senses_free", l_fw_senses_free },
    { "fw_senses_set_walls", l_fw_senses_set_walls },
    { "fw_senses_set_near", l_fw_senses_set_near },
    { "fw_senses_set_memory", l_fw_senses_set_memory },
    { "fw_senses_set_alert_speed", l_fw_senses_set_alert_speed },
    { "fw_senses_set_view", l_fw_senses_set_view },
    { "fw_senses_update", l_fw_senses_update },
    { "fw_senses_sees", l_fw_senses_sees },
    { "fw_senses_heard", l_fw_senses_heard },
    { "fw_senses_awareness", l_fw_senses_awareness },
    { "fw_senses_alerted", l_fw_senses_alerted },
    { "fw_senses_remembers", l_fw_senses_remembers },
    { "fw_senses_last_x", l_fw_senses_last_x },
    { "fw_senses_last_y", l_fw_senses_last_y },
    { "fw_senses_last_age", l_fw_senses_last_age },
    { "fw_senses_forget", l_fw_senses_forget },
    { "fw_senses_noise", l_fw_senses_noise },
    { "fw_senses_draw", l_fw_senses_draw },
    { "fw_lang_load", l_fw_lang_load },
    { "fw_lang_load_data", l_fw_lang_load_data },
    { "fw_lang_set", l_fw_lang_set },
    { "fw_lang_current", l_fw_lang_current },
    { "fw_lang_set_fallback", l_fw_lang_set_fallback },
    { "fw_lang_count", l_fw_lang_count },
    { "fw_lang_code", l_fw_lang_code },
    { "fw_lang_name", l_fw_lang_name },
    { "fw_lang_system", l_fw_lang_system },
    { "fw_lang_clear", l_fw_lang_clear },
    { "fw_tr", l_fw_tr },
    { "fw_tr_count", l_fw_tr_count },
    { "fw_tr_vars", l_fw_tr_vars },
    { "fw_tr_has", l_fw_tr_has },
    { "fw_lang_missing", l_fw_lang_missing },
    { "fw_utf8_length", l_fw_utf8_length },
    { "fw_savegame_set_folder", l_fw_savegame_set_folder },
    { "fw_savegame_set_version", l_fw_savegame_set_version },
    { "fw_savegame_write", l_fw_savegame_write },
    { "fw_savegame_read", l_fw_savegame_read },
    { "fw_savegame_exists", l_fw_savegame_exists },
    { "fw_savegame_delete", l_fw_savegame_delete },
    { "fw_savegame_latest", l_fw_savegame_latest },
    { "fw_savegame_label", l_fw_savegame_label },
    { "fw_savegame_date", l_fw_savegame_date },
    { "fw_savegame_playtime", l_fw_savegame_playtime },
    { "fw_savegame_version", l_fw_savegame_version },
    { "fw_savegame_clock", l_fw_savegame_clock },
    { "fw_savegame_set_clock", l_fw_savegame_set_clock },
    { "fw_savegame_pause", l_fw_savegame_pause },
    { "fw_format_time", l_fw_format_time },
    { "fw_hotreload_enable", l_fw_hotreload_enable },
    { "fw_hotreload_enabled", l_fw_hotreload_enabled },
    { "fw_hotreload_set_interval", l_fw_hotreload_set_interval },
    { "fw_hotreload_check", l_fw_hotreload_check },
    { "fw_hotreload_count", l_fw_hotreload_count },
    { "fw_hotreload_last", l_fw_hotreload_last },
    { "fw_watch_file", l_fw_watch_file },
    { "fw_watch_changed", l_fw_watch_changed },
    { "fw_watch_forget", l_fw_watch_forget },
    { "fw_pack_mount", l_fw_pack_mount },
    { "fw_pack_unmount", l_fw_pack_unmount },
    { "fw_pack_unmount_all", l_fw_pack_unmount_all },
    { "fw_pack_count", l_fw_pack_count },
    { "fw_pack_files", l_fw_pack_files },
    { "fw_pack_has", l_fw_pack_has },
    { "fw_pack_mount_priority", l_fw_pack_mount_priority },
    { "fw_pack_mount_folder", l_fw_pack_mount_folder },
    { "fw_pack_source", l_fw_pack_source },
    { "fw_pack_list", l_fw_pack_list },
    { "fw_pack_list_name", l_fw_pack_list_name },
    { "fw_pack_build", l_fw_pack_build },
    { "fw_pack_build_mod", l_fw_pack_build_mod },
    { "fw_cutscene_create", l_fw_cutscene_create },
    { "fw_cutscene_load", l_fw_cutscene_load },
    { "fw_cutscene_free", l_fw_cutscene_free },
    { "fw_cutscene_play", l_fw_cutscene_play },
    { "fw_cutscene_stop", l_fw_cutscene_stop },
    { "fw_cutscene_skip", l_fw_cutscene_skip },
    { "fw_cutscene_playing", l_fw_cutscene_playing },
    { "fw_cutscene_finished", l_fw_cutscene_finished },
    { "fw_cutscene_step", l_fw_cutscene_step },
    { "fw_cutscene_step_count", l_fw_cutscene_step_count },
    { "fw_cutscene_time", l_fw_cutscene_time },
    { "fw_cutscene_signal", l_fw_cutscene_signal },
    { "fw_cutscene_event", l_fw_cutscene_event },
    { "fw_cutscene_camera", l_fw_cutscene_camera },
    { "fw_cutscene_set_font", l_fw_cutscene_set_font },
    { "fw_cutscene_draw", l_fw_cutscene_draw },
    { "fw_cutscene_text", l_fw_cutscene_text },
    { "fw_view_set", l_fw_view_set },
    { "fw_view_split", l_fw_view_split },
    { "fw_view_clear", l_fw_view_clear },
    { "fw_view_count", l_fw_view_count },
    { "fw_view_begin", l_fw_view_begin },
    { "fw_view_end", l_fw_view_end },
    { "fw_view_current", l_fw_view_current },
    { "fw_view_at", l_fw_view_at },
    { "fw_view_x", l_fw_view_x },
    { "fw_view_y", l_fw_view_y },
    { "fw_view_width", l_fw_view_width },
    { "fw_view_height", l_fw_view_height },
    { "fw_shader_supported", l_fw_shader_supported },
    { "fw_shader_formats", l_fw_shader_formats },
    { "fw_shader_load", l_fw_shader_load },
    { "fw_shader_free", l_fw_shader_free },
    { "fw_shader_set", l_fw_shader_set },
    { "fw_shader_get", l_fw_shader_get },
    { "fw_shader_begin", l_fw_shader_begin },
    { "fw_shader_end", l_fw_shader_end },
    { "fw_shader_current", l_fw_shader_current },
    { "fw_shader_screen_begin", l_fw_shader_screen_begin },
    { "fw_shader_screen_end", l_fw_shader_screen_end },
    { "fw_loader_add", l_fw_loader_add },
    { "fw_loader_add_font", l_fw_loader_add_font },
    { "fw_loader_add_step", l_fw_loader_add_step },
    { "fw_loader_start", l_fw_loader_start },
    { "fw_loader_clear", l_fw_loader_clear },
    { "fw_loader_set_budget", l_fw_loader_set_budget },
    { "fw_loader_set_min_time", l_fw_loader_set_min_time },
    { "fw_loader_loading", l_fw_loader_loading },
    { "fw_loader_done", l_fw_loader_done },
    { "fw_loader_progress", l_fw_loader_progress },
    { "fw_loader_count", l_fw_loader_count },
    { "fw_loader_loaded", l_fw_loader_loaded },
    { "fw_loader_current", l_fw_loader_current },
    { "fw_loader_failed", l_fw_loader_failed },
    { "fw_loader_failed_path", l_fw_loader_failed_path },
    { "fw_loader_step_pending", l_fw_loader_step_pending },
    { "fw_loader_step_done", l_fw_loader_step_done },
    { "fw_loader_texture", l_fw_loader_texture },
    { "fw_loader_sound", l_fw_loader_sound },
    { "fw_loader_music", l_fw_loader_music },
    { "fw_loader_data", l_fw_loader_data },
    { "fw_loader_font", l_fw_loader_font },
    { "fw_loader_draw", l_fw_loader_draw },
    { "fw_options_load", l_fw_options_load },
    { "fw_options_save", l_fw_options_save },
    { "fw_options_apply", l_fw_options_apply },
    { "fw_options_reset", l_fw_options_reset },
    { "fw_options_set", l_fw_options_set },
    { "fw_options_get", l_fw_options_get },
    { "fw_options_set_text", l_fw_options_set_text },
    { "fw_options_get_text", l_fw_options_get_text },
    { "fw_options_add_action", l_fw_options_add_action },
    { "fw_options_menu", l_fw_options_menu },
    { "fw_options_menu_reset", l_fw_options_menu_reset },
    { "fw_counter_add", l_fw_counter_add },
    { "fw_counter_set", l_fw_counter_set },
    { "fw_counter_max", l_fw_counter_max },
    { "fw_counter_min", l_fw_counter_min },
    { "fw_counter_get", l_fw_counter_get },
    { "fw_counter_has", l_fw_counter_has },
    { "fw_achievement_add", l_fw_achievement_add },
    { "fw_achievement_bind_counter", l_fw_achievement_bind_counter },
    { "fw_achievement_unlock", l_fw_achievement_unlock },
    { "fw_achievement_unlocked", l_fw_achievement_unlocked },
    { "fw_achievement_progress", l_fw_achievement_progress },
    { "fw_achievement_count", l_fw_achievement_count },
    { "fw_achievement_unlocked_count", l_fw_achievement_unlocked_count },
    { "fw_achievement_id", l_fw_achievement_id },
    { "fw_achievement_name", l_fw_achievement_name },
    { "fw_achievement_description", l_fw_achievement_description },
    { "fw_achievement_just_unlocked", l_fw_achievement_just_unlocked },
    { "fw_achievement_reset", l_fw_achievement_reset },
    { "fw_achievement_load", l_fw_achievement_load },
    { "fw_achievement_save", l_fw_achievement_save },
    { "fw_achievement_draw_toasts", l_fw_achievement_draw_toasts },
    { "fw_achievement_menu", l_fw_achievement_menu },
    { "fw_atlas_begin", l_fw_atlas_begin },
    { "fw_atlas_add", l_fw_atlas_add },
    { "fw_atlas_add_texture", l_fw_atlas_add_texture },
    { "fw_atlas_end", l_fw_atlas_end },
    { "fw_atlas_page_count", l_fw_atlas_page_count },
    { "fw_atlas_page", l_fw_atlas_page },
    { "fw_texture_page", l_fw_texture_page },
    { "fw_chunks_create", l_fw_chunks_create },
    { "fw_chunks_free", l_fw_chunks_free },
    { "fw_chunks_template", l_fw_chunks_template },
    { "fw_chunks_set_radius", l_fw_chunks_set_radius },
    { "fw_chunks_set_budget", l_fw_chunks_set_budget },
    { "fw_chunks_set_files", l_fw_chunks_set_files },
    { "fw_chunks_data", l_fw_chunks_data },
    { "fw_chunks_update", l_fw_chunks_update },
    { "fw_chunks_poll", l_fw_chunks_poll },
    { "fw_chunks_event_x", l_fw_chunks_event_x },
    { "fw_chunks_event_y", l_fw_chunks_event_y },
    { "fw_chunks_event_grid", l_fw_chunks_event_grid },
    { "fw_chunks_get", l_fw_chunks_get },
    { "fw_chunks_set", l_fw_chunks_set },
    { "fw_chunks_get_at", l_fw_chunks_get_at },
    { "fw_chunks_col_at", l_fw_chunks_col_at },
    { "fw_chunks_row_at", l_fw_chunks_row_at },
    { "fw_chunks_grid", l_fw_chunks_grid },
    { "fw_chunks_count", l_fw_chunks_count },
    { "fw_chunks_pending", l_fw_chunks_pending },
    { "fw_chunks_store", l_fw_chunks_store },
    { "fw_chunks_clear", l_fw_chunks_clear },
    { "fw_chunks_draw", l_fw_chunks_draw },
    { "fw_chunks_draw_tiles", l_fw_chunks_draw_tiles },
    { "fw_lockstep_start", l_fw_lockstep_start },
    { "fw_lockstep_stop", l_fw_lockstep_stop },
    { "fw_lockstep_running", l_fw_lockstep_running },
    { "fw_lockstep_players", l_fw_lockstep_players },
    { "fw_lockstep_me", l_fw_lockstep_me },
    { "fw_lockstep_seed", l_fw_lockstep_seed },
    { "fw_lockstep_player_left", l_fw_lockstep_player_left },
    { "fw_lockstep_send", l_fw_lockstep_send },
    { "fw_lockstep_next_tick", l_fw_lockstep_next_tick },
    { "fw_lockstep_tick", l_fw_lockstep_tick },
    { "fw_lockstep_tick_seconds", l_fw_lockstep_tick_seconds },
    { "fw_lockstep_command_count", l_fw_lockstep_command_count },
    { "fw_lockstep_command_player", l_fw_lockstep_command_player },
    { "fw_lockstep_command_text", l_fw_lockstep_command_text },
    { "fw_lockstep_checksum", l_fw_lockstep_checksum },
    { "fw_lockstep_mix", l_fw_lockstep_mix },
    { "fw_lockstep_desync_tick", l_fw_lockstep_desync_tick },
    { "fw_lockstep_waiting", l_fw_lockstep_waiting },
    { "fw_lockstep_waiting_for", l_fw_lockstep_waiting_for },
    { "fw_lockstep_alpha", l_fw_lockstep_alpha },
    { "fw_editor_open", l_fw_editor_open },
    { "fw_editor_close", l_fw_editor_close },
    { "fw_editor_active", l_fw_editor_active },
    { "fw_editor_add_brush", l_fw_editor_add_brush },
    { "fw_editor_clear_brushes", l_fw_editor_clear_brushes },
    { "fw_editor_set_tilesets", l_fw_editor_set_tilesets },
    { "fw_editor_update", l_fw_editor_update },
    { "fw_editor_draw", l_fw_editor_draw },
    { "fw_editor_set_tool", l_fw_editor_set_tool },
    { "fw_editor_tool", l_fw_editor_tool },
    { "fw_editor_set_brush", l_fw_editor_set_brush },
    { "fw_editor_brush", l_fw_editor_brush },
    { "fw_editor_undo", l_fw_editor_undo },
    { "fw_editor_redo", l_fw_editor_redo },
    { "fw_editor_undo_count", l_fw_editor_undo_count },
    { "fw_editor_save", l_fw_editor_save },
    { "fw_editor_changed", l_fw_editor_changed },
    { "fw_editor_hover_col", l_fw_editor_hover_col },
    { "fw_editor_hover_row", l_fw_editor_hover_row },
    { "fw_skeleton_create", l_fw_skeleton_create },
    { "fw_skeleton_load_dragonbones", l_fw_skeleton_load_dragonbones },
    { "fw_skeleton_free", l_fw_skeleton_free },
    { "fw_skeleton_add_bone", l_fw_skeleton_add_bone },
    { "fw_skeleton_add_part", l_fw_skeleton_add_part },
    { "fw_skeleton_add_display", l_fw_skeleton_add_display },
    { "fw_skeleton_key_move", l_fw_skeleton_key_move },
    { "fw_skeleton_key_turn", l_fw_skeleton_key_turn },
    { "fw_skeleton_key_scale", l_fw_skeleton_key_scale },
    { "fw_skeleton_key_display", l_fw_skeleton_key_display },
    { "fw_skeleton_add_event", l_fw_skeleton_add_event },
    { "fw_skeleton_set_length", l_fw_skeleton_set_length },
    { "fw_skeleton_play", l_fw_skeleton_play },
    { "fw_skeleton_set_mix", l_fw_skeleton_set_mix },
    { "fw_skeleton_set_speed", l_fw_skeleton_set_speed },
    { "fw_skeleton_update", l_fw_skeleton_update },
    { "fw_skeleton_animation", l_fw_skeleton_animation },
    { "fw_skeleton_time", l_fw_skeleton_time },
    { "fw_skeleton_finished", l_fw_skeleton_finished },
    { "fw_skeleton_poll_event", l_fw_skeleton_poll_event },
    { "fw_skeleton_animation_count", l_fw_skeleton_animation_count },
    { "fw_skeleton_animation_name", l_fw_skeleton_animation_name },
    { "fw_skeleton_animation_length", l_fw_skeleton_animation_length },
    { "fw_skeleton_draw", l_fw_skeleton_draw },
    { "fw_skeleton_set_color", l_fw_skeleton_set_color },
    { "fw_skeleton_draw_bones", l_fw_skeleton_draw_bones },
    { "fw_skeleton_bone_offset", l_fw_skeleton_bone_offset },
    { "fw_skeleton_set_display", l_fw_skeleton_set_display },
    { "fw_skeleton_bone_x", l_fw_skeleton_bone_x },
    { "fw_skeleton_bone_y", l_fw_skeleton_bone_y },
    { "fw_skeleton_bone_rotation", l_fw_skeleton_bone_rotation },
    { "fw_skeleton_bone_count", l_fw_skeleton_bone_count },
    { "fw_skeleton_part_count", l_fw_skeleton_part_count },
    { "fw_video_load", l_fw_video_load },
    { "fw_video_free", l_fw_video_free },
    { "fw_video_play", l_fw_video_play },
    { "fw_video_pause", l_fw_video_pause },
    { "fw_video_stop", l_fw_video_stop },
    { "fw_video_seek", l_fw_video_seek },
    { "fw_video_set_loop", l_fw_video_set_loop },
    { "fw_video_set_volume", l_fw_video_set_volume },
    { "fw_video_update", l_fw_video_update },
    { "fw_video_draw", l_fw_video_draw },
    { "fw_video_draw_fit", l_fw_video_draw_fit },
    { "fw_video_texture", l_fw_video_texture },
    { "fw_video_playing", l_fw_video_playing },
    { "fw_video_finished", l_fw_video_finished },
    { "fw_video_time", l_fw_video_time },
    { "fw_video_duration", l_fw_video_duration },
    { "fw_video_fps", l_fw_video_fps },
    { "fw_video_width", l_fw_video_width },
    { "fw_video_height", l_fw_video_height },
    { "fw_video_frame", l_fw_video_frame },
    { "fw_video_has_audio", l_fw_video_has_audio },
    { "fw_mods_scan", l_fw_mods_scan },
    { "fw_mod_count", l_fw_mod_count },
    { "fw_mod_id", l_fw_mod_id },
    { "fw_mod_title", l_fw_mod_title },
    { "fw_mod_info", l_fw_mod_info },
    { "fw_mod_is_pack", l_fw_mod_is_pack },
    { "fw_mod_enabled", l_fw_mod_enabled },
    { "fw_mod_set_enabled", l_fw_mod_set_enabled },
    { "fw_mod_move", l_fw_mod_move },
    { "fw_mod_find", l_fw_mod_find },
    { "fw_mods_apply", l_fw_mods_apply },
    { "fw_mods_save_order", l_fw_mods_save_order },
    { "fw_mods_load_order", l_fw_mods_load_order },
    { "fw_snapshot_save", l_fw_snapshot_save },
    { "fw_snapshot_compare", l_fw_snapshot_compare },
    { "fw_snapshot_diff_x", l_fw_snapshot_diff_x },
    { "fw_snapshot_diff_y", l_fw_snapshot_diff_y },
    { "fw_snapshot_diff_w", l_fw_snapshot_diff_w },
    { "fw_snapshot_diff_h", l_fw_snapshot_diff_h },
    { "fw_snapshot_max_delta", l_fw_snapshot_max_delta },
    { "fw_rigid_set_gravity", l_fw_rigid_set_gravity },
    { "fw_rigid_set_iterations", l_fw_rigid_set_iterations },
    { "fw_rigid_set_paused", l_fw_rigid_set_paused },
    { "fw_rigid_clear", l_fw_rigid_clear },
    { "fw_rigid_count", l_fw_rigid_count },
    { "fw_rigid_add_tilemap", l_fw_rigid_add_tilemap },
    { "fw_rigid_box", l_fw_rigid_box },
    { "fw_rigid_circle", l_fw_rigid_circle },
    { "fw_rigid_polygon", l_fw_rigid_polygon },
    { "fw_rigid_free", l_fw_rigid_free },
    { "fw_rigid_is_valid", l_fw_rigid_is_valid },
    { "fw_rigid_x", l_fw_rigid_x },
    { "fw_rigid_y", l_fw_rigid_y },
    { "fw_rigid_angle", l_fw_rigid_angle },
    { "fw_rigid_set_position", l_fw_rigid_set_position },
    { "fw_rigid_set_angle", l_fw_rigid_set_angle },
    { "fw_rigid_vx", l_fw_rigid_vx },
    { "fw_rigid_vy", l_fw_rigid_vy },
    { "fw_rigid_spin", l_fw_rigid_spin },
    { "fw_rigid_set_velocity", l_fw_rigid_set_velocity },
    { "fw_rigid_set_spin", l_fw_rigid_set_spin },
    { "fw_rigid_apply_impulse", l_fw_rigid_apply_impulse },
    { "fw_rigid_apply_force", l_fw_rigid_apply_force },
    { "fw_rigid_apply_torque", l_fw_rigid_apply_torque },
    { "fw_rigid_set_friction", l_fw_rigid_set_friction },
    { "fw_rigid_set_bounce", l_fw_rigid_set_bounce },
    { "fw_rigid_set_damping", l_fw_rigid_set_damping },
    { "fw_rigid_set_gravity_scale", l_fw_rigid_set_gravity_scale },
    { "fw_rigid_set_fixed_rotation", l_fw_rigid_set_fixed_rotation },
    { "fw_rigid_set_layers", l_fw_rigid_set_layers },
    { "fw_rigid_mass", l_fw_rigid_mass },
    { "fw_rigid_shape", l_fw_rigid_shape },
    { "fw_rigid_radius", l_fw_rigid_radius },
    { "fw_rigid_point_count", l_fw_rigid_point_count },
    { "fw_rigid_point_x", l_fw_rigid_point_x },
    { "fw_rigid_point_y", l_fw_rigid_point_y },
    { "fw_rigid_touching", l_fw_rigid_touching },
    { "fw_rigid_contact_count", l_fw_rigid_contact_count },
    { "fw_rigid_hit_count", l_fw_rigid_hit_count },
    { "fw_rigid_hit_a", l_fw_rigid_hit_a },
    { "fw_rigid_hit_b", l_fw_rigid_hit_b },
    { "fw_rigid_hit_speed", l_fw_rigid_hit_speed },
    { "fw_rigid_hit_x", l_fw_rigid_hit_x },
    { "fw_rigid_hit_y", l_fw_rigid_hit_y },
    { "fw_rigid_at", l_fw_rigid_at },
    { "fw_rigid_raycast", l_fw_rigid_raycast },
    { "fw_rigid_ray_x", l_fw_rigid_ray_x },
    { "fw_rigid_ray_y", l_fw_rigid_ray_y },
    { "fw_rigid_ray_normal_x", l_fw_rigid_ray_normal_x },
    { "fw_rigid_ray_normal_y", l_fw_rigid_ray_normal_y },
    { "fw_rigid_ray_fraction", l_fw_rigid_ray_fraction },
    { "fw_joint_pin", l_fw_joint_pin },
    { "fw_joint_distance", l_fw_joint_distance },
    { "fw_joint_mouse", l_fw_joint_mouse },
    { "fw_joint_free", l_fw_joint_free },
    { "fw_joint_is_valid", l_fw_joint_is_valid },
    { "fw_joint_type", l_fw_joint_type },
    { "fw_joint_set_target", l_fw_joint_set_target },
    { "fw_joint_set_motor", l_fw_joint_set_motor },
    { "fw_joint_set_limits", l_fw_joint_set_limits },
    { "fw_joint_set_length", l_fw_joint_set_length },
    { "fw_joint_set_spring", l_fw_joint_set_spring },
    { "fw_joint_set_rope", l_fw_joint_set_rope },
    { "fw_joint_set_break_force", l_fw_joint_set_break_force },
    { "fw_joint_broken", l_fw_joint_broken },
    { "fw_joint_force", l_fw_joint_force },
    { "fw_joint_angle", l_fw_joint_angle },
    { "fw_joint_ax", l_fw_joint_ax },
    { "fw_joint_ay", l_fw_joint_ay },
    { "fw_joint_bx", l_fw_joint_bx },
    { "fw_joint_by", l_fw_joint_by },
    { "fw_rigid_draw", l_fw_rigid_draw },
    { "fw_joint_draw", l_fw_joint_draw },
    { "fw_rigid_draw_world", l_fw_rigid_draw_world },
    { "fw_effects_supported", l_fw_effects_supported },
    { "fw_effects_set", l_fw_effects_set },
    { "fw_effects_pulse", l_fw_effects_pulse },
    { "fw_effects_get", l_fw_effects_get },
    { "fw_effects_active", l_fw_effects_active },
    { "fw_effects_clear", l_fw_effects_clear },
    { "fw_effects_begin", l_fw_effects_begin },
    { "fw_effects_end", l_fw_effects_end },
    { "fw_link_host", l_fw_link_host },
    { "fw_link_connect", l_fw_link_connect },
    { "fw_link_close", l_fw_link_close },
    { "fw_link_is_host", l_fw_link_is_host },
    { "fw_link_is_connected", l_fw_link_is_connected },
    { "fw_link_me", l_fw_link_me },
    { "fw_link_poll", l_fw_link_poll },
    { "fw_link_event_peer", l_fw_link_event_peer },
    { "fw_link_event_text", l_fw_link_event_text },
    { "fw_link_event_address", l_fw_link_event_address },
    { "fw_link_send", l_fw_link_send },
    { "fw_link_broadcast", l_fw_link_broadcast },
    { "fw_link_kick", l_fw_link_kick },
    { "fw_link_peer_count", l_fw_link_peer_count },
    { "fw_link_peer", l_fw_link_peer },
    { "fw_link_ping", l_fw_link_ping },
    { "fw_link_discover", l_fw_link_discover },
    { "fw_link_simulate", l_fw_link_simulate },
    { "fw_replica_set_rate", l_fw_replica_set_rate },
    { "fw_replica_set_delay", l_fw_replica_set_delay },
    { "fw_replica_set", l_fw_replica_set },
    { "fw_replica_remove", l_fw_replica_remove },
    { "fw_replica_next_input", l_fw_replica_next_input },
    { "fw_replica_input_buttons", l_fw_replica_input_buttons },
    { "fw_replica_input_x", l_fw_replica_input_x },
    { "fw_replica_input_y", l_fw_replica_input_y },
    { "fw_replica_send_input", l_fw_replica_send_input },
    { "fw_replica_pending_count", l_fw_replica_pending_count },
    { "fw_replica_pending_buttons", l_fw_replica_pending_buttons },
    { "fw_replica_pending_x", l_fw_replica_pending_x },
    { "fw_replica_pending_y", l_fw_replica_pending_y },
    { "fw_replica_count", l_fw_replica_count },
    { "fw_replica_id", l_fw_replica_id },
    { "fw_replica_exists", l_fw_replica_exists },
    { "fw_replica_x", l_fw_replica_x },
    { "fw_replica_y", l_fw_replica_y },
    { "fw_replica_angle", l_fw_replica_angle },
    { "fw_replica_state", l_fw_replica_state },
    { "fw_replica_latest_x", l_fw_replica_latest_x },
    { "fw_replica_latest_y", l_fw_replica_latest_y },
    { "fw_replica_latest_angle", l_fw_replica_latest_angle },
    { "fw_lobby_set_name", l_fw_lobby_set_name },
    { "fw_lobby_set_ready", l_fw_lobby_set_ready },
    { "fw_lobby_count", l_fw_lobby_count },
    { "fw_lobby_player", l_fw_lobby_player },
    { "fw_lobby_name", l_fw_lobby_name },
    { "fw_lobby_is_ready", l_fw_lobby_is_ready },
    { "fw_lobby_all_ready", l_fw_lobby_all_ready },
    { "fw_lobby_start", l_fw_lobby_start },
    { "fw_lobby_started", l_fw_lobby_started },
    { "fw_lobby_start_text", l_fw_lobby_start_text },
    { "fw_fx_int", l_fw_fx_int },
    { "fw_fx_ratio", l_fw_fx_ratio },
    { "fw_fx_parse", l_fw_fx_parse },
    { "fw_fx_from_float", l_fw_fx_from_float },
    { "fw_fx_to_float", l_fw_fx_to_float },
    { "fw_fx_to_int", l_fw_fx_to_int },
    { "fw_fx_round", l_fw_fx_round },
    { "fw_fx_text", l_fw_fx_text },
    { "fw_fx_mul", l_fw_fx_mul },
    { "fw_fx_div", l_fw_fx_div },
    { "fw_fx_sqrt", l_fw_fx_sqrt },
    { "fw_fx_lerp", l_fw_fx_lerp },
    { "fw_fx_sin", l_fw_fx_sin },
    { "fw_fx_cos", l_fw_fx_cos },
    { "fw_fx_atan2", l_fw_fx_atan2 },
    { "fw_fx_angle_diff", l_fw_fx_angle_diff },
    { "fw_fx_length", l_fw_fx_length },
    { "fw_fx_distance", l_fw_fx_distance },
    { "fw_fx_signature", l_fw_fx_signature },
    { "fw_rich_set_icon", l_fw_rich_set_icon },
    { "fw_rich_set_color", l_fw_rich_set_color },
    { "fw_rich_draw", l_fw_rich_draw },
    { "fw_rich_draw_partial", l_fw_rich_draw_partial },
    { "fw_rich_width", l_fw_rich_width },
    { "fw_rich_height", l_fw_rich_height },
    { "fw_rich_length", l_fw_rich_length },
    { "fw_rich_plain", l_fw_rich_plain },
    { "fw_layout_screen", l_fw_layout_screen },
    { "fw_layout_set", l_fw_layout_set },
    { "fw_layout_anchor", l_fw_layout_anchor },
    { "fw_layout_cut_top", l_fw_layout_cut_top },
    { "fw_layout_cut_bottom", l_fw_layout_cut_bottom },
    { "fw_layout_cut_left", l_fw_layout_cut_left },
    { "fw_layout_cut_right", l_fw_layout_cut_right },
    { "fw_layout_inset", l_fw_layout_inset },
    { "fw_layout_rest", l_fw_layout_rest },
    { "fw_layout_grid", l_fw_layout_grid },
    { "fw_layout_use", l_fw_layout_use },
    { "fw_layout_push", l_fw_layout_push },
    { "fw_layout_pop", l_fw_layout_pop },
    { "fw_layout_x", l_fw_layout_x },
    { "fw_layout_y", l_fw_layout_y },
    { "fw_layout_w", l_fw_layout_w },
    { "fw_layout_h", l_fw_layout_h },
    { "fw_layout_hovered", l_fw_layout_hovered },
    { "fw_drag_source", l_fw_drag_source },
    { "fw_drag_over", l_fw_drag_over },
    { "fw_drag_drop", l_fw_drag_drop },
    { "fw_drag_missed", l_fw_drag_missed },
    { "fw_drag_active", l_fw_drag_active },
    { "fw_drag_kind", l_fw_drag_kind },
    { "fw_drag_value", l_fw_drag_value },
    { "fw_drag_x", l_fw_drag_x },
    { "fw_drag_y", l_fw_drag_y },
    { "fw_drag_from_x", l_fw_drag_from_x },
    { "fw_drag_from_y", l_fw_drag_from_y },
    { "fw_drag_cancel", l_fw_drag_cancel },
    { "fw_rng_create", l_fw_rng_create },
    { "fw_rng_free", l_fw_rng_free },
    { "fw_rng_seed", l_fw_rng_seed },
    { "fw_rng_state", l_fw_rng_state },
    { "fw_rng_int", l_fw_rng_int },
    { "fw_rng_float", l_fw_rng_float },
    { "fw_rng_pick", l_fw_rng_pick },
    { "fw_seed_text", l_fw_seed_text },
    { "fw_seed_mix", l_fw_seed_mix },
    { "fw_scatter", l_fw_scatter },
    { "fw_scatter_grid", l_fw_scatter_grid },
    { "fw_scatter_x", l_fw_scatter_x },
    { "fw_scatter_y", l_fw_scatter_y },
    { "fw_grid_biomes", l_fw_grid_biomes },
    { "fw_grid_synthesize", l_fw_grid_synthesize },
    { "fw_names_create", l_fw_names_create },
    { "fw_names_free", l_fw_names_free },
    { "fw_names_make", l_fw_names_make },
    { "fw_space_create", l_fw_space_create },
    { "fw_space_free", l_fw_space_free },
    { "fw_space_clear", l_fw_space_clear },
    { "fw_space_set", l_fw_space_set },
    { "fw_space_remove", l_fw_space_remove },
    { "fw_space_has", l_fw_space_has },
    { "fw_space_count", l_fw_space_count },
    { "fw_space_query_radius", l_fw_space_query_radius },
    { "fw_space_query_rect", l_fw_space_query_rect },
    { "fw_space_result", l_fw_space_result },
    { "fw_space_nearest", l_fw_space_nearest },
    { "fw_path_request", l_fw_path_request },
    { "fw_job_done", l_fw_job_done },
    { "fw_job_wait", l_fw_job_wait },
    { "fw_job_path_length", l_fw_job_path_length },
    { "fw_job_path_col", l_fw_job_path_col },
    { "fw_job_path_row", l_fw_job_path_row },
    { "fw_job_path_cost", l_fw_job_path_cost },
    { "fw_job_free", l_fw_job_free },
    { "fw_jobs_pending", l_fw_jobs_pending },
    { "fw_jobs_wait_all", l_fw_jobs_wait_all },
    { "fw_jobs_set_threads", l_fw_jobs_set_threads },
    { "fw_jobs_threads", l_fw_jobs_threads },
    { "fw_access_set_colorblind", l_fw_access_set_colorblind },
    { "fw_access_simulate_colorblind", l_fw_access_simulate_colorblind },
    { "fw_access_colorblind", l_fw_access_colorblind },
    { "fw_access_simulating", l_fw_access_simulating },
    { "fw_access_set_text_scale", l_fw_access_set_text_scale },
    { "fw_access_text_scale", l_fw_access_text_scale },
    { "fw_access_set_shake", l_fw_access_set_shake },
    { "fw_access_shake", l_fw_access_shake },
    { "fw_access_set_flashes", l_fw_access_set_flashes },
    { "fw_access_flashes", l_fw_access_flashes },
    { "fw_access_reset", l_fw_access_reset },
    { "fw_subtitle_show", l_fw_subtitle_show },
    { "fw_subtitle_clear", l_fw_subtitle_clear },
    { "fw_subtitles_set_enabled", l_fw_subtitles_set_enabled },
    { "fw_subtitles_enabled", l_fw_subtitles_enabled },
    { "fw_sound_set_caption", l_fw_sound_set_caption },
    { "fw_subtitles_set_captions", l_fw_subtitles_set_captions },
    { "fw_subtitles_captions", l_fw_subtitles_captions },
    { "fw_subtitles_set_font", l_fw_subtitles_set_font },
    { "fw_subtitles_set_colors", l_fw_subtitles_set_colors },
    { "fw_subtitles_set_margin", l_fw_subtitles_set_margin },
    { "fw_subtitles_draw", l_fw_subtitles_draw },
    { "fw_subtitles_count", l_fw_subtitles_count },
    { "fw_subtitles_line", l_fw_subtitles_line },
    { "fw_score_add_layer", l_fw_score_add_layer },
    { "fw_score_add_sound", l_fw_score_add_sound },
    { "fw_score_clear", l_fw_score_clear },
    { "fw_score_layer_count", l_fw_score_layer_count },
    { "fw_score_play", l_fw_score_play },
    { "fw_score_stop", l_fw_score_stop },
    { "fw_score_pause", l_fw_score_pause },
    { "fw_score_playing", l_fw_score_playing },
    { "fw_score_set_layer", l_fw_score_set_layer },
    { "fw_score_set_layer_on_bar", l_fw_score_set_layer_on_bar },
    { "fw_score_layer", l_fw_score_layer },
    { "fw_score_layer_range", l_fw_score_layer_range },
    { "fw_score_set_intensity", l_fw_score_set_intensity },
    { "fw_score_intensity", l_fw_score_intensity },
    { "fw_score_set_tempo", l_fw_score_set_tempo },
    { "fw_score_position", l_fw_score_position },
    { "fw_score_on_beat", l_fw_score_on_beat },
    { "fw_score_on_bar", l_fw_score_on_bar },
    { "fw_score_beat_in_bar", l_fw_score_beat_in_bar },
    { "fw_score_beats", l_fw_score_beats },
    { "fw_score_stinger", l_fw_score_stinger },
    { "fw_rollback_start", l_fw_rollback_start },
    { "fw_rollback_stop", l_fw_rollback_stop },
    { "fw_rollback_running", l_fw_rollback_running },
    { "fw_rollback_players", l_fw_rollback_players },
    { "fw_rollback_me", l_fw_rollback_me },
    { "fw_rollback_set_rate", l_fw_rollback_set_rate },
    { "fw_rollback_set_lag", l_fw_rollback_set_lag },
    { "fw_rollback_set_input", l_fw_rollback_set_input },
    { "fw_rollback_next_frame", l_fw_rollback_next_frame },
    { "fw_rollback_frame", l_fw_rollback_frame },
    { "fw_rollback_input", l_fw_rollback_input },
    { "fw_rollback_input_guessed", l_fw_rollback_input_guessed },
    { "fw_rollback_resimulating", l_fw_rollback_resimulating },
    { "fw_rollback_set", l_fw_rollback_set },
    { "fw_rollback_get", l_fw_rollback_get },
    { "fw_rollback_random", l_fw_rollback_random },
    { "fw_rollback_rollbacks", l_fw_rollback_rollbacks },
    { "fw_rollback_last_depth", l_fw_rollback_last_depth },
    { "fw_rollback_confirmed_frame", l_fw_rollback_confirmed_frame },
    { "fw_rollback_waiting", l_fw_rollback_waiting },
    { "fw_rollback_desync_frame", l_fw_rollback_desync_frame },
    { "fw_rollback_player_left", l_fw_rollback_player_left },
    { "fw_input_device", l_fw_input_device },
    { "fw_input_device_changed", l_fw_input_device_changed },
    { "fw_input_last_pad", l_fw_input_last_pad },
    { "fw_pad_style", l_fw_pad_style },
    { "fw_prompt_set_device", l_fw_prompt_set_device },
    { "fw_prompt_set_pad_style", l_fw_prompt_set_pad_style },
    { "fw_prompt_device", l_fw_prompt_device },
    { "fw_prompt_pad_style", l_fw_prompt_pad_style },
    { "fw_prompt_set_font", l_fw_prompt_set_font },
    { "fw_prompt_label", l_fw_prompt_label },
    { "fw_prompt_draw", l_fw_prompt_draw },
    { "fw_prompt_draw_key", l_fw_prompt_draw_key },
    { "fw_prompt_draw_pad_button", l_fw_prompt_draw_pad_button },
    { "fw_prompt_text", l_fw_prompt_text },
    { "fw_prompt_text_width", l_fw_prompt_text_width },
    { "fw_speech_available", l_fw_speech_available },
    { "fw_speech_set_enabled", l_fw_speech_set_enabled },
    { "fw_speech_enabled", l_fw_speech_enabled },
    { "fw_speech_set_auto", l_fw_speech_set_auto },
    { "fw_speech_auto", l_fw_speech_auto },
    { "fw_speech_say", l_fw_speech_say },
    { "fw_speech_say_now", l_fw_speech_say_now },
    { "fw_speech_stop", l_fw_speech_stop },
    { "fw_speech_speaking", l_fw_speech_speaking },
    { "fw_speech_last", l_fw_speech_last },
    { "fw_speech_set_rate", l_fw_speech_set_rate },
    { "fw_speech_set_volume", l_fw_speech_set_volume },
    { "fw_speech_voice_count", l_fw_speech_voice_count },
    { "fw_speech_voice_name", l_fw_speech_voice_name },
    { "fw_speech_voice_language", l_fw_speech_voice_language },
    { "fw_speech_set_voice", l_fw_speech_set_voice },
    { "fw_speech_set_language", l_fw_speech_set_language },
    { "fw_speech_voice", l_fw_speech_voice },
    { "fw_blackbox_start", l_fw_blackbox_start },
    { "fw_blackbox_stop", l_fw_blackbox_stop },
    { "fw_blackbox_running", l_fw_blackbox_running },
    { "fw_blackbox_set_folder", l_fw_blackbox_set_folder },
    { "fw_blackbox_folder", l_fw_blackbox_folder },
    { "fw_blackbox_set_hang_seconds", l_fw_blackbox_set_hang_seconds },
    { "fw_blackbox_note", l_fw_blackbox_note },
    { "fw_blackbox_report", l_fw_blackbox_report },
    { "fw_blackbox_pending", l_fw_blackbox_pending },
    { "fw_blackbox_pending_text", l_fw_blackbox_pending_text },
    { "fw_blackbox_dismiss", l_fw_blackbox_dismiss },
    { "fw_console_set_key", l_fw_console_set_key },
    { "fw_console_set_open", l_fw_console_set_open },
    { "fw_console_is_open", l_fw_console_is_open },
    { "fw_console_print", l_fw_console_print },
    { "fw_console_clear", l_fw_console_clear },
    { "fw_console_line_count", l_fw_console_line_count },
    { "fw_console_line", l_fw_console_line },
    { "fw_console_run", l_fw_console_run },
    { "fw_console_add_command", l_fw_console_add_command },
    { "fw_console_next", l_fw_console_next },
    { "fw_console_command", l_fw_console_command },
    { "fw_console_arg_count", l_fw_console_arg_count },
    { "fw_console_arg", l_fw_console_arg },
    { "fw_console_arg_number", l_fw_console_arg_number },
    { "fw_cvar_add", l_fw_cvar_add },
    { "fw_cvar_add_text", l_fw_cvar_add_text },
    { "fw_cvar_get", l_fw_cvar_get },
    { "fw_cvar_get_text", l_fw_cvar_get_text },
    { "fw_cvar_set", l_fw_cvar_set },
    { "fw_cvar_set_text", l_fw_cvar_set_text },
    { "fw_cvar_changed", l_fw_cvar_changed },
    { "fw_cvar_reset", l_fw_cvar_reset },
    { "fw_cvar_set_file", l_fw_cvar_set_file },
    { "fw_rewind_start", l_fw_rewind_start },
    { "fw_rewind_stop", l_fw_rewind_stop },
    { "fw_rewind_running", l_fw_rewind_running },
    { "fw_rewind_clear", l_fw_rewind_clear },
    { "fw_rewind_set", l_fw_rewind_set },
    { "fw_rewind_get", l_fw_rewind_get },
    { "fw_rewind_record", l_fw_rewind_record },
    { "fw_rewind_back", l_fw_rewind_back },
    { "fw_rewind_forward", l_fw_rewind_forward },
    { "fw_rewind_at_end", l_fw_rewind_at_end },
    { "fw_rewind_peek", l_fw_rewind_peek },
    { "fw_rewind_count", l_fw_rewind_count },
    { "fw_rewind_position", l_fw_rewind_position },
    { "fw_rewind_seconds", l_fw_rewind_seconds },
    { "fw_wake_create", l_fw_wake_create },
    { "fw_wake_free", l_fw_wake_free },
    { "fw_wake_set_distances", l_fw_wake_set_distances },
    { "fw_wake_set_interval", l_fw_wake_set_interval },
    { "fw_wake_set", l_fw_wake_set },
    { "fw_wake_remove", l_fw_wake_remove },
    { "fw_wake_clear", l_fw_wake_clear },
    { "fw_wake_set_always", l_fw_wake_set_always },
    { "fw_wake_alert", l_fw_wake_alert },
    { "fw_wake_add_focus", l_fw_wake_add_focus },
    { "fw_wake_update", l_fw_wake_update },
    { "fw_wake_thinks", l_fw_wake_thinks },
    { "fw_wake_dt", l_fw_wake_dt },
    { "fw_wake_level", l_fw_wake_level },
    { "fw_wake_changed", l_fw_wake_changed },
    { "fw_wake_count", l_fw_wake_count },
    { "fw_wake_draw_debug", l_fw_wake_draw_debug },
    { "fw_stance_create", l_fw_stance_create },
    { "fw_stance_free", l_fw_stance_free },
    { "fw_stance_set_terrain", l_fw_stance_set_terrain },
    { "fw_stance_terrain", l_fw_stance_terrain },
    { "fw_stance_set_ease", l_fw_stance_set_ease },
    { "fw_stance_ease", l_fw_stance_ease },
    { "fw_stance_ease_at", l_fw_stance_ease_at },
    { "fw_stance_set_cover", l_fw_stance_set_cover },
    { "fw_stance_set_speed", l_fw_stance_set_speed },
    { "fw_stance_set_stamina", l_fw_stance_set_stamina },
    { "fw_stance_set_allowed", l_fw_stance_set_allowed },
    { "fw_stance_speed", l_fw_stance_speed },
    { "fw_stance_stamina", l_fw_stance_stamina },
    { "fw_stance_allowed", l_fw_stance_allowed },
    { "fw_stance_allows", l_fw_stance_allows },
    { "fw_stance_set_max_load", l_fw_stance_set_max_load },
    { "fw_stance_max_load", l_fw_stance_max_load },
    { "fw_stance_set_load_effect", l_fw_stance_set_load_effect },
    { "fw_stance_load_level", l_fw_stance_load_level },
    { "fw_stance_can_carry", l_fw_stance_can_carry },
    { "fw_stance_speed_loaded", l_fw_stance_speed_loaded },
    { "fw_stance_stamina_loaded", l_fw_stance_stamina_loaded },
    { "fw_stance_at", l_fw_stance_at },
    { "fw_stance_covered", l_fw_stance_covered },
    { "fw_matter_create", l_fw_matter_create },
    { "fw_matter_free", l_fw_matter_free },
    { "fw_matter_add_nature", l_fw_matter_add_nature },
    { "fw_matter_load", l_fw_matter_load },
    { "fw_matter_clear", l_fw_matter_clear },
    { "fw_matter_set_property", l_fw_matter_set_property },
    { "fw_matter_property", l_fw_matter_property },
    { "fw_matter_add_rule", l_fw_matter_add_rule },
    { "fw_matter_add_block", l_fw_matter_add_block },
    { "fw_matter_add_change", l_fw_matter_add_change },
    { "fw_matter_set_fade", l_fw_matter_set_fade },
    { "fw_matter_thing", l_fw_matter_thing },
    { "fw_matter_remove", l_fw_matter_remove },
    { "fw_matter_material", l_fw_matter_material },
    { "fw_matter_expose", l_fw_matter_expose },
    { "fw_matter_hit", l_fw_matter_hit },
    { "fw_matter_update", l_fw_matter_update },
    { "fw_matter_state", l_fw_matter_state },
    { "fw_matter_set_state", l_fw_matter_set_state },
    { "fw_matter_rose", l_fw_matter_rose },
    { "fw_matter_fell", l_fw_matter_fell },
    { "fw_matter_value", l_fw_matter_value },
    { "fw_matter_expose_all", l_fw_matter_expose_all },
    { "fw_matter_strike", l_fw_matter_strike },
    { "fw_matter_add_stat_effect", l_fw_matter_add_stat_effect },
    { "fw_matter_apply_stats", l_fw_matter_apply_stats },
    { "fw_matter_set_cell", l_fw_matter_set_cell },
    { "fw_matter_attach", l_fw_matter_attach },
    { "fw_matter_cell", l_fw_matter_cell },
    { "fw_matter_add_spread", l_fw_matter_add_spread },
    { "fw_matter_set_wind", l_fw_matter_set_wind },
    { "fw_matter_add_transform", l_fw_matter_add_transform },
    { "fw_matter_hit_connected", l_fw_matter_hit_connected },
    { "fw_item_set_value", l_fw_item_set_value },
    { "fw_item_value", l_fw_item_value },
    { "fw_shop_create", l_fw_shop_create },
    { "fw_shop_free", l_fw_shop_free },
    { "fw_shop_stock", l_fw_shop_stock },
    { "fw_shop_set_rates", l_fw_shop_set_rates },
    { "fw_shop_set_discount", l_fw_shop_set_discount },
    { "fw_shop_set_buys", l_fw_shop_set_buys },
    { "fw_shop_add", l_fw_shop_add },
    { "fw_shop_remove", l_fw_shop_remove },
    { "fw_shop_clear", l_fw_shop_clear },
    { "fw_shop_price", l_fw_shop_price },
    { "fw_shop_offer", l_fw_shop_offer },
    { "fw_shop_is_buyback", l_fw_shop_is_buyback },
    { "fw_shop_buy", l_fw_shop_buy },
    { "fw_shop_sell", l_fw_shop_sell },
    { "fw_shop_to_data", l_fw_shop_to_data },
    { "fw_shop_from_data", l_fw_shop_from_data },
    { "fw_net_host", l_fw_net_host },
    { "fw_net_connect", l_fw_net_connect },
    { "fw_net_close", l_fw_net_close },
    { "fw_net_is_host", l_fw_net_is_host },
    { "fw_net_is_connected", l_fw_net_is_connected },
    { "fw_net_poll", l_fw_net_poll },
    { "fw_net_event_peer", l_fw_net_event_peer },
    { "fw_net_event_text", l_fw_net_event_text },
    { "fw_net_send", l_fw_net_send },
    { "fw_net_broadcast", l_fw_net_broadcast },
    { "fw_net_kick", l_fw_net_kick },
    { "fw_net_peer_count", l_fw_net_peer_count },
    { "fw_net_peer", l_fw_net_peer },
    { "fw_profile_begin", l_fw_profile_begin },
    { "fw_profile_end", l_fw_profile_end },
    { "fw_profile_ms", l_fw_profile_ms },
    { "fw_profile_max_ms", l_fw_profile_max_ms },
    { NULL, NULL },
};

static const struct { const char *name; lua_Integer value; } k_consts[] = {
    { "FW_FALSE", 0 },
    { "FW_TRUE", 1 },
    { "FW_NONE", 0 },
    { "FW_VERSION_MAJOR", 0 },
    { "FW_VERSION_MINOR", 1 },
    { "FW_VERSION_PATCH", 0 },
    { "FW_INIT_DEFAULT", 0x0000u },
    { "FW_INIT_RESIZABLE", 0x0001u },
    { "FW_INIT_FULLSCREEN", 0x0002u },
    { "FW_INIT_BORDERLESS", 0x0004u },
    { "FW_INIT_NO_VSYNC", 0x0008u },
    { "FW_INIT_NO_AUDIO", 0x0010u },
    { "FW_INIT_HIGH_DPI", 0x0020u },
    { "FW_INIT_HEADLESS", 0x0040u },
    { "FW_INIT_SHADERS", 0x0080u },
    { "FW_INIT_BLACKBOX", 0x0100u },
    { "FW_LOG_DEBUG", 0 },
    { "FW_LOG_INFO", 1 },
    { "FW_LOG_WARN", 2 },
    { "FW_LOG_ERROR", 3 },
    { "FW_SCALE_STRETCH", 0 },
    { "FW_SCALE_LETTERBOX", 1 },
    { "FW_SCALE_INTEGER", 2 },
    { "FW_SCALE_OVERSCAN", 3 },
    { "FW_SCALE_PIXEL", 4 },
    { "FW_BLACK", 0x000000FFu },
    { "FW_WHITE", 0xFFFFFFFFu },
    { "FW_GRAY", 0x808080FFu },
    { "FW_RED", 0xE63946FFu },
    { "FW_GREEN", 0x2A9D8FFFu },
    { "FW_BLUE", 0x457B9DFFu },
    { "FW_YELLOW", 0xF4D35EFFu },
    { "FW_ORANGE", 0xF4A261FFu },
    { "FW_PURPLE", 0x7B2CBFFFu },
    { "FW_TRANSPARENT", 0x00000000u },
    { "FW_BLEND_NONE", 0 },
    { "FW_BLEND_ALPHA", 1 },
    { "FW_BLEND_ADD", 2 },
    { "FW_BLEND_MUL", 3 },
    { "FW_FLIP_NONE", 0 },
    { "FW_FLIP_H", 1 },
    { "FW_FLIP_V", 2 },
    { "FW_FILTER_NEAREST", 0 },
    { "FW_FILTER_LINEAR", 1 },
    { "FW_KEY_UNKNOWN", 0 },
    { "FW_KEY_A", 4 },
    { "FW_KEY_B", 5 },
    { "FW_KEY_C", 6 },
    { "FW_KEY_D", 7 },
    { "FW_KEY_E", 8 },
    { "FW_KEY_F", 9 },
    { "FW_KEY_G", 10 },
    { "FW_KEY_H", 11 },
    { "FW_KEY_I", 12 },
    { "FW_KEY_J", 13 },
    { "FW_KEY_K", 14 },
    { "FW_KEY_L", 15 },
    { "FW_KEY_M", 16 },
    { "FW_KEY_N", 17 },
    { "FW_KEY_O", 18 },
    { "FW_KEY_P", 19 },
    { "FW_KEY_Q", 20 },
    { "FW_KEY_R", 21 },
    { "FW_KEY_S", 22 },
    { "FW_KEY_T", 23 },
    { "FW_KEY_U", 24 },
    { "FW_KEY_V", 25 },
    { "FW_KEY_W", 26 },
    { "FW_KEY_X", 27 },
    { "FW_KEY_Y", 28 },
    { "FW_KEY_Z", 29 },
    { "FW_KEY_1", 30 },
    { "FW_KEY_2", 31 },
    { "FW_KEY_3", 32 },
    { "FW_KEY_4", 33 },
    { "FW_KEY_5", 34 },
    { "FW_KEY_6", 35 },
    { "FW_KEY_7", 36 },
    { "FW_KEY_8", 37 },
    { "FW_KEY_9", 38 },
    { "FW_KEY_0", 39 },
    { "FW_KEY_ENTER", 40 },
    { "FW_KEY_ESCAPE", 41 },
    { "FW_KEY_BACKSPACE", 42 },
    { "FW_KEY_TAB", 43 },
    { "FW_KEY_SPACE", 44 },
    { "FW_KEY_MINUS", 45 },
    { "FW_KEY_EQUALS", 46 },
    { "FW_KEY_LEFTBRACKET", 47 },
    { "FW_KEY_RIGHTBRACKET", 48 },
    { "FW_KEY_BACKSLASH", 49 },
    { "FW_KEY_SEMICOLON", 51 },
    { "FW_KEY_APOSTROPHE", 52 },
    { "FW_KEY_GRAVE", 53 },
    { "FW_KEY_COMMA", 54 },
    { "FW_KEY_PERIOD", 55 },
    { "FW_KEY_SLASH", 56 },
    { "FW_KEY_CAPSLOCK", 57 },
    { "FW_KEY_F1", 58 },
    { "FW_KEY_F2", 59 },
    { "FW_KEY_F3", 60 },
    { "FW_KEY_F4", 61 },
    { "FW_KEY_F5", 62 },
    { "FW_KEY_F6", 63 },
    { "FW_KEY_F7", 64 },
    { "FW_KEY_F8", 65 },
    { "FW_KEY_F9", 66 },
    { "FW_KEY_F10", 67 },
    { "FW_KEY_F11", 68 },
    { "FW_KEY_F12", 69 },
    { "FW_KEY_INSERT", 73 },
    { "FW_KEY_HOME", 74 },
    { "FW_KEY_PAGEUP", 75 },
    { "FW_KEY_DELETE", 76 },
    { "FW_KEY_END", 77 },
    { "FW_KEY_PAGEDOWN", 78 },
    { "FW_KEY_RIGHT", 79 },
    { "FW_KEY_LEFT", 80 },
    { "FW_KEY_DOWN", 81 },
    { "FW_KEY_UP", 82 },
    { "FW_KEY_KP_DIVIDE", 84 },
    { "FW_KEY_KP_MULTIPLY", 85 },
    { "FW_KEY_KP_MINUS", 86 },
    { "FW_KEY_KP_PLUS", 87 },
    { "FW_KEY_KP_ENTER", 88 },
    { "FW_KEY_KP_1", 89 },
    { "FW_KEY_KP_2", 90 },
    { "FW_KEY_KP_3", 91 },
    { "FW_KEY_KP_4", 92 },
    { "FW_KEY_KP_5", 93 },
    { "FW_KEY_KP_6", 94 },
    { "FW_KEY_KP_7", 95 },
    { "FW_KEY_KP_8", 96 },
    { "FW_KEY_KP_9", 97 },
    { "FW_KEY_KP_0", 98 },
    { "FW_KEY_LCTRL", 224 },
    { "FW_KEY_LSHIFT", 225 },
    { "FW_KEY_LALT", 226 },
    { "FW_KEY_RCTRL", 228 },
    { "FW_KEY_RSHIFT", 229 },
    { "FW_KEY_RALT", 230 },
    { "FW_KEY_COUNT", 512 },
    { "FW_MOUSE_LEFT", 1 },
    { "FW_MOUSE_MIDDLE", 2 },
    { "FW_MOUSE_RIGHT", 3 },
    { "FW_MOUSE_X1", 4 },
    { "FW_MOUSE_X2", 5 },
    { "FW_PAD_A", 0 },
    { "FW_PAD_B", 1 },
    { "FW_PAD_X", 2 },
    { "FW_PAD_Y", 3 },
    { "FW_PAD_BACK", 4 },
    { "FW_PAD_GUIDE", 5 },
    { "FW_PAD_START", 6 },
    { "FW_PAD_LSTICK", 7 },
    { "FW_PAD_RSTICK", 8 },
    { "FW_PAD_LSHOULDER", 9 },
    { "FW_PAD_RSHOULDER", 10 },
    { "FW_PAD_DPAD_UP", 11 },
    { "FW_PAD_DPAD_DOWN", 12 },
    { "FW_PAD_DPAD_LEFT", 13 },
    { "FW_PAD_DPAD_RIGHT", 14 },
    { "FW_AXIS_LEFT_X", 0 },
    { "FW_AXIS_LEFT_Y", 1 },
    { "FW_AXIS_RIGHT_X", 2 },
    { "FW_AXIS_RIGHT_Y", 3 },
    { "FW_AXIS_TRIGGER_L", 4 },
    { "FW_AXIS_TRIGGER_R", 5 },
    { "FW_AUDIO_SFX", 0 },
    { "FW_AUDIO_MUSIC", 1 },
    { "FW_AUDIO_UI", 2 },
    { "FW_AUDIO_VOICE", 3 },
    { "FW_AUDIO_GROUPS", 8 },
    { "FW_ALIGN_LEFT", 0 },
    { "FW_ALIGN_CENTER", 1 },
    { "FW_ALIGN_RIGHT", 2 },
    { "FW_ALIGN_START", 3 },
    { "FW_ALIGN_END", 4 },
    { "FW_TEXT_AUTO", 0 },
    { "FW_TEXT_LTR", 1 },
    { "FW_TEXT_RTL", 2 },
    { "FW_GRID_SQUARE", 0 },
    { "FW_GRID_HEX", 1 },
    { "FW_GRID_ISO", 2 },
    { "FW_PARTICLES_BASIC", 0 },
    { "FW_PARTICLES_EXPLOSION", 1 },
    { "FW_PARTICLES_SMOKE", 2 },
    { "FW_PARTICLES_FIRE", 3 },
    { "FW_PARTICLES_SPARKLE", 4 },
    { "FW_PARTICLES_SNOW", 5 },
    { "FW_EASE_LINEAR", 0 },
    { "FW_EASE_IN_QUAD", 1 },
    { "FW_EASE_OUT_QUAD", 2 },
    { "FW_EASE_IN_OUT_QUAD", 3 },
    { "FW_EASE_IN_CUBIC", 4 },
    { "FW_EASE_OUT_CUBIC", 5 },
    { "FW_EASE_IN_OUT_CUBIC", 6 },
    { "FW_EASE_IN_OUT_SINE", 7 },
    { "FW_EASE_OUT_BACK", 8 },
    { "FW_EASE_OUT_ELASTIC", 9 },
    { "FW_EASE_OUT_BOUNCE", 10 },
    { "FW_EASE_COUNT", 11 },
    { "FW_TWEEN_ONCE", 0 },
    { "FW_TWEEN_LOOP", 1 },
    { "FW_TWEEN_PINGPONG", 2 },
    { "FW_TILE_NORMAL", 0 },
    { "FW_TILE_SOLID", 1 },
    { "FW_TILE_ONEWAY", 2 },
    { "FW_TILE_SLOPE_UP", 3 },
    { "FW_TILE_SLOPE_DOWN", 4 },
    { "FW_TILE_SLOPE_UP_LOW", 5 },
    { "FW_TILE_SLOPE_UP_HIGH", 6 },
    { "FW_TILE_SLOPE_DOWN_HIGH", 7 },
    { "FW_TILE_SLOPE_DOWN_LOW", 8 },
    { "FW_TILE_LADDER", 9 },
    { "FW_TILE_EMPTY", 10 },
    { "FW_SOLID_NONE", 0 },
    { "FW_SOLID_FULL", 1 },
    { "FW_SOLID_TOP", 2 },
    { "FW_DIR_EAST", 0 },
    { "FW_DIR_SOUTHEAST", 1 },
    { "FW_DIR_SOUTH", 2 },
    { "FW_DIR_SOUTHWEST", 3 },
    { "FW_DIR_WEST", 4 },
    { "FW_DIR_NORTHWEST", 5 },
    { "FW_DIR_NORTH", 6 },
    { "FW_DIR_NORTHEAST", 7 },
    { "FW_UI_COLOR_PANEL", 0 },
    { "FW_UI_COLOR_TEXT", 1 },
    { "FW_UI_COLOR_WIDGET", 2 },
    { "FW_UI_COLOR_HOVER", 3 },
    { "FW_UI_COLOR_ACCENT", 4 },
    { "FW_UI_COLOR_FOCUS", 5 },
    { "FW_UI_COLOR_COUNT", 6 },
    { "FW_UI_IMAGE_PANEL", 0 },
    { "FW_UI_IMAGE_WIDGET", 1 },
    { "FW_UI_IMAGE_HOVER", 2 },
    { "FW_UI_IMAGE_COUNT", 3 },
    { "FW_DATA_NONE", 0 },
    { "FW_DATA_NULL", 1 },
    { "FW_DATA_BOOL", 2 },
    { "FW_DATA_NUMBER", 3 },
    { "FW_DATA_TEXT", 4 },
    { "FW_DATA_LIST", 5 },
    { "FW_DATA_OBJECT", 6 },
    { "FW_FOG_HIDDEN", 0 },
    { "FW_FOG_SEEN", 1 },
    { "FW_FOG_VISIBLE", 2 },
    { "FW_INV_NOTHING", 0 },
    { "FW_INV_PICKED", 1 },
    { "FW_INV_PLACED", 2 },
    { "FW_INV_SWAPPED", 3 },
    { "FW_INV_REJECTED", 4 },
    { "FW_PHASE_NONE", 0 },
    { "FW_PHASE_WINDUP", 1 },
    { "FW_PHASE_ACTIVE", 2 },
    { "FW_PHASE_RECOVERY", 3 },
    { "FW_PHASE_STAGGER", 4 },
    { "FW_MOVE_ATTACK", 0 },
    { "FW_MOVE_DODGE", 1 },
    { "FW_MOVE_PARRY", 2 },
    { "FW_MOVE_JUMP", 3 },
    { "FW_MOVE_CAST", 4 },
    { "FW_MOVE_MAX", 64 },
    { "FW_RES_STAMINA", 0 },
    { "FW_RES_MANA", 1 },
    { "FW_RES_POISE", 2 },
    { "FW_RES_COUNT", 3 },
    { "FW_HIT_NONE", 0 },
    { "FW_HIT_DODGED", 1 },
    { "FW_HIT_PARRIED", 2 },
    { "FW_HIT_BLOCKED", 3 },
    { "FW_HIT_TAKEN", 4 },
    { "FW_HIT_STAGGERED", 5 },
    { "FW_HIT_KILLED", 6 },
    { "FW_QUEST_NONE", 0 },
    { "FW_QUEST_ACTIVE", 1 },
    { "FW_QUEST_READY", 2 },
    { "FW_QUEST_DONE", 3 },
    { "FW_QUEST_FAILED", 4 },
    { "FW_AUTOTILE_EDGES", 0 },
    { "FW_AUTOTILE_BLOB", 1 },
    { "FW_TILESET_ALL", 0 },
    { "FW_TILESET_FLOOR", 1 },
    { "FW_TILESET_RAISED", 2 },
    { "FW_AMBIENCE_MAX_ZONES", 32 },
    { "FW_MAX_VIEWS", 4 },
    { "FW_SHADER_FORMAT_SPIRV", 0x1u },
    { "FW_SHADER_FORMAT_DXIL", 0x2u },
    { "FW_SHADER_FORMAT_MSL", 0x4u },
    { "FW_SHADER_PARAMS", 12 },
    { "FW_LOAD_TEXTURE", 0 },
    { "FW_LOAD_SOUND", 1 },
    { "FW_LOAD_MUSIC", 2 },
    { "FW_LOAD_DATA", 3 },
    { "FW_LOAD_LANG", 4 },
    { "FW_LOAD_FONT", 5 },
    { "FW_LOAD_STEP", 6 },
    { "FW_CHUNK_NONE", 0 },
    { "FW_CHUNK_GENERATE", 1 },
    { "FW_CHUNK_LOADED", 2 },
    { "FW_CHUNK_UNLOADED", 3 },
    { "FW_LOCKSTEP_MAX_PLAYERS", 16 },
    { "FW_EDITOR_PENCIL", 0 },
    { "FW_EDITOR_RECT", 1 },
    { "FW_EDITOR_FILL", 2 },
    { "FW_RIGID_SHAPE_CIRCLE", 0 },
    { "FW_RIGID_SHAPE_POLYGON", 1 },
    { "FW_JOINT_TYPE_PIN", 0 },
    { "FW_JOINT_TYPE_DISTANCE", 1 },
    { "FW_JOINT_TYPE_MOUSE", 2 },
    { "FW_EFFECT_DESATURATE", 0 },
    { "FW_EFFECT_ABERRATION", 1 },
    { "FW_EFFECT_WAVE", 2 },
    { "FW_EFFECT_BLOOD", 3 },
    { "FW_EFFECT_PIXELATE", 4 },
    { "FW_EFFECT_DARKEN", 5 },
    { "FW_EFFECT_COUNT", 6 },
    { "FW_LINK_NONE", 0 },
    { "FW_LINK_CONNECTED", 1 },
    { "FW_LINK_DISCONNECTED", 2 },
    { "FW_LINK_MESSAGE", 3 },
    { "FW_LINK_FOUND", 4 },
    { "FW_LINK_FAST", 0 },
    { "FW_LINK_RELIABLE", 1 },
    { "FW_LINK_SERVER", 1 },
    { "FW_LINK_MAX_MESSAGE", 1000 },
    { "FW_FX_ONE", 65536 },
    { "FW_FX_HALF", 32768 },
    { "FW_ANCHOR_TOP_LEFT", 0 },
    { "FW_ANCHOR_TOP", 1 },
    { "FW_ANCHOR_TOP_RIGHT", 2 },
    { "FW_ANCHOR_LEFT", 3 },
    { "FW_ANCHOR_CENTER", 4 },
    { "FW_ANCHOR_RIGHT", 5 },
    { "FW_ANCHOR_BOTTOM_LEFT", 6 },
    { "FW_ANCHOR_BOTTOM", 7 },
    { "FW_ANCHOR_BOTTOM_RIGHT", 8 },
    { "FW_COLORBLIND_NONE", 0 },
    { "FW_COLORBLIND_PROTAN", 1 },
    { "FW_COLORBLIND_DEUTAN", 2 },
    { "FW_COLORBLIND_TRITAN", 3 },
    { "FW_ROLLBACK_MAX_PLAYERS", 4 },
    { "FW_ROLLBACK_MAX_AHEAD", 8 },
    { "FW_DEVICE_AUTO", -1 },
    { "FW_DEVICE_KEYBOARD", 0 },
    { "FW_DEVICE_PAD", 1 },
    { "FW_PAD_STYLE_AUTO", -1 },
    { "FW_PAD_STYLE_GENERIC", 0 },
    { "FW_PAD_STYLE_XBOX", 1 },
    { "FW_PAD_STYLE_PLAYSTATION", 2 },
    { "FW_PAD_STYLE_NINTENDO", 3 },
    { "FW_SPEECH_UI", 1 },
    { "FW_SPEECH_SUBTITLES", 2 },
    { "FW_SPEECH_DIALOG", 4 },
    { "FW_SPEECH_ALL", 7 },
    { "FW_WAKE_ASLEEP", 0 },
    { "FW_WAKE_DROWSY", 1 },
    { "FW_WAKE_AWAKE", 2 },
    { "FW_STANCE_STAND", 0 },
    { "FW_STANCE_CROUCH", 1 },
    { "FW_STANCE_SWIM", 2 },
    { "FW_STANCE_CLIMB", 3 },
    { "FW_STANCE_COUNT", 4 },
    { "FW_CAN_ONE_HAND", 1 },
    { "FW_CAN_TWO_HANDS", 2 },
    { "FW_CAN_BOW", 4 },
    { "FW_CAN_CAST", 8 },
    { "FW_CAN_BLOCK", 16 },
    { "FW_CAN_ROLL", 32 },
    { "FW_CAN_USER", 256 },
    { "FW_LOAD_EASY", 0 },
    { "FW_LOAD_STRAIN", 1 },
    { "FW_LOAD_TOO_MUCH", 2 },
    { "FW_STRIKE_CUT", 0 },
    { "FW_STRIKE_BLUNT", 1 },
    { "FW_STRIKE_PIERCE", 2 },
    { "FW_NET_NONE", 0 },
    { "FW_NET_CONNECTED", 1 },
    { "FW_NET_DISCONNECTED", 2 },
    { "FW_NET_MESSAGE", 3 },
    { "FW_NET_SERVER", 1 },
    { "FW_NET_MAX_MESSAGE", 65536 },
};

void fw__script_open_api(lua_State *L)
{
    lua_pushglobaltable(L);
    luaL_setfuncs(L, k_funcs, 0);
    for (size_t i = 0; i < sizeof k_consts / sizeof k_consts[0]; i++) {
        lua_pushinteger(L, k_consts[i].value);
        lua_setfield(L, -2, k_consts[i].name);
    }
    lua_pop(L, 1);
}
