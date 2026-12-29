"""fw - binding Python (ctypes). GENERADO por tools/gen_bindings.py: no editar."""
import ctypes, os, sys

def _load():
    here = os.path.dirname(os.path.abspath(__file__))
    name = {'win32': 'fw.dll', 'darwin': 'libfw.dylib'}.get(sys.platform, 'libfw.so')
    candidates = [os.environ.get('FW_LIB', ''), os.path.join(here, name), os.path.join(os.getcwd(), name),
                  os.path.join(here, '..', '..', 'build', name)]
    # Juego distribuido: fw.dll y sus DLL estan al lado de este archivo y alcanza.
    # Desarrollo: las dependencias (SDL3_image -> libpng...) estan en MSYS2;
    # desde Python 3.8 no se buscan en el PATH, hay que agregarlas.
    if sys.platform == 'win32' and not os.path.isfile(os.path.join(here, name)):
        for d in [os.environ.get('FW_DLL_PATH', ''), r'C:\msys64\ucrt64\bin']:
            if d and os.path.isdir(d):
                os.add_dll_directory(d)
    for c in candidates:
        if c and os.path.isfile(c):
            return ctypes.CDLL(os.path.abspath(c))
    raise OSError('No se encontro %s. Compilar con cmake o definir FW_LIB.' % name)

_lib = _load()

def _s(v):  # str -> bytes UTF-8 para const char*
    return v.encode('utf-8') if isinstance(v, str) else v

# ---- Constantes ----
# fw_types.h
FW_FALSE = 0
FW_TRUE = 1
FW_NONE = 0
# fw_core.h
FW_VERSION_MAJOR = 0
FW_VERSION_MINOR = 1
FW_VERSION_PATCH = 0
FW_INIT_DEFAULT = 0x0000
FW_INIT_RESIZABLE = 0x0001
FW_INIT_FULLSCREEN = 0x0002
FW_INIT_BORDERLESS = 0x0004
FW_INIT_NO_VSYNC = 0x0008
FW_INIT_NO_AUDIO = 0x0010
FW_INIT_HIGH_DPI = 0x0020
FW_INIT_HEADLESS = 0x0040
FW_INIT_SHADERS = 0x0080
FW_INIT_BLACKBOX = 0x0100
FW_LOG_DEBUG = 0
FW_LOG_INFO = 1
FW_LOG_WARN = 2
FW_LOG_ERROR = 3
# fw_window.h
FW_SCALE_STRETCH = 0
FW_SCALE_LETTERBOX = 1
FW_SCALE_INTEGER = 2
FW_SCALE_OVERSCAN = 3
FW_SCALE_PIXEL = 4
# fw_graphics.h
FW_BLACK = 0x000000FF
FW_WHITE = 0xFFFFFFFF
FW_GRAY = 0x808080FF
FW_RED = 0xE63946FF
FW_GREEN = 0x2A9D8FFF
FW_BLUE = 0x457B9DFF
FW_YELLOW = 0xF4D35EFF
FW_ORANGE = 0xF4A261FF
FW_PURPLE = 0x7B2CBFFF
FW_TRANSPARENT = 0x00000000
FW_BLEND_NONE = 0
FW_BLEND_ALPHA = 1
FW_BLEND_ADD = 2
FW_BLEND_MUL = 3
# fw_texture.h
FW_FLIP_NONE = 0
FW_FLIP_H = 1
FW_FLIP_V = 2
FW_FILTER_NEAREST = 0
FW_FILTER_LINEAR = 1
# fw_input.h
FW_KEY_UNKNOWN = 0
FW_KEY_A = 4
FW_KEY_B = 5
FW_KEY_C = 6
FW_KEY_D = 7
FW_KEY_E = 8
FW_KEY_F = 9
FW_KEY_G = 10
FW_KEY_H = 11
FW_KEY_I = 12
FW_KEY_J = 13
FW_KEY_K = 14
FW_KEY_L = 15
FW_KEY_M = 16
FW_KEY_N = 17
FW_KEY_O = 18
FW_KEY_P = 19
FW_KEY_Q = 20
FW_KEY_R = 21
FW_KEY_S = 22
FW_KEY_T = 23
FW_KEY_U = 24
FW_KEY_V = 25
FW_KEY_W = 26
FW_KEY_X = 27
FW_KEY_Y = 28
FW_KEY_Z = 29
FW_KEY_1 = 30
FW_KEY_2 = 31
FW_KEY_3 = 32
FW_KEY_4 = 33
FW_KEY_5 = 34
FW_KEY_6 = 35
FW_KEY_7 = 36
FW_KEY_8 = 37
FW_KEY_9 = 38
FW_KEY_0 = 39
FW_KEY_ENTER = 40
FW_KEY_ESCAPE = 41
FW_KEY_BACKSPACE = 42
FW_KEY_TAB = 43
FW_KEY_SPACE = 44
FW_KEY_MINUS = 45
FW_KEY_EQUALS = 46
FW_KEY_LEFTBRACKET = 47
FW_KEY_RIGHTBRACKET = 48
FW_KEY_BACKSLASH = 49
FW_KEY_SEMICOLON = 51
FW_KEY_APOSTROPHE = 52
FW_KEY_GRAVE = 53
FW_KEY_COMMA = 54
FW_KEY_PERIOD = 55
FW_KEY_SLASH = 56
FW_KEY_CAPSLOCK = 57
FW_KEY_F1 = 58
FW_KEY_F2 = 59
FW_KEY_F3 = 60
FW_KEY_F4 = 61
FW_KEY_F5 = 62
FW_KEY_F6 = 63
FW_KEY_F7 = 64
FW_KEY_F8 = 65
FW_KEY_F9 = 66
FW_KEY_F10 = 67
FW_KEY_F11 = 68
FW_KEY_F12 = 69
FW_KEY_INSERT = 73
FW_KEY_HOME = 74
FW_KEY_PAGEUP = 75
FW_KEY_DELETE = 76
FW_KEY_END = 77
FW_KEY_PAGEDOWN = 78
FW_KEY_RIGHT = 79
FW_KEY_LEFT = 80
FW_KEY_DOWN = 81
FW_KEY_UP = 82
FW_KEY_KP_DIVIDE = 84
FW_KEY_KP_MULTIPLY = 85
FW_KEY_KP_MINUS = 86
FW_KEY_KP_PLUS = 87
FW_KEY_KP_ENTER = 88
FW_KEY_KP_1 = 89
FW_KEY_KP_2 = 90
FW_KEY_KP_3 = 91
FW_KEY_KP_4 = 92
FW_KEY_KP_5 = 93
FW_KEY_KP_6 = 94
FW_KEY_KP_7 = 95
FW_KEY_KP_8 = 96
FW_KEY_KP_9 = 97
FW_KEY_KP_0 = 98
FW_KEY_LCTRL = 224
FW_KEY_LSHIFT = 225
FW_KEY_LALT = 226
FW_KEY_RCTRL = 228
FW_KEY_RSHIFT = 229
FW_KEY_RALT = 230
FW_KEY_COUNT = 512
FW_MOUSE_LEFT = 1
FW_MOUSE_MIDDLE = 2
FW_MOUSE_RIGHT = 3
FW_MOUSE_X1 = 4
FW_MOUSE_X2 = 5
FW_PAD_A = 0
FW_PAD_B = 1
FW_PAD_X = 2
FW_PAD_Y = 3
FW_PAD_BACK = 4
FW_PAD_GUIDE = 5
FW_PAD_START = 6
FW_PAD_LSTICK = 7
FW_PAD_RSTICK = 8
FW_PAD_LSHOULDER = 9
FW_PAD_RSHOULDER = 10
FW_PAD_DPAD_UP = 11
FW_PAD_DPAD_DOWN = 12
FW_PAD_DPAD_LEFT = 13
FW_PAD_DPAD_RIGHT = 14
FW_AXIS_LEFT_X = 0
FW_AXIS_LEFT_Y = 1
FW_AXIS_RIGHT_X = 2
FW_AXIS_RIGHT_Y = 3
FW_AXIS_TRIGGER_L = 4
FW_AXIS_TRIGGER_R = 5
# fw_audio.h
FW_AUDIO_SFX = 0
FW_AUDIO_MUSIC = 1
FW_AUDIO_UI = 2
FW_AUDIO_VOICE = 3
FW_AUDIO_GROUPS = 8
# fw_text.h
FW_ALIGN_LEFT = 0
FW_ALIGN_CENTER = 1
FW_ALIGN_RIGHT = 2
FW_ALIGN_START = 3
FW_ALIGN_END = 4
FW_TEXT_AUTO = 0
FW_TEXT_LTR = 1
FW_TEXT_RTL = 2
# fw_grid.h
FW_GRID_SQUARE = 0
FW_GRID_HEX = 1
FW_GRID_ISO = 2
# fw_particles.h
FW_PARTICLES_BASIC = 0
FW_PARTICLES_EXPLOSION = 1
FW_PARTICLES_SMOKE = 2
FW_PARTICLES_FIRE = 3
FW_PARTICLES_SPARKLE = 4
FW_PARTICLES_SNOW = 5
# fw_tween.h
FW_EASE_LINEAR = 0
FW_EASE_IN_QUAD = 1
FW_EASE_OUT_QUAD = 2
FW_EASE_IN_OUT_QUAD = 3
FW_EASE_IN_CUBIC = 4
FW_EASE_OUT_CUBIC = 5
FW_EASE_IN_OUT_CUBIC = 6
FW_EASE_IN_OUT_SINE = 7
FW_EASE_OUT_BACK = 8
FW_EASE_OUT_ELASTIC = 9
FW_EASE_OUT_BOUNCE = 10
FW_EASE_COUNT = 11
FW_TWEEN_ONCE = 0
FW_TWEEN_LOOP = 1
FW_TWEEN_PINGPONG = 2
# fw_tilemap.h
FW_TILE_NORMAL = 0
FW_TILE_SOLID = 1
FW_TILE_ONEWAY = 2
FW_TILE_SLOPE_UP = 3
FW_TILE_SLOPE_DOWN = 4
FW_TILE_SLOPE_UP_LOW = 5
FW_TILE_SLOPE_UP_HIGH = 6
FW_TILE_SLOPE_DOWN_HIGH = 7
FW_TILE_SLOPE_DOWN_LOW = 8
FW_TILE_LADDER = 9
FW_TILE_EMPTY = 10
# fw_collision.h
FW_SOLID_NONE = 0
FW_SOLID_FULL = 1
FW_SOLID_TOP = 2
# fw_anim.h
FW_DIR_EAST = 0
FW_DIR_SOUTHEAST = 1
FW_DIR_SOUTH = 2
FW_DIR_SOUTHWEST = 3
FW_DIR_WEST = 4
FW_DIR_NORTHWEST = 5
FW_DIR_NORTH = 6
FW_DIR_NORTHEAST = 7
# fw_ui.h
FW_UI_COLOR_PANEL = 0
FW_UI_COLOR_TEXT = 1
FW_UI_COLOR_WIDGET = 2
FW_UI_COLOR_HOVER = 3
FW_UI_COLOR_ACCENT = 4
FW_UI_COLOR_FOCUS = 5
FW_UI_COLOR_COUNT = 6
FW_UI_IMAGE_PANEL = 0
FW_UI_IMAGE_WIDGET = 1
FW_UI_IMAGE_HOVER = 2
FW_UI_IMAGE_COUNT = 3
# fw_data.h
FW_DATA_NONE = 0
FW_DATA_NULL = 1
FW_DATA_BOOL = 2
FW_DATA_NUMBER = 3
FW_DATA_TEXT = 4
FW_DATA_LIST = 5
FW_DATA_OBJECT = 6
# fw_fog.h
FW_FOG_HIDDEN = 0
FW_FOG_SEEN = 1
FW_FOG_VISIBLE = 2
# fw_inventory.h
FW_INV_NOTHING = 0
FW_INV_PICKED = 1
FW_INV_PLACED = 2
FW_INV_SWAPPED = 3
FW_INV_REJECTED = 4
# fw_combat.h
FW_PHASE_NONE = 0
FW_PHASE_WINDUP = 1
FW_PHASE_ACTIVE = 2
FW_PHASE_RECOVERY = 3
FW_PHASE_STAGGER = 4
FW_MOVE_ATTACK = 0
FW_MOVE_DODGE = 1
FW_MOVE_PARRY = 2
FW_MOVE_JUMP = 3
FW_MOVE_CAST = 4
FW_MOVE_MAX = 64
FW_RES_STAMINA = 0
FW_RES_MANA = 1
FW_RES_POISE = 2
FW_RES_COUNT = 3
FW_HIT_NONE = 0
FW_HIT_DODGED = 1
FW_HIT_PARRIED = 2
FW_HIT_BLOCKED = 3
FW_HIT_TAKEN = 4
FW_HIT_STAGGERED = 5
FW_HIT_KILLED = 6
# fw_quest.h
FW_QUEST_NONE = 0
FW_QUEST_ACTIVE = 1
FW_QUEST_READY = 2
FW_QUEST_DONE = 3
FW_QUEST_FAILED = 4
# fw_tileset.h
FW_AUTOTILE_EDGES = 0
FW_AUTOTILE_BLOB = 1
FW_TILESET_ALL = 0
FW_TILESET_FLOOR = 1
FW_TILESET_RAISED = 2
# fw_ambience.h
FW_AMBIENCE_MAX_ZONES = 32
# fw_view.h
FW_MAX_VIEWS = 4
# fw_shader.h
FW_SHADER_FORMAT_SPIRV = 0x1
FW_SHADER_FORMAT_DXIL = 0x2
FW_SHADER_FORMAT_MSL = 0x4
FW_SHADER_PARAMS = 12
# fw_loader.h
FW_LOAD_TEXTURE = 0
FW_LOAD_SOUND = 1
FW_LOAD_MUSIC = 2
FW_LOAD_DATA = 3
FW_LOAD_LANG = 4
FW_LOAD_FONT = 5
FW_LOAD_STEP = 6
# fw_chunks.h
FW_CHUNK_NONE = 0
FW_CHUNK_GENERATE = 1
FW_CHUNK_LOADED = 2
FW_CHUNK_UNLOADED = 3
# fw_lockstep.h
FW_LOCKSTEP_MAX_PLAYERS = 16
# fw_editor.h
FW_EDITOR_PENCIL = 0
FW_EDITOR_RECT = 1
FW_EDITOR_FILL = 2
# fw_rigid.h
FW_RIGID_SHAPE_CIRCLE = 0
FW_RIGID_SHAPE_POLYGON = 1
FW_JOINT_TYPE_PIN = 0
FW_JOINT_TYPE_DISTANCE = 1
FW_JOINT_TYPE_MOUSE = 2
# fw_effects.h
FW_EFFECT_DESATURATE = 0
FW_EFFECT_ABERRATION = 1
FW_EFFECT_WAVE = 2
FW_EFFECT_BLOOD = 3
FW_EFFECT_PIXELATE = 4
FW_EFFECT_DARKEN = 5
FW_EFFECT_COUNT = 6
# fw_link.h
FW_LINK_NONE = 0
FW_LINK_CONNECTED = 1
FW_LINK_DISCONNECTED = 2
FW_LINK_MESSAGE = 3
FW_LINK_FOUND = 4
FW_LINK_FAST = 0
FW_LINK_RELIABLE = 1
FW_LINK_SERVER = 1
FW_LINK_MAX_MESSAGE = 1000
# fw_fixed.h
FW_FX_ONE = 65536
FW_FX_HALF = 32768
# fw_layout.h
FW_ANCHOR_TOP_LEFT = 0
FW_ANCHOR_TOP = 1
FW_ANCHOR_TOP_RIGHT = 2
FW_ANCHOR_LEFT = 3
FW_ANCHOR_CENTER = 4
FW_ANCHOR_RIGHT = 5
FW_ANCHOR_BOTTOM_LEFT = 6
FW_ANCHOR_BOTTOM = 7
FW_ANCHOR_BOTTOM_RIGHT = 8
# fw_access.h
FW_COLORBLIND_NONE = 0
FW_COLORBLIND_PROTAN = 1
FW_COLORBLIND_DEUTAN = 2
FW_COLORBLIND_TRITAN = 3
# fw_rollback.h
FW_ROLLBACK_MAX_PLAYERS = 4
FW_ROLLBACK_MAX_AHEAD = 8
# fw_prompt.h
FW_DEVICE_AUTO = -1
FW_DEVICE_KEYBOARD = 0
FW_DEVICE_PAD = 1
FW_PAD_STYLE_AUTO = -1
FW_PAD_STYLE_GENERIC = 0
FW_PAD_STYLE_XBOX = 1
FW_PAD_STYLE_PLAYSTATION = 2
FW_PAD_STYLE_NINTENDO = 3
# fw_speech.h
FW_SPEECH_UI = 1
FW_SPEECH_SUBTITLES = 2
FW_SPEECH_DIALOG = 4
FW_SPEECH_ALL = 7
# fw_wake.h
FW_WAKE_ASLEEP = 0
FW_WAKE_DROWSY = 1
FW_WAKE_AWAKE = 2
# fw_stance.h
FW_STANCE_STAND = 0
FW_STANCE_CROUCH = 1
FW_STANCE_SWIM = 2
FW_STANCE_CLIMB = 3
FW_STANCE_COUNT = 4
FW_CAN_ONE_HAND = 1
FW_CAN_TWO_HANDS = 2
FW_CAN_BOW = 4
FW_CAN_CAST = 8
FW_CAN_BLOCK = 16
FW_CAN_ROLL = 32
FW_CAN_USER = 256
FW_LOAD_EASY = 0
FW_LOAD_STRAIN = 1
FW_LOAD_TOO_MUCH = 2
# fw_matter.h
FW_STRIKE_CUT = 0
FW_STRIKE_BLUNT = 1
FW_STRIKE_PIERCE = 2
# fw_net.h
FW_NET_NONE = 0
FW_NET_CONNECTED = 1
FW_NET_DISCONNECTED = 2
FW_NET_MESSAGE = 3
FW_NET_SERVER = 1
FW_NET_MAX_MESSAGE = 65536

# ---- Funciones ----
# fw_core.h
_lib.fw_init.argtypes = [ctypes.c_char_p, ctypes.c_int32, ctypes.c_int32, ctypes.c_uint32]
_lib.fw_init.restype = ctypes.c_int32
def fw_init(title, width, height, flags): return _lib.fw_init(_s(title), width, height, flags)
_lib.fw_shutdown.argtypes = []
_lib.fw_shutdown.restype = None
def fw_shutdown(): return _lib.fw_shutdown()
_lib.fw_is_initialized.argtypes = []
_lib.fw_is_initialized.restype = ctypes.c_int32
def fw_is_initialized(): return _lib.fw_is_initialized()
_lib.fw_frame.argtypes = []
_lib.fw_frame.restype = ctypes.c_int32
def fw_frame(): return _lib.fw_frame()
_lib.fw_quit.argtypes = []
_lib.fw_quit.restype = None
def fw_quit(): return _lib.fw_quit()
_lib.fw_last_error.argtypes = []
_lib.fw_last_error.restype = ctypes.c_char_p
def fw_last_error(): return (_lib.fw_last_error() or b'').decode('utf-8')
_lib.fw_clear_error.argtypes = []
_lib.fw_clear_error.restype = None
def fw_clear_error(): return _lib.fw_clear_error()
_lib.fw_log.argtypes = [ctypes.c_int32, ctypes.c_char_p]
_lib.fw_log.restype = None
def fw_log(level, message): return _lib.fw_log(level, _s(message))
_lib.fw_set_log_level.argtypes = [ctypes.c_int32]
_lib.fw_set_log_level.restype = None
def fw_set_log_level(min_level): return _lib.fw_set_log_level(min_level)
_lib.fw_version.argtypes = []
_lib.fw_version.restype = ctypes.c_char_p
def fw_version(): return (_lib.fw_version() or b'').decode('utf-8')
_lib.fw_backend_name.argtypes = []
_lib.fw_backend_name.restype = ctypes.c_char_p
def fw_backend_name(): return (_lib.fw_backend_name() or b'').decode('utf-8')
# fw_window.h
_lib.fw_window_set_title.argtypes = [ctypes.c_char_p]
_lib.fw_window_set_title.restype = None
def fw_window_set_title(title): return _lib.fw_window_set_title(_s(title))
_lib.fw_window_set_size.argtypes = [ctypes.c_int32, ctypes.c_int32]
_lib.fw_window_set_size.restype = None
def fw_window_set_size(width, height): return _lib.fw_window_set_size(width, height)
_lib.fw_window_width.argtypes = []
_lib.fw_window_width.restype = ctypes.c_int32
def fw_window_width(): return _lib.fw_window_width()
_lib.fw_window_height.argtypes = []
_lib.fw_window_height.restype = ctypes.c_int32
def fw_window_height(): return _lib.fw_window_height()
_lib.fw_window_set_fullscreen.argtypes = [ctypes.c_int32]
_lib.fw_window_set_fullscreen.restype = None
def fw_window_set_fullscreen(on): return _lib.fw_window_set_fullscreen(on)
_lib.fw_window_is_fullscreen.argtypes = []
_lib.fw_window_is_fullscreen.restype = ctypes.c_int32
def fw_window_is_fullscreen(): return _lib.fw_window_is_fullscreen()
_lib.fw_window_has_focus.argtypes = []
_lib.fw_window_has_focus.restype = ctypes.c_int32
def fw_window_has_focus(): return _lib.fw_window_has_focus()
_lib.fw_window_was_resized.argtypes = []
_lib.fw_window_was_resized.restype = ctypes.c_int32
def fw_window_was_resized(): return _lib.fw_window_was_resized()
_lib.fw_window_set_icon.argtypes = [ctypes.c_char_p]
_lib.fw_window_set_icon.restype = None
def fw_window_set_icon(image_path): return _lib.fw_window_set_icon(_s(image_path))
_lib.fw_window_display_width.argtypes = []
_lib.fw_window_display_width.restype = ctypes.c_int32
def fw_window_display_width(): return _lib.fw_window_display_width()
_lib.fw_window_display_height.argtypes = []
_lib.fw_window_display_height.restype = ctypes.c_int32
def fw_window_display_height(): return _lib.fw_window_display_height()
_lib.fw_set_logical_size.argtypes = [ctypes.c_int32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_set_logical_size.restype = None
def fw_set_logical_size(width, height, scale_mode): return _lib.fw_set_logical_size(width, height, scale_mode)
_lib.fw_screen_width.argtypes = []
_lib.fw_screen_width.restype = ctypes.c_int32
def fw_screen_width(): return _lib.fw_screen_width()
_lib.fw_screen_height.argtypes = []
_lib.fw_screen_height.restype = ctypes.c_int32
def fw_screen_height(): return _lib.fw_screen_height()
_lib.fw_set_pixel_detail.argtypes = [ctypes.c_int32]
_lib.fw_set_pixel_detail.restype = None
def fw_set_pixel_detail(pixels): return _lib.fw_set_pixel_detail(pixels)
_lib.fw_pixel_detail.argtypes = []
_lib.fw_pixel_detail.restype = ctypes.c_int32
def fw_pixel_detail(): return _lib.fw_pixel_detail()
_lib.fw_cursor_show.argtypes = [ctypes.c_int32]
_lib.fw_cursor_show.restype = None
def fw_cursor_show(visible): return _lib.fw_cursor_show(visible)
# fw_graphics.h
_lib.fw_rgba.argtypes = [ctypes.c_int32, ctypes.c_int32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_rgba.restype = ctypes.c_uint32
def fw_rgba(r, g, b, a): return _lib.fw_rgba(r, g, b, a)
_lib.fw_rgb.argtypes = [ctypes.c_int32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_rgb.restype = ctypes.c_uint32
def fw_rgb(r, g, b): return _lib.fw_rgb(r, g, b)
_lib.fw_hsv.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_hsv.restype = ctypes.c_uint32
def fw_hsv(h, s, v, a): return _lib.fw_hsv(h, s, v, a)
_lib.fw_color_lerp.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_float]
_lib.fw_color_lerp.restype = ctypes.c_uint32
def fw_color_lerp(from_, to, t): return _lib.fw_color_lerp(from_, to, t)
_lib.fw_set_clear_color.argtypes = [ctypes.c_uint32]
_lib.fw_set_clear_color.restype = None
def fw_set_clear_color(color): return _lib.fw_set_clear_color(color)
_lib.fw_clear.argtypes = [ctypes.c_uint32]
_lib.fw_clear.restype = None
def fw_clear(color): return _lib.fw_clear(color)
_lib.fw_set_blend_mode.argtypes = [ctypes.c_int32]
_lib.fw_set_blend_mode.restype = None
def fw_set_blend_mode(mode): return _lib.fw_set_blend_mode(mode)
_lib.fw_save_screenshot.argtypes = [ctypes.c_char_p]
_lib.fw_save_screenshot.restype = ctypes.c_int32
def fw_save_screenshot(bmp_path): return _lib.fw_save_screenshot(_s(bmp_path))
_lib.fw_draw_pixel.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_uint32]
_lib.fw_draw_pixel.restype = None
def fw_draw_pixel(x, y, color): return _lib.fw_draw_pixel(x, y, color)
_lib.fw_draw_line.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_uint32]
_lib.fw_draw_line.restype = None
def fw_draw_line(x1, y1, x2, y2, color): return _lib.fw_draw_line(x1, y1, x2, y2, color)
_lib.fw_draw_rect.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_uint32]
_lib.fw_draw_rect.restype = None
def fw_draw_rect(x, y, w, h, color): return _lib.fw_draw_rect(x, y, w, h, color)
_lib.fw_fill_rect.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_uint32]
_lib.fw_fill_rect.restype = None
def fw_fill_rect(x, y, w, h, color): return _lib.fw_fill_rect(x, y, w, h, color)
_lib.fw_draw_circle.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_uint32]
_lib.fw_draw_circle.restype = None
def fw_draw_circle(cx, cy, radius, color): return _lib.fw_draw_circle(cx, cy, radius, color)
_lib.fw_fill_circle.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_uint32]
_lib.fw_fill_circle.restype = None
def fw_fill_circle(cx, cy, radius, color): return _lib.fw_fill_circle(cx, cy, radius, color)
_lib.fw_fill_triangle.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_uint32]
_lib.fw_fill_triangle.restype = None
def fw_fill_triangle(x1, y1, x2, y2, x3, y3, color): return _lib.fw_fill_triangle(x1, y1, x2, y2, x3, y3, color)
_lib.fw_camera_set.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_camera_set.restype = None
def fw_camera_set(x, y, zoom, rotation_deg): return _lib.fw_camera_set(x, y, zoom, rotation_deg)
_lib.fw_camera_reset.argtypes = []
_lib.fw_camera_reset.restype = None
def fw_camera_reset(): return _lib.fw_camera_reset()
_lib.fw_screen_to_world_x.argtypes = [ctypes.c_float, ctypes.c_float]
_lib.fw_screen_to_world_x.restype = ctypes.c_float
def fw_screen_to_world_x(sx, sy): return _lib.fw_screen_to_world_x(sx, sy)
_lib.fw_screen_to_world_y.argtypes = [ctypes.c_float, ctypes.c_float]
_lib.fw_screen_to_world_y.restype = ctypes.c_float
def fw_screen_to_world_y(sx, sy): return _lib.fw_screen_to_world_y(sx, sy)
_lib.fw_clip_set.argtypes = [ctypes.c_int32, ctypes.c_int32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_clip_set.restype = None
def fw_clip_set(x, y, w, h): return _lib.fw_clip_set(x, y, w, h)
_lib.fw_clip_reset.argtypes = []
_lib.fw_clip_reset.restype = None
def fw_clip_reset(): return _lib.fw_clip_reset()
# fw_texture.h
_lib.fw_texture_load.argtypes = [ctypes.c_char_p]
_lib.fw_texture_load.restype = ctypes.c_uint32
def fw_texture_load(path): return _lib.fw_texture_load(_s(path))
_lib.fw_texture_load_memory.argtypes = [ctypes.c_void_p, ctypes.c_int32]
_lib.fw_texture_load_memory.restype = ctypes.c_uint32
def fw_texture_load_memory(data, size): return _lib.fw_texture_load_memory(data, size)
_lib.fw_texture_create.argtypes = [ctypes.c_int32, ctypes.c_int32]
_lib.fw_texture_create.restype = ctypes.c_uint32
def fw_texture_create(width, height): return _lib.fw_texture_create(width, height)
_lib.fw_texture_from_pixels.argtypes = [ctypes.c_int32, ctypes.c_int32, ctypes.c_void_p]
_lib.fw_texture_from_pixels.restype = ctypes.c_uint32
def fw_texture_from_pixels(width, height, pixels): return _lib.fw_texture_from_pixels(width, height, pixels)
_lib.fw_texture_update.argtypes = [ctypes.c_uint32, ctypes.c_void_p]
_lib.fw_texture_update.restype = None
def fw_texture_update(tex, pixels): return _lib.fw_texture_update(tex, pixels)
_lib.fw_texture_free.argtypes = [ctypes.c_uint32]
_lib.fw_texture_free.restype = None
def fw_texture_free(tex): return _lib.fw_texture_free(tex)
_lib.fw_texture_is_valid.argtypes = [ctypes.c_uint32]
_lib.fw_texture_is_valid.restype = ctypes.c_int32
def fw_texture_is_valid(tex): return _lib.fw_texture_is_valid(tex)
_lib.fw_texture_width.argtypes = [ctypes.c_uint32]
_lib.fw_texture_width.restype = ctypes.c_int32
def fw_texture_width(tex): return _lib.fw_texture_width(tex)
_lib.fw_texture_height.argtypes = [ctypes.c_uint32]
_lib.fw_texture_height.restype = ctypes.c_int32
def fw_texture_height(tex): return _lib.fw_texture_height(tex)
_lib.fw_texture_set_filter.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_texture_set_filter.restype = None
def fw_texture_set_filter(tex, filter): return _lib.fw_texture_set_filter(tex, filter)
_lib.fw_draw_texture.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_draw_texture.restype = None
def fw_draw_texture(tex, x, y): return _lib.fw_draw_texture(tex, x, y)
_lib.fw_draw_texture_ex.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_int32, ctypes.c_uint32]
_lib.fw_draw_texture_ex.restype = None
def fw_draw_texture_ex(tex, src_x, src_y, src_w, src_h, dst_x, dst_y, dst_w, dst_h, origin_x, origin_y, rotation_deg, flip, tint): return _lib.fw_draw_texture_ex(tex, src_x, src_y, src_w, src_h, dst_x, dst_y, dst_w, dst_h, origin_x, origin_y, rotation_deg, flip, tint)
_lib.fw_draw_frame.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32, ctypes.c_int32, ctypes.c_float, ctypes.c_float, ctypes.c_int32]
_lib.fw_draw_frame.restype = None
def fw_draw_frame(sheet, frame_w, frame_h, frame, x, y, flip): return _lib.fw_draw_frame(sheet, frame_w, frame_h, frame, x, y, flip)
_lib.fw_draw_nine_slice.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_uint32]
_lib.fw_draw_nine_slice.restype = None
def fw_draw_nine_slice(tex, src_x, src_y, src_w, src_h, border, x, y, w, h, tint): return _lib.fw_draw_nine_slice(tex, src_x, src_y, src_w, src_h, border, x, y, w, h, tint)
_lib.fw_target_set.argtypes = [ctypes.c_uint32]
_lib.fw_target_set.restype = None
def fw_target_set(tex): return _lib.fw_target_set(tex)
# fw_input.h
_lib.fw_is_key_down.argtypes = [ctypes.c_int32]
_lib.fw_is_key_down.restype = ctypes.c_int32
def fw_is_key_down(key): return _lib.fw_is_key_down(key)
_lib.fw_was_key_pressed.argtypes = [ctypes.c_int32]
_lib.fw_was_key_pressed.restype = ctypes.c_int32
def fw_was_key_pressed(key): return _lib.fw_was_key_pressed(key)
_lib.fw_was_key_released.argtypes = [ctypes.c_int32]
_lib.fw_was_key_released.restype = ctypes.c_int32
def fw_was_key_released(key): return _lib.fw_was_key_released(key)
_lib.fw_last_key_pressed.argtypes = []
_lib.fw_last_key_pressed.restype = ctypes.c_int32
def fw_last_key_pressed(): return _lib.fw_last_key_pressed()
_lib.fw_axis_x.argtypes = []
_lib.fw_axis_x.restype = ctypes.c_float
def fw_axis_x(): return _lib.fw_axis_x()
_lib.fw_axis_y.argtypes = []
_lib.fw_axis_y.restype = ctypes.c_float
def fw_axis_y(): return _lib.fw_axis_y()
_lib.fw_text_input_start.argtypes = []
_lib.fw_text_input_start.restype = None
def fw_text_input_start(): return _lib.fw_text_input_start()
_lib.fw_text_input_stop.argtypes = []
_lib.fw_text_input_stop.restype = None
def fw_text_input_stop(): return _lib.fw_text_input_stop()
_lib.fw_text_input_get.argtypes = []
_lib.fw_text_input_get.restype = ctypes.c_char_p
def fw_text_input_get(): return (_lib.fw_text_input_get() or b'').decode('utf-8')
_lib.fw_mouse_x.argtypes = []
_lib.fw_mouse_x.restype = ctypes.c_float
def fw_mouse_x(): return _lib.fw_mouse_x()
_lib.fw_mouse_y.argtypes = []
_lib.fw_mouse_y.restype = ctypes.c_float
def fw_mouse_y(): return _lib.fw_mouse_y()
_lib.fw_mouse_dx.argtypes = []
_lib.fw_mouse_dx.restype = ctypes.c_float
def fw_mouse_dx(): return _lib.fw_mouse_dx()
_lib.fw_mouse_dy.argtypes = []
_lib.fw_mouse_dy.restype = ctypes.c_float
def fw_mouse_dy(): return _lib.fw_mouse_dy()
_lib.fw_mouse_wheel.argtypes = []
_lib.fw_mouse_wheel.restype = ctypes.c_float
def fw_mouse_wheel(): return _lib.fw_mouse_wheel()
_lib.fw_is_mouse_down.argtypes = [ctypes.c_int32]
_lib.fw_is_mouse_down.restype = ctypes.c_int32
def fw_is_mouse_down(button): return _lib.fw_is_mouse_down(button)
_lib.fw_was_mouse_pressed.argtypes = [ctypes.c_int32]
_lib.fw_was_mouse_pressed.restype = ctypes.c_int32
def fw_was_mouse_pressed(button): return _lib.fw_was_mouse_pressed(button)
_lib.fw_was_mouse_released.argtypes = [ctypes.c_int32]
_lib.fw_was_mouse_released.restype = ctypes.c_int32
def fw_was_mouse_released(button): return _lib.fw_was_mouse_released(button)
_lib.fw_pad_is_connected.argtypes = [ctypes.c_int32]
_lib.fw_pad_is_connected.restype = ctypes.c_int32
def fw_pad_is_connected(pad): return _lib.fw_pad_is_connected(pad)
_lib.fw_is_pad_down.argtypes = [ctypes.c_int32, ctypes.c_int32]
_lib.fw_is_pad_down.restype = ctypes.c_int32
def fw_is_pad_down(pad, button): return _lib.fw_is_pad_down(pad, button)
_lib.fw_was_pad_pressed.argtypes = [ctypes.c_int32, ctypes.c_int32]
_lib.fw_was_pad_pressed.restype = ctypes.c_int32
def fw_was_pad_pressed(pad, button): return _lib.fw_was_pad_pressed(pad, button)
_lib.fw_was_pad_released.argtypes = [ctypes.c_int32, ctypes.c_int32]
_lib.fw_was_pad_released.restype = ctypes.c_int32
def fw_was_pad_released(pad, button): return _lib.fw_was_pad_released(pad, button)
_lib.fw_pad_axis.argtypes = [ctypes.c_int32, ctypes.c_int32]
_lib.fw_pad_axis.restype = ctypes.c_float
def fw_pad_axis(pad, axis): return _lib.fw_pad_axis(pad, axis)
_lib.fw_pad_rumble.argtypes = [ctypes.c_int32, ctypes.c_float, ctypes.c_int32]
_lib.fw_pad_rumble.restype = None
def fw_pad_rumble(pad, strength, duration_ms): return _lib.fw_pad_rumble(pad, strength, duration_ms)
# fw_audio.h
_lib.fw_audio_set_master_volume.argtypes = [ctypes.c_float]
_lib.fw_audio_set_master_volume.restype = None
def fw_audio_set_master_volume(volume): return _lib.fw_audio_set_master_volume(volume)
_lib.fw_audio_master_volume.argtypes = []
_lib.fw_audio_master_volume.restype = ctypes.c_float
def fw_audio_master_volume(): return _lib.fw_audio_master_volume()
_lib.fw_audio_set_group_volume.argtypes = [ctypes.c_int32, ctypes.c_float]
_lib.fw_audio_set_group_volume.restype = None
def fw_audio_set_group_volume(group, volume): return _lib.fw_audio_set_group_volume(group, volume)
_lib.fw_audio_group_volume.argtypes = [ctypes.c_int32]
_lib.fw_audio_group_volume.restype = ctypes.c_float
def fw_audio_group_volume(group): return _lib.fw_audio_group_volume(group)
_lib.fw_audio_set_listener.argtypes = [ctypes.c_float, ctypes.c_float]
_lib.fw_audio_set_listener.restype = None
def fw_audio_set_listener(x, y): return _lib.fw_audio_set_listener(x, y)
_lib.fw_audio_listener_auto.argtypes = []
_lib.fw_audio_listener_auto.restype = None
def fw_audio_listener_auto(): return _lib.fw_audio_listener_auto()
_lib.fw_audio_set_hearing_range.argtypes = [ctypes.c_float]
_lib.fw_audio_set_hearing_range.restype = None
def fw_audio_set_hearing_range(pixels): return _lib.fw_audio_set_hearing_range(pixels)
_lib.fw_audio_set_reverb.argtypes = [ctypes.c_float, ctypes.c_float]
_lib.fw_audio_set_reverb.restype = None
def fw_audio_set_reverb(amount, room): return _lib.fw_audio_set_reverb(amount, room)
_lib.fw_audio_set_muffle.argtypes = [ctypes.c_float]
_lib.fw_audio_set_muffle.restype = None
def fw_audio_set_muffle(amount): return _lib.fw_audio_set_muffle(amount)
_lib.fw_audio_reverb.argtypes = []
_lib.fw_audio_reverb.restype = ctypes.c_float
def fw_audio_reverb(): return _lib.fw_audio_reverb()
_lib.fw_audio_reverb_room.argtypes = []
_lib.fw_audio_reverb_room.restype = ctypes.c_float
def fw_audio_reverb_room(): return _lib.fw_audio_reverb_room()
_lib.fw_audio_muffle.argtypes = []
_lib.fw_audio_muffle.restype = ctypes.c_float
def fw_audio_muffle(): return _lib.fw_audio_muffle()
_lib.fw_audio_stun.argtypes = [ctypes.c_float, ctypes.c_float]
_lib.fw_audio_stun.restype = None
def fw_audio_stun(seconds, strength): return _lib.fw_audio_stun(seconds, strength)
_lib.fw_audio_stun_level.argtypes = []
_lib.fw_audio_stun_level.restype = ctypes.c_float
def fw_audio_stun_level(): return _lib.fw_audio_stun_level()
_lib.fw_audio_set_ducking.argtypes = [ctypes.c_int32, ctypes.c_int32, ctypes.c_float]
_lib.fw_audio_set_ducking.restype = None
def fw_audio_set_ducking(trigger_group, lowered_group, amount): return _lib.fw_audio_set_ducking(trigger_group, lowered_group, amount)
_lib.fw_audio_duck_level.argtypes = []
_lib.fw_audio_duck_level.restype = ctypes.c_float
def fw_audio_duck_level(): return _lib.fw_audio_duck_level()
_lib.fw_audio_set_speed.argtypes = [ctypes.c_float]
_lib.fw_audio_set_speed.restype = None
def fw_audio_set_speed(ratio): return _lib.fw_audio_set_speed(ratio)
_lib.fw_audio_speed.argtypes = []
_lib.fw_audio_speed.restype = ctypes.c_float
def fw_audio_speed(): return _lib.fw_audio_speed()
_lib.fw_audio_follow_time_scale.argtypes = [ctypes.c_int32]
_lib.fw_audio_follow_time_scale.restype = None
def fw_audio_follow_time_scale(on): return _lib.fw_audio_follow_time_scale(on)
_lib.fw_sound_load.argtypes = [ctypes.c_char_p]
_lib.fw_sound_load.restype = ctypes.c_uint32
def fw_sound_load(path): return _lib.fw_sound_load(_s(path))
_lib.fw_sound_synth.argtypes = [ctypes.c_char_p]
_lib.fw_sound_synth.restype = ctypes.c_uint32
def fw_sound_synth(recipe): return _lib.fw_sound_synth(_s(recipe))
_lib.fw_sound_sequence.argtypes = [ctypes.c_char_p, ctypes.c_char_p, ctypes.c_float, ctypes.c_int32]
_lib.fw_sound_sequence.restype = ctypes.c_uint32
def fw_sound_sequence(instrument, notes, bpm, steps_per_beat): return _lib.fw_sound_sequence(_s(instrument), _s(notes), bpm, steps_per_beat)
_lib.fw_sound_free.argtypes = [ctypes.c_uint32]
_lib.fw_sound_free.restype = None
def fw_sound_free(sound): return _lib.fw_sound_free(sound)
_lib.fw_sound_set_group.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_sound_set_group.restype = None
def fw_sound_set_group(sound, group): return _lib.fw_sound_set_group(sound, group)
_lib.fw_sound_set_variation.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_sound_set_variation.restype = None
def fw_sound_set_variation(sound, pitch_range, volume_range): return _lib.fw_sound_set_variation(sound, pitch_range, volume_range)
_lib.fw_sound_set_max_voices.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_sound_set_max_voices.restype = None
def fw_sound_set_max_voices(sound, count): return _lib.fw_sound_set_max_voices(sound, count)
_lib.fw_sound_play.argtypes = [ctypes.c_uint32]
_lib.fw_sound_play.restype = ctypes.c_uint32
def fw_sound_play(sound): return _lib.fw_sound_play(sound)
_lib.fw_sound_play_ex.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_int32]
_lib.fw_sound_play_ex.restype = ctypes.c_uint32
def fw_sound_play_ex(sound, volume, pan, pitch, loop): return _lib.fw_sound_play_ex(sound, volume, pan, pitch, loop)
_lib.fw_sound_play_at.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_sound_play_at.restype = ctypes.c_uint32
def fw_sound_play_at(sound, x, y): return _lib.fw_sound_play_at(sound, x, y)
_lib.fw_voice_stop.argtypes = [ctypes.c_uint32]
_lib.fw_voice_stop.restype = None
def fw_voice_stop(voice): return _lib.fw_voice_stop(voice)
_lib.fw_voice_set_volume.argtypes = [ctypes.c_uint32, ctypes.c_float]
_lib.fw_voice_set_volume.restype = None
def fw_voice_set_volume(voice, volume): return _lib.fw_voice_set_volume(voice, volume)
_lib.fw_voice_set_position.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_voice_set_position.restype = None
def fw_voice_set_position(voice, x, y): return _lib.fw_voice_set_position(voice, x, y)
_lib.fw_voice_is_playing.argtypes = [ctypes.c_uint32]
_lib.fw_voice_is_playing.restype = ctypes.c_int32
def fw_voice_is_playing(voice): return _lib.fw_voice_is_playing(voice)
_lib.fw_voice_set_muffle.argtypes = [ctypes.c_uint32, ctypes.c_float]
_lib.fw_voice_set_muffle.restype = None
def fw_voice_set_muffle(voice, amount): return _lib.fw_voice_set_muffle(voice, amount)
_lib.fw_voice_set_radio.argtypes = [ctypes.c_uint32, ctypes.c_float]
_lib.fw_voice_set_radio.restype = None
def fw_voice_set_radio(voice, amount): return _lib.fw_voice_set_radio(voice, amount)
_lib.fw_sound_stop_all.argtypes = []
_lib.fw_sound_stop_all.restype = None
def fw_sound_stop_all(): return _lib.fw_sound_stop_all()
_lib.fw_music_load.argtypes = [ctypes.c_char_p]
_lib.fw_music_load.restype = ctypes.c_uint32
def fw_music_load(path): return _lib.fw_music_load(_s(path))
_lib.fw_music_free.argtypes = [ctypes.c_uint32]
_lib.fw_music_free.restype = None
def fw_music_free(music): return _lib.fw_music_free(music)
_lib.fw_music_play.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_float]
_lib.fw_music_play.restype = None
def fw_music_play(music, loop, fade_in_seconds): return _lib.fw_music_play(music, loop, fade_in_seconds)
_lib.fw_music_crossfade.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_float]
_lib.fw_music_crossfade.restype = None
def fw_music_crossfade(music, loop, seconds): return _lib.fw_music_crossfade(music, loop, seconds)
_lib.fw_music_stop.argtypes = [ctypes.c_float]
_lib.fw_music_stop.restype = None
def fw_music_stop(fade_out_seconds): return _lib.fw_music_stop(fade_out_seconds)
_lib.fw_music_pause.argtypes = []
_lib.fw_music_pause.restype = None
def fw_music_pause(): return _lib.fw_music_pause()
_lib.fw_music_resume.argtypes = []
_lib.fw_music_resume.restype = None
def fw_music_resume(): return _lib.fw_music_resume()
_lib.fw_music_set_volume.argtypes = [ctypes.c_float]
_lib.fw_music_set_volume.restype = None
def fw_music_set_volume(volume): return _lib.fw_music_set_volume(volume)
_lib.fw_music_is_playing.argtypes = []
_lib.fw_music_is_playing.restype = ctypes.c_int32
def fw_music_is_playing(): return _lib.fw_music_is_playing()
_lib.fw_music_current.argtypes = []
_lib.fw_music_current.restype = ctypes.c_uint32
def fw_music_current(): return _lib.fw_music_current()
# fw_text.h
_lib.fw_draw_debug_text.argtypes = [ctypes.c_char_p, ctypes.c_float, ctypes.c_float, ctypes.c_uint32]
_lib.fw_draw_debug_text.restype = None
def fw_draw_debug_text(text, x, y, color): return _lib.fw_draw_debug_text(_s(text), x, y, color)
_lib.fw_font_load.argtypes = [ctypes.c_char_p, ctypes.c_float]
_lib.fw_font_load.restype = ctypes.c_uint32
def fw_font_load(path, size_px): return _lib.fw_font_load(_s(path), size_px)
_lib.fw_font_free.argtypes = [ctypes.c_uint32]
_lib.fw_font_free.restype = None
def fw_font_free(font): return _lib.fw_font_free(font)
_lib.fw_draw_text.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_float, ctypes.c_float, ctypes.c_uint32]
_lib.fw_draw_text.restype = None
def fw_draw_text(font, text, x, y, color): return _lib.fw_draw_text(font, _s(text), x, y, color)
_lib.fw_text_width.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_text_width.restype = ctypes.c_int32
def fw_text_width(font, text): return _lib.fw_text_width(font, _s(text))
_lib.fw_text_height.argtypes = [ctypes.c_uint32]
_lib.fw_text_height.restype = ctypes.c_int32
def fw_text_height(font): return _lib.fw_text_height(font)
_lib.fw_draw_text_aligned.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_float, ctypes.c_float, ctypes.c_int32, ctypes.c_uint32]
_lib.fw_draw_text_aligned.restype = None
def fw_draw_text_aligned(font, text, x, y, align, color): return _lib.fw_draw_text_aligned(font, _s(text), x, y, align, color)
_lib.fw_draw_text_wrapped.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_int32, ctypes.c_uint32]
_lib.fw_draw_text_wrapped.restype = ctypes.c_int32
def fw_draw_text_wrapped(font, text, x, y, max_width, align, color): return _lib.fw_draw_text_wrapped(font, _s(text), x, y, max_width, align, color)
_lib.fw_text_wrap_height.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_float]
_lib.fw_text_wrap_height.restype = ctypes.c_int32
def fw_text_wrap_height(font, text, max_width): return _lib.fw_text_wrap_height(font, _s(text), max_width)
_lib.fw_text_line_height.argtypes = [ctypes.c_uint32]
_lib.fw_text_line_height.restype = ctypes.c_int32
def fw_text_line_height(font): return _lib.fw_text_line_height(font)
_lib.fw_font_set_direction.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_font_set_direction.restype = None
def fw_font_set_direction(font, direction): return _lib.fw_font_set_direction(font, direction)
_lib.fw_font_direction.argtypes = [ctypes.c_uint32]
_lib.fw_font_direction.restype = ctypes.c_int32
def fw_font_direction(font): return _lib.fw_font_direction(font)
_lib.fw_font_add_fallback.argtypes = [ctypes.c_uint32, ctypes.c_uint32]
_lib.fw_font_add_fallback.restype = ctypes.c_int32
def fw_font_add_fallback(font, fallback): return _lib.fw_font_add_fallback(font, fallback)
_lib.fw_font_remove_fallback.argtypes = [ctypes.c_uint32, ctypes.c_uint32]
_lib.fw_font_remove_fallback.restype = None
def fw_font_remove_fallback(font, fallback): return _lib.fw_font_remove_fallback(font, fallback)
_lib.fw_text_direction.argtypes = [ctypes.c_char_p]
_lib.fw_text_direction.restype = ctypes.c_int32
def fw_text_direction(text): return _lib.fw_text_direction(_s(text))
_lib.fw_text_visual.argtypes = [ctypes.c_char_p, ctypes.c_int32]
_lib.fw_text_visual.restype = ctypes.c_char_p
def fw_text_visual(text, direction): return (_lib.fw_text_visual(_s(text), direction) or b'').decode('utf-8')
# fw_time.h
_lib.fw_delta.argtypes = []
_lib.fw_delta.restype = ctypes.c_float
def fw_delta(): return _lib.fw_delta()
_lib.fw_delta_unscaled.argtypes = []
_lib.fw_delta_unscaled.restype = ctypes.c_float
def fw_delta_unscaled(): return _lib.fw_delta_unscaled()
_lib.fw_time.argtypes = []
_lib.fw_time.restype = ctypes.c_double
def fw_time(): return _lib.fw_time()
_lib.fw_fps.argtypes = []
_lib.fw_fps.restype = ctypes.c_int32
def fw_fps(): return _lib.fw_fps()
_lib.fw_frame_count.argtypes = []
_lib.fw_frame_count.restype = ctypes.c_int64
def fw_frame_count(): return _lib.fw_frame_count()
_lib.fw_set_target_fps.argtypes = [ctypes.c_int32]
_lib.fw_set_target_fps.restype = None
def fw_set_target_fps(fps): return _lib.fw_set_target_fps(fps)
_lib.fw_set_time_scale.argtypes = [ctypes.c_float]
_lib.fw_set_time_scale.restype = None
def fw_set_time_scale(scale): return _lib.fw_set_time_scale(scale)
_lib.fw_time_scale.argtypes = []
_lib.fw_time_scale.restype = ctypes.c_float
def fw_time_scale(): return _lib.fw_time_scale()
_lib.fw_time_freeze.argtypes = [ctypes.c_float]
_lib.fw_time_freeze.restype = None
def fw_time_freeze(seconds): return _lib.fw_time_freeze(seconds)
_lib.fw_time_is_frozen.argtypes = []
_lib.fw_time_is_frozen.restype = ctypes.c_int32
def fw_time_is_frozen(): return _lib.fw_time_is_frozen()
_lib.fw_sleep_ms.argtypes = [ctypes.c_int32]
_lib.fw_sleep_ms.restype = None
def fw_sleep_ms(ms): return _lib.fw_sleep_ms(ms)
_lib.fw_set_fixed_step.argtypes = [ctypes.c_int32]
_lib.fw_set_fixed_step.restype = None
def fw_set_fixed_step(steps_per_second): return _lib.fw_set_fixed_step(steps_per_second)
_lib.fw_fixed_update.argtypes = []
_lib.fw_fixed_update.restype = ctypes.c_int32
def fw_fixed_update(): return _lib.fw_fixed_update()
_lib.fw_fixed_delta.argtypes = []
_lib.fw_fixed_delta.restype = ctypes.c_float
def fw_fixed_delta(): return _lib.fw_fixed_delta()
_lib.fw_fixed_alpha.argtypes = []
_lib.fw_fixed_alpha.restype = ctypes.c_float
def fw_fixed_alpha(): return _lib.fw_fixed_alpha()
_lib.fw_fixed_tick.argtypes = []
_lib.fw_fixed_tick.restype = ctypes.c_int64
def fw_fixed_tick(): return _lib.fw_fixed_tick()
# fw_util.h
_lib.fw_random_seed.argtypes = [ctypes.c_uint32]
_lib.fw_random_seed.restype = None
def fw_random_seed(seed): return _lib.fw_random_seed(seed)
_lib.fw_random_randomize.argtypes = []
_lib.fw_random_randomize.restype = ctypes.c_uint32
def fw_random_randomize(): return _lib.fw_random_randomize()
_lib.fw_random_state.argtypes = []
_lib.fw_random_state.restype = ctypes.c_uint32
def fw_random_state(): return _lib.fw_random_state()
_lib.fw_random_int.argtypes = [ctypes.c_int32, ctypes.c_int32]
_lib.fw_random_int.restype = ctypes.c_int32
def fw_random_int(min, max): return _lib.fw_random_int(min, max)
_lib.fw_random_float.argtypes = [ctypes.c_float, ctypes.c_float]
_lib.fw_random_float.restype = ctypes.c_float
def fw_random_float(min, max): return _lib.fw_random_float(min, max)
_lib.fw_random_pick.argtypes = [ctypes.c_char_p]
_lib.fw_random_pick.restype = ctypes.c_int32
def fw_random_pick(weights): return _lib.fw_random_pick(_s(weights))
_lib.fw_noise_seed.argtypes = [ctypes.c_uint32]
_lib.fw_noise_seed.restype = None
def fw_noise_seed(seed): return _lib.fw_noise_seed(seed)
_lib.fw_noise.argtypes = [ctypes.c_float, ctypes.c_float]
_lib.fw_noise.restype = ctypes.c_float
def fw_noise(x, y): return _lib.fw_noise(x, y)
_lib.fw_noise_fractal.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_int32]
_lib.fw_noise_fractal.restype = ctypes.c_float
def fw_noise_fractal(x, y, octaves): return _lib.fw_noise_fractal(x, y, octaves)
_lib.fw_rects_overlap.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_rects_overlap.restype = ctypes.c_int32
def fw_rects_overlap(x1, y1, w1, h1, x2, y2, w2, h2): return _lib.fw_rects_overlap(x1, y1, w1, h1, x2, y2, w2, h2)
_lib.fw_circles_overlap.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_circles_overlap.restype = ctypes.c_int32
def fw_circles_overlap(x1, y1, r1, x2, y2, r2): return _lib.fw_circles_overlap(x1, y1, r1, x2, y2, r2)
_lib.fw_point_in_rect.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_point_in_rect.restype = ctypes.c_int32
def fw_point_in_rect(px, py, x, y, w, h): return _lib.fw_point_in_rect(px, py, x, y, w, h)
_lib.fw_base_path.argtypes = []
_lib.fw_base_path.restype = ctypes.c_char_p
def fw_base_path(): return (_lib.fw_base_path() or b'').decode('utf-8')
_lib.fw_save_path.argtypes = [ctypes.c_char_p, ctypes.c_char_p]
_lib.fw_save_path.restype = ctypes.c_char_p
def fw_save_path(org, app): return (_lib.fw_save_path(_s(org), _s(app)) or b'').decode('utf-8')
_lib.fw_file_exists.argtypes = [ctypes.c_char_p]
_lib.fw_file_exists.restype = ctypes.c_int32
def fw_file_exists(path): return _lib.fw_file_exists(_s(path))
_lib.fw_file_read_text.argtypes = [ctypes.c_char_p]
_lib.fw_file_read_text.restype = ctypes.c_char_p
def fw_file_read_text(path): return (_lib.fw_file_read_text(_s(path)) or b'').decode('utf-8')
_lib.fw_file_write_text.argtypes = [ctypes.c_char_p, ctypes.c_char_p]
_lib.fw_file_write_text.restype = ctypes.c_int32
def fw_file_write_text(path, text): return _lib.fw_file_write_text(_s(path), _s(text))
_lib.fw_parse_number.argtypes = [ctypes.c_char_p, ctypes.c_float]
_lib.fw_parse_number.restype = ctypes.c_float
def fw_parse_number(text, fallback): return _lib.fw_parse_number(_s(text), fallback)
# fw_math.h
_lib.fw_lerp.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_lerp.restype = ctypes.c_float
def fw_lerp(a, b, t): return _lib.fw_lerp(a, b, t)
_lib.fw_clamp.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_clamp.restype = ctypes.c_float
def fw_clamp(value, min, max): return _lib.fw_clamp(value, min, max)
_lib.fw_distance.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_distance.restype = ctypes.c_float
def fw_distance(x1, y1, x2, y2): return _lib.fw_distance(x1, y1, x2, y2)
_lib.fw_angle_to.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_angle_to.restype = ctypes.c_float
def fw_angle_to(x1, y1, x2, y2): return _lib.fw_angle_to(x1, y1, x2, y2)
_lib.fw_dir_x.argtypes = [ctypes.c_float]
_lib.fw_dir_x.restype = ctypes.c_float
def fw_dir_x(angle_deg): return _lib.fw_dir_x(angle_deg)
_lib.fw_dir_y.argtypes = [ctypes.c_float]
_lib.fw_dir_y.restype = ctypes.c_float
def fw_dir_y(angle_deg): return _lib.fw_dir_y(angle_deg)
_lib.fw_angle_difference.argtypes = [ctypes.c_float, ctypes.c_float]
_lib.fw_angle_difference.restype = ctypes.c_float
def fw_angle_difference(from_, to): return _lib.fw_angle_difference(from_, to)
_lib.fw_rotate_towards.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_rotate_towards.restype = ctypes.c_float
def fw_rotate_towards(angle, target, max_step): return _lib.fw_rotate_towards(angle, target, max_step)
_lib.fw_move_towards.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_move_towards.restype = ctypes.c_float
def fw_move_towards(current, target, max_step): return _lib.fw_move_towards(current, target, max_step)
_lib.fw_move_towards_x.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_move_towards_x.restype = ctypes.c_float
def fw_move_towards_x(x, y, target_x, target_y, max_step): return _lib.fw_move_towards_x(x, y, target_x, target_y, max_step)
_lib.fw_move_towards_y.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_move_towards_y.restype = ctypes.c_float
def fw_move_towards_y(x, y, target_x, target_y, max_step): return _lib.fw_move_towards_y(x, y, target_x, target_y, max_step)
_lib.fw_camera_follow.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_camera_follow.restype = None
def fw_camera_follow(x, y, speed): return _lib.fw_camera_follow(x, y, speed)
_lib.fw_camera_set_bounds.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_camera_set_bounds.restype = None
def fw_camera_set_bounds(x, y, w, h): return _lib.fw_camera_set_bounds(x, y, w, h)
_lib.fw_camera_x.argtypes = []
_lib.fw_camera_x.restype = ctypes.c_float
def fw_camera_x(): return _lib.fw_camera_x()
_lib.fw_camera_y.argtypes = []
_lib.fw_camera_y.restype = ctypes.c_float
def fw_camera_y(): return _lib.fw_camera_y()
_lib.fw_camera_zoom.argtypes = []
_lib.fw_camera_zoom.restype = ctypes.c_float
def fw_camera_zoom(): return _lib.fw_camera_zoom()
_lib.fw_camera_edge_scroll.argtypes = [ctypes.c_float, ctypes.c_float]
_lib.fw_camera_edge_scroll.restype = None
def fw_camera_edge_scroll(speed, margin): return _lib.fw_camera_edge_scroll(speed, margin)
_lib.fw_camera_set_deadzone.argtypes = [ctypes.c_float, ctypes.c_float]
_lib.fw_camera_set_deadzone.restype = None
def fw_camera_set_deadzone(w, h): return _lib.fw_camera_set_deadzone(w, h)
_lib.fw_camera_shake.argtypes = [ctypes.c_float, ctypes.c_float]
_lib.fw_camera_shake.restype = None
def fw_camera_shake(strength, seconds): return _lib.fw_camera_shake(strength, seconds)
_lib.fw_camera_is_shaking.argtypes = []
_lib.fw_camera_is_shaking.restype = ctypes.c_int32
def fw_camera_is_shaking(): return _lib.fw_camera_is_shaking()
_lib.fw_camera_drag.argtypes = [ctypes.c_int32]
_lib.fw_camera_drag.restype = None
def fw_camera_drag(button): return _lib.fw_camera_drag(button)
# fw_iso.h
_lib.fw_iso_setup.argtypes = [ctypes.c_int32, ctypes.c_int32]
_lib.fw_iso_setup.restype = None
def fw_iso_setup(tile_w, tile_h): return _lib.fw_iso_setup(tile_w, tile_h)
_lib.fw_iso_set_origin.argtypes = [ctypes.c_float, ctypes.c_float]
_lib.fw_iso_set_origin.restype = None
def fw_iso_set_origin(x, y): return _lib.fw_iso_set_origin(x, y)
_lib.fw_iso_set_reveal.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_iso_set_reveal.restype = None
def fw_iso_set_reveal(col, row, z, radius, alpha): return _lib.fw_iso_set_reveal(col, row, z, radius, alpha)
_lib.fw_iso_to_world_x.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_iso_to_world_x.restype = ctypes.c_float
def fw_iso_to_world_x(col, row, z): return _lib.fw_iso_to_world_x(col, row, z)
_lib.fw_iso_to_world_y.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_iso_to_world_y.restype = ctypes.c_float
def fw_iso_to_world_y(col, row, z): return _lib.fw_iso_to_world_y(col, row, z)
_lib.fw_iso_col_at.argtypes = [ctypes.c_float, ctypes.c_float]
_lib.fw_iso_col_at.restype = ctypes.c_float
def fw_iso_col_at(world_x, world_y): return _lib.fw_iso_col_at(world_x, world_y)
_lib.fw_iso_row_at.argtypes = [ctypes.c_float, ctypes.c_float]
_lib.fw_iso_row_at.restype = ctypes.c_float
def fw_iso_row_at(world_x, world_y): return _lib.fw_iso_row_at(world_x, world_y)
_lib.fw_iso_mouse_col.argtypes = []
_lib.fw_iso_mouse_col.restype = ctypes.c_int32
def fw_iso_mouse_col(): return _lib.fw_iso_mouse_col()
_lib.fw_iso_mouse_row.argtypes = []
_lib.fw_iso_mouse_row.restype = ctypes.c_int32
def fw_iso_mouse_row(): return _lib.fw_iso_mouse_row()
_lib.fw_iso_draw_floor.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_iso_draw_floor.restype = None
def fw_iso_draw_floor(tex, col, row): return _lib.fw_iso_draw_floor(tex, col, row)
_lib.fw_iso_draw_block.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_iso_draw_block.restype = None
def fw_iso_draw_block(tex, col, row, z): return _lib.fw_iso_draw_block(tex, col, row, z)
_lib.fw_iso_draw_sprite.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_int32]
_lib.fw_iso_draw_sprite.restype = None
def fw_iso_draw_sprite(tex, col, row, z, flip): return _lib.fw_iso_draw_sprite(tex, col, row, z, flip)
_lib.fw_iso_draw_frame.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32, ctypes.c_int32, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_int32]
_lib.fw_iso_draw_frame.restype = None
def fw_iso_draw_frame(sheet, frame_w, frame_h, frame, col, row, z, flip): return _lib.fw_iso_draw_frame(sheet, frame_w, frame_h, frame, col, row, z, flip)
_lib.fw_iso_draw_anim.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_int32]
_lib.fw_iso_draw_anim.restype = None
def fw_iso_draw_anim(anim, col, row, z, flip): return _lib.fw_iso_draw_anim(anim, col, row, z, flip)
_lib.fw_iso_draw_diamond.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_uint32, ctypes.c_int32]
_lib.fw_iso_draw_diamond.restype = None
def fw_iso_draw_diamond(col, row, z, color, filled): return _lib.fw_iso_draw_diamond(col, row, z, color, filled)
_lib.fw_iso_draw_box.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_uint32]
_lib.fw_iso_draw_box.restype = None
def fw_iso_draw_box(col, row, z, size, height, color): return _lib.fw_iso_draw_box(col, row, z, size, height, color)
_lib.fw_iso_flush.argtypes = []
_lib.fw_iso_flush.restype = None
def fw_iso_flush(): return _lib.fw_iso_flush()
# fw_grid.h
_lib.fw_grid_create.argtypes = [ctypes.c_int32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_grid_create.restype = ctypes.c_uint32
def fw_grid_create(cols, rows, fill): return _lib.fw_grid_create(cols, rows, fill)
_lib.fw_grid_load.argtypes = [ctypes.c_char_p]
_lib.fw_grid_load.restype = ctypes.c_uint32
def fw_grid_load(path): return _lib.fw_grid_load(_s(path))
_lib.fw_grid_from_text.argtypes = [ctypes.c_char_p]
_lib.fw_grid_from_text.restype = ctypes.c_uint32
def fw_grid_from_text(text): return _lib.fw_grid_from_text(_s(text))
_lib.fw_grid_save.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_grid_save.restype = ctypes.c_int32
def fw_grid_save(grid, path): return _lib.fw_grid_save(grid, _s(path))
_lib.fw_grid_free.argtypes = [ctypes.c_uint32]
_lib.fw_grid_free.restype = None
def fw_grid_free(grid): return _lib.fw_grid_free(grid)
_lib.fw_grid_cols.argtypes = [ctypes.c_uint32]
_lib.fw_grid_cols.restype = ctypes.c_int32
def fw_grid_cols(grid): return _lib.fw_grid_cols(grid)
_lib.fw_grid_rows.argtypes = [ctypes.c_uint32]
_lib.fw_grid_rows.restype = ctypes.c_int32
def fw_grid_rows(grid): return _lib.fw_grid_rows(grid)
_lib.fw_grid_get.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_grid_get.restype = ctypes.c_int32
def fw_grid_get(grid, col, row): return _lib.fw_grid_get(grid, col, row)
_lib.fw_grid_set.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_grid_set.restype = None
def fw_grid_set(grid, col, row, value): return _lib.fw_grid_set(grid, col, row, value)
_lib.fw_grid_is.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32, ctypes.c_char_p]
_lib.fw_grid_is.restype = ctypes.c_int32
def fw_grid_is(grid, col, row, chars): return _lib.fw_grid_is(grid, col, row, _s(chars))
_lib.fw_grid_inside.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_grid_inside.restype = ctypes.c_int32
def fw_grid_inside(grid, col, row): return _lib.fw_grid_inside(grid, col, row)
_lib.fw_grid_find_col.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_grid_find_col.restype = ctypes.c_int32
def fw_grid_find_col(grid, chars): return _lib.fw_grid_find_col(grid, _s(chars))
_lib.fw_grid_find_row.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_grid_find_row.restype = ctypes.c_int32
def fw_grid_find_row(grid, chars): return _lib.fw_grid_find_row(grid, _s(chars))
_lib.fw_grid_find_path.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32, ctypes.c_int32, ctypes.c_int32, ctypes.c_char_p, ctypes.c_int32]
_lib.fw_grid_find_path.restype = ctypes.c_int32
def fw_grid_find_path(grid, from_col, from_row, to_col, to_row, walkable, diagonal): return _lib.fw_grid_find_path(grid, from_col, from_row, to_col, to_row, _s(walkable), diagonal)
_lib.fw_grid_find_path_fast.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32, ctypes.c_int32, ctypes.c_int32, ctypes.c_char_p, ctypes.c_int32]
_lib.fw_grid_find_path_fast.restype = ctypes.c_int32
def fw_grid_find_path_fast(grid, from_col, from_row, to_col, to_row, walkable, diagonal): return _lib.fw_grid_find_path_fast(grid, from_col, from_row, to_col, to_row, _s(walkable), diagonal)
_lib.fw_grid_prepare_paths.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_int32]
_lib.fw_grid_prepare_paths.restype = None
def fw_grid_prepare_paths(grid, walkable, diagonal): return _lib.fw_grid_prepare_paths(grid, _s(walkable), diagonal)
_lib.fw_grid_set_cluster_size.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_grid_set_cluster_size.restype = None
def fw_grid_set_cluster_size(grid, cells): return _lib.fw_grid_set_cluster_size(grid, cells)
_lib.fw_grid_to_data.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_grid_to_data.restype = ctypes.c_int32
def fw_grid_to_data(grid, data, path): return _lib.fw_grid_to_data(grid, data, _s(path))
_lib.fw_grid_from_data.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_grid_from_data.restype = ctypes.c_uint32
def fw_grid_from_data(data, path): return _lib.fw_grid_from_data(data, _s(path))
_lib.fw_path_col.argtypes = [ctypes.c_int32]
_lib.fw_path_col.restype = ctypes.c_int32
def fw_path_col(step): return _lib.fw_path_col(step)
_lib.fw_path_row.argtypes = [ctypes.c_int32]
_lib.fw_path_row.restype = ctypes.c_int32
def fw_path_row(step): return _lib.fw_path_row(step)
_lib.fw_grid_set_shape.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_grid_set_shape.restype = None
def fw_grid_set_shape(grid, shape): return _lib.fw_grid_set_shape(grid, shape)
_lib.fw_grid_shape.argtypes = [ctypes.c_uint32]
_lib.fw_grid_shape.restype = ctypes.c_int32
def fw_grid_shape(grid): return _lib.fw_grid_shape(grid)
_lib.fw_grid_set_cell_size.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_grid_set_cell_size.restype = None
def fw_grid_set_cell_size(grid, width, height): return _lib.fw_grid_set_cell_size(grid, width, height)
_lib.fw_grid_set_origin.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_grid_set_origin.restype = None
def fw_grid_set_origin(grid, x, y): return _lib.fw_grid_set_origin(grid, x, y)
_lib.fw_grid_cell_x.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_grid_cell_x.restype = ctypes.c_float
def fw_grid_cell_x(grid, col, row): return _lib.fw_grid_cell_x(grid, col, row)
_lib.fw_grid_cell_y.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_grid_cell_y.restype = ctypes.c_float
def fw_grid_cell_y(grid, col, row): return _lib.fw_grid_cell_y(grid, col, row)
_lib.fw_grid_col_at.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_grid_col_at.restype = ctypes.c_int32
def fw_grid_col_at(grid, x, y): return _lib.fw_grid_col_at(grid, x, y)
_lib.fw_grid_row_at.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_grid_row_at.restype = ctypes.c_int32
def fw_grid_row_at(grid, x, y): return _lib.fw_grid_row_at(grid, x, y)
_lib.fw_grid_mouse_col.argtypes = [ctypes.c_uint32]
_lib.fw_grid_mouse_col.restype = ctypes.c_int32
def fw_grid_mouse_col(grid): return _lib.fw_grid_mouse_col(grid)
_lib.fw_grid_mouse_row.argtypes = [ctypes.c_uint32]
_lib.fw_grid_mouse_row.restype = ctypes.c_int32
def fw_grid_mouse_row(grid): return _lib.fw_grid_mouse_row(grid)
_lib.fw_grid_draw_cell.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32, ctypes.c_uint32, ctypes.c_int32]
_lib.fw_grid_draw_cell.restype = None
def fw_grid_draw_cell(grid, col, row, color, filled): return _lib.fw_grid_draw_cell(grid, col, row, color, filled)
_lib.fw_grid_directions.argtypes = [ctypes.c_uint32]
_lib.fw_grid_directions.restype = ctypes.c_int32
def fw_grid_directions(grid): return _lib.fw_grid_directions(grid)
_lib.fw_grid_neighbor_col.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_grid_neighbor_col.restype = ctypes.c_int32
def fw_grid_neighbor_col(grid, col, row, dir): return _lib.fw_grid_neighbor_col(grid, col, row, dir)
_lib.fw_grid_neighbor_row.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_grid_neighbor_row.restype = ctypes.c_int32
def fw_grid_neighbor_row(grid, col, row, dir): return _lib.fw_grid_neighbor_row(grid, col, row, dir)
_lib.fw_grid_distance.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_grid_distance.restype = ctypes.c_int32
def fw_grid_distance(grid, col1, row1, col2, row2): return _lib.fw_grid_distance(grid, col1, row1, col2, row2)
_lib.fw_grid_can_see.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32, ctypes.c_int32, ctypes.c_int32, ctypes.c_char_p]
_lib.fw_grid_can_see.restype = ctypes.c_int32
def fw_grid_can_see(grid, col1, row1, col2, row2, blockers): return _lib.fw_grid_can_see(grid, col1, row1, col2, row2, _s(blockers))
_lib.fw_grid_set_cost.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_int32]
_lib.fw_grid_set_cost.restype = None
def fw_grid_set_cost(grid, chars, cost): return _lib.fw_grid_set_cost(grid, _s(chars), cost)
_lib.fw_grid_cost.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_grid_cost.restype = ctypes.c_int32
def fw_grid_cost(grid, col, row): return _lib.fw_grid_cost(grid, col, row)
_lib.fw_path_cost.argtypes = []
_lib.fw_path_cost.restype = ctypes.c_float
def fw_path_cost(): return _lib.fw_path_cost()
_lib.fw_path_step_cost.argtypes = [ctypes.c_int32]
_lib.fw_path_step_cost.restype = ctypes.c_float
def fw_path_step_cost(step): return _lib.fw_path_step_cost(step)
_lib.fw_path_steps_within.argtypes = [ctypes.c_float]
_lib.fw_path_steps_within.restype = ctypes.c_int32
def fw_path_steps_within(points): return _lib.fw_path_steps_within(points)
_lib.fw_grid_reach.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32, ctypes.c_float, ctypes.c_char_p, ctypes.c_int32]
_lib.fw_grid_reach.restype = ctypes.c_int32
def fw_grid_reach(grid, col, row, max_cost, walkable, diagonal): return _lib.fw_grid_reach(grid, col, row, max_cost, _s(walkable), diagonal)
_lib.fw_reach_col.argtypes = [ctypes.c_int32]
_lib.fw_reach_col.restype = ctypes.c_int32
def fw_reach_col(index): return _lib.fw_reach_col(index)
_lib.fw_reach_row.argtypes = [ctypes.c_int32]
_lib.fw_reach_row.restype = ctypes.c_int32
def fw_reach_row(index): return _lib.fw_reach_row(index)
_lib.fw_reach_cost.argtypes = [ctypes.c_int32, ctypes.c_int32]
_lib.fw_reach_cost.restype = ctypes.c_float
def fw_reach_cost(col, row): return _lib.fw_reach_cost(col, row)
_lib.fw_reach_contains.argtypes = [ctypes.c_int32, ctypes.c_int32]
_lib.fw_reach_contains.restype = ctypes.c_int32
def fw_reach_contains(col, row): return _lib.fw_reach_contains(col, row)
_lib.fw_grid_area_is.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32, ctypes.c_int32, ctypes.c_int32, ctypes.c_char_p]
_lib.fw_grid_area_is.restype = ctypes.c_int32
def fw_grid_area_is(grid, col, row, cols, rows, chars): return _lib.fw_grid_area_is(grid, col, row, cols, rows, _s(chars))
_lib.fw_grid_fill_area.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32, ctypes.c_int32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_grid_fill_area.restype = None
def fw_grid_fill_area(grid, col, row, cols, rows, value): return _lib.fw_grid_fill_area(grid, col, row, cols, rows, value)
_lib.fw_grid_draw_footprint.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32, ctypes.c_int32, ctypes.c_int32, ctypes.c_char_p, ctypes.c_uint32, ctypes.c_uint32]
_lib.fw_grid_draw_footprint.restype = ctypes.c_int32
def fw_grid_draw_footprint(grid, col, row, cols, rows, chars, ok, bad): return _lib.fw_grid_draw_footprint(grid, col, row, cols, rows, _s(chars), ok, bad)
_lib.fw_grid_set_color.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_uint32]
_lib.fw_grid_set_color.restype = None
def fw_grid_set_color(grid, chars, color): return _lib.fw_grid_set_color(grid, _s(chars), color)
_lib.fw_grid_draw.argtypes = [ctypes.c_uint32]
_lib.fw_grid_draw.restype = None
def fw_grid_draw(grid): return _lib.fw_grid_draw(grid)
_lib.fw_grid_world_width.argtypes = [ctypes.c_uint32]
_lib.fw_grid_world_width.restype = ctypes.c_float
def fw_grid_world_width(grid): return _lib.fw_grid_world_width(grid)
_lib.fw_grid_world_height.argtypes = [ctypes.c_uint32]
_lib.fw_grid_world_height.restype = ctypes.c_float
def fw_grid_world_height(grid): return _lib.fw_grid_world_height(grid)
_lib.fw_grid_generate.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_float, ctypes.c_char_p]
_lib.fw_grid_generate.restype = None
def fw_grid_generate(grid, seed, scale, chars): return _lib.fw_grid_generate(grid, seed, scale, _s(chars))
_lib.fw_grid_noise.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_float, ctypes.c_char_p]
_lib.fw_grid_noise.restype = None
def fw_grid_noise(grid, seed, scale, chars): return _lib.fw_grid_noise(grid, seed, scale, _s(chars))
_lib.fw_grid_cave.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_float, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_int32]
_lib.fw_grid_cave.restype = None
def fw_grid_cave(grid, seed, fill, wall, floor_, steps): return _lib.fw_grid_cave(grid, seed, fill, _s(wall), _s(floor_), steps)
_lib.fw_grid_dungeon.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32, ctypes.c_int32, ctypes.c_char_p, ctypes.c_char_p]
_lib.fw_grid_dungeon.restype = ctypes.c_int32
def fw_grid_dungeon(grid, seed, rooms, min_size, max_size, wall, floor_): return _lib.fw_grid_dungeon(grid, seed, rooms, min_size, max_size, _s(wall), _s(floor_))
_lib.fw_room_count.argtypes = []
_lib.fw_room_count.restype = ctypes.c_int32
def fw_room_count(): return _lib.fw_room_count()
_lib.fw_room_col.argtypes = [ctypes.c_int32]
_lib.fw_room_col.restype = ctypes.c_int32
def fw_room_col(index): return _lib.fw_room_col(index)
_lib.fw_room_row.argtypes = [ctypes.c_int32]
_lib.fw_room_row.restype = ctypes.c_int32
def fw_room_row(index): return _lib.fw_room_row(index)
_lib.fw_room_cols.argtypes = [ctypes.c_int32]
_lib.fw_room_cols.restype = ctypes.c_int32
def fw_room_cols(index): return _lib.fw_room_cols(index)
_lib.fw_room_rows.argtypes = [ctypes.c_int32]
_lib.fw_room_rows.restype = ctypes.c_int32
def fw_room_rows(index): return _lib.fw_room_rows(index)
_lib.fw_room_center_col.argtypes = [ctypes.c_int32]
_lib.fw_room_center_col.restype = ctypes.c_int32
def fw_room_center_col(index): return _lib.fw_room_center_col(index)
_lib.fw_room_center_row.argtypes = [ctypes.c_int32]
_lib.fw_room_center_row.restype = ctypes.c_int32
def fw_room_center_row(index): return _lib.fw_room_center_row(index)
_lib.fw_dungeon_reserve.argtypes = [ctypes.c_int32, ctypes.c_int32]
_lib.fw_dungeon_reserve.restype = ctypes.c_int32
def fw_dungeon_reserve(cols, rows): return _lib.fw_dungeon_reserve(cols, rows)
_lib.fw_dungeon_set_corridor_width.argtypes = [ctypes.c_int32]
_lib.fw_dungeon_set_corridor_width.restype = None
def fw_dungeon_set_corridor_width(cells): return _lib.fw_dungeon_set_corridor_width(cells)
_lib.fw_room_reserved.argtypes = [ctypes.c_int32]
_lib.fw_room_reserved.restype = ctypes.c_int32
def fw_room_reserved(index): return _lib.fw_room_reserved(index)
_lib.fw_room_find_reserved.argtypes = [ctypes.c_int32]
_lib.fw_room_find_reserved.restype = ctypes.c_int32
def fw_room_find_reserved(number): return _lib.fw_room_find_reserved(number)
_lib.fw_grid_stamp.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32, ctypes.c_char_p]
_lib.fw_grid_stamp.restype = ctypes.c_int32
def fw_grid_stamp(grid, piece, col, row, skip): return _lib.fw_grid_stamp(grid, piece, col, row, _s(skip))
# fw_scene.h
_lib.fw_scene_go.argtypes = [ctypes.c_int32]
_lib.fw_scene_go.restype = None
def fw_scene_go(scene): return _lib.fw_scene_go(scene)
_lib.fw_scene_current.argtypes = []
_lib.fw_scene_current.restype = ctypes.c_int32
def fw_scene_current(): return _lib.fw_scene_current()
_lib.fw_scene_previous.argtypes = []
_lib.fw_scene_previous.restype = ctypes.c_int32
def fw_scene_previous(): return _lib.fw_scene_previous()
_lib.fw_scene_entered.argtypes = []
_lib.fw_scene_entered.restype = ctypes.c_int32
def fw_scene_entered(): return _lib.fw_scene_entered()
_lib.fw_scene_time.argtypes = []
_lib.fw_scene_time.restype = ctypes.c_float
def fw_scene_time(): return _lib.fw_scene_time()
_lib.fw_scene_changing.argtypes = []
_lib.fw_scene_changing.restype = ctypes.c_int32
def fw_scene_changing(): return _lib.fw_scene_changing()
_lib.fw_scene_set_fade.argtypes = [ctypes.c_float, ctypes.c_uint32]
_lib.fw_scene_set_fade.restype = None
def fw_scene_set_fade(seconds, color): return _lib.fw_scene_set_fade(seconds, color)
_lib.fw_scene_push.argtypes = [ctypes.c_int32]
_lib.fw_scene_push.restype = None
def fw_scene_push(scene): return _lib.fw_scene_push(scene)
_lib.fw_scene_pop.argtypes = []
_lib.fw_scene_pop.restype = None
def fw_scene_pop(): return _lib.fw_scene_pop()
_lib.fw_scene_below.argtypes = []
_lib.fw_scene_below.restype = ctypes.c_int32
def fw_scene_below(): return _lib.fw_scene_below()
# fw_particles.h
_lib.fw_emitter_create.argtypes = [ctypes.c_int32]
_lib.fw_emitter_create.restype = ctypes.c_uint32
def fw_emitter_create(preset): return _lib.fw_emitter_create(preset)
_lib.fw_emitter_free.argtypes = [ctypes.c_uint32]
_lib.fw_emitter_free.restype = None
def fw_emitter_free(e): return _lib.fw_emitter_free(e)
_lib.fw_emitter_set_position.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_emitter_set_position.restype = None
def fw_emitter_set_position(e, x, y): return _lib.fw_emitter_set_position(e, x, y)
_lib.fw_emitter_set_area.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_emitter_set_area.restype = None
def fw_emitter_set_area(e, w, h): return _lib.fw_emitter_set_area(e, w, h)
_lib.fw_emitter_set_rate.argtypes = [ctypes.c_uint32, ctypes.c_float]
_lib.fw_emitter_set_rate.restype = None
def fw_emitter_set_rate(e, per_second): return _lib.fw_emitter_set_rate(e, per_second)
_lib.fw_emitter_set_direction.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_emitter_set_direction.restype = None
def fw_emitter_set_direction(e, angle_deg, spread_deg): return _lib.fw_emitter_set_direction(e, angle_deg, spread_deg)
_lib.fw_emitter_set_speed.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_emitter_set_speed.restype = None
def fw_emitter_set_speed(e, min, max): return _lib.fw_emitter_set_speed(e, min, max)
_lib.fw_emitter_set_life.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_emitter_set_life.restype = None
def fw_emitter_set_life(e, min, max): return _lib.fw_emitter_set_life(e, min, max)
_lib.fw_emitter_set_size.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_emitter_set_size.restype = None
def fw_emitter_set_size(e, start, end): return _lib.fw_emitter_set_size(e, start, end)
_lib.fw_emitter_set_colors.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_uint32]
_lib.fw_emitter_set_colors.restype = None
def fw_emitter_set_colors(e, start, end): return _lib.fw_emitter_set_colors(e, start, end)
_lib.fw_emitter_set_gravity.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_emitter_set_gravity.restype = None
def fw_emitter_set_gravity(e, gx, gy): return _lib.fw_emitter_set_gravity(e, gx, gy)
_lib.fw_emitter_set_texture.argtypes = [ctypes.c_uint32, ctypes.c_uint32]
_lib.fw_emitter_set_texture.restype = None
def fw_emitter_set_texture(e, tex): return _lib.fw_emitter_set_texture(e, tex)
_lib.fw_emitter_set_additive.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_emitter_set_additive.restype = None
def fw_emitter_set_additive(e, additive): return _lib.fw_emitter_set_additive(e, additive)
_lib.fw_emitter_burst.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_emitter_burst.restype = None
def fw_emitter_burst(e, count): return _lib.fw_emitter_burst(e, count)
_lib.fw_emitter_clear.argtypes = [ctypes.c_uint32]
_lib.fw_emitter_clear.restype = None
def fw_emitter_clear(e): return _lib.fw_emitter_clear(e)
_lib.fw_emitter_count.argtypes = [ctypes.c_uint32]
_lib.fw_emitter_count.restype = ctypes.c_int32
def fw_emitter_count(e): return _lib.fw_emitter_count(e)
_lib.fw_emitter_draw.argtypes = [ctypes.c_uint32]
_lib.fw_emitter_draw.restype = None
def fw_emitter_draw(e): return _lib.fw_emitter_draw(e)
# fw_tween.h
_lib.fw_ease.argtypes = [ctypes.c_int32, ctypes.c_float]
_lib.fw_ease.restype = ctypes.c_float
def fw_ease(ease, t): return _lib.fw_ease(ease, t)
_lib.fw_tween_create.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_int32, ctypes.c_int32]
_lib.fw_tween_create.restype = ctypes.c_uint32
def fw_tween_create(from_, to, seconds, ease, repeat): return _lib.fw_tween_create(from_, to, seconds, ease, repeat)
_lib.fw_tween_free.argtypes = [ctypes.c_uint32]
_lib.fw_tween_free.restype = None
def fw_tween_free(tween): return _lib.fw_tween_free(tween)
_lib.fw_tween_value.argtypes = [ctypes.c_uint32]
_lib.fw_tween_value.restype = ctypes.c_float
def fw_tween_value(tween): return _lib.fw_tween_value(tween)
_lib.fw_tween_progress.argtypes = [ctypes.c_uint32]
_lib.fw_tween_progress.restype = ctypes.c_float
def fw_tween_progress(tween): return _lib.fw_tween_progress(tween)
_lib.fw_tween_done.argtypes = [ctypes.c_uint32]
_lib.fw_tween_done.restype = ctypes.c_int32
def fw_tween_done(tween): return _lib.fw_tween_done(tween)
_lib.fw_tween_restart.argtypes = [ctypes.c_uint32]
_lib.fw_tween_restart.restype = None
def fw_tween_restart(tween): return _lib.fw_tween_restart(tween)
_lib.fw_tween_set_delay.argtypes = [ctypes.c_uint32, ctypes.c_float]
_lib.fw_tween_set_delay.restype = None
def fw_tween_set_delay(tween, seconds): return _lib.fw_tween_set_delay(tween, seconds)
_lib.fw_tween_set_range.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_tween_set_range.restype = None
def fw_tween_set_range(tween, from_, to): return _lib.fw_tween_set_range(tween, from_, to)
# fw_tilemap.h
_lib.fw_tilemap_load.argtypes = [ctypes.c_char_p]
_lib.fw_tilemap_load.restype = ctypes.c_uint32
def fw_tilemap_load(tmx_path): return _lib.fw_tilemap_load(_s(tmx_path))
_lib.fw_tilemap_load_ldtk.argtypes = [ctypes.c_char_p, ctypes.c_char_p]
_lib.fw_tilemap_load_ldtk.restype = ctypes.c_uint32
def fw_tilemap_load_ldtk(ldtk_path, level): return _lib.fw_tilemap_load_ldtk(_s(ldtk_path), _s(level))
_lib.fw_tilemap_free.argtypes = [ctypes.c_uint32]
_lib.fw_tilemap_free.restype = None
def fw_tilemap_free(map): return _lib.fw_tilemap_free(map)
_lib.fw_tilemap_width.argtypes = [ctypes.c_uint32]
_lib.fw_tilemap_width.restype = ctypes.c_int32
def fw_tilemap_width(map): return _lib.fw_tilemap_width(map)
_lib.fw_tilemap_height.argtypes = [ctypes.c_uint32]
_lib.fw_tilemap_height.restype = ctypes.c_int32
def fw_tilemap_height(map): return _lib.fw_tilemap_height(map)
_lib.fw_tilemap_cols.argtypes = [ctypes.c_uint32]
_lib.fw_tilemap_cols.restype = ctypes.c_int32
def fw_tilemap_cols(map): return _lib.fw_tilemap_cols(map)
_lib.fw_tilemap_rows.argtypes = [ctypes.c_uint32]
_lib.fw_tilemap_rows.restype = ctypes.c_int32
def fw_tilemap_rows(map): return _lib.fw_tilemap_rows(map)
_lib.fw_tilemap_tile_width.argtypes = [ctypes.c_uint32]
_lib.fw_tilemap_tile_width.restype = ctypes.c_int32
def fw_tilemap_tile_width(map): return _lib.fw_tilemap_tile_width(map)
_lib.fw_tilemap_tile_height.argtypes = [ctypes.c_uint32]
_lib.fw_tilemap_tile_height.restype = ctypes.c_int32
def fw_tilemap_tile_height(map): return _lib.fw_tilemap_tile_height(map)
_lib.fw_tilemap_draw.argtypes = [ctypes.c_uint32]
_lib.fw_tilemap_draw.restype = None
def fw_tilemap_draw(map): return _lib.fw_tilemap_draw(map)
_lib.fw_tilemap_draw_layer.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_tilemap_draw_layer.restype = None
def fw_tilemap_draw_layer(map, layer): return _lib.fw_tilemap_draw_layer(map, layer)
_lib.fw_tilemap_draw_layer_sorted.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_tilemap_draw_layer_sorted.restype = None
def fw_tilemap_draw_layer_sorted(map, layer): return _lib.fw_tilemap_draw_layer_sorted(map, layer)
_lib.fw_tilemap_is_isometric.argtypes = [ctypes.c_uint32]
_lib.fw_tilemap_is_isometric.restype = ctypes.c_int32
def fw_tilemap_is_isometric(map): return _lib.fw_tilemap_is_isometric(map)
_lib.fw_tilemap_layer_count.argtypes = [ctypes.c_uint32]
_lib.fw_tilemap_layer_count.restype = ctypes.c_int32
def fw_tilemap_layer_count(map): return _lib.fw_tilemap_layer_count(map)
_lib.fw_tilemap_layer_find.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_tilemap_layer_find.restype = ctypes.c_int32
def fw_tilemap_layer_find(map, name): return _lib.fw_tilemap_layer_find(map, _s(name))
_lib.fw_tilemap_layer_name.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_tilemap_layer_name.restype = ctypes.c_char_p
def fw_tilemap_layer_name(map, layer): return (_lib.fw_tilemap_layer_name(map, layer) or b'').decode('utf-8')
_lib.fw_tilemap_layer_set_visible.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_tilemap_layer_set_visible.restype = None
def fw_tilemap_layer_set_visible(map, layer, visible): return _lib.fw_tilemap_layer_set_visible(map, layer, visible)
_lib.fw_tilemap_get.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_tilemap_get.restype = ctypes.c_int32
def fw_tilemap_get(map, layer, col, row): return _lib.fw_tilemap_get(map, layer, col, row)
_lib.fw_tilemap_set.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_tilemap_set.restype = None
def fw_tilemap_set(map, layer, col, row, gid): return _lib.fw_tilemap_set(map, layer, col, row, gid)
_lib.fw_tilemap_get_at.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_float, ctypes.c_float]
_lib.fw_tilemap_get_at.restype = ctypes.c_int32
def fw_tilemap_get_at(map, layer, world_x, world_y): return _lib.fw_tilemap_get_at(map, layer, world_x, world_y)
_lib.fw_tilemap_layer_to_grid.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_tilemap_layer_to_grid.restype = ctypes.c_uint32
def fw_tilemap_layer_to_grid(map, layer): return _lib.fw_tilemap_layer_to_grid(map, layer)
_lib.fw_tilemap_object_count.argtypes = [ctypes.c_uint32]
_lib.fw_tilemap_object_count.restype = ctypes.c_int32
def fw_tilemap_object_count(map): return _lib.fw_tilemap_object_count(map)
_lib.fw_tilemap_object_find.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_tilemap_object_find.restype = ctypes.c_int32
def fw_tilemap_object_find(map, name): return _lib.fw_tilemap_object_find(map, _s(name))
_lib.fw_tilemap_object_name.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_tilemap_object_name.restype = ctypes.c_char_p
def fw_tilemap_object_name(map, index): return (_lib.fw_tilemap_object_name(map, index) or b'').decode('utf-8')
_lib.fw_tilemap_object_type.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_tilemap_object_type.restype = ctypes.c_char_p
def fw_tilemap_object_type(map, index): return (_lib.fw_tilemap_object_type(map, index) or b'').decode('utf-8')
_lib.fw_tilemap_object_x.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_tilemap_object_x.restype = ctypes.c_float
def fw_tilemap_object_x(map, index): return _lib.fw_tilemap_object_x(map, index)
_lib.fw_tilemap_object_y.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_tilemap_object_y.restype = ctypes.c_float
def fw_tilemap_object_y(map, index): return _lib.fw_tilemap_object_y(map, index)
_lib.fw_tilemap_object_w.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_tilemap_object_w.restype = ctypes.c_float
def fw_tilemap_object_w(map, index): return _lib.fw_tilemap_object_w(map, index)
_lib.fw_tilemap_object_h.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_tilemap_object_h.restype = ctypes.c_float
def fw_tilemap_object_h(map, index): return _lib.fw_tilemap_object_h(map, index)
_lib.fw_tilemap_object_col.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_tilemap_object_col.restype = ctypes.c_float
def fw_tilemap_object_col(map, index): return _lib.fw_tilemap_object_col(map, index)
_lib.fw_tilemap_object_row.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_tilemap_object_row.restype = ctypes.c_float
def fw_tilemap_object_row(map, index): return _lib.fw_tilemap_object_row(map, index)
_lib.fw_tilemap_property.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_tilemap_property.restype = ctypes.c_char_p
def fw_tilemap_property(map, name): return (_lib.fw_tilemap_property(map, _s(name)) or b'').decode('utf-8')
_lib.fw_tilemap_layer_property.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_char_p]
_lib.fw_tilemap_layer_property.restype = ctypes.c_char_p
def fw_tilemap_layer_property(map, layer, name): return (_lib.fw_tilemap_layer_property(map, layer, _s(name)) or b'').decode('utf-8')
_lib.fw_tilemap_object_property.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_char_p]
_lib.fw_tilemap_object_property.restype = ctypes.c_char_p
def fw_tilemap_object_property(map, index, name): return (_lib.fw_tilemap_object_property(map, index, _s(name)) or b'').decode('utf-8')
_lib.fw_tilemap_tile_property.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_char_p]
_lib.fw_tilemap_tile_property.restype = ctypes.c_char_p
def fw_tilemap_tile_property(map, gid, name): return (_lib.fw_tilemap_tile_property(map, gid, _s(name)) or b'').decode('utf-8')
_lib.fw_tilemap_tile_frame.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_tilemap_tile_frame.restype = ctypes.c_int32
def fw_tilemap_tile_frame(map, gid): return _lib.fw_tilemap_tile_frame(map, gid)
_lib.fw_tilemap_set_tile_shape.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_tilemap_set_tile_shape.restype = None
def fw_tilemap_set_tile_shape(map, gid, shape): return _lib.fw_tilemap_set_tile_shape(map, gid, shape)
_lib.fw_tilemap_tile_shape.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_tilemap_tile_shape.restype = ctypes.c_int32
def fw_tilemap_tile_shape(map, gid): return _lib.fw_tilemap_tile_shape(map, gid)
# fw_physics.h
_lib.fw_body_create.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_body_create.restype = ctypes.c_uint32
def fw_body_create(x, y, w, h): return _lib.fw_body_create(x, y, w, h)
_lib.fw_body_free.argtypes = [ctypes.c_uint32]
_lib.fw_body_free.restype = None
def fw_body_free(body): return _lib.fw_body_free(body)
_lib.fw_body_set_position.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_body_set_position.restype = None
def fw_body_set_position(body, x, y): return _lib.fw_body_set_position(body, x, y)
_lib.fw_body_x.argtypes = [ctypes.c_uint32]
_lib.fw_body_x.restype = ctypes.c_float
def fw_body_x(body): return _lib.fw_body_x(body)
_lib.fw_body_y.argtypes = [ctypes.c_uint32]
_lib.fw_body_y.restype = ctypes.c_float
def fw_body_y(body): return _lib.fw_body_y(body)
_lib.fw_body_render_x.argtypes = [ctypes.c_uint32]
_lib.fw_body_render_x.restype = ctypes.c_float
def fw_body_render_x(body): return _lib.fw_body_render_x(body)
_lib.fw_body_render_y.argtypes = [ctypes.c_uint32]
_lib.fw_body_render_y.restype = ctypes.c_float
def fw_body_render_y(body): return _lib.fw_body_render_y(body)
_lib.fw_body_w.argtypes = [ctypes.c_uint32]
_lib.fw_body_w.restype = ctypes.c_float
def fw_body_w(body): return _lib.fw_body_w(body)
_lib.fw_body_h.argtypes = [ctypes.c_uint32]
_lib.fw_body_h.restype = ctypes.c_float
def fw_body_h(body): return _lib.fw_body_h(body)
_lib.fw_body_set_velocity.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_body_set_velocity.restype = None
def fw_body_set_velocity(body, vx, vy): return _lib.fw_body_set_velocity(body, vx, vy)
_lib.fw_body_set_velocity_x.argtypes = [ctypes.c_uint32, ctypes.c_float]
_lib.fw_body_set_velocity_x.restype = None
def fw_body_set_velocity_x(body, vx): return _lib.fw_body_set_velocity_x(body, vx)
_lib.fw_body_set_velocity_y.argtypes = [ctypes.c_uint32, ctypes.c_float]
_lib.fw_body_set_velocity_y.restype = None
def fw_body_set_velocity_y(body, vy): return _lib.fw_body_set_velocity_y(body, vy)
_lib.fw_body_vx.argtypes = [ctypes.c_uint32]
_lib.fw_body_vx.restype = ctypes.c_float
def fw_body_vx(body): return _lib.fw_body_vx(body)
_lib.fw_body_vy.argtypes = [ctypes.c_uint32]
_lib.fw_body_vy.restype = ctypes.c_float
def fw_body_vy(body): return _lib.fw_body_vy(body)
_lib.fw_body_set_gravity.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_body_set_gravity.restype = None
def fw_body_set_gravity(body, gravity, max_fall_speed): return _lib.fw_body_set_gravity(body, gravity, max_fall_speed)
_lib.fw_body_set_tilemap.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_body_set_tilemap.restype = None
def fw_body_set_tilemap(body, map, solid_layer, oneway_layer): return _lib.fw_body_set_tilemap(body, map, solid_layer, oneway_layer)
_lib.fw_body_drop_through.argtypes = [ctypes.c_uint32]
_lib.fw_body_drop_through.restype = None
def fw_body_drop_through(body): return _lib.fw_body_drop_through(body)
_lib.fw_body_set_jump_assist.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_body_set_jump_assist.restype = None
def fw_body_set_jump_assist(body, coyote_seconds, buffer_seconds): return _lib.fw_body_set_jump_assist(body, coyote_seconds, buffer_seconds)
_lib.fw_body_jump.argtypes = [ctypes.c_uint32, ctypes.c_float]
_lib.fw_body_jump.restype = None
def fw_body_jump(body, speed): return _lib.fw_body_jump(body, speed)
_lib.fw_body_cut_jump.argtypes = [ctypes.c_uint32, ctypes.c_float]
_lib.fw_body_cut_jump.restype = None
def fw_body_cut_jump(body, factor): return _lib.fw_body_cut_jump(body, factor)
_lib.fw_body_jumped.argtypes = [ctypes.c_uint32]
_lib.fw_body_jumped.restype = ctypes.c_int32
def fw_body_jumped(body): return _lib.fw_body_jumped(body)
_lib.fw_body_set_ladder_layer.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_body_set_ladder_layer.restype = None
def fw_body_set_ladder_layer(body, layer): return _lib.fw_body_set_ladder_layer(body, layer)
_lib.fw_body_on_ladder.argtypes = [ctypes.c_uint32]
_lib.fw_body_on_ladder.restype = ctypes.c_int32
def fw_body_on_ladder(body): return _lib.fw_body_on_ladder(body)
_lib.fw_body_ladder_x.argtypes = [ctypes.c_uint32]
_lib.fw_body_ladder_x.restype = ctypes.c_float
def fw_body_ladder_x(body): return _lib.fw_body_ladder_x(body)
_lib.fw_body_set_climbing.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_body_set_climbing.restype = None
def fw_body_set_climbing(body, climbing): return _lib.fw_body_set_climbing(body, climbing)
_lib.fw_body_is_climbing.argtypes = [ctypes.c_uint32]
_lib.fw_body_is_climbing.restype = ctypes.c_int32
def fw_body_is_climbing(body): return _lib.fw_body_is_climbing(body)
_lib.fw_body_dash.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_body_dash.restype = None
def fw_body_dash(body, vx, vy, seconds): return _lib.fw_body_dash(body, vx, vy, seconds)
_lib.fw_body_is_dashing.argtypes = [ctypes.c_uint32]
_lib.fw_body_is_dashing.restype = ctypes.c_int32
def fw_body_is_dashing(body): return _lib.fw_body_is_dashing(body)
_lib.fw_body_on_slope.argtypes = [ctypes.c_uint32]
_lib.fw_body_on_slope.restype = ctypes.c_int32
def fw_body_on_slope(body): return _lib.fw_body_on_slope(body)
_lib.fw_body_on_floor.argtypes = [ctypes.c_uint32]
_lib.fw_body_on_floor.restype = ctypes.c_int32
def fw_body_on_floor(body): return _lib.fw_body_on_floor(body)
_lib.fw_body_on_ceiling.argtypes = [ctypes.c_uint32]
_lib.fw_body_on_ceiling.restype = ctypes.c_int32
def fw_body_on_ceiling(body): return _lib.fw_body_on_ceiling(body)
_lib.fw_body_on_wall.argtypes = [ctypes.c_uint32]
_lib.fw_body_on_wall.restype = ctypes.c_int32
def fw_body_on_wall(body): return _lib.fw_body_on_wall(body)
_lib.fw_body_overlaps.argtypes = [ctypes.c_uint32, ctypes.c_uint32]
_lib.fw_body_overlaps.restype = ctypes.c_int32
def fw_body_overlaps(a, b): return _lib.fw_body_overlaps(a, b)
# fw_collision.h
_lib.fw_body_set_solid.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_body_set_solid.restype = None
def fw_body_set_solid(body, mode): return _lib.fw_body_set_solid(body, mode)
_lib.fw_body_set_layers.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_uint32]
_lib.fw_body_set_layers.restype = None
def fw_body_set_layers(body, layer, mask): return _lib.fw_body_set_layers(body, layer, mask)
_lib.fw_body_set_tag.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_body_set_tag.restype = None
def fw_body_set_tag(body, tag): return _lib.fw_body_set_tag(body, tag)
_lib.fw_body_tag.argtypes = [ctypes.c_uint32]
_lib.fw_body_tag.restype = ctypes.c_int32
def fw_body_tag(body): return _lib.fw_body_tag(body)
_lib.fw_body_ground.argtypes = [ctypes.c_uint32]
_lib.fw_body_ground.restype = ctypes.c_uint32
def fw_body_ground(body): return _lib.fw_body_ground(body)
_lib.fw_body_contact_count.argtypes = [ctypes.c_uint32]
_lib.fw_body_contact_count.restype = ctypes.c_int32
def fw_body_contact_count(body): return _lib.fw_body_contact_count(body)
_lib.fw_body_contact.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_body_contact.restype = ctypes.c_uint32
def fw_body_contact(body, index): return _lib.fw_body_contact(body, index)
_lib.fw_body_contact_began.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_body_contact_began.restype = ctypes.c_int32
def fw_body_contact_began(body, index): return _lib.fw_body_contact_began(body, index)
_lib.fw_body_find_contact.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_body_find_contact.restype = ctypes.c_uint32
def fw_body_find_contact(body, tag): return _lib.fw_body_find_contact(body, tag)
_lib.fw_body_touching.argtypes = [ctypes.c_uint32, ctypes.c_uint32]
_lib.fw_body_touching.restype = ctypes.c_int32
def fw_body_touching(a, b): return _lib.fw_body_touching(a, b)
# fw_action.h
_lib.fw_action_bind_key.argtypes = [ctypes.c_char_p, ctypes.c_int32]
_lib.fw_action_bind_key.restype = None
def fw_action_bind_key(action, key): return _lib.fw_action_bind_key(_s(action), key)
_lib.fw_action_bind_mouse.argtypes = [ctypes.c_char_p, ctypes.c_int32]
_lib.fw_action_bind_mouse.restype = None
def fw_action_bind_mouse(action, button): return _lib.fw_action_bind_mouse(_s(action), button)
_lib.fw_action_bind_pad.argtypes = [ctypes.c_char_p, ctypes.c_int32]
_lib.fw_action_bind_pad.restype = None
def fw_action_bind_pad(action, button): return _lib.fw_action_bind_pad(_s(action), button)
_lib.fw_action_bind_axis.argtypes = [ctypes.c_char_p, ctypes.c_int32, ctypes.c_float]
_lib.fw_action_bind_axis.restype = None
def fw_action_bind_axis(action, axis, direction): return _lib.fw_action_bind_axis(_s(action), axis, direction)
_lib.fw_action_bind_wheel.argtypes = [ctypes.c_char_p, ctypes.c_float]
_lib.fw_action_bind_wheel.restype = None
def fw_action_bind_wheel(action, direction): return _lib.fw_action_bind_wheel(_s(action), direction)
_lib.fw_action_bind_mouse_mod.argtypes = [ctypes.c_char_p, ctypes.c_int32, ctypes.c_int32]
_lib.fw_action_bind_mouse_mod.restype = None
def fw_action_bind_mouse_mod(action, button, modifier_key): return _lib.fw_action_bind_mouse_mod(_s(action), button, modifier_key)
_lib.fw_action_clear.argtypes = [ctypes.c_char_p]
_lib.fw_action_clear.restype = None
def fw_action_clear(action): return _lib.fw_action_clear(_s(action))
_lib.fw_action_binding_count.argtypes = [ctypes.c_char_p]
_lib.fw_action_binding_count.restype = ctypes.c_int32
def fw_action_binding_count(action): return _lib.fw_action_binding_count(_s(action))
_lib.fw_action_down.argtypes = [ctypes.c_char_p]
_lib.fw_action_down.restype = ctypes.c_int32
def fw_action_down(action): return _lib.fw_action_down(_s(action))
_lib.fw_action_pressed.argtypes = [ctypes.c_char_p]
_lib.fw_action_pressed.restype = ctypes.c_int32
def fw_action_pressed(action): return _lib.fw_action_pressed(_s(action))
_lib.fw_action_released.argtypes = [ctypes.c_char_p]
_lib.fw_action_released.restype = ctypes.c_int32
def fw_action_released(action): return _lib.fw_action_released(_s(action))
_lib.fw_action_value.argtypes = [ctypes.c_char_p]
_lib.fw_action_value.restype = ctypes.c_float
def fw_action_value(action): return _lib.fw_action_value(_s(action))
_lib.fw_action_axis.argtypes = [ctypes.c_char_p, ctypes.c_char_p]
_lib.fw_action_axis.restype = ctypes.c_float
def fw_action_axis(negative, positive): return _lib.fw_action_axis(_s(negative), _s(positive))
_lib.fw_action_held_time.argtypes = [ctypes.c_char_p]
_lib.fw_action_held_time.restype = ctypes.c_float
def fw_action_held_time(action): return _lib.fw_action_held_time(_s(action))
_lib.fw_action_held.argtypes = [ctypes.c_char_p, ctypes.c_float]
_lib.fw_action_held.restype = ctypes.c_int32
def fw_action_held(action, seconds): return _lib.fw_action_held(_s(action), seconds)
_lib.fw_action_tapped.argtypes = [ctypes.c_char_p, ctypes.c_float]
_lib.fw_action_tapped.restype = ctypes.c_int32
def fw_action_tapped(action, max_seconds): return _lib.fw_action_tapped(_s(action), max_seconds)
_lib.fw_action_double.argtypes = [ctypes.c_char_p, ctypes.c_float]
_lib.fw_action_double.restype = ctypes.c_int32
def fw_action_double(action, window_seconds): return _lib.fw_action_double(_s(action), window_seconds)
_lib.fw_action_count.argtypes = []
_lib.fw_action_count.restype = ctypes.c_int32
def fw_action_count(): return _lib.fw_action_count()
_lib.fw_action_name.argtypes = [ctypes.c_int32]
_lib.fw_action_name.restype = ctypes.c_char_p
def fw_action_name(index): return (_lib.fw_action_name(index) or b'').decode('utf-8')
_lib.fw_action_binding_name.argtypes = [ctypes.c_char_p, ctypes.c_int32]
_lib.fw_action_binding_name.restype = ctypes.c_char_p
def fw_action_binding_name(action, index): return (_lib.fw_action_binding_name(_s(action), index) or b'').decode('utf-8')
_lib.fw_action_get_bindings.argtypes = [ctypes.c_char_p]
_lib.fw_action_get_bindings.restype = ctypes.c_char_p
def fw_action_get_bindings(action): return (_lib.fw_action_get_bindings(_s(action)) or b'').decode('utf-8')
_lib.fw_action_set_bindings.argtypes = [ctypes.c_char_p, ctypes.c_char_p]
_lib.fw_action_set_bindings.restype = ctypes.c_int32
def fw_action_set_bindings(action, text): return _lib.fw_action_set_bindings(_s(action), _s(text))
_lib.fw_action_listen.argtypes = [ctypes.c_char_p]
_lib.fw_action_listen.restype = None
def fw_action_listen(action): return _lib.fw_action_listen(_s(action))
_lib.fw_action_listening.argtypes = []
_lib.fw_action_listening.restype = ctypes.c_char_p
def fw_action_listening(): return (_lib.fw_action_listening() or b'').decode('utf-8')
_lib.fw_action_listen_cancel.argtypes = []
_lib.fw_action_listen_cancel.restype = None
def fw_action_listen_cancel(): return _lib.fw_action_listen_cancel()
_lib.fw_key_name.argtypes = [ctypes.c_int32]
_lib.fw_key_name.restype = ctypes.c_char_p
def fw_key_name(key): return (_lib.fw_key_name(key) or b'').decode('utf-8')
_lib.fw_mouse_button_name.argtypes = [ctypes.c_int32]
_lib.fw_mouse_button_name.restype = ctypes.c_char_p
def fw_mouse_button_name(button): return (_lib.fw_mouse_button_name(button) or b'').decode('utf-8')
_lib.fw_pad_button_name.argtypes = [ctypes.c_int32]
_lib.fw_pad_button_name.restype = ctypes.c_char_p
def fw_pad_button_name(button): return (_lib.fw_pad_button_name(button) or b'').decode('utf-8')
# fw_anim.h
_lib.fw_anim_create.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_anim_create.restype = ctypes.c_uint32
def fw_anim_create(sheet, frame_w, frame_h): return _lib.fw_anim_create(sheet, frame_w, frame_h)
_lib.fw_anim_free.argtypes = [ctypes.c_uint32]
_lib.fw_anim_free.restype = None
def fw_anim_free(anim): return _lib.fw_anim_free(anim)
_lib.fw_anim_add.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_int32, ctypes.c_int32, ctypes.c_float, ctypes.c_int32]
_lib.fw_anim_add.restype = None
def fw_anim_add(anim, name, first_frame, frame_count, fps, loop): return _lib.fw_anim_add(anim, _s(name), first_frame, frame_count, fps, loop)
_lib.fw_anim_add_frames.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_float, ctypes.c_int32]
_lib.fw_anim_add_frames.restype = None
def fw_anim_add_frames(anim, name, frames, fps, loop): return _lib.fw_anim_add_frames(anim, _s(name), _s(frames), fps, loop)
_lib.fw_anim_play.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_anim_play.restype = None
def fw_anim_play(anim, name): return _lib.fw_anim_play(anim, _s(name))
_lib.fw_anim_restart.argtypes = [ctypes.c_uint32]
_lib.fw_anim_restart.restype = None
def fw_anim_restart(anim): return _lib.fw_anim_restart(anim)
_lib.fw_anim_sync.argtypes = [ctypes.c_uint32, ctypes.c_uint32]
_lib.fw_anim_sync.restype = None
def fw_anim_sync(follower, leader): return _lib.fw_anim_sync(follower, leader)
_lib.fw_anim_set_speed.argtypes = [ctypes.c_uint32, ctypes.c_float]
_lib.fw_anim_set_speed.restype = None
def fw_anim_set_speed(anim, multiplier): return _lib.fw_anim_set_speed(anim, multiplier)
_lib.fw_anim_set_progress.argtypes = [ctypes.c_uint32, ctypes.c_float]
_lib.fw_anim_set_progress.restype = None
def fw_anim_set_progress(anim, progress): return _lib.fw_anim_set_progress(anim, progress)
_lib.fw_anim_progress.argtypes = [ctypes.c_uint32]
_lib.fw_anim_progress.restype = ctypes.c_float
def fw_anim_progress(anim): return _lib.fw_anim_progress(anim)
_lib.fw_anim_length.argtypes = [ctypes.c_uint32]
_lib.fw_anim_length.restype = ctypes.c_float
def fw_anim_length(anim): return _lib.fw_anim_length(anim)
_lib.fw_anim_current.argtypes = [ctypes.c_uint32]
_lib.fw_anim_current.restype = ctypes.c_char_p
def fw_anim_current(anim): return (_lib.fw_anim_current(anim) or b'').decode('utf-8')
_lib.fw_anim_finished.argtypes = [ctypes.c_uint32]
_lib.fw_anim_finished.restype = ctypes.c_int32
def fw_anim_finished(anim): return _lib.fw_anim_finished(anim)
_lib.fw_anim_frame.argtypes = [ctypes.c_uint32]
_lib.fw_anim_frame.restype = ctypes.c_int32
def fw_anim_frame(anim): return _lib.fw_anim_frame(anim)
_lib.fw_anim_draw.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float, ctypes.c_int32]
_lib.fw_anim_draw.restype = None
def fw_anim_draw(anim, x, y, flip): return _lib.fw_anim_draw(anim, x, y, flip)
_lib.fw_anim_attach.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_int32]
_lib.fw_anim_attach.restype = ctypes.c_int32
def fw_anim_attach(base, part, depth): return _lib.fw_anim_attach(base, part, depth)
_lib.fw_anim_detach.argtypes = [ctypes.c_uint32, ctypes.c_uint32]
_lib.fw_anim_detach.restype = None
def fw_anim_detach(base, part): return _lib.fw_anim_detach(base, part)
_lib.fw_anim_detach_all.argtypes = [ctypes.c_uint32]
_lib.fw_anim_detach_all.restype = None
def fw_anim_detach_all(base): return _lib.fw_anim_detach_all(base)
_lib.fw_anim_attached_count.argtypes = [ctypes.c_uint32]
_lib.fw_anim_attached_count.restype = ctypes.c_int32
def fw_anim_attached_count(base): return _lib.fw_anim_attached_count(base)
_lib.fw_anim_set_tint.argtypes = [ctypes.c_uint32, ctypes.c_uint32]
_lib.fw_anim_set_tint.restype = None
def fw_anim_set_tint(anim, color): return _lib.fw_anim_set_tint(anim, color)
_lib.fw_anim_tint.argtypes = [ctypes.c_uint32]
_lib.fw_anim_tint.restype = ctypes.c_uint32
def fw_anim_tint(anim): return _lib.fw_anim_tint(anim)
_lib.fw_anim_set_scale.argtypes = [ctypes.c_uint32, ctypes.c_float]
_lib.fw_anim_set_scale.restype = None
def fw_anim_set_scale(anim, scale): return _lib.fw_anim_set_scale(anim, scale)
_lib.fw_anim_scale.argtypes = [ctypes.c_uint32]
_lib.fw_anim_scale.restype = ctypes.c_float
def fw_anim_scale(anim): return _lib.fw_anim_scale(anim)
_lib.fw_anim_set_origin.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_anim_set_origin.restype = None
def fw_anim_set_origin(anim, x, y): return _lib.fw_anim_set_origin(anim, x, y)
_lib.fw_anim_origin_x.argtypes = [ctypes.c_uint32]
_lib.fw_anim_origin_x.restype = ctypes.c_float
def fw_anim_origin_x(anim): return _lib.fw_anim_origin_x(anim)
_lib.fw_anim_origin_y.argtypes = [ctypes.c_uint32]
_lib.fw_anim_origin_y.restype = ctypes.c_float
def fw_anim_origin_y(anim): return _lib.fw_anim_origin_y(anim)
_lib.fw_anim_frame_width.argtypes = [ctypes.c_uint32]
_lib.fw_anim_frame_width.restype = ctypes.c_int32
def fw_anim_frame_width(anim): return _lib.fw_anim_frame_width(anim)
_lib.fw_anim_frame_height.argtypes = [ctypes.c_uint32]
_lib.fw_anim_frame_height.restype = ctypes.c_int32
def fw_anim_frame_height(anim): return _lib.fw_anim_frame_height(anim)
_lib.fw_anim_set_loop.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_int32]
_lib.fw_anim_set_loop.restype = None
def fw_anim_set_loop(anim, name, loop): return _lib.fw_anim_set_loop(anim, _s(name), loop)
_lib.fw_anim_frame_index.argtypes = [ctypes.c_uint32]
_lib.fw_anim_frame_index.restype = ctypes.c_int32
def fw_anim_frame_index(anim): return _lib.fw_anim_frame_index(anim)
_lib.fw_anim_frame_changed.argtypes = [ctypes.c_uint32]
_lib.fw_anim_frame_changed.restype = ctypes.c_int32
def fw_anim_frame_changed(anim): return _lib.fw_anim_frame_changed(anim)
_lib.fw_anim_load_aseprite.argtypes = [ctypes.c_char_p]
_lib.fw_anim_load_aseprite.restype = ctypes.c_uint32
def fw_anim_load_aseprite(json_path): return _lib.fw_anim_load_aseprite(_s(json_path))
_lib.fw_anim_create_from_data.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_anim_create_from_data.restype = ctypes.c_uint32
def fw_anim_create_from_data(sheet, data, path): return _lib.fw_anim_create_from_data(sheet, data, _s(path))
_lib.fw_anim_copy.argtypes = [ctypes.c_uint32]
_lib.fw_anim_copy.restype = ctypes.c_uint32
def fw_anim_copy(anim): return _lib.fw_anim_copy(anim)
_lib.fw_anim_slice_has.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_anim_slice_has.restype = ctypes.c_int32
def fw_anim_slice_has(anim, name): return _lib.fw_anim_slice_has(anim, _s(name))
_lib.fw_anim_slice_x.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_anim_slice_x.restype = ctypes.c_float
def fw_anim_slice_x(anim, name): return _lib.fw_anim_slice_x(anim, _s(name))
_lib.fw_anim_slice_y.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_anim_slice_y.restype = ctypes.c_float
def fw_anim_slice_y(anim, name): return _lib.fw_anim_slice_y(anim, _s(name))
_lib.fw_anim_slice_w.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_anim_slice_w.restype = ctypes.c_float
def fw_anim_slice_w(anim, name): return _lib.fw_anim_slice_w(anim, _s(name))
_lib.fw_anim_slice_h.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_anim_slice_h.restype = ctypes.c_float
def fw_anim_slice_h(anim, name): return _lib.fw_anim_slice_h(anim, _s(name))
_lib.fw_anim_set_directions.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_anim_set_directions.restype = None
def fw_anim_set_directions(anim, row_order): return _lib.fw_anim_set_directions(anim, _s(row_order))
_lib.fw_anim_add_directional.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_int32, ctypes.c_int32, ctypes.c_int32, ctypes.c_float, ctypes.c_int32]
_lib.fw_anim_add_directional.restype = None
def fw_anim_add_directional(anim, name, first_row, first_col, frame_count, fps, loop): return _lib.fw_anim_add_directional(anim, _s(name), first_row, first_col, frame_count, fps, loop)
_lib.fw_anim_face.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_anim_face.restype = None
def fw_anim_face(anim, dx, dy): return _lib.fw_anim_face(anim, dx, dy)
_lib.fw_anim_set_angle.argtypes = [ctypes.c_uint32, ctypes.c_float]
_lib.fw_anim_set_angle.restype = None
def fw_anim_set_angle(anim, degrees): return _lib.fw_anim_set_angle(anim, degrees)
_lib.fw_anim_set_direction.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_anim_set_direction.restype = None
def fw_anim_set_direction(anim, dir): return _lib.fw_anim_set_direction(anim, dir)
_lib.fw_anim_direction.argtypes = [ctypes.c_uint32]
_lib.fw_anim_direction.restype = ctypes.c_int32
def fw_anim_direction(anim): return _lib.fw_anim_direction(anim)
_lib.fw_anim_flip.argtypes = [ctypes.c_uint32]
_lib.fw_anim_flip.restype = ctypes.c_int32
def fw_anim_flip(anim): return _lib.fw_anim_flip(anim)
# fw_debug.h
_lib.fw_debug_set_enabled.argtypes = [ctypes.c_int32]
_lib.fw_debug_set_enabled.restype = None
def fw_debug_set_enabled(enabled): return _lib.fw_debug_set_enabled(enabled)
_lib.fw_debug_is_enabled.argtypes = []
_lib.fw_debug_is_enabled.restype = ctypes.c_int32
def fw_debug_is_enabled(): return _lib.fw_debug_is_enabled()
_lib.fw_debug_set_key.argtypes = [ctypes.c_int32]
_lib.fw_debug_set_key.restype = None
def fw_debug_set_key(key): return _lib.fw_debug_set_key(key)
# fw_ui.h
_lib.fw_ui_set_font.argtypes = [ctypes.c_uint32]
_lib.fw_ui_set_font.restype = None
def fw_ui_set_font(font): return _lib.fw_ui_set_font(font)
_lib.fw_ui_set_color.argtypes = [ctypes.c_int32, ctypes.c_uint32]
_lib.fw_ui_set_color.restype = None
def fw_ui_set_color(slot, color): return _lib.fw_ui_set_color(slot, color)
_lib.fw_ui_set_image.argtypes = [ctypes.c_int32, ctypes.c_uint32, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_ui_set_image.restype = None
def fw_ui_set_image(slot, tex, src_x, src_y, src_w, src_h, border): return _lib.fw_ui_set_image(slot, tex, src_x, src_y, src_w, src_h, border)
_lib.fw_ui_begin.argtypes = [ctypes.c_char_p, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_ui_begin.restype = None
def fw_ui_begin(title, x, y, width): return _lib.fw_ui_begin(_s(title), x, y, width)
_lib.fw_ui_end.argtypes = []
_lib.fw_ui_end.restype = None
def fw_ui_end(): return _lib.fw_ui_end()
_lib.fw_ui_columns.argtypes = [ctypes.c_int32]
_lib.fw_ui_columns.restype = None
def fw_ui_columns(count): return _lib.fw_ui_columns(count)
_lib.fw_ui_row_height.argtypes = []
_lib.fw_ui_row_height.restype = ctypes.c_float
def fw_ui_row_height(): return _lib.fw_ui_row_height()
_lib.fw_ui_space.argtypes = [ctypes.c_float]
_lib.fw_ui_space.restype = None
def fw_ui_space(pixels): return _lib.fw_ui_space(pixels)
_lib.fw_ui_window_begin.argtypes = [ctypes.c_char_p, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_ui_window_begin.restype = ctypes.c_int32
def fw_ui_window_begin(title, x, y, width): return _lib.fw_ui_window_begin(_s(title), x, y, width)
_lib.fw_ui_scroll_begin.argtypes = [ctypes.c_float]
_lib.fw_ui_scroll_begin.restype = None
def fw_ui_scroll_begin(height): return _lib.fw_ui_scroll_begin(height)
_lib.fw_ui_scroll_end.argtypes = []
_lib.fw_ui_scroll_end.restype = None
def fw_ui_scroll_end(): return _lib.fw_ui_scroll_end()
_lib.fw_ui_scroll_to_bottom.argtypes = []
_lib.fw_ui_scroll_to_bottom.restype = None
def fw_ui_scroll_to_bottom(): return _lib.fw_ui_scroll_to_bottom()
_lib.fw_ui_label.argtypes = [ctypes.c_char_p]
_lib.fw_ui_label.restype = None
def fw_ui_label(text): return _lib.fw_ui_label(_s(text))
_lib.fw_ui_separator.argtypes = []
_lib.fw_ui_separator.restype = None
def fw_ui_separator(): return _lib.fw_ui_separator()
_lib.fw_ui_progress.argtypes = [ctypes.c_float]
_lib.fw_ui_progress.restype = None
def fw_ui_progress(value): return _lib.fw_ui_progress(value)
_lib.fw_ui_button.argtypes = [ctypes.c_char_p]
_lib.fw_ui_button.restype = ctypes.c_int32
def fw_ui_button(text): return _lib.fw_ui_button(_s(text))
_lib.fw_ui_checkbox.argtypes = [ctypes.c_char_p, ctypes.c_int32]
_lib.fw_ui_checkbox.restype = ctypes.c_int32
def fw_ui_checkbox(text, value): return _lib.fw_ui_checkbox(_s(text), value)
_lib.fw_ui_slider.argtypes = [ctypes.c_char_p, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_ui_slider.restype = ctypes.c_float
def fw_ui_slider(text, value, min, max): return _lib.fw_ui_slider(_s(text), value, min, max)
_lib.fw_ui_choice.argtypes = [ctypes.c_char_p, ctypes.c_int32, ctypes.c_char_p]
_lib.fw_ui_choice.restype = ctypes.c_int32
def fw_ui_choice(text, index, options): return _lib.fw_ui_choice(_s(text), index, _s(options))
_lib.fw_ui_text.argtypes = [ctypes.c_char_p, ctypes.c_char_p, ctypes.c_int32]
_lib.fw_ui_text.restype = ctypes.c_char_p
def fw_ui_text(label, value, max_chars): return (_lib.fw_ui_text(_s(label), _s(value), max_chars) or b'').decode('utf-8')
_lib.fw_ui_paragraph.argtypes = [ctypes.c_char_p]
_lib.fw_ui_paragraph.restype = None
def fw_ui_paragraph(text): return _lib.fw_ui_paragraph(_s(text))
_lib.fw_ui_image.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_ui_image.restype = None
def fw_ui_image(tex, src_x, src_y, src_w, src_h, w, h): return _lib.fw_ui_image(tex, src_x, src_y, src_w, src_h, w, h)
_lib.fw_ui_button_image.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_char_p]
_lib.fw_ui_button_image.restype = ctypes.c_int32
def fw_ui_button_image(tex, src_x, src_y, src_w, src_h, text): return _lib.fw_ui_button_image(tex, src_x, src_y, src_w, src_h, _s(text))
_lib.fw_ui_list.argtypes = [ctypes.c_int32, ctypes.c_char_p, ctypes.c_int32]
_lib.fw_ui_list.restype = ctypes.c_int32
def fw_ui_list(selected, items, rows): return _lib.fw_ui_list(selected, _s(items), rows)
_lib.fw_ui_tooltip.argtypes = [ctypes.c_char_p]
_lib.fw_ui_tooltip.restype = None
def fw_ui_tooltip(text): return _lib.fw_ui_tooltip(_s(text))
_lib.fw_tooltip.argtypes = [ctypes.c_char_p]
_lib.fw_tooltip.restype = None
def fw_tooltip(text): return _lib.fw_tooltip(_s(text))
_lib.fw_ui_is_hovered.argtypes = []
_lib.fw_ui_is_hovered.restype = ctypes.c_int32
def fw_ui_is_hovered(): return _lib.fw_ui_is_hovered()
_lib.fw_ui_is_editing.argtypes = []
_lib.fw_ui_is_editing.restype = ctypes.c_int32
def fw_ui_is_editing(): return _lib.fw_ui_is_editing()
_lib.fw_ui_focus.argtypes = []
_lib.fw_ui_focus.restype = ctypes.c_int32
def fw_ui_focus(): return _lib.fw_ui_focus()
_lib.fw_ui_set_focus.argtypes = [ctypes.c_int32]
_lib.fw_ui_set_focus.restype = None
def fw_ui_set_focus(index): return _lib.fw_ui_set_focus(index)
# fw_entity.h
_lib.fw_entity_create.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_entity_create.restype = ctypes.c_uint32
def fw_entity_create(x, y, w, h): return _lib.fw_entity_create(x, y, w, h)
_lib.fw_entity_destroy.argtypes = [ctypes.c_uint32]
_lib.fw_entity_destroy.restype = None
def fw_entity_destroy(entity): return _lib.fw_entity_destroy(entity)
_lib.fw_entity_exists.argtypes = [ctypes.c_uint32]
_lib.fw_entity_exists.restype = ctypes.c_int32
def fw_entity_exists(entity): return _lib.fw_entity_exists(entity)
_lib.fw_entity_count.argtypes = [ctypes.c_char_p]
_lib.fw_entity_count.restype = ctypes.c_int32
def fw_entity_count(tag): return _lib.fw_entity_count(_s(tag))
_lib.fw_entity_set_name.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_entity_set_name.restype = None
def fw_entity_set_name(entity, name): return _lib.fw_entity_set_name(entity, _s(name))
_lib.fw_entity_name.argtypes = [ctypes.c_uint32]
_lib.fw_entity_name.restype = ctypes.c_char_p
def fw_entity_name(entity): return (_lib.fw_entity_name(entity) or b'').decode('utf-8')
_lib.fw_entity_find.argtypes = [ctypes.c_char_p]
_lib.fw_entity_find.restype = ctypes.c_uint32
def fw_entity_find(name): return _lib.fw_entity_find(_s(name))
_lib.fw_entity_set_position.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_entity_set_position.restype = None
def fw_entity_set_position(entity, x, y): return _lib.fw_entity_set_position(entity, x, y)
_lib.fw_entity_set_size.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_entity_set_size.restype = None
def fw_entity_set_size(entity, w, h): return _lib.fw_entity_set_size(entity, w, h)
_lib.fw_entity_x.argtypes = [ctypes.c_uint32]
_lib.fw_entity_x.restype = ctypes.c_float
def fw_entity_x(entity): return _lib.fw_entity_x(entity)
_lib.fw_entity_y.argtypes = [ctypes.c_uint32]
_lib.fw_entity_y.restype = ctypes.c_float
def fw_entity_y(entity): return _lib.fw_entity_y(entity)
_lib.fw_entity_w.argtypes = [ctypes.c_uint32]
_lib.fw_entity_w.restype = ctypes.c_float
def fw_entity_w(entity): return _lib.fw_entity_w(entity)
_lib.fw_entity_h.argtypes = [ctypes.c_uint32]
_lib.fw_entity_h.restype = ctypes.c_float
def fw_entity_h(entity): return _lib.fw_entity_h(entity)
_lib.fw_entity_render_x.argtypes = [ctypes.c_uint32]
_lib.fw_entity_render_x.restype = ctypes.c_float
def fw_entity_render_x(entity): return _lib.fw_entity_render_x(entity)
_lib.fw_entity_render_y.argtypes = [ctypes.c_uint32]
_lib.fw_entity_render_y.restype = ctypes.c_float
def fw_entity_render_y(entity): return _lib.fw_entity_render_y(entity)
_lib.fw_entity_add_tag.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_entity_add_tag.restype = None
def fw_entity_add_tag(entity, tag): return _lib.fw_entity_add_tag(entity, _s(tag))
_lib.fw_entity_remove_tag.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_entity_remove_tag.restype = None
def fw_entity_remove_tag(entity, tag): return _lib.fw_entity_remove_tag(entity, _s(tag))
_lib.fw_entity_has_tag.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_entity_has_tag.restype = ctypes.c_int32
def fw_entity_has_tag(entity, tag): return _lib.fw_entity_has_tag(entity, _s(tag))
_lib.fw_entity_set.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_float]
_lib.fw_entity_set.restype = None
def fw_entity_set(entity, key, value): return _lib.fw_entity_set(entity, _s(key), value)
_lib.fw_entity_get.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_entity_get.restype = ctypes.c_float
def fw_entity_get(entity, key): return _lib.fw_entity_get(entity, _s(key))
_lib.fw_entity_add.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_float]
_lib.fw_entity_add.restype = ctypes.c_float
def fw_entity_add(entity, key, amount): return _lib.fw_entity_add(entity, _s(key), amount)
_lib.fw_entity_has.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_entity_has.restype = ctypes.c_int32
def fw_entity_has(entity, key): return _lib.fw_entity_has(entity, _s(key))
_lib.fw_entity_attach_body.argtypes = [ctypes.c_uint32, ctypes.c_uint32]
_lib.fw_entity_attach_body.restype = None
def fw_entity_attach_body(entity, body): return _lib.fw_entity_attach_body(entity, body)
_lib.fw_entity_attach_anim.argtypes = [ctypes.c_uint32, ctypes.c_uint32]
_lib.fw_entity_attach_anim.restype = None
def fw_entity_attach_anim(entity, anim): return _lib.fw_entity_attach_anim(entity, anim)
_lib.fw_entity_attach_emitter.argtypes = [ctypes.c_uint32, ctypes.c_uint32]
_lib.fw_entity_attach_emitter.restype = None
def fw_entity_attach_emitter(entity, emitter): return _lib.fw_entity_attach_emitter(entity, emitter)
_lib.fw_entity_body.argtypes = [ctypes.c_uint32]
_lib.fw_entity_body.restype = ctypes.c_uint32
def fw_entity_body(entity): return _lib.fw_entity_body(entity)
_lib.fw_entity_anim.argtypes = [ctypes.c_uint32]
_lib.fw_entity_anim.restype = ctypes.c_uint32
def fw_entity_anim(entity): return _lib.fw_entity_anim(entity)
_lib.fw_entity_emitter.argtypes = [ctypes.c_uint32]
_lib.fw_entity_emitter.restype = ctypes.c_uint32
def fw_entity_emitter(entity): return _lib.fw_entity_emitter(entity)
_lib.fw_entity_next.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_entity_next.restype = ctypes.c_uint32
def fw_entity_next(after, tag): return _lib.fw_entity_next(after, _s(tag))
_lib.fw_entity_query_rect.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_char_p]
_lib.fw_entity_query_rect.restype = ctypes.c_int32
def fw_entity_query_rect(x, y, w, h, tag): return _lib.fw_entity_query_rect(x, y, w, h, _s(tag))
_lib.fw_entity_query_radius.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_char_p]
_lib.fw_entity_query_radius.restype = ctypes.c_int32
def fw_entity_query_radius(x, y, radius, tag): return _lib.fw_entity_query_radius(x, y, radius, _s(tag))
_lib.fw_entity_query_result.argtypes = [ctypes.c_int32]
_lib.fw_entity_query_result.restype = ctypes.c_uint32
def fw_entity_query_result(index): return _lib.fw_entity_query_result(index)
_lib.fw_entity_nearest.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_char_p, ctypes.c_float]
_lib.fw_entity_nearest.restype = ctypes.c_uint32
def fw_entity_nearest(x, y, tag, max_distance): return _lib.fw_entity_nearest(x, y, _s(tag), max_distance)
_lib.fw_entity_set_cell_size.argtypes = [ctypes.c_float]
_lib.fw_entity_set_cell_size.restype = None
def fw_entity_set_cell_size(pixels): return _lib.fw_entity_set_cell_size(pixels)
_lib.fw_entity_to_data.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_char_p]
_lib.fw_entity_to_data.restype = ctypes.c_int32
def fw_entity_to_data(data, path, tag): return _lib.fw_entity_to_data(data, _s(path), _s(tag))
_lib.fw_entity_from_data.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_entity_from_data.restype = ctypes.c_int32
def fw_entity_from_data(data, path): return _lib.fw_entity_from_data(data, _s(path))
# fw_data.h
_lib.fw_data_create.argtypes = []
_lib.fw_data_create.restype = ctypes.c_uint32
def fw_data_create(): return _lib.fw_data_create()
_lib.fw_data_load.argtypes = [ctypes.c_char_p]
_lib.fw_data_load.restype = ctypes.c_uint32
def fw_data_load(path): return _lib.fw_data_load(_s(path))
_lib.fw_data_parse.argtypes = [ctypes.c_char_p]
_lib.fw_data_parse.restype = ctypes.c_uint32
def fw_data_parse(json_text): return _lib.fw_data_parse(_s(json_text))
_lib.fw_data_save.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_data_save.restype = ctypes.c_int32
def fw_data_save(data, path): return _lib.fw_data_save(data, _s(path))
_lib.fw_data_to_text.argtypes = [ctypes.c_uint32]
_lib.fw_data_to_text.restype = ctypes.c_char_p
def fw_data_to_text(data): return (_lib.fw_data_to_text(data) or b'').decode('utf-8')
_lib.fw_data_free.argtypes = [ctypes.c_uint32]
_lib.fw_data_free.restype = None
def fw_data_free(data): return _lib.fw_data_free(data)
_lib.fw_data_set_number.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_double]
_lib.fw_data_set_number.restype = None
def fw_data_set_number(data, path, value): return _lib.fw_data_set_number(data, _s(path), value)
_lib.fw_data_set_text.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_char_p]
_lib.fw_data_set_text.restype = None
def fw_data_set_text(data, path, value): return _lib.fw_data_set_text(data, _s(path), _s(value))
_lib.fw_data_set_bool.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_int32]
_lib.fw_data_set_bool.restype = None
def fw_data_set_bool(data, path, value): return _lib.fw_data_set_bool(data, _s(path), value)
_lib.fw_data_set_list.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_data_set_list.restype = None
def fw_data_set_list(data, path): return _lib.fw_data_set_list(data, _s(path))
_lib.fw_data_set_object.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_data_set_object.restype = None
def fw_data_set_object(data, path): return _lib.fw_data_set_object(data, _s(path))
_lib.fw_data_remove.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_data_remove.restype = None
def fw_data_remove(data, path): return _lib.fw_data_remove(data, _s(path))
_lib.fw_data_copy.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_data_copy.restype = ctypes.c_int32
def fw_data_copy(to, to_path, from_, from_path): return _lib.fw_data_copy(to, _s(to_path), from_, _s(from_path))
_lib.fw_data_get_number.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_double]
_lib.fw_data_get_number.restype = ctypes.c_double
def fw_data_get_number(data, path, default_value): return _lib.fw_data_get_number(data, _s(path), default_value)
_lib.fw_data_get_text.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_char_p]
_lib.fw_data_get_text.restype = ctypes.c_char_p
def fw_data_get_text(data, path, default_value): return (_lib.fw_data_get_text(data, _s(path), _s(default_value)) or b'').decode('utf-8')
_lib.fw_data_get_bool.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_int32]
_lib.fw_data_get_bool.restype = ctypes.c_int32
def fw_data_get_bool(data, path, default_value): return _lib.fw_data_get_bool(data, _s(path), default_value)
_lib.fw_data_has.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_data_has.restype = ctypes.c_int32
def fw_data_has(data, path): return _lib.fw_data_has(data, _s(path))
_lib.fw_data_type.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_data_type.restype = ctypes.c_int32
def fw_data_type(data, path): return _lib.fw_data_type(data, _s(path))
_lib.fw_data_count.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_data_count.restype = ctypes.c_int32
def fw_data_count(data, path): return _lib.fw_data_count(data, _s(path))
_lib.fw_data_key.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_int32]
_lib.fw_data_key.restype = ctypes.c_char_p
def fw_data_key(data, path, index): return (_lib.fw_data_key(data, _s(path), index) or b'').decode('utf-8')
# fw_sort.h
_lib.fw_sort_begin.argtypes = []
_lib.fw_sort_begin.restype = None
def fw_sort_begin(): return _lib.fw_sort_begin()
_lib.fw_sort_depth.argtypes = [ctypes.c_float]
_lib.fw_sort_depth.restype = None
def fw_sort_depth(depth): return _lib.fw_sort_depth(depth)
_lib.fw_sort_end.argtypes = []
_lib.fw_sort_end.restype = None
def fw_sort_end(): return _lib.fw_sort_end()
_lib.fw_sort_is_active.argtypes = []
_lib.fw_sort_is_active.restype = ctypes.c_int32
def fw_sort_is_active(): return _lib.fw_sort_is_active()
# fw_fog.h
_lib.fw_fog_create.argtypes = [ctypes.c_uint32]
_lib.fw_fog_create.restype = ctypes.c_uint32
def fw_fog_create(grid): return _lib.fw_fog_create(grid)
_lib.fw_fog_free.argtypes = [ctypes.c_uint32]
_lib.fw_fog_free.restype = None
def fw_fog_free(fog): return _lib.fw_fog_free(fog)
_lib.fw_fog_set_blockers.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_fog_set_blockers.restype = None
def fw_fog_set_blockers(fog, chars): return _lib.fw_fog_set_blockers(fog, _s(chars))
_lib.fw_fog_begin.argtypes = [ctypes.c_uint32]
_lib.fw_fog_begin.restype = None
def fw_fog_begin(fog): return _lib.fw_fog_begin(fog)
_lib.fw_fog_reveal.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_fog_reveal.restype = None
def fw_fog_reveal(fog, col, row, radius): return _lib.fw_fog_reveal(fog, col, row, radius)
_lib.fw_fog_reveal_all.argtypes = [ctypes.c_uint32]
_lib.fw_fog_reveal_all.restype = None
def fw_fog_reveal_all(fog): return _lib.fw_fog_reveal_all(fog)
_lib.fw_fog_reset.argtypes = [ctypes.c_uint32]
_lib.fw_fog_reset.restype = None
def fw_fog_reset(fog): return _lib.fw_fog_reset(fog)
_lib.fw_fog_state.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_fog_state.restype = ctypes.c_int32
def fw_fog_state(fog, col, row): return _lib.fw_fog_state(fog, col, row)
_lib.fw_fog_set_state.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_fog_set_state.restype = None
def fw_fog_set_state(fog, col, row, state): return _lib.fw_fog_set_state(fog, col, row, state)
_lib.fw_fog_is_visible.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_fog_is_visible.restype = ctypes.c_int32
def fw_fog_is_visible(fog, col, row): return _lib.fw_fog_is_visible(fog, col, row)
_lib.fw_fog_is_visible_at.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_fog_is_visible_at.restype = ctypes.c_int32
def fw_fog_is_visible_at(fog, x, y): return _lib.fw_fog_is_visible_at(fog, x, y)
_lib.fw_fog_count.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_fog_count.restype = ctypes.c_int32
def fw_fog_count(fog, state): return _lib.fw_fog_count(fog, state)
_lib.fw_fog_to_data.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_fog_to_data.restype = ctypes.c_int32
def fw_fog_to_data(fog, data, path): return _lib.fw_fog_to_data(fog, data, _s(path))
_lib.fw_fog_from_data.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_fog_from_data.restype = ctypes.c_int32
def fw_fog_from_data(fog, data, path): return _lib.fw_fog_from_data(fog, data, _s(path))
_lib.fw_fog_set_colors.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_uint32]
_lib.fw_fog_set_colors.restype = None
def fw_fog_set_colors(fog, hidden, seen): return _lib.fw_fog_set_colors(fog, hidden, seen)
_lib.fw_fog_draw.argtypes = [ctypes.c_uint32]
_lib.fw_fog_draw.restype = None
def fw_fog_draw(fog): return _lib.fw_fog_draw(fog)
# fw_minimap.h
_lib.fw_minimap_draw.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_minimap_draw.restype = None
def fw_minimap_draw(grid, fog, x, y, width, height): return _lib.fw_minimap_draw(grid, fog, x, y, width, height)
_lib.fw_minimap_is_hovered.argtypes = []
_lib.fw_minimap_is_hovered.restype = ctypes.c_int32
def fw_minimap_is_hovered(): return _lib.fw_minimap_is_hovered()
_lib.fw_minimap_mouse_x.argtypes = []
_lib.fw_minimap_mouse_x.restype = ctypes.c_float
def fw_minimap_mouse_x(): return _lib.fw_minimap_mouse_x()
_lib.fw_minimap_mouse_y.argtypes = []
_lib.fw_minimap_mouse_y.restype = ctypes.c_float
def fw_minimap_mouse_y(): return _lib.fw_minimap_mouse_y()
_lib.fw_minimap_set_colors.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_uint32]
_lib.fw_minimap_set_colors.restype = None
def fw_minimap_set_colors(background, border, view): return _lib.fw_minimap_set_colors(background, border, view)
_lib.fw_minimap_draw_overlay.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_char_p, ctypes.c_uint32]
_lib.fw_minimap_draw_overlay.restype = None
def fw_minimap_draw_overlay(grid, fog, center_x, center_y, scale, walls, color): return _lib.fw_minimap_draw_overlay(grid, fog, center_x, center_y, scale, _s(walls), color)
# fw_flow.h
_lib.fw_flow_create.argtypes = [ctypes.c_uint32]
_lib.fw_flow_create.restype = ctypes.c_uint32
def fw_flow_create(grid): return _lib.fw_flow_create(grid)
_lib.fw_flow_free.argtypes = [ctypes.c_uint32]
_lib.fw_flow_free.restype = None
def fw_flow_free(flow): return _lib.fw_flow_free(flow)
_lib.fw_flow_build.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32, ctypes.c_char_p, ctypes.c_int32]
_lib.fw_flow_build.restype = ctypes.c_int32
def fw_flow_build(flow, target_col, target_row, walkable, diagonal): return _lib.fw_flow_build(flow, target_col, target_row, _s(walkable), diagonal)
_lib.fw_flow_rebuild.argtypes = [ctypes.c_uint32]
_lib.fw_flow_rebuild.restype = ctypes.c_int32
def fw_flow_rebuild(flow): return _lib.fw_flow_rebuild(flow)
_lib.fw_flow_dir_x.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_flow_dir_x.restype = ctypes.c_float
def fw_flow_dir_x(flow, x, y): return _lib.fw_flow_dir_x(flow, x, y)
_lib.fw_flow_dir_y.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_flow_dir_y.restype = ctypes.c_float
def fw_flow_dir_y(flow, x, y): return _lib.fw_flow_dir_y(flow, x, y)
_lib.fw_flow_distance.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_flow_distance.restype = ctypes.c_float
def fw_flow_distance(flow, x, y): return _lib.fw_flow_distance(flow, x, y)
_lib.fw_flow_target_col.argtypes = [ctypes.c_uint32]
_lib.fw_flow_target_col.restype = ctypes.c_int32
def fw_flow_target_col(flow): return _lib.fw_flow_target_col(flow)
_lib.fw_flow_target_row.argtypes = [ctypes.c_uint32]
_lib.fw_flow_target_row.restype = ctypes.c_int32
def fw_flow_target_row(flow): return _lib.fw_flow_target_row(flow)
_lib.fw_flow_draw.argtypes = [ctypes.c_uint32, ctypes.c_uint32]
_lib.fw_flow_draw.restype = None
def fw_flow_draw(flow, color): return _lib.fw_flow_draw(flow, color)
# fw_select.h
_lib.fw_select_update.argtypes = [ctypes.c_char_p]
_lib.fw_select_update.restype = ctypes.c_int32
def fw_select_update(selectable_tag): return _lib.fw_select_update(_s(selectable_tag))
_lib.fw_select_draw.argtypes = [ctypes.c_uint32]
_lib.fw_select_draw.restype = None
def fw_select_draw(color): return _lib.fw_select_draw(color)
_lib.fw_select_is_dragging.argtypes = []
_lib.fw_select_is_dragging.restype = ctypes.c_int32
def fw_select_is_dragging(): return _lib.fw_select_is_dragging()
_lib.fw_select_count.argtypes = []
_lib.fw_select_count.restype = ctypes.c_int32
def fw_select_count(): return _lib.fw_select_count()
_lib.fw_select_clear.argtypes = []
_lib.fw_select_clear.restype = None
def fw_select_clear(): return _lib.fw_select_clear()
_lib.fw_select_add.argtypes = [ctypes.c_uint32]
_lib.fw_select_add.restype = None
def fw_select_add(entity): return _lib.fw_select_add(entity)
_lib.fw_select_set_tag.argtypes = [ctypes.c_char_p]
_lib.fw_select_set_tag.restype = None
def fw_select_set_tag(tag): return _lib.fw_select_set_tag(_s(tag))
_lib.fw_select_set_group_keys.argtypes = [ctypes.c_int32]
_lib.fw_select_set_group_keys.restype = None
def fw_select_set_group_keys(enabled): return _lib.fw_select_set_group_keys(enabled)
_lib.fw_select_group_save.argtypes = [ctypes.c_int32]
_lib.fw_select_group_save.restype = None
def fw_select_group_save(group): return _lib.fw_select_group_save(group)
_lib.fw_select_group_load.argtypes = [ctypes.c_int32]
_lib.fw_select_group_load.restype = ctypes.c_int32
def fw_select_group_load(group): return _lib.fw_select_group_load(group)
_lib.fw_formation_x.argtypes = [ctypes.c_int32, ctypes.c_int32, ctypes.c_float, ctypes.c_float]
_lib.fw_formation_x.restype = ctypes.c_float
def fw_formation_x(index, count, x, spacing): return _lib.fw_formation_x(index, count, x, spacing)
_lib.fw_formation_y.argtypes = [ctypes.c_int32, ctypes.c_int32, ctypes.c_float, ctypes.c_float]
_lib.fw_formation_y.restype = ctypes.c_float
def fw_formation_y(index, count, y, spacing): return _lib.fw_formation_y(index, count, y, spacing)
# fw_light.h
_lib.fw_light_set_ambient.argtypes = [ctypes.c_uint32]
_lib.fw_light_set_ambient.restype = None
def fw_light_set_ambient(color): return _lib.fw_light_set_ambient(color)
_lib.fw_light_set_shadows.argtypes = [ctypes.c_int32]
_lib.fw_light_set_shadows.restype = None
def fw_light_set_shadows(enabled): return _lib.fw_light_set_shadows(enabled)
_lib.fw_light_add.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_uint32]
_lib.fw_light_add.restype = None
def fw_light_add(x, y, radius, color): return _lib.fw_light_add(x, y, radius, color)
_lib.fw_light_add_cone.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_light_add_cone.restype = None
def fw_light_add_cone(x, y, radius, color, angle_deg, spread_deg): return _lib.fw_light_add_cone(x, y, radius, color, angle_deg, spread_deg)
_lib.fw_light_add_occluder.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_light_add_occluder.restype = None
def fw_light_add_occluder(x, y, w, h): return _lib.fw_light_add_occluder(x, y, w, h)
_lib.fw_light_add_occluder_grid.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_light_add_occluder_grid.restype = None
def fw_light_add_occluder_grid(grid, chars): return _lib.fw_light_add_occluder_grid(grid, _s(chars))
_lib.fw_light_draw.argtypes = []
_lib.fw_light_draw.restype = None
def fw_light_draw(): return _lib.fw_light_draw()
_lib.fw_light_level.argtypes = [ctypes.c_float, ctypes.c_float]
_lib.fw_light_level.restype = ctypes.c_float
def fw_light_level(x, y): return _lib.fw_light_level(x, y)
_lib.fw_light_normals_begin.argtypes = []
_lib.fw_light_normals_begin.restype = None
def fw_light_normals_begin(): return _lib.fw_light_normals_begin()
_lib.fw_light_normals_end.argtypes = []
_lib.fw_light_normals_end.restype = None
def fw_light_normals_end(): return _lib.fw_light_normals_end()
_lib.fw_light_set_height.argtypes = [ctypes.c_float]
_lib.fw_light_set_height.restype = None
def fw_light_set_height(pixels): return _lib.fw_light_set_height(pixels)
_lib.fw_light_set_relief.argtypes = [ctypes.c_float]
_lib.fw_light_set_relief.restype = None
def fw_light_set_relief(strength): return _lib.fw_light_set_relief(strength)
_lib.fw_light_relief_supported.argtypes = []
_lib.fw_light_relief_supported.restype = ctypes.c_int32
def fw_light_relief_supported(): return _lib.fw_light_relief_supported()
_lib.fw_texture_normal_map.argtypes = [ctypes.c_uint32, ctypes.c_float]
_lib.fw_texture_normal_map.restype = ctypes.c_uint32
def fw_texture_normal_map(tex, strength): return _lib.fw_texture_normal_map(tex, strength)
# fw_popup.h
_lib.fw_popup_add.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_char_p, ctypes.c_uint32]
_lib.fw_popup_add.restype = None
def fw_popup_add(x, y, text, color): return _lib.fw_popup_add(x, y, _s(text), color)
_lib.fw_popup_add_ex.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_char_p, ctypes.c_uint32, ctypes.c_float]
_lib.fw_popup_add_ex.restype = None
def fw_popup_add_ex(x, y, text, color, scale): return _lib.fw_popup_add_ex(x, y, _s(text), color, scale)
_lib.fw_popup_draw.argtypes = []
_lib.fw_popup_draw.restype = None
def fw_popup_draw(): return _lib.fw_popup_draw()
_lib.fw_popup_clear.argtypes = []
_lib.fw_popup_clear.restype = None
def fw_popup_clear(): return _lib.fw_popup_clear()
_lib.fw_popup_count.argtypes = []
_lib.fw_popup_count.restype = ctypes.c_int32
def fw_popup_count(): return _lib.fw_popup_count()
_lib.fw_popup_set_font.argtypes = [ctypes.c_uint32]
_lib.fw_popup_set_font.restype = None
def fw_popup_set_font(font): return _lib.fw_popup_set_font(font)
_lib.fw_popup_set_motion.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_popup_set_motion.restype = None
def fw_popup_set_motion(duration, rise, spread, gravity): return _lib.fw_popup_set_motion(duration, rise, spread, gravity)
# fw_inventory.h
_lib.fw_item_set_size.argtypes = [ctypes.c_int32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_item_set_size.restype = None
def fw_item_set_size(item, cols, rows): return _lib.fw_item_set_size(item, cols, rows)
_lib.fw_item_set_kind.argtypes = [ctypes.c_int32, ctypes.c_int32]
_lib.fw_item_set_kind.restype = None
def fw_item_set_kind(item, kind): return _lib.fw_item_set_kind(item, kind)
_lib.fw_item_cols.argtypes = [ctypes.c_int32]
_lib.fw_item_cols.restype = ctypes.c_int32
def fw_item_cols(item): return _lib.fw_item_cols(item)
_lib.fw_item_rows.argtypes = [ctypes.c_int32]
_lib.fw_item_rows.restype = ctypes.c_int32
def fw_item_rows(item): return _lib.fw_item_rows(item)
_lib.fw_item_kind.argtypes = [ctypes.c_int32]
_lib.fw_item_kind.restype = ctypes.c_int32
def fw_item_kind(item): return _lib.fw_item_kind(item)
_lib.fw_item_set_durability.argtypes = [ctypes.c_int32, ctypes.c_float]
_lib.fw_item_set_durability.restype = None
def fw_item_set_durability(item, max): return _lib.fw_item_set_durability(item, max)
_lib.fw_item_set_durability_left.argtypes = [ctypes.c_int32, ctypes.c_float]
_lib.fw_item_set_durability_left.restype = None
def fw_item_set_durability_left(item, left): return _lib.fw_item_set_durability_left(item, left)
_lib.fw_item_durability.argtypes = [ctypes.c_int32]
_lib.fw_item_durability.restype = ctypes.c_float
def fw_item_durability(item): return _lib.fw_item_durability(item)
_lib.fw_item_max_durability.argtypes = [ctypes.c_int32]
_lib.fw_item_max_durability.restype = ctypes.c_float
def fw_item_max_durability(item): return _lib.fw_item_max_durability(item)
_lib.fw_item_condition.argtypes = [ctypes.c_int32]
_lib.fw_item_condition.restype = ctypes.c_float
def fw_item_condition(item): return _lib.fw_item_condition(item)
_lib.fw_item_is_broken.argtypes = [ctypes.c_int32]
_lib.fw_item_is_broken.restype = ctypes.c_int32
def fw_item_is_broken(item): return _lib.fw_item_is_broken(item)
_lib.fw_item_wear.argtypes = [ctypes.c_int32, ctypes.c_float]
_lib.fw_item_wear.restype = ctypes.c_int32
def fw_item_wear(item, amount): return _lib.fw_item_wear(item, amount)
_lib.fw_item_repair.argtypes = [ctypes.c_int32, ctypes.c_float]
_lib.fw_item_repair.restype = ctypes.c_float
def fw_item_repair(item, amount): return _lib.fw_item_repair(item, amount)
_lib.fw_item_set_prop.argtypes = [ctypes.c_int32, ctypes.c_char_p, ctypes.c_float]
_lib.fw_item_set_prop.restype = None
def fw_item_set_prop(item, name, value): return _lib.fw_item_set_prop(item, _s(name), value)
_lib.fw_item_add_prop.argtypes = [ctypes.c_int32, ctypes.c_char_p, ctypes.c_float]
_lib.fw_item_add_prop.restype = ctypes.c_float
def fw_item_add_prop(item, name, amount): return _lib.fw_item_add_prop(item, _s(name), amount)
_lib.fw_item_prop.argtypes = [ctypes.c_int32, ctypes.c_char_p, ctypes.c_float]
_lib.fw_item_prop.restype = ctypes.c_float
def fw_item_prop(item, name, default_value): return _lib.fw_item_prop(item, _s(name), default_value)
_lib.fw_item_has_prop.argtypes = [ctypes.c_int32, ctypes.c_char_p]
_lib.fw_item_has_prop.restype = ctypes.c_int32
def fw_item_has_prop(item, name): return _lib.fw_item_has_prop(item, _s(name))
_lib.fw_item_remove_prop.argtypes = [ctypes.c_int32, ctypes.c_char_p]
_lib.fw_item_remove_prop.restype = None
def fw_item_remove_prop(item, name): return _lib.fw_item_remove_prop(item, _s(name))
_lib.fw_item_prop_count.argtypes = [ctypes.c_int32]
_lib.fw_item_prop_count.restype = ctypes.c_int32
def fw_item_prop_count(item): return _lib.fw_item_prop_count(item)
_lib.fw_item_prop_name.argtypes = [ctypes.c_int32, ctypes.c_int32]
_lib.fw_item_prop_name.restype = ctypes.c_char_p
def fw_item_prop_name(item, index): return (_lib.fw_item_prop_name(item, index) or b'').decode('utf-8')
_lib.fw_item_clear_props.argtypes = [ctypes.c_int32]
_lib.fw_item_clear_props.restype = None
def fw_item_clear_props(item): return _lib.fw_item_clear_props(item)
_lib.fw_item_set_name.argtypes = [ctypes.c_int32, ctypes.c_char_p]
_lib.fw_item_set_name.restype = None
def fw_item_set_name(item, name): return _lib.fw_item_set_name(item, _s(name))
_lib.fw_item_name.argtypes = [ctypes.c_int32]
_lib.fw_item_name.restype = ctypes.c_char_p
def fw_item_name(item): return (_lib.fw_item_name(item) or b'').decode('utf-8')
_lib.fw_inv_create.argtypes = [ctypes.c_int32, ctypes.c_int32]
_lib.fw_inv_create.restype = ctypes.c_uint32
def fw_inv_create(cols, rows): return _lib.fw_inv_create(cols, rows)
_lib.fw_inv_free.argtypes = [ctypes.c_uint32]
_lib.fw_inv_free.restype = None
def fw_inv_free(inv): return _lib.fw_inv_free(inv)
_lib.fw_inv_set_layout.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_inv_set_layout.restype = None
def fw_inv_set_layout(inv, x, y, cell_size): return _lib.fw_inv_set_layout(inv, x, y, cell_size)
_lib.fw_inv_set_single.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_inv_set_single.restype = None
def fw_inv_set_single(inv, single): return _lib.fw_inv_set_single(inv, single)
_lib.fw_inv_set_accept.argtypes = [ctypes.c_uint32, ctypes.c_uint32]
_lib.fw_inv_set_accept.restype = None
def fw_inv_set_accept(inv, kinds): return _lib.fw_inv_set_accept(inv, kinds)
_lib.fw_inv_add.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_inv_add.restype = ctypes.c_int32
def fw_inv_add(inv, item): return _lib.fw_inv_add(inv, item)
_lib.fw_inv_place.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_inv_place.restype = ctypes.c_int32
def fw_inv_place(inv, item, col, row): return _lib.fw_inv_place(inv, item, col, row)
_lib.fw_inv_can_place.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_inv_can_place.restype = ctypes.c_int32
def fw_inv_can_place(inv, item, col, row): return _lib.fw_inv_can_place(inv, item, col, row)
_lib.fw_inv_remove.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_inv_remove.restype = ctypes.c_int32
def fw_inv_remove(inv, item): return _lib.fw_inv_remove(inv, item)
_lib.fw_inv_clear.argtypes = [ctypes.c_uint32]
_lib.fw_inv_clear.restype = None
def fw_inv_clear(inv): return _lib.fw_inv_clear(inv)
_lib.fw_inv_contains.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_inv_contains.restype = ctypes.c_int32
def fw_inv_contains(inv, item): return _lib.fw_inv_contains(inv, item)
_lib.fw_inv_item_at.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_inv_item_at.restype = ctypes.c_int32
def fw_inv_item_at(inv, col, row): return _lib.fw_inv_item_at(inv, col, row)
_lib.fw_inv_count.argtypes = [ctypes.c_uint32]
_lib.fw_inv_count.restype = ctypes.c_int32
def fw_inv_count(inv): return _lib.fw_inv_count(inv)
_lib.fw_inv_item.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_inv_item.restype = ctypes.c_int32
def fw_inv_item(inv, index): return _lib.fw_inv_item(inv, index)
_lib.fw_inv_to_data.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_inv_to_data.restype = ctypes.c_int32
def fw_inv_to_data(inv, data, path): return _lib.fw_inv_to_data(inv, data, _s(path))
_lib.fw_inv_from_data.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_inv_from_data.restype = ctypes.c_int32
def fw_inv_from_data(inv, data, path): return _lib.fw_inv_from_data(inv, data, _s(path))
_lib.fw_inv_item_col.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_inv_item_col.restype = ctypes.c_int32
def fw_inv_item_col(inv, item): return _lib.fw_inv_item_col(inv, item)
_lib.fw_inv_item_row.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_inv_item_row.restype = ctypes.c_int32
def fw_inv_item_row(inv, item): return _lib.fw_inv_item_row(inv, item)
_lib.fw_inv_item_x.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_inv_item_x.restype = ctypes.c_float
def fw_inv_item_x(inv, item): return _lib.fw_inv_item_x(inv, item)
_lib.fw_inv_item_y.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_inv_item_y.restype = ctypes.c_float
def fw_inv_item_y(inv, item): return _lib.fw_inv_item_y(inv, item)
_lib.fw_inv_item_w.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_inv_item_w.restype = ctypes.c_float
def fw_inv_item_w(inv, item): return _lib.fw_inv_item_w(inv, item)
_lib.fw_inv_item_h.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_inv_item_h.restype = ctypes.c_float
def fw_inv_item_h(inv, item): return _lib.fw_inv_item_h(inv, item)
_lib.fw_inv_update.argtypes = [ctypes.c_uint32]
_lib.fw_inv_update.restype = ctypes.c_int32
def fw_inv_update(inv): return _lib.fw_inv_update(inv)
_lib.fw_inv_is_hovered.argtypes = [ctypes.c_uint32]
_lib.fw_inv_is_hovered.restype = ctypes.c_int32
def fw_inv_is_hovered(inv): return _lib.fw_inv_is_hovered(inv)
_lib.fw_inv_hovered_item.argtypes = [ctypes.c_uint32]
_lib.fw_inv_hovered_item.restype = ctypes.c_int32
def fw_inv_hovered_item(inv): return _lib.fw_inv_hovered_item(inv)
_lib.fw_inv_drop_result.argtypes = [ctypes.c_uint32]
_lib.fw_inv_drop_result.restype = ctypes.c_int32
def fw_inv_drop_result(inv): return _lib.fw_inv_drop_result(inv)
_lib.fw_inv_held.argtypes = []
_lib.fw_inv_held.restype = ctypes.c_int32
def fw_inv_held(): return _lib.fw_inv_held()
_lib.fw_inv_held_x.argtypes = []
_lib.fw_inv_held_x.restype = ctypes.c_float
def fw_inv_held_x(): return _lib.fw_inv_held_x()
_lib.fw_inv_held_y.argtypes = []
_lib.fw_inv_held_y.restype = ctypes.c_float
def fw_inv_held_y(): return _lib.fw_inv_held_y()
_lib.fw_inv_hold.argtypes = [ctypes.c_int32]
_lib.fw_inv_hold.restype = None
def fw_inv_hold(item): return _lib.fw_inv_hold(item)
_lib.fw_inv_release.argtypes = []
_lib.fw_inv_release.restype = ctypes.c_int32
def fw_inv_release(): return _lib.fw_inv_release()
_lib.fw_inv_return_held.argtypes = []
_lib.fw_inv_return_held.restype = ctypes.c_int32
def fw_inv_return_held(): return _lib.fw_inv_return_held()
_lib.fw_inv_draw.argtypes = [ctypes.c_uint32]
_lib.fw_inv_draw.restype = None
def fw_inv_draw(inv): return _lib.fw_inv_draw(inv)
_lib.fw_inv_set_colors.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_uint32, ctypes.c_uint32]
_lib.fw_inv_set_colors.restype = None
def fw_inv_set_colors(slot, item, ok, bad): return _lib.fw_inv_set_colors(slot, item, ok, bad)
# fw_combat.h
_lib.fw_move_set.argtypes = [ctypes.c_int32, ctypes.c_int32, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_move_set.restype = None
def fw_move_set(move, kind, windup, active, recovery): return _lib.fw_move_set(move, kind, windup, active, recovery)
_lib.fw_move_set_cost.argtypes = [ctypes.c_int32, ctypes.c_int32, ctypes.c_float]
_lib.fw_move_set_cost.restype = None
def fw_move_set_cost(move, resource, amount): return _lib.fw_move_set_cost(move, resource, amount)
_lib.fw_move_set_damage.argtypes = [ctypes.c_int32, ctypes.c_float, ctypes.c_float]
_lib.fw_move_set_damage.restype = None
def fw_move_set_damage(move, damage, poise_damage): return _lib.fw_move_set_damage(move, damage, poise_damage)
_lib.fw_move_set_low.argtypes = [ctypes.c_int32, ctypes.c_int32]
_lib.fw_move_set_low.restype = None
def fw_move_set_low(move, low): return _lib.fw_move_set_low(move, low)
_lib.fw_move_set_unblockable.argtypes = [ctypes.c_int32, ctypes.c_int32]
_lib.fw_move_set_unblockable.restype = None
def fw_move_set_unblockable(move, unblockable): return _lib.fw_move_set_unblockable(move, unblockable)
_lib.fw_fighter_create.argtypes = [ctypes.c_float]
_lib.fw_fighter_create.restype = ctypes.c_uint32
def fw_fighter_create(health): return _lib.fw_fighter_create(health)
_lib.fw_fighter_free.argtypes = [ctypes.c_uint32]
_lib.fw_fighter_free.restype = None
def fw_fighter_free(fighter): return _lib.fw_fighter_free(fighter)
_lib.fw_fighter_set_position.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_fighter_set_position.restype = None
def fw_fighter_set_position(fighter, x, y): return _lib.fw_fighter_set_position(fighter, x, y)
_lib.fw_fighter_set_facing.argtypes = [ctypes.c_uint32, ctypes.c_float]
_lib.fw_fighter_set_facing.restype = None
def fw_fighter_set_facing(fighter, degrees): return _lib.fw_fighter_set_facing(fighter, degrees)
_lib.fw_fighter_facing.argtypes = [ctypes.c_uint32]
_lib.fw_fighter_facing.restype = ctypes.c_float
def fw_fighter_facing(fighter): return _lib.fw_fighter_facing(fighter)
_lib.fw_fighter_health.argtypes = [ctypes.c_uint32]
_lib.fw_fighter_health.restype = ctypes.c_float
def fw_fighter_health(fighter): return _lib.fw_fighter_health(fighter)
_lib.fw_fighter_max_health.argtypes = [ctypes.c_uint32]
_lib.fw_fighter_max_health.restype = ctypes.c_float
def fw_fighter_max_health(fighter): return _lib.fw_fighter_max_health(fighter)
_lib.fw_fighter_heal.argtypes = [ctypes.c_uint32, ctypes.c_float]
_lib.fw_fighter_heal.restype = None
def fw_fighter_heal(fighter, amount): return _lib.fw_fighter_heal(fighter, amount)
_lib.fw_fighter_is_dead.argtypes = [ctypes.c_uint32]
_lib.fw_fighter_is_dead.restype = ctypes.c_int32
def fw_fighter_is_dead(fighter): return _lib.fw_fighter_is_dead(fighter)
_lib.fw_fighter_set_resource.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_fighter_set_resource.restype = None
def fw_fighter_set_resource(fighter, resource, max, regen, delay): return _lib.fw_fighter_set_resource(fighter, resource, max, regen, delay)
_lib.fw_fighter_resource.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_fighter_resource.restype = ctypes.c_float
def fw_fighter_resource(fighter, resource): return _lib.fw_fighter_resource(fighter, resource)
_lib.fw_fighter_resource_max.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_fighter_resource_max.restype = ctypes.c_float
def fw_fighter_resource_max(fighter, resource): return _lib.fw_fighter_resource_max(fighter, resource)
_lib.fw_fighter_spend.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_float]
_lib.fw_fighter_spend.restype = ctypes.c_int32
def fw_fighter_spend(fighter, resource, amount): return _lib.fw_fighter_spend(fighter, resource, amount)
_lib.fw_fighter_start.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_fighter_start.restype = ctypes.c_int32
def fw_fighter_start(fighter, move): return _lib.fw_fighter_start(fighter, move)
_lib.fw_fighter_phase.argtypes = [ctypes.c_uint32]
_lib.fw_fighter_phase.restype = ctypes.c_int32
def fw_fighter_phase(fighter): return _lib.fw_fighter_phase(fighter)
_lib.fw_fighter_move.argtypes = [ctypes.c_uint32]
_lib.fw_fighter_move.restype = ctypes.c_int32
def fw_fighter_move(fighter): return _lib.fw_fighter_move(fighter)
_lib.fw_fighter_phase_progress.argtypes = [ctypes.c_uint32]
_lib.fw_fighter_phase_progress.restype = ctypes.c_float
def fw_fighter_phase_progress(fighter): return _lib.fw_fighter_phase_progress(fighter)
_lib.fw_fighter_entered.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_fighter_entered.restype = ctypes.c_int32
def fw_fighter_entered(fighter, phase): return _lib.fw_fighter_entered(fighter, phase)
_lib.fw_fighter_is_free.argtypes = [ctypes.c_uint32]
_lib.fw_fighter_is_free.restype = ctypes.c_int32
def fw_fighter_is_free(fighter): return _lib.fw_fighter_is_free(fighter)
_lib.fw_fighter_set_blocking.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_fighter_set_blocking.restype = None
def fw_fighter_set_blocking(fighter, blocking): return _lib.fw_fighter_set_blocking(fighter, blocking)
_lib.fw_fighter_is_blocking.argtypes = [ctypes.c_uint32]
_lib.fw_fighter_is_blocking.restype = ctypes.c_int32
def fw_fighter_is_blocking(fighter): return _lib.fw_fighter_is_blocking(fighter)
_lib.fw_fighter_set_guard.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_fighter_set_guard.restype = None
def fw_fighter_set_guard(fighter, arc, keep): return _lib.fw_fighter_set_guard(fighter, arc, keep)
_lib.fw_fighter_set_weak_spot.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_fighter_set_weak_spot.restype = None
def fw_fighter_set_weak_spot(fighter, angle, arc, multiplier): return _lib.fw_fighter_set_weak_spot(fighter, angle, arc, multiplier)
_lib.fw_fighter_set_stagger.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_fighter_set_stagger.restype = None
def fw_fighter_set_stagger(fighter, seconds, critical): return _lib.fw_fighter_set_stagger(fighter, seconds, critical)
_lib.fw_fighter_stagger.argtypes = [ctypes.c_uint32]
_lib.fw_fighter_stagger.restype = None
def fw_fighter_stagger(fighter): return _lib.fw_fighter_stagger(fighter)
_lib.fw_fighter_hit.argtypes = [ctypes.c_uint32, ctypes.c_uint32]
_lib.fw_fighter_hit.restype = ctypes.c_int32
def fw_fighter_hit(attacker, target): return _lib.fw_fighter_hit(attacker, target)
_lib.fw_fighter_damage.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_int32]
_lib.fw_fighter_damage.restype = ctypes.c_int32
def fw_fighter_damage(target, from_x, from_y, damage, poise_damage, low): return _lib.fw_fighter_damage(target, from_x, from_y, damage, poise_damage, low)
_lib.fw_fighter_last_damage.argtypes = [ctypes.c_uint32]
_lib.fw_fighter_last_damage.restype = ctypes.c_float
def fw_fighter_last_damage(fighter): return _lib.fw_fighter_last_damage(fighter)
_lib.fw_fighter_last_multiplier.argtypes = [ctypes.c_uint32]
_lib.fw_fighter_last_multiplier.restype = ctypes.c_float
def fw_fighter_last_multiplier(fighter): return _lib.fw_fighter_last_multiplier(fighter)
_lib.fw_move_set_cooldown.argtypes = [ctypes.c_int32, ctypes.c_float]
_lib.fw_move_set_cooldown.restype = None
def fw_move_set_cooldown(move, seconds): return _lib.fw_move_set_cooldown(move, seconds)
_lib.fw_fighter_cooldown.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_fighter_cooldown.restype = ctypes.c_float
def fw_fighter_cooldown(fighter, move): return _lib.fw_fighter_cooldown(fighter, move)
_lib.fw_move_set_knockback.argtypes = [ctypes.c_int32, ctypes.c_float]
_lib.fw_move_set_knockback.restype = None
def fw_move_set_knockback(move, distance): return _lib.fw_move_set_knockback(move, distance)
_lib.fw_fighter_push.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_fighter_push.restype = None
def fw_fighter_push(fighter, dir_x, dir_y, distance): return _lib.fw_fighter_push(fighter, dir_x, dir_y, distance)
_lib.fw_fighter_push_x.argtypes = [ctypes.c_uint32]
_lib.fw_fighter_push_x.restype = ctypes.c_float
def fw_fighter_push_x(fighter): return _lib.fw_fighter_push_x(fighter)
_lib.fw_fighter_push_y.argtypes = [ctypes.c_uint32]
_lib.fw_fighter_push_y.restype = ctypes.c_float
def fw_fighter_push_y(fighter): return _lib.fw_fighter_push_y(fighter)
_lib.fw_fighter_set_attack_multiplier.argtypes = [ctypes.c_uint32, ctypes.c_float]
_lib.fw_fighter_set_attack_multiplier.restype = None
def fw_fighter_set_attack_multiplier(fighter, multiplier): return _lib.fw_fighter_set_attack_multiplier(fighter, multiplier)
_lib.fw_fighter_set_armor.argtypes = [ctypes.c_uint32, ctypes.c_float]
_lib.fw_fighter_set_armor.restype = None
def fw_fighter_set_armor(fighter, reduction): return _lib.fw_fighter_set_armor(fighter, reduction)
# fw_stats.h
_lib.fw_stats_create.argtypes = []
_lib.fw_stats_create.restype = ctypes.c_uint32
def fw_stats_create(): return _lib.fw_stats_create()
_lib.fw_stats_free.argtypes = [ctypes.c_uint32]
_lib.fw_stats_free.restype = None
def fw_stats_free(stats): return _lib.fw_stats_free(stats)
_lib.fw_stats_set_base.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_float]
_lib.fw_stats_set_base.restype = None
def fw_stats_set_base(stats, stat, value): return _lib.fw_stats_set_base(stats, _s(stat), value)
_lib.fw_stats_base.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_stats_base.restype = ctypes.c_float
def fw_stats_base(stats, stat): return _lib.fw_stats_base(stats, _s(stat))
_lib.fw_stats_get.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_stats_get.restype = ctypes.c_float
def fw_stats_get(stats, stat): return _lib.fw_stats_get(stats, _s(stat))
_lib.fw_stats_add.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_stats_add.restype = None
def fw_stats_add(stats, source, stat, add, percent, seconds): return _lib.fw_stats_add(stats, _s(source), _s(stat), add, percent, seconds)
_lib.fw_stats_remove.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_stats_remove.restype = None
def fw_stats_remove(stats, source): return _lib.fw_stats_remove(stats, _s(source))
_lib.fw_stats_has.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_stats_has.restype = ctypes.c_int32
def fw_stats_has(stats, source): return _lib.fw_stats_has(stats, _s(source))
_lib.fw_stats_time_left.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_stats_time_left.restype = ctypes.c_float
def fw_stats_time_left(stats, source): return _lib.fw_stats_time_left(stats, _s(source))
_lib.fw_stats_source_count.argtypes = [ctypes.c_uint32]
_lib.fw_stats_source_count.restype = ctypes.c_int32
def fw_stats_source_count(stats): return _lib.fw_stats_source_count(stats)
_lib.fw_stats_source_name.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_stats_source_name.restype = ctypes.c_char_p
def fw_stats_source_name(stats, index): return (_lib.fw_stats_source_name(stats, index) or b'').decode('utf-8')
_lib.fw_stats_to_data.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_stats_to_data.restype = ctypes.c_int32
def fw_stats_to_data(stats, data, path): return _lib.fw_stats_to_data(stats, data, _s(path))
_lib.fw_stats_from_data.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_stats_from_data.restype = ctypes.c_int32
def fw_stats_from_data(stats, data, path): return _lib.fw_stats_from_data(stats, data, _s(path))
# fw_dialog.h
_lib.fw_dialog_create.argtypes = []
_lib.fw_dialog_create.restype = ctypes.c_uint32
def fw_dialog_create(): return _lib.fw_dialog_create()
_lib.fw_dialog_free.argtypes = [ctypes.c_uint32]
_lib.fw_dialog_free.restype = None
def fw_dialog_free(dialog): return _lib.fw_dialog_free(dialog)
_lib.fw_dialog_load.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_dialog_load.restype = ctypes.c_int32
def fw_dialog_load(dialog, data, path): return _lib.fw_dialog_load(dialog, data, _s(path))
_lib.fw_dialog_add_node.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_char_p]
_lib.fw_dialog_add_node.restype = None
def fw_dialog_add_node(dialog, node, speaker, text): return _lib.fw_dialog_add_node(dialog, _s(node), _s(speaker), _s(text))
_lib.fw_dialog_add_choice.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_char_p]
_lib.fw_dialog_add_choice.restype = None
def fw_dialog_add_choice(dialog, node, text, to, condition, actions): return _lib.fw_dialog_add_choice(dialog, _s(node), _s(text), _s(to), _s(condition), _s(actions))
_lib.fw_dialog_add_next.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_char_p]
_lib.fw_dialog_add_next.restype = None
def fw_dialog_add_next(dialog, node, to, condition): return _lib.fw_dialog_add_next(dialog, _s(node), _s(to), _s(condition))
_lib.fw_dialog_set_actions.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_char_p]
_lib.fw_dialog_set_actions.restype = None
def fw_dialog_set_actions(dialog, node, actions): return _lib.fw_dialog_set_actions(dialog, _s(node), _s(actions))
_lib.fw_dialog_has_node.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_dialog_has_node.restype = ctypes.c_int32
def fw_dialog_has_node(dialog, node): return _lib.fw_dialog_has_node(dialog, _s(node))
_lib.fw_dialog_check_all.argtypes = [ctypes.c_uint32]
_lib.fw_dialog_check_all.restype = ctypes.c_int32
def fw_dialog_check_all(dialog): return _lib.fw_dialog_check_all(dialog)
_lib.fw_dialog_variables.argtypes = [ctypes.c_uint32]
_lib.fw_dialog_variables.restype = ctypes.c_uint32
def fw_dialog_variables(dialog): return _lib.fw_dialog_variables(dialog)
_lib.fw_dialog_set_variables.argtypes = [ctypes.c_uint32, ctypes.c_uint32]
_lib.fw_dialog_set_variables.restype = None
def fw_dialog_set_variables(dialog, variables): return _lib.fw_dialog_set_variables(dialog, variables)
_lib.fw_dialog_test.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_dialog_test.restype = ctypes.c_int32
def fw_dialog_test(dialog, condition): return _lib.fw_dialog_test(dialog, _s(condition))
_lib.fw_dialog_run.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_dialog_run.restype = None
def fw_dialog_run(dialog, actions): return _lib.fw_dialog_run(dialog, _s(actions))
_lib.fw_dialog_start.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_dialog_start.restype = ctypes.c_int32
def fw_dialog_start(dialog, node): return _lib.fw_dialog_start(dialog, _s(node))
_lib.fw_dialog_end.argtypes = [ctypes.c_uint32]
_lib.fw_dialog_end.restype = None
def fw_dialog_end(dialog): return _lib.fw_dialog_end(dialog)
_lib.fw_dialog_is_active.argtypes = [ctypes.c_uint32]
_lib.fw_dialog_is_active.restype = ctypes.c_int32
def fw_dialog_is_active(dialog): return _lib.fw_dialog_is_active(dialog)
_lib.fw_dialog_node.argtypes = [ctypes.c_uint32]
_lib.fw_dialog_node.restype = ctypes.c_char_p
def fw_dialog_node(dialog): return (_lib.fw_dialog_node(dialog) or b'').decode('utf-8')
_lib.fw_dialog_speaker.argtypes = [ctypes.c_uint32]
_lib.fw_dialog_speaker.restype = ctypes.c_char_p
def fw_dialog_speaker(dialog): return (_lib.fw_dialog_speaker(dialog) or b'').decode('utf-8')
_lib.fw_dialog_text.argtypes = [ctypes.c_uint32]
_lib.fw_dialog_text.restype = ctypes.c_char_p
def fw_dialog_text(dialog): return (_lib.fw_dialog_text(dialog) or b'').decode('utf-8')
_lib.fw_dialog_choice_count.argtypes = [ctypes.c_uint32]
_lib.fw_dialog_choice_count.restype = ctypes.c_int32
def fw_dialog_choice_count(dialog): return _lib.fw_dialog_choice_count(dialog)
_lib.fw_dialog_choice_text.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_dialog_choice_text.restype = ctypes.c_char_p
def fw_dialog_choice_text(dialog, index): return (_lib.fw_dialog_choice_text(dialog, index) or b'').decode('utf-8')
_lib.fw_dialog_choose.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_dialog_choose.restype = ctypes.c_int32
def fw_dialog_choose(dialog, index): return _lib.fw_dialog_choose(dialog, index)
_lib.fw_dialog_advance.argtypes = [ctypes.c_uint32]
_lib.fw_dialog_advance.restype = ctypes.c_int32
def fw_dialog_advance(dialog): return _lib.fw_dialog_advance(dialog)
_lib.fw_dialog_next_event.argtypes = [ctypes.c_uint32]
_lib.fw_dialog_next_event.restype = ctypes.c_char_p
def fw_dialog_next_event(dialog): return (_lib.fw_dialog_next_event(dialog) or b'').decode('utf-8')
_lib.fw_dialog_set_speed.argtypes = [ctypes.c_uint32, ctypes.c_float]
_lib.fw_dialog_set_speed.restype = None
def fw_dialog_set_speed(dialog, letters_per_second): return _lib.fw_dialog_set_speed(dialog, letters_per_second)
_lib.fw_dialog_is_typing.argtypes = [ctypes.c_uint32]
_lib.fw_dialog_is_typing.restype = ctypes.c_int32
def fw_dialog_is_typing(dialog): return _lib.fw_dialog_is_typing(dialog)
_lib.fw_dialog_visible_text.argtypes = [ctypes.c_uint32]
_lib.fw_dialog_visible_text.restype = ctypes.c_char_p
def fw_dialog_visible_text(dialog): return (_lib.fw_dialog_visible_text(dialog) or b'').decode('utf-8')
_lib.fw_dialog_update.argtypes = [ctypes.c_uint32]
_lib.fw_dialog_update.restype = ctypes.c_int32
def fw_dialog_update(dialog): return _lib.fw_dialog_update(dialog)
_lib.fw_dialog_draw.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_dialog_draw.restype = None
def fw_dialog_draw(dialog, font, x, y, width, height): return _lib.fw_dialog_draw(dialog, font, x, y, width, height)
_lib.fw_dialog_selected.argtypes = [ctypes.c_uint32]
_lib.fw_dialog_selected.restype = ctypes.c_int32
def fw_dialog_selected(dialog): return _lib.fw_dialog_selected(dialog)
_lib.fw_dialog_set_colors.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_uint32, ctypes.c_uint32]
_lib.fw_dialog_set_colors.restype = None
def fw_dialog_set_colors(box, text, speaker, selected): return _lib.fw_dialog_set_colors(box, text, speaker, selected)
# fw_quest.h
_lib.fw_quests_create.argtypes = [ctypes.c_uint32]
_lib.fw_quests_create.restype = ctypes.c_uint32
def fw_quests_create(state): return _lib.fw_quests_create(state)
_lib.fw_quests_free.argtypes = [ctypes.c_uint32]
_lib.fw_quests_free.restype = None
def fw_quests_free(quests): return _lib.fw_quests_free(quests)
_lib.fw_quests_data.argtypes = [ctypes.c_uint32]
_lib.fw_quests_data.restype = ctypes.c_uint32
def fw_quests_data(quests): return _lib.fw_quests_data(quests)
_lib.fw_quest_define.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_int32]
_lib.fw_quest_define.restype = None
def fw_quest_define(quests, id, title, description, goal): return _lib.fw_quest_define(quests, _s(id), _s(title), _s(description), goal)
_lib.fw_quest_start.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_quest_start.restype = ctypes.c_int32
def fw_quest_start(quests, id): return _lib.fw_quest_start(quests, _s(id))
_lib.fw_quest_advance.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_int32]
_lib.fw_quest_advance.restype = None
def fw_quest_advance(quests, id, amount): return _lib.fw_quest_advance(quests, _s(id), amount)
_lib.fw_quest_complete.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_quest_complete.restype = ctypes.c_int32
def fw_quest_complete(quests, id): return _lib.fw_quest_complete(quests, _s(id))
_lib.fw_quest_fail.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_quest_fail.restype = None
def fw_quest_fail(quests, id): return _lib.fw_quest_fail(quests, _s(id))
_lib.fw_quest_state.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_quest_state.restype = ctypes.c_int32
def fw_quest_state(quests, id): return _lib.fw_quest_state(quests, _s(id))
_lib.fw_quest_progress.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_quest_progress.restype = ctypes.c_int32
def fw_quest_progress(quests, id): return _lib.fw_quest_progress(quests, _s(id))
_lib.fw_quest_goal.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_quest_goal.restype = ctypes.c_int32
def fw_quest_goal(quests, id): return _lib.fw_quest_goal(quests, _s(id))
_lib.fw_quest_title.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_quest_title.restype = ctypes.c_char_p
def fw_quest_title(quests, id): return (_lib.fw_quest_title(quests, _s(id)) or b'').decode('utf-8')
_lib.fw_quest_description.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_quest_description.restype = ctypes.c_char_p
def fw_quest_description(quests, id): return (_lib.fw_quest_description(quests, _s(id)) or b'').decode('utf-8')
_lib.fw_quest_count.argtypes = [ctypes.c_uint32]
_lib.fw_quest_count.restype = ctypes.c_int32
def fw_quest_count(quests): return _lib.fw_quest_count(quests)
_lib.fw_quest_id.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_quest_id.restype = ctypes.c_char_p
def fw_quest_id(quests, index): return (_lib.fw_quest_id(quests, index) or b'').decode('utf-8')
_lib.fw_quests_next_change.argtypes = [ctypes.c_uint32]
_lib.fw_quests_next_change.restype = ctypes.c_char_p
def fw_quests_next_change(quests): return (_lib.fw_quests_next_change(quests) or b'').decode('utf-8')
# fw_world.h
_lib.fw_world_create.argtypes = [ctypes.c_uint32]
_lib.fw_world_create.restype = ctypes.c_uint32
def fw_world_create(state): return _lib.fw_world_create(state)
_lib.fw_world_free.argtypes = [ctypes.c_uint32]
_lib.fw_world_free.restype = None
def fw_world_free(world): return _lib.fw_world_free(world)
_lib.fw_world_data.argtypes = [ctypes.c_uint32]
_lib.fw_world_data.restype = ctypes.c_uint32
def fw_world_data(world): return _lib.fw_world_data(world)
_lib.fw_world_load.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_world_load.restype = ctypes.c_int32
def fw_world_load(world, data, path): return _lib.fw_world_load(world, data, _s(path))
_lib.fw_world_add_zone.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_char_p]
_lib.fw_world_add_zone.restype = None
def fw_world_add_zone(world, zone, map_path): return _lib.fw_world_add_zone(world, _s(zone), _s(map_path))
_lib.fw_world_add_spawn.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_int32, ctypes.c_int32]
_lib.fw_world_add_spawn.restype = None
def fw_world_add_spawn(world, zone, spawn, col, row): return _lib.fw_world_add_spawn(world, _s(zone), _s(spawn), col, row)
_lib.fw_world_add_link.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_int32, ctypes.c_int32, ctypes.c_char_p, ctypes.c_char_p]
_lib.fw_world_add_link.restype = None
def fw_world_add_link(world, zone, col, row, to_zone, to_spawn): return _lib.fw_world_add_link(world, _s(zone), col, row, _s(to_zone), _s(to_spawn))
_lib.fw_world_zone_count.argtypes = [ctypes.c_uint32]
_lib.fw_world_zone_count.restype = ctypes.c_int32
def fw_world_zone_count(world): return _lib.fw_world_zone_count(world)
_lib.fw_world_zone_name.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_world_zone_name.restype = ctypes.c_char_p
def fw_world_zone_name(world, index): return (_lib.fw_world_zone_name(world, index) or b'').decode('utf-8')
_lib.fw_world_visited.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_world_visited.restype = ctypes.c_int32
def fw_world_visited(world, zone): return _lib.fw_world_visited(world, _s(zone))
_lib.fw_world_set_entity_tag.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_world_set_entity_tag.restype = None
def fw_world_set_entity_tag(world, tag): return _lib.fw_world_set_entity_tag(world, _s(tag))
_lib.fw_world_enter.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_char_p]
_lib.fw_world_enter.restype = ctypes.c_int32
def fw_world_enter(world, zone, spawn): return _lib.fw_world_enter(world, _s(zone), _s(spawn))
_lib.fw_world_go.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_char_p]
_lib.fw_world_go.restype = ctypes.c_int32
def fw_world_go(world, zone, spawn): return _lib.fw_world_go(world, _s(zone), _s(spawn))
_lib.fw_world_set_fade.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_uint32]
_lib.fw_world_set_fade.restype = None
def fw_world_set_fade(world, seconds, color): return _lib.fw_world_set_fade(world, seconds, color)
_lib.fw_world_changing.argtypes = [ctypes.c_uint32]
_lib.fw_world_changing.restype = ctypes.c_int32
def fw_world_changing(world): return _lib.fw_world_changing(world)
_lib.fw_world_entered.argtypes = [ctypes.c_uint32]
_lib.fw_world_entered.restype = ctypes.c_int32
def fw_world_entered(world): return _lib.fw_world_entered(world)
_lib.fw_world_first_visit.argtypes = [ctypes.c_uint32]
_lib.fw_world_first_visit.restype = ctypes.c_int32
def fw_world_first_visit(world): return _lib.fw_world_first_visit(world)
_lib.fw_world_zone.argtypes = [ctypes.c_uint32]
_lib.fw_world_zone.restype = ctypes.c_char_p
def fw_world_zone(world): return (_lib.fw_world_zone(world) or b'').decode('utf-8')
_lib.fw_world_grid.argtypes = [ctypes.c_uint32]
_lib.fw_world_grid.restype = ctypes.c_uint32
def fw_world_grid(world): return _lib.fw_world_grid(world)
_lib.fw_world_spawn_col.argtypes = [ctypes.c_uint32]
_lib.fw_world_spawn_col.restype = ctypes.c_int32
def fw_world_spawn_col(world): return _lib.fw_world_spawn_col(world)
_lib.fw_world_spawn_row.argtypes = [ctypes.c_uint32]
_lib.fw_world_spawn_row.restype = ctypes.c_int32
def fw_world_spawn_row(world): return _lib.fw_world_spawn_row(world)
_lib.fw_world_link_to.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_world_link_to.restype = ctypes.c_char_p
def fw_world_link_to(world, col, row): return (_lib.fw_world_link_to(world, col, row) or b'').decode('utf-8')
_lib.fw_world_take_link.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_world_take_link.restype = ctypes.c_int32
def fw_world_take_link(world, col, row): return _lib.fw_world_take_link(world, col, row)
_lib.fw_world_mark.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_world_mark.restype = None
def fw_world_mark(world, key): return _lib.fw_world_mark(world, _s(key))
_lib.fw_world_unmark.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_world_unmark.restype = None
def fw_world_unmark(world, key): return _lib.fw_world_unmark(world, _s(key))
_lib.fw_world_is_marked.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_world_is_marked.restype = ctypes.c_int32
def fw_world_is_marked(world, key): return _lib.fw_world_is_marked(world, _s(key))
_lib.fw_world_store.argtypes = [ctypes.c_uint32]
_lib.fw_world_store.restype = None
def fw_world_store(world): return _lib.fw_world_store(world)
_lib.fw_world_restore.argtypes = [ctypes.c_uint32]
_lib.fw_world_restore.restype = ctypes.c_int32
def fw_world_restore(world): return _lib.fw_world_restore(world)
# fw_tileset.h
_lib.fw_tileset_create.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_tileset_create.restype = ctypes.c_uint32
def fw_tileset_create(sheet, tile_w, tile_h): return _lib.fw_tileset_create(sheet, tile_w, tile_h)
_lib.fw_tileset_free.argtypes = [ctypes.c_uint32]
_lib.fw_tileset_free.restype = None
def fw_tileset_free(tileset): return _lib.fw_tileset_free(tileset)
_lib.fw_tileset_set_tile.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_int32]
_lib.fw_tileset_set_tile.restype = None
def fw_tileset_set_tile(tileset, chars, frame): return _lib.fw_tileset_set_tile(tileset, _s(chars), frame)
_lib.fw_tileset_set_variants.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_int32, ctypes.c_int32]
_lib.fw_tileset_set_variants.restype = None
def fw_tileset_set_variants(tileset, chars, first_frame, count): return _lib.fw_tileset_set_variants(tileset, _s(chars), first_frame, count)
_lib.fw_tileset_load.argtypes = [ctypes.c_char_p]
_lib.fw_tileset_load.restype = ctypes.c_uint32
def fw_tileset_load(json_path): return _lib.fw_tileset_load(_s(json_path))
_lib.fw_tileset_set_region.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_tileset_set_region.restype = None
def fw_tileset_set_region(tileset, frame, sx, sy, sw, sh, anchor_x, anchor_y): return _lib.fw_tileset_set_region(tileset, frame, sx, sy, sw, sh, anchor_x, anchor_y)
_lib.fw_tileset_set_variant_list.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_char_p]
_lib.fw_tileset_set_variant_list.restype = None
def fw_tileset_set_variant_list(tileset, chars, frames): return _lib.fw_tileset_set_variant_list(tileset, _s(chars), _s(frames))
_lib.fw_tileset_set_autotile_list.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_int32, ctypes.c_char_p]
_lib.fw_tileset_set_autotile_list.restype = None
def fw_tileset_set_autotile_list(tileset, chars, frames, mode, joins): return _lib.fw_tileset_set_autotile_list(tileset, _s(chars), _s(frames), mode, _s(joins))
_lib.fw_tileset_set_autotile.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_int32, ctypes.c_int32, ctypes.c_char_p]
_lib.fw_tileset_set_autotile.restype = None
def fw_tileset_set_autotile(tileset, chars, first_frame, mode, joins): return _lib.fw_tileset_set_autotile(tileset, _s(chars), first_frame, mode, _s(joins))
_lib.fw_tileset_set_animation.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_int32, ctypes.c_float, ctypes.c_int32]
_lib.fw_tileset_set_animation.restype = None
def fw_tileset_set_animation(tileset, chars, steps, fps, stride): return _lib.fw_tileset_set_animation(tileset, _s(chars), steps, fps, stride)
_lib.fw_tileset_set_under.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_int32]
_lib.fw_tileset_set_under.restype = None
def fw_tileset_set_under(tileset, chars, under): return _lib.fw_tileset_set_under(tileset, _s(chars), under)
_lib.fw_tileset_set_raised.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_int32]
_lib.fw_tileset_set_raised.restype = None
def fw_tileset_set_raised(tileset, chars, raised): return _lib.fw_tileset_set_raised(tileset, _s(chars), raised)
_lib.fw_tileset_clear.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_tileset_clear.restype = None
def fw_tileset_clear(tileset, chars): return _lib.fw_tileset_clear(tileset, _s(chars))
_lib.fw_tileset_draw.argtypes = [ctypes.c_uint32, ctypes.c_uint32]
_lib.fw_tileset_draw.restype = None
def fw_tileset_draw(tileset, grid): return _lib.fw_tileset_draw(tileset, grid)
_lib.fw_tileset_draw_part.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_int32]
_lib.fw_tileset_draw_part.restype = None
def fw_tileset_draw_part(tileset, grid, part): return _lib.fw_tileset_draw_part(tileset, grid, part)
_lib.fw_tileset_frame.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_tileset_frame.restype = ctypes.c_int32
def fw_tileset_frame(tileset, grid, col, row): return _lib.fw_tileset_frame(tileset, grid, col, row)
_lib.fw_tileset_draw_value.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_tileset_draw_value.restype = None
def fw_tileset_draw_value(tileset, value, x, y, w, h): return _lib.fw_tileset_draw_value(tileset, value, x, y, w, h)
_lib.fw_autotile_index.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32, ctypes.c_int32, ctypes.c_char_p]
_lib.fw_autotile_index.restype = ctypes.c_int32
def fw_autotile_index(grid, col, row, mode, joins): return _lib.fw_autotile_index(grid, col, row, mode, _s(joins))
_lib.fw_autotile_blob_mask.argtypes = [ctypes.c_int32]
_lib.fw_autotile_blob_mask.restype = ctypes.c_int32
def fw_autotile_blob_mask(index): return _lib.fw_autotile_blob_mask(index)
# fw_crowd.h
_lib.fw_crowd_create.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_crowd_create.restype = ctypes.c_uint32
def fw_crowd_create(grid, walkable): return _lib.fw_crowd_create(grid, _s(walkable))
_lib.fw_crowd_free.argtypes = [ctypes.c_uint32]
_lib.fw_crowd_free.restype = None
def fw_crowd_free(crowd): return _lib.fw_crowd_free(crowd)
_lib.fw_crowd_update.argtypes = [ctypes.c_uint32, ctypes.c_float]
_lib.fw_crowd_update.restype = None
def fw_crowd_update(crowd, dt): return _lib.fw_crowd_update(crowd, dt)
_lib.fw_crowd_count.argtypes = [ctypes.c_uint32]
_lib.fw_crowd_count.restype = ctypes.c_int32
def fw_crowd_count(crowd): return _lib.fw_crowd_count(crowd)
_lib.fw_crowd_agent_at.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_crowd_agent_at.restype = ctypes.c_uint32
def fw_crowd_agent_at(crowd, x, y): return _lib.fw_crowd_agent_at(crowd, x, y)
_lib.fw_crowd_count_in_rect.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_crowd_count_in_rect.restype = ctypes.c_int32
def fw_crowd_count_in_rect(crowd, x, y, w, h): return _lib.fw_crowd_count_in_rect(crowd, x, y, w, h)
_lib.fw_crowd_find_spot.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_crowd_find_spot.restype = ctypes.c_int32
def fw_crowd_find_spot(crowd, x, y, radius): return _lib.fw_crowd_find_spot(crowd, x, y, radius)
_lib.fw_crowd_spot_x.argtypes = []
_lib.fw_crowd_spot_x.restype = ctypes.c_float
def fw_crowd_spot_x(): return _lib.fw_crowd_spot_x()
_lib.fw_crowd_spot_y.argtypes = []
_lib.fw_crowd_spot_y.restype = ctypes.c_float
def fw_crowd_spot_y(): return _lib.fw_crowd_spot_y()
_lib.fw_crowd_draw_debug.argtypes = [ctypes.c_uint32, ctypes.c_uint32]
_lib.fw_crowd_draw_debug.restype = None
def fw_crowd_draw_debug(crowd, color): return _lib.fw_crowd_draw_debug(crowd, color)
_lib.fw_agent_create.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_agent_create.restype = ctypes.c_uint32
def fw_agent_create(crowd, x, y, radius, speed): return _lib.fw_agent_create(crowd, x, y, radius, speed)
_lib.fw_agent_free.argtypes = [ctypes.c_uint32]
_lib.fw_agent_free.restype = None
def fw_agent_free(agent): return _lib.fw_agent_free(agent)
_lib.fw_agent_x.argtypes = [ctypes.c_uint32]
_lib.fw_agent_x.restype = ctypes.c_float
def fw_agent_x(agent): return _lib.fw_agent_x(agent)
_lib.fw_agent_y.argtypes = [ctypes.c_uint32]
_lib.fw_agent_y.restype = ctypes.c_float
def fw_agent_y(agent): return _lib.fw_agent_y(agent)
_lib.fw_agent_vel_x.argtypes = [ctypes.c_uint32]
_lib.fw_agent_vel_x.restype = ctypes.c_float
def fw_agent_vel_x(agent): return _lib.fw_agent_vel_x(agent)
_lib.fw_agent_vel_y.argtypes = [ctypes.c_uint32]
_lib.fw_agent_vel_y.restype = ctypes.c_float
def fw_agent_vel_y(agent): return _lib.fw_agent_vel_y(agent)
_lib.fw_agent_set_position.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_agent_set_position.restype = None
def fw_agent_set_position(agent, x, y): return _lib.fw_agent_set_position(agent, x, y)
_lib.fw_agent_set_speed.argtypes = [ctypes.c_uint32, ctypes.c_float]
_lib.fw_agent_set_speed.restype = None
def fw_agent_set_speed(agent, speed): return _lib.fw_agent_set_speed(agent, speed)
_lib.fw_agent_set_anchored.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_agent_set_anchored.restype = None
def fw_agent_set_anchored(agent, anchored): return _lib.fw_agent_set_anchored(agent, anchored)
_lib.fw_agent_set_entity.argtypes = [ctypes.c_uint32, ctypes.c_uint32]
_lib.fw_agent_set_entity.restype = None
def fw_agent_set_entity(agent, entity): return _lib.fw_agent_set_entity(agent, entity)
_lib.fw_agent_move_to.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_agent_move_to.restype = ctypes.c_int32
def fw_agent_move_to(agent, x, y): return _lib.fw_agent_move_to(agent, x, y)
_lib.fw_agent_follow.argtypes = [ctypes.c_uint32, ctypes.c_uint32]
_lib.fw_agent_follow.restype = None
def fw_agent_follow(agent, flow): return _lib.fw_agent_follow(agent, flow)
_lib.fw_agent_stop.argtypes = [ctypes.c_uint32]
_lib.fw_agent_stop.restype = None
def fw_agent_stop(agent): return _lib.fw_agent_stop(agent)
_lib.fw_agent_arrived.argtypes = [ctypes.c_uint32]
_lib.fw_agent_arrived.restype = ctypes.c_int32
def fw_agent_arrived(agent): return _lib.fw_agent_arrived(agent)
_lib.fw_agent_is_moving.argtypes = [ctypes.c_uint32]
_lib.fw_agent_is_moving.restype = ctypes.c_int32
def fw_agent_is_moving(agent): return _lib.fw_agent_is_moving(agent)
# fw_production.h
_lib.fw_production_create.argtypes = [ctypes.c_uint32]
_lib.fw_production_create.restype = ctypes.c_uint32
def fw_production_create(store): return _lib.fw_production_create(store)
_lib.fw_production_free.argtypes = [ctypes.c_uint32]
_lib.fw_production_free.restype = None
def fw_production_free(prod): return _lib.fw_production_free(prod)
_lib.fw_production_set_resource.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_float]
_lib.fw_production_set_resource.restype = None
def fw_production_set_resource(prod, name, amount): return _lib.fw_production_set_resource(prod, _s(name), amount)
_lib.fw_production_resource.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_production_resource.restype = ctypes.c_float
def fw_production_resource(prod, name): return _lib.fw_production_resource(prod, _s(name))
_lib.fw_production_add_resource.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_float]
_lib.fw_production_add_resource.restype = None
def fw_production_add_resource(prod, name, amount): return _lib.fw_production_add_resource(prod, _s(name), amount)
_lib.fw_production_can_afford.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_production_can_afford.restype = ctypes.c_int32
def fw_production_can_afford(prod, cost): return _lib.fw_production_can_afford(prod, _s(cost))
_lib.fw_production_pay.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_production_pay.restype = ctypes.c_int32
def fw_production_pay(prod, cost): return _lib.fw_production_pay(prod, _s(cost))
_lib.fw_production_define.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_float, ctypes.c_char_p]
_lib.fw_production_define.restype = None
def fw_production_define(prod, item, seconds, cost): return _lib.fw_production_define(prod, _s(item), seconds, _s(cost))
_lib.fw_production_require.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_char_p]
_lib.fw_production_require.restype = None
def fw_production_require(prod, item, needs): return _lib.fw_production_require(prod, _s(item), _s(needs))
_lib.fw_production_unlock.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_production_unlock.restype = None
def fw_production_unlock(prod, name): return _lib.fw_production_unlock(prod, _s(name))
_lib.fw_production_lock.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_production_lock.restype = None
def fw_production_lock(prod, name): return _lib.fw_production_lock(prod, _s(name))
_lib.fw_production_unlocked.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_production_unlocked.restype = ctypes.c_int32
def fw_production_unlocked(prod, name): return _lib.fw_production_unlocked(prod, _s(name))
_lib.fw_production_can_build.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_production_can_build.restype = ctypes.c_int32
def fw_production_can_build(prod, item): return _lib.fw_production_can_build(prod, _s(item))
_lib.fw_production_missing.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_production_missing.restype = ctypes.c_char_p
def fw_production_missing(prod, item): return (_lib.fw_production_missing(prod, _s(item)) or b'').decode('utf-8')
_lib.fw_production_time.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_production_time.restype = ctypes.c_float
def fw_production_time(prod, item): return _lib.fw_production_time(prod, _s(item))
_lib.fw_production_cost.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_production_cost.restype = ctypes.c_char_p
def fw_production_cost(prod, item): return (_lib.fw_production_cost(prod, _s(item)) or b'').decode('utf-8')
_lib.fw_production_enqueue.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_char_p]
_lib.fw_production_enqueue.restype = ctypes.c_int32
def fw_production_enqueue(prod, queue, item): return _lib.fw_production_enqueue(prod, queue, _s(item))
_lib.fw_production_cancel.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_production_cancel.restype = None
def fw_production_cancel(prod, queue, index): return _lib.fw_production_cancel(prod, queue, index)
_lib.fw_production_clear_queue.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_production_clear_queue.restype = None
def fw_production_clear_queue(prod, queue, refund): return _lib.fw_production_clear_queue(prod, queue, refund)
_lib.fw_production_queue_count.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_production_queue_count.restype = ctypes.c_int32
def fw_production_queue_count(prod, queue): return _lib.fw_production_queue_count(prod, queue)
_lib.fw_production_queue_item.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_production_queue_item.restype = ctypes.c_char_p
def fw_production_queue_item(prod, queue, index): return (_lib.fw_production_queue_item(prod, queue, index) or b'').decode('utf-8')
_lib.fw_production_progress.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_production_progress.restype = ctypes.c_float
def fw_production_progress(prod, queue): return _lib.fw_production_progress(prod, queue)
_lib.fw_production_set_speed.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_float]
_lib.fw_production_set_speed.restype = None
def fw_production_set_speed(prod, queue, multiplier): return _lib.fw_production_set_speed(prod, queue, multiplier)
_lib.fw_production_set_queue_limit.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_production_set_queue_limit.restype = None
def fw_production_set_queue_limit(prod, limit): return _lib.fw_production_set_queue_limit(prod, limit)
_lib.fw_production_update.argtypes = [ctypes.c_uint32, ctypes.c_float]
_lib.fw_production_update.restype = None
def fw_production_update(prod, dt): return _lib.fw_production_update(prod, dt)
_lib.fw_production_poll.argtypes = [ctypes.c_uint32]
_lib.fw_production_poll.restype = ctypes.c_char_p
def fw_production_poll(prod): return (_lib.fw_production_poll(prod) or b'').decode('utf-8')
_lib.fw_production_poll_queue.argtypes = [ctypes.c_uint32]
_lib.fw_production_poll_queue.restype = ctypes.c_int32
def fw_production_poll_queue(prod): return _lib.fw_production_poll_queue(prod)
_lib.fw_production_to_data.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_production_to_data.restype = ctypes.c_int32
def fw_production_to_data(prod, data, path): return _lib.fw_production_to_data(prod, data, _s(path))
_lib.fw_production_from_data.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_production_from_data.restype = ctypes.c_int32
def fw_production_from_data(prod, data, path): return _lib.fw_production_from_data(prod, data, _s(path))
# fw_turns.h
_lib.fw_turns_create.argtypes = []
_lib.fw_turns_create.restype = ctypes.c_uint32
def fw_turns_create(): return _lib.fw_turns_create()
_lib.fw_turns_free.argtypes = [ctypes.c_uint32]
_lib.fw_turns_free.restype = None
def fw_turns_free(turns): return _lib.fw_turns_free(turns)
_lib.fw_turns_add_player.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_turns_add_player.restype = ctypes.c_int32
def fw_turns_add_player(turns, name): return _lib.fw_turns_add_player(turns, _s(name))
_lib.fw_turns_player_count.argtypes = [ctypes.c_uint32]
_lib.fw_turns_player_count.restype = ctypes.c_int32
def fw_turns_player_count(turns): return _lib.fw_turns_player_count(turns)
_lib.fw_turns_player_name.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_turns_player_name.restype = ctypes.c_char_p
def fw_turns_player_name(turns, player): return (_lib.fw_turns_player_name(turns, player) or b'').decode('utf-8')
_lib.fw_turns_set_player_active.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_turns_set_player_active.restype = None
def fw_turns_set_player_active(turns, player, active): return _lib.fw_turns_set_player_active(turns, player, active)
_lib.fw_turns_player_active.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_turns_player_active.restype = ctypes.c_int32
def fw_turns_player_active(turns, player): return _lib.fw_turns_player_active(turns, player)
_lib.fw_turns_active_count.argtypes = [ctypes.c_uint32]
_lib.fw_turns_active_count.restype = ctypes.c_int32
def fw_turns_active_count(turns): return _lib.fw_turns_active_count(turns)
_lib.fw_turns_current.argtypes = [ctypes.c_uint32]
_lib.fw_turns_current.restype = ctypes.c_int32
def fw_turns_current(turns): return _lib.fw_turns_current(turns)
_lib.fw_turns_round.argtypes = [ctypes.c_uint32]
_lib.fw_turns_round.restype = ctypes.c_int32
def fw_turns_round(turns): return _lib.fw_turns_round(turns)
_lib.fw_turns_end_turn.argtypes = [ctypes.c_uint32]
_lib.fw_turns_end_turn.restype = None
def fw_turns_end_turn(turns): return _lib.fw_turns_end_turn(turns)
_lib.fw_turns_started.argtypes = [ctypes.c_uint32]
_lib.fw_turns_started.restype = ctypes.c_int32
def fw_turns_started(turns): return _lib.fw_turns_started(turns)
_lib.fw_turns_add_unit.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_float]
_lib.fw_turns_add_unit.restype = ctypes.c_int32
def fw_turns_add_unit(turns, player, moves): return _lib.fw_turns_add_unit(turns, player, moves)
_lib.fw_turns_remove_unit.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_turns_remove_unit.restype = None
def fw_turns_remove_unit(turns, unit): return _lib.fw_turns_remove_unit(turns, unit)
_lib.fw_turns_unit_exists.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_turns_unit_exists.restype = ctypes.c_int32
def fw_turns_unit_exists(turns, unit): return _lib.fw_turns_unit_exists(turns, unit)
_lib.fw_turns_unit_owner.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_turns_unit_owner.restype = ctypes.c_int32
def fw_turns_unit_owner(turns, unit): return _lib.fw_turns_unit_owner(turns, unit)
_lib.fw_turns_set_unit_owner.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_turns_set_unit_owner.restype = None
def fw_turns_set_unit_owner(turns, unit, player): return _lib.fw_turns_set_unit_owner(turns, unit, player)
_lib.fw_turns_unit_count.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_turns_unit_count.restype = ctypes.c_int32
def fw_turns_unit_count(turns, player): return _lib.fw_turns_unit_count(turns, player)
_lib.fw_turns_unit.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_turns_unit.restype = ctypes.c_int32
def fw_turns_unit(turns, player, index): return _lib.fw_turns_unit(turns, player, index)
_lib.fw_turns_moves.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_turns_moves.restype = ctypes.c_float
def fw_turns_moves(turns, unit): return _lib.fw_turns_moves(turns, unit)
_lib.fw_turns_max_moves.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_turns_max_moves.restype = ctypes.c_float
def fw_turns_max_moves(turns, unit): return _lib.fw_turns_max_moves(turns, unit)
_lib.fw_turns_set_moves.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_float]
_lib.fw_turns_set_moves.restype = None
def fw_turns_set_moves(turns, unit, moves): return _lib.fw_turns_set_moves(turns, unit, moves)
_lib.fw_turns_set_max_moves.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_float]
_lib.fw_turns_set_max_moves.restype = None
def fw_turns_set_max_moves(turns, unit, moves): return _lib.fw_turns_set_max_moves(turns, unit, moves)
_lib.fw_turns_spend.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_float]
_lib.fw_turns_spend.restype = ctypes.c_int32
def fw_turns_spend(turns, unit, amount): return _lib.fw_turns_spend(turns, unit, amount)
_lib.fw_turns_finish.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_turns_finish.restype = None
def fw_turns_finish(turns, unit): return _lib.fw_turns_finish(turns, unit)
_lib.fw_turns_next_unit.argtypes = [ctypes.c_uint32]
_lib.fw_turns_next_unit.restype = ctypes.c_int32
def fw_turns_next_unit(turns): return _lib.fw_turns_next_unit(turns)
_lib.fw_turns_ready_count.argtypes = [ctypes.c_uint32]
_lib.fw_turns_ready_count.restype = ctypes.c_int32
def fw_turns_ready_count(turns): return _lib.fw_turns_ready_count(turns)
_lib.fw_turns_all_done.argtypes = [ctypes.c_uint32]
_lib.fw_turns_all_done.restype = ctypes.c_int32
def fw_turns_all_done(turns): return _lib.fw_turns_all_done(turns)
_lib.fw_turns_wait.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_turns_wait.restype = None
def fw_turns_wait(turns, unit): return _lib.fw_turns_wait(turns, unit)
_lib.fw_turns_set_sleeping.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_turns_set_sleeping.restype = None
def fw_turns_set_sleeping(turns, unit, sleeping): return _lib.fw_turns_set_sleeping(turns, unit, sleeping)
_lib.fw_turns_sleeping.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_turns_sleeping.restype = ctypes.c_int32
def fw_turns_sleeping(turns, unit): return _lib.fw_turns_sleeping(turns, unit)
_lib.fw_turns_to_data.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_turns_to_data.restype = ctypes.c_int32
def fw_turns_to_data(turns, data, path): return _lib.fw_turns_to_data(turns, data, _s(path))
_lib.fw_turns_from_data.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_turns_from_data.restype = ctypes.c_int32
def fw_turns_from_data(turns, data, path): return _lib.fw_turns_from_data(turns, data, _s(path))
# fw_territory.h
_lib.fw_territory_create.argtypes = [ctypes.c_uint32]
_lib.fw_territory_create.restype = ctypes.c_uint32
def fw_territory_create(grid): return _lib.fw_territory_create(grid)
_lib.fw_territory_free.argtypes = [ctypes.c_uint32]
_lib.fw_territory_free.restype = None
def fw_territory_free(territory): return _lib.fw_territory_free(territory)
_lib.fw_territory_set_claimable.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_territory_set_claimable.restype = None
def fw_territory_set_claimable(territory, chars): return _lib.fw_territory_set_claimable(territory, _s(chars))
_lib.fw_territory_add_source.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32, ctypes.c_int32, ctypes.c_float]
_lib.fw_territory_add_source.restype = ctypes.c_int32
def fw_territory_add_source(territory, owner, col, row, radius): return _lib.fw_territory_add_source(territory, owner, col, row, radius)
_lib.fw_territory_remove_source.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_territory_remove_source.restype = None
def fw_territory_remove_source(territory, source): return _lib.fw_territory_remove_source(territory, source)
_lib.fw_territory_source_count.argtypes = [ctypes.c_uint32]
_lib.fw_territory_source_count.restype = ctypes.c_int32
def fw_territory_source_count(territory): return _lib.fw_territory_source_count(territory)
_lib.fw_territory_source.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_territory_source.restype = ctypes.c_int32
def fw_territory_source(territory, index): return _lib.fw_territory_source(territory, index)
_lib.fw_territory_source_owner.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_territory_source_owner.restype = ctypes.c_int32
def fw_territory_source_owner(territory, source): return _lib.fw_territory_source_owner(territory, source)
_lib.fw_territory_set_source_owner.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_territory_set_source_owner.restype = None
def fw_territory_set_source_owner(territory, source, owner): return _lib.fw_territory_set_source_owner(territory, source, owner)
_lib.fw_territory_source_col.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_territory_source_col.restype = ctypes.c_int32
def fw_territory_source_col(territory, source): return _lib.fw_territory_source_col(territory, source)
_lib.fw_territory_source_row.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_territory_source_row.restype = ctypes.c_int32
def fw_territory_source_row(territory, source): return _lib.fw_territory_source_row(territory, source)
_lib.fw_territory_source_radius.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_territory_source_radius.restype = ctypes.c_float
def fw_territory_source_radius(territory, source): return _lib.fw_territory_source_radius(territory, source)
_lib.fw_territory_set_source_radius.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_float]
_lib.fw_territory_set_source_radius.restype = None
def fw_territory_set_source_radius(territory, source, radius): return _lib.fw_territory_set_source_radius(territory, source, radius)
_lib.fw_territory_source_at.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_territory_source_at.restype = ctypes.c_int32
def fw_territory_source_at(territory, col, row): return _lib.fw_territory_source_at(territory, col, row)
_lib.fw_territory_owner.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_territory_owner.restype = ctypes.c_int32
def fw_territory_owner(territory, col, row): return _lib.fw_territory_owner(territory, col, row)
_lib.fw_territory_claimed_by.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_territory_claimed_by.restype = ctypes.c_int32
def fw_territory_claimed_by(territory, col, row): return _lib.fw_territory_claimed_by(territory, col, row)
_lib.fw_territory_count.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_territory_count.restype = ctypes.c_int32
def fw_territory_count(territory, owner): return _lib.fw_territory_count(territory, owner)
_lib.fw_territory_source_cells.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_territory_source_cells.restype = ctypes.c_int32
def fw_territory_source_cells(territory, source): return _lib.fw_territory_source_cells(territory, source)
_lib.fw_territory_set_yield.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_char_p]
_lib.fw_territory_set_yield.restype = None
def fw_territory_set_yield(territory, chars, yield_): return _lib.fw_territory_set_yield(territory, _s(chars), _s(yield_))
_lib.fw_territory_cell_yield.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32, ctypes.c_char_p]
_lib.fw_territory_cell_yield.restype = ctypes.c_float
def fw_territory_cell_yield(territory, col, row, name): return _lib.fw_territory_cell_yield(territory, col, row, _s(name))
_lib.fw_territory_set_worked.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_territory_set_worked.restype = ctypes.c_int32
def fw_territory_set_worked(territory, source, col, row, worked): return _lib.fw_territory_set_worked(territory, source, col, row, worked)
_lib.fw_territory_worked.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_territory_worked.restype = ctypes.c_int32
def fw_territory_worked(territory, col, row): return _lib.fw_territory_worked(territory, col, row)
_lib.fw_territory_worked_count.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_territory_worked_count.restype = ctypes.c_int32
def fw_territory_worked_count(territory, source): return _lib.fw_territory_worked_count(territory, source)
_lib.fw_territory_work_best.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32, ctypes.c_char_p]
_lib.fw_territory_work_best.restype = None
def fw_territory_work_best(territory, source, count, weights): return _lib.fw_territory_work_best(territory, source, count, _s(weights))
_lib.fw_territory_source_yield.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_char_p]
_lib.fw_territory_source_yield.restype = ctypes.c_float
def fw_territory_source_yield(territory, source, name): return _lib.fw_territory_source_yield(territory, source, _s(name))
_lib.fw_territory_set_color.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_uint32]
_lib.fw_territory_set_color.restype = None
def fw_territory_set_color(territory, owner, color): return _lib.fw_territory_set_color(territory, owner, color)
_lib.fw_territory_draw.argtypes = [ctypes.c_uint32]
_lib.fw_territory_draw.restype = None
def fw_territory_draw(territory): return _lib.fw_territory_draw(territory)
_lib.fw_territory_draw_worked.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_uint32]
_lib.fw_territory_draw_worked.restype = None
def fw_territory_draw_worked(territory, source, color): return _lib.fw_territory_draw_worked(territory, source, color)
_lib.fw_territory_to_data.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_territory_to_data.restype = ctypes.c_int32
def fw_territory_to_data(territory, data, path): return _lib.fw_territory_to_data(territory, data, _s(path))
_lib.fw_territory_from_data.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_territory_from_data.restype = ctypes.c_int32
def fw_territory_from_data(territory, data, path): return _lib.fw_territory_from_data(territory, data, _s(path))
# fw_replay.h
_lib.fw_input_simulate_key.argtypes = [ctypes.c_int32, ctypes.c_int32]
_lib.fw_input_simulate_key.restype = None
def fw_input_simulate_key(key, down): return _lib.fw_input_simulate_key(key, down)
_lib.fw_input_simulate_key_tap.argtypes = [ctypes.c_int32]
_lib.fw_input_simulate_key_tap.restype = None
def fw_input_simulate_key_tap(key): return _lib.fw_input_simulate_key_tap(key)
_lib.fw_input_simulate_mouse_move.argtypes = [ctypes.c_float, ctypes.c_float]
_lib.fw_input_simulate_mouse_move.restype = None
def fw_input_simulate_mouse_move(x, y): return _lib.fw_input_simulate_mouse_move(x, y)
_lib.fw_input_simulate_mouse_button.argtypes = [ctypes.c_int32, ctypes.c_int32]
_lib.fw_input_simulate_mouse_button.restype = None
def fw_input_simulate_mouse_button(button, down): return _lib.fw_input_simulate_mouse_button(button, down)
_lib.fw_input_simulate_click.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_int32]
_lib.fw_input_simulate_click.restype = None
def fw_input_simulate_click(x, y, button): return _lib.fw_input_simulate_click(x, y, button)
_lib.fw_input_simulate_wheel.argtypes = [ctypes.c_float]
_lib.fw_input_simulate_wheel.restype = None
def fw_input_simulate_wheel(amount): return _lib.fw_input_simulate_wheel(amount)
_lib.fw_input_simulate_text.argtypes = [ctypes.c_char_p]
_lib.fw_input_simulate_text.restype = None
def fw_input_simulate_text(text): return _lib.fw_input_simulate_text(_s(text))
_lib.fw_input_simulate_pad_button.argtypes = [ctypes.c_int32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_input_simulate_pad_button.restype = None
def fw_input_simulate_pad_button(pad, button, down): return _lib.fw_input_simulate_pad_button(pad, button, down)
_lib.fw_input_simulate_pad_axis.argtypes = [ctypes.c_int32, ctypes.c_int32, ctypes.c_float]
_lib.fw_input_simulate_pad_axis.restype = None
def fw_input_simulate_pad_axis(pad, axis, value): return _lib.fw_input_simulate_pad_axis(pad, axis, value)
_lib.fw_input_simulate_pending.argtypes = []
_lib.fw_input_simulate_pending.restype = ctypes.c_int32
def fw_input_simulate_pending(): return _lib.fw_input_simulate_pending()
_lib.fw_record_start.argtypes = [ctypes.c_char_p]
_lib.fw_record_start.restype = ctypes.c_int32
def fw_record_start(path): return _lib.fw_record_start(_s(path))
_lib.fw_record_stop.argtypes = []
_lib.fw_record_stop.restype = ctypes.c_int32
def fw_record_stop(): return _lib.fw_record_stop()
_lib.fw_record_is_active.argtypes = []
_lib.fw_record_is_active.restype = ctypes.c_int32
def fw_record_is_active(): return _lib.fw_record_is_active()
_lib.fw_record_frames.argtypes = []
_lib.fw_record_frames.restype = ctypes.c_int64
def fw_record_frames(): return _lib.fw_record_frames()
_lib.fw_replay_start.argtypes = [ctypes.c_char_p]
_lib.fw_replay_start.restype = ctypes.c_int32
def fw_replay_start(path): return _lib.fw_replay_start(_s(path))
_lib.fw_replay_stop.argtypes = []
_lib.fw_replay_stop.restype = None
def fw_replay_stop(): return _lib.fw_replay_stop()
_lib.fw_replay_is_active.argtypes = []
_lib.fw_replay_is_active.restype = ctypes.c_int32
def fw_replay_is_active(): return _lib.fw_replay_is_active()
_lib.fw_replay_finished.argtypes = []
_lib.fw_replay_finished.restype = ctypes.c_int32
def fw_replay_finished(): return _lib.fw_replay_finished()
_lib.fw_replay_frame.argtypes = []
_lib.fw_replay_frame.restype = ctypes.c_int64
def fw_replay_frame(): return _lib.fw_replay_frame()
_lib.fw_replay_length.argtypes = []
_lib.fw_replay_length.restype = ctypes.c_int64
def fw_replay_length(): return _lib.fw_replay_length()
_lib.fw_replay_live_key.argtypes = []
_lib.fw_replay_live_key.restype = ctypes.c_int32
def fw_replay_live_key(): return _lib.fw_replay_live_key()
# fw_post.h
_lib.fw_post_set_vignette.argtypes = [ctypes.c_float, ctypes.c_uint32]
_lib.fw_post_set_vignette.restype = None
def fw_post_set_vignette(strength, color): return _lib.fw_post_set_vignette(strength, color)
_lib.fw_post_set_vignette_size.argtypes = [ctypes.c_float]
_lib.fw_post_set_vignette_size.restype = None
def fw_post_set_vignette_size(inner): return _lib.fw_post_set_vignette_size(inner)
_lib.fw_post_set_dither.argtypes = [ctypes.c_int32]
_lib.fw_post_set_dither.restype = None
def fw_post_set_dither(steps): return _lib.fw_post_set_dither(steps)
_lib.fw_post_set_grain.argtypes = [ctypes.c_float]
_lib.fw_post_set_grain.restype = None
def fw_post_set_grain(amount): return _lib.fw_post_set_grain(amount)
_lib.fw_post_set_tint.argtypes = [ctypes.c_uint32]
_lib.fw_post_set_tint.restype = None
def fw_post_set_tint(color): return _lib.fw_post_set_tint(color)
_lib.fw_post_flash.argtypes = [ctypes.c_uint32, ctypes.c_float]
_lib.fw_post_flash.restype = None
def fw_post_flash(color, seconds): return _lib.fw_post_flash(color, seconds)
_lib.fw_post_is_flashing.argtypes = []
_lib.fw_post_is_flashing.restype = ctypes.c_int32
def fw_post_is_flashing(): return _lib.fw_post_is_flashing()
_lib.fw_post_draw.argtypes = []
_lib.fw_post_draw.restype = None
def fw_post_draw(): return _lib.fw_post_draw()
_lib.fw_post_reset.argtypes = []
_lib.fw_post_reset.restype = None
def fw_post_reset(): return _lib.fw_post_reset()
# fw_decal.h
_lib.fw_decal_setup.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_decal_setup.restype = ctypes.c_int32
def fw_decal_setup(x, y, width, height): return _lib.fw_decal_setup(x, y, width, height)
_lib.fw_decal_splat.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_uint32]
_lib.fw_decal_splat.restype = None
def fw_decal_splat(x, y, radius, color): return _lib.fw_decal_splat(x, y, radius, color)
_lib.fw_decal_stamp.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_uint32]
_lib.fw_decal_stamp.restype = None
def fw_decal_stamp(tex, src_x, src_y, src_w, src_h, x, y, angle_deg, tint): return _lib.fw_decal_stamp(tex, src_x, src_y, src_w, src_h, x, y, angle_deg, tint)
_lib.fw_decal_draw.argtypes = []
_lib.fw_decal_draw.restype = None
def fw_decal_draw(): return _lib.fw_decal_draw()
_lib.fw_decal_make.argtypes = [ctypes.c_float, ctypes.c_uint32]
_lib.fw_decal_make.restype = ctypes.c_uint32
def fw_decal_make(radius, color): return _lib.fw_decal_make(radius, color)
_lib.fw_decal_clear.argtypes = []
_lib.fw_decal_clear.restype = None
def fw_decal_clear(): return _lib.fw_decal_clear()
_lib.fw_decal_count.argtypes = []
_lib.fw_decal_count.restype = ctypes.c_int32
def fw_decal_count(): return _lib.fw_decal_count()
# fw_weather.h
_lib.fw_weather_set_rain.argtypes = [ctypes.c_float]
_lib.fw_weather_set_rain.restype = None
def fw_weather_set_rain(amount): return _lib.fw_weather_set_rain(amount)
_lib.fw_weather_set_rain_intensity.argtypes = [ctypes.c_float]
_lib.fw_weather_set_rain_intensity.restype = None
def fw_weather_set_rain_intensity(intensity): return _lib.fw_weather_set_rain_intensity(intensity)
_lib.fw_weather_set_wind.argtypes = [ctypes.c_float]
_lib.fw_weather_set_wind.restype = None
def fw_weather_set_wind(wind): return _lib.fw_weather_set_wind(wind)
_lib.fw_weather_set_snow.argtypes = [ctypes.c_float]
_lib.fw_weather_set_snow.restype = None
def fw_weather_set_snow(amount): return _lib.fw_weather_set_snow(amount)
_lib.fw_weather_set_clouds.argtypes = [ctypes.c_float]
_lib.fw_weather_set_clouds.restype = None
def fw_weather_set_clouds(amount): return _lib.fw_weather_set_clouds(amount)
_lib.fw_weather_snow_level.argtypes = []
_lib.fw_weather_snow_level.restype = ctypes.c_float
def fw_weather_snow_level(): return _lib.fw_weather_snow_level()
_lib.fw_weather_cloud_level.argtypes = []
_lib.fw_weather_cloud_level.restype = ctypes.c_float
def fw_weather_cloud_level(): return _lib.fw_weather_cloud_level()
_lib.fw_weather_wind_level.argtypes = []
_lib.fw_weather_wind_level.restype = ctypes.c_float
def fw_weather_wind_level(): return _lib.fw_weather_wind_level()
_lib.fw_weather_set_fog.argtypes = [ctypes.c_float, ctypes.c_uint32]
_lib.fw_weather_set_fog.restype = None
def fw_weather_set_fog(amount, color): return _lib.fw_weather_set_fog(amount, color)
_lib.fw_weather_set_storm.argtypes = [ctypes.c_float]
_lib.fw_weather_set_storm.restype = None
def fw_weather_set_storm(strikes_per_minute): return _lib.fw_weather_set_storm(strikes_per_minute)
_lib.fw_weather_set_transition.argtypes = [ctypes.c_float]
_lib.fw_weather_set_transition.restype = None
def fw_weather_set_transition(seconds): return _lib.fw_weather_set_transition(seconds)
_lib.fw_weather_lightning.argtypes = []
_lib.fw_weather_lightning.restype = None
def fw_weather_lightning(): return _lib.fw_weather_lightning()
_lib.fw_weather_lightning_level.argtypes = []
_lib.fw_weather_lightning_level.restype = ctypes.c_float
def fw_weather_lightning_level(): return _lib.fw_weather_lightning_level()
_lib.fw_weather_lightning_started.argtypes = []
_lib.fw_weather_lightning_started.restype = ctypes.c_int32
def fw_weather_lightning_started(): return _lib.fw_weather_lightning_started()
_lib.fw_weather_rain_level.argtypes = []
_lib.fw_weather_rain_level.restype = ctypes.c_float
def fw_weather_rain_level(): return _lib.fw_weather_rain_level()
_lib.fw_weather_rain_intensity_level.argtypes = []
_lib.fw_weather_rain_intensity_level.restype = ctypes.c_float
def fw_weather_rain_intensity_level(): return _lib.fw_weather_rain_intensity_level()
_lib.fw_weather_fog_level.argtypes = []
_lib.fw_weather_fog_level.restype = ctypes.c_float
def fw_weather_fog_level(): return _lib.fw_weather_fog_level()
_lib.fw_weather_draw.argtypes = []
_lib.fw_weather_draw.restype = None
def fw_weather_draw(): return _lib.fw_weather_draw()
_lib.fw_weather_reset.argtypes = []
_lib.fw_weather_reset.restype = None
def fw_weather_reset(): return _lib.fw_weather_reset()
# fw_water.h
_lib.fw_water_setup.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_water_setup.restype = ctypes.c_int32
def fw_water_setup(grid, chars): return _lib.fw_water_setup(grid, _s(chars))
_lib.fw_water_set_color.argtypes = [ctypes.c_uint32]
_lib.fw_water_set_color.restype = None
def fw_water_set_color(color): return _lib.fw_water_set_color(color)
_lib.fw_water_set_waves.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_water_set_waves.restype = None
def fw_water_set_waves(amplitude, wavelength, speed): return _lib.fw_water_set_waves(amplitude, wavelength, speed)
_lib.fw_water_set_shimmer.argtypes = [ctypes.c_float]
_lib.fw_water_set_shimmer.restype = None
def fw_water_set_shimmer(amount): return _lib.fw_water_set_shimmer(amount)
_lib.fw_water_is_at.argtypes = [ctypes.c_float, ctypes.c_float]
_lib.fw_water_is_at.restype = ctypes.c_int32
def fw_water_is_at(x, y): return _lib.fw_water_is_at(x, y)
_lib.fw_water_ripple.argtypes = [ctypes.c_float, ctypes.c_float]
_lib.fw_water_ripple.restype = None
def fw_water_ripple(x, y): return _lib.fw_water_ripple(x, y)
_lib.fw_water_begin.argtypes = []
_lib.fw_water_begin.restype = None
def fw_water_begin(): return _lib.fw_water_begin()
_lib.fw_water_reflect.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_int32, ctypes.c_uint32]
_lib.fw_water_reflect.restype = None
def fw_water_reflect(tex, src_x, src_y, src_w, src_h, x, y, w, h, flip, tint): return _lib.fw_water_reflect(tex, src_x, src_y, src_w, src_h, x, y, w, h, flip, tint)
_lib.fw_water_reflect_anim.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_water_reflect_anim.restype = None
def fw_water_reflect_anim(anim, x, y): return _lib.fw_water_reflect_anim(anim, x, y)
_lib.fw_water_end.argtypes = []
_lib.fw_water_end.restype = None
def fw_water_end(): return _lib.fw_water_end()
# fw_ambience.h
_lib.fw_ambience_zone.argtypes = [ctypes.c_char_p, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_ambience_zone.restype = ctypes.c_int32
def fw_ambience_zone(name, x, y, w, h): return _lib.fw_ambience_zone(_s(name), x, y, w, h)
_lib.fw_ambience_zone_cells.argtypes = [ctypes.c_char_p, ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_ambience_zone_cells.restype = ctypes.c_int32
def fw_ambience_zone_cells(name, grid, chars): return _lib.fw_ambience_zone_cells(_s(name), grid, _s(chars))
_lib.fw_ambience_set_default.argtypes = [ctypes.c_char_p]
_lib.fw_ambience_set_default.restype = None
def fw_ambience_set_default(name): return _lib.fw_ambience_set_default(_s(name))
_lib.fw_ambience_clear.argtypes = []
_lib.fw_ambience_clear.restype = None
def fw_ambience_clear(): return _lib.fw_ambience_clear()
_lib.fw_ambience_loop.argtypes = [ctypes.c_char_p, ctypes.c_uint32, ctypes.c_float]
_lib.fw_ambience_loop.restype = ctypes.c_int32
def fw_ambience_loop(zone, sound, volume): return _lib.fw_ambience_loop(_s(zone), sound, volume)
_lib.fw_ambience_random.argtypes = [ctypes.c_char_p, ctypes.c_uint32, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_ambience_random.restype = ctypes.c_int32
def fw_ambience_random(zone, sound, min_seconds, max_seconds, volume): return _lib.fw_ambience_random(_s(zone), sound, min_seconds, max_seconds, volume)
_lib.fw_ambience_reverb.argtypes = [ctypes.c_char_p, ctypes.c_float, ctypes.c_float]
_lib.fw_ambience_reverb.restype = None
def fw_ambience_reverb(zone, amount, room): return _lib.fw_ambience_reverb(_s(zone), amount, room)
_lib.fw_ambience_muffle.argtypes = [ctypes.c_char_p, ctypes.c_float]
_lib.fw_ambience_muffle.restype = None
def fw_ambience_muffle(zone, amount): return _lib.fw_ambience_muffle(_s(zone), amount)
_lib.fw_ambience_set_fade.argtypes = [ctypes.c_float]
_lib.fw_ambience_set_fade.restype = None
def fw_ambience_set_fade(seconds): return _lib.fw_ambience_set_fade(seconds)
_lib.fw_ambience_current.argtypes = []
_lib.fw_ambience_current.restype = ctypes.c_char_p
def fw_ambience_current(): return (_lib.fw_ambience_current() or b'').decode('utf-8')
_lib.fw_ambience_level.argtypes = [ctypes.c_char_p]
_lib.fw_ambience_level.restype = ctypes.c_float
def fw_ambience_level(zone): return _lib.fw_ambience_level(_s(zone))
_lib.fw_ambience_set_volume.argtypes = [ctypes.c_float]
_lib.fw_ambience_set_volume.restype = None
def fw_ambience_set_volume(volume): return _lib.fw_ambience_set_volume(volume)
# fw_brain.h
_lib.fw_brain_create.argtypes = [ctypes.c_char_p]
_lib.fw_brain_create.restype = ctypes.c_uint32
def fw_brain_create(initial_state): return _lib.fw_brain_create(_s(initial_state))
_lib.fw_brain_free.argtypes = [ctypes.c_uint32]
_lib.fw_brain_free.restype = None
def fw_brain_free(brain): return _lib.fw_brain_free(brain)
_lib.fw_brain_add_transition.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_char_p]
_lib.fw_brain_add_transition.restype = ctypes.c_int32
def fw_brain_add_transition(brain, from_, to, condition): return _lib.fw_brain_add_transition(brain, _s(from_), _s(to), _s(condition))
_lib.fw_brain_set_number.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_double]
_lib.fw_brain_set_number.restype = None
def fw_brain_set_number(brain, name, value): return _lib.fw_brain_set_number(brain, _s(name), value)
_lib.fw_brain_set_bool.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_int32]
_lib.fw_brain_set_bool.restype = None
def fw_brain_set_bool(brain, name, value): return _lib.fw_brain_set_bool(brain, _s(name), value)
_lib.fw_brain_number.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_brain_number.restype = ctypes.c_double
def fw_brain_number(brain, name): return _lib.fw_brain_number(brain, _s(name))
_lib.fw_brain_data.argtypes = [ctypes.c_uint32]
_lib.fw_brain_data.restype = ctypes.c_uint32
def fw_brain_data(brain): return _lib.fw_brain_data(brain)
_lib.fw_brain_update.argtypes = [ctypes.c_uint32, ctypes.c_float]
_lib.fw_brain_update.restype = None
def fw_brain_update(brain, dt): return _lib.fw_brain_update(brain, dt)
_lib.fw_brain_go.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_brain_go.restype = None
def fw_brain_go(brain, state): return _lib.fw_brain_go(brain, _s(state))
_lib.fw_brain_state.argtypes = [ctypes.c_uint32]
_lib.fw_brain_state.restype = ctypes.c_char_p
def fw_brain_state(brain): return (_lib.fw_brain_state(brain) or b'').decode('utf-8')
_lib.fw_brain_previous.argtypes = [ctypes.c_uint32]
_lib.fw_brain_previous.restype = ctypes.c_char_p
def fw_brain_previous(brain): return (_lib.fw_brain_previous(brain) or b'').decode('utf-8')
_lib.fw_brain_is.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_brain_is.restype = ctypes.c_int32
def fw_brain_is(brain, state): return _lib.fw_brain_is(brain, _s(state))
_lib.fw_brain_entered.argtypes = [ctypes.c_uint32]
_lib.fw_brain_entered.restype = ctypes.c_int32
def fw_brain_entered(brain): return _lib.fw_brain_entered(brain)
_lib.fw_brain_time.argtypes = [ctypes.c_uint32]
_lib.fw_brain_time.restype = ctypes.c_float
def fw_brain_time(brain): return _lib.fw_brain_time(brain)
# fw_senses.h
_lib.fw_senses_create.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_senses_create.restype = ctypes.c_uint32
def fw_senses_create(view_range, view_angle_deg, hearing): return _lib.fw_senses_create(view_range, view_angle_deg, hearing)
_lib.fw_senses_free.argtypes = [ctypes.c_uint32]
_lib.fw_senses_free.restype = None
def fw_senses_free(senses): return _lib.fw_senses_free(senses)
_lib.fw_senses_set_walls.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_senses_set_walls.restype = None
def fw_senses_set_walls(senses, grid, opaque): return _lib.fw_senses_set_walls(senses, grid, _s(opaque))
_lib.fw_senses_set_near.argtypes = [ctypes.c_uint32, ctypes.c_float]
_lib.fw_senses_set_near.restype = None
def fw_senses_set_near(senses, radius): return _lib.fw_senses_set_near(senses, radius)
_lib.fw_senses_set_memory.argtypes = [ctypes.c_uint32, ctypes.c_float]
_lib.fw_senses_set_memory.restype = None
def fw_senses_set_memory(senses, seconds): return _lib.fw_senses_set_memory(senses, seconds)
_lib.fw_senses_set_alert_speed.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_senses_set_alert_speed.restype = None
def fw_senses_set_alert_speed(senses, rise, fall): return _lib.fw_senses_set_alert_speed(senses, rise, fall)
_lib.fw_senses_set_view.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_senses_set_view.restype = None
def fw_senses_set_view(senses, view_range, view_angle_deg): return _lib.fw_senses_set_view(senses, view_range, view_angle_deg)
_lib.fw_senses_update.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_senses_update.restype = None
def fw_senses_update(senses, x, y, facing_deg, target_x, target_y, dt): return _lib.fw_senses_update(senses, x, y, facing_deg, target_x, target_y, dt)
_lib.fw_senses_sees.argtypes = [ctypes.c_uint32]
_lib.fw_senses_sees.restype = ctypes.c_int32
def fw_senses_sees(senses): return _lib.fw_senses_sees(senses)
_lib.fw_senses_heard.argtypes = [ctypes.c_uint32]
_lib.fw_senses_heard.restype = ctypes.c_int32
def fw_senses_heard(senses): return _lib.fw_senses_heard(senses)
_lib.fw_senses_awareness.argtypes = [ctypes.c_uint32]
_lib.fw_senses_awareness.restype = ctypes.c_float
def fw_senses_awareness(senses): return _lib.fw_senses_awareness(senses)
_lib.fw_senses_alerted.argtypes = [ctypes.c_uint32]
_lib.fw_senses_alerted.restype = ctypes.c_int32
def fw_senses_alerted(senses): return _lib.fw_senses_alerted(senses)
_lib.fw_senses_remembers.argtypes = [ctypes.c_uint32]
_lib.fw_senses_remembers.restype = ctypes.c_int32
def fw_senses_remembers(senses): return _lib.fw_senses_remembers(senses)
_lib.fw_senses_last_x.argtypes = [ctypes.c_uint32]
_lib.fw_senses_last_x.restype = ctypes.c_float
def fw_senses_last_x(senses): return _lib.fw_senses_last_x(senses)
_lib.fw_senses_last_y.argtypes = [ctypes.c_uint32]
_lib.fw_senses_last_y.restype = ctypes.c_float
def fw_senses_last_y(senses): return _lib.fw_senses_last_y(senses)
_lib.fw_senses_last_age.argtypes = [ctypes.c_uint32]
_lib.fw_senses_last_age.restype = ctypes.c_float
def fw_senses_last_age(senses): return _lib.fw_senses_last_age(senses)
_lib.fw_senses_forget.argtypes = [ctypes.c_uint32]
_lib.fw_senses_forget.restype = None
def fw_senses_forget(senses): return _lib.fw_senses_forget(senses)
_lib.fw_senses_noise.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_senses_noise.restype = None
def fw_senses_noise(x, y, radius): return _lib.fw_senses_noise(x, y, radius)
_lib.fw_senses_draw.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_uint32]
_lib.fw_senses_draw.restype = None
def fw_senses_draw(senses, x, y, facing_deg, color): return _lib.fw_senses_draw(senses, x, y, facing_deg, color)
# fw_lang.h
_lib.fw_lang_load.argtypes = [ctypes.c_char_p]
_lib.fw_lang_load.restype = ctypes.c_int32
def fw_lang_load(path): return _lib.fw_lang_load(_s(path))
_lib.fw_lang_load_data.argtypes = [ctypes.c_uint32]
_lib.fw_lang_load_data.restype = ctypes.c_int32
def fw_lang_load_data(data): return _lib.fw_lang_load_data(data)
_lib.fw_lang_set.argtypes = [ctypes.c_char_p]
_lib.fw_lang_set.restype = ctypes.c_int32
def fw_lang_set(code): return _lib.fw_lang_set(_s(code))
_lib.fw_lang_current.argtypes = []
_lib.fw_lang_current.restype = ctypes.c_char_p
def fw_lang_current(): return (_lib.fw_lang_current() or b'').decode('utf-8')
_lib.fw_lang_set_fallback.argtypes = [ctypes.c_char_p]
_lib.fw_lang_set_fallback.restype = None
def fw_lang_set_fallback(code): return _lib.fw_lang_set_fallback(_s(code))
_lib.fw_lang_count.argtypes = []
_lib.fw_lang_count.restype = ctypes.c_int32
def fw_lang_count(): return _lib.fw_lang_count()
_lib.fw_lang_code.argtypes = [ctypes.c_int32]
_lib.fw_lang_code.restype = ctypes.c_char_p
def fw_lang_code(index): return (_lib.fw_lang_code(index) or b'').decode('utf-8')
_lib.fw_lang_name.argtypes = [ctypes.c_int32]
_lib.fw_lang_name.restype = ctypes.c_char_p
def fw_lang_name(index): return (_lib.fw_lang_name(index) or b'').decode('utf-8')
_lib.fw_lang_system.argtypes = []
_lib.fw_lang_system.restype = ctypes.c_char_p
def fw_lang_system(): return (_lib.fw_lang_system() or b'').decode('utf-8')
_lib.fw_lang_clear.argtypes = []
_lib.fw_lang_clear.restype = None
def fw_lang_clear(): return _lib.fw_lang_clear()
_lib.fw_tr.argtypes = [ctypes.c_char_p]
_lib.fw_tr.restype = ctypes.c_char_p
def fw_tr(key): return (_lib.fw_tr(_s(key)) or b'').decode('utf-8')
_lib.fw_tr_count.argtypes = [ctypes.c_char_p, ctypes.c_int32]
_lib.fw_tr_count.restype = ctypes.c_char_p
def fw_tr_count(key, n): return (_lib.fw_tr_count(_s(key), n) or b'').decode('utf-8')
_lib.fw_tr_vars.argtypes = [ctypes.c_char_p, ctypes.c_uint32]
_lib.fw_tr_vars.restype = ctypes.c_char_p
def fw_tr_vars(key, vars): return (_lib.fw_tr_vars(_s(key), vars) or b'').decode('utf-8')
_lib.fw_tr_has.argtypes = [ctypes.c_char_p]
_lib.fw_tr_has.restype = ctypes.c_int32
def fw_tr_has(key): return _lib.fw_tr_has(_s(key))
_lib.fw_lang_missing.argtypes = []
_lib.fw_lang_missing.restype = ctypes.c_int32
def fw_lang_missing(): return _lib.fw_lang_missing()
_lib.fw_utf8_length.argtypes = [ctypes.c_char_p]
_lib.fw_utf8_length.restype = ctypes.c_int32
def fw_utf8_length(text): return _lib.fw_utf8_length(_s(text))
# fw_savegame.h
_lib.fw_savegame_set_folder.argtypes = [ctypes.c_char_p]
_lib.fw_savegame_set_folder.restype = None
def fw_savegame_set_folder(folder): return _lib.fw_savegame_set_folder(_s(folder))
_lib.fw_savegame_set_version.argtypes = [ctypes.c_int32]
_lib.fw_savegame_set_version.restype = None
def fw_savegame_set_version(version): return _lib.fw_savegame_set_version(version)
_lib.fw_savegame_write.argtypes = [ctypes.c_int32, ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_savegame_write.restype = ctypes.c_int32
def fw_savegame_write(slot, data, label): return _lib.fw_savegame_write(slot, data, _s(label))
_lib.fw_savegame_read.argtypes = [ctypes.c_int32]
_lib.fw_savegame_read.restype = ctypes.c_uint32
def fw_savegame_read(slot): return _lib.fw_savegame_read(slot)
_lib.fw_savegame_exists.argtypes = [ctypes.c_int32]
_lib.fw_savegame_exists.restype = ctypes.c_int32
def fw_savegame_exists(slot): return _lib.fw_savegame_exists(slot)
_lib.fw_savegame_delete.argtypes = [ctypes.c_int32]
_lib.fw_savegame_delete.restype = ctypes.c_int32
def fw_savegame_delete(slot): return _lib.fw_savegame_delete(slot)
_lib.fw_savegame_latest.argtypes = [ctypes.c_int32]
_lib.fw_savegame_latest.restype = ctypes.c_int32
def fw_savegame_latest(max_slot): return _lib.fw_savegame_latest(max_slot)
_lib.fw_savegame_label.argtypes = [ctypes.c_int32]
_lib.fw_savegame_label.restype = ctypes.c_char_p
def fw_savegame_label(slot): return (_lib.fw_savegame_label(slot) or b'').decode('utf-8')
_lib.fw_savegame_date.argtypes = [ctypes.c_int32]
_lib.fw_savegame_date.restype = ctypes.c_char_p
def fw_savegame_date(slot): return (_lib.fw_savegame_date(slot) or b'').decode('utf-8')
_lib.fw_savegame_playtime.argtypes = [ctypes.c_int32]
_lib.fw_savegame_playtime.restype = ctypes.c_float
def fw_savegame_playtime(slot): return _lib.fw_savegame_playtime(slot)
_lib.fw_savegame_version.argtypes = [ctypes.c_int32]
_lib.fw_savegame_version.restype = ctypes.c_int32
def fw_savegame_version(slot): return _lib.fw_savegame_version(slot)
_lib.fw_savegame_clock.argtypes = []
_lib.fw_savegame_clock.restype = ctypes.c_float
def fw_savegame_clock(): return _lib.fw_savegame_clock()
_lib.fw_savegame_set_clock.argtypes = [ctypes.c_float]
_lib.fw_savegame_set_clock.restype = None
def fw_savegame_set_clock(seconds): return _lib.fw_savegame_set_clock(seconds)
_lib.fw_savegame_pause.argtypes = [ctypes.c_int32]
_lib.fw_savegame_pause.restype = None
def fw_savegame_pause(paused): return _lib.fw_savegame_pause(paused)
_lib.fw_format_time.argtypes = [ctypes.c_float]
_lib.fw_format_time.restype = ctypes.c_char_p
def fw_format_time(seconds): return (_lib.fw_format_time(seconds) or b'').decode('utf-8')
# fw_hotreload.h
_lib.fw_hotreload_enable.argtypes = [ctypes.c_int32]
_lib.fw_hotreload_enable.restype = None
def fw_hotreload_enable(on): return _lib.fw_hotreload_enable(on)
_lib.fw_hotreload_enabled.argtypes = []
_lib.fw_hotreload_enabled.restype = ctypes.c_int32
def fw_hotreload_enabled(): return _lib.fw_hotreload_enabled()
_lib.fw_hotreload_set_interval.argtypes = [ctypes.c_float]
_lib.fw_hotreload_set_interval.restype = None
def fw_hotreload_set_interval(seconds): return _lib.fw_hotreload_set_interval(seconds)
_lib.fw_hotreload_check.argtypes = []
_lib.fw_hotreload_check.restype = ctypes.c_int32
def fw_hotreload_check(): return _lib.fw_hotreload_check()
_lib.fw_hotreload_count.argtypes = []
_lib.fw_hotreload_count.restype = ctypes.c_int32
def fw_hotreload_count(): return _lib.fw_hotreload_count()
_lib.fw_hotreload_last.argtypes = []
_lib.fw_hotreload_last.restype = ctypes.c_char_p
def fw_hotreload_last(): return (_lib.fw_hotreload_last() or b'').decode('utf-8')
_lib.fw_watch_file.argtypes = [ctypes.c_char_p]
_lib.fw_watch_file.restype = ctypes.c_int32
def fw_watch_file(path): return _lib.fw_watch_file(_s(path))
_lib.fw_watch_changed.argtypes = [ctypes.c_char_p]
_lib.fw_watch_changed.restype = ctypes.c_int32
def fw_watch_changed(path): return _lib.fw_watch_changed(_s(path))
_lib.fw_watch_forget.argtypes = [ctypes.c_char_p]
_lib.fw_watch_forget.restype = None
def fw_watch_forget(path): return _lib.fw_watch_forget(_s(path))
# fw_pack.h
_lib.fw_pack_mount.argtypes = [ctypes.c_char_p]
_lib.fw_pack_mount.restype = ctypes.c_int32
def fw_pack_mount(pack_path): return _lib.fw_pack_mount(_s(pack_path))
_lib.fw_pack_unmount.argtypes = [ctypes.c_char_p]
_lib.fw_pack_unmount.restype = None
def fw_pack_unmount(pack_path): return _lib.fw_pack_unmount(_s(pack_path))
_lib.fw_pack_unmount_all.argtypes = []
_lib.fw_pack_unmount_all.restype = None
def fw_pack_unmount_all(): return _lib.fw_pack_unmount_all()
_lib.fw_pack_count.argtypes = []
_lib.fw_pack_count.restype = ctypes.c_int32
def fw_pack_count(): return _lib.fw_pack_count()
_lib.fw_pack_files.argtypes = []
_lib.fw_pack_files.restype = ctypes.c_int32
def fw_pack_files(): return _lib.fw_pack_files()
_lib.fw_pack_has.argtypes = [ctypes.c_char_p]
_lib.fw_pack_has.restype = ctypes.c_int32
def fw_pack_has(path): return _lib.fw_pack_has(_s(path))
_lib.fw_pack_mount_priority.argtypes = [ctypes.c_char_p, ctypes.c_int32]
_lib.fw_pack_mount_priority.restype = ctypes.c_int32
def fw_pack_mount_priority(pack_path, priority): return _lib.fw_pack_mount_priority(_s(pack_path), priority)
_lib.fw_pack_mount_folder.argtypes = [ctypes.c_char_p, ctypes.c_int32]
_lib.fw_pack_mount_folder.restype = ctypes.c_int32
def fw_pack_mount_folder(folder, priority): return _lib.fw_pack_mount_folder(_s(folder), priority)
_lib.fw_pack_source.argtypes = [ctypes.c_char_p]
_lib.fw_pack_source.restype = ctypes.c_char_p
def fw_pack_source(path): return (_lib.fw_pack_source(_s(path)) or b'').decode('utf-8')
_lib.fw_pack_list.argtypes = [ctypes.c_char_p]
_lib.fw_pack_list.restype = ctypes.c_int32
def fw_pack_list(prefix): return _lib.fw_pack_list(_s(prefix))
_lib.fw_pack_list_name.argtypes = [ctypes.c_int32]
_lib.fw_pack_list_name.restype = ctypes.c_char_p
def fw_pack_list_name(index): return (_lib.fw_pack_list_name(index) or b'').decode('utf-8')
_lib.fw_pack_build.argtypes = [ctypes.c_char_p, ctypes.c_char_p]
_lib.fw_pack_build.restype = ctypes.c_int32
def fw_pack_build(folder, pack_path): return _lib.fw_pack_build(_s(folder), _s(pack_path))
_lib.fw_pack_build_mod.argtypes = [ctypes.c_char_p, ctypes.c_char_p]
_lib.fw_pack_build_mod.restype = ctypes.c_int32
def fw_pack_build_mod(folder, pack_path): return _lib.fw_pack_build_mod(_s(folder), _s(pack_path))
# fw_cutscene.h
_lib.fw_cutscene_create.argtypes = [ctypes.c_char_p]
_lib.fw_cutscene_create.restype = ctypes.c_uint32
def fw_cutscene_create(script): return _lib.fw_cutscene_create(_s(script))
_lib.fw_cutscene_load.argtypes = [ctypes.c_char_p]
_lib.fw_cutscene_load.restype = ctypes.c_uint32
def fw_cutscene_load(path): return _lib.fw_cutscene_load(_s(path))
_lib.fw_cutscene_free.argtypes = [ctypes.c_uint32]
_lib.fw_cutscene_free.restype = None
def fw_cutscene_free(cutscene): return _lib.fw_cutscene_free(cutscene)
_lib.fw_cutscene_play.argtypes = [ctypes.c_uint32]
_lib.fw_cutscene_play.restype = None
def fw_cutscene_play(cutscene): return _lib.fw_cutscene_play(cutscene)
_lib.fw_cutscene_stop.argtypes = [ctypes.c_uint32]
_lib.fw_cutscene_stop.restype = None
def fw_cutscene_stop(cutscene): return _lib.fw_cutscene_stop(cutscene)
_lib.fw_cutscene_skip.argtypes = [ctypes.c_uint32]
_lib.fw_cutscene_skip.restype = None
def fw_cutscene_skip(cutscene): return _lib.fw_cutscene_skip(cutscene)
_lib.fw_cutscene_playing.argtypes = [ctypes.c_uint32]
_lib.fw_cutscene_playing.restype = ctypes.c_int32
def fw_cutscene_playing(cutscene): return _lib.fw_cutscene_playing(cutscene)
_lib.fw_cutscene_finished.argtypes = [ctypes.c_uint32]
_lib.fw_cutscene_finished.restype = ctypes.c_int32
def fw_cutscene_finished(cutscene): return _lib.fw_cutscene_finished(cutscene)
_lib.fw_cutscene_step.argtypes = [ctypes.c_uint32]
_lib.fw_cutscene_step.restype = ctypes.c_int32
def fw_cutscene_step(cutscene): return _lib.fw_cutscene_step(cutscene)
_lib.fw_cutscene_step_count.argtypes = [ctypes.c_uint32]
_lib.fw_cutscene_step_count.restype = ctypes.c_int32
def fw_cutscene_step_count(cutscene): return _lib.fw_cutscene_step_count(cutscene)
_lib.fw_cutscene_time.argtypes = [ctypes.c_uint32]
_lib.fw_cutscene_time.restype = ctypes.c_float
def fw_cutscene_time(cutscene): return _lib.fw_cutscene_time(cutscene)
_lib.fw_cutscene_signal.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_cutscene_signal.restype = None
def fw_cutscene_signal(cutscene, name): return _lib.fw_cutscene_signal(cutscene, _s(name))
_lib.fw_cutscene_event.argtypes = [ctypes.c_uint32]
_lib.fw_cutscene_event.restype = ctypes.c_char_p
def fw_cutscene_event(cutscene): return (_lib.fw_cutscene_event(cutscene) or b'').decode('utf-8')
_lib.fw_cutscene_camera.argtypes = [ctypes.c_uint32]
_lib.fw_cutscene_camera.restype = ctypes.c_int32
def fw_cutscene_camera(cutscene): return _lib.fw_cutscene_camera(cutscene)
_lib.fw_cutscene_set_font.argtypes = [ctypes.c_uint32, ctypes.c_uint32]
_lib.fw_cutscene_set_font.restype = None
def fw_cutscene_set_font(cutscene, font): return _lib.fw_cutscene_set_font(cutscene, font)
_lib.fw_cutscene_draw.argtypes = [ctypes.c_uint32]
_lib.fw_cutscene_draw.restype = None
def fw_cutscene_draw(cutscene): return _lib.fw_cutscene_draw(cutscene)
_lib.fw_cutscene_text.argtypes = [ctypes.c_uint32]
_lib.fw_cutscene_text.restype = ctypes.c_char_p
def fw_cutscene_text(cutscene): return (_lib.fw_cutscene_text(cutscene) or b'').decode('utf-8')
# fw_view.h
_lib.fw_view_set.argtypes = [ctypes.c_int32, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_view_set.restype = None
def fw_view_set(view, x, y, w, h): return _lib.fw_view_set(view, x, y, w, h)
_lib.fw_view_split.argtypes = [ctypes.c_int32, ctypes.c_int32]
_lib.fw_view_split.restype = None
def fw_view_split(count, stacked): return _lib.fw_view_split(count, stacked)
_lib.fw_view_clear.argtypes = []
_lib.fw_view_clear.restype = None
def fw_view_clear(): return _lib.fw_view_clear()
_lib.fw_view_count.argtypes = []
_lib.fw_view_count.restype = ctypes.c_int32
def fw_view_count(): return _lib.fw_view_count()
_lib.fw_view_begin.argtypes = [ctypes.c_int32]
_lib.fw_view_begin.restype = None
def fw_view_begin(view): return _lib.fw_view_begin(view)
_lib.fw_view_end.argtypes = []
_lib.fw_view_end.restype = None
def fw_view_end(): return _lib.fw_view_end()
_lib.fw_view_current.argtypes = []
_lib.fw_view_current.restype = ctypes.c_int32
def fw_view_current(): return _lib.fw_view_current()
_lib.fw_view_at.argtypes = [ctypes.c_float, ctypes.c_float]
_lib.fw_view_at.restype = ctypes.c_int32
def fw_view_at(screen_x, screen_y): return _lib.fw_view_at(screen_x, screen_y)
_lib.fw_view_x.argtypes = [ctypes.c_int32]
_lib.fw_view_x.restype = ctypes.c_float
def fw_view_x(view): return _lib.fw_view_x(view)
_lib.fw_view_y.argtypes = [ctypes.c_int32]
_lib.fw_view_y.restype = ctypes.c_float
def fw_view_y(view): return _lib.fw_view_y(view)
_lib.fw_view_width.argtypes = [ctypes.c_int32]
_lib.fw_view_width.restype = ctypes.c_float
def fw_view_width(view): return _lib.fw_view_width(view)
_lib.fw_view_height.argtypes = [ctypes.c_int32]
_lib.fw_view_height.restype = ctypes.c_float
def fw_view_height(view): return _lib.fw_view_height(view)
# fw_shader.h
_lib.fw_shader_supported.argtypes = []
_lib.fw_shader_supported.restype = ctypes.c_int32
def fw_shader_supported(): return _lib.fw_shader_supported()
_lib.fw_shader_formats.argtypes = []
_lib.fw_shader_formats.restype = ctypes.c_int32
def fw_shader_formats(): return _lib.fw_shader_formats()
_lib.fw_shader_load.argtypes = [ctypes.c_char_p]
_lib.fw_shader_load.restype = ctypes.c_uint32
def fw_shader_load(path): return _lib.fw_shader_load(_s(path))
_lib.fw_shader_free.argtypes = [ctypes.c_uint32]
_lib.fw_shader_free.restype = None
def fw_shader_free(shader): return _lib.fw_shader_free(shader)
_lib.fw_shader_set.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_float]
_lib.fw_shader_set.restype = None
def fw_shader_set(shader, index, value): return _lib.fw_shader_set(shader, index, value)
_lib.fw_shader_get.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_shader_get.restype = ctypes.c_float
def fw_shader_get(shader, index): return _lib.fw_shader_get(shader, index)
_lib.fw_shader_begin.argtypes = [ctypes.c_uint32]
_lib.fw_shader_begin.restype = None
def fw_shader_begin(shader): return _lib.fw_shader_begin(shader)
_lib.fw_shader_end.argtypes = []
_lib.fw_shader_end.restype = None
def fw_shader_end(): return _lib.fw_shader_end()
_lib.fw_shader_current.argtypes = []
_lib.fw_shader_current.restype = ctypes.c_uint32
def fw_shader_current(): return _lib.fw_shader_current()
_lib.fw_shader_screen_begin.argtypes = []
_lib.fw_shader_screen_begin.restype = None
def fw_shader_screen_begin(): return _lib.fw_shader_screen_begin()
_lib.fw_shader_screen_end.argtypes = [ctypes.c_uint32]
_lib.fw_shader_screen_end.restype = None
def fw_shader_screen_end(shader): return _lib.fw_shader_screen_end(shader)
# fw_loader.h
_lib.fw_loader_add.argtypes = [ctypes.c_int32, ctypes.c_char_p]
_lib.fw_loader_add.restype = None
def fw_loader_add(kind, path): return _lib.fw_loader_add(kind, _s(path))
_lib.fw_loader_add_font.argtypes = [ctypes.c_char_p, ctypes.c_float]
_lib.fw_loader_add_font.restype = None
def fw_loader_add_font(path, size_px): return _lib.fw_loader_add_font(_s(path), size_px)
_lib.fw_loader_add_step.argtypes = [ctypes.c_char_p]
_lib.fw_loader_add_step.restype = None
def fw_loader_add_step(name): return _lib.fw_loader_add_step(_s(name))
_lib.fw_loader_start.argtypes = []
_lib.fw_loader_start.restype = None
def fw_loader_start(): return _lib.fw_loader_start()
_lib.fw_loader_clear.argtypes = []
_lib.fw_loader_clear.restype = None
def fw_loader_clear(): return _lib.fw_loader_clear()
_lib.fw_loader_set_budget.argtypes = [ctypes.c_float]
_lib.fw_loader_set_budget.restype = None
def fw_loader_set_budget(ms): return _lib.fw_loader_set_budget(ms)
_lib.fw_loader_set_min_time.argtypes = [ctypes.c_float]
_lib.fw_loader_set_min_time.restype = None
def fw_loader_set_min_time(seconds): return _lib.fw_loader_set_min_time(seconds)
_lib.fw_loader_loading.argtypes = []
_lib.fw_loader_loading.restype = ctypes.c_int32
def fw_loader_loading(): return _lib.fw_loader_loading()
_lib.fw_loader_done.argtypes = []
_lib.fw_loader_done.restype = ctypes.c_int32
def fw_loader_done(): return _lib.fw_loader_done()
_lib.fw_loader_progress.argtypes = []
_lib.fw_loader_progress.restype = ctypes.c_float
def fw_loader_progress(): return _lib.fw_loader_progress()
_lib.fw_loader_count.argtypes = []
_lib.fw_loader_count.restype = ctypes.c_int32
def fw_loader_count(): return _lib.fw_loader_count()
_lib.fw_loader_loaded.argtypes = []
_lib.fw_loader_loaded.restype = ctypes.c_int32
def fw_loader_loaded(): return _lib.fw_loader_loaded()
_lib.fw_loader_current.argtypes = []
_lib.fw_loader_current.restype = ctypes.c_char_p
def fw_loader_current(): return (_lib.fw_loader_current() or b'').decode('utf-8')
_lib.fw_loader_failed.argtypes = []
_lib.fw_loader_failed.restype = ctypes.c_int32
def fw_loader_failed(): return _lib.fw_loader_failed()
_lib.fw_loader_failed_path.argtypes = [ctypes.c_int32]
_lib.fw_loader_failed_path.restype = ctypes.c_char_p
def fw_loader_failed_path(index): return (_lib.fw_loader_failed_path(index) or b'').decode('utf-8')
_lib.fw_loader_step_pending.argtypes = [ctypes.c_char_p]
_lib.fw_loader_step_pending.restype = ctypes.c_int32
def fw_loader_step_pending(name): return _lib.fw_loader_step_pending(_s(name))
_lib.fw_loader_step_done.argtypes = []
_lib.fw_loader_step_done.restype = None
def fw_loader_step_done(): return _lib.fw_loader_step_done()
_lib.fw_loader_texture.argtypes = [ctypes.c_char_p]
_lib.fw_loader_texture.restype = ctypes.c_uint32
def fw_loader_texture(path): return _lib.fw_loader_texture(_s(path))
_lib.fw_loader_sound.argtypes = [ctypes.c_char_p]
_lib.fw_loader_sound.restype = ctypes.c_uint32
def fw_loader_sound(path): return _lib.fw_loader_sound(_s(path))
_lib.fw_loader_music.argtypes = [ctypes.c_char_p]
_lib.fw_loader_music.restype = ctypes.c_uint32
def fw_loader_music(path): return _lib.fw_loader_music(_s(path))
_lib.fw_loader_data.argtypes = [ctypes.c_char_p]
_lib.fw_loader_data.restype = ctypes.c_uint32
def fw_loader_data(path): return _lib.fw_loader_data(_s(path))
_lib.fw_loader_font.argtypes = [ctypes.c_char_p, ctypes.c_float]
_lib.fw_loader_font.restype = ctypes.c_uint32
def fw_loader_font(path, size_px): return _lib.fw_loader_font(_s(path), size_px)
_lib.fw_loader_draw.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_loader_draw.restype = None
def fw_loader_draw(font, title): return _lib.fw_loader_draw(font, _s(title))
# fw_options.h
_lib.fw_options_load.argtypes = []
_lib.fw_options_load.restype = ctypes.c_int32
def fw_options_load(): return _lib.fw_options_load()
_lib.fw_options_save.argtypes = []
_lib.fw_options_save.restype = ctypes.c_int32
def fw_options_save(): return _lib.fw_options_save()
_lib.fw_options_apply.argtypes = []
_lib.fw_options_apply.restype = None
def fw_options_apply(): return _lib.fw_options_apply()
_lib.fw_options_reset.argtypes = []
_lib.fw_options_reset.restype = None
def fw_options_reset(): return _lib.fw_options_reset()
_lib.fw_options_set.argtypes = [ctypes.c_char_p, ctypes.c_float]
_lib.fw_options_set.restype = None
def fw_options_set(name, value): return _lib.fw_options_set(_s(name), value)
_lib.fw_options_get.argtypes = [ctypes.c_char_p]
_lib.fw_options_get.restype = ctypes.c_float
def fw_options_get(name): return _lib.fw_options_get(_s(name))
_lib.fw_options_set_text.argtypes = [ctypes.c_char_p, ctypes.c_char_p]
_lib.fw_options_set_text.restype = None
def fw_options_set_text(name, value): return _lib.fw_options_set_text(_s(name), _s(value))
_lib.fw_options_get_text.argtypes = [ctypes.c_char_p]
_lib.fw_options_get_text.restype = ctypes.c_char_p
def fw_options_get_text(name): return (_lib.fw_options_get_text(_s(name)) or b'').decode('utf-8')
_lib.fw_options_add_action.argtypes = [ctypes.c_char_p, ctypes.c_char_p]
_lib.fw_options_add_action.restype = None
def fw_options_add_action(action, label): return _lib.fw_options_add_action(_s(action), _s(label))
_lib.fw_options_menu.argtypes = [ctypes.c_char_p]
_lib.fw_options_menu.restype = ctypes.c_int32
def fw_options_menu(title): return _lib.fw_options_menu(_s(title))
_lib.fw_options_menu_reset.argtypes = []
_lib.fw_options_menu_reset.restype = None
def fw_options_menu_reset(): return _lib.fw_options_menu_reset()
# fw_achievement.h
_lib.fw_counter_add.argtypes = [ctypes.c_char_p, ctypes.c_double]
_lib.fw_counter_add.restype = None
def fw_counter_add(name, amount): return _lib.fw_counter_add(_s(name), amount)
_lib.fw_counter_set.argtypes = [ctypes.c_char_p, ctypes.c_double]
_lib.fw_counter_set.restype = None
def fw_counter_set(name, value): return _lib.fw_counter_set(_s(name), value)
_lib.fw_counter_max.argtypes = [ctypes.c_char_p, ctypes.c_double]
_lib.fw_counter_max.restype = None
def fw_counter_max(name, value): return _lib.fw_counter_max(_s(name), value)
_lib.fw_counter_min.argtypes = [ctypes.c_char_p, ctypes.c_double]
_lib.fw_counter_min.restype = None
def fw_counter_min(name, value): return _lib.fw_counter_min(_s(name), value)
_lib.fw_counter_get.argtypes = [ctypes.c_char_p]
_lib.fw_counter_get.restype = ctypes.c_double
def fw_counter_get(name): return _lib.fw_counter_get(_s(name))
_lib.fw_counter_has.argtypes = [ctypes.c_char_p]
_lib.fw_counter_has.restype = ctypes.c_int32
def fw_counter_has(name): return _lib.fw_counter_has(_s(name))
_lib.fw_achievement_add.argtypes = [ctypes.c_char_p, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_double, ctypes.c_int32]
_lib.fw_achievement_add.restype = None
def fw_achievement_add(id, name, description, goal, hidden): return _lib.fw_achievement_add(_s(id), _s(name), _s(description), goal, hidden)
_lib.fw_achievement_bind_counter.argtypes = [ctypes.c_char_p, ctypes.c_char_p]
_lib.fw_achievement_bind_counter.restype = None
def fw_achievement_bind_counter(id, counter): return _lib.fw_achievement_bind_counter(_s(id), _s(counter))
_lib.fw_achievement_unlock.argtypes = [ctypes.c_char_p]
_lib.fw_achievement_unlock.restype = ctypes.c_int32
def fw_achievement_unlock(id): return _lib.fw_achievement_unlock(_s(id))
_lib.fw_achievement_unlocked.argtypes = [ctypes.c_char_p]
_lib.fw_achievement_unlocked.restype = ctypes.c_int32
def fw_achievement_unlocked(id): return _lib.fw_achievement_unlocked(_s(id))
_lib.fw_achievement_progress.argtypes = [ctypes.c_char_p]
_lib.fw_achievement_progress.restype = ctypes.c_float
def fw_achievement_progress(id): return _lib.fw_achievement_progress(_s(id))
_lib.fw_achievement_count.argtypes = []
_lib.fw_achievement_count.restype = ctypes.c_int32
def fw_achievement_count(): return _lib.fw_achievement_count()
_lib.fw_achievement_unlocked_count.argtypes = []
_lib.fw_achievement_unlocked_count.restype = ctypes.c_int32
def fw_achievement_unlocked_count(): return _lib.fw_achievement_unlocked_count()
_lib.fw_achievement_id.argtypes = [ctypes.c_int32]
_lib.fw_achievement_id.restype = ctypes.c_char_p
def fw_achievement_id(index): return (_lib.fw_achievement_id(index) or b'').decode('utf-8')
_lib.fw_achievement_name.argtypes = [ctypes.c_char_p]
_lib.fw_achievement_name.restype = ctypes.c_char_p
def fw_achievement_name(id): return (_lib.fw_achievement_name(_s(id)) or b'').decode('utf-8')
_lib.fw_achievement_description.argtypes = [ctypes.c_char_p]
_lib.fw_achievement_description.restype = ctypes.c_char_p
def fw_achievement_description(id): return (_lib.fw_achievement_description(_s(id)) or b'').decode('utf-8')
_lib.fw_achievement_just_unlocked.argtypes = []
_lib.fw_achievement_just_unlocked.restype = ctypes.c_char_p
def fw_achievement_just_unlocked(): return (_lib.fw_achievement_just_unlocked() or b'').decode('utf-8')
_lib.fw_achievement_reset.argtypes = []
_lib.fw_achievement_reset.restype = None
def fw_achievement_reset(): return _lib.fw_achievement_reset()
_lib.fw_achievement_load.argtypes = []
_lib.fw_achievement_load.restype = ctypes.c_int32
def fw_achievement_load(): return _lib.fw_achievement_load()
_lib.fw_achievement_save.argtypes = []
_lib.fw_achievement_save.restype = ctypes.c_int32
def fw_achievement_save(): return _lib.fw_achievement_save()
_lib.fw_achievement_draw_toasts.argtypes = [ctypes.c_uint32]
_lib.fw_achievement_draw_toasts.restype = None
def fw_achievement_draw_toasts(font): return _lib.fw_achievement_draw_toasts(font)
_lib.fw_achievement_menu.argtypes = [ctypes.c_char_p]
_lib.fw_achievement_menu.restype = ctypes.c_int32
def fw_achievement_menu(title): return _lib.fw_achievement_menu(_s(title))
# fw_atlas.h
_lib.fw_atlas_begin.argtypes = [ctypes.c_int32]
_lib.fw_atlas_begin.restype = None
def fw_atlas_begin(page_size): return _lib.fw_atlas_begin(page_size)
_lib.fw_atlas_add.argtypes = [ctypes.c_char_p]
_lib.fw_atlas_add.restype = ctypes.c_uint32
def fw_atlas_add(path): return _lib.fw_atlas_add(_s(path))
_lib.fw_atlas_add_texture.argtypes = [ctypes.c_uint32]
_lib.fw_atlas_add_texture.restype = ctypes.c_uint32
def fw_atlas_add_texture(tex): return _lib.fw_atlas_add_texture(tex)
_lib.fw_atlas_end.argtypes = []
_lib.fw_atlas_end.restype = ctypes.c_int32
def fw_atlas_end(): return _lib.fw_atlas_end()
_lib.fw_atlas_page_count.argtypes = []
_lib.fw_atlas_page_count.restype = ctypes.c_int32
def fw_atlas_page_count(): return _lib.fw_atlas_page_count()
_lib.fw_atlas_page.argtypes = [ctypes.c_int32]
_lib.fw_atlas_page.restype = ctypes.c_uint32
def fw_atlas_page(index): return _lib.fw_atlas_page(index)
_lib.fw_texture_page.argtypes = [ctypes.c_uint32]
_lib.fw_texture_page.restype = ctypes.c_uint32
def fw_texture_page(tex): return _lib.fw_texture_page(tex)
# fw_chunks.h
_lib.fw_chunks_create.argtypes = [ctypes.c_int32, ctypes.c_float, ctypes.c_float, ctypes.c_int32]
_lib.fw_chunks_create.restype = ctypes.c_uint32
def fw_chunks_create(chunk_size, cell_w, cell_h, fill): return _lib.fw_chunks_create(chunk_size, cell_w, cell_h, fill)
_lib.fw_chunks_free.argtypes = [ctypes.c_uint32]
_lib.fw_chunks_free.restype = None
def fw_chunks_free(chunks): return _lib.fw_chunks_free(chunks)
_lib.fw_chunks_template.argtypes = [ctypes.c_uint32]
_lib.fw_chunks_template.restype = ctypes.c_uint32
def fw_chunks_template(chunks): return _lib.fw_chunks_template(chunks)
_lib.fw_chunks_set_radius.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_chunks_set_radius.restype = None
def fw_chunks_set_radius(chunks, load, keep): return _lib.fw_chunks_set_radius(chunks, load, keep)
_lib.fw_chunks_set_budget.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_chunks_set_budget.restype = None
def fw_chunks_set_budget(chunks, per_update): return _lib.fw_chunks_set_budget(chunks, per_update)
_lib.fw_chunks_set_files.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_chunks_set_files.restype = None
def fw_chunks_set_files(chunks, pattern): return _lib.fw_chunks_set_files(chunks, _s(pattern))
_lib.fw_chunks_data.argtypes = [ctypes.c_uint32]
_lib.fw_chunks_data.restype = ctypes.c_uint32
def fw_chunks_data(chunks): return _lib.fw_chunks_data(chunks)
_lib.fw_chunks_update.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_chunks_update.restype = None
def fw_chunks_update(chunks, world_x, world_y): return _lib.fw_chunks_update(chunks, world_x, world_y)
_lib.fw_chunks_poll.argtypes = [ctypes.c_uint32]
_lib.fw_chunks_poll.restype = ctypes.c_int32
def fw_chunks_poll(chunks): return _lib.fw_chunks_poll(chunks)
_lib.fw_chunks_event_x.argtypes = [ctypes.c_uint32]
_lib.fw_chunks_event_x.restype = ctypes.c_int32
def fw_chunks_event_x(chunks): return _lib.fw_chunks_event_x(chunks)
_lib.fw_chunks_event_y.argtypes = [ctypes.c_uint32]
_lib.fw_chunks_event_y.restype = ctypes.c_int32
def fw_chunks_event_y(chunks): return _lib.fw_chunks_event_y(chunks)
_lib.fw_chunks_event_grid.argtypes = [ctypes.c_uint32]
_lib.fw_chunks_event_grid.restype = ctypes.c_uint32
def fw_chunks_event_grid(chunks): return _lib.fw_chunks_event_grid(chunks)
_lib.fw_chunks_get.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_chunks_get.restype = ctypes.c_int32
def fw_chunks_get(chunks, col, row): return _lib.fw_chunks_get(chunks, col, row)
_lib.fw_chunks_set.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_chunks_set.restype = None
def fw_chunks_set(chunks, col, row, value): return _lib.fw_chunks_set(chunks, col, row, value)
_lib.fw_chunks_get_at.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_chunks_get_at.restype = ctypes.c_int32
def fw_chunks_get_at(chunks, world_x, world_y): return _lib.fw_chunks_get_at(chunks, world_x, world_y)
_lib.fw_chunks_col_at.argtypes = [ctypes.c_uint32, ctypes.c_float]
_lib.fw_chunks_col_at.restype = ctypes.c_int32
def fw_chunks_col_at(chunks, world_x): return _lib.fw_chunks_col_at(chunks, world_x)
_lib.fw_chunks_row_at.argtypes = [ctypes.c_uint32, ctypes.c_float]
_lib.fw_chunks_row_at.restype = ctypes.c_int32
def fw_chunks_row_at(chunks, world_y): return _lib.fw_chunks_row_at(chunks, world_y)
_lib.fw_chunks_grid.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_chunks_grid.restype = ctypes.c_uint32
def fw_chunks_grid(chunks, cx, cy): return _lib.fw_chunks_grid(chunks, cx, cy)
_lib.fw_chunks_count.argtypes = [ctypes.c_uint32]
_lib.fw_chunks_count.restype = ctypes.c_int32
def fw_chunks_count(chunks): return _lib.fw_chunks_count(chunks)
_lib.fw_chunks_pending.argtypes = [ctypes.c_uint32]
_lib.fw_chunks_pending.restype = ctypes.c_int32
def fw_chunks_pending(chunks): return _lib.fw_chunks_pending(chunks)
_lib.fw_chunks_store.argtypes = [ctypes.c_uint32]
_lib.fw_chunks_store.restype = None
def fw_chunks_store(chunks): return _lib.fw_chunks_store(chunks)
_lib.fw_chunks_clear.argtypes = [ctypes.c_uint32]
_lib.fw_chunks_clear.restype = None
def fw_chunks_clear(chunks): return _lib.fw_chunks_clear(chunks)
_lib.fw_chunks_draw.argtypes = [ctypes.c_uint32]
_lib.fw_chunks_draw.restype = None
def fw_chunks_draw(chunks): return _lib.fw_chunks_draw(chunks)
_lib.fw_chunks_draw_tiles.argtypes = [ctypes.c_uint32, ctypes.c_uint32]
_lib.fw_chunks_draw_tiles.restype = None
def fw_chunks_draw_tiles(chunks, tileset): return _lib.fw_chunks_draw_tiles(chunks, tileset)
# fw_lockstep.h
_lib.fw_lockstep_start.argtypes = [ctypes.c_int32, ctypes.c_int32, ctypes.c_uint32]
_lib.fw_lockstep_start.restype = ctypes.c_int32
def fw_lockstep_start(tick_rate, delay, seed): return _lib.fw_lockstep_start(tick_rate, delay, seed)
_lib.fw_lockstep_stop.argtypes = []
_lib.fw_lockstep_stop.restype = None
def fw_lockstep_stop(): return _lib.fw_lockstep_stop()
_lib.fw_lockstep_running.argtypes = []
_lib.fw_lockstep_running.restype = ctypes.c_int32
def fw_lockstep_running(): return _lib.fw_lockstep_running()
_lib.fw_lockstep_players.argtypes = []
_lib.fw_lockstep_players.restype = ctypes.c_int32
def fw_lockstep_players(): return _lib.fw_lockstep_players()
_lib.fw_lockstep_me.argtypes = []
_lib.fw_lockstep_me.restype = ctypes.c_int32
def fw_lockstep_me(): return _lib.fw_lockstep_me()
_lib.fw_lockstep_seed.argtypes = []
_lib.fw_lockstep_seed.restype = ctypes.c_uint32
def fw_lockstep_seed(): return _lib.fw_lockstep_seed()
_lib.fw_lockstep_player_left.argtypes = [ctypes.c_int32]
_lib.fw_lockstep_player_left.restype = ctypes.c_int32
def fw_lockstep_player_left(player): return _lib.fw_lockstep_player_left(player)
_lib.fw_lockstep_send.argtypes = [ctypes.c_char_p]
_lib.fw_lockstep_send.restype = None
def fw_lockstep_send(command): return _lib.fw_lockstep_send(_s(command))
_lib.fw_lockstep_next_tick.argtypes = []
_lib.fw_lockstep_next_tick.restype = ctypes.c_int32
def fw_lockstep_next_tick(): return _lib.fw_lockstep_next_tick()
_lib.fw_lockstep_tick.argtypes = []
_lib.fw_lockstep_tick.restype = ctypes.c_int32
def fw_lockstep_tick(): return _lib.fw_lockstep_tick()
_lib.fw_lockstep_tick_seconds.argtypes = []
_lib.fw_lockstep_tick_seconds.restype = ctypes.c_float
def fw_lockstep_tick_seconds(): return _lib.fw_lockstep_tick_seconds()
_lib.fw_lockstep_command_count.argtypes = []
_lib.fw_lockstep_command_count.restype = ctypes.c_int32
def fw_lockstep_command_count(): return _lib.fw_lockstep_command_count()
_lib.fw_lockstep_command_player.argtypes = [ctypes.c_int32]
_lib.fw_lockstep_command_player.restype = ctypes.c_int32
def fw_lockstep_command_player(index): return _lib.fw_lockstep_command_player(index)
_lib.fw_lockstep_command_text.argtypes = [ctypes.c_int32]
_lib.fw_lockstep_command_text.restype = ctypes.c_char_p
def fw_lockstep_command_text(index): return (_lib.fw_lockstep_command_text(index) or b'').decode('utf-8')
_lib.fw_lockstep_checksum.argtypes = [ctypes.c_uint32]
_lib.fw_lockstep_checksum.restype = None
def fw_lockstep_checksum(value): return _lib.fw_lockstep_checksum(value)
_lib.fw_lockstep_mix.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_lockstep_mix.restype = ctypes.c_uint32
def fw_lockstep_mix(hash, value): return _lib.fw_lockstep_mix(hash, value)
_lib.fw_lockstep_desync_tick.argtypes = []
_lib.fw_lockstep_desync_tick.restype = ctypes.c_int32
def fw_lockstep_desync_tick(): return _lib.fw_lockstep_desync_tick()
_lib.fw_lockstep_waiting.argtypes = []
_lib.fw_lockstep_waiting.restype = ctypes.c_int32
def fw_lockstep_waiting(): return _lib.fw_lockstep_waiting()
_lib.fw_lockstep_waiting_for.argtypes = []
_lib.fw_lockstep_waiting_for.restype = ctypes.c_int32
def fw_lockstep_waiting_for(): return _lib.fw_lockstep_waiting_for()
_lib.fw_lockstep_alpha.argtypes = []
_lib.fw_lockstep_alpha.restype = ctypes.c_float
def fw_lockstep_alpha(): return _lib.fw_lockstep_alpha()
# fw_editor.h
_lib.fw_editor_open.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_editor_open.restype = ctypes.c_int32
def fw_editor_open(grid, path): return _lib.fw_editor_open(grid, _s(path))
_lib.fw_editor_close.argtypes = []
_lib.fw_editor_close.restype = None
def fw_editor_close(): return _lib.fw_editor_close()
_lib.fw_editor_active.argtypes = []
_lib.fw_editor_active.restype = ctypes.c_int32
def fw_editor_active(): return _lib.fw_editor_active()
_lib.fw_editor_add_brush.argtypes = [ctypes.c_int32, ctypes.c_char_p]
_lib.fw_editor_add_brush.restype = None
def fw_editor_add_brush(value, name): return _lib.fw_editor_add_brush(value, _s(name))
_lib.fw_editor_clear_brushes.argtypes = []
_lib.fw_editor_clear_brushes.restype = None
def fw_editor_clear_brushes(): return _lib.fw_editor_clear_brushes()
_lib.fw_editor_set_tilesets.argtypes = [ctypes.c_uint32, ctypes.c_uint32]
_lib.fw_editor_set_tilesets.restype = None
def fw_editor_set_tilesets(ground, objects): return _lib.fw_editor_set_tilesets(ground, objects)
_lib.fw_editor_update.argtypes = []
_lib.fw_editor_update.restype = None
def fw_editor_update(): return _lib.fw_editor_update()
_lib.fw_editor_draw.argtypes = []
_lib.fw_editor_draw.restype = None
def fw_editor_draw(): return _lib.fw_editor_draw()
_lib.fw_editor_set_tool.argtypes = [ctypes.c_int32]
_lib.fw_editor_set_tool.restype = None
def fw_editor_set_tool(tool): return _lib.fw_editor_set_tool(tool)
_lib.fw_editor_tool.argtypes = []
_lib.fw_editor_tool.restype = ctypes.c_int32
def fw_editor_tool(): return _lib.fw_editor_tool()
_lib.fw_editor_set_brush.argtypes = [ctypes.c_int32]
_lib.fw_editor_set_brush.restype = None
def fw_editor_set_brush(index): return _lib.fw_editor_set_brush(index)
_lib.fw_editor_brush.argtypes = []
_lib.fw_editor_brush.restype = ctypes.c_int32
def fw_editor_brush(): return _lib.fw_editor_brush()
_lib.fw_editor_undo.argtypes = []
_lib.fw_editor_undo.restype = ctypes.c_int32
def fw_editor_undo(): return _lib.fw_editor_undo()
_lib.fw_editor_redo.argtypes = []
_lib.fw_editor_redo.restype = ctypes.c_int32
def fw_editor_redo(): return _lib.fw_editor_redo()
_lib.fw_editor_undo_count.argtypes = []
_lib.fw_editor_undo_count.restype = ctypes.c_int32
def fw_editor_undo_count(): return _lib.fw_editor_undo_count()
_lib.fw_editor_save.argtypes = []
_lib.fw_editor_save.restype = ctypes.c_int32
def fw_editor_save(): return _lib.fw_editor_save()
_lib.fw_editor_changed.argtypes = []
_lib.fw_editor_changed.restype = ctypes.c_int32
def fw_editor_changed(): return _lib.fw_editor_changed()
_lib.fw_editor_hover_col.argtypes = []
_lib.fw_editor_hover_col.restype = ctypes.c_int32
def fw_editor_hover_col(): return _lib.fw_editor_hover_col()
_lib.fw_editor_hover_row.argtypes = []
_lib.fw_editor_hover_row.restype = ctypes.c_int32
def fw_editor_hover_row(): return _lib.fw_editor_hover_row()
# fw_skeleton.h
_lib.fw_skeleton_create.argtypes = []
_lib.fw_skeleton_create.restype = ctypes.c_uint32
def fw_skeleton_create(): return _lib.fw_skeleton_create()
_lib.fw_skeleton_load_dragonbones.argtypes = [ctypes.c_char_p, ctypes.c_char_p]
_lib.fw_skeleton_load_dragonbones.restype = ctypes.c_uint32
def fw_skeleton_load_dragonbones(ske_path, atlas_path): return _lib.fw_skeleton_load_dragonbones(_s(ske_path), _s(atlas_path))
_lib.fw_skeleton_free.argtypes = [ctypes.c_uint32]
_lib.fw_skeleton_free.restype = None
def fw_skeleton_free(skeleton): return _lib.fw_skeleton_free(skeleton)
_lib.fw_skeleton_add_bone.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_skeleton_add_bone.restype = ctypes.c_int32
def fw_skeleton_add_bone(skeleton, name, parent, x, y, rotation, length): return _lib.fw_skeleton_add_bone(skeleton, _s(name), _s(parent), x, y, rotation, length)
_lib.fw_skeleton_add_part.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_uint32, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_skeleton_add_part.restype = ctypes.c_int32
def fw_skeleton_add_part(skeleton, name, bone, texture, src_x, src_y, src_w, src_h, x, y, rotation): return _lib.fw_skeleton_add_part(skeleton, _s(name), _s(bone), texture, src_x, src_y, src_w, src_h, x, y, rotation)
_lib.fw_skeleton_add_display.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_uint32, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_skeleton_add_display.restype = ctypes.c_int32
def fw_skeleton_add_display(skeleton, part, texture, src_x, src_y, src_w, src_h, x, y, rotation): return _lib.fw_skeleton_add_display(skeleton, _s(part), texture, src_x, src_y, src_w, src_h, x, y, rotation)
_lib.fw_skeleton_key_move.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_skeleton_key_move.restype = None
def fw_skeleton_key_move(skeleton, animation, bone, time, x, y): return _lib.fw_skeleton_key_move(skeleton, _s(animation), _s(bone), time, x, y)
_lib.fw_skeleton_key_turn.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_float, ctypes.c_float]
_lib.fw_skeleton_key_turn.restype = None
def fw_skeleton_key_turn(skeleton, animation, bone, time, degrees): return _lib.fw_skeleton_key_turn(skeleton, _s(animation), _s(bone), time, degrees)
_lib.fw_skeleton_key_scale.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_skeleton_key_scale.restype = None
def fw_skeleton_key_scale(skeleton, animation, bone, time, scale_x, scale_y): return _lib.fw_skeleton_key_scale(skeleton, _s(animation), _s(bone), time, scale_x, scale_y)
_lib.fw_skeleton_key_display.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_float, ctypes.c_int32]
_lib.fw_skeleton_key_display.restype = None
def fw_skeleton_key_display(skeleton, animation, part, time, display): return _lib.fw_skeleton_key_display(skeleton, _s(animation), _s(part), time, display)
_lib.fw_skeleton_add_event.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_float, ctypes.c_char_p]
_lib.fw_skeleton_add_event.restype = None
def fw_skeleton_add_event(skeleton, animation, time, name): return _lib.fw_skeleton_add_event(skeleton, _s(animation), time, _s(name))
_lib.fw_skeleton_set_length.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_float]
_lib.fw_skeleton_set_length.restype = None
def fw_skeleton_set_length(skeleton, animation, seconds): return _lib.fw_skeleton_set_length(skeleton, _s(animation), seconds)
_lib.fw_skeleton_play.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_int32]
_lib.fw_skeleton_play.restype = None
def fw_skeleton_play(skeleton, animation, loop): return _lib.fw_skeleton_play(skeleton, _s(animation), loop)
_lib.fw_skeleton_set_mix.argtypes = [ctypes.c_uint32, ctypes.c_float]
_lib.fw_skeleton_set_mix.restype = None
def fw_skeleton_set_mix(skeleton, seconds): return _lib.fw_skeleton_set_mix(skeleton, seconds)
_lib.fw_skeleton_set_speed.argtypes = [ctypes.c_uint32, ctypes.c_float]
_lib.fw_skeleton_set_speed.restype = None
def fw_skeleton_set_speed(skeleton, speed): return _lib.fw_skeleton_set_speed(skeleton, speed)
_lib.fw_skeleton_update.argtypes = [ctypes.c_uint32, ctypes.c_float]
_lib.fw_skeleton_update.restype = None
def fw_skeleton_update(skeleton, dt): return _lib.fw_skeleton_update(skeleton, dt)
_lib.fw_skeleton_animation.argtypes = [ctypes.c_uint32]
_lib.fw_skeleton_animation.restype = ctypes.c_char_p
def fw_skeleton_animation(skeleton): return (_lib.fw_skeleton_animation(skeleton) or b'').decode('utf-8')
_lib.fw_skeleton_time.argtypes = [ctypes.c_uint32]
_lib.fw_skeleton_time.restype = ctypes.c_float
def fw_skeleton_time(skeleton): return _lib.fw_skeleton_time(skeleton)
_lib.fw_skeleton_finished.argtypes = [ctypes.c_uint32]
_lib.fw_skeleton_finished.restype = ctypes.c_int32
def fw_skeleton_finished(skeleton): return _lib.fw_skeleton_finished(skeleton)
_lib.fw_skeleton_poll_event.argtypes = [ctypes.c_uint32]
_lib.fw_skeleton_poll_event.restype = ctypes.c_char_p
def fw_skeleton_poll_event(skeleton): return (_lib.fw_skeleton_poll_event(skeleton) or b'').decode('utf-8')
_lib.fw_skeleton_animation_count.argtypes = [ctypes.c_uint32]
_lib.fw_skeleton_animation_count.restype = ctypes.c_int32
def fw_skeleton_animation_count(skeleton): return _lib.fw_skeleton_animation_count(skeleton)
_lib.fw_skeleton_animation_name.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_skeleton_animation_name.restype = ctypes.c_char_p
def fw_skeleton_animation_name(skeleton, index): return (_lib.fw_skeleton_animation_name(skeleton, index) or b'').decode('utf-8')
_lib.fw_skeleton_animation_length.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_skeleton_animation_length.restype = ctypes.c_float
def fw_skeleton_animation_length(skeleton, animation): return _lib.fw_skeleton_animation_length(skeleton, _s(animation))
_lib.fw_skeleton_draw.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_int32]
_lib.fw_skeleton_draw.restype = None
def fw_skeleton_draw(skeleton, x, y, scale, flip): return _lib.fw_skeleton_draw(skeleton, x, y, scale, flip)
_lib.fw_skeleton_set_color.argtypes = [ctypes.c_uint32, ctypes.c_uint32]
_lib.fw_skeleton_set_color.restype = None
def fw_skeleton_set_color(skeleton, tint): return _lib.fw_skeleton_set_color(skeleton, tint)
_lib.fw_skeleton_draw_bones.argtypes = [ctypes.c_uint32, ctypes.c_uint32]
_lib.fw_skeleton_draw_bones.restype = None
def fw_skeleton_draw_bones(skeleton, color): return _lib.fw_skeleton_draw_bones(skeleton, color)
_lib.fw_skeleton_bone_offset.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_skeleton_bone_offset.restype = None
def fw_skeleton_bone_offset(skeleton, bone, x, y, rotation): return _lib.fw_skeleton_bone_offset(skeleton, _s(bone), x, y, rotation)
_lib.fw_skeleton_set_display.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_int32]
_lib.fw_skeleton_set_display.restype = None
def fw_skeleton_set_display(skeleton, part, display): return _lib.fw_skeleton_set_display(skeleton, _s(part), display)
_lib.fw_skeleton_bone_x.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_float]
_lib.fw_skeleton_bone_x.restype = ctypes.c_float
def fw_skeleton_bone_x(skeleton, bone, along): return _lib.fw_skeleton_bone_x(skeleton, _s(bone), along)
_lib.fw_skeleton_bone_y.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_float]
_lib.fw_skeleton_bone_y.restype = ctypes.c_float
def fw_skeleton_bone_y(skeleton, bone, along): return _lib.fw_skeleton_bone_y(skeleton, _s(bone), along)
_lib.fw_skeleton_bone_rotation.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_skeleton_bone_rotation.restype = ctypes.c_float
def fw_skeleton_bone_rotation(skeleton, bone): return _lib.fw_skeleton_bone_rotation(skeleton, _s(bone))
_lib.fw_skeleton_bone_count.argtypes = [ctypes.c_uint32]
_lib.fw_skeleton_bone_count.restype = ctypes.c_int32
def fw_skeleton_bone_count(skeleton): return _lib.fw_skeleton_bone_count(skeleton)
_lib.fw_skeleton_part_count.argtypes = [ctypes.c_uint32]
_lib.fw_skeleton_part_count.restype = ctypes.c_int32
def fw_skeleton_part_count(skeleton): return _lib.fw_skeleton_part_count(skeleton)
# fw_video.h
_lib.fw_video_load.argtypes = [ctypes.c_char_p]
_lib.fw_video_load.restype = ctypes.c_uint32
def fw_video_load(path): return _lib.fw_video_load(_s(path))
_lib.fw_video_free.argtypes = [ctypes.c_uint32]
_lib.fw_video_free.restype = None
def fw_video_free(video): return _lib.fw_video_free(video)
_lib.fw_video_play.argtypes = [ctypes.c_uint32]
_lib.fw_video_play.restype = None
def fw_video_play(video): return _lib.fw_video_play(video)
_lib.fw_video_pause.argtypes = [ctypes.c_uint32]
_lib.fw_video_pause.restype = None
def fw_video_pause(video): return _lib.fw_video_pause(video)
_lib.fw_video_stop.argtypes = [ctypes.c_uint32]
_lib.fw_video_stop.restype = None
def fw_video_stop(video): return _lib.fw_video_stop(video)
_lib.fw_video_seek.argtypes = [ctypes.c_uint32, ctypes.c_float]
_lib.fw_video_seek.restype = None
def fw_video_seek(video, seconds): return _lib.fw_video_seek(video, seconds)
_lib.fw_video_set_loop.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_video_set_loop.restype = None
def fw_video_set_loop(video, loop): return _lib.fw_video_set_loop(video, loop)
_lib.fw_video_set_volume.argtypes = [ctypes.c_uint32, ctypes.c_float]
_lib.fw_video_set_volume.restype = None
def fw_video_set_volume(video, volume): return _lib.fw_video_set_volume(video, volume)
_lib.fw_video_update.argtypes = [ctypes.c_uint32, ctypes.c_float]
_lib.fw_video_update.restype = None
def fw_video_update(video, dt): return _lib.fw_video_update(video, dt)
_lib.fw_video_draw.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_video_draw.restype = None
def fw_video_draw(video, x, y, w, h): return _lib.fw_video_draw(video, x, y, w, h)
_lib.fw_video_draw_fit.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_video_draw_fit.restype = None
def fw_video_draw_fit(video, x, y, w, h): return _lib.fw_video_draw_fit(video, x, y, w, h)
_lib.fw_video_texture.argtypes = [ctypes.c_uint32]
_lib.fw_video_texture.restype = ctypes.c_uint32
def fw_video_texture(video): return _lib.fw_video_texture(video)
_lib.fw_video_playing.argtypes = [ctypes.c_uint32]
_lib.fw_video_playing.restype = ctypes.c_int32
def fw_video_playing(video): return _lib.fw_video_playing(video)
_lib.fw_video_finished.argtypes = [ctypes.c_uint32]
_lib.fw_video_finished.restype = ctypes.c_int32
def fw_video_finished(video): return _lib.fw_video_finished(video)
_lib.fw_video_time.argtypes = [ctypes.c_uint32]
_lib.fw_video_time.restype = ctypes.c_float
def fw_video_time(video): return _lib.fw_video_time(video)
_lib.fw_video_duration.argtypes = [ctypes.c_uint32]
_lib.fw_video_duration.restype = ctypes.c_float
def fw_video_duration(video): return _lib.fw_video_duration(video)
_lib.fw_video_fps.argtypes = [ctypes.c_uint32]
_lib.fw_video_fps.restype = ctypes.c_float
def fw_video_fps(video): return _lib.fw_video_fps(video)
_lib.fw_video_width.argtypes = [ctypes.c_uint32]
_lib.fw_video_width.restype = ctypes.c_int32
def fw_video_width(video): return _lib.fw_video_width(video)
_lib.fw_video_height.argtypes = [ctypes.c_uint32]
_lib.fw_video_height.restype = ctypes.c_int32
def fw_video_height(video): return _lib.fw_video_height(video)
_lib.fw_video_frame.argtypes = [ctypes.c_uint32]
_lib.fw_video_frame.restype = ctypes.c_int32
def fw_video_frame(video): return _lib.fw_video_frame(video)
_lib.fw_video_has_audio.argtypes = [ctypes.c_uint32]
_lib.fw_video_has_audio.restype = ctypes.c_int32
def fw_video_has_audio(video): return _lib.fw_video_has_audio(video)
# fw_mods.h
_lib.fw_mods_scan.argtypes = [ctypes.c_char_p]
_lib.fw_mods_scan.restype = ctypes.c_int32
def fw_mods_scan(folder): return _lib.fw_mods_scan(_s(folder))
_lib.fw_mod_count.argtypes = []
_lib.fw_mod_count.restype = ctypes.c_int32
def fw_mod_count(): return _lib.fw_mod_count()
_lib.fw_mod_id.argtypes = [ctypes.c_int32]
_lib.fw_mod_id.restype = ctypes.c_char_p
def fw_mod_id(index): return (_lib.fw_mod_id(index) or b'').decode('utf-8')
_lib.fw_mod_title.argtypes = [ctypes.c_int32]
_lib.fw_mod_title.restype = ctypes.c_char_p
def fw_mod_title(index): return (_lib.fw_mod_title(index) or b'').decode('utf-8')
_lib.fw_mod_info.argtypes = [ctypes.c_int32, ctypes.c_char_p]
_lib.fw_mod_info.restype = ctypes.c_char_p
def fw_mod_info(index, key): return (_lib.fw_mod_info(index, _s(key)) or b'').decode('utf-8')
_lib.fw_mod_is_pack.argtypes = [ctypes.c_int32]
_lib.fw_mod_is_pack.restype = ctypes.c_int32
def fw_mod_is_pack(index): return _lib.fw_mod_is_pack(index)
_lib.fw_mod_enabled.argtypes = [ctypes.c_int32]
_lib.fw_mod_enabled.restype = ctypes.c_int32
def fw_mod_enabled(index): return _lib.fw_mod_enabled(index)
_lib.fw_mod_set_enabled.argtypes = [ctypes.c_int32, ctypes.c_int32]
_lib.fw_mod_set_enabled.restype = None
def fw_mod_set_enabled(index, enabled): return _lib.fw_mod_set_enabled(index, enabled)
_lib.fw_mod_move.argtypes = [ctypes.c_int32, ctypes.c_int32]
_lib.fw_mod_move.restype = ctypes.c_int32
def fw_mod_move(index, delta): return _lib.fw_mod_move(index, delta)
_lib.fw_mod_find.argtypes = [ctypes.c_char_p]
_lib.fw_mod_find.restype = ctypes.c_int32
def fw_mod_find(id): return _lib.fw_mod_find(_s(id))
_lib.fw_mods_apply.argtypes = []
_lib.fw_mods_apply.restype = ctypes.c_int32
def fw_mods_apply(): return _lib.fw_mods_apply()
_lib.fw_mods_save_order.argtypes = [ctypes.c_char_p]
_lib.fw_mods_save_order.restype = ctypes.c_int32
def fw_mods_save_order(path): return _lib.fw_mods_save_order(_s(path))
_lib.fw_mods_load_order.argtypes = [ctypes.c_char_p]
_lib.fw_mods_load_order.restype = ctypes.c_int32
def fw_mods_load_order(path): return _lib.fw_mods_load_order(_s(path))
# fw_snapshot.h
_lib.fw_snapshot_save.argtypes = [ctypes.c_char_p]
_lib.fw_snapshot_save.restype = ctypes.c_int32
def fw_snapshot_save(png_path): return _lib.fw_snapshot_save(_s(png_path))
_lib.fw_snapshot_compare.argtypes = [ctypes.c_char_p, ctypes.c_int32, ctypes.c_char_p]
_lib.fw_snapshot_compare.restype = ctypes.c_int32
def fw_snapshot_compare(reference_path, tolerance, diff_path): return _lib.fw_snapshot_compare(_s(reference_path), tolerance, _s(diff_path))
_lib.fw_snapshot_diff_x.argtypes = []
_lib.fw_snapshot_diff_x.restype = ctypes.c_int32
def fw_snapshot_diff_x(): return _lib.fw_snapshot_diff_x()
_lib.fw_snapshot_diff_y.argtypes = []
_lib.fw_snapshot_diff_y.restype = ctypes.c_int32
def fw_snapshot_diff_y(): return _lib.fw_snapshot_diff_y()
_lib.fw_snapshot_diff_w.argtypes = []
_lib.fw_snapshot_diff_w.restype = ctypes.c_int32
def fw_snapshot_diff_w(): return _lib.fw_snapshot_diff_w()
_lib.fw_snapshot_diff_h.argtypes = []
_lib.fw_snapshot_diff_h.restype = ctypes.c_int32
def fw_snapshot_diff_h(): return _lib.fw_snapshot_diff_h()
_lib.fw_snapshot_max_delta.argtypes = []
_lib.fw_snapshot_max_delta.restype = ctypes.c_int32
def fw_snapshot_max_delta(): return _lib.fw_snapshot_max_delta()
# fw_rigid.h
_lib.fw_rigid_set_gravity.argtypes = [ctypes.c_float, ctypes.c_float]
_lib.fw_rigid_set_gravity.restype = None
def fw_rigid_set_gravity(gx, gy): return _lib.fw_rigid_set_gravity(gx, gy)
_lib.fw_rigid_set_iterations.argtypes = [ctypes.c_int32]
_lib.fw_rigid_set_iterations.restype = None
def fw_rigid_set_iterations(iterations): return _lib.fw_rigid_set_iterations(iterations)
_lib.fw_rigid_set_paused.argtypes = [ctypes.c_int32]
_lib.fw_rigid_set_paused.restype = None
def fw_rigid_set_paused(paused): return _lib.fw_rigid_set_paused(paused)
_lib.fw_rigid_clear.argtypes = []
_lib.fw_rigid_clear.restype = None
def fw_rigid_clear(): return _lib.fw_rigid_clear()
_lib.fw_rigid_count.argtypes = []
_lib.fw_rigid_count.restype = ctypes.c_int32
def fw_rigid_count(): return _lib.fw_rigid_count()
_lib.fw_rigid_add_tilemap.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_rigid_add_tilemap.restype = ctypes.c_int32
def fw_rigid_add_tilemap(map, layer): return _lib.fw_rigid_add_tilemap(map, layer)
_lib.fw_rigid_box.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_rigid_box.restype = ctypes.c_uint32
def fw_rigid_box(x, y, w, h, density): return _lib.fw_rigid_box(x, y, w, h, density)
_lib.fw_rigid_circle.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_rigid_circle.restype = ctypes.c_uint32
def fw_rigid_circle(x, y, radius, density): return _lib.fw_rigid_circle(x, y, radius, density)
_lib.fw_rigid_polygon.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_char_p, ctypes.c_float]
_lib.fw_rigid_polygon.restype = ctypes.c_uint32
def fw_rigid_polygon(x, y, points, density): return _lib.fw_rigid_polygon(x, y, _s(points), density)
_lib.fw_rigid_free.argtypes = [ctypes.c_uint32]
_lib.fw_rigid_free.restype = None
def fw_rigid_free(body): return _lib.fw_rigid_free(body)
_lib.fw_rigid_is_valid.argtypes = [ctypes.c_uint32]
_lib.fw_rigid_is_valid.restype = ctypes.c_int32
def fw_rigid_is_valid(body): return _lib.fw_rigid_is_valid(body)
_lib.fw_rigid_x.argtypes = [ctypes.c_uint32]
_lib.fw_rigid_x.restype = ctypes.c_float
def fw_rigid_x(body): return _lib.fw_rigid_x(body)
_lib.fw_rigid_y.argtypes = [ctypes.c_uint32]
_lib.fw_rigid_y.restype = ctypes.c_float
def fw_rigid_y(body): return _lib.fw_rigid_y(body)
_lib.fw_rigid_angle.argtypes = [ctypes.c_uint32]
_lib.fw_rigid_angle.restype = ctypes.c_float
def fw_rigid_angle(body): return _lib.fw_rigid_angle(body)
_lib.fw_rigid_set_position.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_rigid_set_position.restype = None
def fw_rigid_set_position(body, x, y): return _lib.fw_rigid_set_position(body, x, y)
_lib.fw_rigid_set_angle.argtypes = [ctypes.c_uint32, ctypes.c_float]
_lib.fw_rigid_set_angle.restype = None
def fw_rigid_set_angle(body, degrees): return _lib.fw_rigid_set_angle(body, degrees)
_lib.fw_rigid_vx.argtypes = [ctypes.c_uint32]
_lib.fw_rigid_vx.restype = ctypes.c_float
def fw_rigid_vx(body): return _lib.fw_rigid_vx(body)
_lib.fw_rigid_vy.argtypes = [ctypes.c_uint32]
_lib.fw_rigid_vy.restype = ctypes.c_float
def fw_rigid_vy(body): return _lib.fw_rigid_vy(body)
_lib.fw_rigid_spin.argtypes = [ctypes.c_uint32]
_lib.fw_rigid_spin.restype = ctypes.c_float
def fw_rigid_spin(body): return _lib.fw_rigid_spin(body)
_lib.fw_rigid_set_velocity.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_rigid_set_velocity.restype = None
def fw_rigid_set_velocity(body, vx, vy): return _lib.fw_rigid_set_velocity(body, vx, vy)
_lib.fw_rigid_set_spin.argtypes = [ctypes.c_uint32, ctypes.c_float]
_lib.fw_rigid_set_spin.restype = None
def fw_rigid_set_spin(body, degrees_per_second): return _lib.fw_rigid_set_spin(body, degrees_per_second)
_lib.fw_rigid_apply_impulse.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_rigid_apply_impulse.restype = None
def fw_rigid_apply_impulse(body, ix, iy, at_x, at_y): return _lib.fw_rigid_apply_impulse(body, ix, iy, at_x, at_y)
_lib.fw_rigid_apply_force.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_rigid_apply_force.restype = None
def fw_rigid_apply_force(body, fx, fy, at_x, at_y): return _lib.fw_rigid_apply_force(body, fx, fy, at_x, at_y)
_lib.fw_rigid_apply_torque.argtypes = [ctypes.c_uint32, ctypes.c_float]
_lib.fw_rigid_apply_torque.restype = None
def fw_rigid_apply_torque(body, torque): return _lib.fw_rigid_apply_torque(body, torque)
_lib.fw_rigid_set_friction.argtypes = [ctypes.c_uint32, ctypes.c_float]
_lib.fw_rigid_set_friction.restype = None
def fw_rigid_set_friction(body, friction): return _lib.fw_rigid_set_friction(body, friction)
_lib.fw_rigid_set_bounce.argtypes = [ctypes.c_uint32, ctypes.c_float]
_lib.fw_rigid_set_bounce.restype = None
def fw_rigid_set_bounce(body, restitution): return _lib.fw_rigid_set_bounce(body, restitution)
_lib.fw_rigid_set_damping.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_rigid_set_damping.restype = None
def fw_rigid_set_damping(body, linear, angular): return _lib.fw_rigid_set_damping(body, linear, angular)
_lib.fw_rigid_set_gravity_scale.argtypes = [ctypes.c_uint32, ctypes.c_float]
_lib.fw_rigid_set_gravity_scale.restype = None
def fw_rigid_set_gravity_scale(body, scale): return _lib.fw_rigid_set_gravity_scale(body, scale)
_lib.fw_rigid_set_fixed_rotation.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_rigid_set_fixed_rotation.restype = None
def fw_rigid_set_fixed_rotation(body, fixed): return _lib.fw_rigid_set_fixed_rotation(body, fixed)
_lib.fw_rigid_set_layers.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_uint32]
_lib.fw_rigid_set_layers.restype = None
def fw_rigid_set_layers(body, category, mask): return _lib.fw_rigid_set_layers(body, category, mask)
_lib.fw_rigid_mass.argtypes = [ctypes.c_uint32]
_lib.fw_rigid_mass.restype = ctypes.c_float
def fw_rigid_mass(body): return _lib.fw_rigid_mass(body)
_lib.fw_rigid_shape.argtypes = [ctypes.c_uint32]
_lib.fw_rigid_shape.restype = ctypes.c_int32
def fw_rigid_shape(body): return _lib.fw_rigid_shape(body)
_lib.fw_rigid_radius.argtypes = [ctypes.c_uint32]
_lib.fw_rigid_radius.restype = ctypes.c_float
def fw_rigid_radius(body): return _lib.fw_rigid_radius(body)
_lib.fw_rigid_point_count.argtypes = [ctypes.c_uint32]
_lib.fw_rigid_point_count.restype = ctypes.c_int32
def fw_rigid_point_count(body): return _lib.fw_rigid_point_count(body)
_lib.fw_rigid_point_x.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_rigid_point_x.restype = ctypes.c_float
def fw_rigid_point_x(body, index): return _lib.fw_rigid_point_x(body, index)
_lib.fw_rigid_point_y.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_rigid_point_y.restype = ctypes.c_float
def fw_rigid_point_y(body, index): return _lib.fw_rigid_point_y(body, index)
_lib.fw_rigid_touching.argtypes = [ctypes.c_uint32, ctypes.c_uint32]
_lib.fw_rigid_touching.restype = ctypes.c_int32
def fw_rigid_touching(a, b): return _lib.fw_rigid_touching(a, b)
_lib.fw_rigid_contact_count.argtypes = [ctypes.c_uint32]
_lib.fw_rigid_contact_count.restype = ctypes.c_int32
def fw_rigid_contact_count(body): return _lib.fw_rigid_contact_count(body)
_lib.fw_rigid_hit_count.argtypes = []
_lib.fw_rigid_hit_count.restype = ctypes.c_int32
def fw_rigid_hit_count(): return _lib.fw_rigid_hit_count()
_lib.fw_rigid_hit_a.argtypes = [ctypes.c_int32]
_lib.fw_rigid_hit_a.restype = ctypes.c_uint32
def fw_rigid_hit_a(index): return _lib.fw_rigid_hit_a(index)
_lib.fw_rigid_hit_b.argtypes = [ctypes.c_int32]
_lib.fw_rigid_hit_b.restype = ctypes.c_uint32
def fw_rigid_hit_b(index): return _lib.fw_rigid_hit_b(index)
_lib.fw_rigid_hit_speed.argtypes = [ctypes.c_int32]
_lib.fw_rigid_hit_speed.restype = ctypes.c_float
def fw_rigid_hit_speed(index): return _lib.fw_rigid_hit_speed(index)
_lib.fw_rigid_hit_x.argtypes = [ctypes.c_int32]
_lib.fw_rigid_hit_x.restype = ctypes.c_float
def fw_rigid_hit_x(index): return _lib.fw_rigid_hit_x(index)
_lib.fw_rigid_hit_y.argtypes = [ctypes.c_int32]
_lib.fw_rigid_hit_y.restype = ctypes.c_float
def fw_rigid_hit_y(index): return _lib.fw_rigid_hit_y(index)
_lib.fw_rigid_at.argtypes = [ctypes.c_float, ctypes.c_float]
_lib.fw_rigid_at.restype = ctypes.c_uint32
def fw_rigid_at(x, y): return _lib.fw_rigid_at(x, y)
_lib.fw_rigid_raycast.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_rigid_raycast.restype = ctypes.c_uint32
def fw_rigid_raycast(x1, y1, x2, y2): return _lib.fw_rigid_raycast(x1, y1, x2, y2)
_lib.fw_rigid_ray_x.argtypes = []
_lib.fw_rigid_ray_x.restype = ctypes.c_float
def fw_rigid_ray_x(): return _lib.fw_rigid_ray_x()
_lib.fw_rigid_ray_y.argtypes = []
_lib.fw_rigid_ray_y.restype = ctypes.c_float
def fw_rigid_ray_y(): return _lib.fw_rigid_ray_y()
_lib.fw_rigid_ray_normal_x.argtypes = []
_lib.fw_rigid_ray_normal_x.restype = ctypes.c_float
def fw_rigid_ray_normal_x(): return _lib.fw_rigid_ray_normal_x()
_lib.fw_rigid_ray_normal_y.argtypes = []
_lib.fw_rigid_ray_normal_y.restype = ctypes.c_float
def fw_rigid_ray_normal_y(): return _lib.fw_rigid_ray_normal_y()
_lib.fw_rigid_ray_fraction.argtypes = []
_lib.fw_rigid_ray_fraction.restype = ctypes.c_float
def fw_rigid_ray_fraction(): return _lib.fw_rigid_ray_fraction()
_lib.fw_joint_pin.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_joint_pin.restype = ctypes.c_uint32
def fw_joint_pin(a, b, x, y): return _lib.fw_joint_pin(a, b, x, y)
_lib.fw_joint_distance.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float, ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_joint_distance.restype = ctypes.c_uint32
def fw_joint_distance(a, ax, ay, b, bx, by): return _lib.fw_joint_distance(a, ax, ay, b, bx, by)
_lib.fw_joint_mouse.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_joint_mouse.restype = ctypes.c_uint32
def fw_joint_mouse(body, x, y, max_force): return _lib.fw_joint_mouse(body, x, y, max_force)
_lib.fw_joint_free.argtypes = [ctypes.c_uint32]
_lib.fw_joint_free.restype = None
def fw_joint_free(joint): return _lib.fw_joint_free(joint)
_lib.fw_joint_is_valid.argtypes = [ctypes.c_uint32]
_lib.fw_joint_is_valid.restype = ctypes.c_int32
def fw_joint_is_valid(joint): return _lib.fw_joint_is_valid(joint)
_lib.fw_joint_type.argtypes = [ctypes.c_uint32]
_lib.fw_joint_type.restype = ctypes.c_int32
def fw_joint_type(joint): return _lib.fw_joint_type(joint)
_lib.fw_joint_set_target.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_joint_set_target.restype = None
def fw_joint_set_target(joint, x, y): return _lib.fw_joint_set_target(joint, x, y)
_lib.fw_joint_set_motor.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_joint_set_motor.restype = None
def fw_joint_set_motor(joint, degrees_per_second, max_torque): return _lib.fw_joint_set_motor(joint, degrees_per_second, max_torque)
_lib.fw_joint_set_limits.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_joint_set_limits.restype = None
def fw_joint_set_limits(joint, min_degrees, max_degrees): return _lib.fw_joint_set_limits(joint, min_degrees, max_degrees)
_lib.fw_joint_set_length.argtypes = [ctypes.c_uint32, ctypes.c_float]
_lib.fw_joint_set_length.restype = None
def fw_joint_set_length(joint, length): return _lib.fw_joint_set_length(joint, length)
_lib.fw_joint_set_spring.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_joint_set_spring.restype = None
def fw_joint_set_spring(joint, hz, damping): return _lib.fw_joint_set_spring(joint, hz, damping)
_lib.fw_joint_set_rope.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_joint_set_rope.restype = None
def fw_joint_set_rope(joint, rope): return _lib.fw_joint_set_rope(joint, rope)
_lib.fw_joint_set_break_force.argtypes = [ctypes.c_uint32, ctypes.c_float]
_lib.fw_joint_set_break_force.restype = None
def fw_joint_set_break_force(joint, max_force): return _lib.fw_joint_set_break_force(joint, max_force)
_lib.fw_joint_broken.argtypes = [ctypes.c_uint32]
_lib.fw_joint_broken.restype = ctypes.c_int32
def fw_joint_broken(joint): return _lib.fw_joint_broken(joint)
_lib.fw_joint_force.argtypes = [ctypes.c_uint32]
_lib.fw_joint_force.restype = ctypes.c_float
def fw_joint_force(joint): return _lib.fw_joint_force(joint)
_lib.fw_joint_angle.argtypes = [ctypes.c_uint32]
_lib.fw_joint_angle.restype = ctypes.c_float
def fw_joint_angle(joint): return _lib.fw_joint_angle(joint)
_lib.fw_joint_ax.argtypes = [ctypes.c_uint32]
_lib.fw_joint_ax.restype = ctypes.c_float
def fw_joint_ax(joint): return _lib.fw_joint_ax(joint)
_lib.fw_joint_ay.argtypes = [ctypes.c_uint32]
_lib.fw_joint_ay.restype = ctypes.c_float
def fw_joint_ay(joint): return _lib.fw_joint_ay(joint)
_lib.fw_joint_bx.argtypes = [ctypes.c_uint32]
_lib.fw_joint_bx.restype = ctypes.c_float
def fw_joint_bx(joint): return _lib.fw_joint_bx(joint)
_lib.fw_joint_by.argtypes = [ctypes.c_uint32]
_lib.fw_joint_by.restype = ctypes.c_float
def fw_joint_by(joint): return _lib.fw_joint_by(joint)
_lib.fw_rigid_draw.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_uint32]
_lib.fw_rigid_draw.restype = None
def fw_rigid_draw(body, fill, line): return _lib.fw_rigid_draw(body, fill, line)
_lib.fw_joint_draw.argtypes = [ctypes.c_uint32, ctypes.c_uint32]
_lib.fw_joint_draw.restype = None
def fw_joint_draw(joint, color): return _lib.fw_joint_draw(joint, color)
_lib.fw_rigid_draw_world.argtypes = [ctypes.c_uint32]
_lib.fw_rigid_draw_world.restype = None
def fw_rigid_draw_world(line): return _lib.fw_rigid_draw_world(line)
# fw_effects.h
_lib.fw_effects_supported.argtypes = []
_lib.fw_effects_supported.restype = ctypes.c_int32
def fw_effects_supported(): return _lib.fw_effects_supported()
_lib.fw_effects_set.argtypes = [ctypes.c_int32, ctypes.c_float]
_lib.fw_effects_set.restype = None
def fw_effects_set(effect, amount): return _lib.fw_effects_set(effect, amount)
_lib.fw_effects_pulse.argtypes = [ctypes.c_int32, ctypes.c_float, ctypes.c_float]
_lib.fw_effects_pulse.restype = None
def fw_effects_pulse(effect, amount, seconds): return _lib.fw_effects_pulse(effect, amount, seconds)
_lib.fw_effects_get.argtypes = [ctypes.c_int32]
_lib.fw_effects_get.restype = ctypes.c_float
def fw_effects_get(effect): return _lib.fw_effects_get(effect)
_lib.fw_effects_active.argtypes = []
_lib.fw_effects_active.restype = ctypes.c_int32
def fw_effects_active(): return _lib.fw_effects_active()
_lib.fw_effects_clear.argtypes = []
_lib.fw_effects_clear.restype = None
def fw_effects_clear(): return _lib.fw_effects_clear()
_lib.fw_effects_begin.argtypes = []
_lib.fw_effects_begin.restype = None
def fw_effects_begin(): return _lib.fw_effects_begin()
_lib.fw_effects_end.argtypes = []
_lib.fw_effects_end.restype = None
def fw_effects_end(): return _lib.fw_effects_end()
# fw_link.h
_lib.fw_link_host.argtypes = [ctypes.c_int32, ctypes.c_int32, ctypes.c_char_p]
_lib.fw_link_host.restype = ctypes.c_int32
def fw_link_host(port, max_peers, name): return _lib.fw_link_host(port, max_peers, _s(name))
_lib.fw_link_connect.argtypes = [ctypes.c_char_p, ctypes.c_int32]
_lib.fw_link_connect.restype = ctypes.c_int32
def fw_link_connect(host, port): return _lib.fw_link_connect(_s(host), port)
_lib.fw_link_close.argtypes = []
_lib.fw_link_close.restype = None
def fw_link_close(): return _lib.fw_link_close()
_lib.fw_link_is_host.argtypes = []
_lib.fw_link_is_host.restype = ctypes.c_int32
def fw_link_is_host(): return _lib.fw_link_is_host()
_lib.fw_link_is_connected.argtypes = []
_lib.fw_link_is_connected.restype = ctypes.c_int32
def fw_link_is_connected(): return _lib.fw_link_is_connected()
_lib.fw_link_me.argtypes = []
_lib.fw_link_me.restype = ctypes.c_int32
def fw_link_me(): return _lib.fw_link_me()
_lib.fw_link_poll.argtypes = []
_lib.fw_link_poll.restype = ctypes.c_int32
def fw_link_poll(): return _lib.fw_link_poll()
_lib.fw_link_event_peer.argtypes = []
_lib.fw_link_event_peer.restype = ctypes.c_int32
def fw_link_event_peer(): return _lib.fw_link_event_peer()
_lib.fw_link_event_text.argtypes = []
_lib.fw_link_event_text.restype = ctypes.c_char_p
def fw_link_event_text(): return (_lib.fw_link_event_text() or b'').decode('utf-8')
_lib.fw_link_event_address.argtypes = []
_lib.fw_link_event_address.restype = ctypes.c_char_p
def fw_link_event_address(): return (_lib.fw_link_event_address() or b'').decode('utf-8')
_lib.fw_link_send.argtypes = [ctypes.c_int32, ctypes.c_char_p, ctypes.c_int32]
_lib.fw_link_send.restype = ctypes.c_int32
def fw_link_send(peer, text, mode): return _lib.fw_link_send(peer, _s(text), mode)
_lib.fw_link_broadcast.argtypes = [ctypes.c_char_p, ctypes.c_int32]
_lib.fw_link_broadcast.restype = None
def fw_link_broadcast(text, mode): return _lib.fw_link_broadcast(_s(text), mode)
_lib.fw_link_kick.argtypes = [ctypes.c_int32]
_lib.fw_link_kick.restype = None
def fw_link_kick(peer): return _lib.fw_link_kick(peer)
_lib.fw_link_peer_count.argtypes = []
_lib.fw_link_peer_count.restype = ctypes.c_int32
def fw_link_peer_count(): return _lib.fw_link_peer_count()
_lib.fw_link_peer.argtypes = [ctypes.c_int32]
_lib.fw_link_peer.restype = ctypes.c_int32
def fw_link_peer(index): return _lib.fw_link_peer(index)
_lib.fw_link_ping.argtypes = [ctypes.c_int32]
_lib.fw_link_ping.restype = ctypes.c_float
def fw_link_ping(peer): return _lib.fw_link_ping(peer)
_lib.fw_link_discover.argtypes = [ctypes.c_int32]
_lib.fw_link_discover.restype = ctypes.c_int32
def fw_link_discover(port): return _lib.fw_link_discover(port)
_lib.fw_link_simulate.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_link_simulate.restype = None
def fw_link_simulate(lag_ms, jitter_ms, loss_percent): return _lib.fw_link_simulate(lag_ms, jitter_ms, loss_percent)
# fw_replica.h
_lib.fw_replica_set_rate.argtypes = [ctypes.c_int32]
_lib.fw_replica_set_rate.restype = None
def fw_replica_set_rate(per_second): return _lib.fw_replica_set_rate(per_second)
_lib.fw_replica_set_delay.argtypes = [ctypes.c_float]
_lib.fw_replica_set_delay.restype = None
def fw_replica_set_delay(ms): return _lib.fw_replica_set_delay(ms)
_lib.fw_replica_set.argtypes = [ctypes.c_int32, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_int32]
_lib.fw_replica_set.restype = None
def fw_replica_set(id, x, y, angle, state): return _lib.fw_replica_set(id, x, y, angle, state)
_lib.fw_replica_remove.argtypes = [ctypes.c_int32]
_lib.fw_replica_remove.restype = None
def fw_replica_remove(id): return _lib.fw_replica_remove(id)
_lib.fw_replica_next_input.argtypes = [ctypes.c_int32]
_lib.fw_replica_next_input.restype = ctypes.c_int32
def fw_replica_next_input(peer): return _lib.fw_replica_next_input(peer)
_lib.fw_replica_input_buttons.argtypes = []
_lib.fw_replica_input_buttons.restype = ctypes.c_int32
def fw_replica_input_buttons(): return _lib.fw_replica_input_buttons()
_lib.fw_replica_input_x.argtypes = []
_lib.fw_replica_input_x.restype = ctypes.c_float
def fw_replica_input_x(): return _lib.fw_replica_input_x()
_lib.fw_replica_input_y.argtypes = []
_lib.fw_replica_input_y.restype = ctypes.c_float
def fw_replica_input_y(): return _lib.fw_replica_input_y()
_lib.fw_replica_send_input.argtypes = [ctypes.c_int32, ctypes.c_float, ctypes.c_float]
_lib.fw_replica_send_input.restype = None
def fw_replica_send_input(buttons, x, y): return _lib.fw_replica_send_input(buttons, x, y)
_lib.fw_replica_pending_count.argtypes = []
_lib.fw_replica_pending_count.restype = ctypes.c_int32
def fw_replica_pending_count(): return _lib.fw_replica_pending_count()
_lib.fw_replica_pending_buttons.argtypes = [ctypes.c_int32]
_lib.fw_replica_pending_buttons.restype = ctypes.c_int32
def fw_replica_pending_buttons(index): return _lib.fw_replica_pending_buttons(index)
_lib.fw_replica_pending_x.argtypes = [ctypes.c_int32]
_lib.fw_replica_pending_x.restype = ctypes.c_float
def fw_replica_pending_x(index): return _lib.fw_replica_pending_x(index)
_lib.fw_replica_pending_y.argtypes = [ctypes.c_int32]
_lib.fw_replica_pending_y.restype = ctypes.c_float
def fw_replica_pending_y(index): return _lib.fw_replica_pending_y(index)
_lib.fw_replica_count.argtypes = []
_lib.fw_replica_count.restype = ctypes.c_int32
def fw_replica_count(): return _lib.fw_replica_count()
_lib.fw_replica_id.argtypes = [ctypes.c_int32]
_lib.fw_replica_id.restype = ctypes.c_int32
def fw_replica_id(index): return _lib.fw_replica_id(index)
_lib.fw_replica_exists.argtypes = [ctypes.c_int32]
_lib.fw_replica_exists.restype = ctypes.c_int32
def fw_replica_exists(id): return _lib.fw_replica_exists(id)
_lib.fw_replica_x.argtypes = [ctypes.c_int32]
_lib.fw_replica_x.restype = ctypes.c_float
def fw_replica_x(id): return _lib.fw_replica_x(id)
_lib.fw_replica_y.argtypes = [ctypes.c_int32]
_lib.fw_replica_y.restype = ctypes.c_float
def fw_replica_y(id): return _lib.fw_replica_y(id)
_lib.fw_replica_angle.argtypes = [ctypes.c_int32]
_lib.fw_replica_angle.restype = ctypes.c_float
def fw_replica_angle(id): return _lib.fw_replica_angle(id)
_lib.fw_replica_state.argtypes = [ctypes.c_int32]
_lib.fw_replica_state.restype = ctypes.c_int32
def fw_replica_state(id): return _lib.fw_replica_state(id)
_lib.fw_replica_latest_x.argtypes = [ctypes.c_int32]
_lib.fw_replica_latest_x.restype = ctypes.c_float
def fw_replica_latest_x(id): return _lib.fw_replica_latest_x(id)
_lib.fw_replica_latest_y.argtypes = [ctypes.c_int32]
_lib.fw_replica_latest_y.restype = ctypes.c_float
def fw_replica_latest_y(id): return _lib.fw_replica_latest_y(id)
_lib.fw_replica_latest_angle.argtypes = [ctypes.c_int32]
_lib.fw_replica_latest_angle.restype = ctypes.c_float
def fw_replica_latest_angle(id): return _lib.fw_replica_latest_angle(id)
# fw_lobby.h
_lib.fw_lobby_set_name.argtypes = [ctypes.c_char_p]
_lib.fw_lobby_set_name.restype = None
def fw_lobby_set_name(name): return _lib.fw_lobby_set_name(_s(name))
_lib.fw_lobby_set_ready.argtypes = [ctypes.c_int32]
_lib.fw_lobby_set_ready.restype = None
def fw_lobby_set_ready(ready): return _lib.fw_lobby_set_ready(ready)
_lib.fw_lobby_count.argtypes = []
_lib.fw_lobby_count.restype = ctypes.c_int32
def fw_lobby_count(): return _lib.fw_lobby_count()
_lib.fw_lobby_player.argtypes = [ctypes.c_int32]
_lib.fw_lobby_player.restype = ctypes.c_int32
def fw_lobby_player(index): return _lib.fw_lobby_player(index)
_lib.fw_lobby_name.argtypes = [ctypes.c_int32]
_lib.fw_lobby_name.restype = ctypes.c_char_p
def fw_lobby_name(peer): return (_lib.fw_lobby_name(peer) or b'').decode('utf-8')
_lib.fw_lobby_is_ready.argtypes = [ctypes.c_int32]
_lib.fw_lobby_is_ready.restype = ctypes.c_int32
def fw_lobby_is_ready(peer): return _lib.fw_lobby_is_ready(peer)
_lib.fw_lobby_all_ready.argtypes = []
_lib.fw_lobby_all_ready.restype = ctypes.c_int32
def fw_lobby_all_ready(): return _lib.fw_lobby_all_ready()
_lib.fw_lobby_start.argtypes = [ctypes.c_char_p]
_lib.fw_lobby_start.restype = None
def fw_lobby_start(text): return _lib.fw_lobby_start(_s(text))
_lib.fw_lobby_started.argtypes = []
_lib.fw_lobby_started.restype = ctypes.c_int32
def fw_lobby_started(): return _lib.fw_lobby_started()
_lib.fw_lobby_start_text.argtypes = []
_lib.fw_lobby_start_text.restype = ctypes.c_char_p
def fw_lobby_start_text(): return (_lib.fw_lobby_start_text() or b'').decode('utf-8')
# fw_fixed.h
_lib.fw_fx_int.argtypes = [ctypes.c_int32]
_lib.fw_fx_int.restype = ctypes.c_int32
def fw_fx_int(whole): return _lib.fw_fx_int(whole)
_lib.fw_fx_ratio.argtypes = [ctypes.c_int32, ctypes.c_int32]
_lib.fw_fx_ratio.restype = ctypes.c_int32
def fw_fx_ratio(numerator, denominator): return _lib.fw_fx_ratio(numerator, denominator)
_lib.fw_fx_parse.argtypes = [ctypes.c_char_p]
_lib.fw_fx_parse.restype = ctypes.c_int32
def fw_fx_parse(text): return _lib.fw_fx_parse(_s(text))
_lib.fw_fx_from_float.argtypes = [ctypes.c_float]
_lib.fw_fx_from_float.restype = ctypes.c_int32
def fw_fx_from_float(value): return _lib.fw_fx_from_float(value)
_lib.fw_fx_to_float.argtypes = [ctypes.c_int32]
_lib.fw_fx_to_float.restype = ctypes.c_float
def fw_fx_to_float(value): return _lib.fw_fx_to_float(value)
_lib.fw_fx_to_int.argtypes = [ctypes.c_int32]
_lib.fw_fx_to_int.restype = ctypes.c_int32
def fw_fx_to_int(value): return _lib.fw_fx_to_int(value)
_lib.fw_fx_round.argtypes = [ctypes.c_int32]
_lib.fw_fx_round.restype = ctypes.c_int32
def fw_fx_round(value): return _lib.fw_fx_round(value)
_lib.fw_fx_text.argtypes = [ctypes.c_int32, ctypes.c_int32]
_lib.fw_fx_text.restype = ctypes.c_char_p
def fw_fx_text(value, decimals): return (_lib.fw_fx_text(value, decimals) or b'').decode('utf-8')
_lib.fw_fx_mul.argtypes = [ctypes.c_int32, ctypes.c_int32]
_lib.fw_fx_mul.restype = ctypes.c_int32
def fw_fx_mul(a, b): return _lib.fw_fx_mul(a, b)
_lib.fw_fx_div.argtypes = [ctypes.c_int32, ctypes.c_int32]
_lib.fw_fx_div.restype = ctypes.c_int32
def fw_fx_div(a, b): return _lib.fw_fx_div(a, b)
_lib.fw_fx_sqrt.argtypes = [ctypes.c_int32]
_lib.fw_fx_sqrt.restype = ctypes.c_int32
def fw_fx_sqrt(value): return _lib.fw_fx_sqrt(value)
_lib.fw_fx_lerp.argtypes = [ctypes.c_int32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_fx_lerp.restype = ctypes.c_int32
def fw_fx_lerp(a, b, t): return _lib.fw_fx_lerp(a, b, t)
_lib.fw_fx_sin.argtypes = [ctypes.c_int32]
_lib.fw_fx_sin.restype = ctypes.c_int32
def fw_fx_sin(degrees): return _lib.fw_fx_sin(degrees)
_lib.fw_fx_cos.argtypes = [ctypes.c_int32]
_lib.fw_fx_cos.restype = ctypes.c_int32
def fw_fx_cos(degrees): return _lib.fw_fx_cos(degrees)
_lib.fw_fx_atan2.argtypes = [ctypes.c_int32, ctypes.c_int32]
_lib.fw_fx_atan2.restype = ctypes.c_int32
def fw_fx_atan2(y, x): return _lib.fw_fx_atan2(y, x)
_lib.fw_fx_angle_diff.argtypes = [ctypes.c_int32, ctypes.c_int32]
_lib.fw_fx_angle_diff.restype = ctypes.c_int32
def fw_fx_angle_diff(from_, to): return _lib.fw_fx_angle_diff(from_, to)
_lib.fw_fx_length.argtypes = [ctypes.c_int32, ctypes.c_int32]
_lib.fw_fx_length.restype = ctypes.c_int32
def fw_fx_length(x, y): return _lib.fw_fx_length(x, y)
_lib.fw_fx_distance.argtypes = [ctypes.c_int32, ctypes.c_int32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_fx_distance.restype = ctypes.c_int32
def fw_fx_distance(x1, y1, x2, y2): return _lib.fw_fx_distance(x1, y1, x2, y2)
_lib.fw_fx_signature.argtypes = []
_lib.fw_fx_signature.restype = ctypes.c_uint32
def fw_fx_signature(): return _lib.fw_fx_signature()
# fw_rich.h
_lib.fw_rich_set_icon.argtypes = [ctypes.c_char_p, ctypes.c_uint32, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_rich_set_icon.restype = None
def fw_rich_set_icon(name, tex, src_x, src_y, src_w, src_h): return _lib.fw_rich_set_icon(_s(name), tex, src_x, src_y, src_w, src_h)
_lib.fw_rich_set_color.argtypes = [ctypes.c_char_p, ctypes.c_uint32]
_lib.fw_rich_set_color.restype = None
def fw_rich_set_color(name, color): return _lib.fw_rich_set_color(_s(name), color)
_lib.fw_rich_draw.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_int32, ctypes.c_uint32]
_lib.fw_rich_draw.restype = ctypes.c_int32
def fw_rich_draw(font, text, x, y, max_width, align, color): return _lib.fw_rich_draw(font, _s(text), x, y, max_width, align, color)
_lib.fw_rich_draw_partial.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_int32, ctypes.c_uint32, ctypes.c_int32]
_lib.fw_rich_draw_partial.restype = ctypes.c_int32
def fw_rich_draw_partial(font, text, x, y, max_width, align, color, visible): return _lib.fw_rich_draw_partial(font, _s(text), x, y, max_width, align, color, visible)
_lib.fw_rich_width.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_float]
_lib.fw_rich_width.restype = ctypes.c_int32
def fw_rich_width(font, text, max_width): return _lib.fw_rich_width(font, _s(text), max_width)
_lib.fw_rich_height.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_float]
_lib.fw_rich_height.restype = ctypes.c_int32
def fw_rich_height(font, text, max_width): return _lib.fw_rich_height(font, _s(text), max_width)
_lib.fw_rich_length.argtypes = [ctypes.c_char_p]
_lib.fw_rich_length.restype = ctypes.c_int32
def fw_rich_length(text): return _lib.fw_rich_length(_s(text))
_lib.fw_rich_plain.argtypes = [ctypes.c_char_p]
_lib.fw_rich_plain.restype = ctypes.c_char_p
def fw_rich_plain(text): return (_lib.fw_rich_plain(_s(text)) or b'').decode('utf-8')
# fw_layout.h
_lib.fw_layout_screen.argtypes = []
_lib.fw_layout_screen.restype = None
def fw_layout_screen(): return _lib.fw_layout_screen()
_lib.fw_layout_set.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_layout_set.restype = None
def fw_layout_set(x, y, w, h): return _lib.fw_layout_set(x, y, w, h)
_lib.fw_layout_anchor.argtypes = [ctypes.c_int32, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_layout_anchor.restype = None
def fw_layout_anchor(anchor, w, h, margin): return _lib.fw_layout_anchor(anchor, w, h, margin)
_lib.fw_layout_cut_top.argtypes = [ctypes.c_float]
_lib.fw_layout_cut_top.restype = None
def fw_layout_cut_top(h): return _lib.fw_layout_cut_top(h)
_lib.fw_layout_cut_bottom.argtypes = [ctypes.c_float]
_lib.fw_layout_cut_bottom.restype = None
def fw_layout_cut_bottom(h): return _lib.fw_layout_cut_bottom(h)
_lib.fw_layout_cut_left.argtypes = [ctypes.c_float]
_lib.fw_layout_cut_left.restype = None
def fw_layout_cut_left(w): return _lib.fw_layout_cut_left(w)
_lib.fw_layout_cut_right.argtypes = [ctypes.c_float]
_lib.fw_layout_cut_right.restype = None
def fw_layout_cut_right(w): return _lib.fw_layout_cut_right(w)
_lib.fw_layout_inset.argtypes = [ctypes.c_float]
_lib.fw_layout_inset.restype = None
def fw_layout_inset(pixels): return _lib.fw_layout_inset(pixels)
_lib.fw_layout_rest.argtypes = []
_lib.fw_layout_rest.restype = None
def fw_layout_rest(): return _lib.fw_layout_rest()
_lib.fw_layout_grid.argtypes = [ctypes.c_int32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_layout_grid.restype = None
def fw_layout_grid(cols, rows, index): return _lib.fw_layout_grid(cols, rows, index)
_lib.fw_layout_use.argtypes = []
_lib.fw_layout_use.restype = None
def fw_layout_use(): return _lib.fw_layout_use()
_lib.fw_layout_push.argtypes = []
_lib.fw_layout_push.restype = None
def fw_layout_push(): return _lib.fw_layout_push()
_lib.fw_layout_pop.argtypes = []
_lib.fw_layout_pop.restype = None
def fw_layout_pop(): return _lib.fw_layout_pop()
_lib.fw_layout_x.argtypes = []
_lib.fw_layout_x.restype = ctypes.c_float
def fw_layout_x(): return _lib.fw_layout_x()
_lib.fw_layout_y.argtypes = []
_lib.fw_layout_y.restype = ctypes.c_float
def fw_layout_y(): return _lib.fw_layout_y()
_lib.fw_layout_w.argtypes = []
_lib.fw_layout_w.restype = ctypes.c_float
def fw_layout_w(): return _lib.fw_layout_w()
_lib.fw_layout_h.argtypes = []
_lib.fw_layout_h.restype = ctypes.c_float
def fw_layout_h(): return _lib.fw_layout_h()
_lib.fw_layout_hovered.argtypes = []
_lib.fw_layout_hovered.restype = ctypes.c_int32
def fw_layout_hovered(): return _lib.fw_layout_hovered()
# fw_drag.h
_lib.fw_drag_source.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_int32, ctypes.c_int32]
_lib.fw_drag_source.restype = ctypes.c_int32
def fw_drag_source(x, y, w, h, kind, value): return _lib.fw_drag_source(x, y, w, h, kind, value)
_lib.fw_drag_over.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_drag_over.restype = ctypes.c_int32
def fw_drag_over(x, y, w, h): return _lib.fw_drag_over(x, y, w, h)
_lib.fw_drag_drop.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_drag_drop.restype = ctypes.c_int32
def fw_drag_drop(x, y, w, h): return _lib.fw_drag_drop(x, y, w, h)
_lib.fw_drag_missed.argtypes = []
_lib.fw_drag_missed.restype = ctypes.c_int32
def fw_drag_missed(): return _lib.fw_drag_missed()
_lib.fw_drag_active.argtypes = []
_lib.fw_drag_active.restype = ctypes.c_int32
def fw_drag_active(): return _lib.fw_drag_active()
_lib.fw_drag_kind.argtypes = []
_lib.fw_drag_kind.restype = ctypes.c_int32
def fw_drag_kind(): return _lib.fw_drag_kind()
_lib.fw_drag_value.argtypes = []
_lib.fw_drag_value.restype = ctypes.c_int32
def fw_drag_value(): return _lib.fw_drag_value()
_lib.fw_drag_x.argtypes = []
_lib.fw_drag_x.restype = ctypes.c_float
def fw_drag_x(): return _lib.fw_drag_x()
_lib.fw_drag_y.argtypes = []
_lib.fw_drag_y.restype = ctypes.c_float
def fw_drag_y(): return _lib.fw_drag_y()
_lib.fw_drag_from_x.argtypes = []
_lib.fw_drag_from_x.restype = ctypes.c_float
def fw_drag_from_x(): return _lib.fw_drag_from_x()
_lib.fw_drag_from_y.argtypes = []
_lib.fw_drag_from_y.restype = ctypes.c_float
def fw_drag_from_y(): return _lib.fw_drag_from_y()
_lib.fw_drag_cancel.argtypes = []
_lib.fw_drag_cancel.restype = None
def fw_drag_cancel(): return _lib.fw_drag_cancel()
# fw_procgen.h
_lib.fw_rng_create.argtypes = [ctypes.c_uint32]
_lib.fw_rng_create.restype = ctypes.c_uint32
def fw_rng_create(seed): return _lib.fw_rng_create(seed)
_lib.fw_rng_free.argtypes = [ctypes.c_uint32]
_lib.fw_rng_free.restype = None
def fw_rng_free(rng): return _lib.fw_rng_free(rng)
_lib.fw_rng_seed.argtypes = [ctypes.c_uint32, ctypes.c_uint32]
_lib.fw_rng_seed.restype = None
def fw_rng_seed(rng, seed): return _lib.fw_rng_seed(rng, seed)
_lib.fw_rng_state.argtypes = [ctypes.c_uint32]
_lib.fw_rng_state.restype = ctypes.c_uint32
def fw_rng_state(rng): return _lib.fw_rng_state(rng)
_lib.fw_rng_int.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_rng_int.restype = ctypes.c_int32
def fw_rng_int(rng, min, max): return _lib.fw_rng_int(rng, min, max)
_lib.fw_rng_float.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_rng_float.restype = ctypes.c_float
def fw_rng_float(rng, min, max): return _lib.fw_rng_float(rng, min, max)
_lib.fw_rng_pick.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_rng_pick.restype = ctypes.c_int32
def fw_rng_pick(rng, weights): return _lib.fw_rng_pick(rng, _s(weights))
_lib.fw_seed_text.argtypes = [ctypes.c_char_p]
_lib.fw_seed_text.restype = ctypes.c_uint32
def fw_seed_text(text): return _lib.fw_seed_text(_s(text))
_lib.fw_seed_mix.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_seed_mix.restype = ctypes.c_uint32
def fw_seed_mix(seed, a, b): return _lib.fw_seed_mix(seed, a, b)
_lib.fw_scatter.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_int32]
_lib.fw_scatter.restype = ctypes.c_int32
def fw_scatter(rng, x, y, w, h, min_dist, max_points): return _lib.fw_scatter(rng, x, y, w, h, min_dist, max_points)
_lib.fw_scatter_grid.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_char_p, ctypes.c_float, ctypes.c_int32]
_lib.fw_scatter_grid.restype = ctypes.c_int32
def fw_scatter_grid(grid, rng, chars, min_cells, max_points): return _lib.fw_scatter_grid(grid, rng, _s(chars), min_cells, max_points)
_lib.fw_scatter_x.argtypes = [ctypes.c_int32]
_lib.fw_scatter_x.restype = ctypes.c_float
def fw_scatter_x(index): return _lib.fw_scatter_x(index)
_lib.fw_scatter_y.argtypes = [ctypes.c_int32]
_lib.fw_scatter_y.restype = ctypes.c_float
def fw_scatter_y(index): return _lib.fw_scatter_y(index)
_lib.fw_grid_biomes.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_float, ctypes.c_float, ctypes.c_char_p]
_lib.fw_grid_biomes.restype = None
def fw_grid_biomes(grid, seed, scale, island, table): return _lib.fw_grid_biomes(grid, seed, scale, island, _s(table))
_lib.fw_grid_synthesize.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_uint32, ctypes.c_int32]
_lib.fw_grid_synthesize.restype = ctypes.c_int32
def fw_grid_synthesize(grid, sample, seed, free_value): return _lib.fw_grid_synthesize(grid, sample, seed, free_value)
_lib.fw_names_create.argtypes = [ctypes.c_char_p, ctypes.c_int32]
_lib.fw_names_create.restype = ctypes.c_uint32
def fw_names_create(examples, order): return _lib.fw_names_create(_s(examples), order)
_lib.fw_names_free.argtypes = [ctypes.c_uint32]
_lib.fw_names_free.restype = None
def fw_names_free(names): return _lib.fw_names_free(names)
_lib.fw_names_make.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_names_make.restype = ctypes.c_char_p
def fw_names_make(names, rng, min_len, max_len): return (_lib.fw_names_make(names, rng, min_len, max_len) or b'').decode('utf-8')
# fw_space.h
_lib.fw_space_create.argtypes = [ctypes.c_float]
_lib.fw_space_create.restype = ctypes.c_uint32
def fw_space_create(cell_size): return _lib.fw_space_create(cell_size)
_lib.fw_space_free.argtypes = [ctypes.c_uint32]
_lib.fw_space_free.restype = None
def fw_space_free(space): return _lib.fw_space_free(space)
_lib.fw_space_clear.argtypes = [ctypes.c_uint32]
_lib.fw_space_clear.restype = None
def fw_space_clear(space): return _lib.fw_space_clear(space)
_lib.fw_space_set.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_space_set.restype = None
def fw_space_set(space, id, x, y, radius): return _lib.fw_space_set(space, id, x, y, radius)
_lib.fw_space_remove.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_space_remove.restype = None
def fw_space_remove(space, id): return _lib.fw_space_remove(space, id)
_lib.fw_space_has.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_space_has.restype = ctypes.c_int32
def fw_space_has(space, id): return _lib.fw_space_has(space, id)
_lib.fw_space_count.argtypes = [ctypes.c_uint32]
_lib.fw_space_count.restype = ctypes.c_int32
def fw_space_count(space): return _lib.fw_space_count(space)
_lib.fw_space_query_radius.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_space_query_radius.restype = ctypes.c_int32
def fw_space_query_radius(space, x, y, radius): return _lib.fw_space_query_radius(space, x, y, radius)
_lib.fw_space_query_rect.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_space_query_rect.restype = ctypes.c_int32
def fw_space_query_rect(space, x, y, w, h): return _lib.fw_space_query_rect(space, x, y, w, h)
_lib.fw_space_result.argtypes = [ctypes.c_int32]
_lib.fw_space_result.restype = ctypes.c_int32
def fw_space_result(index): return _lib.fw_space_result(index)
_lib.fw_space_nearest.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_int32]
_lib.fw_space_nearest.restype = ctypes.c_int32
def fw_space_nearest(space, x, y, max_distance, except_id): return _lib.fw_space_nearest(space, x, y, max_distance, except_id)
# fw_jobs.h
_lib.fw_path_request.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32, ctypes.c_int32, ctypes.c_int32, ctypes.c_char_p, ctypes.c_int32]
_lib.fw_path_request.restype = ctypes.c_uint32
def fw_path_request(grid, fc, fr, tc, tr, walkable, diagonal): return _lib.fw_path_request(grid, fc, fr, tc, tr, _s(walkable), diagonal)
_lib.fw_job_done.argtypes = [ctypes.c_uint32]
_lib.fw_job_done.restype = ctypes.c_int32
def fw_job_done(job): return _lib.fw_job_done(job)
_lib.fw_job_wait.argtypes = [ctypes.c_uint32]
_lib.fw_job_wait.restype = None
def fw_job_wait(job): return _lib.fw_job_wait(job)
_lib.fw_job_path_length.argtypes = [ctypes.c_uint32]
_lib.fw_job_path_length.restype = ctypes.c_int32
def fw_job_path_length(job): return _lib.fw_job_path_length(job)
_lib.fw_job_path_col.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_job_path_col.restype = ctypes.c_int32
def fw_job_path_col(job, step): return _lib.fw_job_path_col(job, step)
_lib.fw_job_path_row.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_job_path_row.restype = ctypes.c_int32
def fw_job_path_row(job, step): return _lib.fw_job_path_row(job, step)
_lib.fw_job_path_cost.argtypes = [ctypes.c_uint32]
_lib.fw_job_path_cost.restype = ctypes.c_float
def fw_job_path_cost(job): return _lib.fw_job_path_cost(job)
_lib.fw_job_free.argtypes = [ctypes.c_uint32]
_lib.fw_job_free.restype = None
def fw_job_free(job): return _lib.fw_job_free(job)
_lib.fw_jobs_pending.argtypes = []
_lib.fw_jobs_pending.restype = ctypes.c_int32
def fw_jobs_pending(): return _lib.fw_jobs_pending()
_lib.fw_jobs_wait_all.argtypes = []
_lib.fw_jobs_wait_all.restype = None
def fw_jobs_wait_all(): return _lib.fw_jobs_wait_all()
_lib.fw_jobs_set_threads.argtypes = [ctypes.c_int32]
_lib.fw_jobs_set_threads.restype = None
def fw_jobs_set_threads(count): return _lib.fw_jobs_set_threads(count)
_lib.fw_jobs_threads.argtypes = []
_lib.fw_jobs_threads.restype = ctypes.c_int32
def fw_jobs_threads(): return _lib.fw_jobs_threads()
# fw_access.h
_lib.fw_access_set_colorblind.argtypes = [ctypes.c_int32, ctypes.c_float]
_lib.fw_access_set_colorblind.restype = None
def fw_access_set_colorblind(type, strength): return _lib.fw_access_set_colorblind(type, strength)
_lib.fw_access_simulate_colorblind.argtypes = [ctypes.c_int32]
_lib.fw_access_simulate_colorblind.restype = None
def fw_access_simulate_colorblind(type): return _lib.fw_access_simulate_colorblind(type)
_lib.fw_access_colorblind.argtypes = []
_lib.fw_access_colorblind.restype = ctypes.c_int32
def fw_access_colorblind(): return _lib.fw_access_colorblind()
_lib.fw_access_simulating.argtypes = []
_lib.fw_access_simulating.restype = ctypes.c_int32
def fw_access_simulating(): return _lib.fw_access_simulating()
_lib.fw_access_set_text_scale.argtypes = [ctypes.c_float]
_lib.fw_access_set_text_scale.restype = None
def fw_access_set_text_scale(scale): return _lib.fw_access_set_text_scale(scale)
_lib.fw_access_text_scale.argtypes = []
_lib.fw_access_text_scale.restype = ctypes.c_float
def fw_access_text_scale(): return _lib.fw_access_text_scale()
_lib.fw_access_set_shake.argtypes = [ctypes.c_float]
_lib.fw_access_set_shake.restype = None
def fw_access_set_shake(amount): return _lib.fw_access_set_shake(amount)
_lib.fw_access_shake.argtypes = []
_lib.fw_access_shake.restype = ctypes.c_float
def fw_access_shake(): return _lib.fw_access_shake()
_lib.fw_access_set_flashes.argtypes = [ctypes.c_float]
_lib.fw_access_set_flashes.restype = None
def fw_access_set_flashes(amount): return _lib.fw_access_set_flashes(amount)
_lib.fw_access_flashes.argtypes = []
_lib.fw_access_flashes.restype = ctypes.c_float
def fw_access_flashes(): return _lib.fw_access_flashes()
_lib.fw_access_reset.argtypes = []
_lib.fw_access_reset.restype = None
def fw_access_reset(): return _lib.fw_access_reset()
# fw_subtitles.h
_lib.fw_subtitle_show.argtypes = [ctypes.c_char_p, ctypes.c_char_p, ctypes.c_float]
_lib.fw_subtitle_show.restype = None
def fw_subtitle_show(speaker, text, seconds): return _lib.fw_subtitle_show(_s(speaker), _s(text), seconds)
_lib.fw_subtitle_clear.argtypes = []
_lib.fw_subtitle_clear.restype = None
def fw_subtitle_clear(): return _lib.fw_subtitle_clear()
_lib.fw_subtitles_set_enabled.argtypes = [ctypes.c_int32]
_lib.fw_subtitles_set_enabled.restype = None
def fw_subtitles_set_enabled(on): return _lib.fw_subtitles_set_enabled(on)
_lib.fw_subtitles_enabled.argtypes = []
_lib.fw_subtitles_enabled.restype = ctypes.c_int32
def fw_subtitles_enabled(): return _lib.fw_subtitles_enabled()
_lib.fw_sound_set_caption.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_sound_set_caption.restype = None
def fw_sound_set_caption(sound, text): return _lib.fw_sound_set_caption(sound, _s(text))
_lib.fw_subtitles_set_captions.argtypes = [ctypes.c_int32]
_lib.fw_subtitles_set_captions.restype = None
def fw_subtitles_set_captions(on): return _lib.fw_subtitles_set_captions(on)
_lib.fw_subtitles_captions.argtypes = []
_lib.fw_subtitles_captions.restype = ctypes.c_int32
def fw_subtitles_captions(): return _lib.fw_subtitles_captions()
_lib.fw_subtitles_set_font.argtypes = [ctypes.c_uint32]
_lib.fw_subtitles_set_font.restype = None
def fw_subtitles_set_font(font): return _lib.fw_subtitles_set_font(font)
_lib.fw_subtitles_set_colors.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_uint32]
_lib.fw_subtitles_set_colors.restype = None
def fw_subtitles_set_colors(text, speaker, background): return _lib.fw_subtitles_set_colors(text, speaker, background)
_lib.fw_subtitles_set_margin.argtypes = [ctypes.c_float]
_lib.fw_subtitles_set_margin.restype = None
def fw_subtitles_set_margin(bottom): return _lib.fw_subtitles_set_margin(bottom)
_lib.fw_subtitles_draw.argtypes = []
_lib.fw_subtitles_draw.restype = None
def fw_subtitles_draw(): return _lib.fw_subtitles_draw()
_lib.fw_subtitles_count.argtypes = []
_lib.fw_subtitles_count.restype = ctypes.c_int32
def fw_subtitles_count(): return _lib.fw_subtitles_count()
_lib.fw_subtitles_line.argtypes = [ctypes.c_int32]
_lib.fw_subtitles_line.restype = ctypes.c_char_p
def fw_subtitles_line(index): return (_lib.fw_subtitles_line(index) or b'').decode('utf-8')
# fw_score.h
_lib.fw_score_add_layer.argtypes = [ctypes.c_char_p, ctypes.c_char_p]
_lib.fw_score_add_layer.restype = ctypes.c_int32
def fw_score_add_layer(name, path): return _lib.fw_score_add_layer(_s(name), _s(path))
_lib.fw_score_add_sound.argtypes = [ctypes.c_char_p, ctypes.c_uint32]
_lib.fw_score_add_sound.restype = ctypes.c_int32
def fw_score_add_sound(name, sound): return _lib.fw_score_add_sound(_s(name), sound)
_lib.fw_score_clear.argtypes = []
_lib.fw_score_clear.restype = None
def fw_score_clear(): return _lib.fw_score_clear()
_lib.fw_score_layer_count.argtypes = []
_lib.fw_score_layer_count.restype = ctypes.c_int32
def fw_score_layer_count(): return _lib.fw_score_layer_count()
_lib.fw_score_play.argtypes = [ctypes.c_float]
_lib.fw_score_play.restype = None
def fw_score_play(fade_in_seconds): return _lib.fw_score_play(fade_in_seconds)
_lib.fw_score_stop.argtypes = [ctypes.c_float]
_lib.fw_score_stop.restype = None
def fw_score_stop(fade_out_seconds): return _lib.fw_score_stop(fade_out_seconds)
_lib.fw_score_pause.argtypes = [ctypes.c_int32]
_lib.fw_score_pause.restype = None
def fw_score_pause(paused): return _lib.fw_score_pause(paused)
_lib.fw_score_playing.argtypes = []
_lib.fw_score_playing.restype = ctypes.c_int32
def fw_score_playing(): return _lib.fw_score_playing()
_lib.fw_score_set_layer.argtypes = [ctypes.c_char_p, ctypes.c_float, ctypes.c_float]
_lib.fw_score_set_layer.restype = None
def fw_score_set_layer(name, volume, seconds): return _lib.fw_score_set_layer(_s(name), volume, seconds)
_lib.fw_score_set_layer_on_bar.argtypes = [ctypes.c_char_p, ctypes.c_float, ctypes.c_float]
_lib.fw_score_set_layer_on_bar.restype = None
def fw_score_set_layer_on_bar(name, volume, seconds): return _lib.fw_score_set_layer_on_bar(_s(name), volume, seconds)
_lib.fw_score_layer.argtypes = [ctypes.c_char_p]
_lib.fw_score_layer.restype = ctypes.c_float
def fw_score_layer(name): return _lib.fw_score_layer(_s(name))
_lib.fw_score_layer_range.argtypes = [ctypes.c_char_p, ctypes.c_float, ctypes.c_float]
_lib.fw_score_layer_range.restype = None
def fw_score_layer_range(name, from_, to): return _lib.fw_score_layer_range(_s(name), from_, to)
_lib.fw_score_set_intensity.argtypes = [ctypes.c_float, ctypes.c_float]
_lib.fw_score_set_intensity.restype = None
def fw_score_set_intensity(intensity, seconds): return _lib.fw_score_set_intensity(intensity, seconds)
_lib.fw_score_intensity.argtypes = []
_lib.fw_score_intensity.restype = ctypes.c_float
def fw_score_intensity(): return _lib.fw_score_intensity()
_lib.fw_score_set_tempo.argtypes = [ctypes.c_float, ctypes.c_int32]
_lib.fw_score_set_tempo.restype = None
def fw_score_set_tempo(bpm, beats_per_bar): return _lib.fw_score_set_tempo(bpm, beats_per_bar)
_lib.fw_score_position.argtypes = []
_lib.fw_score_position.restype = ctypes.c_double
def fw_score_position(): return _lib.fw_score_position()
_lib.fw_score_on_beat.argtypes = []
_lib.fw_score_on_beat.restype = ctypes.c_int32
def fw_score_on_beat(): return _lib.fw_score_on_beat()
_lib.fw_score_on_bar.argtypes = []
_lib.fw_score_on_bar.restype = ctypes.c_int32
def fw_score_on_bar(): return _lib.fw_score_on_bar()
_lib.fw_score_beat_in_bar.argtypes = []
_lib.fw_score_beat_in_bar.restype = ctypes.c_int32
def fw_score_beat_in_bar(): return _lib.fw_score_beat_in_bar()
_lib.fw_score_beats.argtypes = []
_lib.fw_score_beats.restype = ctypes.c_int64
def fw_score_beats(): return _lib.fw_score_beats()
_lib.fw_score_stinger.argtypes = [ctypes.c_uint32]
_lib.fw_score_stinger.restype = None
def fw_score_stinger(sound): return _lib.fw_score_stinger(sound)
# fw_rollback.h
_lib.fw_rollback_start.argtypes = [ctypes.c_int32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_rollback_start.restype = ctypes.c_int32
def fw_rollback_start(players, input_delay, state_size): return _lib.fw_rollback_start(players, input_delay, state_size)
_lib.fw_rollback_stop.argtypes = []
_lib.fw_rollback_stop.restype = None
def fw_rollback_stop(): return _lib.fw_rollback_stop()
_lib.fw_rollback_running.argtypes = []
_lib.fw_rollback_running.restype = ctypes.c_int32
def fw_rollback_running(): return _lib.fw_rollback_running()
_lib.fw_rollback_players.argtypes = []
_lib.fw_rollback_players.restype = ctypes.c_int32
def fw_rollback_players(): return _lib.fw_rollback_players()
_lib.fw_rollback_me.argtypes = []
_lib.fw_rollback_me.restype = ctypes.c_int32
def fw_rollback_me(): return _lib.fw_rollback_me()
_lib.fw_rollback_set_rate.argtypes = [ctypes.c_int32]
_lib.fw_rollback_set_rate.restype = None
def fw_rollback_set_rate(fps): return _lib.fw_rollback_set_rate(fps)
_lib.fw_rollback_set_lag.argtypes = [ctypes.c_int32, ctypes.c_int32]
_lib.fw_rollback_set_lag.restype = None
def fw_rollback_set_lag(player, frames): return _lib.fw_rollback_set_lag(player, frames)
_lib.fw_rollback_set_input.argtypes = [ctypes.c_int32, ctypes.c_int32]
_lib.fw_rollback_set_input.restype = None
def fw_rollback_set_input(player, buttons): return _lib.fw_rollback_set_input(player, buttons)
_lib.fw_rollback_next_frame.argtypes = []
_lib.fw_rollback_next_frame.restype = ctypes.c_int32
def fw_rollback_next_frame(): return _lib.fw_rollback_next_frame()
_lib.fw_rollback_frame.argtypes = []
_lib.fw_rollback_frame.restype = ctypes.c_int32
def fw_rollback_frame(): return _lib.fw_rollback_frame()
_lib.fw_rollback_input.argtypes = [ctypes.c_int32]
_lib.fw_rollback_input.restype = ctypes.c_int32
def fw_rollback_input(player): return _lib.fw_rollback_input(player)
_lib.fw_rollback_input_guessed.argtypes = [ctypes.c_int32]
_lib.fw_rollback_input_guessed.restype = ctypes.c_int32
def fw_rollback_input_guessed(player): return _lib.fw_rollback_input_guessed(player)
_lib.fw_rollback_resimulating.argtypes = []
_lib.fw_rollback_resimulating.restype = ctypes.c_int32
def fw_rollback_resimulating(): return _lib.fw_rollback_resimulating()
_lib.fw_rollback_set.argtypes = [ctypes.c_int32, ctypes.c_int32]
_lib.fw_rollback_set.restype = None
def fw_rollback_set(index, value): return _lib.fw_rollback_set(index, value)
_lib.fw_rollback_get.argtypes = [ctypes.c_int32]
_lib.fw_rollback_get.restype = ctypes.c_int32
def fw_rollback_get(index): return _lib.fw_rollback_get(index)
_lib.fw_rollback_random.argtypes = [ctypes.c_int32]
_lib.fw_rollback_random.restype = ctypes.c_int32
def fw_rollback_random(max): return _lib.fw_rollback_random(max)
_lib.fw_rollback_rollbacks.argtypes = []
_lib.fw_rollback_rollbacks.restype = ctypes.c_int32
def fw_rollback_rollbacks(): return _lib.fw_rollback_rollbacks()
_lib.fw_rollback_last_depth.argtypes = []
_lib.fw_rollback_last_depth.restype = ctypes.c_int32
def fw_rollback_last_depth(): return _lib.fw_rollback_last_depth()
_lib.fw_rollback_confirmed_frame.argtypes = []
_lib.fw_rollback_confirmed_frame.restype = ctypes.c_int32
def fw_rollback_confirmed_frame(): return _lib.fw_rollback_confirmed_frame()
_lib.fw_rollback_waiting.argtypes = []
_lib.fw_rollback_waiting.restype = ctypes.c_int32
def fw_rollback_waiting(): return _lib.fw_rollback_waiting()
_lib.fw_rollback_desync_frame.argtypes = []
_lib.fw_rollback_desync_frame.restype = ctypes.c_int32
def fw_rollback_desync_frame(): return _lib.fw_rollback_desync_frame()
_lib.fw_rollback_player_left.argtypes = [ctypes.c_int32]
_lib.fw_rollback_player_left.restype = ctypes.c_int32
def fw_rollback_player_left(player): return _lib.fw_rollback_player_left(player)
# fw_prompt.h
_lib.fw_input_device.argtypes = []
_lib.fw_input_device.restype = ctypes.c_int32
def fw_input_device(): return _lib.fw_input_device()
_lib.fw_input_device_changed.argtypes = []
_lib.fw_input_device_changed.restype = ctypes.c_int32
def fw_input_device_changed(): return _lib.fw_input_device_changed()
_lib.fw_input_last_pad.argtypes = []
_lib.fw_input_last_pad.restype = ctypes.c_int32
def fw_input_last_pad(): return _lib.fw_input_last_pad()
_lib.fw_pad_style.argtypes = [ctypes.c_int32]
_lib.fw_pad_style.restype = ctypes.c_int32
def fw_pad_style(pad): return _lib.fw_pad_style(pad)
_lib.fw_prompt_set_device.argtypes = [ctypes.c_int32]
_lib.fw_prompt_set_device.restype = None
def fw_prompt_set_device(device): return _lib.fw_prompt_set_device(device)
_lib.fw_prompt_set_pad_style.argtypes = [ctypes.c_int32]
_lib.fw_prompt_set_pad_style.restype = None
def fw_prompt_set_pad_style(style): return _lib.fw_prompt_set_pad_style(style)
_lib.fw_prompt_device.argtypes = []
_lib.fw_prompt_device.restype = ctypes.c_int32
def fw_prompt_device(): return _lib.fw_prompt_device()
_lib.fw_prompt_pad_style.argtypes = []
_lib.fw_prompt_pad_style.restype = ctypes.c_int32
def fw_prompt_pad_style(): return _lib.fw_prompt_pad_style()
_lib.fw_prompt_set_font.argtypes = [ctypes.c_uint32]
_lib.fw_prompt_set_font.restype = None
def fw_prompt_set_font(font): return _lib.fw_prompt_set_font(font)
_lib.fw_prompt_label.argtypes = [ctypes.c_char_p]
_lib.fw_prompt_label.restype = ctypes.c_char_p
def fw_prompt_label(action): return (_lib.fw_prompt_label(_s(action)) or b'').decode('utf-8')
_lib.fw_prompt_draw.argtypes = [ctypes.c_char_p, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_prompt_draw.restype = ctypes.c_float
def fw_prompt_draw(action, x, y, size): return _lib.fw_prompt_draw(_s(action), x, y, size)
_lib.fw_prompt_draw_key.argtypes = [ctypes.c_int32, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_prompt_draw_key.restype = ctypes.c_float
def fw_prompt_draw_key(key, x, y, size): return _lib.fw_prompt_draw_key(key, x, y, size)
_lib.fw_prompt_draw_pad_button.argtypes = [ctypes.c_int32, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_prompt_draw_pad_button.restype = ctypes.c_float
def fw_prompt_draw_pad_button(button, x, y, size): return _lib.fw_prompt_draw_pad_button(button, x, y, size)
_lib.fw_prompt_text.argtypes = [ctypes.c_char_p, ctypes.c_float, ctypes.c_float, ctypes.c_uint32]
_lib.fw_prompt_text.restype = ctypes.c_float
def fw_prompt_text(text, x, y, color): return _lib.fw_prompt_text(_s(text), x, y, color)
_lib.fw_prompt_text_width.argtypes = [ctypes.c_char_p]
_lib.fw_prompt_text_width.restype = ctypes.c_float
def fw_prompt_text_width(text): return _lib.fw_prompt_text_width(_s(text))
# fw_speech.h
_lib.fw_speech_available.argtypes = []
_lib.fw_speech_available.restype = ctypes.c_int32
def fw_speech_available(): return _lib.fw_speech_available()
_lib.fw_speech_set_enabled.argtypes = [ctypes.c_int32]
_lib.fw_speech_set_enabled.restype = None
def fw_speech_set_enabled(enabled): return _lib.fw_speech_set_enabled(enabled)
_lib.fw_speech_enabled.argtypes = []
_lib.fw_speech_enabled.restype = ctypes.c_int32
def fw_speech_enabled(): return _lib.fw_speech_enabled()
_lib.fw_speech_set_auto.argtypes = [ctypes.c_int32]
_lib.fw_speech_set_auto.restype = None
def fw_speech_set_auto(what): return _lib.fw_speech_set_auto(what)
_lib.fw_speech_auto.argtypes = []
_lib.fw_speech_auto.restype = ctypes.c_int32
def fw_speech_auto(): return _lib.fw_speech_auto()
_lib.fw_speech_say.argtypes = [ctypes.c_char_p]
_lib.fw_speech_say.restype = None
def fw_speech_say(text): return _lib.fw_speech_say(_s(text))
_lib.fw_speech_say_now.argtypes = [ctypes.c_char_p]
_lib.fw_speech_say_now.restype = None
def fw_speech_say_now(text): return _lib.fw_speech_say_now(_s(text))
_lib.fw_speech_stop.argtypes = []
_lib.fw_speech_stop.restype = None
def fw_speech_stop(): return _lib.fw_speech_stop()
_lib.fw_speech_speaking.argtypes = []
_lib.fw_speech_speaking.restype = ctypes.c_int32
def fw_speech_speaking(): return _lib.fw_speech_speaking()
_lib.fw_speech_last.argtypes = []
_lib.fw_speech_last.restype = ctypes.c_char_p
def fw_speech_last(): return (_lib.fw_speech_last() or b'').decode('utf-8')
_lib.fw_speech_set_rate.argtypes = [ctypes.c_int32]
_lib.fw_speech_set_rate.restype = None
def fw_speech_set_rate(rate): return _lib.fw_speech_set_rate(rate)
_lib.fw_speech_set_volume.argtypes = [ctypes.c_float]
_lib.fw_speech_set_volume.restype = None
def fw_speech_set_volume(volume): return _lib.fw_speech_set_volume(volume)
_lib.fw_speech_voice_count.argtypes = []
_lib.fw_speech_voice_count.restype = ctypes.c_int32
def fw_speech_voice_count(): return _lib.fw_speech_voice_count()
_lib.fw_speech_voice_name.argtypes = [ctypes.c_int32]
_lib.fw_speech_voice_name.restype = ctypes.c_char_p
def fw_speech_voice_name(index): return (_lib.fw_speech_voice_name(index) or b'').decode('utf-8')
_lib.fw_speech_voice_language.argtypes = [ctypes.c_int32]
_lib.fw_speech_voice_language.restype = ctypes.c_char_p
def fw_speech_voice_language(index): return (_lib.fw_speech_voice_language(index) or b'').decode('utf-8')
_lib.fw_speech_set_voice.argtypes = [ctypes.c_int32]
_lib.fw_speech_set_voice.restype = ctypes.c_int32
def fw_speech_set_voice(index): return _lib.fw_speech_set_voice(index)
_lib.fw_speech_set_language.argtypes = [ctypes.c_char_p]
_lib.fw_speech_set_language.restype = ctypes.c_int32
def fw_speech_set_language(code): return _lib.fw_speech_set_language(_s(code))
_lib.fw_speech_voice.argtypes = []
_lib.fw_speech_voice.restype = ctypes.c_int32
def fw_speech_voice(): return _lib.fw_speech_voice()
# fw_blackbox.h
_lib.fw_blackbox_start.argtypes = []
_lib.fw_blackbox_start.restype = ctypes.c_int32
def fw_blackbox_start(): return _lib.fw_blackbox_start()
_lib.fw_blackbox_stop.argtypes = []
_lib.fw_blackbox_stop.restype = None
def fw_blackbox_stop(): return _lib.fw_blackbox_stop()
_lib.fw_blackbox_running.argtypes = []
_lib.fw_blackbox_running.restype = ctypes.c_int32
def fw_blackbox_running(): return _lib.fw_blackbox_running()
_lib.fw_blackbox_set_folder.argtypes = [ctypes.c_char_p]
_lib.fw_blackbox_set_folder.restype = None
def fw_blackbox_set_folder(folder): return _lib.fw_blackbox_set_folder(_s(folder))
_lib.fw_blackbox_folder.argtypes = []
_lib.fw_blackbox_folder.restype = ctypes.c_char_p
def fw_blackbox_folder(): return (_lib.fw_blackbox_folder() or b'').decode('utf-8')
_lib.fw_blackbox_set_hang_seconds.argtypes = [ctypes.c_float]
_lib.fw_blackbox_set_hang_seconds.restype = None
def fw_blackbox_set_hang_seconds(seconds): return _lib.fw_blackbox_set_hang_seconds(seconds)
_lib.fw_blackbox_note.argtypes = [ctypes.c_char_p, ctypes.c_char_p]
_lib.fw_blackbox_note.restype = None
def fw_blackbox_note(key, value): return _lib.fw_blackbox_note(_s(key), _s(value))
_lib.fw_blackbox_report.argtypes = [ctypes.c_char_p]
_lib.fw_blackbox_report.restype = ctypes.c_int32
def fw_blackbox_report(reason): return _lib.fw_blackbox_report(_s(reason))
_lib.fw_blackbox_pending.argtypes = []
_lib.fw_blackbox_pending.restype = ctypes.c_int32
def fw_blackbox_pending(): return _lib.fw_blackbox_pending()
_lib.fw_blackbox_pending_text.argtypes = []
_lib.fw_blackbox_pending_text.restype = ctypes.c_char_p
def fw_blackbox_pending_text(): return (_lib.fw_blackbox_pending_text() or b'').decode('utf-8')
_lib.fw_blackbox_dismiss.argtypes = []
_lib.fw_blackbox_dismiss.restype = None
def fw_blackbox_dismiss(): return _lib.fw_blackbox_dismiss()
# fw_console.h
_lib.fw_console_set_key.argtypes = [ctypes.c_int32]
_lib.fw_console_set_key.restype = None
def fw_console_set_key(key): return _lib.fw_console_set_key(key)
_lib.fw_console_set_open.argtypes = [ctypes.c_int32]
_lib.fw_console_set_open.restype = None
def fw_console_set_open(open): return _lib.fw_console_set_open(open)
_lib.fw_console_is_open.argtypes = []
_lib.fw_console_is_open.restype = ctypes.c_int32
def fw_console_is_open(): return _lib.fw_console_is_open()
_lib.fw_console_print.argtypes = [ctypes.c_char_p]
_lib.fw_console_print.restype = None
def fw_console_print(text): return _lib.fw_console_print(_s(text))
_lib.fw_console_clear.argtypes = []
_lib.fw_console_clear.restype = None
def fw_console_clear(): return _lib.fw_console_clear()
_lib.fw_console_line_count.argtypes = []
_lib.fw_console_line_count.restype = ctypes.c_int32
def fw_console_line_count(): return _lib.fw_console_line_count()
_lib.fw_console_line.argtypes = [ctypes.c_int32]
_lib.fw_console_line.restype = ctypes.c_char_p
def fw_console_line(index): return (_lib.fw_console_line(index) or b'').decode('utf-8')
_lib.fw_console_run.argtypes = [ctypes.c_char_p]
_lib.fw_console_run.restype = None
def fw_console_run(line): return _lib.fw_console_run(_s(line))
_lib.fw_console_add_command.argtypes = [ctypes.c_char_p, ctypes.c_char_p]
_lib.fw_console_add_command.restype = ctypes.c_int32
def fw_console_add_command(name, help): return _lib.fw_console_add_command(_s(name), _s(help))
_lib.fw_console_next.argtypes = []
_lib.fw_console_next.restype = ctypes.c_int32
def fw_console_next(): return _lib.fw_console_next()
_lib.fw_console_command.argtypes = []
_lib.fw_console_command.restype = ctypes.c_char_p
def fw_console_command(): return (_lib.fw_console_command() or b'').decode('utf-8')
_lib.fw_console_arg_count.argtypes = []
_lib.fw_console_arg_count.restype = ctypes.c_int32
def fw_console_arg_count(): return _lib.fw_console_arg_count()
_lib.fw_console_arg.argtypes = [ctypes.c_int32]
_lib.fw_console_arg.restype = ctypes.c_char_p
def fw_console_arg(index): return (_lib.fw_console_arg(index) or b'').decode('utf-8')
_lib.fw_console_arg_number.argtypes = [ctypes.c_int32, ctypes.c_float]
_lib.fw_console_arg_number.restype = ctypes.c_float
def fw_console_arg_number(index, fallback): return _lib.fw_console_arg_number(index, fallback)
_lib.fw_cvar_add.argtypes = [ctypes.c_char_p, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_char_p]
_lib.fw_cvar_add.restype = ctypes.c_int32
def fw_cvar_add(name, value, min, max, help): return _lib.fw_cvar_add(_s(name), value, min, max, _s(help))
_lib.fw_cvar_add_text.argtypes = [ctypes.c_char_p, ctypes.c_char_p, ctypes.c_char_p]
_lib.fw_cvar_add_text.restype = ctypes.c_int32
def fw_cvar_add_text(name, value, help): return _lib.fw_cvar_add_text(_s(name), _s(value), _s(help))
_lib.fw_cvar_get.argtypes = [ctypes.c_char_p]
_lib.fw_cvar_get.restype = ctypes.c_float
def fw_cvar_get(name): return _lib.fw_cvar_get(_s(name))
_lib.fw_cvar_get_text.argtypes = [ctypes.c_char_p]
_lib.fw_cvar_get_text.restype = ctypes.c_char_p
def fw_cvar_get_text(name): return (_lib.fw_cvar_get_text(_s(name)) or b'').decode('utf-8')
_lib.fw_cvar_set.argtypes = [ctypes.c_char_p, ctypes.c_float]
_lib.fw_cvar_set.restype = None
def fw_cvar_set(name, value): return _lib.fw_cvar_set(_s(name), value)
_lib.fw_cvar_set_text.argtypes = [ctypes.c_char_p, ctypes.c_char_p]
_lib.fw_cvar_set_text.restype = None
def fw_cvar_set_text(name, value): return _lib.fw_cvar_set_text(_s(name), _s(value))
_lib.fw_cvar_changed.argtypes = [ctypes.c_char_p]
_lib.fw_cvar_changed.restype = ctypes.c_int32
def fw_cvar_changed(name): return _lib.fw_cvar_changed(_s(name))
_lib.fw_cvar_reset.argtypes = [ctypes.c_char_p]
_lib.fw_cvar_reset.restype = None
def fw_cvar_reset(name): return _lib.fw_cvar_reset(_s(name))
_lib.fw_cvar_set_file.argtypes = [ctypes.c_char_p]
_lib.fw_cvar_set_file.restype = ctypes.c_int32
def fw_cvar_set_file(path): return _lib.fw_cvar_set_file(_s(path))
# fw_rewind.h
_lib.fw_rewind_start.argtypes = [ctypes.c_float, ctypes.c_int32]
_lib.fw_rewind_start.restype = ctypes.c_int32
def fw_rewind_start(seconds, values): return _lib.fw_rewind_start(seconds, values)
_lib.fw_rewind_stop.argtypes = []
_lib.fw_rewind_stop.restype = None
def fw_rewind_stop(): return _lib.fw_rewind_stop()
_lib.fw_rewind_running.argtypes = []
_lib.fw_rewind_running.restype = ctypes.c_int32
def fw_rewind_running(): return _lib.fw_rewind_running()
_lib.fw_rewind_clear.argtypes = []
_lib.fw_rewind_clear.restype = None
def fw_rewind_clear(): return _lib.fw_rewind_clear()
_lib.fw_rewind_set.argtypes = [ctypes.c_int32, ctypes.c_double]
_lib.fw_rewind_set.restype = None
def fw_rewind_set(index, value): return _lib.fw_rewind_set(index, value)
_lib.fw_rewind_get.argtypes = [ctypes.c_int32]
_lib.fw_rewind_get.restype = ctypes.c_double
def fw_rewind_get(index): return _lib.fw_rewind_get(index)
_lib.fw_rewind_record.argtypes = []
_lib.fw_rewind_record.restype = None
def fw_rewind_record(): return _lib.fw_rewind_record()
_lib.fw_rewind_back.argtypes = [ctypes.c_int32]
_lib.fw_rewind_back.restype = ctypes.c_int32
def fw_rewind_back(frames): return _lib.fw_rewind_back(frames)
_lib.fw_rewind_forward.argtypes = [ctypes.c_int32]
_lib.fw_rewind_forward.restype = ctypes.c_int32
def fw_rewind_forward(frames): return _lib.fw_rewind_forward(frames)
_lib.fw_rewind_at_end.argtypes = []
_lib.fw_rewind_at_end.restype = ctypes.c_int32
def fw_rewind_at_end(): return _lib.fw_rewind_at_end()
_lib.fw_rewind_peek.argtypes = [ctypes.c_int32, ctypes.c_int32]
_lib.fw_rewind_peek.restype = ctypes.c_double
def fw_rewind_peek(frames_ago, index): return _lib.fw_rewind_peek(frames_ago, index)
_lib.fw_rewind_count.argtypes = []
_lib.fw_rewind_count.restype = ctypes.c_int32
def fw_rewind_count(): return _lib.fw_rewind_count()
_lib.fw_rewind_position.argtypes = []
_lib.fw_rewind_position.restype = ctypes.c_int32
def fw_rewind_position(): return _lib.fw_rewind_position()
_lib.fw_rewind_seconds.argtypes = []
_lib.fw_rewind_seconds.restype = ctypes.c_float
def fw_rewind_seconds(): return _lib.fw_rewind_seconds()
# fw_wake.h
_lib.fw_wake_create.argtypes = [ctypes.c_float, ctypes.c_float]
_lib.fw_wake_create.restype = ctypes.c_uint32
def fw_wake_create(near_distance, far_distance): return _lib.fw_wake_create(near_distance, far_distance)
_lib.fw_wake_free.argtypes = [ctypes.c_uint32]
_lib.fw_wake_free.restype = None
def fw_wake_free(wake): return _lib.fw_wake_free(wake)
_lib.fw_wake_set_distances.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_wake_set_distances.restype = None
def fw_wake_set_distances(wake, near_distance, far_distance): return _lib.fw_wake_set_distances(wake, near_distance, far_distance)
_lib.fw_wake_set_interval.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_wake_set_interval.restype = None
def fw_wake_set_interval(wake, frames): return _lib.fw_wake_set_interval(wake, frames)
_lib.fw_wake_set.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_float, ctypes.c_float]
_lib.fw_wake_set.restype = None
def fw_wake_set(wake, id, x, y): return _lib.fw_wake_set(wake, id, x, y)
_lib.fw_wake_remove.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_wake_remove.restype = None
def fw_wake_remove(wake, id): return _lib.fw_wake_remove(wake, id)
_lib.fw_wake_clear.argtypes = [ctypes.c_uint32]
_lib.fw_wake_clear.restype = None
def fw_wake_clear(wake): return _lib.fw_wake_clear(wake)
_lib.fw_wake_set_always.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_wake_set_always.restype = None
def fw_wake_set_always(wake, id, always): return _lib.fw_wake_set_always(wake, id, always)
_lib.fw_wake_alert.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_float]
_lib.fw_wake_alert.restype = None
def fw_wake_alert(wake, id, seconds): return _lib.fw_wake_alert(wake, id, seconds)
_lib.fw_wake_add_focus.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_wake_add_focus.restype = None
def fw_wake_add_focus(wake, x, y): return _lib.fw_wake_add_focus(wake, x, y)
_lib.fw_wake_update.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float, ctypes.c_float]
_lib.fw_wake_update.restype = None
def fw_wake_update(wake, x, y, dt): return _lib.fw_wake_update(wake, x, y, dt)
_lib.fw_wake_thinks.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_wake_thinks.restype = ctypes.c_int32
def fw_wake_thinks(wake, id): return _lib.fw_wake_thinks(wake, id)
_lib.fw_wake_dt.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_wake_dt.restype = ctypes.c_float
def fw_wake_dt(wake, id): return _lib.fw_wake_dt(wake, id)
_lib.fw_wake_level.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_wake_level.restype = ctypes.c_int32
def fw_wake_level(wake, id): return _lib.fw_wake_level(wake, id)
_lib.fw_wake_changed.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_wake_changed.restype = ctypes.c_int32
def fw_wake_changed(wake, id): return _lib.fw_wake_changed(wake, id)
_lib.fw_wake_count.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_wake_count.restype = ctypes.c_int32
def fw_wake_count(wake, level): return _lib.fw_wake_count(wake, level)
_lib.fw_wake_draw_debug.argtypes = [ctypes.c_uint32]
_lib.fw_wake_draw_debug.restype = None
def fw_wake_draw_debug(wake): return _lib.fw_wake_draw_debug(wake)
# fw_stance.h
_lib.fw_stance_create.argtypes = []
_lib.fw_stance_create.restype = ctypes.c_uint32
def fw_stance_create(): return _lib.fw_stance_create()
_lib.fw_stance_free.argtypes = [ctypes.c_uint32]
_lib.fw_stance_free.restype = None
def fw_stance_free(rules): return _lib.fw_stance_free(rules)
_lib.fw_stance_set_terrain.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_int32]
_lib.fw_stance_set_terrain.restype = None
def fw_stance_set_terrain(rules, chars, stance): return _lib.fw_stance_set_terrain(rules, _s(chars), stance)
_lib.fw_stance_terrain.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_stance_terrain.restype = ctypes.c_int32
def fw_stance_terrain(rules, cell): return _lib.fw_stance_terrain(rules, cell)
_lib.fw_stance_set_ease.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_float]
_lib.fw_stance_set_ease.restype = None
def fw_stance_set_ease(rules, chars, ease): return _lib.fw_stance_set_ease(rules, _s(chars), ease)
_lib.fw_stance_ease.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_stance_ease.restype = ctypes.c_float
def fw_stance_ease(rules, cell): return _lib.fw_stance_ease(rules, cell)
_lib.fw_stance_ease_at.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_stance_ease_at.restype = ctypes.c_float
def fw_stance_ease_at(rules, grid, col, row): return _lib.fw_stance_ease_at(rules, grid, col, row)
_lib.fw_stance_set_cover.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_stance_set_cover.restype = None
def fw_stance_set_cover(rules, chars): return _lib.fw_stance_set_cover(rules, _s(chars))
_lib.fw_stance_set_speed.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_float]
_lib.fw_stance_set_speed.restype = None
def fw_stance_set_speed(rules, stance, multiplier): return _lib.fw_stance_set_speed(rules, stance, multiplier)
_lib.fw_stance_set_stamina.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_float]
_lib.fw_stance_set_stamina.restype = None
def fw_stance_set_stamina(rules, stance, per_second): return _lib.fw_stance_set_stamina(rules, stance, per_second)
_lib.fw_stance_set_allowed.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_stance_set_allowed.restype = None
def fw_stance_set_allowed(rules, stance, can): return _lib.fw_stance_set_allowed(rules, stance, can)
_lib.fw_stance_speed.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_stance_speed.restype = ctypes.c_float
def fw_stance_speed(rules, stance): return _lib.fw_stance_speed(rules, stance)
_lib.fw_stance_stamina.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_stance_stamina.restype = ctypes.c_float
def fw_stance_stamina(rules, stance): return _lib.fw_stance_stamina(rules, stance)
_lib.fw_stance_allowed.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_stance_allowed.restype = ctypes.c_int32
def fw_stance_allowed(rules, stance): return _lib.fw_stance_allowed(rules, stance)
_lib.fw_stance_allows.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_stance_allows.restype = ctypes.c_int32
def fw_stance_allows(rules, stance, can): return _lib.fw_stance_allows(rules, stance, can)
_lib.fw_stance_set_max_load.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_float, ctypes.c_float]
_lib.fw_stance_set_max_load.restype = None
def fw_stance_set_max_load(rules, stance, max_load, strain): return _lib.fw_stance_set_max_load(rules, stance, max_load, strain)
_lib.fw_stance_max_load.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_stance_max_load.restype = ctypes.c_float
def fw_stance_max_load(rules, stance): return _lib.fw_stance_max_load(rules, stance)
_lib.fw_stance_set_load_effect.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_float, ctypes.c_float]
_lib.fw_stance_set_load_effect.restype = None
def fw_stance_set_load_effect(rules, stance, slowdown, stamina): return _lib.fw_stance_set_load_effect(rules, stance, slowdown, stamina)
_lib.fw_stance_load_level.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_float, ctypes.c_float]
_lib.fw_stance_load_level.restype = ctypes.c_int32
def fw_stance_load_level(rules, stance, load, ease): return _lib.fw_stance_load_level(rules, stance, load, ease)
_lib.fw_stance_can_carry.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_float, ctypes.c_float]
_lib.fw_stance_can_carry.restype = ctypes.c_int32
def fw_stance_can_carry(rules, stance, load, ease): return _lib.fw_stance_can_carry(rules, stance, load, ease)
_lib.fw_stance_speed_loaded.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_float, ctypes.c_float]
_lib.fw_stance_speed_loaded.restype = ctypes.c_float
def fw_stance_speed_loaded(rules, stance, load, ease): return _lib.fw_stance_speed_loaded(rules, stance, load, ease)
_lib.fw_stance_stamina_loaded.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_float, ctypes.c_float]
_lib.fw_stance_stamina_loaded.restype = ctypes.c_float
def fw_stance_stamina_loaded(rules, stance, load, ease): return _lib.fw_stance_stamina_loaded(rules, stance, load, ease)
_lib.fw_stance_at.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_stance_at.restype = ctypes.c_int32
def fw_stance_at(rules, grid, col, row, crouching): return _lib.fw_stance_at(rules, grid, col, row, crouching)
_lib.fw_stance_covered.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32, ctypes.c_int32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_stance_covered.restype = ctypes.c_int32
def fw_stance_covered(rules, grid, col, row, from_col, from_row, crouching): return _lib.fw_stance_covered(rules, grid, col, row, from_col, from_row, crouching)
# fw_matter.h
_lib.fw_matter_create.argtypes = []
_lib.fw_matter_create.restype = ctypes.c_uint32
def fw_matter_create(): return _lib.fw_matter_create()
_lib.fw_matter_free.argtypes = [ctypes.c_uint32]
_lib.fw_matter_free.restype = None
def fw_matter_free(matter): return _lib.fw_matter_free(matter)
_lib.fw_matter_add_nature.argtypes = [ctypes.c_uint32]
_lib.fw_matter_add_nature.restype = None
def fw_matter_add_nature(matter): return _lib.fw_matter_add_nature(matter)
_lib.fw_matter_load.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_matter_load.restype = ctypes.c_int32
def fw_matter_load(matter, data, path): return _lib.fw_matter_load(matter, data, _s(path))
_lib.fw_matter_clear.argtypes = [ctypes.c_uint32]
_lib.fw_matter_clear.restype = None
def fw_matter_clear(matter): return _lib.fw_matter_clear(matter)
_lib.fw_matter_set_property.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_float]
_lib.fw_matter_set_property.restype = None
def fw_matter_set_property(matter, material, property, value): return _lib.fw_matter_set_property(matter, _s(material), _s(property), value)
_lib.fw_matter_property.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_char_p]
_lib.fw_matter_property.restype = ctypes.c_float
def fw_matter_property(matter, material, property): return _lib.fw_matter_property(matter, _s(material), _s(property))
_lib.fw_matter_add_rule.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_float, ctypes.c_char_p]
_lib.fw_matter_add_rule.restype = None
def fw_matter_add_rule(matter, cause, state, rate, by_property): return _lib.fw_matter_add_rule(matter, _s(cause), _s(state), rate, _s(by_property))
_lib.fw_matter_add_block.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_char_p]
_lib.fw_matter_add_block.restype = None
def fw_matter_add_block(matter, blocker, state): return _lib.fw_matter_add_block(matter, _s(blocker), _s(state))
_lib.fw_matter_add_change.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_float, ctypes.c_char_p]
_lib.fw_matter_add_change.restype = None
def fw_matter_add_change(matter, property, state, factor, by_property): return _lib.fw_matter_add_change(matter, _s(property), _s(state), factor, _s(by_property))
_lib.fw_matter_set_fade.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_float]
_lib.fw_matter_set_fade.restype = None
def fw_matter_set_fade(matter, state, per_second): return _lib.fw_matter_set_fade(matter, _s(state), per_second)
_lib.fw_matter_thing.argtypes = [ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_matter_thing.restype = ctypes.c_int32
def fw_matter_thing(matter, material): return _lib.fw_matter_thing(matter, _s(material))
_lib.fw_matter_remove.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_matter_remove.restype = None
def fw_matter_remove(matter, thing): return _lib.fw_matter_remove(matter, thing)
_lib.fw_matter_material.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_matter_material.restype = ctypes.c_char_p
def fw_matter_material(matter, thing): return (_lib.fw_matter_material(matter, thing) or b'').decode('utf-8')
_lib.fw_matter_expose.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_char_p, ctypes.c_float]
_lib.fw_matter_expose.restype = None
def fw_matter_expose(matter, thing, cause, intensity): return _lib.fw_matter_expose(matter, thing, _s(cause), intensity)
_lib.fw_matter_hit.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_char_p, ctypes.c_float]
_lib.fw_matter_hit.restype = None
def fw_matter_hit(matter, thing, cause, intensity): return _lib.fw_matter_hit(matter, thing, _s(cause), intensity)
_lib.fw_matter_update.argtypes = [ctypes.c_uint32, ctypes.c_float]
_lib.fw_matter_update.restype = None
def fw_matter_update(matter, dt): return _lib.fw_matter_update(matter, dt)
_lib.fw_matter_state.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_char_p]
_lib.fw_matter_state.restype = ctypes.c_float
def fw_matter_state(matter, thing, state): return _lib.fw_matter_state(matter, thing, _s(state))
_lib.fw_matter_set_state.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_char_p, ctypes.c_float]
_lib.fw_matter_set_state.restype = None
def fw_matter_set_state(matter, thing, state, value): return _lib.fw_matter_set_state(matter, thing, _s(state), value)
_lib.fw_matter_rose.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_char_p, ctypes.c_float]
_lib.fw_matter_rose.restype = ctypes.c_int32
def fw_matter_rose(matter, thing, state, level): return _lib.fw_matter_rose(matter, thing, _s(state), level)
_lib.fw_matter_fell.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_char_p, ctypes.c_float]
_lib.fw_matter_fell.restype = ctypes.c_int32
def fw_matter_fell(matter, thing, state, level): return _lib.fw_matter_fell(matter, thing, _s(state), level)
_lib.fw_matter_value.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_char_p]
_lib.fw_matter_value.restype = ctypes.c_float
def fw_matter_value(matter, thing, property): return _lib.fw_matter_value(matter, thing, _s(property))
_lib.fw_matter_expose_all.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_float]
_lib.fw_matter_expose_all.restype = None
def fw_matter_expose_all(matter, cause, intensity): return _lib.fw_matter_expose_all(matter, _s(cause), intensity)
_lib.fw_matter_strike.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32, ctypes.c_float, ctypes.c_int32]
_lib.fw_matter_strike.restype = ctypes.c_float
def fw_matter_strike(matter, target, weapon, force, kind): return _lib.fw_matter_strike(matter, target, weapon, force, kind)
_lib.fw_matter_add_stat_effect.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_float]
_lib.fw_matter_add_stat_effect.restype = None
def fw_matter_add_stat_effect(matter, state, stat, percent): return _lib.fw_matter_add_stat_effect(matter, _s(state), _s(stat), percent)
_lib.fw_matter_apply_stats.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_uint32]
_lib.fw_matter_apply_stats.restype = None
def fw_matter_apply_stats(matter, thing, stats): return _lib.fw_matter_apply_stats(matter, thing, stats)
_lib.fw_matter_set_cell.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_char_p]
_lib.fw_matter_set_cell.restype = None
def fw_matter_set_cell(matter, chars, material): return _lib.fw_matter_set_cell(matter, _s(chars), _s(material))
_lib.fw_matter_attach.argtypes = [ctypes.c_uint32, ctypes.c_uint32]
_lib.fw_matter_attach.restype = None
def fw_matter_attach(matter, grid): return _lib.fw_matter_attach(matter, grid)
_lib.fw_matter_cell.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32]
_lib.fw_matter_cell.restype = ctypes.c_int32
def fw_matter_cell(matter, col, row): return _lib.fw_matter_cell(matter, col, row)
_lib.fw_matter_add_spread.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_float]
_lib.fw_matter_add_spread.restype = None
def fw_matter_add_spread(matter, state, cause, rate): return _lib.fw_matter_add_spread(matter, _s(state), _s(cause), rate)
_lib.fw_matter_set_wind.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_matter_set_wind.restype = None
def fw_matter_set_wind(matter, dx, dy): return _lib.fw_matter_set_wind(matter, dx, dy)
_lib.fw_matter_add_transform.argtypes = [ctypes.c_uint32, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_float, ctypes.c_char_p]
_lib.fw_matter_add_transform.restype = None
def fw_matter_add_transform(matter, material, state, level, to): return _lib.fw_matter_add_transform(matter, _s(material), _s(state), level, _s(to))
_lib.fw_matter_hit_connected.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_int32, ctypes.c_char_p, ctypes.c_float, ctypes.c_char_p, ctypes.c_float, ctypes.c_float]
_lib.fw_matter_hit_connected.restype = ctypes.c_int32
def fw_matter_hit_connected(matter, col, row, cause, intensity, property, min_value, keep): return _lib.fw_matter_hit_connected(matter, col, row, _s(cause), intensity, _s(property), min_value, keep)
# fw_shop.h
_lib.fw_item_set_value.argtypes = [ctypes.c_int32, ctypes.c_int32]
_lib.fw_item_set_value.restype = None
def fw_item_set_value(item, value): return _lib.fw_item_set_value(item, value)
_lib.fw_item_value.argtypes = [ctypes.c_int32]
_lib.fw_item_value.restype = ctypes.c_int32
def fw_item_value(item): return _lib.fw_item_value(item)
_lib.fw_shop_create.argtypes = [ctypes.c_int32, ctypes.c_int32]
_lib.fw_shop_create.restype = ctypes.c_uint32
def fw_shop_create(cols, rows): return _lib.fw_shop_create(cols, rows)
_lib.fw_shop_free.argtypes = [ctypes.c_uint32]
_lib.fw_shop_free.restype = None
def fw_shop_free(shop): return _lib.fw_shop_free(shop)
_lib.fw_shop_stock.argtypes = [ctypes.c_uint32]
_lib.fw_shop_stock.restype = ctypes.c_uint32
def fw_shop_stock(shop): return _lib.fw_shop_stock(shop)
_lib.fw_shop_set_rates.argtypes = [ctypes.c_uint32, ctypes.c_float, ctypes.c_float]
_lib.fw_shop_set_rates.restype = None
def fw_shop_set_rates(shop, sells_at, buys_at): return _lib.fw_shop_set_rates(shop, sells_at, buys_at)
_lib.fw_shop_set_discount.argtypes = [ctypes.c_uint32, ctypes.c_float]
_lib.fw_shop_set_discount.restype = None
def fw_shop_set_discount(shop, discount): return _lib.fw_shop_set_discount(shop, discount)
_lib.fw_shop_set_buys.argtypes = [ctypes.c_uint32, ctypes.c_uint32]
_lib.fw_shop_set_buys.restype = None
def fw_shop_set_buys(shop, kinds): return _lib.fw_shop_set_buys(shop, kinds)
_lib.fw_shop_add.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_shop_add.restype = ctypes.c_int32
def fw_shop_add(shop, item): return _lib.fw_shop_add(shop, item)
_lib.fw_shop_remove.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_shop_remove.restype = ctypes.c_int32
def fw_shop_remove(shop, item): return _lib.fw_shop_remove(shop, item)
_lib.fw_shop_clear.argtypes = [ctypes.c_uint32]
_lib.fw_shop_clear.restype = None
def fw_shop_clear(shop): return _lib.fw_shop_clear(shop)
_lib.fw_shop_price.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_shop_price.restype = ctypes.c_int32
def fw_shop_price(shop, item): return _lib.fw_shop_price(shop, item)
_lib.fw_shop_offer.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_shop_offer.restype = ctypes.c_int32
def fw_shop_offer(shop, item): return _lib.fw_shop_offer(shop, item)
_lib.fw_shop_is_buyback.argtypes = [ctypes.c_uint32, ctypes.c_int32]
_lib.fw_shop_is_buyback.restype = ctypes.c_int32
def fw_shop_is_buyback(shop, item): return _lib.fw_shop_is_buyback(shop, item)
_lib.fw_shop_buy.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_uint32, ctypes.c_int32]
_lib.fw_shop_buy.restype = ctypes.c_int32
def fw_shop_buy(shop, item, to, money): return _lib.fw_shop_buy(shop, item, to, money)
_lib.fw_shop_sell.argtypes = [ctypes.c_uint32, ctypes.c_int32, ctypes.c_uint32, ctypes.c_int32]
_lib.fw_shop_sell.restype = ctypes.c_int32
def fw_shop_sell(shop, item, from_, money): return _lib.fw_shop_sell(shop, item, from_, money)
_lib.fw_shop_to_data.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_shop_to_data.restype = ctypes.c_int32
def fw_shop_to_data(shop, data, path): return _lib.fw_shop_to_data(shop, data, _s(path))
_lib.fw_shop_from_data.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_char_p]
_lib.fw_shop_from_data.restype = ctypes.c_int32
def fw_shop_from_data(shop, data, path): return _lib.fw_shop_from_data(shop, data, _s(path))
# fw_net.h
_lib.fw_net_host.argtypes = [ctypes.c_int32, ctypes.c_int32]
_lib.fw_net_host.restype = ctypes.c_int32
def fw_net_host(port, max_peers): return _lib.fw_net_host(port, max_peers)
_lib.fw_net_connect.argtypes = [ctypes.c_char_p, ctypes.c_int32]
_lib.fw_net_connect.restype = ctypes.c_int32
def fw_net_connect(host, port): return _lib.fw_net_connect(_s(host), port)
_lib.fw_net_close.argtypes = []
_lib.fw_net_close.restype = None
def fw_net_close(): return _lib.fw_net_close()
_lib.fw_net_is_host.argtypes = []
_lib.fw_net_is_host.restype = ctypes.c_int32
def fw_net_is_host(): return _lib.fw_net_is_host()
_lib.fw_net_is_connected.argtypes = []
_lib.fw_net_is_connected.restype = ctypes.c_int32
def fw_net_is_connected(): return _lib.fw_net_is_connected()
_lib.fw_net_poll.argtypes = []
_lib.fw_net_poll.restype = ctypes.c_int32
def fw_net_poll(): return _lib.fw_net_poll()
_lib.fw_net_event_peer.argtypes = []
_lib.fw_net_event_peer.restype = ctypes.c_int32
def fw_net_event_peer(): return _lib.fw_net_event_peer()
_lib.fw_net_event_text.argtypes = []
_lib.fw_net_event_text.restype = ctypes.c_char_p
def fw_net_event_text(): return (_lib.fw_net_event_text() or b'').decode('utf-8')
_lib.fw_net_send.argtypes = [ctypes.c_int32, ctypes.c_char_p]
_lib.fw_net_send.restype = ctypes.c_int32
def fw_net_send(peer, text): return _lib.fw_net_send(peer, _s(text))
_lib.fw_net_broadcast.argtypes = [ctypes.c_char_p]
_lib.fw_net_broadcast.restype = None
def fw_net_broadcast(text): return _lib.fw_net_broadcast(_s(text))
_lib.fw_net_kick.argtypes = [ctypes.c_int32]
_lib.fw_net_kick.restype = None
def fw_net_kick(peer): return _lib.fw_net_kick(peer)
_lib.fw_net_peer_count.argtypes = []
_lib.fw_net_peer_count.restype = ctypes.c_int32
def fw_net_peer_count(): return _lib.fw_net_peer_count()
_lib.fw_net_peer.argtypes = [ctypes.c_int32]
_lib.fw_net_peer.restype = ctypes.c_int32
def fw_net_peer(index): return _lib.fw_net_peer(index)
# fw_script.h
_lib.fw_script_load.argtypes = [ctypes.c_char_p]
_lib.fw_script_load.restype = ctypes.c_int32
def fw_script_load(path): return _lib.fw_script_load(_s(path))
_lib.fw_script_run.argtypes = [ctypes.c_char_p]
_lib.fw_script_run.restype = ctypes.c_int32
def fw_script_run(code): return _lib.fw_script_run(_s(code))
_lib.fw_script_watch.argtypes = [ctypes.c_int32]
_lib.fw_script_watch.restype = None
def fw_script_watch(enabled): return _lib.fw_script_watch(enabled)
_lib.fw_script_reloaded.argtypes = []
_lib.fw_script_reloaded.restype = ctypes.c_int32
def fw_script_reloaded(): return _lib.fw_script_reloaded()
_lib.fw_script_reset.argtypes = []
_lib.fw_script_reset.restype = None
def fw_script_reset(): return _lib.fw_script_reset()
_lib.fw_script_push_number.argtypes = [ctypes.c_double]
_lib.fw_script_push_number.restype = None
def fw_script_push_number(value): return _lib.fw_script_push_number(value)
_lib.fw_script_push_text.argtypes = [ctypes.c_char_p]
_lib.fw_script_push_text.restype = None
def fw_script_push_text(text): return _lib.fw_script_push_text(_s(text))
_lib.fw_script_push_bool.argtypes = [ctypes.c_int32]
_lib.fw_script_push_bool.restype = None
def fw_script_push_bool(value): return _lib.fw_script_push_bool(value)
_lib.fw_script_call.argtypes = [ctypes.c_char_p]
_lib.fw_script_call.restype = ctypes.c_int32
def fw_script_call(function): return _lib.fw_script_call(_s(function))
_lib.fw_script_result_number.argtypes = []
_lib.fw_script_result_number.restype = ctypes.c_double
def fw_script_result_number(): return _lib.fw_script_result_number()
_lib.fw_script_result_text.argtypes = []
_lib.fw_script_result_text.restype = ctypes.c_char_p
def fw_script_result_text(): return (_lib.fw_script_result_text() or b'').decode('utf-8')
_lib.fw_script_has.argtypes = [ctypes.c_char_p]
_lib.fw_script_has.restype = ctypes.c_int32
def fw_script_has(name): return _lib.fw_script_has(_s(name))
_lib.fw_script_set_number.argtypes = [ctypes.c_char_p, ctypes.c_double]
_lib.fw_script_set_number.restype = None
def fw_script_set_number(name, value): return _lib.fw_script_set_number(_s(name), value)
_lib.fw_script_set_text.argtypes = [ctypes.c_char_p, ctypes.c_char_p]
_lib.fw_script_set_text.restype = None
def fw_script_set_text(name, text): return _lib.fw_script_set_text(_s(name), _s(text))
_lib.fw_script_get_number.argtypes = [ctypes.c_char_p, ctypes.c_double]
_lib.fw_script_get_number.restype = ctypes.c_double
def fw_script_get_number(name, fallback): return _lib.fw_script_get_number(_s(name), fallback)
_lib.fw_script_get_text.argtypes = [ctypes.c_char_p]
_lib.fw_script_get_text.restype = ctypes.c_char_p
def fw_script_get_text(name): return (_lib.fw_script_get_text(_s(name)) or b'').decode('utf-8')
_lib.fw_script_poll.argtypes = []
_lib.fw_script_poll.restype = ctypes.c_int32
def fw_script_poll(): return _lib.fw_script_poll()
_lib.fw_script_message.argtypes = []
_lib.fw_script_message.restype = ctypes.c_char_p
def fw_script_message(): return (_lib.fw_script_message() or b'').decode('utf-8')
# fw_profile.h
_lib.fw_profile_begin.argtypes = [ctypes.c_char_p]
_lib.fw_profile_begin.restype = None
def fw_profile_begin(name): return _lib.fw_profile_begin(_s(name))
_lib.fw_profile_end.argtypes = []
_lib.fw_profile_end.restype = None
def fw_profile_end(): return _lib.fw_profile_end()
_lib.fw_profile_ms.argtypes = [ctypes.c_char_p]
_lib.fw_profile_ms.restype = ctypes.c_float
def fw_profile_ms(name): return _lib.fw_profile_ms(_s(name))
_lib.fw_profile_max_ms.argtypes = [ctypes.c_char_p]
_lib.fw_profile_max_ms.restype = ctypes.c_float
def fw_profile_max_ms(name): return _lib.fw_profile_max_ms(_s(name))
