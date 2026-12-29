{ fw - binding Free Pascal. GENERADO por tools/gen_bindings.py: no editar.
  Los textos son UTF8String: en programas con acentos usar (*$codepage utf8*) entre llaves. }
unit fw;

{$mode objfpc}{$H+}

interface

const
{$IFDEF WINDOWS} FWLIB = 'fw.dll'; {$ELSE} {$IFDEF DARWIN} FWLIB = 'libfw.dylib'; {$ELSE} FWLIB = 'libfw.so'; {$ENDIF} {$ENDIF}

type
  FwBool = LongBool;   { 0 = falso, distinto de 0 = verdadero }
  FwColor = LongWord;
  FwTexture = LongWord;
  FwFont = LongWord;
  FwSound = LongWord;
  FwMusic = LongWord;
  FwVoice = LongWord;
  FwGrid = LongWord;
  FwEmitter = LongWord;
  FwTween = LongWord;
  FwTilemap = LongWord;
  FwBody = LongWord;
  FwAnimator = LongWord;
  FwEntity = LongWord;
  FwData = LongWord;
  FwFog = LongWord;
  FwFlow = LongWord;
  FwInventory = LongWord;
  FwFighter = LongWord;
  FwStats = LongWord;
  FwDialog = LongWord;
  FwQuests = LongWord;
  FwWorld = LongWord;
  FwTileset = LongWord;
  FwCrowd = LongWord;
  FwAgent = LongWord;
  FwProduction = LongWord;
  FwTurns = LongWord;
  FwTerritory = LongWord;
  FwBrain = LongWord;
  FwSenses = LongWord;
  FwCutscene = LongWord;
  FwShader = LongWord;
  FwChunks = LongWord;
  FwSkeleton = LongWord;
  FwVideo = LongWord;
  FwRigid = LongWord;
  FwJoint = LongWord;
  FwRng = LongWord;
  FwNames = LongWord;
  FwJob = LongWord;
  FwSpace = LongWord;
  FwWake = LongWord;
  FwStance = LongWord;
  FwMatter = LongWord;
  FwShop = LongWord;

const
  { FW_TRUE/FW_FALSE como LongBool para poder usarlos en if/while }
  { fw_types.h }
  FW_FALSE = False;
  FW_TRUE = True;
  FW_NONE = 0;
  { fw_core.h }
  FW_VERSION_MAJOR = 0;
  FW_VERSION_MINOR = 1;
  FW_VERSION_PATCH = 0;
  FW_INIT_DEFAULT = $0000;
  FW_INIT_RESIZABLE = $0001;
  FW_INIT_FULLSCREEN = $0002;
  FW_INIT_BORDERLESS = $0004;
  FW_INIT_NO_VSYNC = $0008;
  FW_INIT_NO_AUDIO = $0010;
  FW_INIT_HIGH_DPI = $0020;
  FW_INIT_HEADLESS = $0040;
  FW_INIT_SHADERS = $0080;
  FW_INIT_BLACKBOX = $0100;
  FW_LOG_DEBUG = 0;
  FW_LOG_INFO = 1;
  FW_LOG_WARN = 2;
  FW_LOG_ERROR = 3;
  { fw_window.h }
  FW_SCALE_STRETCH = 0;
  FW_SCALE_LETTERBOX = 1;
  FW_SCALE_INTEGER = 2;
  FW_SCALE_OVERSCAN = 3;
  FW_SCALE_PIXEL = 4;
  { fw_graphics.h }
  FW_BLACK = $000000FF;
  FW_WHITE = $FFFFFFFF;
  FW_GRAY = $808080FF;
  FW_RED = $E63946FF;
  FW_GREEN = $2A9D8FFF;
  FW_BLUE = $457B9DFF;
  FW_YELLOW = $F4D35EFF;
  FW_ORANGE = $F4A261FF;
  FW_PURPLE = $7B2CBFFF;
  FW_TRANSPARENT = $00000000;
  FW_BLEND_NONE = 0;
  FW_BLEND_ALPHA = 1;
  FW_BLEND_ADD = 2;
  FW_BLEND_MUL = 3;
  { fw_texture.h }
  FW_FLIP_NONE = 0;
  FW_FLIP_H = 1;
  FW_FLIP_V = 2;
  FW_FILTER_NEAREST = 0;
  FW_FILTER_LINEAR = 1;
  { fw_input.h }
  FW_KEY_UNKNOWN = 0;
  FW_KEY_A = 4;
  FW_KEY_B = 5;
  FW_KEY_C = 6;
  FW_KEY_D = 7;
  FW_KEY_E = 8;
  FW_KEY_F = 9;
  FW_KEY_G = 10;
  FW_KEY_H = 11;
  FW_KEY_I = 12;
  FW_KEY_J = 13;
  FW_KEY_K = 14;
  FW_KEY_L = 15;
  FW_KEY_M = 16;
  FW_KEY_N = 17;
  FW_KEY_O = 18;
  FW_KEY_P = 19;
  FW_KEY_Q = 20;
  FW_KEY_R = 21;
  FW_KEY_S = 22;
  FW_KEY_T = 23;
  FW_KEY_U = 24;
  FW_KEY_V = 25;
  FW_KEY_W = 26;
  FW_KEY_X = 27;
  FW_KEY_Y = 28;
  FW_KEY_Z = 29;
  FW_KEY_1 = 30;
  FW_KEY_2 = 31;
  FW_KEY_3 = 32;
  FW_KEY_4 = 33;
  FW_KEY_5 = 34;
  FW_KEY_6 = 35;
  FW_KEY_7 = 36;
  FW_KEY_8 = 37;
  FW_KEY_9 = 38;
  FW_KEY_0 = 39;
  FW_KEY_ENTER = 40;
  FW_KEY_ESCAPE = 41;
  FW_KEY_BACKSPACE = 42;
  FW_KEY_TAB = 43;
  FW_KEY_SPACE = 44;
  FW_KEY_MINUS = 45;
  FW_KEY_EQUALS = 46;
  FW_KEY_LEFTBRACKET = 47;
  FW_KEY_RIGHTBRACKET = 48;
  FW_KEY_BACKSLASH = 49;
  FW_KEY_SEMICOLON = 51;
  FW_KEY_APOSTROPHE = 52;
  FW_KEY_GRAVE = 53;
  FW_KEY_COMMA = 54;
  FW_KEY_PERIOD = 55;
  FW_KEY_SLASH = 56;
  FW_KEY_CAPSLOCK = 57;
  FW_KEY_F1 = 58;
  FW_KEY_F2 = 59;
  FW_KEY_F3 = 60;
  FW_KEY_F4 = 61;
  FW_KEY_F5 = 62;
  FW_KEY_F6 = 63;
  FW_KEY_F7 = 64;
  FW_KEY_F8 = 65;
  FW_KEY_F9 = 66;
  FW_KEY_F10 = 67;
  FW_KEY_F11 = 68;
  FW_KEY_F12 = 69;
  FW_KEY_INSERT = 73;
  FW_KEY_HOME = 74;
  FW_KEY_PAGEUP = 75;
  FW_KEY_DELETE = 76;
  FW_KEY_END = 77;
  FW_KEY_PAGEDOWN = 78;
  FW_KEY_RIGHT = 79;
  FW_KEY_LEFT = 80;
  FW_KEY_DOWN = 81;
  FW_KEY_UP = 82;
  FW_KEY_KP_DIVIDE = 84;
  FW_KEY_KP_MULTIPLY = 85;
  FW_KEY_KP_MINUS = 86;
  FW_KEY_KP_PLUS = 87;
  FW_KEY_KP_ENTER = 88;
  FW_KEY_KP_1 = 89;
  FW_KEY_KP_2 = 90;
  FW_KEY_KP_3 = 91;
  FW_KEY_KP_4 = 92;
  FW_KEY_KP_5 = 93;
  FW_KEY_KP_6 = 94;
  FW_KEY_KP_7 = 95;
  FW_KEY_KP_8 = 96;
  FW_KEY_KP_9 = 97;
  FW_KEY_KP_0 = 98;
  FW_KEY_LCTRL = 224;
  FW_KEY_LSHIFT = 225;
  FW_KEY_LALT = 226;
  FW_KEY_RCTRL = 228;
  FW_KEY_RSHIFT = 229;
  FW_KEY_RALT = 230;
  FW_KEY_COUNT = 512;
  FW_MOUSE_LEFT = 1;
  FW_MOUSE_MIDDLE = 2;
  FW_MOUSE_RIGHT = 3;
  FW_MOUSE_X1 = 4;
  FW_MOUSE_X2 = 5;
  FW_PAD_A = 0;
  FW_PAD_B = 1;
  FW_PAD_X = 2;
  FW_PAD_Y = 3;
  FW_PAD_BACK = 4;
  FW_PAD_GUIDE = 5;
  FW_PAD_START = 6;
  FW_PAD_LSTICK = 7;
  FW_PAD_RSTICK = 8;
  FW_PAD_LSHOULDER = 9;
  FW_PAD_RSHOULDER = 10;
  FW_PAD_DPAD_UP = 11;
  FW_PAD_DPAD_DOWN = 12;
  FW_PAD_DPAD_LEFT = 13;
  FW_PAD_DPAD_RIGHT = 14;
  FW_AXIS_LEFT_X = 0;
  FW_AXIS_LEFT_Y = 1;
  FW_AXIS_RIGHT_X = 2;
  FW_AXIS_RIGHT_Y = 3;
  FW_AXIS_TRIGGER_L = 4;
  FW_AXIS_TRIGGER_R = 5;
  { fw_audio.h }
  FW_AUDIO_SFX = 0;
  FW_AUDIO_MUSIC = 1;
  FW_AUDIO_UI = 2;
  FW_AUDIO_VOICE = 3;
  FW_AUDIO_GROUPS = 8;
  { fw_text.h }
  FW_ALIGN_LEFT = 0;
  FW_ALIGN_CENTER = 1;
  FW_ALIGN_RIGHT = 2;
  FW_ALIGN_START = 3;
  FW_ALIGN_END = 4;
  FW_TEXT_AUTO = 0;
  FW_TEXT_LTR = 1;
  FW_TEXT_RTL = 2;
  { fw_grid.h }
  FW_GRID_SQUARE = 0;
  FW_GRID_HEX = 1;
  FW_GRID_ISO = 2;
  { fw_particles.h }
  FW_PARTICLES_BASIC = 0;
  FW_PARTICLES_EXPLOSION = 1;
  FW_PARTICLES_SMOKE = 2;
  FW_PARTICLES_FIRE = 3;
  FW_PARTICLES_SPARKLE = 4;
  FW_PARTICLES_SNOW = 5;
  { fw_tween.h }
  FW_EASE_LINEAR = 0;
  FW_EASE_IN_QUAD = 1;
  FW_EASE_OUT_QUAD = 2;
  FW_EASE_IN_OUT_QUAD = 3;
  FW_EASE_IN_CUBIC = 4;
  FW_EASE_OUT_CUBIC = 5;
  FW_EASE_IN_OUT_CUBIC = 6;
  FW_EASE_IN_OUT_SINE = 7;
  FW_EASE_OUT_BACK = 8;
  FW_EASE_OUT_ELASTIC = 9;
  FW_EASE_OUT_BOUNCE = 10;
  FW_EASE_COUNT = 11;
  FW_TWEEN_ONCE = 0;
  FW_TWEEN_LOOP = 1;
  FW_TWEEN_PINGPONG = 2;
  { fw_tilemap.h }
  FW_TILE_NORMAL = 0;
  FW_TILE_SOLID = 1;
  FW_TILE_ONEWAY = 2;
  FW_TILE_SLOPE_UP = 3;
  FW_TILE_SLOPE_DOWN = 4;
  FW_TILE_SLOPE_UP_LOW = 5;
  FW_TILE_SLOPE_UP_HIGH = 6;
  FW_TILE_SLOPE_DOWN_HIGH = 7;
  FW_TILE_SLOPE_DOWN_LOW = 8;
  FW_TILE_LADDER = 9;
  FW_TILE_EMPTY = 10;
  { fw_collision.h }
  FW_SOLID_NONE = 0;
  FW_SOLID_FULL = 1;
  FW_SOLID_TOP = 2;
  { fw_anim.h }
  FW_DIR_EAST = 0;
  FW_DIR_SOUTHEAST = 1;
  FW_DIR_SOUTH = 2;
  FW_DIR_SOUTHWEST = 3;
  FW_DIR_WEST = 4;
  FW_DIR_NORTHWEST = 5;
  FW_DIR_NORTH = 6;
  FW_DIR_NORTHEAST = 7;
  { fw_ui.h }
  FW_UI_COLOR_PANEL = 0;
  FW_UI_COLOR_TEXT = 1;
  FW_UI_COLOR_WIDGET = 2;
  FW_UI_COLOR_HOVER = 3;
  FW_UI_COLOR_ACCENT = 4;
  FW_UI_COLOR_FOCUS = 5;
  FW_UI_COLOR_COUNT = 6;
  FW_UI_IMAGE_PANEL = 0;
  FW_UI_IMAGE_WIDGET = 1;
  FW_UI_IMAGE_HOVER = 2;
  FW_UI_IMAGE_COUNT = 3;
  { fw_data.h }
  FW_DATA_NONE = 0;
  FW_DATA_NULL = 1;
  FW_DATA_BOOL = 2;
  FW_DATA_NUMBER = 3;
  FW_DATA_TEXT = 4;
  FW_DATA_LIST = 5;
  FW_DATA_OBJECT = 6;
  { fw_fog.h }
  FW_FOG_HIDDEN = 0;
  FW_FOG_SEEN = 1;
  FW_FOG_VISIBLE = 2;
  { fw_inventory.h }
  FW_INV_NOTHING = 0;
  FW_INV_PICKED = 1;
  FW_INV_PLACED = 2;
  FW_INV_SWAPPED = 3;
  FW_INV_REJECTED = 4;
  { fw_combat.h }
  FW_PHASE_NONE = 0;
  FW_PHASE_WINDUP = 1;
  FW_PHASE_ACTIVE = 2;
  FW_PHASE_RECOVERY = 3;
  FW_PHASE_STAGGER = 4;
  FW_MOVE_ATTACK = 0;
  FW_MOVE_DODGE = 1;
  FW_MOVE_PARRY = 2;
  FW_MOVE_JUMP = 3;
  FW_MOVE_CAST = 4;
  FW_MOVE_MAX = 64;
  FW_RES_STAMINA = 0;
  FW_RES_MANA = 1;
  FW_RES_POISE = 2;
  FW_RES_COUNT = 3;
  FW_HIT_NONE = 0;
  FW_HIT_DODGED = 1;
  FW_HIT_PARRIED = 2;
  FW_HIT_BLOCKED = 3;
  FW_HIT_TAKEN = 4;
  FW_HIT_STAGGERED = 5;
  FW_HIT_KILLED = 6;
  { fw_quest.h }
  FW_QUEST_NONE = 0;
  FW_QUEST_ACTIVE = 1;
  FW_QUEST_READY = 2;
  FW_QUEST_DONE = 3;
  FW_QUEST_FAILED = 4;
  { fw_tileset.h }
  FW_AUTOTILE_EDGES = 0;
  FW_AUTOTILE_BLOB = 1;
  FW_TILESET_ALL = 0;
  FW_TILESET_FLOOR = 1;
  FW_TILESET_RAISED = 2;
  { fw_ambience.h }
  FW_AMBIENCE_MAX_ZONES = 32;
  { fw_view.h }
  FW_MAX_VIEWS = 4;
  { fw_shader.h }
  FW_SHADER_FORMAT_SPIRV = $1;
  FW_SHADER_FORMAT_DXIL = $2;
  FW_SHADER_FORMAT_MSL = $4;
  FW_SHADER_PARAMS = 12;
  { fw_loader.h }
  FW_LOAD_TEXTURE = 0;
  FW_LOAD_SOUND = 1;
  FW_LOAD_MUSIC = 2;
  FW_LOAD_DATA = 3;
  FW_LOAD_LANG = 4;
  FW_LOAD_FONT = 5;
  FW_LOAD_STEP = 6;
  { fw_chunks.h }
  FW_CHUNK_NONE = 0;
  FW_CHUNK_GENERATE = 1;
  FW_CHUNK_LOADED = 2;
  FW_CHUNK_UNLOADED = 3;
  { fw_lockstep.h }
  FW_LOCKSTEP_MAX_PLAYERS = 16;
  { fw_editor.h }
  FW_EDITOR_PENCIL = 0;
  FW_EDITOR_RECT = 1;
  FW_EDITOR_FILL = 2;
  { fw_rigid.h }
  FW_RIGID_SHAPE_CIRCLE = 0;
  FW_RIGID_SHAPE_POLYGON = 1;
  FW_JOINT_TYPE_PIN = 0;
  FW_JOINT_TYPE_DISTANCE = 1;
  FW_JOINT_TYPE_MOUSE = 2;
  { fw_effects.h }
  FW_EFFECT_DESATURATE = 0;
  FW_EFFECT_ABERRATION = 1;
  FW_EFFECT_WAVE = 2;
  FW_EFFECT_BLOOD = 3;
  FW_EFFECT_PIXELATE = 4;
  FW_EFFECT_DARKEN = 5;
  FW_EFFECT_COUNT = 6;
  { fw_link.h }
  FW_LINK_NONE = 0;
  FW_LINK_CONNECTED = 1;
  FW_LINK_DISCONNECTED = 2;
  FW_LINK_MESSAGE = 3;
  FW_LINK_FOUND = 4;
  FW_LINK_FAST = 0;
  FW_LINK_RELIABLE = 1;
  FW_LINK_SERVER = 1;
  FW_LINK_MAX_MESSAGE = 1000;
  { fw_fixed.h }
  FW_FX_ONE = 65536;
  FW_FX_HALF = 32768;
  { fw_layout.h }
  FW_ANCHOR_TOP_LEFT = 0;
  FW_ANCHOR_TOP = 1;
  FW_ANCHOR_TOP_RIGHT = 2;
  FW_ANCHOR_LEFT = 3;
  FW_ANCHOR_CENTER = 4;
  FW_ANCHOR_RIGHT = 5;
  FW_ANCHOR_BOTTOM_LEFT = 6;
  FW_ANCHOR_BOTTOM = 7;
  FW_ANCHOR_BOTTOM_RIGHT = 8;
  { fw_access.h }
  FW_COLORBLIND_NONE = 0;
  FW_COLORBLIND_PROTAN = 1;
  FW_COLORBLIND_DEUTAN = 2;
  FW_COLORBLIND_TRITAN = 3;
  { fw_rollback.h }
  FW_ROLLBACK_MAX_PLAYERS = 4;
  FW_ROLLBACK_MAX_AHEAD = 8;
  { fw_prompt.h }
  FW_DEVICE_AUTO = -1;
  FW_DEVICE_KEYBOARD = 0;
  FW_DEVICE_PAD = 1;
  FW_PAD_STYLE_AUTO = -1;
  FW_PAD_STYLE_GENERIC = 0;
  FW_PAD_STYLE_XBOX = 1;
  FW_PAD_STYLE_PLAYSTATION = 2;
  FW_PAD_STYLE_NINTENDO = 3;
  { fw_speech.h }
  FW_SPEECH_UI = 1;
  FW_SPEECH_SUBTITLES = 2;
  FW_SPEECH_DIALOG = 4;
  FW_SPEECH_ALL = 7;
  { fw_wake.h }
  FW_WAKE_ASLEEP = 0;
  FW_WAKE_DROWSY = 1;
  FW_WAKE_AWAKE = 2;
  { fw_stance.h }
  FW_STANCE_STAND = 0;
  FW_STANCE_CROUCH = 1;
  FW_STANCE_SWIM = 2;
  FW_STANCE_CLIMB = 3;
  FW_STANCE_COUNT = 4;
  FW_CAN_ONE_HAND = 1;
  FW_CAN_TWO_HANDS = 2;
  FW_CAN_BOW = 4;
  FW_CAN_CAST = 8;
  FW_CAN_BLOCK = 16;
  FW_CAN_ROLL = 32;
  FW_CAN_USER = 256;
  FW_LOAD_EASY = 0;
  FW_LOAD_STRAIN = 1;
  FW_LOAD_TOO_MUCH = 2;
  { fw_matter.h }
  FW_STRIKE_CUT = 0;
  FW_STRIKE_BLUNT = 1;
  FW_STRIKE_PIERCE = 2;
  { fw_net.h }
  FW_NET_NONE = 0;
  FW_NET_CONNECTED = 1;
  FW_NET_DISCONNECTED = 2;
  FW_NET_MESSAGE = 3;
  FW_NET_SERVER = 1;
  FW_NET_MAX_MESSAGE = 65536;

{ fw_core.h }
function fw_init(const title: UTF8String; width: LongInt; height: LongInt; flags: LongWord): FwBool;
procedure fw_shutdown(); cdecl; external FWLIB;
function fw_is_initialized(): FwBool; cdecl; external FWLIB;
function fw_frame(): FwBool; cdecl; external FWLIB;
procedure fw_quit(); cdecl; external FWLIB;
function fw_last_error(): UTF8String;
procedure fw_clear_error(); cdecl; external FWLIB;
procedure fw_log(level: LongInt; const message: UTF8String);
procedure fw_set_log_level(min_level: LongInt); cdecl; external FWLIB;
function fw_version(): UTF8String;
function fw_backend_name(): UTF8String;
{ fw_window.h }
procedure fw_window_set_title(const title: UTF8String);
procedure fw_window_set_size(width: LongInt; height: LongInt); cdecl; external FWLIB;
function fw_window_width(): LongInt; cdecl; external FWLIB;
function fw_window_height(): LongInt; cdecl; external FWLIB;
procedure fw_window_set_fullscreen(on: FwBool); cdecl; external FWLIB;
function fw_window_is_fullscreen(): FwBool; cdecl; external FWLIB;
function fw_window_has_focus(): FwBool; cdecl; external FWLIB;
function fw_window_was_resized(): FwBool; cdecl; external FWLIB;
procedure fw_window_set_icon(const image_path: UTF8String);
function fw_window_display_width(): LongInt; cdecl; external FWLIB;
function fw_window_display_height(): LongInt; cdecl; external FWLIB;
procedure fw_set_logical_size(width: LongInt; height: LongInt; scale_mode: LongInt); cdecl; external FWLIB;
function fw_screen_width(): LongInt; cdecl; external FWLIB;
function fw_screen_height(): LongInt; cdecl; external FWLIB;
procedure fw_set_pixel_detail(pixels: LongInt); cdecl; external FWLIB;
function fw_pixel_detail(): LongInt; cdecl; external FWLIB;
procedure fw_cursor_show(visible: FwBool); cdecl; external FWLIB;
{ fw_graphics.h }
function fw_rgba(r: LongInt; g: LongInt; b: LongInt; a: LongInt): FwColor; cdecl; external FWLIB;
function fw_rgb(r: LongInt; g: LongInt; b: LongInt): FwColor; cdecl; external FWLIB;
function fw_hsv(h: Single; s: Single; v: Single; a: Single): FwColor; cdecl; external FWLIB;
function fw_color_lerp(from: FwColor; to_: FwColor; t: Single): FwColor; cdecl; external FWLIB;
procedure fw_set_clear_color(color: FwColor); cdecl; external FWLIB;
procedure fw_clear(color: FwColor); cdecl; external FWLIB;
procedure fw_set_blend_mode(mode: LongInt); cdecl; external FWLIB;
function fw_save_screenshot(const bmp_path: UTF8String): FwBool;
procedure fw_draw_pixel(x: Single; y: Single; color: FwColor); cdecl; external FWLIB;
procedure fw_draw_line(x1: Single; y1: Single; x2: Single; y2: Single; color: FwColor); cdecl; external FWLIB;
procedure fw_draw_rect(x: Single; y: Single; w: Single; h: Single; color: FwColor); cdecl; external FWLIB;
procedure fw_fill_rect(x: Single; y: Single; w: Single; h: Single; color: FwColor); cdecl; external FWLIB;
procedure fw_draw_circle(cx: Single; cy: Single; radius: Single; color: FwColor); cdecl; external FWLIB;
procedure fw_fill_circle(cx: Single; cy: Single; radius: Single; color: FwColor); cdecl; external FWLIB;
procedure fw_fill_triangle(x1: Single; y1: Single; x2: Single; y2: Single; x3: Single; y3: Single; color: FwColor); cdecl; external FWLIB;
procedure fw_camera_set(x: Single; y: Single; zoom: Single; rotation_deg: Single); cdecl; external FWLIB;
procedure fw_camera_reset(); cdecl; external FWLIB;
function fw_screen_to_world_x(sx: Single; sy: Single): Single; cdecl; external FWLIB;
function fw_screen_to_world_y(sx: Single; sy: Single): Single; cdecl; external FWLIB;
procedure fw_clip_set(x: LongInt; y: LongInt; w: LongInt; h: LongInt); cdecl; external FWLIB;
procedure fw_clip_reset(); cdecl; external FWLIB;
{ fw_texture.h }
function fw_texture_load(const path: UTF8String): FwTexture;
function fw_texture_load_memory(data: Pointer; size: LongInt): FwTexture; cdecl; external FWLIB;
function fw_texture_create(width: LongInt; height: LongInt): FwTexture; cdecl; external FWLIB;
function fw_texture_from_pixels(width: LongInt; height: LongInt; pixels: Pointer): FwTexture; cdecl; external FWLIB;
procedure fw_texture_update(tex: FwTexture; pixels: Pointer); cdecl; external FWLIB;
procedure fw_texture_free(tex: FwTexture); cdecl; external FWLIB;
function fw_texture_is_valid(tex: FwTexture): FwBool; cdecl; external FWLIB;
function fw_texture_width(tex: FwTexture): LongInt; cdecl; external FWLIB;
function fw_texture_height(tex: FwTexture): LongInt; cdecl; external FWLIB;
procedure fw_texture_set_filter(tex: FwTexture; filter: LongInt); cdecl; external FWLIB;
procedure fw_draw_texture(tex: FwTexture; x: Single; y: Single); cdecl; external FWLIB;
procedure fw_draw_texture_ex(tex: FwTexture; src_x: Single; src_y: Single; src_w: Single; src_h: Single; dst_x: Single; dst_y: Single; dst_w: Single; dst_h: Single; origin_x: Single; origin_y: Single; rotation_deg: Single; flip: LongInt; tint: FwColor); cdecl; external FWLIB;
procedure fw_draw_frame(sheet: FwTexture; frame_w: LongInt; frame_h: LongInt; frame: LongInt; x: Single; y: Single; flip: LongInt); cdecl; external FWLIB;
procedure fw_draw_nine_slice(tex: FwTexture; src_x: Single; src_y: Single; src_w: Single; src_h: Single; border: Single; x: Single; y: Single; w: Single; h: Single; tint: FwColor); cdecl; external FWLIB;
procedure fw_target_set(tex: FwTexture); cdecl; external FWLIB;
{ fw_input.h }
function fw_is_key_down(key: LongInt): FwBool; cdecl; external FWLIB;
function fw_was_key_pressed(key: LongInt): FwBool; cdecl; external FWLIB;
function fw_was_key_released(key: LongInt): FwBool; cdecl; external FWLIB;
function fw_last_key_pressed(): LongInt; cdecl; external FWLIB;
function fw_axis_x(): Single; cdecl; external FWLIB;
function fw_axis_y(): Single; cdecl; external FWLIB;
procedure fw_text_input_start(); cdecl; external FWLIB;
procedure fw_text_input_stop(); cdecl; external FWLIB;
function fw_text_input_get(): UTF8String;
function fw_mouse_x(): Single; cdecl; external FWLIB;
function fw_mouse_y(): Single; cdecl; external FWLIB;
function fw_mouse_dx(): Single; cdecl; external FWLIB;
function fw_mouse_dy(): Single; cdecl; external FWLIB;
function fw_mouse_wheel(): Single; cdecl; external FWLIB;
function fw_is_mouse_down(button: LongInt): FwBool; cdecl; external FWLIB;
function fw_was_mouse_pressed(button: LongInt): FwBool; cdecl; external FWLIB;
function fw_was_mouse_released(button: LongInt): FwBool; cdecl; external FWLIB;
function fw_pad_is_connected(pad: LongInt): FwBool; cdecl; external FWLIB;
function fw_is_pad_down(pad: LongInt; button: LongInt): FwBool; cdecl; external FWLIB;
function fw_was_pad_pressed(pad: LongInt; button: LongInt): FwBool; cdecl; external FWLIB;
function fw_was_pad_released(pad: LongInt; button: LongInt): FwBool; cdecl; external FWLIB;
function fw_pad_axis(pad: LongInt; axis: LongInt): Single; cdecl; external FWLIB;
procedure fw_pad_rumble(pad: LongInt; strength: Single; duration_ms: LongInt); cdecl; external FWLIB;
{ fw_audio.h }
procedure fw_audio_set_master_volume(volume: Single); cdecl; external FWLIB;
function fw_audio_master_volume(): Single; cdecl; external FWLIB;
procedure fw_audio_set_group_volume(group: LongInt; volume: Single); cdecl; external FWLIB;
function fw_audio_group_volume(group: LongInt): Single; cdecl; external FWLIB;
procedure fw_audio_set_listener(x: Single; y: Single); cdecl; external FWLIB;
procedure fw_audio_listener_auto(); cdecl; external FWLIB;
procedure fw_audio_set_hearing_range(pixels: Single); cdecl; external FWLIB;
procedure fw_audio_set_reverb(amount: Single; room: Single); cdecl; external FWLIB;
procedure fw_audio_set_muffle(amount: Single); cdecl; external FWLIB;
function fw_audio_reverb(): Single; cdecl; external FWLIB;
function fw_audio_reverb_room(): Single; cdecl; external FWLIB;
function fw_audio_muffle(): Single; cdecl; external FWLIB;
procedure fw_audio_stun(seconds: Single; strength: Single); cdecl; external FWLIB;
function fw_audio_stun_level(): Single; cdecl; external FWLIB;
procedure fw_audio_set_ducking(trigger_group: LongInt; lowered_group: LongInt; amount: Single); cdecl; external FWLIB;
function fw_audio_duck_level(): Single; cdecl; external FWLIB;
procedure fw_audio_set_speed(ratio: Single); cdecl; external FWLIB;
function fw_audio_speed(): Single; cdecl; external FWLIB;
procedure fw_audio_follow_time_scale(on: FwBool); cdecl; external FWLIB;
function fw_sound_load(const path: UTF8String): FwSound;
function fw_sound_synth(const recipe: UTF8String): FwSound;
function fw_sound_sequence(const instrument: UTF8String; const notes: UTF8String; bpm: Single; steps_per_beat: LongInt): FwSound;
procedure fw_sound_free(sound: FwSound); cdecl; external FWLIB;
procedure fw_sound_set_group(sound: FwSound; group: LongInt); cdecl; external FWLIB;
procedure fw_sound_set_variation(sound: FwSound; pitch_range: Single; volume_range: Single); cdecl; external FWLIB;
procedure fw_sound_set_max_voices(sound: FwSound; count: LongInt); cdecl; external FWLIB;
function fw_sound_play(sound: FwSound): FwVoice; cdecl; external FWLIB;
function fw_sound_play_ex(sound: FwSound; volume: Single; pan: Single; pitch: Single; loop: FwBool): FwVoice; cdecl; external FWLIB;
function fw_sound_play_at(sound: FwSound; x: Single; y: Single): FwVoice; cdecl; external FWLIB;
procedure fw_voice_stop(voice: FwVoice); cdecl; external FWLIB;
procedure fw_voice_set_volume(voice: FwVoice; volume: Single); cdecl; external FWLIB;
procedure fw_voice_set_position(voice: FwVoice; x: Single; y: Single); cdecl; external FWLIB;
function fw_voice_is_playing(voice: FwVoice): FwBool; cdecl; external FWLIB;
procedure fw_voice_set_muffle(voice: FwVoice; amount: Single); cdecl; external FWLIB;
procedure fw_voice_set_radio(voice: FwVoice; amount: Single); cdecl; external FWLIB;
procedure fw_sound_stop_all(); cdecl; external FWLIB;
function fw_music_load(const path: UTF8String): FwMusic;
procedure fw_music_free(music: FwMusic); cdecl; external FWLIB;
procedure fw_music_play(music: FwMusic; loop: FwBool; fade_in_seconds: Single); cdecl; external FWLIB;
procedure fw_music_crossfade(music: FwMusic; loop: FwBool; seconds: Single); cdecl; external FWLIB;
procedure fw_music_stop(fade_out_seconds: Single); cdecl; external FWLIB;
procedure fw_music_pause(); cdecl; external FWLIB;
procedure fw_music_resume(); cdecl; external FWLIB;
procedure fw_music_set_volume(volume: Single); cdecl; external FWLIB;
function fw_music_is_playing(): FwBool; cdecl; external FWLIB;
function fw_music_current(): FwMusic; cdecl; external FWLIB;
{ fw_text.h }
procedure fw_draw_debug_text(const text: UTF8String; x: Single; y: Single; color: FwColor);
function fw_font_load(const path: UTF8String; size_px: Single): FwFont;
procedure fw_font_free(font: FwFont); cdecl; external FWLIB;
procedure fw_draw_text(font: FwFont; const text: UTF8String; x: Single; y: Single; color: FwColor);
function fw_text_width(font: FwFont; const text: UTF8String): LongInt;
function fw_text_height(font: FwFont): LongInt; cdecl; external FWLIB;
procedure fw_draw_text_aligned(font: FwFont; const text: UTF8String; x: Single; y: Single; align: LongInt; color: FwColor);
function fw_draw_text_wrapped(font: FwFont; const text: UTF8String; x: Single; y: Single; max_width: Single; align: LongInt; color: FwColor): LongInt;
function fw_text_wrap_height(font: FwFont; const text: UTF8String; max_width: Single): LongInt;
function fw_text_line_height(font: FwFont): LongInt; cdecl; external FWLIB;
procedure fw_font_set_direction(font: FwFont; direction: LongInt); cdecl; external FWLIB;
function fw_font_direction(font: FwFont): LongInt; cdecl; external FWLIB;
function fw_font_add_fallback(font: FwFont; fallback: FwFont): FwBool; cdecl; external FWLIB;
procedure fw_font_remove_fallback(font: FwFont; fallback: FwFont); cdecl; external FWLIB;
function fw_text_direction(const text: UTF8String): LongInt;
function fw_text_visual(const text: UTF8String; direction: LongInt): UTF8String;
{ fw_time.h }
function fw_delta(): Single; cdecl; external FWLIB;
function fw_delta_unscaled(): Single; cdecl; external FWLIB;
function fw_time(): Double; cdecl; external FWLIB;
function fw_fps(): LongInt; cdecl; external FWLIB;
function fw_frame_count(): Int64; cdecl; external FWLIB;
procedure fw_set_target_fps(fps: LongInt); cdecl; external FWLIB;
procedure fw_set_time_scale(scale: Single); cdecl; external FWLIB;
function fw_time_scale(): Single; cdecl; external FWLIB;
procedure fw_time_freeze(seconds: Single); cdecl; external FWLIB;
function fw_time_is_frozen(): FwBool; cdecl; external FWLIB;
procedure fw_sleep_ms(ms: LongInt); cdecl; external FWLIB;
procedure fw_set_fixed_step(steps_per_second: LongInt); cdecl; external FWLIB;
function fw_fixed_update(): FwBool; cdecl; external FWLIB;
function fw_fixed_delta(): Single; cdecl; external FWLIB;
function fw_fixed_alpha(): Single; cdecl; external FWLIB;
function fw_fixed_tick(): Int64; cdecl; external FWLIB;
{ fw_util.h }
procedure fw_random_seed(seed: LongWord); cdecl; external FWLIB;
function fw_random_randomize(): LongWord; cdecl; external FWLIB;
function fw_random_state(): LongWord; cdecl; external FWLIB;
function fw_random_int(min: LongInt; max: LongInt): LongInt; cdecl; external FWLIB;
function fw_random_float(min: Single; max: Single): Single; cdecl; external FWLIB;
function fw_random_pick(const weights: UTF8String): LongInt;
procedure fw_noise_seed(seed: LongWord); cdecl; external FWLIB;
function fw_noise(x: Single; y: Single): Single; cdecl; external FWLIB;
function fw_noise_fractal(x: Single; y: Single; octaves: LongInt): Single; cdecl; external FWLIB;
function fw_rects_overlap(x1: Single; y1: Single; w1: Single; h1: Single; x2: Single; y2: Single; w2: Single; h2: Single): FwBool; cdecl; external FWLIB;
function fw_circles_overlap(x1: Single; y1: Single; r1: Single; x2: Single; y2: Single; r2: Single): FwBool; cdecl; external FWLIB;
function fw_point_in_rect(px: Single; py: Single; x: Single; y: Single; w: Single; h: Single): FwBool; cdecl; external FWLIB;
function fw_base_path(): UTF8String;
function fw_save_path(const org: UTF8String; const app: UTF8String): UTF8String;
function fw_file_exists(const path: UTF8String): FwBool;
function fw_file_read_text(const path: UTF8String): UTF8String;
function fw_file_write_text(const path: UTF8String; const text: UTF8String): FwBool;
function fw_parse_number(const text: UTF8String; fallback: Single): Single;
{ fw_math.h }
function fw_lerp(a: Single; b: Single; t: Single): Single; cdecl; external FWLIB;
function fw_clamp(value: Single; min: Single; max: Single): Single; cdecl; external FWLIB;
function fw_distance(x1: Single; y1: Single; x2: Single; y2: Single): Single; cdecl; external FWLIB;
function fw_angle_to(x1: Single; y1: Single; x2: Single; y2: Single): Single; cdecl; external FWLIB;
function fw_dir_x(angle_deg: Single): Single; cdecl; external FWLIB;
function fw_dir_y(angle_deg: Single): Single; cdecl; external FWLIB;
function fw_angle_difference(from: Single; to_: Single): Single; cdecl; external FWLIB;
function fw_rotate_towards(angle: Single; target: Single; max_step: Single): Single; cdecl; external FWLIB;
function fw_move_towards(current: Single; target: Single; max_step: Single): Single; cdecl; external FWLIB;
function fw_move_towards_x(x: Single; y: Single; target_x: Single; target_y: Single; max_step: Single): Single; cdecl; external FWLIB;
function fw_move_towards_y(x: Single; y: Single; target_x: Single; target_y: Single; max_step: Single): Single; cdecl; external FWLIB;
procedure fw_camera_follow(x: Single; y: Single; speed: Single); cdecl; external FWLIB;
procedure fw_camera_set_bounds(x: Single; y: Single; w: Single; h: Single); cdecl; external FWLIB;
function fw_camera_x(): Single; cdecl; external FWLIB;
function fw_camera_y(): Single; cdecl; external FWLIB;
function fw_camera_zoom(): Single; cdecl; external FWLIB;
procedure fw_camera_edge_scroll(speed: Single; margin: Single); cdecl; external FWLIB;
procedure fw_camera_set_deadzone(w: Single; h: Single); cdecl; external FWLIB;
procedure fw_camera_shake(strength: Single; seconds: Single); cdecl; external FWLIB;
function fw_camera_is_shaking(): FwBool; cdecl; external FWLIB;
procedure fw_camera_drag(button: LongInt); cdecl; external FWLIB;
{ fw_iso.h }
procedure fw_iso_setup(tile_w: LongInt; tile_h: LongInt); cdecl; external FWLIB;
procedure fw_iso_set_origin(x: Single; y: Single); cdecl; external FWLIB;
procedure fw_iso_set_reveal(col: Single; row: Single; z: Single; radius: Single; alpha: Single); cdecl; external FWLIB;
function fw_iso_to_world_x(col: Single; row: Single; z: Single): Single; cdecl; external FWLIB;
function fw_iso_to_world_y(col: Single; row: Single; z: Single): Single; cdecl; external FWLIB;
function fw_iso_col_at(world_x: Single; world_y: Single): Single; cdecl; external FWLIB;
function fw_iso_row_at(world_x: Single; world_y: Single): Single; cdecl; external FWLIB;
function fw_iso_mouse_col(): LongInt; cdecl; external FWLIB;
function fw_iso_mouse_row(): LongInt; cdecl; external FWLIB;
procedure fw_iso_draw_floor(tex: FwTexture; col: Single; row: Single); cdecl; external FWLIB;
procedure fw_iso_draw_block(tex: FwTexture; col: Single; row: Single; z: Single); cdecl; external FWLIB;
procedure fw_iso_draw_sprite(tex: FwTexture; col: Single; row: Single; z: Single; flip: LongInt); cdecl; external FWLIB;
procedure fw_iso_draw_frame(sheet: FwTexture; frame_w: LongInt; frame_h: LongInt; frame: LongInt; col: Single; row: Single; z: Single; flip: LongInt); cdecl; external FWLIB;
procedure fw_iso_draw_anim(anim: FwAnimator; col: Single; row: Single; z: Single; flip: LongInt); cdecl; external FWLIB;
procedure fw_iso_draw_diamond(col: Single; row: Single; z: Single; color: FwColor; filled: FwBool); cdecl; external FWLIB;
procedure fw_iso_draw_box(col: Single; row: Single; z: Single; size: Single; height: Single; color: FwColor); cdecl; external FWLIB;
procedure fw_iso_flush(); cdecl; external FWLIB;
{ fw_grid.h }
function fw_grid_create(cols: LongInt; rows: LongInt; fill: LongInt): FwGrid; cdecl; external FWLIB;
function fw_grid_load(const path: UTF8String): FwGrid;
function fw_grid_from_text(const text: UTF8String): FwGrid;
function fw_grid_save(grid: FwGrid; const path: UTF8String): FwBool;
procedure fw_grid_free(grid: FwGrid); cdecl; external FWLIB;
function fw_grid_cols(grid: FwGrid): LongInt; cdecl; external FWLIB;
function fw_grid_rows(grid: FwGrid): LongInt; cdecl; external FWLIB;
function fw_grid_get(grid: FwGrid; col: LongInt; row: LongInt): LongInt; cdecl; external FWLIB;
procedure fw_grid_set(grid: FwGrid; col: LongInt; row: LongInt; value: LongInt); cdecl; external FWLIB;
function fw_grid_is(grid: FwGrid; col: LongInt; row: LongInt; const chars: UTF8String): FwBool;
function fw_grid_inside(grid: FwGrid; col: LongInt; row: LongInt): FwBool; cdecl; external FWLIB;
function fw_grid_find_col(grid: FwGrid; const chars: UTF8String): LongInt;
function fw_grid_find_row(grid: FwGrid; const chars: UTF8String): LongInt;
function fw_grid_find_path(grid: FwGrid; from_col: LongInt; from_row: LongInt; to_col: LongInt; to_row: LongInt; const walkable: UTF8String; diagonal: FwBool): LongInt;
function fw_grid_find_path_fast(grid: FwGrid; from_col: LongInt; from_row: LongInt; to_col: LongInt; to_row: LongInt; const walkable: UTF8String; diagonal: FwBool): LongInt;
procedure fw_grid_prepare_paths(grid: FwGrid; const walkable: UTF8String; diagonal: FwBool);
procedure fw_grid_set_cluster_size(grid: FwGrid; cells: LongInt); cdecl; external FWLIB;
function fw_grid_to_data(grid: FwGrid; data: FwData; const path: UTF8String): FwBool;
function fw_grid_from_data(data: FwData; const path: UTF8String): FwGrid;
function fw_path_col(step: LongInt): LongInt; cdecl; external FWLIB;
function fw_path_row(step: LongInt): LongInt; cdecl; external FWLIB;
procedure fw_grid_set_shape(grid: FwGrid; shape: LongInt); cdecl; external FWLIB;
function fw_grid_shape(grid: FwGrid): LongInt; cdecl; external FWLIB;
procedure fw_grid_set_cell_size(grid: FwGrid; width: Single; height: Single); cdecl; external FWLIB;
procedure fw_grid_set_origin(grid: FwGrid; x: Single; y: Single); cdecl; external FWLIB;
function fw_grid_cell_x(grid: FwGrid; col: LongInt; row: LongInt): Single; cdecl; external FWLIB;
function fw_grid_cell_y(grid: FwGrid; col: LongInt; row: LongInt): Single; cdecl; external FWLIB;
function fw_grid_col_at(grid: FwGrid; x: Single; y: Single): LongInt; cdecl; external FWLIB;
function fw_grid_row_at(grid: FwGrid; x: Single; y: Single): LongInt; cdecl; external FWLIB;
function fw_grid_mouse_col(grid: FwGrid): LongInt; cdecl; external FWLIB;
function fw_grid_mouse_row(grid: FwGrid): LongInt; cdecl; external FWLIB;
procedure fw_grid_draw_cell(grid: FwGrid; col: LongInt; row: LongInt; color: FwColor; filled: FwBool); cdecl; external FWLIB;
function fw_grid_directions(grid: FwGrid): LongInt; cdecl; external FWLIB;
function fw_grid_neighbor_col(grid: FwGrid; col: LongInt; row: LongInt; dir: LongInt): LongInt; cdecl; external FWLIB;
function fw_grid_neighbor_row(grid: FwGrid; col: LongInt; row: LongInt; dir: LongInt): LongInt; cdecl; external FWLIB;
function fw_grid_distance(grid: FwGrid; col1: LongInt; row1: LongInt; col2: LongInt; row2: LongInt): LongInt; cdecl; external FWLIB;
function fw_grid_can_see(grid: FwGrid; col1: LongInt; row1: LongInt; col2: LongInt; row2: LongInt; const blockers: UTF8String): FwBool;
procedure fw_grid_set_cost(grid: FwGrid; const chars: UTF8String; cost: LongInt);
function fw_grid_cost(grid: FwGrid; col: LongInt; row: LongInt): LongInt; cdecl; external FWLIB;
function fw_path_cost(): Single; cdecl; external FWLIB;
function fw_path_step_cost(step: LongInt): Single; cdecl; external FWLIB;
function fw_path_steps_within(points: Single): LongInt; cdecl; external FWLIB;
function fw_grid_reach(grid: FwGrid; col: LongInt; row: LongInt; max_cost: Single; const walkable: UTF8String; diagonal: FwBool): LongInt;
function fw_reach_col(index: LongInt): LongInt; cdecl; external FWLIB;
function fw_reach_row(index: LongInt): LongInt; cdecl; external FWLIB;
function fw_reach_cost(col: LongInt; row: LongInt): Single; cdecl; external FWLIB;
function fw_reach_contains(col: LongInt; row: LongInt): FwBool; cdecl; external FWLIB;
function fw_grid_area_is(grid: FwGrid; col: LongInt; row: LongInt; cols: LongInt; rows: LongInt; const chars: UTF8String): FwBool;
procedure fw_grid_fill_area(grid: FwGrid; col: LongInt; row: LongInt; cols: LongInt; rows: LongInt; value: LongInt); cdecl; external FWLIB;
function fw_grid_draw_footprint(grid: FwGrid; col: LongInt; row: LongInt; cols: LongInt; rows: LongInt; const chars: UTF8String; ok: FwColor; bad: FwColor): FwBool;
procedure fw_grid_set_color(grid: FwGrid; const chars: UTF8String; color: FwColor);
procedure fw_grid_draw(grid: FwGrid); cdecl; external FWLIB;
function fw_grid_world_width(grid: FwGrid): Single; cdecl; external FWLIB;
function fw_grid_world_height(grid: FwGrid): Single; cdecl; external FWLIB;
procedure fw_grid_generate(grid: FwGrid; seed: LongWord; scale: Single; const chars: UTF8String);
procedure fw_grid_noise(grid: FwGrid; seed: LongWord; scale: Single; const chars: UTF8String);
procedure fw_grid_cave(grid: FwGrid; seed: LongWord; fill: Single; const wall: UTF8String; const floor_: UTF8String; steps: LongInt);
function fw_grid_dungeon(grid: FwGrid; seed: LongWord; rooms: LongInt; min_size: LongInt; max_size: LongInt; const wall: UTF8String; const floor_: UTF8String): LongInt;
function fw_room_count(): LongInt; cdecl; external FWLIB;
function fw_room_col(index: LongInt): LongInt; cdecl; external FWLIB;
function fw_room_row(index: LongInt): LongInt; cdecl; external FWLIB;
function fw_room_cols(index: LongInt): LongInt; cdecl; external FWLIB;
function fw_room_rows(index: LongInt): LongInt; cdecl; external FWLIB;
function fw_room_center_col(index: LongInt): LongInt; cdecl; external FWLIB;
function fw_room_center_row(index: LongInt): LongInt; cdecl; external FWLIB;
function fw_dungeon_reserve(cols: LongInt; rows: LongInt): LongInt; cdecl; external FWLIB;
procedure fw_dungeon_set_corridor_width(cells: LongInt); cdecl; external FWLIB;
function fw_room_reserved(index: LongInt): LongInt; cdecl; external FWLIB;
function fw_room_find_reserved(number: LongInt): LongInt; cdecl; external FWLIB;
function fw_grid_stamp(grid: FwGrid; piece: FwGrid; col: LongInt; row: LongInt; const skip: UTF8String): FwBool;
{ fw_scene.h }
procedure fw_scene_go(scene: LongInt); cdecl; external FWLIB;
function fw_scene_current(): LongInt; cdecl; external FWLIB;
function fw_scene_previous(): LongInt; cdecl; external FWLIB;
function fw_scene_entered(): FwBool; cdecl; external FWLIB;
function fw_scene_time(): Single; cdecl; external FWLIB;
function fw_scene_changing(): FwBool; cdecl; external FWLIB;
procedure fw_scene_set_fade(seconds: Single; color: FwColor); cdecl; external FWLIB;
procedure fw_scene_push(scene: LongInt); cdecl; external FWLIB;
procedure fw_scene_pop(); cdecl; external FWLIB;
function fw_scene_below(): LongInt; cdecl; external FWLIB;
{ fw_particles.h }
function fw_emitter_create(preset: LongInt): FwEmitter; cdecl; external FWLIB;
procedure fw_emitter_free(e: FwEmitter); cdecl; external FWLIB;
procedure fw_emitter_set_position(e: FwEmitter; x: Single; y: Single); cdecl; external FWLIB;
procedure fw_emitter_set_area(e: FwEmitter; w: Single; h: Single); cdecl; external FWLIB;
procedure fw_emitter_set_rate(e: FwEmitter; per_second: Single); cdecl; external FWLIB;
procedure fw_emitter_set_direction(e: FwEmitter; angle_deg: Single; spread_deg: Single); cdecl; external FWLIB;
procedure fw_emitter_set_speed(e: FwEmitter; min: Single; max: Single); cdecl; external FWLIB;
procedure fw_emitter_set_life(e: FwEmitter; min: Single; max: Single); cdecl; external FWLIB;
procedure fw_emitter_set_size(e: FwEmitter; start: Single; end_: Single); cdecl; external FWLIB;
procedure fw_emitter_set_colors(e: FwEmitter; start: FwColor; end_: FwColor); cdecl; external FWLIB;
procedure fw_emitter_set_gravity(e: FwEmitter; gx: Single; gy: Single); cdecl; external FWLIB;
procedure fw_emitter_set_texture(e: FwEmitter; tex: FwTexture); cdecl; external FWLIB;
procedure fw_emitter_set_additive(e: FwEmitter; additive: FwBool); cdecl; external FWLIB;
procedure fw_emitter_burst(e: FwEmitter; count: LongInt); cdecl; external FWLIB;
procedure fw_emitter_clear(e: FwEmitter); cdecl; external FWLIB;
function fw_emitter_count(e: FwEmitter): LongInt; cdecl; external FWLIB;
procedure fw_emitter_draw(e: FwEmitter); cdecl; external FWLIB;
{ fw_tween.h }
function fw_ease(ease: LongInt; t: Single): Single; cdecl; external FWLIB;
function fw_tween_create(from: Single; to_: Single; seconds: Single; ease: LongInt; repeat_: LongInt): FwTween; cdecl; external FWLIB;
procedure fw_tween_free(tween: FwTween); cdecl; external FWLIB;
function fw_tween_value(tween: FwTween): Single; cdecl; external FWLIB;
function fw_tween_progress(tween: FwTween): Single; cdecl; external FWLIB;
function fw_tween_done(tween: FwTween): FwBool; cdecl; external FWLIB;
procedure fw_tween_restart(tween: FwTween); cdecl; external FWLIB;
procedure fw_tween_set_delay(tween: FwTween; seconds: Single); cdecl; external FWLIB;
procedure fw_tween_set_range(tween: FwTween; from: Single; to_: Single); cdecl; external FWLIB;
{ fw_tilemap.h }
function fw_tilemap_load(const tmx_path: UTF8String): FwTilemap;
function fw_tilemap_load_ldtk(const ldtk_path: UTF8String; const level: UTF8String): FwTilemap;
procedure fw_tilemap_free(map: FwTilemap); cdecl; external FWLIB;
function fw_tilemap_width(map: FwTilemap): LongInt; cdecl; external FWLIB;
function fw_tilemap_height(map: FwTilemap): LongInt; cdecl; external FWLIB;
function fw_tilemap_cols(map: FwTilemap): LongInt; cdecl; external FWLIB;
function fw_tilemap_rows(map: FwTilemap): LongInt; cdecl; external FWLIB;
function fw_tilemap_tile_width(map: FwTilemap): LongInt; cdecl; external FWLIB;
function fw_tilemap_tile_height(map: FwTilemap): LongInt; cdecl; external FWLIB;
procedure fw_tilemap_draw(map: FwTilemap); cdecl; external FWLIB;
procedure fw_tilemap_draw_layer(map: FwTilemap; layer: LongInt); cdecl; external FWLIB;
procedure fw_tilemap_draw_layer_sorted(map: FwTilemap; layer: LongInt); cdecl; external FWLIB;
function fw_tilemap_is_isometric(map: FwTilemap): FwBool; cdecl; external FWLIB;
function fw_tilemap_layer_count(map: FwTilemap): LongInt; cdecl; external FWLIB;
function fw_tilemap_layer_find(map: FwTilemap; const name: UTF8String): LongInt;
function fw_tilemap_layer_name(map: FwTilemap; layer: LongInt): UTF8String;
procedure fw_tilemap_layer_set_visible(map: FwTilemap; layer: LongInt; visible: FwBool); cdecl; external FWLIB;
function fw_tilemap_get(map: FwTilemap; layer: LongInt; col: LongInt; row: LongInt): LongInt; cdecl; external FWLIB;
procedure fw_tilemap_set(map: FwTilemap; layer: LongInt; col: LongInt; row: LongInt; gid: LongInt); cdecl; external FWLIB;
function fw_tilemap_get_at(map: FwTilemap; layer: LongInt; world_x: Single; world_y: Single): LongInt; cdecl; external FWLIB;
function fw_tilemap_layer_to_grid(map: FwTilemap; layer: LongInt): FwGrid; cdecl; external FWLIB;
function fw_tilemap_object_count(map: FwTilemap): LongInt; cdecl; external FWLIB;
function fw_tilemap_object_find(map: FwTilemap; const name: UTF8String): LongInt;
function fw_tilemap_object_name(map: FwTilemap; index: LongInt): UTF8String;
function fw_tilemap_object_type(map: FwTilemap; index: LongInt): UTF8String;
function fw_tilemap_object_x(map: FwTilemap; index: LongInt): Single; cdecl; external FWLIB;
function fw_tilemap_object_y(map: FwTilemap; index: LongInt): Single; cdecl; external FWLIB;
function fw_tilemap_object_w(map: FwTilemap; index: LongInt): Single; cdecl; external FWLIB;
function fw_tilemap_object_h(map: FwTilemap; index: LongInt): Single; cdecl; external FWLIB;
function fw_tilemap_object_col(map: FwTilemap; index: LongInt): Single; cdecl; external FWLIB;
function fw_tilemap_object_row(map: FwTilemap; index: LongInt): Single; cdecl; external FWLIB;
function fw_tilemap_property(map: FwTilemap; const name: UTF8String): UTF8String;
function fw_tilemap_layer_property(map: FwTilemap; layer: LongInt; const name: UTF8String): UTF8String;
function fw_tilemap_object_property(map: FwTilemap; index: LongInt; const name: UTF8String): UTF8String;
function fw_tilemap_tile_property(map: FwTilemap; gid: LongInt; const name: UTF8String): UTF8String;
function fw_tilemap_tile_frame(map: FwTilemap; gid: LongInt): LongInt; cdecl; external FWLIB;
procedure fw_tilemap_set_tile_shape(map: FwTilemap; gid: LongInt; shape: LongInt); cdecl; external FWLIB;
function fw_tilemap_tile_shape(map: FwTilemap; gid: LongInt): LongInt; cdecl; external FWLIB;
{ fw_physics.h }
function fw_body_create(x: Single; y: Single; w: Single; h: Single): FwBody; cdecl; external FWLIB;
procedure fw_body_free(body: FwBody); cdecl; external FWLIB;
procedure fw_body_set_position(body: FwBody; x: Single; y: Single); cdecl; external FWLIB;
function fw_body_x(body: FwBody): Single; cdecl; external FWLIB;
function fw_body_y(body: FwBody): Single; cdecl; external FWLIB;
function fw_body_render_x(body: FwBody): Single; cdecl; external FWLIB;
function fw_body_render_y(body: FwBody): Single; cdecl; external FWLIB;
function fw_body_w(body: FwBody): Single; cdecl; external FWLIB;
function fw_body_h(body: FwBody): Single; cdecl; external FWLIB;
procedure fw_body_set_velocity(body: FwBody; vx: Single; vy: Single); cdecl; external FWLIB;
procedure fw_body_set_velocity_x(body: FwBody; vx: Single); cdecl; external FWLIB;
procedure fw_body_set_velocity_y(body: FwBody; vy: Single); cdecl; external FWLIB;
function fw_body_vx(body: FwBody): Single; cdecl; external FWLIB;
function fw_body_vy(body: FwBody): Single; cdecl; external FWLIB;
procedure fw_body_set_gravity(body: FwBody; gravity: Single; max_fall_speed: Single); cdecl; external FWLIB;
procedure fw_body_set_tilemap(body: FwBody; map: FwTilemap; solid_layer: LongInt; oneway_layer: LongInt); cdecl; external FWLIB;
procedure fw_body_drop_through(body: FwBody); cdecl; external FWLIB;
procedure fw_body_set_jump_assist(body: FwBody; coyote_seconds: Single; buffer_seconds: Single); cdecl; external FWLIB;
procedure fw_body_jump(body: FwBody; speed: Single); cdecl; external FWLIB;
procedure fw_body_cut_jump(body: FwBody; factor: Single); cdecl; external FWLIB;
function fw_body_jumped(body: FwBody): FwBool; cdecl; external FWLIB;
procedure fw_body_set_ladder_layer(body: FwBody; layer: LongInt); cdecl; external FWLIB;
function fw_body_on_ladder(body: FwBody): FwBool; cdecl; external FWLIB;
function fw_body_ladder_x(body: FwBody): Single; cdecl; external FWLIB;
procedure fw_body_set_climbing(body: FwBody; climbing: FwBool); cdecl; external FWLIB;
function fw_body_is_climbing(body: FwBody): FwBool; cdecl; external FWLIB;
procedure fw_body_dash(body: FwBody; vx: Single; vy: Single; seconds: Single); cdecl; external FWLIB;
function fw_body_is_dashing(body: FwBody): FwBool; cdecl; external FWLIB;
function fw_body_on_slope(body: FwBody): FwBool; cdecl; external FWLIB;
function fw_body_on_floor(body: FwBody): FwBool; cdecl; external FWLIB;
function fw_body_on_ceiling(body: FwBody): FwBool; cdecl; external FWLIB;
function fw_body_on_wall(body: FwBody): FwBool; cdecl; external FWLIB;
function fw_body_overlaps(a: FwBody; b: FwBody): FwBool; cdecl; external FWLIB;
{ fw_collision.h }
procedure fw_body_set_solid(body: FwBody; mode: LongInt); cdecl; external FWLIB;
procedure fw_body_set_layers(body: FwBody; layer: LongWord; mask: LongWord); cdecl; external FWLIB;
procedure fw_body_set_tag(body: FwBody; tag: LongInt); cdecl; external FWLIB;
function fw_body_tag(body: FwBody): LongInt; cdecl; external FWLIB;
function fw_body_ground(body: FwBody): FwBody; cdecl; external FWLIB;
function fw_body_contact_count(body: FwBody): LongInt; cdecl; external FWLIB;
function fw_body_contact(body: FwBody; index: LongInt): FwBody; cdecl; external FWLIB;
function fw_body_contact_began(body: FwBody; index: LongInt): FwBool; cdecl; external FWLIB;
function fw_body_find_contact(body: FwBody; tag: LongInt): FwBody; cdecl; external FWLIB;
function fw_body_touching(a: FwBody; b: FwBody): FwBool; cdecl; external FWLIB;
{ fw_action.h }
procedure fw_action_bind_key(const action: UTF8String; key: LongInt);
procedure fw_action_bind_mouse(const action: UTF8String; button: LongInt);
procedure fw_action_bind_pad(const action: UTF8String; button: LongInt);
procedure fw_action_bind_axis(const action: UTF8String; axis: LongInt; direction: Single);
procedure fw_action_bind_wheel(const action: UTF8String; direction: Single);
procedure fw_action_bind_mouse_mod(const action: UTF8String; button: LongInt; modifier_key: LongInt);
procedure fw_action_clear(const action: UTF8String);
function fw_action_binding_count(const action: UTF8String): LongInt;
function fw_action_down(const action: UTF8String): FwBool;
function fw_action_pressed(const action: UTF8String): FwBool;
function fw_action_released(const action: UTF8String): FwBool;
function fw_action_value(const action: UTF8String): Single;
function fw_action_axis(const negative: UTF8String; const positive: UTF8String): Single;
function fw_action_held_time(const action: UTF8String): Single;
function fw_action_held(const action: UTF8String; seconds: Single): FwBool;
function fw_action_tapped(const action: UTF8String; max_seconds: Single): FwBool;
function fw_action_double(const action: UTF8String; window_seconds: Single): FwBool;
function fw_action_count(): LongInt; cdecl; external FWLIB;
function fw_action_name(index: LongInt): UTF8String;
function fw_action_binding_name(const action: UTF8String; index: LongInt): UTF8String;
function fw_action_get_bindings(const action: UTF8String): UTF8String;
function fw_action_set_bindings(const action: UTF8String; const text: UTF8String): FwBool;
procedure fw_action_listen(const action: UTF8String);
function fw_action_listening(): UTF8String;
procedure fw_action_listen_cancel(); cdecl; external FWLIB;
function fw_key_name(key: LongInt): UTF8String;
function fw_mouse_button_name(button: LongInt): UTF8String;
function fw_pad_button_name(button: LongInt): UTF8String;
{ fw_anim.h }
function fw_anim_create(sheet: FwTexture; frame_w: LongInt; frame_h: LongInt): FwAnimator; cdecl; external FWLIB;
procedure fw_anim_free(anim: FwAnimator); cdecl; external FWLIB;
procedure fw_anim_add(anim: FwAnimator; const name: UTF8String; first_frame: LongInt; frame_count: LongInt; fps: Single; loop: FwBool);
procedure fw_anim_add_frames(anim: FwAnimator; const name: UTF8String; const frames: UTF8String; fps: Single; loop: FwBool);
procedure fw_anim_play(anim: FwAnimator; const name: UTF8String);
procedure fw_anim_restart(anim: FwAnimator); cdecl; external FWLIB;
procedure fw_anim_sync(follower: FwAnimator; leader: FwAnimator); cdecl; external FWLIB;
procedure fw_anim_set_speed(anim: FwAnimator; multiplier: Single); cdecl; external FWLIB;
procedure fw_anim_set_progress(anim: FwAnimator; progress: Single); cdecl; external FWLIB;
function fw_anim_progress(anim: FwAnimator): Single; cdecl; external FWLIB;
function fw_anim_length(anim: FwAnimator): Single; cdecl; external FWLIB;
function fw_anim_current(anim: FwAnimator): UTF8String;
function fw_anim_finished(anim: FwAnimator): FwBool; cdecl; external FWLIB;
function fw_anim_frame(anim: FwAnimator): LongInt; cdecl; external FWLIB;
procedure fw_anim_draw(anim: FwAnimator; x: Single; y: Single; flip: LongInt); cdecl; external FWLIB;
function fw_anim_attach(base: FwAnimator; part: FwAnimator; depth: LongInt): FwBool; cdecl; external FWLIB;
procedure fw_anim_detach(base: FwAnimator; part: FwAnimator); cdecl; external FWLIB;
procedure fw_anim_detach_all(base: FwAnimator); cdecl; external FWLIB;
function fw_anim_attached_count(base: FwAnimator): LongInt; cdecl; external FWLIB;
procedure fw_anim_set_tint(anim: FwAnimator; color: FwColor); cdecl; external FWLIB;
function fw_anim_tint(anim: FwAnimator): FwColor; cdecl; external FWLIB;
procedure fw_anim_set_scale(anim: FwAnimator; scale: Single); cdecl; external FWLIB;
function fw_anim_scale(anim: FwAnimator): Single; cdecl; external FWLIB;
procedure fw_anim_set_origin(anim: FwAnimator; x: Single; y: Single); cdecl; external FWLIB;
function fw_anim_origin_x(anim: FwAnimator): Single; cdecl; external FWLIB;
function fw_anim_origin_y(anim: FwAnimator): Single; cdecl; external FWLIB;
function fw_anim_frame_width(anim: FwAnimator): LongInt; cdecl; external FWLIB;
function fw_anim_frame_height(anim: FwAnimator): LongInt; cdecl; external FWLIB;
procedure fw_anim_set_loop(anim: FwAnimator; const name: UTF8String; loop: FwBool);
function fw_anim_frame_index(anim: FwAnimator): LongInt; cdecl; external FWLIB;
function fw_anim_frame_changed(anim: FwAnimator): FwBool; cdecl; external FWLIB;
function fw_anim_load_aseprite(const json_path: UTF8String): FwAnimator;
function fw_anim_create_from_data(sheet: FwTexture; data: FwData; const path: UTF8String): FwAnimator;
function fw_anim_copy(anim: FwAnimator): FwAnimator; cdecl; external FWLIB;
function fw_anim_slice_has(anim: FwAnimator; const name: UTF8String): FwBool;
function fw_anim_slice_x(anim: FwAnimator; const name: UTF8String): Single;
function fw_anim_slice_y(anim: FwAnimator; const name: UTF8String): Single;
function fw_anim_slice_w(anim: FwAnimator; const name: UTF8String): Single;
function fw_anim_slice_h(anim: FwAnimator; const name: UTF8String): Single;
procedure fw_anim_set_directions(anim: FwAnimator; const row_order: UTF8String);
procedure fw_anim_add_directional(anim: FwAnimator; const name: UTF8String; first_row: LongInt; first_col: LongInt; frame_count: LongInt; fps: Single; loop: FwBool);
procedure fw_anim_face(anim: FwAnimator; dx: Single; dy: Single); cdecl; external FWLIB;
procedure fw_anim_set_angle(anim: FwAnimator; degrees: Single); cdecl; external FWLIB;
procedure fw_anim_set_direction(anim: FwAnimator; dir: LongInt); cdecl; external FWLIB;
function fw_anim_direction(anim: FwAnimator): LongInt; cdecl; external FWLIB;
function fw_anim_flip(anim: FwAnimator): LongInt; cdecl; external FWLIB;
{ fw_debug.h }
procedure fw_debug_set_enabled(enabled: FwBool); cdecl; external FWLIB;
function fw_debug_is_enabled(): FwBool; cdecl; external FWLIB;
procedure fw_debug_set_key(key: LongInt); cdecl; external FWLIB;
{ fw_ui.h }
procedure fw_ui_set_font(font: FwFont); cdecl; external FWLIB;
procedure fw_ui_set_color(slot: LongInt; color: FwColor); cdecl; external FWLIB;
procedure fw_ui_set_image(slot: LongInt; tex: FwTexture; src_x: Single; src_y: Single; src_w: Single; src_h: Single; border: Single); cdecl; external FWLIB;
procedure fw_ui_begin(const title: UTF8String; x: Single; y: Single; width: Single);
procedure fw_ui_end(); cdecl; external FWLIB;
procedure fw_ui_columns(count: LongInt); cdecl; external FWLIB;
function fw_ui_row_height(): Single; cdecl; external FWLIB;
procedure fw_ui_space(pixels: Single); cdecl; external FWLIB;
function fw_ui_window_begin(const title: UTF8String; x: Single; y: Single; width: Single): FwBool;
procedure fw_ui_scroll_begin(height: Single); cdecl; external FWLIB;
procedure fw_ui_scroll_end(); cdecl; external FWLIB;
procedure fw_ui_scroll_to_bottom(); cdecl; external FWLIB;
procedure fw_ui_label(const text: UTF8String);
procedure fw_ui_separator(); cdecl; external FWLIB;
procedure fw_ui_progress(value: Single); cdecl; external FWLIB;
function fw_ui_button(const text: UTF8String): FwBool;
function fw_ui_checkbox(const text: UTF8String; value: FwBool): FwBool;
function fw_ui_slider(const text: UTF8String; value: Single; min: Single; max: Single): Single;
function fw_ui_choice(const text: UTF8String; index: LongInt; const options: UTF8String): LongInt;
function fw_ui_text(const label_: UTF8String; const value: UTF8String; max_chars: LongInt): UTF8String;
procedure fw_ui_paragraph(const text: UTF8String);
procedure fw_ui_image(tex: FwTexture; src_x: Single; src_y: Single; src_w: Single; src_h: Single; w: Single; h: Single); cdecl; external FWLIB;
function fw_ui_button_image(tex: FwTexture; src_x: Single; src_y: Single; src_w: Single; src_h: Single; const text: UTF8String): FwBool;
function fw_ui_list(selected: LongInt; const items: UTF8String; rows: LongInt): LongInt;
procedure fw_ui_tooltip(const text: UTF8String);
procedure fw_tooltip(const text: UTF8String);
function fw_ui_is_hovered(): FwBool; cdecl; external FWLIB;
function fw_ui_is_editing(): FwBool; cdecl; external FWLIB;
function fw_ui_focus(): LongInt; cdecl; external FWLIB;
procedure fw_ui_set_focus(index: LongInt); cdecl; external FWLIB;
{ fw_entity.h }
function fw_entity_create(x: Single; y: Single; w: Single; h: Single): FwEntity; cdecl; external FWLIB;
procedure fw_entity_destroy(entity: FwEntity); cdecl; external FWLIB;
function fw_entity_exists(entity: FwEntity): FwBool; cdecl; external FWLIB;
function fw_entity_count(const tag: UTF8String): LongInt;
procedure fw_entity_set_name(entity: FwEntity; const name: UTF8String);
function fw_entity_name(entity: FwEntity): UTF8String;
function fw_entity_find(const name: UTF8String): FwEntity;
procedure fw_entity_set_position(entity: FwEntity; x: Single; y: Single); cdecl; external FWLIB;
procedure fw_entity_set_size(entity: FwEntity; w: Single; h: Single); cdecl; external FWLIB;
function fw_entity_x(entity: FwEntity): Single; cdecl; external FWLIB;
function fw_entity_y(entity: FwEntity): Single; cdecl; external FWLIB;
function fw_entity_w(entity: FwEntity): Single; cdecl; external FWLIB;
function fw_entity_h(entity: FwEntity): Single; cdecl; external FWLIB;
function fw_entity_render_x(entity: FwEntity): Single; cdecl; external FWLIB;
function fw_entity_render_y(entity: FwEntity): Single; cdecl; external FWLIB;
procedure fw_entity_add_tag(entity: FwEntity; const tag: UTF8String);
procedure fw_entity_remove_tag(entity: FwEntity; const tag: UTF8String);
function fw_entity_has_tag(entity: FwEntity; const tag: UTF8String): FwBool;
procedure fw_entity_set(entity: FwEntity; const key: UTF8String; value: Single);
function fw_entity_get(entity: FwEntity; const key: UTF8String): Single;
function fw_entity_add(entity: FwEntity; const key: UTF8String; amount: Single): Single;
function fw_entity_has(entity: FwEntity; const key: UTF8String): FwBool;
procedure fw_entity_attach_body(entity: FwEntity; body: FwBody); cdecl; external FWLIB;
procedure fw_entity_attach_anim(entity: FwEntity; anim: FwAnimator); cdecl; external FWLIB;
procedure fw_entity_attach_emitter(entity: FwEntity; emitter: FwEmitter); cdecl; external FWLIB;
function fw_entity_body(entity: FwEntity): FwBody; cdecl; external FWLIB;
function fw_entity_anim(entity: FwEntity): FwAnimator; cdecl; external FWLIB;
function fw_entity_emitter(entity: FwEntity): FwEmitter; cdecl; external FWLIB;
function fw_entity_next(after: FwEntity; const tag: UTF8String): FwEntity;
function fw_entity_query_rect(x: Single; y: Single; w: Single; h: Single; const tag: UTF8String): LongInt;
function fw_entity_query_radius(x: Single; y: Single; radius: Single; const tag: UTF8String): LongInt;
function fw_entity_query_result(index: LongInt): FwEntity; cdecl; external FWLIB;
function fw_entity_nearest(x: Single; y: Single; const tag: UTF8String; max_distance: Single): FwEntity;
procedure fw_entity_set_cell_size(pixels: Single); cdecl; external FWLIB;
function fw_entity_to_data(data: FwData; const path: UTF8String; const tag: UTF8String): LongInt;
function fw_entity_from_data(data: FwData; const path: UTF8String): LongInt;
{ fw_data.h }
function fw_data_create(): FwData; cdecl; external FWLIB;
function fw_data_load(const path: UTF8String): FwData;
function fw_data_parse(const json_text: UTF8String): FwData;
function fw_data_save(data: FwData; const path: UTF8String): FwBool;
function fw_data_to_text(data: FwData): UTF8String;
procedure fw_data_free(data: FwData); cdecl; external FWLIB;
procedure fw_data_set_number(data: FwData; const path: UTF8String; value: Double);
procedure fw_data_set_text(data: FwData; const path: UTF8String; const value: UTF8String);
procedure fw_data_set_bool(data: FwData; const path: UTF8String; value: FwBool);
procedure fw_data_set_list(data: FwData; const path: UTF8String);
procedure fw_data_set_object(data: FwData; const path: UTF8String);
procedure fw_data_remove(data: FwData; const path: UTF8String);
function fw_data_copy(to_: FwData; const to_path: UTF8String; from: FwData; const from_path: UTF8String): FwBool;
function fw_data_get_number(data: FwData; const path: UTF8String; default_value: Double): Double;
function fw_data_get_text(data: FwData; const path: UTF8String; const default_value: UTF8String): UTF8String;
function fw_data_get_bool(data: FwData; const path: UTF8String; default_value: FwBool): FwBool;
function fw_data_has(data: FwData; const path: UTF8String): FwBool;
function fw_data_type(data: FwData; const path: UTF8String): LongInt;
function fw_data_count(data: FwData; const path: UTF8String): LongInt;
function fw_data_key(data: FwData; const path: UTF8String; index: LongInt): UTF8String;
{ fw_sort.h }
procedure fw_sort_begin(); cdecl; external FWLIB;
procedure fw_sort_depth(depth: Single); cdecl; external FWLIB;
procedure fw_sort_end(); cdecl; external FWLIB;
function fw_sort_is_active(): FwBool; cdecl; external FWLIB;
{ fw_fog.h }
function fw_fog_create(grid: FwGrid): FwFog; cdecl; external FWLIB;
procedure fw_fog_free(fog: FwFog); cdecl; external FWLIB;
procedure fw_fog_set_blockers(fog: FwFog; const chars: UTF8String);
procedure fw_fog_begin(fog: FwFog); cdecl; external FWLIB;
procedure fw_fog_reveal(fog: FwFog; col: LongInt; row: LongInt; radius: LongInt); cdecl; external FWLIB;
procedure fw_fog_reveal_all(fog: FwFog); cdecl; external FWLIB;
procedure fw_fog_reset(fog: FwFog); cdecl; external FWLIB;
function fw_fog_state(fog: FwFog; col: LongInt; row: LongInt): LongInt; cdecl; external FWLIB;
procedure fw_fog_set_state(fog: FwFog; col: LongInt; row: LongInt; state: LongInt); cdecl; external FWLIB;
function fw_fog_is_visible(fog: FwFog; col: LongInt; row: LongInt): FwBool; cdecl; external FWLIB;
function fw_fog_is_visible_at(fog: FwFog; x: Single; y: Single): FwBool; cdecl; external FWLIB;
function fw_fog_count(fog: FwFog; state: LongInt): LongInt; cdecl; external FWLIB;
function fw_fog_to_data(fog: FwFog; data: FwData; const path: UTF8String): FwBool;
function fw_fog_from_data(fog: FwFog; data: FwData; const path: UTF8String): FwBool;
procedure fw_fog_set_colors(fog: FwFog; hidden: FwColor; seen: FwColor); cdecl; external FWLIB;
procedure fw_fog_draw(fog: FwFog); cdecl; external FWLIB;
{ fw_minimap.h }
procedure fw_minimap_draw(grid: FwGrid; fog: FwFog; x: Single; y: Single; width: Single; height: Single); cdecl; external FWLIB;
function fw_minimap_is_hovered(): FwBool; cdecl; external FWLIB;
function fw_minimap_mouse_x(): Single; cdecl; external FWLIB;
function fw_minimap_mouse_y(): Single; cdecl; external FWLIB;
procedure fw_minimap_set_colors(background: FwColor; border: FwColor; view: FwColor); cdecl; external FWLIB;
procedure fw_minimap_draw_overlay(grid: FwGrid; fog: FwFog; center_x: Single; center_y: Single; scale: Single; const walls: UTF8String; color: FwColor);
{ fw_flow.h }
function fw_flow_create(grid: FwGrid): FwFlow; cdecl; external FWLIB;
procedure fw_flow_free(flow: FwFlow); cdecl; external FWLIB;
function fw_flow_build(flow: FwFlow; target_col: LongInt; target_row: LongInt; const walkable: UTF8String; diagonal: FwBool): FwBool;
function fw_flow_rebuild(flow: FwFlow): FwBool; cdecl; external FWLIB;
function fw_flow_dir_x(flow: FwFlow; x: Single; y: Single): Single; cdecl; external FWLIB;
function fw_flow_dir_y(flow: FwFlow; x: Single; y: Single): Single; cdecl; external FWLIB;
function fw_flow_distance(flow: FwFlow; x: Single; y: Single): Single; cdecl; external FWLIB;
function fw_flow_target_col(flow: FwFlow): LongInt; cdecl; external FWLIB;
function fw_flow_target_row(flow: FwFlow): LongInt; cdecl; external FWLIB;
procedure fw_flow_draw(flow: FwFlow; color: FwColor); cdecl; external FWLIB;
{ fw_select.h }
function fw_select_update(const selectable_tag: UTF8String): FwBool;
procedure fw_select_draw(color: FwColor); cdecl; external FWLIB;
function fw_select_is_dragging(): FwBool; cdecl; external FWLIB;
function fw_select_count(): LongInt; cdecl; external FWLIB;
procedure fw_select_clear(); cdecl; external FWLIB;
procedure fw_select_add(entity: FwEntity); cdecl; external FWLIB;
procedure fw_select_set_tag(const tag: UTF8String);
procedure fw_select_set_group_keys(enabled: FwBool); cdecl; external FWLIB;
procedure fw_select_group_save(group: LongInt); cdecl; external FWLIB;
function fw_select_group_load(group: LongInt): LongInt; cdecl; external FWLIB;
function fw_formation_x(index: LongInt; count: LongInt; x: Single; spacing: Single): Single; cdecl; external FWLIB;
function fw_formation_y(index: LongInt; count: LongInt; y: Single; spacing: Single): Single; cdecl; external FWLIB;
{ fw_light.h }
procedure fw_light_set_ambient(color: FwColor); cdecl; external FWLIB;
procedure fw_light_set_shadows(enabled: FwBool); cdecl; external FWLIB;
procedure fw_light_add(x: Single; y: Single; radius: Single; color: FwColor); cdecl; external FWLIB;
procedure fw_light_add_cone(x: Single; y: Single; radius: Single; color: FwColor; angle_deg: Single; spread_deg: Single); cdecl; external FWLIB;
procedure fw_light_add_occluder(x: Single; y: Single; w: Single; h: Single); cdecl; external FWLIB;
procedure fw_light_add_occluder_grid(grid: FwGrid; const chars: UTF8String);
procedure fw_light_draw(); cdecl; external FWLIB;
function fw_light_level(x: Single; y: Single): Single; cdecl; external FWLIB;
procedure fw_light_normals_begin(); cdecl; external FWLIB;
procedure fw_light_normals_end(); cdecl; external FWLIB;
procedure fw_light_set_height(pixels: Single); cdecl; external FWLIB;
procedure fw_light_set_relief(strength: Single); cdecl; external FWLIB;
function fw_light_relief_supported(): FwBool; cdecl; external FWLIB;
function fw_texture_normal_map(tex: FwTexture; strength: Single): FwTexture; cdecl; external FWLIB;
{ fw_popup.h }
procedure fw_popup_add(x: Single; y: Single; const text: UTF8String; color: FwColor);
procedure fw_popup_add_ex(x: Single; y: Single; const text: UTF8String; color: FwColor; scale: Single);
procedure fw_popup_draw(); cdecl; external FWLIB;
procedure fw_popup_clear(); cdecl; external FWLIB;
function fw_popup_count(): LongInt; cdecl; external FWLIB;
procedure fw_popup_set_font(font: FwFont); cdecl; external FWLIB;
procedure fw_popup_set_motion(duration: Single; rise: Single; spread: Single; gravity: Single); cdecl; external FWLIB;
{ fw_inventory.h }
procedure fw_item_set_size(item: LongInt; cols: LongInt; rows: LongInt); cdecl; external FWLIB;
procedure fw_item_set_kind(item: LongInt; kind: LongInt); cdecl; external FWLIB;
function fw_item_cols(item: LongInt): LongInt; cdecl; external FWLIB;
function fw_item_rows(item: LongInt): LongInt; cdecl; external FWLIB;
function fw_item_kind(item: LongInt): LongInt; cdecl; external FWLIB;
procedure fw_item_set_durability(item: LongInt; max: Single); cdecl; external FWLIB;
procedure fw_item_set_durability_left(item: LongInt; left: Single); cdecl; external FWLIB;
function fw_item_durability(item: LongInt): Single; cdecl; external FWLIB;
function fw_item_max_durability(item: LongInt): Single; cdecl; external FWLIB;
function fw_item_condition(item: LongInt): Single; cdecl; external FWLIB;
function fw_item_is_broken(item: LongInt): FwBool; cdecl; external FWLIB;
function fw_item_wear(item: LongInt; amount: Single): FwBool; cdecl; external FWLIB;
function fw_item_repair(item: LongInt; amount: Single): Single; cdecl; external FWLIB;
procedure fw_item_set_prop(item: LongInt; const name: UTF8String; value: Single);
function fw_item_add_prop(item: LongInt; const name: UTF8String; amount: Single): Single;
function fw_item_prop(item: LongInt; const name: UTF8String; default_value: Single): Single;
function fw_item_has_prop(item: LongInt; const name: UTF8String): FwBool;
procedure fw_item_remove_prop(item: LongInt; const name: UTF8String);
function fw_item_prop_count(item: LongInt): LongInt; cdecl; external FWLIB;
function fw_item_prop_name(item: LongInt; index: LongInt): UTF8String;
procedure fw_item_clear_props(item: LongInt); cdecl; external FWLIB;
procedure fw_item_set_name(item: LongInt; const name: UTF8String);
function fw_item_name(item: LongInt): UTF8String;
function fw_inv_create(cols: LongInt; rows: LongInt): FwInventory; cdecl; external FWLIB;
procedure fw_inv_free(inv: FwInventory); cdecl; external FWLIB;
procedure fw_inv_set_layout(inv: FwInventory; x: Single; y: Single; cell_size: Single); cdecl; external FWLIB;
procedure fw_inv_set_single(inv: FwInventory; single: FwBool); cdecl; external FWLIB;
procedure fw_inv_set_accept(inv: FwInventory; kinds: LongWord); cdecl; external FWLIB;
function fw_inv_add(inv: FwInventory; item: LongInt): FwBool; cdecl; external FWLIB;
function fw_inv_place(inv: FwInventory; item: LongInt; col: LongInt; row: LongInt): FwBool; cdecl; external FWLIB;
function fw_inv_can_place(inv: FwInventory; item: LongInt; col: LongInt; row: LongInt): FwBool; cdecl; external FWLIB;
function fw_inv_remove(inv: FwInventory; item: LongInt): FwBool; cdecl; external FWLIB;
procedure fw_inv_clear(inv: FwInventory); cdecl; external FWLIB;
function fw_inv_contains(inv: FwInventory; item: LongInt): FwBool; cdecl; external FWLIB;
function fw_inv_item_at(inv: FwInventory; col: LongInt; row: LongInt): LongInt; cdecl; external FWLIB;
function fw_inv_count(inv: FwInventory): LongInt; cdecl; external FWLIB;
function fw_inv_item(inv: FwInventory; index: LongInt): LongInt; cdecl; external FWLIB;
function fw_inv_to_data(inv: FwInventory; data: FwData; const path: UTF8String): FwBool;
function fw_inv_from_data(inv: FwInventory; data: FwData; const path: UTF8String): FwBool;
function fw_inv_item_col(inv: FwInventory; item: LongInt): LongInt; cdecl; external FWLIB;
function fw_inv_item_row(inv: FwInventory; item: LongInt): LongInt; cdecl; external FWLIB;
function fw_inv_item_x(inv: FwInventory; item: LongInt): Single; cdecl; external FWLIB;
function fw_inv_item_y(inv: FwInventory; item: LongInt): Single; cdecl; external FWLIB;
function fw_inv_item_w(inv: FwInventory; item: LongInt): Single; cdecl; external FWLIB;
function fw_inv_item_h(inv: FwInventory; item: LongInt): Single; cdecl; external FWLIB;
function fw_inv_update(inv: FwInventory): LongInt; cdecl; external FWLIB;
function fw_inv_is_hovered(inv: FwInventory): FwBool; cdecl; external FWLIB;
function fw_inv_hovered_item(inv: FwInventory): LongInt; cdecl; external FWLIB;
function fw_inv_drop_result(inv: FwInventory): LongInt; cdecl; external FWLIB;
function fw_inv_held(): LongInt; cdecl; external FWLIB;
function fw_inv_held_x(): Single; cdecl; external FWLIB;
function fw_inv_held_y(): Single; cdecl; external FWLIB;
procedure fw_inv_hold(item: LongInt); cdecl; external FWLIB;
function fw_inv_release(): LongInt; cdecl; external FWLIB;
function fw_inv_return_held(): FwBool; cdecl; external FWLIB;
procedure fw_inv_draw(inv: FwInventory); cdecl; external FWLIB;
procedure fw_inv_set_colors(slot: FwColor; item: FwColor; ok: FwColor; bad: FwColor); cdecl; external FWLIB;
{ fw_combat.h }
procedure fw_move_set(move: LongInt; kind: LongInt; windup: Single; active: Single; recovery: Single); cdecl; external FWLIB;
procedure fw_move_set_cost(move: LongInt; resource: LongInt; amount: Single); cdecl; external FWLIB;
procedure fw_move_set_damage(move: LongInt; damage: Single; poise_damage: Single); cdecl; external FWLIB;
procedure fw_move_set_low(move: LongInt; low: FwBool); cdecl; external FWLIB;
procedure fw_move_set_unblockable(move: LongInt; unblockable: FwBool); cdecl; external FWLIB;
function fw_fighter_create(health: Single): FwFighter; cdecl; external FWLIB;
procedure fw_fighter_free(fighter: FwFighter); cdecl; external FWLIB;
procedure fw_fighter_set_position(fighter: FwFighter; x: Single; y: Single); cdecl; external FWLIB;
procedure fw_fighter_set_facing(fighter: FwFighter; degrees: Single); cdecl; external FWLIB;
function fw_fighter_facing(fighter: FwFighter): Single; cdecl; external FWLIB;
function fw_fighter_health(fighter: FwFighter): Single; cdecl; external FWLIB;
function fw_fighter_max_health(fighter: FwFighter): Single; cdecl; external FWLIB;
procedure fw_fighter_heal(fighter: FwFighter; amount: Single); cdecl; external FWLIB;
function fw_fighter_is_dead(fighter: FwFighter): FwBool; cdecl; external FWLIB;
procedure fw_fighter_set_resource(fighter: FwFighter; resource: LongInt; max: Single; regen: Single; delay: Single); cdecl; external FWLIB;
function fw_fighter_resource(fighter: FwFighter; resource: LongInt): Single; cdecl; external FWLIB;
function fw_fighter_resource_max(fighter: FwFighter; resource: LongInt): Single; cdecl; external FWLIB;
function fw_fighter_spend(fighter: FwFighter; resource: LongInt; amount: Single): FwBool; cdecl; external FWLIB;
function fw_fighter_start(fighter: FwFighter; move: LongInt): FwBool; cdecl; external FWLIB;
function fw_fighter_phase(fighter: FwFighter): LongInt; cdecl; external FWLIB;
function fw_fighter_move(fighter: FwFighter): LongInt; cdecl; external FWLIB;
function fw_fighter_phase_progress(fighter: FwFighter): Single; cdecl; external FWLIB;
function fw_fighter_entered(fighter: FwFighter; phase: LongInt): FwBool; cdecl; external FWLIB;
function fw_fighter_is_free(fighter: FwFighter): FwBool; cdecl; external FWLIB;
procedure fw_fighter_set_blocking(fighter: FwFighter; blocking: FwBool); cdecl; external FWLIB;
function fw_fighter_is_blocking(fighter: FwFighter): FwBool; cdecl; external FWLIB;
procedure fw_fighter_set_guard(fighter: FwFighter; arc: Single; keep: Single); cdecl; external FWLIB;
procedure fw_fighter_set_weak_spot(fighter: FwFighter; angle: Single; arc: Single; multiplier: Single); cdecl; external FWLIB;
procedure fw_fighter_set_stagger(fighter: FwFighter; seconds: Single; critical: Single); cdecl; external FWLIB;
procedure fw_fighter_stagger(fighter: FwFighter); cdecl; external FWLIB;
function fw_fighter_hit(attacker: FwFighter; target: FwFighter): LongInt; cdecl; external FWLIB;
function fw_fighter_damage(target: FwFighter; from_x: Single; from_y: Single; damage: Single; poise_damage: Single; low: FwBool): LongInt; cdecl; external FWLIB;
function fw_fighter_last_damage(fighter: FwFighter): Single; cdecl; external FWLIB;
function fw_fighter_last_multiplier(fighter: FwFighter): Single; cdecl; external FWLIB;
procedure fw_move_set_cooldown(move: LongInt; seconds: Single); cdecl; external FWLIB;
function fw_fighter_cooldown(fighter: FwFighter; move: LongInt): Single; cdecl; external FWLIB;
procedure fw_move_set_knockback(move: LongInt; distance: Single); cdecl; external FWLIB;
procedure fw_fighter_push(fighter: FwFighter; dir_x: Single; dir_y: Single; distance: Single); cdecl; external FWLIB;
function fw_fighter_push_x(fighter: FwFighter): Single; cdecl; external FWLIB;
function fw_fighter_push_y(fighter: FwFighter): Single; cdecl; external FWLIB;
procedure fw_fighter_set_attack_multiplier(fighter: FwFighter; multiplier: Single); cdecl; external FWLIB;
procedure fw_fighter_set_armor(fighter: FwFighter; reduction: Single); cdecl; external FWLIB;
{ fw_stats.h }
function fw_stats_create(): FwStats; cdecl; external FWLIB;
procedure fw_stats_free(stats: FwStats); cdecl; external FWLIB;
procedure fw_stats_set_base(stats: FwStats; const stat: UTF8String; value: Single);
function fw_stats_base(stats: FwStats; const stat: UTF8String): Single;
function fw_stats_get(stats: FwStats; const stat: UTF8String): Single;
procedure fw_stats_add(stats: FwStats; const source: UTF8String; const stat: UTF8String; add: Single; percent: Single; seconds: Single);
procedure fw_stats_remove(stats: FwStats; const source: UTF8String);
function fw_stats_has(stats: FwStats; const source: UTF8String): FwBool;
function fw_stats_time_left(stats: FwStats; const source: UTF8String): Single;
function fw_stats_source_count(stats: FwStats): LongInt; cdecl; external FWLIB;
function fw_stats_source_name(stats: FwStats; index: LongInt): UTF8String;
function fw_stats_to_data(stats: FwStats; data: FwData; const path: UTF8String): FwBool;
function fw_stats_from_data(stats: FwStats; data: FwData; const path: UTF8String): FwBool;
{ fw_dialog.h }
function fw_dialog_create(): FwDialog; cdecl; external FWLIB;
procedure fw_dialog_free(dialog: FwDialog); cdecl; external FWLIB;
function fw_dialog_load(dialog: FwDialog; data: FwData; const path: UTF8String): FwBool;
procedure fw_dialog_add_node(dialog: FwDialog; const node: UTF8String; const speaker: UTF8String; const text: UTF8String);
procedure fw_dialog_add_choice(dialog: FwDialog; const node: UTF8String; const text: UTF8String; const to_: UTF8String; const condition: UTF8String; const actions: UTF8String);
procedure fw_dialog_add_next(dialog: FwDialog; const node: UTF8String; const to_: UTF8String; const condition: UTF8String);
procedure fw_dialog_set_actions(dialog: FwDialog; const node: UTF8String; const actions: UTF8String);
function fw_dialog_has_node(dialog: FwDialog; const node: UTF8String): FwBool;
function fw_dialog_check_all(dialog: FwDialog): LongInt; cdecl; external FWLIB;
function fw_dialog_variables(dialog: FwDialog): FwData; cdecl; external FWLIB;
procedure fw_dialog_set_variables(dialog: FwDialog; variables: FwData); cdecl; external FWLIB;
function fw_dialog_test(dialog: FwDialog; const condition: UTF8String): FwBool;
procedure fw_dialog_run(dialog: FwDialog; const actions: UTF8String);
function fw_dialog_start(dialog: FwDialog; const node: UTF8String): FwBool;
procedure fw_dialog_end(dialog: FwDialog); cdecl; external FWLIB;
function fw_dialog_is_active(dialog: FwDialog): FwBool; cdecl; external FWLIB;
function fw_dialog_node(dialog: FwDialog): UTF8String;
function fw_dialog_speaker(dialog: FwDialog): UTF8String;
function fw_dialog_text(dialog: FwDialog): UTF8String;
function fw_dialog_choice_count(dialog: FwDialog): LongInt; cdecl; external FWLIB;
function fw_dialog_choice_text(dialog: FwDialog; index: LongInt): UTF8String;
function fw_dialog_choose(dialog: FwDialog; index: LongInt): FwBool; cdecl; external FWLIB;
function fw_dialog_advance(dialog: FwDialog): FwBool; cdecl; external FWLIB;
function fw_dialog_next_event(dialog: FwDialog): UTF8String;
procedure fw_dialog_set_speed(dialog: FwDialog; letters_per_second: Single); cdecl; external FWLIB;
function fw_dialog_is_typing(dialog: FwDialog): FwBool; cdecl; external FWLIB;
function fw_dialog_visible_text(dialog: FwDialog): UTF8String;
function fw_dialog_update(dialog: FwDialog): FwBool; cdecl; external FWLIB;
procedure fw_dialog_draw(dialog: FwDialog; font: FwFont; x: Single; y: Single; width: Single; height: Single); cdecl; external FWLIB;
function fw_dialog_selected(dialog: FwDialog): LongInt; cdecl; external FWLIB;
procedure fw_dialog_set_colors(box: FwColor; text: FwColor; speaker: FwColor; selected: FwColor); cdecl; external FWLIB;
{ fw_quest.h }
function fw_quests_create(state: FwData): FwQuests; cdecl; external FWLIB;
procedure fw_quests_free(quests: FwQuests); cdecl; external FWLIB;
function fw_quests_data(quests: FwQuests): FwData; cdecl; external FWLIB;
procedure fw_quest_define(quests: FwQuests; const id: UTF8String; const title: UTF8String; const description: UTF8String; goal: LongInt);
function fw_quest_start(quests: FwQuests; const id: UTF8String): FwBool;
procedure fw_quest_advance(quests: FwQuests; const id: UTF8String; amount: LongInt);
function fw_quest_complete(quests: FwQuests; const id: UTF8String): FwBool;
procedure fw_quest_fail(quests: FwQuests; const id: UTF8String);
function fw_quest_state(quests: FwQuests; const id: UTF8String): LongInt;
function fw_quest_progress(quests: FwQuests; const id: UTF8String): LongInt;
function fw_quest_goal(quests: FwQuests; const id: UTF8String): LongInt;
function fw_quest_title(quests: FwQuests; const id: UTF8String): UTF8String;
function fw_quest_description(quests: FwQuests; const id: UTF8String): UTF8String;
function fw_quest_count(quests: FwQuests): LongInt; cdecl; external FWLIB;
function fw_quest_id(quests: FwQuests; index: LongInt): UTF8String;
function fw_quests_next_change(quests: FwQuests): UTF8String;
{ fw_world.h }
function fw_world_create(state: FwData): FwWorld; cdecl; external FWLIB;
procedure fw_world_free(world: FwWorld); cdecl; external FWLIB;
function fw_world_data(world: FwWorld): FwData; cdecl; external FWLIB;
function fw_world_load(world: FwWorld; data: FwData; const path: UTF8String): FwBool;
procedure fw_world_add_zone(world: FwWorld; const zone: UTF8String; const map_path: UTF8String);
procedure fw_world_add_spawn(world: FwWorld; const zone: UTF8String; const spawn: UTF8String; col: LongInt; row: LongInt);
procedure fw_world_add_link(world: FwWorld; const zone: UTF8String; col: LongInt; row: LongInt; const to_zone: UTF8String; const to_spawn: UTF8String);
function fw_world_zone_count(world: FwWorld): LongInt; cdecl; external FWLIB;
function fw_world_zone_name(world: FwWorld; index: LongInt): UTF8String;
function fw_world_visited(world: FwWorld; const zone: UTF8String): FwBool;
procedure fw_world_set_entity_tag(world: FwWorld; const tag: UTF8String);
function fw_world_enter(world: FwWorld; const zone: UTF8String; const spawn: UTF8String): FwBool;
function fw_world_go(world: FwWorld; const zone: UTF8String; const spawn: UTF8String): FwBool;
procedure fw_world_set_fade(world: FwWorld; seconds: Single; color: FwColor); cdecl; external FWLIB;
function fw_world_changing(world: FwWorld): FwBool; cdecl; external FWLIB;
function fw_world_entered(world: FwWorld): FwBool; cdecl; external FWLIB;
function fw_world_first_visit(world: FwWorld): FwBool; cdecl; external FWLIB;
function fw_world_zone(world: FwWorld): UTF8String;
function fw_world_grid(world: FwWorld): FwGrid; cdecl; external FWLIB;
function fw_world_spawn_col(world: FwWorld): LongInt; cdecl; external FWLIB;
function fw_world_spawn_row(world: FwWorld): LongInt; cdecl; external FWLIB;
function fw_world_link_to(world: FwWorld; col: LongInt; row: LongInt): UTF8String;
function fw_world_take_link(world: FwWorld; col: LongInt; row: LongInt): FwBool; cdecl; external FWLIB;
procedure fw_world_mark(world: FwWorld; const key: UTF8String);
procedure fw_world_unmark(world: FwWorld; const key: UTF8String);
function fw_world_is_marked(world: FwWorld; const key: UTF8String): FwBool;
procedure fw_world_store(world: FwWorld); cdecl; external FWLIB;
function fw_world_restore(world: FwWorld): FwBool; cdecl; external FWLIB;
{ fw_tileset.h }
function fw_tileset_create(sheet: FwTexture; tile_w: LongInt; tile_h: LongInt): FwTileset; cdecl; external FWLIB;
procedure fw_tileset_free(tileset: FwTileset); cdecl; external FWLIB;
procedure fw_tileset_set_tile(tileset: FwTileset; const chars: UTF8String; frame: LongInt);
procedure fw_tileset_set_variants(tileset: FwTileset; const chars: UTF8String; first_frame: LongInt; count: LongInt);
function fw_tileset_load(const json_path: UTF8String): FwTileset;
procedure fw_tileset_set_region(tileset: FwTileset; frame: LongInt; sx: Single; sy: Single; sw: Single; sh: Single; anchor_x: Single; anchor_y: Single); cdecl; external FWLIB;
procedure fw_tileset_set_variant_list(tileset: FwTileset; const chars: UTF8String; const frames: UTF8String);
procedure fw_tileset_set_autotile_list(tileset: FwTileset; const chars: UTF8String; const frames: UTF8String; mode: LongInt; const joins: UTF8String);
procedure fw_tileset_set_autotile(tileset: FwTileset; const chars: UTF8String; first_frame: LongInt; mode: LongInt; const joins: UTF8String);
procedure fw_tileset_set_animation(tileset: FwTileset; const chars: UTF8String; steps: LongInt; fps: Single; stride: LongInt);
procedure fw_tileset_set_under(tileset: FwTileset; const chars: UTF8String; under: LongInt);
procedure fw_tileset_set_raised(tileset: FwTileset; const chars: UTF8String; raised: FwBool);
procedure fw_tileset_clear(tileset: FwTileset; const chars: UTF8String);
procedure fw_tileset_draw(tileset: FwTileset; grid: FwGrid); cdecl; external FWLIB;
procedure fw_tileset_draw_part(tileset: FwTileset; grid: FwGrid; part: LongInt); cdecl; external FWLIB;
function fw_tileset_frame(tileset: FwTileset; grid: FwGrid; col: LongInt; row: LongInt): LongInt; cdecl; external FWLIB;
procedure fw_tileset_draw_value(tileset: FwTileset; value: LongInt; x: Single; y: Single; w: Single; h: Single); cdecl; external FWLIB;
function fw_autotile_index(grid: FwGrid; col: LongInt; row: LongInt; mode: LongInt; const joins: UTF8String): LongInt;
function fw_autotile_blob_mask(index: LongInt): LongInt; cdecl; external FWLIB;
{ fw_crowd.h }
function fw_crowd_create(grid: FwGrid; const walkable: UTF8String): FwCrowd;
procedure fw_crowd_free(crowd: FwCrowd); cdecl; external FWLIB;
procedure fw_crowd_update(crowd: FwCrowd; dt: Single); cdecl; external FWLIB;
function fw_crowd_count(crowd: FwCrowd): LongInt; cdecl; external FWLIB;
function fw_crowd_agent_at(crowd: FwCrowd; x: Single; y: Single): FwAgent; cdecl; external FWLIB;
function fw_crowd_count_in_rect(crowd: FwCrowd; x: Single; y: Single; w: Single; h: Single): LongInt; cdecl; external FWLIB;
function fw_crowd_find_spot(crowd: FwCrowd; x: Single; y: Single; radius: Single): FwBool; cdecl; external FWLIB;
function fw_crowd_spot_x(): Single; cdecl; external FWLIB;
function fw_crowd_spot_y(): Single; cdecl; external FWLIB;
procedure fw_crowd_draw_debug(crowd: FwCrowd; color: FwColor); cdecl; external FWLIB;
function fw_agent_create(crowd: FwCrowd; x: Single; y: Single; radius: Single; speed: Single): FwAgent; cdecl; external FWLIB;
procedure fw_agent_free(agent: FwAgent); cdecl; external FWLIB;
function fw_agent_x(agent: FwAgent): Single; cdecl; external FWLIB;
function fw_agent_y(agent: FwAgent): Single; cdecl; external FWLIB;
function fw_agent_vel_x(agent: FwAgent): Single; cdecl; external FWLIB;
function fw_agent_vel_y(agent: FwAgent): Single; cdecl; external FWLIB;
procedure fw_agent_set_position(agent: FwAgent; x: Single; y: Single); cdecl; external FWLIB;
procedure fw_agent_set_speed(agent: FwAgent; speed: Single); cdecl; external FWLIB;
procedure fw_agent_set_anchored(agent: FwAgent; anchored: FwBool); cdecl; external FWLIB;
procedure fw_agent_set_entity(agent: FwAgent; entity: FwEntity); cdecl; external FWLIB;
function fw_agent_move_to(agent: FwAgent; x: Single; y: Single): FwBool; cdecl; external FWLIB;
procedure fw_agent_follow(agent: FwAgent; flow: FwFlow); cdecl; external FWLIB;
procedure fw_agent_stop(agent: FwAgent); cdecl; external FWLIB;
function fw_agent_arrived(agent: FwAgent): FwBool; cdecl; external FWLIB;
function fw_agent_is_moving(agent: FwAgent): FwBool; cdecl; external FWLIB;
{ fw_production.h }
function fw_production_create(store: FwData): FwProduction; cdecl; external FWLIB;
procedure fw_production_free(prod: FwProduction); cdecl; external FWLIB;
procedure fw_production_set_resource(prod: FwProduction; const name: UTF8String; amount: Single);
function fw_production_resource(prod: FwProduction; const name: UTF8String): Single;
procedure fw_production_add_resource(prod: FwProduction; const name: UTF8String; amount: Single);
function fw_production_can_afford(prod: FwProduction; const cost: UTF8String): FwBool;
function fw_production_pay(prod: FwProduction; const cost: UTF8String): FwBool;
procedure fw_production_define(prod: FwProduction; const item: UTF8String; seconds: Single; const cost: UTF8String);
procedure fw_production_require(prod: FwProduction; const item: UTF8String; const needs: UTF8String);
procedure fw_production_unlock(prod: FwProduction; const name: UTF8String);
procedure fw_production_lock(prod: FwProduction; const name: UTF8String);
function fw_production_unlocked(prod: FwProduction; const name: UTF8String): LongInt;
function fw_production_can_build(prod: FwProduction; const item: UTF8String): FwBool;
function fw_production_missing(prod: FwProduction; const item: UTF8String): UTF8String;
function fw_production_time(prod: FwProduction; const item: UTF8String): Single;
function fw_production_cost(prod: FwProduction; const item: UTF8String): UTF8String;
function fw_production_enqueue(prod: FwProduction; queue: LongInt; const item: UTF8String): FwBool;
procedure fw_production_cancel(prod: FwProduction; queue: LongInt; index: LongInt); cdecl; external FWLIB;
procedure fw_production_clear_queue(prod: FwProduction; queue: LongInt; refund: FwBool); cdecl; external FWLIB;
function fw_production_queue_count(prod: FwProduction; queue: LongInt): LongInt; cdecl; external FWLIB;
function fw_production_queue_item(prod: FwProduction; queue: LongInt; index: LongInt): UTF8String;
function fw_production_progress(prod: FwProduction; queue: LongInt): Single; cdecl; external FWLIB;
procedure fw_production_set_speed(prod: FwProduction; queue: LongInt; multiplier: Single); cdecl; external FWLIB;
procedure fw_production_set_queue_limit(prod: FwProduction; limit: LongInt); cdecl; external FWLIB;
procedure fw_production_update(prod: FwProduction; dt: Single); cdecl; external FWLIB;
function fw_production_poll(prod: FwProduction): UTF8String;
function fw_production_poll_queue(prod: FwProduction): LongInt; cdecl; external FWLIB;
function fw_production_to_data(prod: FwProduction; data: FwData; const path: UTF8String): FwBool;
function fw_production_from_data(prod: FwProduction; data: FwData; const path: UTF8String): FwBool;
{ fw_turns.h }
function fw_turns_create(): FwTurns; cdecl; external FWLIB;
procedure fw_turns_free(turns: FwTurns); cdecl; external FWLIB;
function fw_turns_add_player(turns: FwTurns; const name: UTF8String): LongInt;
function fw_turns_player_count(turns: FwTurns): LongInt; cdecl; external FWLIB;
function fw_turns_player_name(turns: FwTurns; player: LongInt): UTF8String;
procedure fw_turns_set_player_active(turns: FwTurns; player: LongInt; active: FwBool); cdecl; external FWLIB;
function fw_turns_player_active(turns: FwTurns; player: LongInt): FwBool; cdecl; external FWLIB;
function fw_turns_active_count(turns: FwTurns): LongInt; cdecl; external FWLIB;
function fw_turns_current(turns: FwTurns): LongInt; cdecl; external FWLIB;
function fw_turns_round(turns: FwTurns): LongInt; cdecl; external FWLIB;
procedure fw_turns_end_turn(turns: FwTurns); cdecl; external FWLIB;
function fw_turns_started(turns: FwTurns): FwBool; cdecl; external FWLIB;
function fw_turns_add_unit(turns: FwTurns; player: LongInt; moves: Single): LongInt; cdecl; external FWLIB;
procedure fw_turns_remove_unit(turns: FwTurns; unit_: LongInt); cdecl; external FWLIB;
function fw_turns_unit_exists(turns: FwTurns; unit_: LongInt): FwBool; cdecl; external FWLIB;
function fw_turns_unit_owner(turns: FwTurns; unit_: LongInt): LongInt; cdecl; external FWLIB;
procedure fw_turns_set_unit_owner(turns: FwTurns; unit_: LongInt; player: LongInt); cdecl; external FWLIB;
function fw_turns_unit_count(turns: FwTurns; player: LongInt): LongInt; cdecl; external FWLIB;
function fw_turns_unit(turns: FwTurns; player: LongInt; index: LongInt): LongInt; cdecl; external FWLIB;
function fw_turns_moves(turns: FwTurns; unit_: LongInt): Single; cdecl; external FWLIB;
function fw_turns_max_moves(turns: FwTurns; unit_: LongInt): Single; cdecl; external FWLIB;
procedure fw_turns_set_moves(turns: FwTurns; unit_: LongInt; moves: Single); cdecl; external FWLIB;
procedure fw_turns_set_max_moves(turns: FwTurns; unit_: LongInt; moves: Single); cdecl; external FWLIB;
function fw_turns_spend(turns: FwTurns; unit_: LongInt; amount: Single): FwBool; cdecl; external FWLIB;
procedure fw_turns_finish(turns: FwTurns; unit_: LongInt); cdecl; external FWLIB;
function fw_turns_next_unit(turns: FwTurns): LongInt; cdecl; external FWLIB;
function fw_turns_ready_count(turns: FwTurns): LongInt; cdecl; external FWLIB;
function fw_turns_all_done(turns: FwTurns): FwBool; cdecl; external FWLIB;
procedure fw_turns_wait(turns: FwTurns; unit_: LongInt); cdecl; external FWLIB;
procedure fw_turns_set_sleeping(turns: FwTurns; unit_: LongInt; sleeping: FwBool); cdecl; external FWLIB;
function fw_turns_sleeping(turns: FwTurns; unit_: LongInt): FwBool; cdecl; external FWLIB;
function fw_turns_to_data(turns: FwTurns; data: FwData; const path: UTF8String): FwBool;
function fw_turns_from_data(turns: FwTurns; data: FwData; const path: UTF8String): FwBool;
{ fw_territory.h }
function fw_territory_create(grid: FwGrid): FwTerritory; cdecl; external FWLIB;
procedure fw_territory_free(territory: FwTerritory); cdecl; external FWLIB;
procedure fw_territory_set_claimable(territory: FwTerritory; const chars: UTF8String);
function fw_territory_add_source(territory: FwTerritory; owner: LongInt; col: LongInt; row: LongInt; radius: Single): LongInt; cdecl; external FWLIB;
procedure fw_territory_remove_source(territory: FwTerritory; source: LongInt); cdecl; external FWLIB;
function fw_territory_source_count(territory: FwTerritory): LongInt; cdecl; external FWLIB;
function fw_territory_source(territory: FwTerritory; index: LongInt): LongInt; cdecl; external FWLIB;
function fw_territory_source_owner(territory: FwTerritory; source: LongInt): LongInt; cdecl; external FWLIB;
procedure fw_territory_set_source_owner(territory: FwTerritory; source: LongInt; owner: LongInt); cdecl; external FWLIB;
function fw_territory_source_col(territory: FwTerritory; source: LongInt): LongInt; cdecl; external FWLIB;
function fw_territory_source_row(territory: FwTerritory; source: LongInt): LongInt; cdecl; external FWLIB;
function fw_territory_source_radius(territory: FwTerritory; source: LongInt): Single; cdecl; external FWLIB;
procedure fw_territory_set_source_radius(territory: FwTerritory; source: LongInt; radius: Single); cdecl; external FWLIB;
function fw_territory_source_at(territory: FwTerritory; col: LongInt; row: LongInt): LongInt; cdecl; external FWLIB;
function fw_territory_owner(territory: FwTerritory; col: LongInt; row: LongInt): LongInt; cdecl; external FWLIB;
function fw_territory_claimed_by(territory: FwTerritory; col: LongInt; row: LongInt): LongInt; cdecl; external FWLIB;
function fw_territory_count(territory: FwTerritory; owner: LongInt): LongInt; cdecl; external FWLIB;
function fw_territory_source_cells(territory: FwTerritory; source: LongInt): LongInt; cdecl; external FWLIB;
procedure fw_territory_set_yield(territory: FwTerritory; const chars: UTF8String; const yield: UTF8String);
function fw_territory_cell_yield(territory: FwTerritory; col: LongInt; row: LongInt; const name: UTF8String): Single;
function fw_territory_set_worked(territory: FwTerritory; source: LongInt; col: LongInt; row: LongInt; worked: FwBool): FwBool; cdecl; external FWLIB;
function fw_territory_worked(territory: FwTerritory; col: LongInt; row: LongInt): FwBool; cdecl; external FWLIB;
function fw_territory_worked_count(territory: FwTerritory; source: LongInt): LongInt; cdecl; external FWLIB;
procedure fw_territory_work_best(territory: FwTerritory; source: LongInt; count: LongInt; const weights: UTF8String);
function fw_territory_source_yield(territory: FwTerritory; source: LongInt; const name: UTF8String): Single;
procedure fw_territory_set_color(territory: FwTerritory; owner: LongInt; color: FwColor); cdecl; external FWLIB;
procedure fw_territory_draw(territory: FwTerritory); cdecl; external FWLIB;
procedure fw_territory_draw_worked(territory: FwTerritory; source: LongInt; color: FwColor); cdecl; external FWLIB;
function fw_territory_to_data(territory: FwTerritory; data: FwData; const path: UTF8String): FwBool;
function fw_territory_from_data(territory: FwTerritory; data: FwData; const path: UTF8String): FwBool;
{ fw_replay.h }
procedure fw_input_simulate_key(key: LongInt; down: FwBool); cdecl; external FWLIB;
procedure fw_input_simulate_key_tap(key: LongInt); cdecl; external FWLIB;
procedure fw_input_simulate_mouse_move(x: Single; y: Single); cdecl; external FWLIB;
procedure fw_input_simulate_mouse_button(button: LongInt; down: FwBool); cdecl; external FWLIB;
procedure fw_input_simulate_click(x: Single; y: Single; button: LongInt); cdecl; external FWLIB;
procedure fw_input_simulate_wheel(amount: Single); cdecl; external FWLIB;
procedure fw_input_simulate_text(const text: UTF8String);
procedure fw_input_simulate_pad_button(pad: LongInt; button: LongInt; down: FwBool); cdecl; external FWLIB;
procedure fw_input_simulate_pad_axis(pad: LongInt; axis: LongInt; value: Single); cdecl; external FWLIB;
function fw_input_simulate_pending(): LongInt; cdecl; external FWLIB;
function fw_record_start(const path: UTF8String): FwBool;
function fw_record_stop(): FwBool; cdecl; external FWLIB;
function fw_record_is_active(): FwBool; cdecl; external FWLIB;
function fw_record_frames(): Int64; cdecl; external FWLIB;
function fw_replay_start(const path: UTF8String): FwBool;
procedure fw_replay_stop(); cdecl; external FWLIB;
function fw_replay_is_active(): FwBool; cdecl; external FWLIB;
function fw_replay_finished(): FwBool; cdecl; external FWLIB;
function fw_replay_frame(): Int64; cdecl; external FWLIB;
function fw_replay_length(): Int64; cdecl; external FWLIB;
function fw_replay_live_key(): LongInt; cdecl; external FWLIB;
{ fw_post.h }
procedure fw_post_set_vignette(strength: Single; color: FwColor); cdecl; external FWLIB;
procedure fw_post_set_vignette_size(inner: Single); cdecl; external FWLIB;
procedure fw_post_set_dither(steps: LongInt); cdecl; external FWLIB;
procedure fw_post_set_grain(amount: Single); cdecl; external FWLIB;
procedure fw_post_set_tint(color: FwColor); cdecl; external FWLIB;
procedure fw_post_flash(color: FwColor; seconds: Single); cdecl; external FWLIB;
function fw_post_is_flashing(): FwBool; cdecl; external FWLIB;
procedure fw_post_draw(); cdecl; external FWLIB;
procedure fw_post_reset(); cdecl; external FWLIB;
{ fw_decal.h }
function fw_decal_setup(x: Single; y: Single; width: Single; height: Single): FwBool; cdecl; external FWLIB;
procedure fw_decal_splat(x: Single; y: Single; radius: Single; color: FwColor); cdecl; external FWLIB;
procedure fw_decal_stamp(tex: FwTexture; src_x: Single; src_y: Single; src_w: Single; src_h: Single; x: Single; y: Single; angle_deg: Single; tint: FwColor); cdecl; external FWLIB;
procedure fw_decal_draw(); cdecl; external FWLIB;
function fw_decal_make(radius: Single; color: FwColor): FwTexture; cdecl; external FWLIB;
procedure fw_decal_clear(); cdecl; external FWLIB;
function fw_decal_count(): LongInt; cdecl; external FWLIB;
{ fw_weather.h }
procedure fw_weather_set_rain(amount: Single); cdecl; external FWLIB;
procedure fw_weather_set_rain_intensity(intensity: Single); cdecl; external FWLIB;
procedure fw_weather_set_wind(wind: Single); cdecl; external FWLIB;
procedure fw_weather_set_snow(amount: Single); cdecl; external FWLIB;
procedure fw_weather_set_clouds(amount: Single); cdecl; external FWLIB;
function fw_weather_snow_level(): Single; cdecl; external FWLIB;
function fw_weather_cloud_level(): Single; cdecl; external FWLIB;
function fw_weather_wind_level(): Single; cdecl; external FWLIB;
procedure fw_weather_set_fog(amount: Single; color: FwColor); cdecl; external FWLIB;
procedure fw_weather_set_storm(strikes_per_minute: Single); cdecl; external FWLIB;
procedure fw_weather_set_transition(seconds: Single); cdecl; external FWLIB;
procedure fw_weather_lightning(); cdecl; external FWLIB;
function fw_weather_lightning_level(): Single; cdecl; external FWLIB;
function fw_weather_lightning_started(): FwBool; cdecl; external FWLIB;
function fw_weather_rain_level(): Single; cdecl; external FWLIB;
function fw_weather_rain_intensity_level(): Single; cdecl; external FWLIB;
function fw_weather_fog_level(): Single; cdecl; external FWLIB;
procedure fw_weather_draw(); cdecl; external FWLIB;
procedure fw_weather_reset(); cdecl; external FWLIB;
{ fw_water.h }
function fw_water_setup(grid: FwGrid; const chars: UTF8String): FwBool;
procedure fw_water_set_color(color: FwColor); cdecl; external FWLIB;
procedure fw_water_set_waves(amplitude: Single; wavelength: Single; speed: Single); cdecl; external FWLIB;
procedure fw_water_set_shimmer(amount: Single); cdecl; external FWLIB;
function fw_water_is_at(x: Single; y: Single): FwBool; cdecl; external FWLIB;
procedure fw_water_ripple(x: Single; y: Single); cdecl; external FWLIB;
procedure fw_water_begin(); cdecl; external FWLIB;
procedure fw_water_reflect(tex: FwTexture; src_x: Single; src_y: Single; src_w: Single; src_h: Single; x: Single; y: Single; w: Single; h: Single; flip: LongInt; tint: FwColor); cdecl; external FWLIB;
procedure fw_water_reflect_anim(anim: FwAnimator; x: Single; y: Single); cdecl; external FWLIB;
procedure fw_water_end(); cdecl; external FWLIB;
{ fw_ambience.h }
function fw_ambience_zone(const name: UTF8String; x: Single; y: Single; w: Single; h: Single): FwBool;
function fw_ambience_zone_cells(const name: UTF8String; grid: FwGrid; const chars: UTF8String): FwBool;
procedure fw_ambience_set_default(const name: UTF8String);
procedure fw_ambience_clear(); cdecl; external FWLIB;
function fw_ambience_loop(const zone: UTF8String; sound: FwSound; volume: Single): FwBool;
function fw_ambience_random(const zone: UTF8String; sound: FwSound; min_seconds: Single; max_seconds: Single; volume: Single): FwBool;
procedure fw_ambience_reverb(const zone: UTF8String; amount: Single; room: Single);
procedure fw_ambience_muffle(const zone: UTF8String; amount: Single);
procedure fw_ambience_set_fade(seconds: Single); cdecl; external FWLIB;
function fw_ambience_current(): UTF8String;
function fw_ambience_level(const zone: UTF8String): Single;
procedure fw_ambience_set_volume(volume: Single); cdecl; external FWLIB;
{ fw_brain.h }
function fw_brain_create(const initial_state: UTF8String): FwBrain;
procedure fw_brain_free(brain: FwBrain); cdecl; external FWLIB;
function fw_brain_add_transition(brain: FwBrain; const from: UTF8String; const to_: UTF8String; const condition: UTF8String): FwBool;
procedure fw_brain_set_number(brain: FwBrain; const name: UTF8String; value: Double);
procedure fw_brain_set_bool(brain: FwBrain; const name: UTF8String; value: FwBool);
function fw_brain_number(brain: FwBrain; const name: UTF8String): Double;
function fw_brain_data(brain: FwBrain): FwData; cdecl; external FWLIB;
procedure fw_brain_update(brain: FwBrain; dt: Single); cdecl; external FWLIB;
procedure fw_brain_go(brain: FwBrain; const state: UTF8String);
function fw_brain_state(brain: FwBrain): UTF8String;
function fw_brain_previous(brain: FwBrain): UTF8String;
function fw_brain_is(brain: FwBrain; const state: UTF8String): FwBool;
function fw_brain_entered(brain: FwBrain): FwBool; cdecl; external FWLIB;
function fw_brain_time(brain: FwBrain): Single; cdecl; external FWLIB;
{ fw_senses.h }
function fw_senses_create(view_range: Single; view_angle_deg: Single; hearing: Single): FwSenses; cdecl; external FWLIB;
procedure fw_senses_free(senses: FwSenses); cdecl; external FWLIB;
procedure fw_senses_set_walls(senses: FwSenses; grid: FwGrid; const opaque: UTF8String);
procedure fw_senses_set_near(senses: FwSenses; radius: Single); cdecl; external FWLIB;
procedure fw_senses_set_memory(senses: FwSenses; seconds: Single); cdecl; external FWLIB;
procedure fw_senses_set_alert_speed(senses: FwSenses; rise: Single; fall: Single); cdecl; external FWLIB;
procedure fw_senses_set_view(senses: FwSenses; view_range: Single; view_angle_deg: Single); cdecl; external FWLIB;
procedure fw_senses_update(senses: FwSenses; x: Single; y: Single; facing_deg: Single; target_x: Single; target_y: Single; dt: Single); cdecl; external FWLIB;
function fw_senses_sees(senses: FwSenses): FwBool; cdecl; external FWLIB;
function fw_senses_heard(senses: FwSenses): FwBool; cdecl; external FWLIB;
function fw_senses_awareness(senses: FwSenses): Single; cdecl; external FWLIB;
function fw_senses_alerted(senses: FwSenses): FwBool; cdecl; external FWLIB;
function fw_senses_remembers(senses: FwSenses): FwBool; cdecl; external FWLIB;
function fw_senses_last_x(senses: FwSenses): Single; cdecl; external FWLIB;
function fw_senses_last_y(senses: FwSenses): Single; cdecl; external FWLIB;
function fw_senses_last_age(senses: FwSenses): Single; cdecl; external FWLIB;
procedure fw_senses_forget(senses: FwSenses); cdecl; external FWLIB;
procedure fw_senses_noise(x: Single; y: Single; radius: Single); cdecl; external FWLIB;
procedure fw_senses_draw(senses: FwSenses; x: Single; y: Single; facing_deg: Single; color: FwColor); cdecl; external FWLIB;
{ fw_lang.h }
function fw_lang_load(const path: UTF8String): FwBool;
function fw_lang_load_data(data: FwData): FwBool; cdecl; external FWLIB;
function fw_lang_set(const code: UTF8String): FwBool;
function fw_lang_current(): UTF8String;
procedure fw_lang_set_fallback(const code: UTF8String);
function fw_lang_count(): LongInt; cdecl; external FWLIB;
function fw_lang_code(index: LongInt): UTF8String;
function fw_lang_name(index: LongInt): UTF8String;
function fw_lang_system(): UTF8String;
procedure fw_lang_clear(); cdecl; external FWLIB;
function fw_tr(const key: UTF8String): UTF8String;
function fw_tr_count(const key: UTF8String; n: LongInt): UTF8String;
function fw_tr_vars(const key: UTF8String; vars: FwData): UTF8String;
function fw_tr_has(const key: UTF8String): FwBool;
function fw_lang_missing(): LongInt; cdecl; external FWLIB;
function fw_utf8_length(const text: UTF8String): LongInt;
{ fw_savegame.h }
procedure fw_savegame_set_folder(const folder: UTF8String);
procedure fw_savegame_set_version(version: LongInt); cdecl; external FWLIB;
function fw_savegame_write(slot: LongInt; data: FwData; const label_: UTF8String): FwBool;
function fw_savegame_read(slot: LongInt): FwData; cdecl; external FWLIB;
function fw_savegame_exists(slot: LongInt): FwBool; cdecl; external FWLIB;
function fw_savegame_delete(slot: LongInt): FwBool; cdecl; external FWLIB;
function fw_savegame_latest(max_slot: LongInt): LongInt; cdecl; external FWLIB;
function fw_savegame_label(slot: LongInt): UTF8String;
function fw_savegame_date(slot: LongInt): UTF8String;
function fw_savegame_playtime(slot: LongInt): Single; cdecl; external FWLIB;
function fw_savegame_version(slot: LongInt): LongInt; cdecl; external FWLIB;
function fw_savegame_clock(): Single; cdecl; external FWLIB;
procedure fw_savegame_set_clock(seconds: Single); cdecl; external FWLIB;
procedure fw_savegame_pause(paused: FwBool); cdecl; external FWLIB;
function fw_format_time(seconds: Single): UTF8String;
{ fw_hotreload.h }
procedure fw_hotreload_enable(on: FwBool); cdecl; external FWLIB;
function fw_hotreload_enabled(): FwBool; cdecl; external FWLIB;
procedure fw_hotreload_set_interval(seconds: Single); cdecl; external FWLIB;
function fw_hotreload_check(): LongInt; cdecl; external FWLIB;
function fw_hotreload_count(): LongInt; cdecl; external FWLIB;
function fw_hotreload_last(): UTF8String;
function fw_watch_file(const path: UTF8String): FwBool;
function fw_watch_changed(const path: UTF8String): FwBool;
procedure fw_watch_forget(const path: UTF8String);
{ fw_pack.h }
function fw_pack_mount(const pack_path: UTF8String): FwBool;
procedure fw_pack_unmount(const pack_path: UTF8String);
procedure fw_pack_unmount_all(); cdecl; external FWLIB;
function fw_pack_count(): LongInt; cdecl; external FWLIB;
function fw_pack_files(): LongInt; cdecl; external FWLIB;
function fw_pack_has(const path: UTF8String): FwBool;
function fw_pack_mount_priority(const pack_path: UTF8String; priority: LongInt): FwBool;
function fw_pack_mount_folder(const folder: UTF8String; priority: LongInt): FwBool;
function fw_pack_source(const path: UTF8String): UTF8String;
function fw_pack_list(const prefix: UTF8String): LongInt;
function fw_pack_list_name(index: LongInt): UTF8String;
function fw_pack_build(const folder: UTF8String; const pack_path: UTF8String): LongInt;
function fw_pack_build_mod(const folder: UTF8String; const pack_path: UTF8String): LongInt;
{ fw_cutscene.h }
function fw_cutscene_create(const script: UTF8String): FwCutscene;
function fw_cutscene_load(const path: UTF8String): FwCutscene;
procedure fw_cutscene_free(cutscene: FwCutscene); cdecl; external FWLIB;
procedure fw_cutscene_play(cutscene: FwCutscene); cdecl; external FWLIB;
procedure fw_cutscene_stop(cutscene: FwCutscene); cdecl; external FWLIB;
procedure fw_cutscene_skip(cutscene: FwCutscene); cdecl; external FWLIB;
function fw_cutscene_playing(cutscene: FwCutscene): FwBool; cdecl; external FWLIB;
function fw_cutscene_finished(cutscene: FwCutscene): FwBool; cdecl; external FWLIB;
function fw_cutscene_step(cutscene: FwCutscene): LongInt; cdecl; external FWLIB;
function fw_cutscene_step_count(cutscene: FwCutscene): LongInt; cdecl; external FWLIB;
function fw_cutscene_time(cutscene: FwCutscene): Single; cdecl; external FWLIB;
procedure fw_cutscene_signal(cutscene: FwCutscene; const name: UTF8String);
function fw_cutscene_event(cutscene: FwCutscene): UTF8String;
function fw_cutscene_camera(cutscene: FwCutscene): FwBool; cdecl; external FWLIB;
procedure fw_cutscene_set_font(cutscene: FwCutscene; font: FwFont); cdecl; external FWLIB;
procedure fw_cutscene_draw(cutscene: FwCutscene); cdecl; external FWLIB;
function fw_cutscene_text(cutscene: FwCutscene): UTF8String;
{ fw_view.h }
procedure fw_view_set(view: LongInt; x: Single; y: Single; w: Single; h: Single); cdecl; external FWLIB;
procedure fw_view_split(count: LongInt; stacked: FwBool); cdecl; external FWLIB;
procedure fw_view_clear(); cdecl; external FWLIB;
function fw_view_count(): LongInt; cdecl; external FWLIB;
procedure fw_view_begin(view: LongInt); cdecl; external FWLIB;
procedure fw_view_end(); cdecl; external FWLIB;
function fw_view_current(): LongInt; cdecl; external FWLIB;
function fw_view_at(screen_x: Single; screen_y: Single): LongInt; cdecl; external FWLIB;
function fw_view_x(view: LongInt): Single; cdecl; external FWLIB;
function fw_view_y(view: LongInt): Single; cdecl; external FWLIB;
function fw_view_width(view: LongInt): Single; cdecl; external FWLIB;
function fw_view_height(view: LongInt): Single; cdecl; external FWLIB;
{ fw_shader.h }
function fw_shader_supported(): FwBool; cdecl; external FWLIB;
function fw_shader_formats(): LongInt; cdecl; external FWLIB;
function fw_shader_load(const path: UTF8String): FwShader;
procedure fw_shader_free(shader: FwShader); cdecl; external FWLIB;
procedure fw_shader_set(shader: FwShader; index: LongInt; value: Single); cdecl; external FWLIB;
function fw_shader_get(shader: FwShader; index: LongInt): Single; cdecl; external FWLIB;
procedure fw_shader_begin(shader: FwShader); cdecl; external FWLIB;
procedure fw_shader_end(); cdecl; external FWLIB;
function fw_shader_current(): FwShader; cdecl; external FWLIB;
procedure fw_shader_screen_begin(); cdecl; external FWLIB;
procedure fw_shader_screen_end(shader: FwShader); cdecl; external FWLIB;
{ fw_loader.h }
procedure fw_loader_add(kind: LongInt; const path: UTF8String);
procedure fw_loader_add_font(const path: UTF8String; size_px: Single);
procedure fw_loader_add_step(const name: UTF8String);
procedure fw_loader_start(); cdecl; external FWLIB;
procedure fw_loader_clear(); cdecl; external FWLIB;
procedure fw_loader_set_budget(ms: Single); cdecl; external FWLIB;
procedure fw_loader_set_min_time(seconds: Single); cdecl; external FWLIB;
function fw_loader_loading(): FwBool; cdecl; external FWLIB;
function fw_loader_done(): FwBool; cdecl; external FWLIB;
function fw_loader_progress(): Single; cdecl; external FWLIB;
function fw_loader_count(): LongInt; cdecl; external FWLIB;
function fw_loader_loaded(): LongInt; cdecl; external FWLIB;
function fw_loader_current(): UTF8String;
function fw_loader_failed(): LongInt; cdecl; external FWLIB;
function fw_loader_failed_path(index: LongInt): UTF8String;
function fw_loader_step_pending(const name: UTF8String): FwBool;
procedure fw_loader_step_done(); cdecl; external FWLIB;
function fw_loader_texture(const path: UTF8String): FwTexture;
function fw_loader_sound(const path: UTF8String): FwSound;
function fw_loader_music(const path: UTF8String): FwMusic;
function fw_loader_data(const path: UTF8String): FwData;
function fw_loader_font(const path: UTF8String; size_px: Single): FwFont;
procedure fw_loader_draw(font: FwFont; const title: UTF8String);
{ fw_options.h }
function fw_options_load(): FwBool; cdecl; external FWLIB;
function fw_options_save(): FwBool; cdecl; external FWLIB;
procedure fw_options_apply(); cdecl; external FWLIB;
procedure fw_options_reset(); cdecl; external FWLIB;
procedure fw_options_set(const name: UTF8String; value: Single);
function fw_options_get(const name: UTF8String): Single;
procedure fw_options_set_text(const name: UTF8String; const value: UTF8String);
function fw_options_get_text(const name: UTF8String): UTF8String;
procedure fw_options_add_action(const action: UTF8String; const label_: UTF8String);
function fw_options_menu(const title: UTF8String): FwBool;
procedure fw_options_menu_reset(); cdecl; external FWLIB;
{ fw_achievement.h }
procedure fw_counter_add(const name: UTF8String; amount: Double);
procedure fw_counter_set(const name: UTF8String; value: Double);
procedure fw_counter_max(const name: UTF8String; value: Double);
procedure fw_counter_min(const name: UTF8String; value: Double);
function fw_counter_get(const name: UTF8String): Double;
function fw_counter_has(const name: UTF8String): FwBool;
procedure fw_achievement_add(const id: UTF8String; const name: UTF8String; const description: UTF8String; goal: Double; hidden: FwBool);
procedure fw_achievement_bind_counter(const id: UTF8String; const counter: UTF8String);
function fw_achievement_unlock(const id: UTF8String): FwBool;
function fw_achievement_unlocked(const id: UTF8String): FwBool;
function fw_achievement_progress(const id: UTF8String): Single;
function fw_achievement_count(): LongInt; cdecl; external FWLIB;
function fw_achievement_unlocked_count(): LongInt; cdecl; external FWLIB;
function fw_achievement_id(index: LongInt): UTF8String;
function fw_achievement_name(const id: UTF8String): UTF8String;
function fw_achievement_description(const id: UTF8String): UTF8String;
function fw_achievement_just_unlocked(): UTF8String;
procedure fw_achievement_reset(); cdecl; external FWLIB;
function fw_achievement_load(): FwBool; cdecl; external FWLIB;
function fw_achievement_save(): FwBool; cdecl; external FWLIB;
procedure fw_achievement_draw_toasts(font: FwFont); cdecl; external FWLIB;
function fw_achievement_menu(const title: UTF8String): FwBool;
{ fw_atlas.h }
procedure fw_atlas_begin(page_size: LongInt); cdecl; external FWLIB;
function fw_atlas_add(const path: UTF8String): FwTexture;
function fw_atlas_add_texture(tex: FwTexture): FwTexture; cdecl; external FWLIB;
function fw_atlas_end(): LongInt; cdecl; external FWLIB;
function fw_atlas_page_count(): LongInt; cdecl; external FWLIB;
function fw_atlas_page(index: LongInt): FwTexture; cdecl; external FWLIB;
function fw_texture_page(tex: FwTexture): FwTexture; cdecl; external FWLIB;
{ fw_chunks.h }
function fw_chunks_create(chunk_size: LongInt; cell_w: Single; cell_h: Single; fill: LongInt): FwChunks; cdecl; external FWLIB;
procedure fw_chunks_free(chunks: FwChunks); cdecl; external FWLIB;
function fw_chunks_template(chunks: FwChunks): FwGrid; cdecl; external FWLIB;
procedure fw_chunks_set_radius(chunks: FwChunks; load: LongInt; keep: LongInt); cdecl; external FWLIB;
procedure fw_chunks_set_budget(chunks: FwChunks; per_update: LongInt); cdecl; external FWLIB;
procedure fw_chunks_set_files(chunks: FwChunks; const pattern: UTF8String);
function fw_chunks_data(chunks: FwChunks): FwData; cdecl; external FWLIB;
procedure fw_chunks_update(chunks: FwChunks; world_x: Single; world_y: Single); cdecl; external FWLIB;
function fw_chunks_poll(chunks: FwChunks): LongInt; cdecl; external FWLIB;
function fw_chunks_event_x(chunks: FwChunks): LongInt; cdecl; external FWLIB;
function fw_chunks_event_y(chunks: FwChunks): LongInt; cdecl; external FWLIB;
function fw_chunks_event_grid(chunks: FwChunks): FwGrid; cdecl; external FWLIB;
function fw_chunks_get(chunks: FwChunks; col: LongInt; row: LongInt): LongInt; cdecl; external FWLIB;
procedure fw_chunks_set(chunks: FwChunks; col: LongInt; row: LongInt; value: LongInt); cdecl; external FWLIB;
function fw_chunks_get_at(chunks: FwChunks; world_x: Single; world_y: Single): LongInt; cdecl; external FWLIB;
function fw_chunks_col_at(chunks: FwChunks; world_x: Single): LongInt; cdecl; external FWLIB;
function fw_chunks_row_at(chunks: FwChunks; world_y: Single): LongInt; cdecl; external FWLIB;
function fw_chunks_grid(chunks: FwChunks; cx: LongInt; cy: LongInt): FwGrid; cdecl; external FWLIB;
function fw_chunks_count(chunks: FwChunks): LongInt; cdecl; external FWLIB;
function fw_chunks_pending(chunks: FwChunks): LongInt; cdecl; external FWLIB;
procedure fw_chunks_store(chunks: FwChunks); cdecl; external FWLIB;
procedure fw_chunks_clear(chunks: FwChunks); cdecl; external FWLIB;
procedure fw_chunks_draw(chunks: FwChunks); cdecl; external FWLIB;
procedure fw_chunks_draw_tiles(chunks: FwChunks; tileset: FwTileset); cdecl; external FWLIB;
{ fw_lockstep.h }
function fw_lockstep_start(tick_rate: LongInt; delay: LongInt; seed: LongWord): FwBool; cdecl; external FWLIB;
procedure fw_lockstep_stop(); cdecl; external FWLIB;
function fw_lockstep_running(): FwBool; cdecl; external FWLIB;
function fw_lockstep_players(): LongInt; cdecl; external FWLIB;
function fw_lockstep_me(): LongInt; cdecl; external FWLIB;
function fw_lockstep_seed(): LongWord; cdecl; external FWLIB;
function fw_lockstep_player_left(player: LongInt): FwBool; cdecl; external FWLIB;
procedure fw_lockstep_send(const command: UTF8String);
function fw_lockstep_next_tick(): FwBool; cdecl; external FWLIB;
function fw_lockstep_tick(): LongInt; cdecl; external FWLIB;
function fw_lockstep_tick_seconds(): Single; cdecl; external FWLIB;
function fw_lockstep_command_count(): LongInt; cdecl; external FWLIB;
function fw_lockstep_command_player(index: LongInt): LongInt; cdecl; external FWLIB;
function fw_lockstep_command_text(index: LongInt): UTF8String;
procedure fw_lockstep_checksum(value: LongWord); cdecl; external FWLIB;
function fw_lockstep_mix(hash: LongWord; value: LongInt): LongWord; cdecl; external FWLIB;
function fw_lockstep_desync_tick(): LongInt; cdecl; external FWLIB;
function fw_lockstep_waiting(): FwBool; cdecl; external FWLIB;
function fw_lockstep_waiting_for(): LongInt; cdecl; external FWLIB;
function fw_lockstep_alpha(): Single; cdecl; external FWLIB;
{ fw_editor.h }
function fw_editor_open(grid: FwGrid; const path: UTF8String): FwBool;
procedure fw_editor_close(); cdecl; external FWLIB;
function fw_editor_active(): FwBool; cdecl; external FWLIB;
procedure fw_editor_add_brush(value: LongInt; const name: UTF8String);
procedure fw_editor_clear_brushes(); cdecl; external FWLIB;
procedure fw_editor_set_tilesets(ground: FwTileset; objects: FwTileset); cdecl; external FWLIB;
procedure fw_editor_update(); cdecl; external FWLIB;
procedure fw_editor_draw(); cdecl; external FWLIB;
procedure fw_editor_set_tool(tool: LongInt); cdecl; external FWLIB;
function fw_editor_tool(): LongInt; cdecl; external FWLIB;
procedure fw_editor_set_brush(index: LongInt); cdecl; external FWLIB;
function fw_editor_brush(): LongInt; cdecl; external FWLIB;
function fw_editor_undo(): FwBool; cdecl; external FWLIB;
function fw_editor_redo(): FwBool; cdecl; external FWLIB;
function fw_editor_undo_count(): LongInt; cdecl; external FWLIB;
function fw_editor_save(): FwBool; cdecl; external FWLIB;
function fw_editor_changed(): FwBool; cdecl; external FWLIB;
function fw_editor_hover_col(): LongInt; cdecl; external FWLIB;
function fw_editor_hover_row(): LongInt; cdecl; external FWLIB;
{ fw_skeleton.h }
function fw_skeleton_create(): FwSkeleton; cdecl; external FWLIB;
function fw_skeleton_load_dragonbones(const ske_path: UTF8String; const atlas_path: UTF8String): FwSkeleton;
procedure fw_skeleton_free(skeleton: FwSkeleton); cdecl; external FWLIB;
function fw_skeleton_add_bone(skeleton: FwSkeleton; const name: UTF8String; const parent: UTF8String; x: Single; y: Single; rotation: Single; length: Single): LongInt;
function fw_skeleton_add_part(skeleton: FwSkeleton; const name: UTF8String; const bone: UTF8String; texture: FwTexture; src_x: Single; src_y: Single; src_w: Single; src_h: Single; x: Single; y: Single; rotation: Single): LongInt;
function fw_skeleton_add_display(skeleton: FwSkeleton; const part: UTF8String; texture: FwTexture; src_x: Single; src_y: Single; src_w: Single; src_h: Single; x: Single; y: Single; rotation: Single): LongInt;
procedure fw_skeleton_key_move(skeleton: FwSkeleton; const animation: UTF8String; const bone: UTF8String; time: Single; x: Single; y: Single);
procedure fw_skeleton_key_turn(skeleton: FwSkeleton; const animation: UTF8String; const bone: UTF8String; time: Single; degrees: Single);
procedure fw_skeleton_key_scale(skeleton: FwSkeleton; const animation: UTF8String; const bone: UTF8String; time: Single; scale_x: Single; scale_y: Single);
procedure fw_skeleton_key_display(skeleton: FwSkeleton; const animation: UTF8String; const part: UTF8String; time: Single; display: LongInt);
procedure fw_skeleton_add_event(skeleton: FwSkeleton; const animation: UTF8String; time: Single; const name: UTF8String);
procedure fw_skeleton_set_length(skeleton: FwSkeleton; const animation: UTF8String; seconds: Single);
procedure fw_skeleton_play(skeleton: FwSkeleton; const animation: UTF8String; loop: FwBool);
procedure fw_skeleton_set_mix(skeleton: FwSkeleton; seconds: Single); cdecl; external FWLIB;
procedure fw_skeleton_set_speed(skeleton: FwSkeleton; speed: Single); cdecl; external FWLIB;
procedure fw_skeleton_update(skeleton: FwSkeleton; dt: Single); cdecl; external FWLIB;
function fw_skeleton_animation(skeleton: FwSkeleton): UTF8String;
function fw_skeleton_time(skeleton: FwSkeleton): Single; cdecl; external FWLIB;
function fw_skeleton_finished(skeleton: FwSkeleton): FwBool; cdecl; external FWLIB;
function fw_skeleton_poll_event(skeleton: FwSkeleton): UTF8String;
function fw_skeleton_animation_count(skeleton: FwSkeleton): LongInt; cdecl; external FWLIB;
function fw_skeleton_animation_name(skeleton: FwSkeleton; index: LongInt): UTF8String;
function fw_skeleton_animation_length(skeleton: FwSkeleton; const animation: UTF8String): Single;
procedure fw_skeleton_draw(skeleton: FwSkeleton; x: Single; y: Single; scale: Single; flip: FwBool); cdecl; external FWLIB;
procedure fw_skeleton_set_color(skeleton: FwSkeleton; tint: FwColor); cdecl; external FWLIB;
procedure fw_skeleton_draw_bones(skeleton: FwSkeleton; color: FwColor); cdecl; external FWLIB;
procedure fw_skeleton_bone_offset(skeleton: FwSkeleton; const bone: UTF8String; x: Single; y: Single; rotation: Single);
procedure fw_skeleton_set_display(skeleton: FwSkeleton; const part: UTF8String; display: LongInt);
function fw_skeleton_bone_x(skeleton: FwSkeleton; const bone: UTF8String; along: Single): Single;
function fw_skeleton_bone_y(skeleton: FwSkeleton; const bone: UTF8String; along: Single): Single;
function fw_skeleton_bone_rotation(skeleton: FwSkeleton; const bone: UTF8String): Single;
function fw_skeleton_bone_count(skeleton: FwSkeleton): LongInt; cdecl; external FWLIB;
function fw_skeleton_part_count(skeleton: FwSkeleton): LongInt; cdecl; external FWLIB;
{ fw_video.h }
function fw_video_load(const path: UTF8String): FwVideo;
procedure fw_video_free(video: FwVideo); cdecl; external FWLIB;
procedure fw_video_play(video: FwVideo); cdecl; external FWLIB;
procedure fw_video_pause(video: FwVideo); cdecl; external FWLIB;
procedure fw_video_stop(video: FwVideo); cdecl; external FWLIB;
procedure fw_video_seek(video: FwVideo; seconds: Single); cdecl; external FWLIB;
procedure fw_video_set_loop(video: FwVideo; loop: FwBool); cdecl; external FWLIB;
procedure fw_video_set_volume(video: FwVideo; volume: Single); cdecl; external FWLIB;
procedure fw_video_update(video: FwVideo; dt: Single); cdecl; external FWLIB;
procedure fw_video_draw(video: FwVideo; x: Single; y: Single; w: Single; h: Single); cdecl; external FWLIB;
procedure fw_video_draw_fit(video: FwVideo; x: Single; y: Single; w: Single; h: Single); cdecl; external FWLIB;
function fw_video_texture(video: FwVideo): FwTexture; cdecl; external FWLIB;
function fw_video_playing(video: FwVideo): FwBool; cdecl; external FWLIB;
function fw_video_finished(video: FwVideo): FwBool; cdecl; external FWLIB;
function fw_video_time(video: FwVideo): Single; cdecl; external FWLIB;
function fw_video_duration(video: FwVideo): Single; cdecl; external FWLIB;
function fw_video_fps(video: FwVideo): Single; cdecl; external FWLIB;
function fw_video_width(video: FwVideo): LongInt; cdecl; external FWLIB;
function fw_video_height(video: FwVideo): LongInt; cdecl; external FWLIB;
function fw_video_frame(video: FwVideo): LongInt; cdecl; external FWLIB;
function fw_video_has_audio(video: FwVideo): FwBool; cdecl; external FWLIB;
{ fw_mods.h }
function fw_mods_scan(const folder: UTF8String): LongInt;
function fw_mod_count(): LongInt; cdecl; external FWLIB;
function fw_mod_id(index: LongInt): UTF8String;
function fw_mod_title(index: LongInt): UTF8String;
function fw_mod_info(index: LongInt; const key: UTF8String): UTF8String;
function fw_mod_is_pack(index: LongInt): FwBool; cdecl; external FWLIB;
function fw_mod_enabled(index: LongInt): FwBool; cdecl; external FWLIB;
procedure fw_mod_set_enabled(index: LongInt; enabled: FwBool); cdecl; external FWLIB;
function fw_mod_move(index: LongInt; delta: LongInt): LongInt; cdecl; external FWLIB;
function fw_mod_find(const id: UTF8String): LongInt;
function fw_mods_apply(): LongInt; cdecl; external FWLIB;
function fw_mods_save_order(const path: UTF8String): FwBool;
function fw_mods_load_order(const path: UTF8String): FwBool;
{ fw_snapshot.h }
function fw_snapshot_save(const png_path: UTF8String): FwBool;
function fw_snapshot_compare(const reference_path: UTF8String; tolerance: LongInt; const diff_path: UTF8String): LongInt;
function fw_snapshot_diff_x(): LongInt; cdecl; external FWLIB;
function fw_snapshot_diff_y(): LongInt; cdecl; external FWLIB;
function fw_snapshot_diff_w(): LongInt; cdecl; external FWLIB;
function fw_snapshot_diff_h(): LongInt; cdecl; external FWLIB;
function fw_snapshot_max_delta(): LongInt; cdecl; external FWLIB;
{ fw_rigid.h }
procedure fw_rigid_set_gravity(gx: Single; gy: Single); cdecl; external FWLIB;
procedure fw_rigid_set_iterations(iterations: LongInt); cdecl; external FWLIB;
procedure fw_rigid_set_paused(paused: FwBool); cdecl; external FWLIB;
procedure fw_rigid_clear(); cdecl; external FWLIB;
function fw_rigid_count(): LongInt; cdecl; external FWLIB;
function fw_rigid_add_tilemap(map: FwTilemap; layer: LongInt): LongInt; cdecl; external FWLIB;
function fw_rigid_box(x: Single; y: Single; w: Single; h: Single; density: Single): FwRigid; cdecl; external FWLIB;
function fw_rigid_circle(x: Single; y: Single; radius: Single; density: Single): FwRigid; cdecl; external FWLIB;
function fw_rigid_polygon(x: Single; y: Single; const points: UTF8String; density: Single): FwRigid;
procedure fw_rigid_free(body: FwRigid); cdecl; external FWLIB;
function fw_rigid_is_valid(body: FwRigid): FwBool; cdecl; external FWLIB;
function fw_rigid_x(body: FwRigid): Single; cdecl; external FWLIB;
function fw_rigid_y(body: FwRigid): Single; cdecl; external FWLIB;
function fw_rigid_angle(body: FwRigid): Single; cdecl; external FWLIB;
procedure fw_rigid_set_position(body: FwRigid; x: Single; y: Single); cdecl; external FWLIB;
procedure fw_rigid_set_angle(body: FwRigid; degrees: Single); cdecl; external FWLIB;
function fw_rigid_vx(body: FwRigid): Single; cdecl; external FWLIB;
function fw_rigid_vy(body: FwRigid): Single; cdecl; external FWLIB;
function fw_rigid_spin(body: FwRigid): Single; cdecl; external FWLIB;
procedure fw_rigid_set_velocity(body: FwRigid; vx: Single; vy: Single); cdecl; external FWLIB;
procedure fw_rigid_set_spin(body: FwRigid; degrees_per_second: Single); cdecl; external FWLIB;
procedure fw_rigid_apply_impulse(body: FwRigid; ix: Single; iy: Single; at_x: Single; at_y: Single); cdecl; external FWLIB;
procedure fw_rigid_apply_force(body: FwRigid; fx: Single; fy: Single; at_x: Single; at_y: Single); cdecl; external FWLIB;
procedure fw_rigid_apply_torque(body: FwRigid; torque: Single); cdecl; external FWLIB;
procedure fw_rigid_set_friction(body: FwRigid; friction: Single); cdecl; external FWLIB;
procedure fw_rigid_set_bounce(body: FwRigid; restitution: Single); cdecl; external FWLIB;
procedure fw_rigid_set_damping(body: FwRigid; linear: Single; angular: Single); cdecl; external FWLIB;
procedure fw_rigid_set_gravity_scale(body: FwRigid; scale: Single); cdecl; external FWLIB;
procedure fw_rigid_set_fixed_rotation(body: FwRigid; fixed: FwBool); cdecl; external FWLIB;
procedure fw_rigid_set_layers(body: FwRigid; category: LongWord; mask: LongWord); cdecl; external FWLIB;
function fw_rigid_mass(body: FwRigid): Single; cdecl; external FWLIB;
function fw_rigid_shape(body: FwRigid): LongInt; cdecl; external FWLIB;
function fw_rigid_radius(body: FwRigid): Single; cdecl; external FWLIB;
function fw_rigid_point_count(body: FwRigid): LongInt; cdecl; external FWLIB;
function fw_rigid_point_x(body: FwRigid; index: LongInt): Single; cdecl; external FWLIB;
function fw_rigid_point_y(body: FwRigid; index: LongInt): Single; cdecl; external FWLIB;
function fw_rigid_touching(a: FwRigid; b: FwRigid): FwBool; cdecl; external FWLIB;
function fw_rigid_contact_count(body: FwRigid): LongInt; cdecl; external FWLIB;
function fw_rigid_hit_count(): LongInt; cdecl; external FWLIB;
function fw_rigid_hit_a(index: LongInt): FwRigid; cdecl; external FWLIB;
function fw_rigid_hit_b(index: LongInt): FwRigid; cdecl; external FWLIB;
function fw_rigid_hit_speed(index: LongInt): Single; cdecl; external FWLIB;
function fw_rigid_hit_x(index: LongInt): Single; cdecl; external FWLIB;
function fw_rigid_hit_y(index: LongInt): Single; cdecl; external FWLIB;
function fw_rigid_at(x: Single; y: Single): FwRigid; cdecl; external FWLIB;
function fw_rigid_raycast(x1: Single; y1: Single; x2: Single; y2: Single): FwRigid; cdecl; external FWLIB;
function fw_rigid_ray_x(): Single; cdecl; external FWLIB;
function fw_rigid_ray_y(): Single; cdecl; external FWLIB;
function fw_rigid_ray_normal_x(): Single; cdecl; external FWLIB;
function fw_rigid_ray_normal_y(): Single; cdecl; external FWLIB;
function fw_rigid_ray_fraction(): Single; cdecl; external FWLIB;
function fw_joint_pin(a: FwRigid; b: FwRigid; x: Single; y: Single): FwJoint; cdecl; external FWLIB;
function fw_joint_distance(a: FwRigid; ax: Single; ay: Single; b: FwRigid; bx: Single; by: Single): FwJoint; cdecl; external FWLIB;
function fw_joint_mouse(body: FwRigid; x: Single; y: Single; max_force: Single): FwJoint; cdecl; external FWLIB;
procedure fw_joint_free(joint: FwJoint); cdecl; external FWLIB;
function fw_joint_is_valid(joint: FwJoint): FwBool; cdecl; external FWLIB;
function fw_joint_type(joint: FwJoint): LongInt; cdecl; external FWLIB;
procedure fw_joint_set_target(joint: FwJoint; x: Single; y: Single); cdecl; external FWLIB;
procedure fw_joint_set_motor(joint: FwJoint; degrees_per_second: Single; max_torque: Single); cdecl; external FWLIB;
procedure fw_joint_set_limits(joint: FwJoint; min_degrees: Single; max_degrees: Single); cdecl; external FWLIB;
procedure fw_joint_set_length(joint: FwJoint; length: Single); cdecl; external FWLIB;
procedure fw_joint_set_spring(joint: FwJoint; hz: Single; damping: Single); cdecl; external FWLIB;
procedure fw_joint_set_rope(joint: FwJoint; rope: FwBool); cdecl; external FWLIB;
procedure fw_joint_set_break_force(joint: FwJoint; max_force: Single); cdecl; external FWLIB;
function fw_joint_broken(joint: FwJoint): FwBool; cdecl; external FWLIB;
function fw_joint_force(joint: FwJoint): Single; cdecl; external FWLIB;
function fw_joint_angle(joint: FwJoint): Single; cdecl; external FWLIB;
function fw_joint_ax(joint: FwJoint): Single; cdecl; external FWLIB;
function fw_joint_ay(joint: FwJoint): Single; cdecl; external FWLIB;
function fw_joint_bx(joint: FwJoint): Single; cdecl; external FWLIB;
function fw_joint_by(joint: FwJoint): Single; cdecl; external FWLIB;
procedure fw_rigid_draw(body: FwRigid; fill: FwColor; line: FwColor); cdecl; external FWLIB;
procedure fw_joint_draw(joint: FwJoint; color: FwColor); cdecl; external FWLIB;
procedure fw_rigid_draw_world(line: FwColor); cdecl; external FWLIB;
{ fw_effects.h }
function fw_effects_supported(): FwBool; cdecl; external FWLIB;
procedure fw_effects_set(effect: LongInt; amount: Single); cdecl; external FWLIB;
procedure fw_effects_pulse(effect: LongInt; amount: Single; seconds: Single); cdecl; external FWLIB;
function fw_effects_get(effect: LongInt): Single; cdecl; external FWLIB;
function fw_effects_active(): FwBool; cdecl; external FWLIB;
procedure fw_effects_clear(); cdecl; external FWLIB;
procedure fw_effects_begin(); cdecl; external FWLIB;
procedure fw_effects_end(); cdecl; external FWLIB;
{ fw_link.h }
function fw_link_host(port: LongInt; max_peers: LongInt; const name: UTF8String): FwBool;
function fw_link_connect(const host: UTF8String; port: LongInt): FwBool;
procedure fw_link_close(); cdecl; external FWLIB;
function fw_link_is_host(): FwBool; cdecl; external FWLIB;
function fw_link_is_connected(): FwBool; cdecl; external FWLIB;
function fw_link_me(): LongInt; cdecl; external FWLIB;
function fw_link_poll(): LongInt; cdecl; external FWLIB;
function fw_link_event_peer(): LongInt; cdecl; external FWLIB;
function fw_link_event_text(): UTF8String;
function fw_link_event_address(): UTF8String;
function fw_link_send(peer: LongInt; const text: UTF8String; mode: LongInt): FwBool;
procedure fw_link_broadcast(const text: UTF8String; mode: LongInt);
procedure fw_link_kick(peer: LongInt); cdecl; external FWLIB;
function fw_link_peer_count(): LongInt; cdecl; external FWLIB;
function fw_link_peer(index: LongInt): LongInt; cdecl; external FWLIB;
function fw_link_ping(peer: LongInt): Single; cdecl; external FWLIB;
function fw_link_discover(port: LongInt): FwBool; cdecl; external FWLIB;
procedure fw_link_simulate(lag_ms: Single; jitter_ms: Single; loss_percent: Single); cdecl; external FWLIB;
{ fw_replica.h }
procedure fw_replica_set_rate(per_second: LongInt); cdecl; external FWLIB;
procedure fw_replica_set_delay(ms: Single); cdecl; external FWLIB;
procedure fw_replica_set(id: LongInt; x: Single; y: Single; angle: Single; state: LongInt); cdecl; external FWLIB;
procedure fw_replica_remove(id: LongInt); cdecl; external FWLIB;
function fw_replica_next_input(peer: LongInt): FwBool; cdecl; external FWLIB;
function fw_replica_input_buttons(): LongInt; cdecl; external FWLIB;
function fw_replica_input_x(): Single; cdecl; external FWLIB;
function fw_replica_input_y(): Single; cdecl; external FWLIB;
procedure fw_replica_send_input(buttons: LongInt; x: Single; y: Single); cdecl; external FWLIB;
function fw_replica_pending_count(): LongInt; cdecl; external FWLIB;
function fw_replica_pending_buttons(index: LongInt): LongInt; cdecl; external FWLIB;
function fw_replica_pending_x(index: LongInt): Single; cdecl; external FWLIB;
function fw_replica_pending_y(index: LongInt): Single; cdecl; external FWLIB;
function fw_replica_count(): LongInt; cdecl; external FWLIB;
function fw_replica_id(index: LongInt): LongInt; cdecl; external FWLIB;
function fw_replica_exists(id: LongInt): FwBool; cdecl; external FWLIB;
function fw_replica_x(id: LongInt): Single; cdecl; external FWLIB;
function fw_replica_y(id: LongInt): Single; cdecl; external FWLIB;
function fw_replica_angle(id: LongInt): Single; cdecl; external FWLIB;
function fw_replica_state(id: LongInt): LongInt; cdecl; external FWLIB;
function fw_replica_latest_x(id: LongInt): Single; cdecl; external FWLIB;
function fw_replica_latest_y(id: LongInt): Single; cdecl; external FWLIB;
function fw_replica_latest_angle(id: LongInt): Single; cdecl; external FWLIB;
{ fw_lobby.h }
procedure fw_lobby_set_name(const name: UTF8String);
procedure fw_lobby_set_ready(ready: FwBool); cdecl; external FWLIB;
function fw_lobby_count(): LongInt; cdecl; external FWLIB;
function fw_lobby_player(index: LongInt): LongInt; cdecl; external FWLIB;
function fw_lobby_name(peer: LongInt): UTF8String;
function fw_lobby_is_ready(peer: LongInt): FwBool; cdecl; external FWLIB;
function fw_lobby_all_ready(): FwBool; cdecl; external FWLIB;
procedure fw_lobby_start(const text: UTF8String);
function fw_lobby_started(): FwBool; cdecl; external FWLIB;
function fw_lobby_start_text(): UTF8String;
{ fw_fixed.h }
function fw_fx_int(whole: LongInt): LongInt; cdecl; external FWLIB;
function fw_fx_ratio(numerator: LongInt; denominator: LongInt): LongInt; cdecl; external FWLIB;
function fw_fx_parse(const text: UTF8String): LongInt;
function fw_fx_from_float(value: Single): LongInt; cdecl; external FWLIB;
function fw_fx_to_float(value: LongInt): Single; cdecl; external FWLIB;
function fw_fx_to_int(value: LongInt): LongInt; cdecl; external FWLIB;
function fw_fx_round(value: LongInt): LongInt; cdecl; external FWLIB;
function fw_fx_text(value: LongInt; decimals: LongInt): UTF8String;
function fw_fx_mul(a: LongInt; b: LongInt): LongInt; cdecl; external FWLIB;
function fw_fx_div(a: LongInt; b: LongInt): LongInt; cdecl; external FWLIB;
function fw_fx_sqrt(value: LongInt): LongInt; cdecl; external FWLIB;
function fw_fx_lerp(a: LongInt; b: LongInt; t: LongInt): LongInt; cdecl; external FWLIB;
function fw_fx_sin(degrees: LongInt): LongInt; cdecl; external FWLIB;
function fw_fx_cos(degrees: LongInt): LongInt; cdecl; external FWLIB;
function fw_fx_atan2(y: LongInt; x: LongInt): LongInt; cdecl; external FWLIB;
function fw_fx_angle_diff(from: LongInt; to_: LongInt): LongInt; cdecl; external FWLIB;
function fw_fx_length(x: LongInt; y: LongInt): LongInt; cdecl; external FWLIB;
function fw_fx_distance(x1: LongInt; y1: LongInt; x2: LongInt; y2: LongInt): LongInt; cdecl; external FWLIB;
function fw_fx_signature(): LongWord; cdecl; external FWLIB;
{ fw_rich.h }
procedure fw_rich_set_icon(const name: UTF8String; tex: FwTexture; src_x: Single; src_y: Single; src_w: Single; src_h: Single);
procedure fw_rich_set_color(const name: UTF8String; color: FwColor);
function fw_rich_draw(font: FwFont; const text: UTF8String; x: Single; y: Single; max_width: Single; align: LongInt; color: FwColor): LongInt;
function fw_rich_draw_partial(font: FwFont; const text: UTF8String; x: Single; y: Single; max_width: Single; align: LongInt; color: FwColor; visible: LongInt): LongInt;
function fw_rich_width(font: FwFont; const text: UTF8String; max_width: Single): LongInt;
function fw_rich_height(font: FwFont; const text: UTF8String; max_width: Single): LongInt;
function fw_rich_length(const text: UTF8String): LongInt;
function fw_rich_plain(const text: UTF8String): UTF8String;
{ fw_layout.h }
procedure fw_layout_screen(); cdecl; external FWLIB;
procedure fw_layout_set(x: Single; y: Single; w: Single; h: Single); cdecl; external FWLIB;
procedure fw_layout_anchor(anchor: LongInt; w: Single; h: Single; margin: Single); cdecl; external FWLIB;
procedure fw_layout_cut_top(h: Single); cdecl; external FWLIB;
procedure fw_layout_cut_bottom(h: Single); cdecl; external FWLIB;
procedure fw_layout_cut_left(w: Single); cdecl; external FWLIB;
procedure fw_layout_cut_right(w: Single); cdecl; external FWLIB;
procedure fw_layout_inset(pixels: Single); cdecl; external FWLIB;
procedure fw_layout_rest(); cdecl; external FWLIB;
procedure fw_layout_grid(cols: LongInt; rows: LongInt; index: LongInt); cdecl; external FWLIB;
procedure fw_layout_use(); cdecl; external FWLIB;
procedure fw_layout_push(); cdecl; external FWLIB;
procedure fw_layout_pop(); cdecl; external FWLIB;
function fw_layout_x(): Single; cdecl; external FWLIB;
function fw_layout_y(): Single; cdecl; external FWLIB;
function fw_layout_w(): Single; cdecl; external FWLIB;
function fw_layout_h(): Single; cdecl; external FWLIB;
function fw_layout_hovered(): FwBool; cdecl; external FWLIB;
{ fw_drag.h }
function fw_drag_source(x: Single; y: Single; w: Single; h: Single; kind: LongInt; value: LongInt): FwBool; cdecl; external FWLIB;
function fw_drag_over(x: Single; y: Single; w: Single; h: Single): FwBool; cdecl; external FWLIB;
function fw_drag_drop(x: Single; y: Single; w: Single; h: Single): FwBool; cdecl; external FWLIB;
function fw_drag_missed(): FwBool; cdecl; external FWLIB;
function fw_drag_active(): FwBool; cdecl; external FWLIB;
function fw_drag_kind(): LongInt; cdecl; external FWLIB;
function fw_drag_value(): LongInt; cdecl; external FWLIB;
function fw_drag_x(): Single; cdecl; external FWLIB;
function fw_drag_y(): Single; cdecl; external FWLIB;
function fw_drag_from_x(): Single; cdecl; external FWLIB;
function fw_drag_from_y(): Single; cdecl; external FWLIB;
procedure fw_drag_cancel(); cdecl; external FWLIB;
{ fw_procgen.h }
function fw_rng_create(seed: LongWord): FwRng; cdecl; external FWLIB;
procedure fw_rng_free(rng: FwRng); cdecl; external FWLIB;
procedure fw_rng_seed(rng: FwRng; seed: LongWord); cdecl; external FWLIB;
function fw_rng_state(rng: FwRng): LongWord; cdecl; external FWLIB;
function fw_rng_int(rng: FwRng; min: LongInt; max: LongInt): LongInt; cdecl; external FWLIB;
function fw_rng_float(rng: FwRng; min: Single; max: Single): Single; cdecl; external FWLIB;
function fw_rng_pick(rng: FwRng; const weights: UTF8String): LongInt;
function fw_seed_text(const text: UTF8String): LongWord;
function fw_seed_mix(seed: LongWord; a: LongInt; b: LongInt): LongWord; cdecl; external FWLIB;
function fw_scatter(rng: FwRng; x: Single; y: Single; w: Single; h: Single; min_dist: Single; max_points: LongInt): LongInt; cdecl; external FWLIB;
function fw_scatter_grid(grid: FwGrid; rng: FwRng; const chars: UTF8String; min_cells: Single; max_points: LongInt): LongInt;
function fw_scatter_x(index: LongInt): Single; cdecl; external FWLIB;
function fw_scatter_y(index: LongInt): Single; cdecl; external FWLIB;
procedure fw_grid_biomes(grid: FwGrid; seed: LongWord; scale: Single; island: Single; const table: UTF8String);
function fw_grid_synthesize(grid: FwGrid; sample: FwGrid; seed: LongWord; free_value: LongInt): FwBool; cdecl; external FWLIB;
function fw_names_create(const examples: UTF8String; order: LongInt): FwNames;
procedure fw_names_free(names: FwNames); cdecl; external FWLIB;
function fw_names_make(names: FwNames; rng: FwRng; min_len: LongInt; max_len: LongInt): UTF8String;
{ fw_space.h }
function fw_space_create(cell_size: Single): FwSpace; cdecl; external FWLIB;
procedure fw_space_free(space: FwSpace); cdecl; external FWLIB;
procedure fw_space_clear(space: FwSpace); cdecl; external FWLIB;
procedure fw_space_set(space: FwSpace; id: LongInt; x: Single; y: Single; radius: Single); cdecl; external FWLIB;
procedure fw_space_remove(space: FwSpace; id: LongInt); cdecl; external FWLIB;
function fw_space_has(space: FwSpace; id: LongInt): FwBool; cdecl; external FWLIB;
function fw_space_count(space: FwSpace): LongInt; cdecl; external FWLIB;
function fw_space_query_radius(space: FwSpace; x: Single; y: Single; radius: Single): LongInt; cdecl; external FWLIB;
function fw_space_query_rect(space: FwSpace; x: Single; y: Single; w: Single; h: Single): LongInt; cdecl; external FWLIB;
function fw_space_result(index: LongInt): LongInt; cdecl; external FWLIB;
function fw_space_nearest(space: FwSpace; x: Single; y: Single; max_distance: Single; except_id: LongInt): LongInt; cdecl; external FWLIB;
{ fw_jobs.h }
function fw_path_request(grid: FwGrid; fc: LongInt; fr: LongInt; tc: LongInt; tr: LongInt; const walkable: UTF8String; diagonal: FwBool): FwJob;
function fw_job_done(job: FwJob): FwBool; cdecl; external FWLIB;
procedure fw_job_wait(job: FwJob); cdecl; external FWLIB;
function fw_job_path_length(job: FwJob): LongInt; cdecl; external FWLIB;
function fw_job_path_col(job: FwJob; step: LongInt): LongInt; cdecl; external FWLIB;
function fw_job_path_row(job: FwJob; step: LongInt): LongInt; cdecl; external FWLIB;
function fw_job_path_cost(job: FwJob): Single; cdecl; external FWLIB;
procedure fw_job_free(job: FwJob); cdecl; external FWLIB;
function fw_jobs_pending(): LongInt; cdecl; external FWLIB;
procedure fw_jobs_wait_all(); cdecl; external FWLIB;
procedure fw_jobs_set_threads(count: LongInt); cdecl; external FWLIB;
function fw_jobs_threads(): LongInt; cdecl; external FWLIB;
{ fw_access.h }
procedure fw_access_set_colorblind(type_: LongInt; strength: Single); cdecl; external FWLIB;
procedure fw_access_simulate_colorblind(type_: LongInt); cdecl; external FWLIB;
function fw_access_colorblind(): LongInt; cdecl; external FWLIB;
function fw_access_simulating(): FwBool; cdecl; external FWLIB;
procedure fw_access_set_text_scale(scale: Single); cdecl; external FWLIB;
function fw_access_text_scale(): Single; cdecl; external FWLIB;
procedure fw_access_set_shake(amount: Single); cdecl; external FWLIB;
function fw_access_shake(): Single; cdecl; external FWLIB;
procedure fw_access_set_flashes(amount: Single); cdecl; external FWLIB;
function fw_access_flashes(): Single; cdecl; external FWLIB;
procedure fw_access_reset(); cdecl; external FWLIB;
{ fw_subtitles.h }
procedure fw_subtitle_show(const speaker: UTF8String; const text: UTF8String; seconds: Single);
procedure fw_subtitle_clear(); cdecl; external FWLIB;
procedure fw_subtitles_set_enabled(on: FwBool); cdecl; external FWLIB;
function fw_subtitles_enabled(): FwBool; cdecl; external FWLIB;
procedure fw_sound_set_caption(sound: FwSound; const text: UTF8String);
procedure fw_subtitles_set_captions(on: FwBool); cdecl; external FWLIB;
function fw_subtitles_captions(): FwBool; cdecl; external FWLIB;
procedure fw_subtitles_set_font(font: FwFont); cdecl; external FWLIB;
procedure fw_subtitles_set_colors(text: FwColor; speaker: FwColor; background: FwColor); cdecl; external FWLIB;
procedure fw_subtitles_set_margin(bottom: Single); cdecl; external FWLIB;
procedure fw_subtitles_draw(); cdecl; external FWLIB;
function fw_subtitles_count(): LongInt; cdecl; external FWLIB;
function fw_subtitles_line(index: LongInt): UTF8String;
{ fw_score.h }
function fw_score_add_layer(const name: UTF8String; const path: UTF8String): LongInt;
function fw_score_add_sound(const name: UTF8String; sound: FwSound): LongInt;
procedure fw_score_clear(); cdecl; external FWLIB;
function fw_score_layer_count(): LongInt; cdecl; external FWLIB;
procedure fw_score_play(fade_in_seconds: Single); cdecl; external FWLIB;
procedure fw_score_stop(fade_out_seconds: Single); cdecl; external FWLIB;
procedure fw_score_pause(paused: FwBool); cdecl; external FWLIB;
function fw_score_playing(): FwBool; cdecl; external FWLIB;
procedure fw_score_set_layer(const name: UTF8String; volume: Single; seconds: Single);
procedure fw_score_set_layer_on_bar(const name: UTF8String; volume: Single; seconds: Single);
function fw_score_layer(const name: UTF8String): Single;
procedure fw_score_layer_range(const name: UTF8String; from: Single; to_: Single);
procedure fw_score_set_intensity(intensity: Single; seconds: Single); cdecl; external FWLIB;
function fw_score_intensity(): Single; cdecl; external FWLIB;
procedure fw_score_set_tempo(bpm: Single; beats_per_bar: LongInt); cdecl; external FWLIB;
function fw_score_position(): Double; cdecl; external FWLIB;
function fw_score_on_beat(): FwBool; cdecl; external FWLIB;
function fw_score_on_bar(): FwBool; cdecl; external FWLIB;
function fw_score_beat_in_bar(): LongInt; cdecl; external FWLIB;
function fw_score_beats(): Int64; cdecl; external FWLIB;
procedure fw_score_stinger(sound: FwSound); cdecl; external FWLIB;
{ fw_rollback.h }
function fw_rollback_start(players: LongInt; input_delay: LongInt; state_size: LongInt): FwBool; cdecl; external FWLIB;
procedure fw_rollback_stop(); cdecl; external FWLIB;
function fw_rollback_running(): FwBool; cdecl; external FWLIB;
function fw_rollback_players(): LongInt; cdecl; external FWLIB;
function fw_rollback_me(): LongInt; cdecl; external FWLIB;
procedure fw_rollback_set_rate(fps: LongInt); cdecl; external FWLIB;
procedure fw_rollback_set_lag(player: LongInt; frames: LongInt); cdecl; external FWLIB;
procedure fw_rollback_set_input(player: LongInt; buttons: LongInt); cdecl; external FWLIB;
function fw_rollback_next_frame(): FwBool; cdecl; external FWLIB;
function fw_rollback_frame(): LongInt; cdecl; external FWLIB;
function fw_rollback_input(player: LongInt): LongInt; cdecl; external FWLIB;
function fw_rollback_input_guessed(player: LongInt): FwBool; cdecl; external FWLIB;
function fw_rollback_resimulating(): FwBool; cdecl; external FWLIB;
procedure fw_rollback_set(index: LongInt; value: LongInt); cdecl; external FWLIB;
function fw_rollback_get(index: LongInt): LongInt; cdecl; external FWLIB;
function fw_rollback_random(max: LongInt): LongInt; cdecl; external FWLIB;
function fw_rollback_rollbacks(): LongInt; cdecl; external FWLIB;
function fw_rollback_last_depth(): LongInt; cdecl; external FWLIB;
function fw_rollback_confirmed_frame(): LongInt; cdecl; external FWLIB;
function fw_rollback_waiting(): FwBool; cdecl; external FWLIB;
function fw_rollback_desync_frame(): LongInt; cdecl; external FWLIB;
function fw_rollback_player_left(player: LongInt): FwBool; cdecl; external FWLIB;
{ fw_prompt.h }
function fw_input_device(): LongInt; cdecl; external FWLIB;
function fw_input_device_changed(): FwBool; cdecl; external FWLIB;
function fw_input_last_pad(): LongInt; cdecl; external FWLIB;
function fw_pad_style(pad: LongInt): LongInt; cdecl; external FWLIB;
procedure fw_prompt_set_device(device: LongInt); cdecl; external FWLIB;
procedure fw_prompt_set_pad_style(style: LongInt); cdecl; external FWLIB;
function fw_prompt_device(): LongInt; cdecl; external FWLIB;
function fw_prompt_pad_style(): LongInt; cdecl; external FWLIB;
procedure fw_prompt_set_font(font: FwFont); cdecl; external FWLIB;
function fw_prompt_label(const action: UTF8String): UTF8String;
function fw_prompt_draw(const action: UTF8String; x: Single; y: Single; size: Single): Single;
function fw_prompt_draw_key(key: LongInt; x: Single; y: Single; size: Single): Single; cdecl; external FWLIB;
function fw_prompt_draw_pad_button(button: LongInt; x: Single; y: Single; size: Single): Single; cdecl; external FWLIB;
function fw_prompt_text(const text: UTF8String; x: Single; y: Single; color: FwColor): Single;
function fw_prompt_text_width(const text: UTF8String): Single;
{ fw_speech.h }
function fw_speech_available(): FwBool; cdecl; external FWLIB;
procedure fw_speech_set_enabled(enabled: FwBool); cdecl; external FWLIB;
function fw_speech_enabled(): FwBool; cdecl; external FWLIB;
procedure fw_speech_set_auto(what: LongInt); cdecl; external FWLIB;
function fw_speech_auto(): LongInt; cdecl; external FWLIB;
procedure fw_speech_say(const text: UTF8String);
procedure fw_speech_say_now(const text: UTF8String);
procedure fw_speech_stop(); cdecl; external FWLIB;
function fw_speech_speaking(): FwBool; cdecl; external FWLIB;
function fw_speech_last(): UTF8String;
procedure fw_speech_set_rate(rate: LongInt); cdecl; external FWLIB;
procedure fw_speech_set_volume(volume: Single); cdecl; external FWLIB;
function fw_speech_voice_count(): LongInt; cdecl; external FWLIB;
function fw_speech_voice_name(index: LongInt): UTF8String;
function fw_speech_voice_language(index: LongInt): UTF8String;
function fw_speech_set_voice(index: LongInt): FwBool; cdecl; external FWLIB;
function fw_speech_set_language(const code: UTF8String): FwBool;
function fw_speech_voice(): LongInt; cdecl; external FWLIB;
{ fw_blackbox.h }
function fw_blackbox_start(): FwBool; cdecl; external FWLIB;
procedure fw_blackbox_stop(); cdecl; external FWLIB;
function fw_blackbox_running(): FwBool; cdecl; external FWLIB;
procedure fw_blackbox_set_folder(const folder: UTF8String);
function fw_blackbox_folder(): UTF8String;
procedure fw_blackbox_set_hang_seconds(seconds: Single); cdecl; external FWLIB;
procedure fw_blackbox_note(const key: UTF8String; const value: UTF8String);
function fw_blackbox_report(const reason: UTF8String): FwBool;
function fw_blackbox_pending(): FwBool; cdecl; external FWLIB;
function fw_blackbox_pending_text(): UTF8String;
procedure fw_blackbox_dismiss(); cdecl; external FWLIB;
{ fw_console.h }
procedure fw_console_set_key(key: LongInt); cdecl; external FWLIB;
procedure fw_console_set_open(open: FwBool); cdecl; external FWLIB;
function fw_console_is_open(): FwBool; cdecl; external FWLIB;
procedure fw_console_print(const text: UTF8String);
procedure fw_console_clear(); cdecl; external FWLIB;
function fw_console_line_count(): LongInt; cdecl; external FWLIB;
function fw_console_line(index: LongInt): UTF8String;
procedure fw_console_run(const line: UTF8String);
function fw_console_add_command(const name: UTF8String; const help: UTF8String): FwBool;
function fw_console_next(): FwBool; cdecl; external FWLIB;
function fw_console_command(): UTF8String;
function fw_console_arg_count(): LongInt; cdecl; external FWLIB;
function fw_console_arg(index: LongInt): UTF8String;
function fw_console_arg_number(index: LongInt; fallback: Single): Single; cdecl; external FWLIB;
function fw_cvar_add(const name: UTF8String; value: Single; min: Single; max: Single; const help: UTF8String): FwBool;
function fw_cvar_add_text(const name: UTF8String; const value: UTF8String; const help: UTF8String): FwBool;
function fw_cvar_get(const name: UTF8String): Single;
function fw_cvar_get_text(const name: UTF8String): UTF8String;
procedure fw_cvar_set(const name: UTF8String; value: Single);
procedure fw_cvar_set_text(const name: UTF8String; const value: UTF8String);
function fw_cvar_changed(const name: UTF8String): FwBool;
procedure fw_cvar_reset(const name: UTF8String);
function fw_cvar_set_file(const path: UTF8String): FwBool;
{ fw_rewind.h }
function fw_rewind_start(seconds: Single; values: LongInt): FwBool; cdecl; external FWLIB;
procedure fw_rewind_stop(); cdecl; external FWLIB;
function fw_rewind_running(): FwBool; cdecl; external FWLIB;
procedure fw_rewind_clear(); cdecl; external FWLIB;
procedure fw_rewind_set(index: LongInt; value: Double); cdecl; external FWLIB;
function fw_rewind_get(index: LongInt): Double; cdecl; external FWLIB;
procedure fw_rewind_record(); cdecl; external FWLIB;
function fw_rewind_back(frames: LongInt): LongInt; cdecl; external FWLIB;
function fw_rewind_forward(frames: LongInt): LongInt; cdecl; external FWLIB;
function fw_rewind_at_end(): FwBool; cdecl; external FWLIB;
function fw_rewind_peek(frames_ago: LongInt; index: LongInt): Double; cdecl; external FWLIB;
function fw_rewind_count(): LongInt; cdecl; external FWLIB;
function fw_rewind_position(): LongInt; cdecl; external FWLIB;
function fw_rewind_seconds(): Single; cdecl; external FWLIB;
{ fw_wake.h }
function fw_wake_create(near_distance: Single; far_distance: Single): FwWake; cdecl; external FWLIB;
procedure fw_wake_free(wake: FwWake); cdecl; external FWLIB;
procedure fw_wake_set_distances(wake: FwWake; near_distance: Single; far_distance: Single); cdecl; external FWLIB;
procedure fw_wake_set_interval(wake: FwWake; frames: LongInt); cdecl; external FWLIB;
procedure fw_wake_set(wake: FwWake; id: LongInt; x: Single; y: Single); cdecl; external FWLIB;
procedure fw_wake_remove(wake: FwWake; id: LongInt); cdecl; external FWLIB;
procedure fw_wake_clear(wake: FwWake); cdecl; external FWLIB;
procedure fw_wake_set_always(wake: FwWake; id: LongInt; always: FwBool); cdecl; external FWLIB;
procedure fw_wake_alert(wake: FwWake; id: LongInt; seconds: Single); cdecl; external FWLIB;
procedure fw_wake_add_focus(wake: FwWake; x: Single; y: Single); cdecl; external FWLIB;
procedure fw_wake_update(wake: FwWake; x: Single; y: Single; dt: Single); cdecl; external FWLIB;
function fw_wake_thinks(wake: FwWake; id: LongInt): FwBool; cdecl; external FWLIB;
function fw_wake_dt(wake: FwWake; id: LongInt): Single; cdecl; external FWLIB;
function fw_wake_level(wake: FwWake; id: LongInt): LongInt; cdecl; external FWLIB;
function fw_wake_changed(wake: FwWake; id: LongInt): FwBool; cdecl; external FWLIB;
function fw_wake_count(wake: FwWake; level: LongInt): LongInt; cdecl; external FWLIB;
procedure fw_wake_draw_debug(wake: FwWake); cdecl; external FWLIB;
{ fw_stance.h }
function fw_stance_create(): FwStance; cdecl; external FWLIB;
procedure fw_stance_free(rules: FwStance); cdecl; external FWLIB;
procedure fw_stance_set_terrain(rules: FwStance; const chars: UTF8String; stance: LongInt);
function fw_stance_terrain(rules: FwStance; cell: LongInt): LongInt; cdecl; external FWLIB;
procedure fw_stance_set_ease(rules: FwStance; const chars: UTF8String; ease: Single);
function fw_stance_ease(rules: FwStance; cell: LongInt): Single; cdecl; external FWLIB;
function fw_stance_ease_at(rules: FwStance; grid: FwGrid; col: LongInt; row: LongInt): Single; cdecl; external FWLIB;
procedure fw_stance_set_cover(rules: FwStance; const chars: UTF8String);
procedure fw_stance_set_speed(rules: FwStance; stance: LongInt; multiplier: Single); cdecl; external FWLIB;
procedure fw_stance_set_stamina(rules: FwStance; stance: LongInt; per_second: Single); cdecl; external FWLIB;
procedure fw_stance_set_allowed(rules: FwStance; stance: LongInt; can: LongInt); cdecl; external FWLIB;
function fw_stance_speed(rules: FwStance; stance: LongInt): Single; cdecl; external FWLIB;
function fw_stance_stamina(rules: FwStance; stance: LongInt): Single; cdecl; external FWLIB;
function fw_stance_allowed(rules: FwStance; stance: LongInt): LongInt; cdecl; external FWLIB;
function fw_stance_allows(rules: FwStance; stance: LongInt; can: LongInt): FwBool; cdecl; external FWLIB;
procedure fw_stance_set_max_load(rules: FwStance; stance: LongInt; max_load: Single; strain: Single); cdecl; external FWLIB;
function fw_stance_max_load(rules: FwStance; stance: LongInt): Single; cdecl; external FWLIB;
procedure fw_stance_set_load_effect(rules: FwStance; stance: LongInt; slowdown: Single; stamina: Single); cdecl; external FWLIB;
function fw_stance_load_level(rules: FwStance; stance: LongInt; load: Single; ease: Single): LongInt; cdecl; external FWLIB;
function fw_stance_can_carry(rules: FwStance; stance: LongInt; load: Single; ease: Single): FwBool; cdecl; external FWLIB;
function fw_stance_speed_loaded(rules: FwStance; stance: LongInt; load: Single; ease: Single): Single; cdecl; external FWLIB;
function fw_stance_stamina_loaded(rules: FwStance; stance: LongInt; load: Single; ease: Single): Single; cdecl; external FWLIB;
function fw_stance_at(rules: FwStance; grid: FwGrid; col: LongInt; row: LongInt; crouching: FwBool): LongInt; cdecl; external FWLIB;
function fw_stance_covered(rules: FwStance; grid: FwGrid; col: LongInt; row: LongInt; from_col: LongInt; from_row: LongInt; crouching: FwBool): FwBool; cdecl; external FWLIB;
{ fw_matter.h }
function fw_matter_create(): FwMatter; cdecl; external FWLIB;
procedure fw_matter_free(matter: FwMatter); cdecl; external FWLIB;
procedure fw_matter_add_nature(matter: FwMatter); cdecl; external FWLIB;
function fw_matter_load(matter: FwMatter; data: FwData; const path: UTF8String): FwBool;
procedure fw_matter_clear(matter: FwMatter); cdecl; external FWLIB;
procedure fw_matter_set_property(matter: FwMatter; const material: UTF8String; const property_: UTF8String; value: Single);
function fw_matter_property(matter: FwMatter; const material: UTF8String; const property_: UTF8String): Single;
procedure fw_matter_add_rule(matter: FwMatter; const cause: UTF8String; const state: UTF8String; rate: Single; const by_property: UTF8String);
procedure fw_matter_add_block(matter: FwMatter; const blocker: UTF8String; const state: UTF8String);
procedure fw_matter_add_change(matter: FwMatter; const property_: UTF8String; const state: UTF8String; factor: Single; const by_property: UTF8String);
procedure fw_matter_set_fade(matter: FwMatter; const state: UTF8String; per_second: Single);
function fw_matter_thing(matter: FwMatter; const material: UTF8String): LongInt;
procedure fw_matter_remove(matter: FwMatter; thing: LongInt); cdecl; external FWLIB;
function fw_matter_material(matter: FwMatter; thing: LongInt): UTF8String;
procedure fw_matter_expose(matter: FwMatter; thing: LongInt; const cause: UTF8String; intensity: Single);
procedure fw_matter_hit(matter: FwMatter; thing: LongInt; const cause: UTF8String; intensity: Single);
procedure fw_matter_update(matter: FwMatter; dt: Single); cdecl; external FWLIB;
function fw_matter_state(matter: FwMatter; thing: LongInt; const state: UTF8String): Single;
procedure fw_matter_set_state(matter: FwMatter; thing: LongInt; const state: UTF8String; value: Single);
function fw_matter_rose(matter: FwMatter; thing: LongInt; const state: UTF8String; level: Single): FwBool;
function fw_matter_fell(matter: FwMatter; thing: LongInt; const state: UTF8String; level: Single): FwBool;
function fw_matter_value(matter: FwMatter; thing: LongInt; const property_: UTF8String): Single;
procedure fw_matter_expose_all(matter: FwMatter; const cause: UTF8String; intensity: Single);
function fw_matter_strike(matter: FwMatter; target: LongInt; weapon: LongInt; force: Single; kind: LongInt): Single; cdecl; external FWLIB;
procedure fw_matter_add_stat_effect(matter: FwMatter; const state: UTF8String; const stat: UTF8String; percent: Single);
procedure fw_matter_apply_stats(matter: FwMatter; thing: LongInt; stats: FwStats); cdecl; external FWLIB;
procedure fw_matter_set_cell(matter: FwMatter; const chars: UTF8String; const material: UTF8String);
procedure fw_matter_attach(matter: FwMatter; grid: FwGrid); cdecl; external FWLIB;
function fw_matter_cell(matter: FwMatter; col: LongInt; row: LongInt): LongInt; cdecl; external FWLIB;
procedure fw_matter_add_spread(matter: FwMatter; const state: UTF8String; const cause: UTF8String; rate: Single);
procedure fw_matter_set_wind(matter: FwMatter; dx: Single; dy: Single); cdecl; external FWLIB;
procedure fw_matter_add_transform(matter: FwMatter; const material: UTF8String; const state: UTF8String; level: Single; const to_: UTF8String);
function fw_matter_hit_connected(matter: FwMatter; col: LongInt; row: LongInt; const cause: UTF8String; intensity: Single; const property_: UTF8String; min_value: Single; keep: Single): LongInt;
{ fw_shop.h }
procedure fw_item_set_value(item: LongInt; value: LongInt); cdecl; external FWLIB;
function fw_item_value(item: LongInt): LongInt; cdecl; external FWLIB;
function fw_shop_create(cols: LongInt; rows: LongInt): FwShop; cdecl; external FWLIB;
procedure fw_shop_free(shop: FwShop); cdecl; external FWLIB;
function fw_shop_stock(shop: FwShop): FwInventory; cdecl; external FWLIB;
procedure fw_shop_set_rates(shop: FwShop; sells_at: Single; buys_at: Single); cdecl; external FWLIB;
procedure fw_shop_set_discount(shop: FwShop; discount: Single); cdecl; external FWLIB;
procedure fw_shop_set_buys(shop: FwShop; kinds: LongWord); cdecl; external FWLIB;
function fw_shop_add(shop: FwShop; item: LongInt): FwBool; cdecl; external FWLIB;
function fw_shop_remove(shop: FwShop; item: LongInt): FwBool; cdecl; external FWLIB;
procedure fw_shop_clear(shop: FwShop); cdecl; external FWLIB;
function fw_shop_price(shop: FwShop; item: LongInt): LongInt; cdecl; external FWLIB;
function fw_shop_offer(shop: FwShop; item: LongInt): LongInt; cdecl; external FWLIB;
function fw_shop_is_buyback(shop: FwShop; item: LongInt): FwBool; cdecl; external FWLIB;
function fw_shop_buy(shop: FwShop; item: LongInt; to_: FwInventory; money: LongInt): LongInt; cdecl; external FWLIB;
function fw_shop_sell(shop: FwShop; item: LongInt; from: FwInventory; money: LongInt): LongInt; cdecl; external FWLIB;
function fw_shop_to_data(shop: FwShop; data: FwData; const path: UTF8String): FwBool;
function fw_shop_from_data(shop: FwShop; data: FwData; const path: UTF8String): FwBool;
{ fw_net.h }
function fw_net_host(port: LongInt; max_peers: LongInt): FwBool; cdecl; external FWLIB;
function fw_net_connect(const host: UTF8String; port: LongInt): FwBool;
procedure fw_net_close(); cdecl; external FWLIB;
function fw_net_is_host(): FwBool; cdecl; external FWLIB;
function fw_net_is_connected(): FwBool; cdecl; external FWLIB;
function fw_net_poll(): LongInt; cdecl; external FWLIB;
function fw_net_event_peer(): LongInt; cdecl; external FWLIB;
function fw_net_event_text(): UTF8String;
function fw_net_send(peer: LongInt; const text: UTF8String): FwBool;
procedure fw_net_broadcast(const text: UTF8String);
procedure fw_net_kick(peer: LongInt); cdecl; external FWLIB;
function fw_net_peer_count(): LongInt; cdecl; external FWLIB;
function fw_net_peer(index: LongInt): LongInt; cdecl; external FWLIB;
{ fw_script.h }
function fw_script_load(const path: UTF8String): FwBool;
function fw_script_run(const code: UTF8String): FwBool;
procedure fw_script_watch(enabled: FwBool); cdecl; external FWLIB;
function fw_script_reloaded(): FwBool; cdecl; external FWLIB;
procedure fw_script_reset(); cdecl; external FWLIB;
procedure fw_script_push_number(value: Double); cdecl; external FWLIB;
procedure fw_script_push_text(const text: UTF8String);
procedure fw_script_push_bool(value: FwBool); cdecl; external FWLIB;
function fw_script_call(const function_: UTF8String): FwBool;
function fw_script_result_number(): Double; cdecl; external FWLIB;
function fw_script_result_text(): UTF8String;
function fw_script_has(const name: UTF8String): FwBool;
procedure fw_script_set_number(const name: UTF8String; value: Double);
procedure fw_script_set_text(const name: UTF8String; const text: UTF8String);
function fw_script_get_number(const name: UTF8String; fallback: Double): Double;
function fw_script_get_text(const name: UTF8String): UTF8String;
function fw_script_poll(): FwBool; cdecl; external FWLIB;
function fw_script_message(): UTF8String;
{ fw_profile.h }
procedure fw_profile_begin(const name: UTF8String);
procedure fw_profile_end(); cdecl; external FWLIB;
function fw_profile_ms(const name: UTF8String): Single;
function fw_profile_max_ms(const name: UTF8String): Single;

implementation

uses Math;

{ Copia un const char* UTF-8 de C a un UTF8String sin conversiones de pagina de codigos. }
function _fw_str(p: PAnsiChar): UTF8String;
var n: SizeInt;
begin
  Result := '';
  if p = nil then Exit;
  n := 0;
  while p[n] <> #0 do Inc(n);
  SetLength(Result, n);
  if n > 0 then Move(p^, Result[1], n);
end;

function _fw_init(title: PAnsiChar; width: LongInt; height: LongInt; flags: LongWord): FwBool; cdecl; external FWLIB name 'fw_init';
function fw_init(const title: UTF8String; width: LongInt; height: LongInt; flags: LongWord): FwBool;
begin Result := _fw_init(PAnsiChar(title), width, height, flags); end;

function _fw_last_error(): PAnsiChar; cdecl; external FWLIB name 'fw_last_error';
function fw_last_error(): UTF8String;
begin Result := _fw_str(_fw_last_error()); end;

procedure _fw_log(level: LongInt; message: PAnsiChar); cdecl; external FWLIB name 'fw_log';
procedure fw_log(level: LongInt; const message: UTF8String);
begin _fw_log(level, PAnsiChar(message)); end;

function _fw_version(): PAnsiChar; cdecl; external FWLIB name 'fw_version';
function fw_version(): UTF8String;
begin Result := _fw_str(_fw_version()); end;

function _fw_backend_name(): PAnsiChar; cdecl; external FWLIB name 'fw_backend_name';
function fw_backend_name(): UTF8String;
begin Result := _fw_str(_fw_backend_name()); end;

procedure _fw_window_set_title(title: PAnsiChar); cdecl; external FWLIB name 'fw_window_set_title';
procedure fw_window_set_title(const title: UTF8String);
begin _fw_window_set_title(PAnsiChar(title)); end;

procedure _fw_window_set_icon(image_path: PAnsiChar); cdecl; external FWLIB name 'fw_window_set_icon';
procedure fw_window_set_icon(const image_path: UTF8String);
begin _fw_window_set_icon(PAnsiChar(image_path)); end;

function _fw_save_screenshot(bmp_path: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_save_screenshot';
function fw_save_screenshot(const bmp_path: UTF8String): FwBool;
begin Result := _fw_save_screenshot(PAnsiChar(bmp_path)); end;

function _fw_texture_load(path: PAnsiChar): FwTexture; cdecl; external FWLIB name 'fw_texture_load';
function fw_texture_load(const path: UTF8String): FwTexture;
begin Result := _fw_texture_load(PAnsiChar(path)); end;

function _fw_text_input_get(): PAnsiChar; cdecl; external FWLIB name 'fw_text_input_get';
function fw_text_input_get(): UTF8String;
begin Result := _fw_str(_fw_text_input_get()); end;

function _fw_sound_load(path: PAnsiChar): FwSound; cdecl; external FWLIB name 'fw_sound_load';
function fw_sound_load(const path: UTF8String): FwSound;
begin Result := _fw_sound_load(PAnsiChar(path)); end;

function _fw_sound_synth(recipe: PAnsiChar): FwSound; cdecl; external FWLIB name 'fw_sound_synth';
function fw_sound_synth(const recipe: UTF8String): FwSound;
begin Result := _fw_sound_synth(PAnsiChar(recipe)); end;

function _fw_sound_sequence(instrument: PAnsiChar; notes: PAnsiChar; bpm: Single; steps_per_beat: LongInt): FwSound; cdecl; external FWLIB name 'fw_sound_sequence';
function fw_sound_sequence(const instrument: UTF8String; const notes: UTF8String; bpm: Single; steps_per_beat: LongInt): FwSound;
begin Result := _fw_sound_sequence(PAnsiChar(instrument), PAnsiChar(notes), bpm, steps_per_beat); end;

function _fw_music_load(path: PAnsiChar): FwMusic; cdecl; external FWLIB name 'fw_music_load';
function fw_music_load(const path: UTF8String): FwMusic;
begin Result := _fw_music_load(PAnsiChar(path)); end;

procedure _fw_draw_debug_text(text: PAnsiChar; x: Single; y: Single; color: FwColor); cdecl; external FWLIB name 'fw_draw_debug_text';
procedure fw_draw_debug_text(const text: UTF8String; x: Single; y: Single; color: FwColor);
begin _fw_draw_debug_text(PAnsiChar(text), x, y, color); end;

function _fw_font_load(path: PAnsiChar; size_px: Single): FwFont; cdecl; external FWLIB name 'fw_font_load';
function fw_font_load(const path: UTF8String; size_px: Single): FwFont;
begin Result := _fw_font_load(PAnsiChar(path), size_px); end;

procedure _fw_draw_text(font: FwFont; text: PAnsiChar; x: Single; y: Single; color: FwColor); cdecl; external FWLIB name 'fw_draw_text';
procedure fw_draw_text(font: FwFont; const text: UTF8String; x: Single; y: Single; color: FwColor);
begin _fw_draw_text(font, PAnsiChar(text), x, y, color); end;

function _fw_text_width(font: FwFont; text: PAnsiChar): LongInt; cdecl; external FWLIB name 'fw_text_width';
function fw_text_width(font: FwFont; const text: UTF8String): LongInt;
begin Result := _fw_text_width(font, PAnsiChar(text)); end;

procedure _fw_draw_text_aligned(font: FwFont; text: PAnsiChar; x: Single; y: Single; align: LongInt; color: FwColor); cdecl; external FWLIB name 'fw_draw_text_aligned';
procedure fw_draw_text_aligned(font: FwFont; const text: UTF8String; x: Single; y: Single; align: LongInt; color: FwColor);
begin _fw_draw_text_aligned(font, PAnsiChar(text), x, y, align, color); end;

function _fw_draw_text_wrapped(font: FwFont; text: PAnsiChar; x: Single; y: Single; max_width: Single; align: LongInt; color: FwColor): LongInt; cdecl; external FWLIB name 'fw_draw_text_wrapped';
function fw_draw_text_wrapped(font: FwFont; const text: UTF8String; x: Single; y: Single; max_width: Single; align: LongInt; color: FwColor): LongInt;
begin Result := _fw_draw_text_wrapped(font, PAnsiChar(text), x, y, max_width, align, color); end;

function _fw_text_wrap_height(font: FwFont; text: PAnsiChar; max_width: Single): LongInt; cdecl; external FWLIB name 'fw_text_wrap_height';
function fw_text_wrap_height(font: FwFont; const text: UTF8String; max_width: Single): LongInt;
begin Result := _fw_text_wrap_height(font, PAnsiChar(text), max_width); end;

function _fw_text_direction(text: PAnsiChar): LongInt; cdecl; external FWLIB name 'fw_text_direction';
function fw_text_direction(const text: UTF8String): LongInt;
begin Result := _fw_text_direction(PAnsiChar(text)); end;

function _fw_text_visual(text: PAnsiChar; direction: LongInt): PAnsiChar; cdecl; external FWLIB name 'fw_text_visual';
function fw_text_visual(const text: UTF8String; direction: LongInt): UTF8String;
begin Result := _fw_str(_fw_text_visual(PAnsiChar(text), direction)); end;

function _fw_random_pick(weights: PAnsiChar): LongInt; cdecl; external FWLIB name 'fw_random_pick';
function fw_random_pick(const weights: UTF8String): LongInt;
begin Result := _fw_random_pick(PAnsiChar(weights)); end;

function _fw_base_path(): PAnsiChar; cdecl; external FWLIB name 'fw_base_path';
function fw_base_path(): UTF8String;
begin Result := _fw_str(_fw_base_path()); end;

function _fw_save_path(org: PAnsiChar; app: PAnsiChar): PAnsiChar; cdecl; external FWLIB name 'fw_save_path';
function fw_save_path(const org: UTF8String; const app: UTF8String): UTF8String;
begin Result := _fw_str(_fw_save_path(PAnsiChar(org), PAnsiChar(app))); end;

function _fw_file_exists(path: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_file_exists';
function fw_file_exists(const path: UTF8String): FwBool;
begin Result := _fw_file_exists(PAnsiChar(path)); end;

function _fw_file_read_text(path: PAnsiChar): PAnsiChar; cdecl; external FWLIB name 'fw_file_read_text';
function fw_file_read_text(const path: UTF8String): UTF8String;
begin Result := _fw_str(_fw_file_read_text(PAnsiChar(path))); end;

function _fw_file_write_text(path: PAnsiChar; text: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_file_write_text';
function fw_file_write_text(const path: UTF8String; const text: UTF8String): FwBool;
begin Result := _fw_file_write_text(PAnsiChar(path), PAnsiChar(text)); end;

function _fw_parse_number(text: PAnsiChar; fallback: Single): Single; cdecl; external FWLIB name 'fw_parse_number';
function fw_parse_number(const text: UTF8String; fallback: Single): Single;
begin Result := _fw_parse_number(PAnsiChar(text), fallback); end;

function _fw_grid_load(path: PAnsiChar): FwGrid; cdecl; external FWLIB name 'fw_grid_load';
function fw_grid_load(const path: UTF8String): FwGrid;
begin Result := _fw_grid_load(PAnsiChar(path)); end;

function _fw_grid_from_text(text: PAnsiChar): FwGrid; cdecl; external FWLIB name 'fw_grid_from_text';
function fw_grid_from_text(const text: UTF8String): FwGrid;
begin Result := _fw_grid_from_text(PAnsiChar(text)); end;

function _fw_grid_save(grid: FwGrid; path: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_grid_save';
function fw_grid_save(grid: FwGrid; const path: UTF8String): FwBool;
begin Result := _fw_grid_save(grid, PAnsiChar(path)); end;

function _fw_grid_is(grid: FwGrid; col: LongInt; row: LongInt; chars: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_grid_is';
function fw_grid_is(grid: FwGrid; col: LongInt; row: LongInt; const chars: UTF8String): FwBool;
begin Result := _fw_grid_is(grid, col, row, PAnsiChar(chars)); end;

function _fw_grid_find_col(grid: FwGrid; chars: PAnsiChar): LongInt; cdecl; external FWLIB name 'fw_grid_find_col';
function fw_grid_find_col(grid: FwGrid; const chars: UTF8String): LongInt;
begin Result := _fw_grid_find_col(grid, PAnsiChar(chars)); end;

function _fw_grid_find_row(grid: FwGrid; chars: PAnsiChar): LongInt; cdecl; external FWLIB name 'fw_grid_find_row';
function fw_grid_find_row(grid: FwGrid; const chars: UTF8String): LongInt;
begin Result := _fw_grid_find_row(grid, PAnsiChar(chars)); end;

function _fw_grid_find_path(grid: FwGrid; from_col: LongInt; from_row: LongInt; to_col: LongInt; to_row: LongInt; walkable: PAnsiChar; diagonal: FwBool): LongInt; cdecl; external FWLIB name 'fw_grid_find_path';
function fw_grid_find_path(grid: FwGrid; from_col: LongInt; from_row: LongInt; to_col: LongInt; to_row: LongInt; const walkable: UTF8String; diagonal: FwBool): LongInt;
begin Result := _fw_grid_find_path(grid, from_col, from_row, to_col, to_row, PAnsiChar(walkable), diagonal); end;

function _fw_grid_find_path_fast(grid: FwGrid; from_col: LongInt; from_row: LongInt; to_col: LongInt; to_row: LongInt; walkable: PAnsiChar; diagonal: FwBool): LongInt; cdecl; external FWLIB name 'fw_grid_find_path_fast';
function fw_grid_find_path_fast(grid: FwGrid; from_col: LongInt; from_row: LongInt; to_col: LongInt; to_row: LongInt; const walkable: UTF8String; diagonal: FwBool): LongInt;
begin Result := _fw_grid_find_path_fast(grid, from_col, from_row, to_col, to_row, PAnsiChar(walkable), diagonal); end;

procedure _fw_grid_prepare_paths(grid: FwGrid; walkable: PAnsiChar; diagonal: FwBool); cdecl; external FWLIB name 'fw_grid_prepare_paths';
procedure fw_grid_prepare_paths(grid: FwGrid; const walkable: UTF8String; diagonal: FwBool);
begin _fw_grid_prepare_paths(grid, PAnsiChar(walkable), diagonal); end;

function _fw_grid_to_data(grid: FwGrid; data: FwData; path: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_grid_to_data';
function fw_grid_to_data(grid: FwGrid; data: FwData; const path: UTF8String): FwBool;
begin Result := _fw_grid_to_data(grid, data, PAnsiChar(path)); end;

function _fw_grid_from_data(data: FwData; path: PAnsiChar): FwGrid; cdecl; external FWLIB name 'fw_grid_from_data';
function fw_grid_from_data(data: FwData; const path: UTF8String): FwGrid;
begin Result := _fw_grid_from_data(data, PAnsiChar(path)); end;

function _fw_grid_can_see(grid: FwGrid; col1: LongInt; row1: LongInt; col2: LongInt; row2: LongInt; blockers: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_grid_can_see';
function fw_grid_can_see(grid: FwGrid; col1: LongInt; row1: LongInt; col2: LongInt; row2: LongInt; const blockers: UTF8String): FwBool;
begin Result := _fw_grid_can_see(grid, col1, row1, col2, row2, PAnsiChar(blockers)); end;

procedure _fw_grid_set_cost(grid: FwGrid; chars: PAnsiChar; cost: LongInt); cdecl; external FWLIB name 'fw_grid_set_cost';
procedure fw_grid_set_cost(grid: FwGrid; const chars: UTF8String; cost: LongInt);
begin _fw_grid_set_cost(grid, PAnsiChar(chars), cost); end;

function _fw_grid_reach(grid: FwGrid; col: LongInt; row: LongInt; max_cost: Single; walkable: PAnsiChar; diagonal: FwBool): LongInt; cdecl; external FWLIB name 'fw_grid_reach';
function fw_grid_reach(grid: FwGrid; col: LongInt; row: LongInt; max_cost: Single; const walkable: UTF8String; diagonal: FwBool): LongInt;
begin Result := _fw_grid_reach(grid, col, row, max_cost, PAnsiChar(walkable), diagonal); end;

function _fw_grid_area_is(grid: FwGrid; col: LongInt; row: LongInt; cols: LongInt; rows: LongInt; chars: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_grid_area_is';
function fw_grid_area_is(grid: FwGrid; col: LongInt; row: LongInt; cols: LongInt; rows: LongInt; const chars: UTF8String): FwBool;
begin Result := _fw_grid_area_is(grid, col, row, cols, rows, PAnsiChar(chars)); end;

function _fw_grid_draw_footprint(grid: FwGrid; col: LongInt; row: LongInt; cols: LongInt; rows: LongInt; chars: PAnsiChar; ok: FwColor; bad: FwColor): FwBool; cdecl; external FWLIB name 'fw_grid_draw_footprint';
function fw_grid_draw_footprint(grid: FwGrid; col: LongInt; row: LongInt; cols: LongInt; rows: LongInt; const chars: UTF8String; ok: FwColor; bad: FwColor): FwBool;
begin Result := _fw_grid_draw_footprint(grid, col, row, cols, rows, PAnsiChar(chars), ok, bad); end;

procedure _fw_grid_set_color(grid: FwGrid; chars: PAnsiChar; color: FwColor); cdecl; external FWLIB name 'fw_grid_set_color';
procedure fw_grid_set_color(grid: FwGrid; const chars: UTF8String; color: FwColor);
begin _fw_grid_set_color(grid, PAnsiChar(chars), color); end;

procedure _fw_grid_generate(grid: FwGrid; seed: LongWord; scale: Single; chars: PAnsiChar); cdecl; external FWLIB name 'fw_grid_generate';
procedure fw_grid_generate(grid: FwGrid; seed: LongWord; scale: Single; const chars: UTF8String);
begin _fw_grid_generate(grid, seed, scale, PAnsiChar(chars)); end;

procedure _fw_grid_noise(grid: FwGrid; seed: LongWord; scale: Single; chars: PAnsiChar); cdecl; external FWLIB name 'fw_grid_noise';
procedure fw_grid_noise(grid: FwGrid; seed: LongWord; scale: Single; const chars: UTF8String);
begin _fw_grid_noise(grid, seed, scale, PAnsiChar(chars)); end;

procedure _fw_grid_cave(grid: FwGrid; seed: LongWord; fill: Single; wall: PAnsiChar; floor_: PAnsiChar; steps: LongInt); cdecl; external FWLIB name 'fw_grid_cave';
procedure fw_grid_cave(grid: FwGrid; seed: LongWord; fill: Single; const wall: UTF8String; const floor_: UTF8String; steps: LongInt);
begin _fw_grid_cave(grid, seed, fill, PAnsiChar(wall), PAnsiChar(floor_), steps); end;

function _fw_grid_dungeon(grid: FwGrid; seed: LongWord; rooms: LongInt; min_size: LongInt; max_size: LongInt; wall: PAnsiChar; floor_: PAnsiChar): LongInt; cdecl; external FWLIB name 'fw_grid_dungeon';
function fw_grid_dungeon(grid: FwGrid; seed: LongWord; rooms: LongInt; min_size: LongInt; max_size: LongInt; const wall: UTF8String; const floor_: UTF8String): LongInt;
begin Result := _fw_grid_dungeon(grid, seed, rooms, min_size, max_size, PAnsiChar(wall), PAnsiChar(floor_)); end;

function _fw_grid_stamp(grid: FwGrid; piece: FwGrid; col: LongInt; row: LongInt; skip: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_grid_stamp';
function fw_grid_stamp(grid: FwGrid; piece: FwGrid; col: LongInt; row: LongInt; const skip: UTF8String): FwBool;
begin Result := _fw_grid_stamp(grid, piece, col, row, PAnsiChar(skip)); end;

function _fw_tilemap_load(tmx_path: PAnsiChar): FwTilemap; cdecl; external FWLIB name 'fw_tilemap_load';
function fw_tilemap_load(const tmx_path: UTF8String): FwTilemap;
begin Result := _fw_tilemap_load(PAnsiChar(tmx_path)); end;

function _fw_tilemap_load_ldtk(ldtk_path: PAnsiChar; level: PAnsiChar): FwTilemap; cdecl; external FWLIB name 'fw_tilemap_load_ldtk';
function fw_tilemap_load_ldtk(const ldtk_path: UTF8String; const level: UTF8String): FwTilemap;
begin Result := _fw_tilemap_load_ldtk(PAnsiChar(ldtk_path), PAnsiChar(level)); end;

function _fw_tilemap_layer_find(map: FwTilemap; name: PAnsiChar): LongInt; cdecl; external FWLIB name 'fw_tilemap_layer_find';
function fw_tilemap_layer_find(map: FwTilemap; const name: UTF8String): LongInt;
begin Result := _fw_tilemap_layer_find(map, PAnsiChar(name)); end;

function _fw_tilemap_layer_name(map: FwTilemap; layer: LongInt): PAnsiChar; cdecl; external FWLIB name 'fw_tilemap_layer_name';
function fw_tilemap_layer_name(map: FwTilemap; layer: LongInt): UTF8String;
begin Result := _fw_str(_fw_tilemap_layer_name(map, layer)); end;

function _fw_tilemap_object_find(map: FwTilemap; name: PAnsiChar): LongInt; cdecl; external FWLIB name 'fw_tilemap_object_find';
function fw_tilemap_object_find(map: FwTilemap; const name: UTF8String): LongInt;
begin Result := _fw_tilemap_object_find(map, PAnsiChar(name)); end;

function _fw_tilemap_object_name(map: FwTilemap; index: LongInt): PAnsiChar; cdecl; external FWLIB name 'fw_tilemap_object_name';
function fw_tilemap_object_name(map: FwTilemap; index: LongInt): UTF8String;
begin Result := _fw_str(_fw_tilemap_object_name(map, index)); end;

function _fw_tilemap_object_type(map: FwTilemap; index: LongInt): PAnsiChar; cdecl; external FWLIB name 'fw_tilemap_object_type';
function fw_tilemap_object_type(map: FwTilemap; index: LongInt): UTF8String;
begin Result := _fw_str(_fw_tilemap_object_type(map, index)); end;

function _fw_tilemap_property(map: FwTilemap; name: PAnsiChar): PAnsiChar; cdecl; external FWLIB name 'fw_tilemap_property';
function fw_tilemap_property(map: FwTilemap; const name: UTF8String): UTF8String;
begin Result := _fw_str(_fw_tilemap_property(map, PAnsiChar(name))); end;

function _fw_tilemap_layer_property(map: FwTilemap; layer: LongInt; name: PAnsiChar): PAnsiChar; cdecl; external FWLIB name 'fw_tilemap_layer_property';
function fw_tilemap_layer_property(map: FwTilemap; layer: LongInt; const name: UTF8String): UTF8String;
begin Result := _fw_str(_fw_tilemap_layer_property(map, layer, PAnsiChar(name))); end;

function _fw_tilemap_object_property(map: FwTilemap; index: LongInt; name: PAnsiChar): PAnsiChar; cdecl; external FWLIB name 'fw_tilemap_object_property';
function fw_tilemap_object_property(map: FwTilemap; index: LongInt; const name: UTF8String): UTF8String;
begin Result := _fw_str(_fw_tilemap_object_property(map, index, PAnsiChar(name))); end;

function _fw_tilemap_tile_property(map: FwTilemap; gid: LongInt; name: PAnsiChar): PAnsiChar; cdecl; external FWLIB name 'fw_tilemap_tile_property';
function fw_tilemap_tile_property(map: FwTilemap; gid: LongInt; const name: UTF8String): UTF8String;
begin Result := _fw_str(_fw_tilemap_tile_property(map, gid, PAnsiChar(name))); end;

procedure _fw_action_bind_key(action: PAnsiChar; key: LongInt); cdecl; external FWLIB name 'fw_action_bind_key';
procedure fw_action_bind_key(const action: UTF8String; key: LongInt);
begin _fw_action_bind_key(PAnsiChar(action), key); end;

procedure _fw_action_bind_mouse(action: PAnsiChar; button: LongInt); cdecl; external FWLIB name 'fw_action_bind_mouse';
procedure fw_action_bind_mouse(const action: UTF8String; button: LongInt);
begin _fw_action_bind_mouse(PAnsiChar(action), button); end;

procedure _fw_action_bind_pad(action: PAnsiChar; button: LongInt); cdecl; external FWLIB name 'fw_action_bind_pad';
procedure fw_action_bind_pad(const action: UTF8String; button: LongInt);
begin _fw_action_bind_pad(PAnsiChar(action), button); end;

procedure _fw_action_bind_axis(action: PAnsiChar; axis: LongInt; direction: Single); cdecl; external FWLIB name 'fw_action_bind_axis';
procedure fw_action_bind_axis(const action: UTF8String; axis: LongInt; direction: Single);
begin _fw_action_bind_axis(PAnsiChar(action), axis, direction); end;

procedure _fw_action_bind_wheel(action: PAnsiChar; direction: Single); cdecl; external FWLIB name 'fw_action_bind_wheel';
procedure fw_action_bind_wheel(const action: UTF8String; direction: Single);
begin _fw_action_bind_wheel(PAnsiChar(action), direction); end;

procedure _fw_action_bind_mouse_mod(action: PAnsiChar; button: LongInt; modifier_key: LongInt); cdecl; external FWLIB name 'fw_action_bind_mouse_mod';
procedure fw_action_bind_mouse_mod(const action: UTF8String; button: LongInt; modifier_key: LongInt);
begin _fw_action_bind_mouse_mod(PAnsiChar(action), button, modifier_key); end;

procedure _fw_action_clear(action: PAnsiChar); cdecl; external FWLIB name 'fw_action_clear';
procedure fw_action_clear(const action: UTF8String);
begin _fw_action_clear(PAnsiChar(action)); end;

function _fw_action_binding_count(action: PAnsiChar): LongInt; cdecl; external FWLIB name 'fw_action_binding_count';
function fw_action_binding_count(const action: UTF8String): LongInt;
begin Result := _fw_action_binding_count(PAnsiChar(action)); end;

function _fw_action_down(action: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_action_down';
function fw_action_down(const action: UTF8String): FwBool;
begin Result := _fw_action_down(PAnsiChar(action)); end;

function _fw_action_pressed(action: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_action_pressed';
function fw_action_pressed(const action: UTF8String): FwBool;
begin Result := _fw_action_pressed(PAnsiChar(action)); end;

function _fw_action_released(action: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_action_released';
function fw_action_released(const action: UTF8String): FwBool;
begin Result := _fw_action_released(PAnsiChar(action)); end;

function _fw_action_value(action: PAnsiChar): Single; cdecl; external FWLIB name 'fw_action_value';
function fw_action_value(const action: UTF8String): Single;
begin Result := _fw_action_value(PAnsiChar(action)); end;

function _fw_action_axis(negative: PAnsiChar; positive: PAnsiChar): Single; cdecl; external FWLIB name 'fw_action_axis';
function fw_action_axis(const negative: UTF8String; const positive: UTF8String): Single;
begin Result := _fw_action_axis(PAnsiChar(negative), PAnsiChar(positive)); end;

function _fw_action_held_time(action: PAnsiChar): Single; cdecl; external FWLIB name 'fw_action_held_time';
function fw_action_held_time(const action: UTF8String): Single;
begin Result := _fw_action_held_time(PAnsiChar(action)); end;

function _fw_action_held(action: PAnsiChar; seconds: Single): FwBool; cdecl; external FWLIB name 'fw_action_held';
function fw_action_held(const action: UTF8String; seconds: Single): FwBool;
begin Result := _fw_action_held(PAnsiChar(action), seconds); end;

function _fw_action_tapped(action: PAnsiChar; max_seconds: Single): FwBool; cdecl; external FWLIB name 'fw_action_tapped';
function fw_action_tapped(const action: UTF8String; max_seconds: Single): FwBool;
begin Result := _fw_action_tapped(PAnsiChar(action), max_seconds); end;

function _fw_action_double(action: PAnsiChar; window_seconds: Single): FwBool; cdecl; external FWLIB name 'fw_action_double';
function fw_action_double(const action: UTF8String; window_seconds: Single): FwBool;
begin Result := _fw_action_double(PAnsiChar(action), window_seconds); end;

function _fw_action_name(index: LongInt): PAnsiChar; cdecl; external FWLIB name 'fw_action_name';
function fw_action_name(index: LongInt): UTF8String;
begin Result := _fw_str(_fw_action_name(index)); end;

function _fw_action_binding_name(action: PAnsiChar; index: LongInt): PAnsiChar; cdecl; external FWLIB name 'fw_action_binding_name';
function fw_action_binding_name(const action: UTF8String; index: LongInt): UTF8String;
begin Result := _fw_str(_fw_action_binding_name(PAnsiChar(action), index)); end;

function _fw_action_get_bindings(action: PAnsiChar): PAnsiChar; cdecl; external FWLIB name 'fw_action_get_bindings';
function fw_action_get_bindings(const action: UTF8String): UTF8String;
begin Result := _fw_str(_fw_action_get_bindings(PAnsiChar(action))); end;

function _fw_action_set_bindings(action: PAnsiChar; text: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_action_set_bindings';
function fw_action_set_bindings(const action: UTF8String; const text: UTF8String): FwBool;
begin Result := _fw_action_set_bindings(PAnsiChar(action), PAnsiChar(text)); end;

procedure _fw_action_listen(action: PAnsiChar); cdecl; external FWLIB name 'fw_action_listen';
procedure fw_action_listen(const action: UTF8String);
begin _fw_action_listen(PAnsiChar(action)); end;

function _fw_action_listening(): PAnsiChar; cdecl; external FWLIB name 'fw_action_listening';
function fw_action_listening(): UTF8String;
begin Result := _fw_str(_fw_action_listening()); end;

function _fw_key_name(key: LongInt): PAnsiChar; cdecl; external FWLIB name 'fw_key_name';
function fw_key_name(key: LongInt): UTF8String;
begin Result := _fw_str(_fw_key_name(key)); end;

function _fw_mouse_button_name(button: LongInt): PAnsiChar; cdecl; external FWLIB name 'fw_mouse_button_name';
function fw_mouse_button_name(button: LongInt): UTF8String;
begin Result := _fw_str(_fw_mouse_button_name(button)); end;

function _fw_pad_button_name(button: LongInt): PAnsiChar; cdecl; external FWLIB name 'fw_pad_button_name';
function fw_pad_button_name(button: LongInt): UTF8String;
begin Result := _fw_str(_fw_pad_button_name(button)); end;

procedure _fw_anim_add(anim: FwAnimator; name: PAnsiChar; first_frame: LongInt; frame_count: LongInt; fps: Single; loop: FwBool); cdecl; external FWLIB name 'fw_anim_add';
procedure fw_anim_add(anim: FwAnimator; const name: UTF8String; first_frame: LongInt; frame_count: LongInt; fps: Single; loop: FwBool);
begin _fw_anim_add(anim, PAnsiChar(name), first_frame, frame_count, fps, loop); end;

procedure _fw_anim_add_frames(anim: FwAnimator; name: PAnsiChar; frames: PAnsiChar; fps: Single; loop: FwBool); cdecl; external FWLIB name 'fw_anim_add_frames';
procedure fw_anim_add_frames(anim: FwAnimator; const name: UTF8String; const frames: UTF8String; fps: Single; loop: FwBool);
begin _fw_anim_add_frames(anim, PAnsiChar(name), PAnsiChar(frames), fps, loop); end;

procedure _fw_anim_play(anim: FwAnimator; name: PAnsiChar); cdecl; external FWLIB name 'fw_anim_play';
procedure fw_anim_play(anim: FwAnimator; const name: UTF8String);
begin _fw_anim_play(anim, PAnsiChar(name)); end;

function _fw_anim_current(anim: FwAnimator): PAnsiChar; cdecl; external FWLIB name 'fw_anim_current';
function fw_anim_current(anim: FwAnimator): UTF8String;
begin Result := _fw_str(_fw_anim_current(anim)); end;

procedure _fw_anim_set_loop(anim: FwAnimator; name: PAnsiChar; loop: FwBool); cdecl; external FWLIB name 'fw_anim_set_loop';
procedure fw_anim_set_loop(anim: FwAnimator; const name: UTF8String; loop: FwBool);
begin _fw_anim_set_loop(anim, PAnsiChar(name), loop); end;

function _fw_anim_load_aseprite(json_path: PAnsiChar): FwAnimator; cdecl; external FWLIB name 'fw_anim_load_aseprite';
function fw_anim_load_aseprite(const json_path: UTF8String): FwAnimator;
begin Result := _fw_anim_load_aseprite(PAnsiChar(json_path)); end;

function _fw_anim_create_from_data(sheet: FwTexture; data: FwData; path: PAnsiChar): FwAnimator; cdecl; external FWLIB name 'fw_anim_create_from_data';
function fw_anim_create_from_data(sheet: FwTexture; data: FwData; const path: UTF8String): FwAnimator;
begin Result := _fw_anim_create_from_data(sheet, data, PAnsiChar(path)); end;

function _fw_anim_slice_has(anim: FwAnimator; name: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_anim_slice_has';
function fw_anim_slice_has(anim: FwAnimator; const name: UTF8String): FwBool;
begin Result := _fw_anim_slice_has(anim, PAnsiChar(name)); end;

function _fw_anim_slice_x(anim: FwAnimator; name: PAnsiChar): Single; cdecl; external FWLIB name 'fw_anim_slice_x';
function fw_anim_slice_x(anim: FwAnimator; const name: UTF8String): Single;
begin Result := _fw_anim_slice_x(anim, PAnsiChar(name)); end;

function _fw_anim_slice_y(anim: FwAnimator; name: PAnsiChar): Single; cdecl; external FWLIB name 'fw_anim_slice_y';
function fw_anim_slice_y(anim: FwAnimator; const name: UTF8String): Single;
begin Result := _fw_anim_slice_y(anim, PAnsiChar(name)); end;

function _fw_anim_slice_w(anim: FwAnimator; name: PAnsiChar): Single; cdecl; external FWLIB name 'fw_anim_slice_w';
function fw_anim_slice_w(anim: FwAnimator; const name: UTF8String): Single;
begin Result := _fw_anim_slice_w(anim, PAnsiChar(name)); end;

function _fw_anim_slice_h(anim: FwAnimator; name: PAnsiChar): Single; cdecl; external FWLIB name 'fw_anim_slice_h';
function fw_anim_slice_h(anim: FwAnimator; const name: UTF8String): Single;
begin Result := _fw_anim_slice_h(anim, PAnsiChar(name)); end;

procedure _fw_anim_set_directions(anim: FwAnimator; row_order: PAnsiChar); cdecl; external FWLIB name 'fw_anim_set_directions';
procedure fw_anim_set_directions(anim: FwAnimator; const row_order: UTF8String);
begin _fw_anim_set_directions(anim, PAnsiChar(row_order)); end;

procedure _fw_anim_add_directional(anim: FwAnimator; name: PAnsiChar; first_row: LongInt; first_col: LongInt; frame_count: LongInt; fps: Single; loop: FwBool); cdecl; external FWLIB name 'fw_anim_add_directional';
procedure fw_anim_add_directional(anim: FwAnimator; const name: UTF8String; first_row: LongInt; first_col: LongInt; frame_count: LongInt; fps: Single; loop: FwBool);
begin _fw_anim_add_directional(anim, PAnsiChar(name), first_row, first_col, frame_count, fps, loop); end;

procedure _fw_ui_begin(title: PAnsiChar; x: Single; y: Single; width: Single); cdecl; external FWLIB name 'fw_ui_begin';
procedure fw_ui_begin(const title: UTF8String; x: Single; y: Single; width: Single);
begin _fw_ui_begin(PAnsiChar(title), x, y, width); end;

function _fw_ui_window_begin(title: PAnsiChar; x: Single; y: Single; width: Single): FwBool; cdecl; external FWLIB name 'fw_ui_window_begin';
function fw_ui_window_begin(const title: UTF8String; x: Single; y: Single; width: Single): FwBool;
begin Result := _fw_ui_window_begin(PAnsiChar(title), x, y, width); end;

procedure _fw_ui_label(text: PAnsiChar); cdecl; external FWLIB name 'fw_ui_label';
procedure fw_ui_label(const text: UTF8String);
begin _fw_ui_label(PAnsiChar(text)); end;

function _fw_ui_button(text: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_ui_button';
function fw_ui_button(const text: UTF8String): FwBool;
begin Result := _fw_ui_button(PAnsiChar(text)); end;

function _fw_ui_checkbox(text: PAnsiChar; value: FwBool): FwBool; cdecl; external FWLIB name 'fw_ui_checkbox';
function fw_ui_checkbox(const text: UTF8String; value: FwBool): FwBool;
begin Result := _fw_ui_checkbox(PAnsiChar(text), value); end;

function _fw_ui_slider(text: PAnsiChar; value: Single; min: Single; max: Single): Single; cdecl; external FWLIB name 'fw_ui_slider';
function fw_ui_slider(const text: UTF8String; value: Single; min: Single; max: Single): Single;
begin Result := _fw_ui_slider(PAnsiChar(text), value, min, max); end;

function _fw_ui_choice(text: PAnsiChar; index: LongInt; options: PAnsiChar): LongInt; cdecl; external FWLIB name 'fw_ui_choice';
function fw_ui_choice(const text: UTF8String; index: LongInt; const options: UTF8String): LongInt;
begin Result := _fw_ui_choice(PAnsiChar(text), index, PAnsiChar(options)); end;

function _fw_ui_text(label_: PAnsiChar; value: PAnsiChar; max_chars: LongInt): PAnsiChar; cdecl; external FWLIB name 'fw_ui_text';
function fw_ui_text(const label_: UTF8String; const value: UTF8String; max_chars: LongInt): UTF8String;
begin Result := _fw_str(_fw_ui_text(PAnsiChar(label_), PAnsiChar(value), max_chars)); end;

procedure _fw_ui_paragraph(text: PAnsiChar); cdecl; external FWLIB name 'fw_ui_paragraph';
procedure fw_ui_paragraph(const text: UTF8String);
begin _fw_ui_paragraph(PAnsiChar(text)); end;

function _fw_ui_button_image(tex: FwTexture; src_x: Single; src_y: Single; src_w: Single; src_h: Single; text: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_ui_button_image';
function fw_ui_button_image(tex: FwTexture; src_x: Single; src_y: Single; src_w: Single; src_h: Single; const text: UTF8String): FwBool;
begin Result := _fw_ui_button_image(tex, src_x, src_y, src_w, src_h, PAnsiChar(text)); end;

function _fw_ui_list(selected: LongInt; items: PAnsiChar; rows: LongInt): LongInt; cdecl; external FWLIB name 'fw_ui_list';
function fw_ui_list(selected: LongInt; const items: UTF8String; rows: LongInt): LongInt;
begin Result := _fw_ui_list(selected, PAnsiChar(items), rows); end;

procedure _fw_ui_tooltip(text: PAnsiChar); cdecl; external FWLIB name 'fw_ui_tooltip';
procedure fw_ui_tooltip(const text: UTF8String);
begin _fw_ui_tooltip(PAnsiChar(text)); end;

procedure _fw_tooltip(text: PAnsiChar); cdecl; external FWLIB name 'fw_tooltip';
procedure fw_tooltip(const text: UTF8String);
begin _fw_tooltip(PAnsiChar(text)); end;

function _fw_entity_count(tag: PAnsiChar): LongInt; cdecl; external FWLIB name 'fw_entity_count';
function fw_entity_count(const tag: UTF8String): LongInt;
begin Result := _fw_entity_count(PAnsiChar(tag)); end;

procedure _fw_entity_set_name(entity: FwEntity; name: PAnsiChar); cdecl; external FWLIB name 'fw_entity_set_name';
procedure fw_entity_set_name(entity: FwEntity; const name: UTF8String);
begin _fw_entity_set_name(entity, PAnsiChar(name)); end;

function _fw_entity_name(entity: FwEntity): PAnsiChar; cdecl; external FWLIB name 'fw_entity_name';
function fw_entity_name(entity: FwEntity): UTF8String;
begin Result := _fw_str(_fw_entity_name(entity)); end;

function _fw_entity_find(name: PAnsiChar): FwEntity; cdecl; external FWLIB name 'fw_entity_find';
function fw_entity_find(const name: UTF8String): FwEntity;
begin Result := _fw_entity_find(PAnsiChar(name)); end;

procedure _fw_entity_add_tag(entity: FwEntity; tag: PAnsiChar); cdecl; external FWLIB name 'fw_entity_add_tag';
procedure fw_entity_add_tag(entity: FwEntity; const tag: UTF8String);
begin _fw_entity_add_tag(entity, PAnsiChar(tag)); end;

procedure _fw_entity_remove_tag(entity: FwEntity; tag: PAnsiChar); cdecl; external FWLIB name 'fw_entity_remove_tag';
procedure fw_entity_remove_tag(entity: FwEntity; const tag: UTF8String);
begin _fw_entity_remove_tag(entity, PAnsiChar(tag)); end;

function _fw_entity_has_tag(entity: FwEntity; tag: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_entity_has_tag';
function fw_entity_has_tag(entity: FwEntity; const tag: UTF8String): FwBool;
begin Result := _fw_entity_has_tag(entity, PAnsiChar(tag)); end;

procedure _fw_entity_set(entity: FwEntity; key: PAnsiChar; value: Single); cdecl; external FWLIB name 'fw_entity_set';
procedure fw_entity_set(entity: FwEntity; const key: UTF8String; value: Single);
begin _fw_entity_set(entity, PAnsiChar(key), value); end;

function _fw_entity_get(entity: FwEntity; key: PAnsiChar): Single; cdecl; external FWLIB name 'fw_entity_get';
function fw_entity_get(entity: FwEntity; const key: UTF8String): Single;
begin Result := _fw_entity_get(entity, PAnsiChar(key)); end;

function _fw_entity_add(entity: FwEntity; key: PAnsiChar; amount: Single): Single; cdecl; external FWLIB name 'fw_entity_add';
function fw_entity_add(entity: FwEntity; const key: UTF8String; amount: Single): Single;
begin Result := _fw_entity_add(entity, PAnsiChar(key), amount); end;

function _fw_entity_has(entity: FwEntity; key: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_entity_has';
function fw_entity_has(entity: FwEntity; const key: UTF8String): FwBool;
begin Result := _fw_entity_has(entity, PAnsiChar(key)); end;

function _fw_entity_next(after: FwEntity; tag: PAnsiChar): FwEntity; cdecl; external FWLIB name 'fw_entity_next';
function fw_entity_next(after: FwEntity; const tag: UTF8String): FwEntity;
begin Result := _fw_entity_next(after, PAnsiChar(tag)); end;

function _fw_entity_query_rect(x: Single; y: Single; w: Single; h: Single; tag: PAnsiChar): LongInt; cdecl; external FWLIB name 'fw_entity_query_rect';
function fw_entity_query_rect(x: Single; y: Single; w: Single; h: Single; const tag: UTF8String): LongInt;
begin Result := _fw_entity_query_rect(x, y, w, h, PAnsiChar(tag)); end;

function _fw_entity_query_radius(x: Single; y: Single; radius: Single; tag: PAnsiChar): LongInt; cdecl; external FWLIB name 'fw_entity_query_radius';
function fw_entity_query_radius(x: Single; y: Single; radius: Single; const tag: UTF8String): LongInt;
begin Result := _fw_entity_query_radius(x, y, radius, PAnsiChar(tag)); end;

function _fw_entity_nearest(x: Single; y: Single; tag: PAnsiChar; max_distance: Single): FwEntity; cdecl; external FWLIB name 'fw_entity_nearest';
function fw_entity_nearest(x: Single; y: Single; const tag: UTF8String; max_distance: Single): FwEntity;
begin Result := _fw_entity_nearest(x, y, PAnsiChar(tag), max_distance); end;

function _fw_entity_to_data(data: FwData; path: PAnsiChar; tag: PAnsiChar): LongInt; cdecl; external FWLIB name 'fw_entity_to_data';
function fw_entity_to_data(data: FwData; const path: UTF8String; const tag: UTF8String): LongInt;
begin Result := _fw_entity_to_data(data, PAnsiChar(path), PAnsiChar(tag)); end;

function _fw_entity_from_data(data: FwData; path: PAnsiChar): LongInt; cdecl; external FWLIB name 'fw_entity_from_data';
function fw_entity_from_data(data: FwData; const path: UTF8String): LongInt;
begin Result := _fw_entity_from_data(data, PAnsiChar(path)); end;

function _fw_data_load(path: PAnsiChar): FwData; cdecl; external FWLIB name 'fw_data_load';
function fw_data_load(const path: UTF8String): FwData;
begin Result := _fw_data_load(PAnsiChar(path)); end;

function _fw_data_parse(json_text: PAnsiChar): FwData; cdecl; external FWLIB name 'fw_data_parse';
function fw_data_parse(const json_text: UTF8String): FwData;
begin Result := _fw_data_parse(PAnsiChar(json_text)); end;

function _fw_data_save(data: FwData; path: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_data_save';
function fw_data_save(data: FwData; const path: UTF8String): FwBool;
begin Result := _fw_data_save(data, PAnsiChar(path)); end;

function _fw_data_to_text(data: FwData): PAnsiChar; cdecl; external FWLIB name 'fw_data_to_text';
function fw_data_to_text(data: FwData): UTF8String;
begin Result := _fw_str(_fw_data_to_text(data)); end;

procedure _fw_data_set_number(data: FwData; path: PAnsiChar; value: Double); cdecl; external FWLIB name 'fw_data_set_number';
procedure fw_data_set_number(data: FwData; const path: UTF8String; value: Double);
begin _fw_data_set_number(data, PAnsiChar(path), value); end;

procedure _fw_data_set_text(data: FwData; path: PAnsiChar; value: PAnsiChar); cdecl; external FWLIB name 'fw_data_set_text';
procedure fw_data_set_text(data: FwData; const path: UTF8String; const value: UTF8String);
begin _fw_data_set_text(data, PAnsiChar(path), PAnsiChar(value)); end;

procedure _fw_data_set_bool(data: FwData; path: PAnsiChar; value: FwBool); cdecl; external FWLIB name 'fw_data_set_bool';
procedure fw_data_set_bool(data: FwData; const path: UTF8String; value: FwBool);
begin _fw_data_set_bool(data, PAnsiChar(path), value); end;

procedure _fw_data_set_list(data: FwData; path: PAnsiChar); cdecl; external FWLIB name 'fw_data_set_list';
procedure fw_data_set_list(data: FwData; const path: UTF8String);
begin _fw_data_set_list(data, PAnsiChar(path)); end;

procedure _fw_data_set_object(data: FwData; path: PAnsiChar); cdecl; external FWLIB name 'fw_data_set_object';
procedure fw_data_set_object(data: FwData; const path: UTF8String);
begin _fw_data_set_object(data, PAnsiChar(path)); end;

procedure _fw_data_remove(data: FwData; path: PAnsiChar); cdecl; external FWLIB name 'fw_data_remove';
procedure fw_data_remove(data: FwData; const path: UTF8String);
begin _fw_data_remove(data, PAnsiChar(path)); end;

function _fw_data_copy(to_: FwData; to_path: PAnsiChar; from: FwData; from_path: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_data_copy';
function fw_data_copy(to_: FwData; const to_path: UTF8String; from: FwData; const from_path: UTF8String): FwBool;
begin Result := _fw_data_copy(to_, PAnsiChar(to_path), from, PAnsiChar(from_path)); end;

function _fw_data_get_number(data: FwData; path: PAnsiChar; default_value: Double): Double; cdecl; external FWLIB name 'fw_data_get_number';
function fw_data_get_number(data: FwData; const path: UTF8String; default_value: Double): Double;
begin Result := _fw_data_get_number(data, PAnsiChar(path), default_value); end;

function _fw_data_get_text(data: FwData; path: PAnsiChar; default_value: PAnsiChar): PAnsiChar; cdecl; external FWLIB name 'fw_data_get_text';
function fw_data_get_text(data: FwData; const path: UTF8String; const default_value: UTF8String): UTF8String;
begin Result := _fw_str(_fw_data_get_text(data, PAnsiChar(path), PAnsiChar(default_value))); end;

function _fw_data_get_bool(data: FwData; path: PAnsiChar; default_value: FwBool): FwBool; cdecl; external FWLIB name 'fw_data_get_bool';
function fw_data_get_bool(data: FwData; const path: UTF8String; default_value: FwBool): FwBool;
begin Result := _fw_data_get_bool(data, PAnsiChar(path), default_value); end;

function _fw_data_has(data: FwData; path: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_data_has';
function fw_data_has(data: FwData; const path: UTF8String): FwBool;
begin Result := _fw_data_has(data, PAnsiChar(path)); end;

function _fw_data_type(data: FwData; path: PAnsiChar): LongInt; cdecl; external FWLIB name 'fw_data_type';
function fw_data_type(data: FwData; const path: UTF8String): LongInt;
begin Result := _fw_data_type(data, PAnsiChar(path)); end;

function _fw_data_count(data: FwData; path: PAnsiChar): LongInt; cdecl; external FWLIB name 'fw_data_count';
function fw_data_count(data: FwData; const path: UTF8String): LongInt;
begin Result := _fw_data_count(data, PAnsiChar(path)); end;

function _fw_data_key(data: FwData; path: PAnsiChar; index: LongInt): PAnsiChar; cdecl; external FWLIB name 'fw_data_key';
function fw_data_key(data: FwData; const path: UTF8String; index: LongInt): UTF8String;
begin Result := _fw_str(_fw_data_key(data, PAnsiChar(path), index)); end;

procedure _fw_fog_set_blockers(fog: FwFog; chars: PAnsiChar); cdecl; external FWLIB name 'fw_fog_set_blockers';
procedure fw_fog_set_blockers(fog: FwFog; const chars: UTF8String);
begin _fw_fog_set_blockers(fog, PAnsiChar(chars)); end;

function _fw_fog_to_data(fog: FwFog; data: FwData; path: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_fog_to_data';
function fw_fog_to_data(fog: FwFog; data: FwData; const path: UTF8String): FwBool;
begin Result := _fw_fog_to_data(fog, data, PAnsiChar(path)); end;

function _fw_fog_from_data(fog: FwFog; data: FwData; path: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_fog_from_data';
function fw_fog_from_data(fog: FwFog; data: FwData; const path: UTF8String): FwBool;
begin Result := _fw_fog_from_data(fog, data, PAnsiChar(path)); end;

procedure _fw_minimap_draw_overlay(grid: FwGrid; fog: FwFog; center_x: Single; center_y: Single; scale: Single; walls: PAnsiChar; color: FwColor); cdecl; external FWLIB name 'fw_minimap_draw_overlay';
procedure fw_minimap_draw_overlay(grid: FwGrid; fog: FwFog; center_x: Single; center_y: Single; scale: Single; const walls: UTF8String; color: FwColor);
begin _fw_minimap_draw_overlay(grid, fog, center_x, center_y, scale, PAnsiChar(walls), color); end;

function _fw_flow_build(flow: FwFlow; target_col: LongInt; target_row: LongInt; walkable: PAnsiChar; diagonal: FwBool): FwBool; cdecl; external FWLIB name 'fw_flow_build';
function fw_flow_build(flow: FwFlow; target_col: LongInt; target_row: LongInt; const walkable: UTF8String; diagonal: FwBool): FwBool;
begin Result := _fw_flow_build(flow, target_col, target_row, PAnsiChar(walkable), diagonal); end;

function _fw_select_update(selectable_tag: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_select_update';
function fw_select_update(const selectable_tag: UTF8String): FwBool;
begin Result := _fw_select_update(PAnsiChar(selectable_tag)); end;

procedure _fw_select_set_tag(tag: PAnsiChar); cdecl; external FWLIB name 'fw_select_set_tag';
procedure fw_select_set_tag(const tag: UTF8String);
begin _fw_select_set_tag(PAnsiChar(tag)); end;

procedure _fw_light_add_occluder_grid(grid: FwGrid; chars: PAnsiChar); cdecl; external FWLIB name 'fw_light_add_occluder_grid';
procedure fw_light_add_occluder_grid(grid: FwGrid; const chars: UTF8String);
begin _fw_light_add_occluder_grid(grid, PAnsiChar(chars)); end;

procedure _fw_popup_add(x: Single; y: Single; text: PAnsiChar; color: FwColor); cdecl; external FWLIB name 'fw_popup_add';
procedure fw_popup_add(x: Single; y: Single; const text: UTF8String; color: FwColor);
begin _fw_popup_add(x, y, PAnsiChar(text), color); end;

procedure _fw_popup_add_ex(x: Single; y: Single; text: PAnsiChar; color: FwColor; scale: Single); cdecl; external FWLIB name 'fw_popup_add_ex';
procedure fw_popup_add_ex(x: Single; y: Single; const text: UTF8String; color: FwColor; scale: Single);
begin _fw_popup_add_ex(x, y, PAnsiChar(text), color, scale); end;

procedure _fw_item_set_prop(item: LongInt; name: PAnsiChar; value: Single); cdecl; external FWLIB name 'fw_item_set_prop';
procedure fw_item_set_prop(item: LongInt; const name: UTF8String; value: Single);
begin _fw_item_set_prop(item, PAnsiChar(name), value); end;

function _fw_item_add_prop(item: LongInt; name: PAnsiChar; amount: Single): Single; cdecl; external FWLIB name 'fw_item_add_prop';
function fw_item_add_prop(item: LongInt; const name: UTF8String; amount: Single): Single;
begin Result := _fw_item_add_prop(item, PAnsiChar(name), amount); end;

function _fw_item_prop(item: LongInt; name: PAnsiChar; default_value: Single): Single; cdecl; external FWLIB name 'fw_item_prop';
function fw_item_prop(item: LongInt; const name: UTF8String; default_value: Single): Single;
begin Result := _fw_item_prop(item, PAnsiChar(name), default_value); end;

function _fw_item_has_prop(item: LongInt; name: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_item_has_prop';
function fw_item_has_prop(item: LongInt; const name: UTF8String): FwBool;
begin Result := _fw_item_has_prop(item, PAnsiChar(name)); end;

procedure _fw_item_remove_prop(item: LongInt; name: PAnsiChar); cdecl; external FWLIB name 'fw_item_remove_prop';
procedure fw_item_remove_prop(item: LongInt; const name: UTF8String);
begin _fw_item_remove_prop(item, PAnsiChar(name)); end;

function _fw_item_prop_name(item: LongInt; index: LongInt): PAnsiChar; cdecl; external FWLIB name 'fw_item_prop_name';
function fw_item_prop_name(item: LongInt; index: LongInt): UTF8String;
begin Result := _fw_str(_fw_item_prop_name(item, index)); end;

procedure _fw_item_set_name(item: LongInt; name: PAnsiChar); cdecl; external FWLIB name 'fw_item_set_name';
procedure fw_item_set_name(item: LongInt; const name: UTF8String);
begin _fw_item_set_name(item, PAnsiChar(name)); end;

function _fw_item_name(item: LongInt): PAnsiChar; cdecl; external FWLIB name 'fw_item_name';
function fw_item_name(item: LongInt): UTF8String;
begin Result := _fw_str(_fw_item_name(item)); end;

function _fw_inv_to_data(inv: FwInventory; data: FwData; path: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_inv_to_data';
function fw_inv_to_data(inv: FwInventory; data: FwData; const path: UTF8String): FwBool;
begin Result := _fw_inv_to_data(inv, data, PAnsiChar(path)); end;

function _fw_inv_from_data(inv: FwInventory; data: FwData; path: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_inv_from_data';
function fw_inv_from_data(inv: FwInventory; data: FwData; const path: UTF8String): FwBool;
begin Result := _fw_inv_from_data(inv, data, PAnsiChar(path)); end;

procedure _fw_stats_set_base(stats: FwStats; stat: PAnsiChar; value: Single); cdecl; external FWLIB name 'fw_stats_set_base';
procedure fw_stats_set_base(stats: FwStats; const stat: UTF8String; value: Single);
begin _fw_stats_set_base(stats, PAnsiChar(stat), value); end;

function _fw_stats_base(stats: FwStats; stat: PAnsiChar): Single; cdecl; external FWLIB name 'fw_stats_base';
function fw_stats_base(stats: FwStats; const stat: UTF8String): Single;
begin Result := _fw_stats_base(stats, PAnsiChar(stat)); end;

function _fw_stats_get(stats: FwStats; stat: PAnsiChar): Single; cdecl; external FWLIB name 'fw_stats_get';
function fw_stats_get(stats: FwStats; const stat: UTF8String): Single;
begin Result := _fw_stats_get(stats, PAnsiChar(stat)); end;

procedure _fw_stats_add(stats: FwStats; source: PAnsiChar; stat: PAnsiChar; add: Single; percent: Single; seconds: Single); cdecl; external FWLIB name 'fw_stats_add';
procedure fw_stats_add(stats: FwStats; const source: UTF8String; const stat: UTF8String; add: Single; percent: Single; seconds: Single);
begin _fw_stats_add(stats, PAnsiChar(source), PAnsiChar(stat), add, percent, seconds); end;

procedure _fw_stats_remove(stats: FwStats; source: PAnsiChar); cdecl; external FWLIB name 'fw_stats_remove';
procedure fw_stats_remove(stats: FwStats; const source: UTF8String);
begin _fw_stats_remove(stats, PAnsiChar(source)); end;

function _fw_stats_has(stats: FwStats; source: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_stats_has';
function fw_stats_has(stats: FwStats; const source: UTF8String): FwBool;
begin Result := _fw_stats_has(stats, PAnsiChar(source)); end;

function _fw_stats_time_left(stats: FwStats; source: PAnsiChar): Single; cdecl; external FWLIB name 'fw_stats_time_left';
function fw_stats_time_left(stats: FwStats; const source: UTF8String): Single;
begin Result := _fw_stats_time_left(stats, PAnsiChar(source)); end;

function _fw_stats_source_name(stats: FwStats; index: LongInt): PAnsiChar; cdecl; external FWLIB name 'fw_stats_source_name';
function fw_stats_source_name(stats: FwStats; index: LongInt): UTF8String;
begin Result := _fw_str(_fw_stats_source_name(stats, index)); end;

function _fw_stats_to_data(stats: FwStats; data: FwData; path: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_stats_to_data';
function fw_stats_to_data(stats: FwStats; data: FwData; const path: UTF8String): FwBool;
begin Result := _fw_stats_to_data(stats, data, PAnsiChar(path)); end;

function _fw_stats_from_data(stats: FwStats; data: FwData; path: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_stats_from_data';
function fw_stats_from_data(stats: FwStats; data: FwData; const path: UTF8String): FwBool;
begin Result := _fw_stats_from_data(stats, data, PAnsiChar(path)); end;

function _fw_dialog_load(dialog: FwDialog; data: FwData; path: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_dialog_load';
function fw_dialog_load(dialog: FwDialog; data: FwData; const path: UTF8String): FwBool;
begin Result := _fw_dialog_load(dialog, data, PAnsiChar(path)); end;

procedure _fw_dialog_add_node(dialog: FwDialog; node: PAnsiChar; speaker: PAnsiChar; text: PAnsiChar); cdecl; external FWLIB name 'fw_dialog_add_node';
procedure fw_dialog_add_node(dialog: FwDialog; const node: UTF8String; const speaker: UTF8String; const text: UTF8String);
begin _fw_dialog_add_node(dialog, PAnsiChar(node), PAnsiChar(speaker), PAnsiChar(text)); end;

procedure _fw_dialog_add_choice(dialog: FwDialog; node: PAnsiChar; text: PAnsiChar; to_: PAnsiChar; condition: PAnsiChar; actions: PAnsiChar); cdecl; external FWLIB name 'fw_dialog_add_choice';
procedure fw_dialog_add_choice(dialog: FwDialog; const node: UTF8String; const text: UTF8String; const to_: UTF8String; const condition: UTF8String; const actions: UTF8String);
begin _fw_dialog_add_choice(dialog, PAnsiChar(node), PAnsiChar(text), PAnsiChar(to_), PAnsiChar(condition), PAnsiChar(actions)); end;

procedure _fw_dialog_add_next(dialog: FwDialog; node: PAnsiChar; to_: PAnsiChar; condition: PAnsiChar); cdecl; external FWLIB name 'fw_dialog_add_next';
procedure fw_dialog_add_next(dialog: FwDialog; const node: UTF8String; const to_: UTF8String; const condition: UTF8String);
begin _fw_dialog_add_next(dialog, PAnsiChar(node), PAnsiChar(to_), PAnsiChar(condition)); end;

procedure _fw_dialog_set_actions(dialog: FwDialog; node: PAnsiChar; actions: PAnsiChar); cdecl; external FWLIB name 'fw_dialog_set_actions';
procedure fw_dialog_set_actions(dialog: FwDialog; const node: UTF8String; const actions: UTF8String);
begin _fw_dialog_set_actions(dialog, PAnsiChar(node), PAnsiChar(actions)); end;

function _fw_dialog_has_node(dialog: FwDialog; node: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_dialog_has_node';
function fw_dialog_has_node(dialog: FwDialog; const node: UTF8String): FwBool;
begin Result := _fw_dialog_has_node(dialog, PAnsiChar(node)); end;

function _fw_dialog_test(dialog: FwDialog; condition: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_dialog_test';
function fw_dialog_test(dialog: FwDialog; const condition: UTF8String): FwBool;
begin Result := _fw_dialog_test(dialog, PAnsiChar(condition)); end;

procedure _fw_dialog_run(dialog: FwDialog; actions: PAnsiChar); cdecl; external FWLIB name 'fw_dialog_run';
procedure fw_dialog_run(dialog: FwDialog; const actions: UTF8String);
begin _fw_dialog_run(dialog, PAnsiChar(actions)); end;

function _fw_dialog_start(dialog: FwDialog; node: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_dialog_start';
function fw_dialog_start(dialog: FwDialog; const node: UTF8String): FwBool;
begin Result := _fw_dialog_start(dialog, PAnsiChar(node)); end;

function _fw_dialog_node(dialog: FwDialog): PAnsiChar; cdecl; external FWLIB name 'fw_dialog_node';
function fw_dialog_node(dialog: FwDialog): UTF8String;
begin Result := _fw_str(_fw_dialog_node(dialog)); end;

function _fw_dialog_speaker(dialog: FwDialog): PAnsiChar; cdecl; external FWLIB name 'fw_dialog_speaker';
function fw_dialog_speaker(dialog: FwDialog): UTF8String;
begin Result := _fw_str(_fw_dialog_speaker(dialog)); end;

function _fw_dialog_text(dialog: FwDialog): PAnsiChar; cdecl; external FWLIB name 'fw_dialog_text';
function fw_dialog_text(dialog: FwDialog): UTF8String;
begin Result := _fw_str(_fw_dialog_text(dialog)); end;

function _fw_dialog_choice_text(dialog: FwDialog; index: LongInt): PAnsiChar; cdecl; external FWLIB name 'fw_dialog_choice_text';
function fw_dialog_choice_text(dialog: FwDialog; index: LongInt): UTF8String;
begin Result := _fw_str(_fw_dialog_choice_text(dialog, index)); end;

function _fw_dialog_next_event(dialog: FwDialog): PAnsiChar; cdecl; external FWLIB name 'fw_dialog_next_event';
function fw_dialog_next_event(dialog: FwDialog): UTF8String;
begin Result := _fw_str(_fw_dialog_next_event(dialog)); end;

function _fw_dialog_visible_text(dialog: FwDialog): PAnsiChar; cdecl; external FWLIB name 'fw_dialog_visible_text';
function fw_dialog_visible_text(dialog: FwDialog): UTF8String;
begin Result := _fw_str(_fw_dialog_visible_text(dialog)); end;

procedure _fw_quest_define(quests: FwQuests; id: PAnsiChar; title: PAnsiChar; description: PAnsiChar; goal: LongInt); cdecl; external FWLIB name 'fw_quest_define';
procedure fw_quest_define(quests: FwQuests; const id: UTF8String; const title: UTF8String; const description: UTF8String; goal: LongInt);
begin _fw_quest_define(quests, PAnsiChar(id), PAnsiChar(title), PAnsiChar(description), goal); end;

function _fw_quest_start(quests: FwQuests; id: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_quest_start';
function fw_quest_start(quests: FwQuests; const id: UTF8String): FwBool;
begin Result := _fw_quest_start(quests, PAnsiChar(id)); end;

procedure _fw_quest_advance(quests: FwQuests; id: PAnsiChar; amount: LongInt); cdecl; external FWLIB name 'fw_quest_advance';
procedure fw_quest_advance(quests: FwQuests; const id: UTF8String; amount: LongInt);
begin _fw_quest_advance(quests, PAnsiChar(id), amount); end;

function _fw_quest_complete(quests: FwQuests; id: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_quest_complete';
function fw_quest_complete(quests: FwQuests; const id: UTF8String): FwBool;
begin Result := _fw_quest_complete(quests, PAnsiChar(id)); end;

procedure _fw_quest_fail(quests: FwQuests; id: PAnsiChar); cdecl; external FWLIB name 'fw_quest_fail';
procedure fw_quest_fail(quests: FwQuests; const id: UTF8String);
begin _fw_quest_fail(quests, PAnsiChar(id)); end;

function _fw_quest_state(quests: FwQuests; id: PAnsiChar): LongInt; cdecl; external FWLIB name 'fw_quest_state';
function fw_quest_state(quests: FwQuests; const id: UTF8String): LongInt;
begin Result := _fw_quest_state(quests, PAnsiChar(id)); end;

function _fw_quest_progress(quests: FwQuests; id: PAnsiChar): LongInt; cdecl; external FWLIB name 'fw_quest_progress';
function fw_quest_progress(quests: FwQuests; const id: UTF8String): LongInt;
begin Result := _fw_quest_progress(quests, PAnsiChar(id)); end;

function _fw_quest_goal(quests: FwQuests; id: PAnsiChar): LongInt; cdecl; external FWLIB name 'fw_quest_goal';
function fw_quest_goal(quests: FwQuests; const id: UTF8String): LongInt;
begin Result := _fw_quest_goal(quests, PAnsiChar(id)); end;

function _fw_quest_title(quests: FwQuests; id: PAnsiChar): PAnsiChar; cdecl; external FWLIB name 'fw_quest_title';
function fw_quest_title(quests: FwQuests; const id: UTF8String): UTF8String;
begin Result := _fw_str(_fw_quest_title(quests, PAnsiChar(id))); end;

function _fw_quest_description(quests: FwQuests; id: PAnsiChar): PAnsiChar; cdecl; external FWLIB name 'fw_quest_description';
function fw_quest_description(quests: FwQuests; const id: UTF8String): UTF8String;
begin Result := _fw_str(_fw_quest_description(quests, PAnsiChar(id))); end;

function _fw_quest_id(quests: FwQuests; index: LongInt): PAnsiChar; cdecl; external FWLIB name 'fw_quest_id';
function fw_quest_id(quests: FwQuests; index: LongInt): UTF8String;
begin Result := _fw_str(_fw_quest_id(quests, index)); end;

function _fw_quests_next_change(quests: FwQuests): PAnsiChar; cdecl; external FWLIB name 'fw_quests_next_change';
function fw_quests_next_change(quests: FwQuests): UTF8String;
begin Result := _fw_str(_fw_quests_next_change(quests)); end;

function _fw_world_load(world: FwWorld; data: FwData; path: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_world_load';
function fw_world_load(world: FwWorld; data: FwData; const path: UTF8String): FwBool;
begin Result := _fw_world_load(world, data, PAnsiChar(path)); end;

procedure _fw_world_add_zone(world: FwWorld; zone: PAnsiChar; map_path: PAnsiChar); cdecl; external FWLIB name 'fw_world_add_zone';
procedure fw_world_add_zone(world: FwWorld; const zone: UTF8String; const map_path: UTF8String);
begin _fw_world_add_zone(world, PAnsiChar(zone), PAnsiChar(map_path)); end;

procedure _fw_world_add_spawn(world: FwWorld; zone: PAnsiChar; spawn: PAnsiChar; col: LongInt; row: LongInt); cdecl; external FWLIB name 'fw_world_add_spawn';
procedure fw_world_add_spawn(world: FwWorld; const zone: UTF8String; const spawn: UTF8String; col: LongInt; row: LongInt);
begin _fw_world_add_spawn(world, PAnsiChar(zone), PAnsiChar(spawn), col, row); end;

procedure _fw_world_add_link(world: FwWorld; zone: PAnsiChar; col: LongInt; row: LongInt; to_zone: PAnsiChar; to_spawn: PAnsiChar); cdecl; external FWLIB name 'fw_world_add_link';
procedure fw_world_add_link(world: FwWorld; const zone: UTF8String; col: LongInt; row: LongInt; const to_zone: UTF8String; const to_spawn: UTF8String);
begin _fw_world_add_link(world, PAnsiChar(zone), col, row, PAnsiChar(to_zone), PAnsiChar(to_spawn)); end;

function _fw_world_zone_name(world: FwWorld; index: LongInt): PAnsiChar; cdecl; external FWLIB name 'fw_world_zone_name';
function fw_world_zone_name(world: FwWorld; index: LongInt): UTF8String;
begin Result := _fw_str(_fw_world_zone_name(world, index)); end;

function _fw_world_visited(world: FwWorld; zone: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_world_visited';
function fw_world_visited(world: FwWorld; const zone: UTF8String): FwBool;
begin Result := _fw_world_visited(world, PAnsiChar(zone)); end;

procedure _fw_world_set_entity_tag(world: FwWorld; tag: PAnsiChar); cdecl; external FWLIB name 'fw_world_set_entity_tag';
procedure fw_world_set_entity_tag(world: FwWorld; const tag: UTF8String);
begin _fw_world_set_entity_tag(world, PAnsiChar(tag)); end;

function _fw_world_enter(world: FwWorld; zone: PAnsiChar; spawn: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_world_enter';
function fw_world_enter(world: FwWorld; const zone: UTF8String; const spawn: UTF8String): FwBool;
begin Result := _fw_world_enter(world, PAnsiChar(zone), PAnsiChar(spawn)); end;

function _fw_world_go(world: FwWorld; zone: PAnsiChar; spawn: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_world_go';
function fw_world_go(world: FwWorld; const zone: UTF8String; const spawn: UTF8String): FwBool;
begin Result := _fw_world_go(world, PAnsiChar(zone), PAnsiChar(spawn)); end;

function _fw_world_zone(world: FwWorld): PAnsiChar; cdecl; external FWLIB name 'fw_world_zone';
function fw_world_zone(world: FwWorld): UTF8String;
begin Result := _fw_str(_fw_world_zone(world)); end;

function _fw_world_link_to(world: FwWorld; col: LongInt; row: LongInt): PAnsiChar; cdecl; external FWLIB name 'fw_world_link_to';
function fw_world_link_to(world: FwWorld; col: LongInt; row: LongInt): UTF8String;
begin Result := _fw_str(_fw_world_link_to(world, col, row)); end;

procedure _fw_world_mark(world: FwWorld; key: PAnsiChar); cdecl; external FWLIB name 'fw_world_mark';
procedure fw_world_mark(world: FwWorld; const key: UTF8String);
begin _fw_world_mark(world, PAnsiChar(key)); end;

procedure _fw_world_unmark(world: FwWorld; key: PAnsiChar); cdecl; external FWLIB name 'fw_world_unmark';
procedure fw_world_unmark(world: FwWorld; const key: UTF8String);
begin _fw_world_unmark(world, PAnsiChar(key)); end;

function _fw_world_is_marked(world: FwWorld; key: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_world_is_marked';
function fw_world_is_marked(world: FwWorld; const key: UTF8String): FwBool;
begin Result := _fw_world_is_marked(world, PAnsiChar(key)); end;

procedure _fw_tileset_set_tile(tileset: FwTileset; chars: PAnsiChar; frame: LongInt); cdecl; external FWLIB name 'fw_tileset_set_tile';
procedure fw_tileset_set_tile(tileset: FwTileset; const chars: UTF8String; frame: LongInt);
begin _fw_tileset_set_tile(tileset, PAnsiChar(chars), frame); end;

procedure _fw_tileset_set_variants(tileset: FwTileset; chars: PAnsiChar; first_frame: LongInt; count: LongInt); cdecl; external FWLIB name 'fw_tileset_set_variants';
procedure fw_tileset_set_variants(tileset: FwTileset; const chars: UTF8String; first_frame: LongInt; count: LongInt);
begin _fw_tileset_set_variants(tileset, PAnsiChar(chars), first_frame, count); end;

function _fw_tileset_load(json_path: PAnsiChar): FwTileset; cdecl; external FWLIB name 'fw_tileset_load';
function fw_tileset_load(const json_path: UTF8String): FwTileset;
begin Result := _fw_tileset_load(PAnsiChar(json_path)); end;

procedure _fw_tileset_set_variant_list(tileset: FwTileset; chars: PAnsiChar; frames: PAnsiChar); cdecl; external FWLIB name 'fw_tileset_set_variant_list';
procedure fw_tileset_set_variant_list(tileset: FwTileset; const chars: UTF8String; const frames: UTF8String);
begin _fw_tileset_set_variant_list(tileset, PAnsiChar(chars), PAnsiChar(frames)); end;

procedure _fw_tileset_set_autotile_list(tileset: FwTileset; chars: PAnsiChar; frames: PAnsiChar; mode: LongInt; joins: PAnsiChar); cdecl; external FWLIB name 'fw_tileset_set_autotile_list';
procedure fw_tileset_set_autotile_list(tileset: FwTileset; const chars: UTF8String; const frames: UTF8String; mode: LongInt; const joins: UTF8String);
begin _fw_tileset_set_autotile_list(tileset, PAnsiChar(chars), PAnsiChar(frames), mode, PAnsiChar(joins)); end;

procedure _fw_tileset_set_autotile(tileset: FwTileset; chars: PAnsiChar; first_frame: LongInt; mode: LongInt; joins: PAnsiChar); cdecl; external FWLIB name 'fw_tileset_set_autotile';
procedure fw_tileset_set_autotile(tileset: FwTileset; const chars: UTF8String; first_frame: LongInt; mode: LongInt; const joins: UTF8String);
begin _fw_tileset_set_autotile(tileset, PAnsiChar(chars), first_frame, mode, PAnsiChar(joins)); end;

procedure _fw_tileset_set_animation(tileset: FwTileset; chars: PAnsiChar; steps: LongInt; fps: Single; stride: LongInt); cdecl; external FWLIB name 'fw_tileset_set_animation';
procedure fw_tileset_set_animation(tileset: FwTileset; const chars: UTF8String; steps: LongInt; fps: Single; stride: LongInt);
begin _fw_tileset_set_animation(tileset, PAnsiChar(chars), steps, fps, stride); end;

procedure _fw_tileset_set_under(tileset: FwTileset; chars: PAnsiChar; under: LongInt); cdecl; external FWLIB name 'fw_tileset_set_under';
procedure fw_tileset_set_under(tileset: FwTileset; const chars: UTF8String; under: LongInt);
begin _fw_tileset_set_under(tileset, PAnsiChar(chars), under); end;

procedure _fw_tileset_set_raised(tileset: FwTileset; chars: PAnsiChar; raised: FwBool); cdecl; external FWLIB name 'fw_tileset_set_raised';
procedure fw_tileset_set_raised(tileset: FwTileset; const chars: UTF8String; raised: FwBool);
begin _fw_tileset_set_raised(tileset, PAnsiChar(chars), raised); end;

procedure _fw_tileset_clear(tileset: FwTileset; chars: PAnsiChar); cdecl; external FWLIB name 'fw_tileset_clear';
procedure fw_tileset_clear(tileset: FwTileset; const chars: UTF8String);
begin _fw_tileset_clear(tileset, PAnsiChar(chars)); end;

function _fw_autotile_index(grid: FwGrid; col: LongInt; row: LongInt; mode: LongInt; joins: PAnsiChar): LongInt; cdecl; external FWLIB name 'fw_autotile_index';
function fw_autotile_index(grid: FwGrid; col: LongInt; row: LongInt; mode: LongInt; const joins: UTF8String): LongInt;
begin Result := _fw_autotile_index(grid, col, row, mode, PAnsiChar(joins)); end;

function _fw_crowd_create(grid: FwGrid; walkable: PAnsiChar): FwCrowd; cdecl; external FWLIB name 'fw_crowd_create';
function fw_crowd_create(grid: FwGrid; const walkable: UTF8String): FwCrowd;
begin Result := _fw_crowd_create(grid, PAnsiChar(walkable)); end;

procedure _fw_production_set_resource(prod: FwProduction; name: PAnsiChar; amount: Single); cdecl; external FWLIB name 'fw_production_set_resource';
procedure fw_production_set_resource(prod: FwProduction; const name: UTF8String; amount: Single);
begin _fw_production_set_resource(prod, PAnsiChar(name), amount); end;

function _fw_production_resource(prod: FwProduction; name: PAnsiChar): Single; cdecl; external FWLIB name 'fw_production_resource';
function fw_production_resource(prod: FwProduction; const name: UTF8String): Single;
begin Result := _fw_production_resource(prod, PAnsiChar(name)); end;

procedure _fw_production_add_resource(prod: FwProduction; name: PAnsiChar; amount: Single); cdecl; external FWLIB name 'fw_production_add_resource';
procedure fw_production_add_resource(prod: FwProduction; const name: UTF8String; amount: Single);
begin _fw_production_add_resource(prod, PAnsiChar(name), amount); end;

function _fw_production_can_afford(prod: FwProduction; cost: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_production_can_afford';
function fw_production_can_afford(prod: FwProduction; const cost: UTF8String): FwBool;
begin Result := _fw_production_can_afford(prod, PAnsiChar(cost)); end;

function _fw_production_pay(prod: FwProduction; cost: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_production_pay';
function fw_production_pay(prod: FwProduction; const cost: UTF8String): FwBool;
begin Result := _fw_production_pay(prod, PAnsiChar(cost)); end;

procedure _fw_production_define(prod: FwProduction; item: PAnsiChar; seconds: Single; cost: PAnsiChar); cdecl; external FWLIB name 'fw_production_define';
procedure fw_production_define(prod: FwProduction; const item: UTF8String; seconds: Single; const cost: UTF8String);
begin _fw_production_define(prod, PAnsiChar(item), seconds, PAnsiChar(cost)); end;

procedure _fw_production_require(prod: FwProduction; item: PAnsiChar; needs: PAnsiChar); cdecl; external FWLIB name 'fw_production_require';
procedure fw_production_require(prod: FwProduction; const item: UTF8String; const needs: UTF8String);
begin _fw_production_require(prod, PAnsiChar(item), PAnsiChar(needs)); end;

procedure _fw_production_unlock(prod: FwProduction; name: PAnsiChar); cdecl; external FWLIB name 'fw_production_unlock';
procedure fw_production_unlock(prod: FwProduction; const name: UTF8String);
begin _fw_production_unlock(prod, PAnsiChar(name)); end;

procedure _fw_production_lock(prod: FwProduction; name: PAnsiChar); cdecl; external FWLIB name 'fw_production_lock';
procedure fw_production_lock(prod: FwProduction; const name: UTF8String);
begin _fw_production_lock(prod, PAnsiChar(name)); end;

function _fw_production_unlocked(prod: FwProduction; name: PAnsiChar): LongInt; cdecl; external FWLIB name 'fw_production_unlocked';
function fw_production_unlocked(prod: FwProduction; const name: UTF8String): LongInt;
begin Result := _fw_production_unlocked(prod, PAnsiChar(name)); end;

function _fw_production_can_build(prod: FwProduction; item: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_production_can_build';
function fw_production_can_build(prod: FwProduction; const item: UTF8String): FwBool;
begin Result := _fw_production_can_build(prod, PAnsiChar(item)); end;

function _fw_production_missing(prod: FwProduction; item: PAnsiChar): PAnsiChar; cdecl; external FWLIB name 'fw_production_missing';
function fw_production_missing(prod: FwProduction; const item: UTF8String): UTF8String;
begin Result := _fw_str(_fw_production_missing(prod, PAnsiChar(item))); end;

function _fw_production_time(prod: FwProduction; item: PAnsiChar): Single; cdecl; external FWLIB name 'fw_production_time';
function fw_production_time(prod: FwProduction; const item: UTF8String): Single;
begin Result := _fw_production_time(prod, PAnsiChar(item)); end;

function _fw_production_cost(prod: FwProduction; item: PAnsiChar): PAnsiChar; cdecl; external FWLIB name 'fw_production_cost';
function fw_production_cost(prod: FwProduction; const item: UTF8String): UTF8String;
begin Result := _fw_str(_fw_production_cost(prod, PAnsiChar(item))); end;

function _fw_production_enqueue(prod: FwProduction; queue: LongInt; item: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_production_enqueue';
function fw_production_enqueue(prod: FwProduction; queue: LongInt; const item: UTF8String): FwBool;
begin Result := _fw_production_enqueue(prod, queue, PAnsiChar(item)); end;

function _fw_production_queue_item(prod: FwProduction; queue: LongInt; index: LongInt): PAnsiChar; cdecl; external FWLIB name 'fw_production_queue_item';
function fw_production_queue_item(prod: FwProduction; queue: LongInt; index: LongInt): UTF8String;
begin Result := _fw_str(_fw_production_queue_item(prod, queue, index)); end;

function _fw_production_poll(prod: FwProduction): PAnsiChar; cdecl; external FWLIB name 'fw_production_poll';
function fw_production_poll(prod: FwProduction): UTF8String;
begin Result := _fw_str(_fw_production_poll(prod)); end;

function _fw_production_to_data(prod: FwProduction; data: FwData; path: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_production_to_data';
function fw_production_to_data(prod: FwProduction; data: FwData; const path: UTF8String): FwBool;
begin Result := _fw_production_to_data(prod, data, PAnsiChar(path)); end;

function _fw_production_from_data(prod: FwProduction; data: FwData; path: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_production_from_data';
function fw_production_from_data(prod: FwProduction; data: FwData; const path: UTF8String): FwBool;
begin Result := _fw_production_from_data(prod, data, PAnsiChar(path)); end;

function _fw_turns_add_player(turns: FwTurns; name: PAnsiChar): LongInt; cdecl; external FWLIB name 'fw_turns_add_player';
function fw_turns_add_player(turns: FwTurns; const name: UTF8String): LongInt;
begin Result := _fw_turns_add_player(turns, PAnsiChar(name)); end;

function _fw_turns_player_name(turns: FwTurns; player: LongInt): PAnsiChar; cdecl; external FWLIB name 'fw_turns_player_name';
function fw_turns_player_name(turns: FwTurns; player: LongInt): UTF8String;
begin Result := _fw_str(_fw_turns_player_name(turns, player)); end;

function _fw_turns_to_data(turns: FwTurns; data: FwData; path: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_turns_to_data';
function fw_turns_to_data(turns: FwTurns; data: FwData; const path: UTF8String): FwBool;
begin Result := _fw_turns_to_data(turns, data, PAnsiChar(path)); end;

function _fw_turns_from_data(turns: FwTurns; data: FwData; path: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_turns_from_data';
function fw_turns_from_data(turns: FwTurns; data: FwData; const path: UTF8String): FwBool;
begin Result := _fw_turns_from_data(turns, data, PAnsiChar(path)); end;

procedure _fw_territory_set_claimable(territory: FwTerritory; chars: PAnsiChar); cdecl; external FWLIB name 'fw_territory_set_claimable';
procedure fw_territory_set_claimable(territory: FwTerritory; const chars: UTF8String);
begin _fw_territory_set_claimable(territory, PAnsiChar(chars)); end;

procedure _fw_territory_set_yield(territory: FwTerritory; chars: PAnsiChar; yield: PAnsiChar); cdecl; external FWLIB name 'fw_territory_set_yield';
procedure fw_territory_set_yield(territory: FwTerritory; const chars: UTF8String; const yield: UTF8String);
begin _fw_territory_set_yield(territory, PAnsiChar(chars), PAnsiChar(yield)); end;

function _fw_territory_cell_yield(territory: FwTerritory; col: LongInt; row: LongInt; name: PAnsiChar): Single; cdecl; external FWLIB name 'fw_territory_cell_yield';
function fw_territory_cell_yield(territory: FwTerritory; col: LongInt; row: LongInt; const name: UTF8String): Single;
begin Result := _fw_territory_cell_yield(territory, col, row, PAnsiChar(name)); end;

procedure _fw_territory_work_best(territory: FwTerritory; source: LongInt; count: LongInt; weights: PAnsiChar); cdecl; external FWLIB name 'fw_territory_work_best';
procedure fw_territory_work_best(territory: FwTerritory; source: LongInt; count: LongInt; const weights: UTF8String);
begin _fw_territory_work_best(territory, source, count, PAnsiChar(weights)); end;

function _fw_territory_source_yield(territory: FwTerritory; source: LongInt; name: PAnsiChar): Single; cdecl; external FWLIB name 'fw_territory_source_yield';
function fw_territory_source_yield(territory: FwTerritory; source: LongInt; const name: UTF8String): Single;
begin Result := _fw_territory_source_yield(territory, source, PAnsiChar(name)); end;

function _fw_territory_to_data(territory: FwTerritory; data: FwData; path: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_territory_to_data';
function fw_territory_to_data(territory: FwTerritory; data: FwData; const path: UTF8String): FwBool;
begin Result := _fw_territory_to_data(territory, data, PAnsiChar(path)); end;

function _fw_territory_from_data(territory: FwTerritory; data: FwData; path: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_territory_from_data';
function fw_territory_from_data(territory: FwTerritory; data: FwData; const path: UTF8String): FwBool;
begin Result := _fw_territory_from_data(territory, data, PAnsiChar(path)); end;

procedure _fw_input_simulate_text(text: PAnsiChar); cdecl; external FWLIB name 'fw_input_simulate_text';
procedure fw_input_simulate_text(const text: UTF8String);
begin _fw_input_simulate_text(PAnsiChar(text)); end;

function _fw_record_start(path: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_record_start';
function fw_record_start(const path: UTF8String): FwBool;
begin Result := _fw_record_start(PAnsiChar(path)); end;

function _fw_replay_start(path: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_replay_start';
function fw_replay_start(const path: UTF8String): FwBool;
begin Result := _fw_replay_start(PAnsiChar(path)); end;

function _fw_water_setup(grid: FwGrid; chars: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_water_setup';
function fw_water_setup(grid: FwGrid; const chars: UTF8String): FwBool;
begin Result := _fw_water_setup(grid, PAnsiChar(chars)); end;

function _fw_ambience_zone(name: PAnsiChar; x: Single; y: Single; w: Single; h: Single): FwBool; cdecl; external FWLIB name 'fw_ambience_zone';
function fw_ambience_zone(const name: UTF8String; x: Single; y: Single; w: Single; h: Single): FwBool;
begin Result := _fw_ambience_zone(PAnsiChar(name), x, y, w, h); end;

function _fw_ambience_zone_cells(name: PAnsiChar; grid: FwGrid; chars: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_ambience_zone_cells';
function fw_ambience_zone_cells(const name: UTF8String; grid: FwGrid; const chars: UTF8String): FwBool;
begin Result := _fw_ambience_zone_cells(PAnsiChar(name), grid, PAnsiChar(chars)); end;

procedure _fw_ambience_set_default(name: PAnsiChar); cdecl; external FWLIB name 'fw_ambience_set_default';
procedure fw_ambience_set_default(const name: UTF8String);
begin _fw_ambience_set_default(PAnsiChar(name)); end;

function _fw_ambience_loop(zone: PAnsiChar; sound: FwSound; volume: Single): FwBool; cdecl; external FWLIB name 'fw_ambience_loop';
function fw_ambience_loop(const zone: UTF8String; sound: FwSound; volume: Single): FwBool;
begin Result := _fw_ambience_loop(PAnsiChar(zone), sound, volume); end;

function _fw_ambience_random(zone: PAnsiChar; sound: FwSound; min_seconds: Single; max_seconds: Single; volume: Single): FwBool; cdecl; external FWLIB name 'fw_ambience_random';
function fw_ambience_random(const zone: UTF8String; sound: FwSound; min_seconds: Single; max_seconds: Single; volume: Single): FwBool;
begin Result := _fw_ambience_random(PAnsiChar(zone), sound, min_seconds, max_seconds, volume); end;

procedure _fw_ambience_reverb(zone: PAnsiChar; amount: Single; room: Single); cdecl; external FWLIB name 'fw_ambience_reverb';
procedure fw_ambience_reverb(const zone: UTF8String; amount: Single; room: Single);
begin _fw_ambience_reverb(PAnsiChar(zone), amount, room); end;

procedure _fw_ambience_muffle(zone: PAnsiChar; amount: Single); cdecl; external FWLIB name 'fw_ambience_muffle';
procedure fw_ambience_muffle(const zone: UTF8String; amount: Single);
begin _fw_ambience_muffle(PAnsiChar(zone), amount); end;

function _fw_ambience_current(): PAnsiChar; cdecl; external FWLIB name 'fw_ambience_current';
function fw_ambience_current(): UTF8String;
begin Result := _fw_str(_fw_ambience_current()); end;

function _fw_ambience_level(zone: PAnsiChar): Single; cdecl; external FWLIB name 'fw_ambience_level';
function fw_ambience_level(const zone: UTF8String): Single;
begin Result := _fw_ambience_level(PAnsiChar(zone)); end;

function _fw_brain_create(initial_state: PAnsiChar): FwBrain; cdecl; external FWLIB name 'fw_brain_create';
function fw_brain_create(const initial_state: UTF8String): FwBrain;
begin Result := _fw_brain_create(PAnsiChar(initial_state)); end;

function _fw_brain_add_transition(brain: FwBrain; from: PAnsiChar; to_: PAnsiChar; condition: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_brain_add_transition';
function fw_brain_add_transition(brain: FwBrain; const from: UTF8String; const to_: UTF8String; const condition: UTF8String): FwBool;
begin Result := _fw_brain_add_transition(brain, PAnsiChar(from), PAnsiChar(to_), PAnsiChar(condition)); end;

procedure _fw_brain_set_number(brain: FwBrain; name: PAnsiChar; value: Double); cdecl; external FWLIB name 'fw_brain_set_number';
procedure fw_brain_set_number(brain: FwBrain; const name: UTF8String; value: Double);
begin _fw_brain_set_number(brain, PAnsiChar(name), value); end;

procedure _fw_brain_set_bool(brain: FwBrain; name: PAnsiChar; value: FwBool); cdecl; external FWLIB name 'fw_brain_set_bool';
procedure fw_brain_set_bool(brain: FwBrain; const name: UTF8String; value: FwBool);
begin _fw_brain_set_bool(brain, PAnsiChar(name), value); end;

function _fw_brain_number(brain: FwBrain; name: PAnsiChar): Double; cdecl; external FWLIB name 'fw_brain_number';
function fw_brain_number(brain: FwBrain; const name: UTF8String): Double;
begin Result := _fw_brain_number(brain, PAnsiChar(name)); end;

procedure _fw_brain_go(brain: FwBrain; state: PAnsiChar); cdecl; external FWLIB name 'fw_brain_go';
procedure fw_brain_go(brain: FwBrain; const state: UTF8String);
begin _fw_brain_go(brain, PAnsiChar(state)); end;

function _fw_brain_state(brain: FwBrain): PAnsiChar; cdecl; external FWLIB name 'fw_brain_state';
function fw_brain_state(brain: FwBrain): UTF8String;
begin Result := _fw_str(_fw_brain_state(brain)); end;

function _fw_brain_previous(brain: FwBrain): PAnsiChar; cdecl; external FWLIB name 'fw_brain_previous';
function fw_brain_previous(brain: FwBrain): UTF8String;
begin Result := _fw_str(_fw_brain_previous(brain)); end;

function _fw_brain_is(brain: FwBrain; state: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_brain_is';
function fw_brain_is(brain: FwBrain; const state: UTF8String): FwBool;
begin Result := _fw_brain_is(brain, PAnsiChar(state)); end;

procedure _fw_senses_set_walls(senses: FwSenses; grid: FwGrid; opaque: PAnsiChar); cdecl; external FWLIB name 'fw_senses_set_walls';
procedure fw_senses_set_walls(senses: FwSenses; grid: FwGrid; const opaque: UTF8String);
begin _fw_senses_set_walls(senses, grid, PAnsiChar(opaque)); end;

function _fw_lang_load(path: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_lang_load';
function fw_lang_load(const path: UTF8String): FwBool;
begin Result := _fw_lang_load(PAnsiChar(path)); end;

function _fw_lang_set(code: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_lang_set';
function fw_lang_set(const code: UTF8String): FwBool;
begin Result := _fw_lang_set(PAnsiChar(code)); end;

function _fw_lang_current(): PAnsiChar; cdecl; external FWLIB name 'fw_lang_current';
function fw_lang_current(): UTF8String;
begin Result := _fw_str(_fw_lang_current()); end;

procedure _fw_lang_set_fallback(code: PAnsiChar); cdecl; external FWLIB name 'fw_lang_set_fallback';
procedure fw_lang_set_fallback(const code: UTF8String);
begin _fw_lang_set_fallback(PAnsiChar(code)); end;

function _fw_lang_code(index: LongInt): PAnsiChar; cdecl; external FWLIB name 'fw_lang_code';
function fw_lang_code(index: LongInt): UTF8String;
begin Result := _fw_str(_fw_lang_code(index)); end;

function _fw_lang_name(index: LongInt): PAnsiChar; cdecl; external FWLIB name 'fw_lang_name';
function fw_lang_name(index: LongInt): UTF8String;
begin Result := _fw_str(_fw_lang_name(index)); end;

function _fw_lang_system(): PAnsiChar; cdecl; external FWLIB name 'fw_lang_system';
function fw_lang_system(): UTF8String;
begin Result := _fw_str(_fw_lang_system()); end;

function _fw_tr(key: PAnsiChar): PAnsiChar; cdecl; external FWLIB name 'fw_tr';
function fw_tr(const key: UTF8String): UTF8String;
begin Result := _fw_str(_fw_tr(PAnsiChar(key))); end;

function _fw_tr_count(key: PAnsiChar; n: LongInt): PAnsiChar; cdecl; external FWLIB name 'fw_tr_count';
function fw_tr_count(const key: UTF8String; n: LongInt): UTF8String;
begin Result := _fw_str(_fw_tr_count(PAnsiChar(key), n)); end;

function _fw_tr_vars(key: PAnsiChar; vars: FwData): PAnsiChar; cdecl; external FWLIB name 'fw_tr_vars';
function fw_tr_vars(const key: UTF8String; vars: FwData): UTF8String;
begin Result := _fw_str(_fw_tr_vars(PAnsiChar(key), vars)); end;

function _fw_tr_has(key: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_tr_has';
function fw_tr_has(const key: UTF8String): FwBool;
begin Result := _fw_tr_has(PAnsiChar(key)); end;

function _fw_utf8_length(text: PAnsiChar): LongInt; cdecl; external FWLIB name 'fw_utf8_length';
function fw_utf8_length(const text: UTF8String): LongInt;
begin Result := _fw_utf8_length(PAnsiChar(text)); end;

procedure _fw_savegame_set_folder(folder: PAnsiChar); cdecl; external FWLIB name 'fw_savegame_set_folder';
procedure fw_savegame_set_folder(const folder: UTF8String);
begin _fw_savegame_set_folder(PAnsiChar(folder)); end;

function _fw_savegame_write(slot: LongInt; data: FwData; label_: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_savegame_write';
function fw_savegame_write(slot: LongInt; data: FwData; const label_: UTF8String): FwBool;
begin Result := _fw_savegame_write(slot, data, PAnsiChar(label_)); end;

function _fw_savegame_label(slot: LongInt): PAnsiChar; cdecl; external FWLIB name 'fw_savegame_label';
function fw_savegame_label(slot: LongInt): UTF8String;
begin Result := _fw_str(_fw_savegame_label(slot)); end;

function _fw_savegame_date(slot: LongInt): PAnsiChar; cdecl; external FWLIB name 'fw_savegame_date';
function fw_savegame_date(slot: LongInt): UTF8String;
begin Result := _fw_str(_fw_savegame_date(slot)); end;

function _fw_format_time(seconds: Single): PAnsiChar; cdecl; external FWLIB name 'fw_format_time';
function fw_format_time(seconds: Single): UTF8String;
begin Result := _fw_str(_fw_format_time(seconds)); end;

function _fw_hotreload_last(): PAnsiChar; cdecl; external FWLIB name 'fw_hotreload_last';
function fw_hotreload_last(): UTF8String;
begin Result := _fw_str(_fw_hotreload_last()); end;

function _fw_watch_file(path: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_watch_file';
function fw_watch_file(const path: UTF8String): FwBool;
begin Result := _fw_watch_file(PAnsiChar(path)); end;

function _fw_watch_changed(path: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_watch_changed';
function fw_watch_changed(const path: UTF8String): FwBool;
begin Result := _fw_watch_changed(PAnsiChar(path)); end;

procedure _fw_watch_forget(path: PAnsiChar); cdecl; external FWLIB name 'fw_watch_forget';
procedure fw_watch_forget(const path: UTF8String);
begin _fw_watch_forget(PAnsiChar(path)); end;

function _fw_pack_mount(pack_path: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_pack_mount';
function fw_pack_mount(const pack_path: UTF8String): FwBool;
begin Result := _fw_pack_mount(PAnsiChar(pack_path)); end;

procedure _fw_pack_unmount(pack_path: PAnsiChar); cdecl; external FWLIB name 'fw_pack_unmount';
procedure fw_pack_unmount(const pack_path: UTF8String);
begin _fw_pack_unmount(PAnsiChar(pack_path)); end;

function _fw_pack_has(path: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_pack_has';
function fw_pack_has(const path: UTF8String): FwBool;
begin Result := _fw_pack_has(PAnsiChar(path)); end;

function _fw_pack_mount_priority(pack_path: PAnsiChar; priority: LongInt): FwBool; cdecl; external FWLIB name 'fw_pack_mount_priority';
function fw_pack_mount_priority(const pack_path: UTF8String; priority: LongInt): FwBool;
begin Result := _fw_pack_mount_priority(PAnsiChar(pack_path), priority); end;

function _fw_pack_mount_folder(folder: PAnsiChar; priority: LongInt): FwBool; cdecl; external FWLIB name 'fw_pack_mount_folder';
function fw_pack_mount_folder(const folder: UTF8String; priority: LongInt): FwBool;
begin Result := _fw_pack_mount_folder(PAnsiChar(folder), priority); end;

function _fw_pack_source(path: PAnsiChar): PAnsiChar; cdecl; external FWLIB name 'fw_pack_source';
function fw_pack_source(const path: UTF8String): UTF8String;
begin Result := _fw_str(_fw_pack_source(PAnsiChar(path))); end;

function _fw_pack_list(prefix: PAnsiChar): LongInt; cdecl; external FWLIB name 'fw_pack_list';
function fw_pack_list(const prefix: UTF8String): LongInt;
begin Result := _fw_pack_list(PAnsiChar(prefix)); end;

function _fw_pack_list_name(index: LongInt): PAnsiChar; cdecl; external FWLIB name 'fw_pack_list_name';
function fw_pack_list_name(index: LongInt): UTF8String;
begin Result := _fw_str(_fw_pack_list_name(index)); end;

function _fw_pack_build(folder: PAnsiChar; pack_path: PAnsiChar): LongInt; cdecl; external FWLIB name 'fw_pack_build';
function fw_pack_build(const folder: UTF8String; const pack_path: UTF8String): LongInt;
begin Result := _fw_pack_build(PAnsiChar(folder), PAnsiChar(pack_path)); end;

function _fw_pack_build_mod(folder: PAnsiChar; pack_path: PAnsiChar): LongInt; cdecl; external FWLIB name 'fw_pack_build_mod';
function fw_pack_build_mod(const folder: UTF8String; const pack_path: UTF8String): LongInt;
begin Result := _fw_pack_build_mod(PAnsiChar(folder), PAnsiChar(pack_path)); end;

function _fw_cutscene_create(script: PAnsiChar): FwCutscene; cdecl; external FWLIB name 'fw_cutscene_create';
function fw_cutscene_create(const script: UTF8String): FwCutscene;
begin Result := _fw_cutscene_create(PAnsiChar(script)); end;

function _fw_cutscene_load(path: PAnsiChar): FwCutscene; cdecl; external FWLIB name 'fw_cutscene_load';
function fw_cutscene_load(const path: UTF8String): FwCutscene;
begin Result := _fw_cutscene_load(PAnsiChar(path)); end;

procedure _fw_cutscene_signal(cutscene: FwCutscene; name: PAnsiChar); cdecl; external FWLIB name 'fw_cutscene_signal';
procedure fw_cutscene_signal(cutscene: FwCutscene; const name: UTF8String);
begin _fw_cutscene_signal(cutscene, PAnsiChar(name)); end;

function _fw_cutscene_event(cutscene: FwCutscene): PAnsiChar; cdecl; external FWLIB name 'fw_cutscene_event';
function fw_cutscene_event(cutscene: FwCutscene): UTF8String;
begin Result := _fw_str(_fw_cutscene_event(cutscene)); end;

function _fw_cutscene_text(cutscene: FwCutscene): PAnsiChar; cdecl; external FWLIB name 'fw_cutscene_text';
function fw_cutscene_text(cutscene: FwCutscene): UTF8String;
begin Result := _fw_str(_fw_cutscene_text(cutscene)); end;

function _fw_shader_load(path: PAnsiChar): FwShader; cdecl; external FWLIB name 'fw_shader_load';
function fw_shader_load(const path: UTF8String): FwShader;
begin Result := _fw_shader_load(PAnsiChar(path)); end;

procedure _fw_loader_add(kind: LongInt; path: PAnsiChar); cdecl; external FWLIB name 'fw_loader_add';
procedure fw_loader_add(kind: LongInt; const path: UTF8String);
begin _fw_loader_add(kind, PAnsiChar(path)); end;

procedure _fw_loader_add_font(path: PAnsiChar; size_px: Single); cdecl; external FWLIB name 'fw_loader_add_font';
procedure fw_loader_add_font(const path: UTF8String; size_px: Single);
begin _fw_loader_add_font(PAnsiChar(path), size_px); end;

procedure _fw_loader_add_step(name: PAnsiChar); cdecl; external FWLIB name 'fw_loader_add_step';
procedure fw_loader_add_step(const name: UTF8String);
begin _fw_loader_add_step(PAnsiChar(name)); end;

function _fw_loader_current(): PAnsiChar; cdecl; external FWLIB name 'fw_loader_current';
function fw_loader_current(): UTF8String;
begin Result := _fw_str(_fw_loader_current()); end;

function _fw_loader_failed_path(index: LongInt): PAnsiChar; cdecl; external FWLIB name 'fw_loader_failed_path';
function fw_loader_failed_path(index: LongInt): UTF8String;
begin Result := _fw_str(_fw_loader_failed_path(index)); end;

function _fw_loader_step_pending(name: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_loader_step_pending';
function fw_loader_step_pending(const name: UTF8String): FwBool;
begin Result := _fw_loader_step_pending(PAnsiChar(name)); end;

function _fw_loader_texture(path: PAnsiChar): FwTexture; cdecl; external FWLIB name 'fw_loader_texture';
function fw_loader_texture(const path: UTF8String): FwTexture;
begin Result := _fw_loader_texture(PAnsiChar(path)); end;

function _fw_loader_sound(path: PAnsiChar): FwSound; cdecl; external FWLIB name 'fw_loader_sound';
function fw_loader_sound(const path: UTF8String): FwSound;
begin Result := _fw_loader_sound(PAnsiChar(path)); end;

function _fw_loader_music(path: PAnsiChar): FwMusic; cdecl; external FWLIB name 'fw_loader_music';
function fw_loader_music(const path: UTF8String): FwMusic;
begin Result := _fw_loader_music(PAnsiChar(path)); end;

function _fw_loader_data(path: PAnsiChar): FwData; cdecl; external FWLIB name 'fw_loader_data';
function fw_loader_data(const path: UTF8String): FwData;
begin Result := _fw_loader_data(PAnsiChar(path)); end;

function _fw_loader_font(path: PAnsiChar; size_px: Single): FwFont; cdecl; external FWLIB name 'fw_loader_font';
function fw_loader_font(const path: UTF8String; size_px: Single): FwFont;
begin Result := _fw_loader_font(PAnsiChar(path), size_px); end;

procedure _fw_loader_draw(font: FwFont; title: PAnsiChar); cdecl; external FWLIB name 'fw_loader_draw';
procedure fw_loader_draw(font: FwFont; const title: UTF8String);
begin _fw_loader_draw(font, PAnsiChar(title)); end;

procedure _fw_options_set(name: PAnsiChar; value: Single); cdecl; external FWLIB name 'fw_options_set';
procedure fw_options_set(const name: UTF8String; value: Single);
begin _fw_options_set(PAnsiChar(name), value); end;

function _fw_options_get(name: PAnsiChar): Single; cdecl; external FWLIB name 'fw_options_get';
function fw_options_get(const name: UTF8String): Single;
begin Result := _fw_options_get(PAnsiChar(name)); end;

procedure _fw_options_set_text(name: PAnsiChar; value: PAnsiChar); cdecl; external FWLIB name 'fw_options_set_text';
procedure fw_options_set_text(const name: UTF8String; const value: UTF8String);
begin _fw_options_set_text(PAnsiChar(name), PAnsiChar(value)); end;

function _fw_options_get_text(name: PAnsiChar): PAnsiChar; cdecl; external FWLIB name 'fw_options_get_text';
function fw_options_get_text(const name: UTF8String): UTF8String;
begin Result := _fw_str(_fw_options_get_text(PAnsiChar(name))); end;

procedure _fw_options_add_action(action: PAnsiChar; label_: PAnsiChar); cdecl; external FWLIB name 'fw_options_add_action';
procedure fw_options_add_action(const action: UTF8String; const label_: UTF8String);
begin _fw_options_add_action(PAnsiChar(action), PAnsiChar(label_)); end;

function _fw_options_menu(title: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_options_menu';
function fw_options_menu(const title: UTF8String): FwBool;
begin Result := _fw_options_menu(PAnsiChar(title)); end;

procedure _fw_counter_add(name: PAnsiChar; amount: Double); cdecl; external FWLIB name 'fw_counter_add';
procedure fw_counter_add(const name: UTF8String; amount: Double);
begin _fw_counter_add(PAnsiChar(name), amount); end;

procedure _fw_counter_set(name: PAnsiChar; value: Double); cdecl; external FWLIB name 'fw_counter_set';
procedure fw_counter_set(const name: UTF8String; value: Double);
begin _fw_counter_set(PAnsiChar(name), value); end;

procedure _fw_counter_max(name: PAnsiChar; value: Double); cdecl; external FWLIB name 'fw_counter_max';
procedure fw_counter_max(const name: UTF8String; value: Double);
begin _fw_counter_max(PAnsiChar(name), value); end;

procedure _fw_counter_min(name: PAnsiChar; value: Double); cdecl; external FWLIB name 'fw_counter_min';
procedure fw_counter_min(const name: UTF8String; value: Double);
begin _fw_counter_min(PAnsiChar(name), value); end;

function _fw_counter_get(name: PAnsiChar): Double; cdecl; external FWLIB name 'fw_counter_get';
function fw_counter_get(const name: UTF8String): Double;
begin Result := _fw_counter_get(PAnsiChar(name)); end;

function _fw_counter_has(name: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_counter_has';
function fw_counter_has(const name: UTF8String): FwBool;
begin Result := _fw_counter_has(PAnsiChar(name)); end;

procedure _fw_achievement_add(id: PAnsiChar; name: PAnsiChar; description: PAnsiChar; goal: Double; hidden: FwBool); cdecl; external FWLIB name 'fw_achievement_add';
procedure fw_achievement_add(const id: UTF8String; const name: UTF8String; const description: UTF8String; goal: Double; hidden: FwBool);
begin _fw_achievement_add(PAnsiChar(id), PAnsiChar(name), PAnsiChar(description), goal, hidden); end;

procedure _fw_achievement_bind_counter(id: PAnsiChar; counter: PAnsiChar); cdecl; external FWLIB name 'fw_achievement_bind_counter';
procedure fw_achievement_bind_counter(const id: UTF8String; const counter: UTF8String);
begin _fw_achievement_bind_counter(PAnsiChar(id), PAnsiChar(counter)); end;

function _fw_achievement_unlock(id: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_achievement_unlock';
function fw_achievement_unlock(const id: UTF8String): FwBool;
begin Result := _fw_achievement_unlock(PAnsiChar(id)); end;

function _fw_achievement_unlocked(id: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_achievement_unlocked';
function fw_achievement_unlocked(const id: UTF8String): FwBool;
begin Result := _fw_achievement_unlocked(PAnsiChar(id)); end;

function _fw_achievement_progress(id: PAnsiChar): Single; cdecl; external FWLIB name 'fw_achievement_progress';
function fw_achievement_progress(const id: UTF8String): Single;
begin Result := _fw_achievement_progress(PAnsiChar(id)); end;

function _fw_achievement_id(index: LongInt): PAnsiChar; cdecl; external FWLIB name 'fw_achievement_id';
function fw_achievement_id(index: LongInt): UTF8String;
begin Result := _fw_str(_fw_achievement_id(index)); end;

function _fw_achievement_name(id: PAnsiChar): PAnsiChar; cdecl; external FWLIB name 'fw_achievement_name';
function fw_achievement_name(const id: UTF8String): UTF8String;
begin Result := _fw_str(_fw_achievement_name(PAnsiChar(id))); end;

function _fw_achievement_description(id: PAnsiChar): PAnsiChar; cdecl; external FWLIB name 'fw_achievement_description';
function fw_achievement_description(const id: UTF8String): UTF8String;
begin Result := _fw_str(_fw_achievement_description(PAnsiChar(id))); end;

function _fw_achievement_just_unlocked(): PAnsiChar; cdecl; external FWLIB name 'fw_achievement_just_unlocked';
function fw_achievement_just_unlocked(): UTF8String;
begin Result := _fw_str(_fw_achievement_just_unlocked()); end;

function _fw_achievement_menu(title: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_achievement_menu';
function fw_achievement_menu(const title: UTF8String): FwBool;
begin Result := _fw_achievement_menu(PAnsiChar(title)); end;

function _fw_atlas_add(path: PAnsiChar): FwTexture; cdecl; external FWLIB name 'fw_atlas_add';
function fw_atlas_add(const path: UTF8String): FwTexture;
begin Result := _fw_atlas_add(PAnsiChar(path)); end;

procedure _fw_chunks_set_files(chunks: FwChunks; pattern: PAnsiChar); cdecl; external FWLIB name 'fw_chunks_set_files';
procedure fw_chunks_set_files(chunks: FwChunks; const pattern: UTF8String);
begin _fw_chunks_set_files(chunks, PAnsiChar(pattern)); end;

procedure _fw_lockstep_send(command: PAnsiChar); cdecl; external FWLIB name 'fw_lockstep_send';
procedure fw_lockstep_send(const command: UTF8String);
begin _fw_lockstep_send(PAnsiChar(command)); end;

function _fw_lockstep_command_text(index: LongInt): PAnsiChar; cdecl; external FWLIB name 'fw_lockstep_command_text';
function fw_lockstep_command_text(index: LongInt): UTF8String;
begin Result := _fw_str(_fw_lockstep_command_text(index)); end;

function _fw_editor_open(grid: FwGrid; path: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_editor_open';
function fw_editor_open(grid: FwGrid; const path: UTF8String): FwBool;
begin Result := _fw_editor_open(grid, PAnsiChar(path)); end;

procedure _fw_editor_add_brush(value: LongInt; name: PAnsiChar); cdecl; external FWLIB name 'fw_editor_add_brush';
procedure fw_editor_add_brush(value: LongInt; const name: UTF8String);
begin _fw_editor_add_brush(value, PAnsiChar(name)); end;

function _fw_skeleton_load_dragonbones(ske_path: PAnsiChar; atlas_path: PAnsiChar): FwSkeleton; cdecl; external FWLIB name 'fw_skeleton_load_dragonbones';
function fw_skeleton_load_dragonbones(const ske_path: UTF8String; const atlas_path: UTF8String): FwSkeleton;
begin Result := _fw_skeleton_load_dragonbones(PAnsiChar(ske_path), PAnsiChar(atlas_path)); end;

function _fw_skeleton_add_bone(skeleton: FwSkeleton; name: PAnsiChar; parent: PAnsiChar; x: Single; y: Single; rotation: Single; length: Single): LongInt; cdecl; external FWLIB name 'fw_skeleton_add_bone';
function fw_skeleton_add_bone(skeleton: FwSkeleton; const name: UTF8String; const parent: UTF8String; x: Single; y: Single; rotation: Single; length: Single): LongInt;
begin Result := _fw_skeleton_add_bone(skeleton, PAnsiChar(name), PAnsiChar(parent), x, y, rotation, length); end;

function _fw_skeleton_add_part(skeleton: FwSkeleton; name: PAnsiChar; bone: PAnsiChar; texture: FwTexture; src_x: Single; src_y: Single; src_w: Single; src_h: Single; x: Single; y: Single; rotation: Single): LongInt; cdecl; external FWLIB name 'fw_skeleton_add_part';
function fw_skeleton_add_part(skeleton: FwSkeleton; const name: UTF8String; const bone: UTF8String; texture: FwTexture; src_x: Single; src_y: Single; src_w: Single; src_h: Single; x: Single; y: Single; rotation: Single): LongInt;
begin Result := _fw_skeleton_add_part(skeleton, PAnsiChar(name), PAnsiChar(bone), texture, src_x, src_y, src_w, src_h, x, y, rotation); end;

function _fw_skeleton_add_display(skeleton: FwSkeleton; part: PAnsiChar; texture: FwTexture; src_x: Single; src_y: Single; src_w: Single; src_h: Single; x: Single; y: Single; rotation: Single): LongInt; cdecl; external FWLIB name 'fw_skeleton_add_display';
function fw_skeleton_add_display(skeleton: FwSkeleton; const part: UTF8String; texture: FwTexture; src_x: Single; src_y: Single; src_w: Single; src_h: Single; x: Single; y: Single; rotation: Single): LongInt;
begin Result := _fw_skeleton_add_display(skeleton, PAnsiChar(part), texture, src_x, src_y, src_w, src_h, x, y, rotation); end;

procedure _fw_skeleton_key_move(skeleton: FwSkeleton; animation: PAnsiChar; bone: PAnsiChar; time: Single; x: Single; y: Single); cdecl; external FWLIB name 'fw_skeleton_key_move';
procedure fw_skeleton_key_move(skeleton: FwSkeleton; const animation: UTF8String; const bone: UTF8String; time: Single; x: Single; y: Single);
begin _fw_skeleton_key_move(skeleton, PAnsiChar(animation), PAnsiChar(bone), time, x, y); end;

procedure _fw_skeleton_key_turn(skeleton: FwSkeleton; animation: PAnsiChar; bone: PAnsiChar; time: Single; degrees: Single); cdecl; external FWLIB name 'fw_skeleton_key_turn';
procedure fw_skeleton_key_turn(skeleton: FwSkeleton; const animation: UTF8String; const bone: UTF8String; time: Single; degrees: Single);
begin _fw_skeleton_key_turn(skeleton, PAnsiChar(animation), PAnsiChar(bone), time, degrees); end;

procedure _fw_skeleton_key_scale(skeleton: FwSkeleton; animation: PAnsiChar; bone: PAnsiChar; time: Single; scale_x: Single; scale_y: Single); cdecl; external FWLIB name 'fw_skeleton_key_scale';
procedure fw_skeleton_key_scale(skeleton: FwSkeleton; const animation: UTF8String; const bone: UTF8String; time: Single; scale_x: Single; scale_y: Single);
begin _fw_skeleton_key_scale(skeleton, PAnsiChar(animation), PAnsiChar(bone), time, scale_x, scale_y); end;

procedure _fw_skeleton_key_display(skeleton: FwSkeleton; animation: PAnsiChar; part: PAnsiChar; time: Single; display: LongInt); cdecl; external FWLIB name 'fw_skeleton_key_display';
procedure fw_skeleton_key_display(skeleton: FwSkeleton; const animation: UTF8String; const part: UTF8String; time: Single; display: LongInt);
begin _fw_skeleton_key_display(skeleton, PAnsiChar(animation), PAnsiChar(part), time, display); end;

procedure _fw_skeleton_add_event(skeleton: FwSkeleton; animation: PAnsiChar; time: Single; name: PAnsiChar); cdecl; external FWLIB name 'fw_skeleton_add_event';
procedure fw_skeleton_add_event(skeleton: FwSkeleton; const animation: UTF8String; time: Single; const name: UTF8String);
begin _fw_skeleton_add_event(skeleton, PAnsiChar(animation), time, PAnsiChar(name)); end;

procedure _fw_skeleton_set_length(skeleton: FwSkeleton; animation: PAnsiChar; seconds: Single); cdecl; external FWLIB name 'fw_skeleton_set_length';
procedure fw_skeleton_set_length(skeleton: FwSkeleton; const animation: UTF8String; seconds: Single);
begin _fw_skeleton_set_length(skeleton, PAnsiChar(animation), seconds); end;

procedure _fw_skeleton_play(skeleton: FwSkeleton; animation: PAnsiChar; loop: FwBool); cdecl; external FWLIB name 'fw_skeleton_play';
procedure fw_skeleton_play(skeleton: FwSkeleton; const animation: UTF8String; loop: FwBool);
begin _fw_skeleton_play(skeleton, PAnsiChar(animation), loop); end;

function _fw_skeleton_animation(skeleton: FwSkeleton): PAnsiChar; cdecl; external FWLIB name 'fw_skeleton_animation';
function fw_skeleton_animation(skeleton: FwSkeleton): UTF8String;
begin Result := _fw_str(_fw_skeleton_animation(skeleton)); end;

function _fw_skeleton_poll_event(skeleton: FwSkeleton): PAnsiChar; cdecl; external FWLIB name 'fw_skeleton_poll_event';
function fw_skeleton_poll_event(skeleton: FwSkeleton): UTF8String;
begin Result := _fw_str(_fw_skeleton_poll_event(skeleton)); end;

function _fw_skeleton_animation_name(skeleton: FwSkeleton; index: LongInt): PAnsiChar; cdecl; external FWLIB name 'fw_skeleton_animation_name';
function fw_skeleton_animation_name(skeleton: FwSkeleton; index: LongInt): UTF8String;
begin Result := _fw_str(_fw_skeleton_animation_name(skeleton, index)); end;

function _fw_skeleton_animation_length(skeleton: FwSkeleton; animation: PAnsiChar): Single; cdecl; external FWLIB name 'fw_skeleton_animation_length';
function fw_skeleton_animation_length(skeleton: FwSkeleton; const animation: UTF8String): Single;
begin Result := _fw_skeleton_animation_length(skeleton, PAnsiChar(animation)); end;

procedure _fw_skeleton_bone_offset(skeleton: FwSkeleton; bone: PAnsiChar; x: Single; y: Single; rotation: Single); cdecl; external FWLIB name 'fw_skeleton_bone_offset';
procedure fw_skeleton_bone_offset(skeleton: FwSkeleton; const bone: UTF8String; x: Single; y: Single; rotation: Single);
begin _fw_skeleton_bone_offset(skeleton, PAnsiChar(bone), x, y, rotation); end;

procedure _fw_skeleton_set_display(skeleton: FwSkeleton; part: PAnsiChar; display: LongInt); cdecl; external FWLIB name 'fw_skeleton_set_display';
procedure fw_skeleton_set_display(skeleton: FwSkeleton; const part: UTF8String; display: LongInt);
begin _fw_skeleton_set_display(skeleton, PAnsiChar(part), display); end;

function _fw_skeleton_bone_x(skeleton: FwSkeleton; bone: PAnsiChar; along: Single): Single; cdecl; external FWLIB name 'fw_skeleton_bone_x';
function fw_skeleton_bone_x(skeleton: FwSkeleton; const bone: UTF8String; along: Single): Single;
begin Result := _fw_skeleton_bone_x(skeleton, PAnsiChar(bone), along); end;

function _fw_skeleton_bone_y(skeleton: FwSkeleton; bone: PAnsiChar; along: Single): Single; cdecl; external FWLIB name 'fw_skeleton_bone_y';
function fw_skeleton_bone_y(skeleton: FwSkeleton; const bone: UTF8String; along: Single): Single;
begin Result := _fw_skeleton_bone_y(skeleton, PAnsiChar(bone), along); end;

function _fw_skeleton_bone_rotation(skeleton: FwSkeleton; bone: PAnsiChar): Single; cdecl; external FWLIB name 'fw_skeleton_bone_rotation';
function fw_skeleton_bone_rotation(skeleton: FwSkeleton; const bone: UTF8String): Single;
begin Result := _fw_skeleton_bone_rotation(skeleton, PAnsiChar(bone)); end;

function _fw_video_load(path: PAnsiChar): FwVideo; cdecl; external FWLIB name 'fw_video_load';
function fw_video_load(const path: UTF8String): FwVideo;
begin Result := _fw_video_load(PAnsiChar(path)); end;

function _fw_mods_scan(folder: PAnsiChar): LongInt; cdecl; external FWLIB name 'fw_mods_scan';
function fw_mods_scan(const folder: UTF8String): LongInt;
begin Result := _fw_mods_scan(PAnsiChar(folder)); end;

function _fw_mod_id(index: LongInt): PAnsiChar; cdecl; external FWLIB name 'fw_mod_id';
function fw_mod_id(index: LongInt): UTF8String;
begin Result := _fw_str(_fw_mod_id(index)); end;

function _fw_mod_title(index: LongInt): PAnsiChar; cdecl; external FWLIB name 'fw_mod_title';
function fw_mod_title(index: LongInt): UTF8String;
begin Result := _fw_str(_fw_mod_title(index)); end;

function _fw_mod_info(index: LongInt; key: PAnsiChar): PAnsiChar; cdecl; external FWLIB name 'fw_mod_info';
function fw_mod_info(index: LongInt; const key: UTF8String): UTF8String;
begin Result := _fw_str(_fw_mod_info(index, PAnsiChar(key))); end;

function _fw_mod_find(id: PAnsiChar): LongInt; cdecl; external FWLIB name 'fw_mod_find';
function fw_mod_find(const id: UTF8String): LongInt;
begin Result := _fw_mod_find(PAnsiChar(id)); end;

function _fw_mods_save_order(path: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_mods_save_order';
function fw_mods_save_order(const path: UTF8String): FwBool;
begin Result := _fw_mods_save_order(PAnsiChar(path)); end;

function _fw_mods_load_order(path: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_mods_load_order';
function fw_mods_load_order(const path: UTF8String): FwBool;
begin Result := _fw_mods_load_order(PAnsiChar(path)); end;

function _fw_snapshot_save(png_path: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_snapshot_save';
function fw_snapshot_save(const png_path: UTF8String): FwBool;
begin Result := _fw_snapshot_save(PAnsiChar(png_path)); end;

function _fw_snapshot_compare(reference_path: PAnsiChar; tolerance: LongInt; diff_path: PAnsiChar): LongInt; cdecl; external FWLIB name 'fw_snapshot_compare';
function fw_snapshot_compare(const reference_path: UTF8String; tolerance: LongInt; const diff_path: UTF8String): LongInt;
begin Result := _fw_snapshot_compare(PAnsiChar(reference_path), tolerance, PAnsiChar(diff_path)); end;

function _fw_rigid_polygon(x: Single; y: Single; points: PAnsiChar; density: Single): FwRigid; cdecl; external FWLIB name 'fw_rigid_polygon';
function fw_rigid_polygon(x: Single; y: Single; const points: UTF8String; density: Single): FwRigid;
begin Result := _fw_rigid_polygon(x, y, PAnsiChar(points), density); end;

function _fw_link_host(port: LongInt; max_peers: LongInt; name: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_link_host';
function fw_link_host(port: LongInt; max_peers: LongInt; const name: UTF8String): FwBool;
begin Result := _fw_link_host(port, max_peers, PAnsiChar(name)); end;

function _fw_link_connect(host: PAnsiChar; port: LongInt): FwBool; cdecl; external FWLIB name 'fw_link_connect';
function fw_link_connect(const host: UTF8String; port: LongInt): FwBool;
begin Result := _fw_link_connect(PAnsiChar(host), port); end;

function _fw_link_event_text(): PAnsiChar; cdecl; external FWLIB name 'fw_link_event_text';
function fw_link_event_text(): UTF8String;
begin Result := _fw_str(_fw_link_event_text()); end;

function _fw_link_event_address(): PAnsiChar; cdecl; external FWLIB name 'fw_link_event_address';
function fw_link_event_address(): UTF8String;
begin Result := _fw_str(_fw_link_event_address()); end;

function _fw_link_send(peer: LongInt; text: PAnsiChar; mode: LongInt): FwBool; cdecl; external FWLIB name 'fw_link_send';
function fw_link_send(peer: LongInt; const text: UTF8String; mode: LongInt): FwBool;
begin Result := _fw_link_send(peer, PAnsiChar(text), mode); end;

procedure _fw_link_broadcast(text: PAnsiChar; mode: LongInt); cdecl; external FWLIB name 'fw_link_broadcast';
procedure fw_link_broadcast(const text: UTF8String; mode: LongInt);
begin _fw_link_broadcast(PAnsiChar(text), mode); end;

procedure _fw_lobby_set_name(name: PAnsiChar); cdecl; external FWLIB name 'fw_lobby_set_name';
procedure fw_lobby_set_name(const name: UTF8String);
begin _fw_lobby_set_name(PAnsiChar(name)); end;

function _fw_lobby_name(peer: LongInt): PAnsiChar; cdecl; external FWLIB name 'fw_lobby_name';
function fw_lobby_name(peer: LongInt): UTF8String;
begin Result := _fw_str(_fw_lobby_name(peer)); end;

procedure _fw_lobby_start(text: PAnsiChar); cdecl; external FWLIB name 'fw_lobby_start';
procedure fw_lobby_start(const text: UTF8String);
begin _fw_lobby_start(PAnsiChar(text)); end;

function _fw_lobby_start_text(): PAnsiChar; cdecl; external FWLIB name 'fw_lobby_start_text';
function fw_lobby_start_text(): UTF8String;
begin Result := _fw_str(_fw_lobby_start_text()); end;

function _fw_fx_parse(text: PAnsiChar): LongInt; cdecl; external FWLIB name 'fw_fx_parse';
function fw_fx_parse(const text: UTF8String): LongInt;
begin Result := _fw_fx_parse(PAnsiChar(text)); end;

function _fw_fx_text(value: LongInt; decimals: LongInt): PAnsiChar; cdecl; external FWLIB name 'fw_fx_text';
function fw_fx_text(value: LongInt; decimals: LongInt): UTF8String;
begin Result := _fw_str(_fw_fx_text(value, decimals)); end;

procedure _fw_rich_set_icon(name: PAnsiChar; tex: FwTexture; src_x: Single; src_y: Single; src_w: Single; src_h: Single); cdecl; external FWLIB name 'fw_rich_set_icon';
procedure fw_rich_set_icon(const name: UTF8String; tex: FwTexture; src_x: Single; src_y: Single; src_w: Single; src_h: Single);
begin _fw_rich_set_icon(PAnsiChar(name), tex, src_x, src_y, src_w, src_h); end;

procedure _fw_rich_set_color(name: PAnsiChar; color: FwColor); cdecl; external FWLIB name 'fw_rich_set_color';
procedure fw_rich_set_color(const name: UTF8String; color: FwColor);
begin _fw_rich_set_color(PAnsiChar(name), color); end;

function _fw_rich_draw(font: FwFont; text: PAnsiChar; x: Single; y: Single; max_width: Single; align: LongInt; color: FwColor): LongInt; cdecl; external FWLIB name 'fw_rich_draw';
function fw_rich_draw(font: FwFont; const text: UTF8String; x: Single; y: Single; max_width: Single; align: LongInt; color: FwColor): LongInt;
begin Result := _fw_rich_draw(font, PAnsiChar(text), x, y, max_width, align, color); end;

function _fw_rich_draw_partial(font: FwFont; text: PAnsiChar; x: Single; y: Single; max_width: Single; align: LongInt; color: FwColor; visible: LongInt): LongInt; cdecl; external FWLIB name 'fw_rich_draw_partial';
function fw_rich_draw_partial(font: FwFont; const text: UTF8String; x: Single; y: Single; max_width: Single; align: LongInt; color: FwColor; visible: LongInt): LongInt;
begin Result := _fw_rich_draw_partial(font, PAnsiChar(text), x, y, max_width, align, color, visible); end;

function _fw_rich_width(font: FwFont; text: PAnsiChar; max_width: Single): LongInt; cdecl; external FWLIB name 'fw_rich_width';
function fw_rich_width(font: FwFont; const text: UTF8String; max_width: Single): LongInt;
begin Result := _fw_rich_width(font, PAnsiChar(text), max_width); end;

function _fw_rich_height(font: FwFont; text: PAnsiChar; max_width: Single): LongInt; cdecl; external FWLIB name 'fw_rich_height';
function fw_rich_height(font: FwFont; const text: UTF8String; max_width: Single): LongInt;
begin Result := _fw_rich_height(font, PAnsiChar(text), max_width); end;

function _fw_rich_length(text: PAnsiChar): LongInt; cdecl; external FWLIB name 'fw_rich_length';
function fw_rich_length(const text: UTF8String): LongInt;
begin Result := _fw_rich_length(PAnsiChar(text)); end;

function _fw_rich_plain(text: PAnsiChar): PAnsiChar; cdecl; external FWLIB name 'fw_rich_plain';
function fw_rich_plain(const text: UTF8String): UTF8String;
begin Result := _fw_str(_fw_rich_plain(PAnsiChar(text))); end;

function _fw_rng_pick(rng: FwRng; weights: PAnsiChar): LongInt; cdecl; external FWLIB name 'fw_rng_pick';
function fw_rng_pick(rng: FwRng; const weights: UTF8String): LongInt;
begin Result := _fw_rng_pick(rng, PAnsiChar(weights)); end;

function _fw_seed_text(text: PAnsiChar): LongWord; cdecl; external FWLIB name 'fw_seed_text';
function fw_seed_text(const text: UTF8String): LongWord;
begin Result := _fw_seed_text(PAnsiChar(text)); end;

function _fw_scatter_grid(grid: FwGrid; rng: FwRng; chars: PAnsiChar; min_cells: Single; max_points: LongInt): LongInt; cdecl; external FWLIB name 'fw_scatter_grid';
function fw_scatter_grid(grid: FwGrid; rng: FwRng; const chars: UTF8String; min_cells: Single; max_points: LongInt): LongInt;
begin Result := _fw_scatter_grid(grid, rng, PAnsiChar(chars), min_cells, max_points); end;

procedure _fw_grid_biomes(grid: FwGrid; seed: LongWord; scale: Single; island: Single; table: PAnsiChar); cdecl; external FWLIB name 'fw_grid_biomes';
procedure fw_grid_biomes(grid: FwGrid; seed: LongWord; scale: Single; island: Single; const table: UTF8String);
begin _fw_grid_biomes(grid, seed, scale, island, PAnsiChar(table)); end;

function _fw_names_create(examples: PAnsiChar; order: LongInt): FwNames; cdecl; external FWLIB name 'fw_names_create';
function fw_names_create(const examples: UTF8String; order: LongInt): FwNames;
begin Result := _fw_names_create(PAnsiChar(examples), order); end;

function _fw_names_make(names: FwNames; rng: FwRng; min_len: LongInt; max_len: LongInt): PAnsiChar; cdecl; external FWLIB name 'fw_names_make';
function fw_names_make(names: FwNames; rng: FwRng; min_len: LongInt; max_len: LongInt): UTF8String;
begin Result := _fw_str(_fw_names_make(names, rng, min_len, max_len)); end;

function _fw_path_request(grid: FwGrid; fc: LongInt; fr: LongInt; tc: LongInt; tr: LongInt; walkable: PAnsiChar; diagonal: FwBool): FwJob; cdecl; external FWLIB name 'fw_path_request';
function fw_path_request(grid: FwGrid; fc: LongInt; fr: LongInt; tc: LongInt; tr: LongInt; const walkable: UTF8String; diagonal: FwBool): FwJob;
begin Result := _fw_path_request(grid, fc, fr, tc, tr, PAnsiChar(walkable), diagonal); end;

procedure _fw_subtitle_show(speaker: PAnsiChar; text: PAnsiChar; seconds: Single); cdecl; external FWLIB name 'fw_subtitle_show';
procedure fw_subtitle_show(const speaker: UTF8String; const text: UTF8String; seconds: Single);
begin _fw_subtitle_show(PAnsiChar(speaker), PAnsiChar(text), seconds); end;

procedure _fw_sound_set_caption(sound: FwSound; text: PAnsiChar); cdecl; external FWLIB name 'fw_sound_set_caption';
procedure fw_sound_set_caption(sound: FwSound; const text: UTF8String);
begin _fw_sound_set_caption(sound, PAnsiChar(text)); end;

function _fw_subtitles_line(index: LongInt): PAnsiChar; cdecl; external FWLIB name 'fw_subtitles_line';
function fw_subtitles_line(index: LongInt): UTF8String;
begin Result := _fw_str(_fw_subtitles_line(index)); end;

function _fw_score_add_layer(name: PAnsiChar; path: PAnsiChar): LongInt; cdecl; external FWLIB name 'fw_score_add_layer';
function fw_score_add_layer(const name: UTF8String; const path: UTF8String): LongInt;
begin Result := _fw_score_add_layer(PAnsiChar(name), PAnsiChar(path)); end;

function _fw_score_add_sound(name: PAnsiChar; sound: FwSound): LongInt; cdecl; external FWLIB name 'fw_score_add_sound';
function fw_score_add_sound(const name: UTF8String; sound: FwSound): LongInt;
begin Result := _fw_score_add_sound(PAnsiChar(name), sound); end;

procedure _fw_score_set_layer(name: PAnsiChar; volume: Single; seconds: Single); cdecl; external FWLIB name 'fw_score_set_layer';
procedure fw_score_set_layer(const name: UTF8String; volume: Single; seconds: Single);
begin _fw_score_set_layer(PAnsiChar(name), volume, seconds); end;

procedure _fw_score_set_layer_on_bar(name: PAnsiChar; volume: Single; seconds: Single); cdecl; external FWLIB name 'fw_score_set_layer_on_bar';
procedure fw_score_set_layer_on_bar(const name: UTF8String; volume: Single; seconds: Single);
begin _fw_score_set_layer_on_bar(PAnsiChar(name), volume, seconds); end;

function _fw_score_layer(name: PAnsiChar): Single; cdecl; external FWLIB name 'fw_score_layer';
function fw_score_layer(const name: UTF8String): Single;
begin Result := _fw_score_layer(PAnsiChar(name)); end;

procedure _fw_score_layer_range(name: PAnsiChar; from: Single; to_: Single); cdecl; external FWLIB name 'fw_score_layer_range';
procedure fw_score_layer_range(const name: UTF8String; from: Single; to_: Single);
begin _fw_score_layer_range(PAnsiChar(name), from, to_); end;

function _fw_prompt_label(action: PAnsiChar): PAnsiChar; cdecl; external FWLIB name 'fw_prompt_label';
function fw_prompt_label(const action: UTF8String): UTF8String;
begin Result := _fw_str(_fw_prompt_label(PAnsiChar(action))); end;

function _fw_prompt_draw(action: PAnsiChar; x: Single; y: Single; size: Single): Single; cdecl; external FWLIB name 'fw_prompt_draw';
function fw_prompt_draw(const action: UTF8String; x: Single; y: Single; size: Single): Single;
begin Result := _fw_prompt_draw(PAnsiChar(action), x, y, size); end;

function _fw_prompt_text(text: PAnsiChar; x: Single; y: Single; color: FwColor): Single; cdecl; external FWLIB name 'fw_prompt_text';
function fw_prompt_text(const text: UTF8String; x: Single; y: Single; color: FwColor): Single;
begin Result := _fw_prompt_text(PAnsiChar(text), x, y, color); end;

function _fw_prompt_text_width(text: PAnsiChar): Single; cdecl; external FWLIB name 'fw_prompt_text_width';
function fw_prompt_text_width(const text: UTF8String): Single;
begin Result := _fw_prompt_text_width(PAnsiChar(text)); end;

procedure _fw_speech_say(text: PAnsiChar); cdecl; external FWLIB name 'fw_speech_say';
procedure fw_speech_say(const text: UTF8String);
begin _fw_speech_say(PAnsiChar(text)); end;

procedure _fw_speech_say_now(text: PAnsiChar); cdecl; external FWLIB name 'fw_speech_say_now';
procedure fw_speech_say_now(const text: UTF8String);
begin _fw_speech_say_now(PAnsiChar(text)); end;

function _fw_speech_last(): PAnsiChar; cdecl; external FWLIB name 'fw_speech_last';
function fw_speech_last(): UTF8String;
begin Result := _fw_str(_fw_speech_last()); end;

function _fw_speech_voice_name(index: LongInt): PAnsiChar; cdecl; external FWLIB name 'fw_speech_voice_name';
function fw_speech_voice_name(index: LongInt): UTF8String;
begin Result := _fw_str(_fw_speech_voice_name(index)); end;

function _fw_speech_voice_language(index: LongInt): PAnsiChar; cdecl; external FWLIB name 'fw_speech_voice_language';
function fw_speech_voice_language(index: LongInt): UTF8String;
begin Result := _fw_str(_fw_speech_voice_language(index)); end;

function _fw_speech_set_language(code: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_speech_set_language';
function fw_speech_set_language(const code: UTF8String): FwBool;
begin Result := _fw_speech_set_language(PAnsiChar(code)); end;

procedure _fw_blackbox_set_folder(folder: PAnsiChar); cdecl; external FWLIB name 'fw_blackbox_set_folder';
procedure fw_blackbox_set_folder(const folder: UTF8String);
begin _fw_blackbox_set_folder(PAnsiChar(folder)); end;

function _fw_blackbox_folder(): PAnsiChar; cdecl; external FWLIB name 'fw_blackbox_folder';
function fw_blackbox_folder(): UTF8String;
begin Result := _fw_str(_fw_blackbox_folder()); end;

procedure _fw_blackbox_note(key: PAnsiChar; value: PAnsiChar); cdecl; external FWLIB name 'fw_blackbox_note';
procedure fw_blackbox_note(const key: UTF8String; const value: UTF8String);
begin _fw_blackbox_note(PAnsiChar(key), PAnsiChar(value)); end;

function _fw_blackbox_report(reason: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_blackbox_report';
function fw_blackbox_report(const reason: UTF8String): FwBool;
begin Result := _fw_blackbox_report(PAnsiChar(reason)); end;

function _fw_blackbox_pending_text(): PAnsiChar; cdecl; external FWLIB name 'fw_blackbox_pending_text';
function fw_blackbox_pending_text(): UTF8String;
begin Result := _fw_str(_fw_blackbox_pending_text()); end;

procedure _fw_console_print(text: PAnsiChar); cdecl; external FWLIB name 'fw_console_print';
procedure fw_console_print(const text: UTF8String);
begin _fw_console_print(PAnsiChar(text)); end;

function _fw_console_line(index: LongInt): PAnsiChar; cdecl; external FWLIB name 'fw_console_line';
function fw_console_line(index: LongInt): UTF8String;
begin Result := _fw_str(_fw_console_line(index)); end;

procedure _fw_console_run(line: PAnsiChar); cdecl; external FWLIB name 'fw_console_run';
procedure fw_console_run(const line: UTF8String);
begin _fw_console_run(PAnsiChar(line)); end;

function _fw_console_add_command(name: PAnsiChar; help: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_console_add_command';
function fw_console_add_command(const name: UTF8String; const help: UTF8String): FwBool;
begin Result := _fw_console_add_command(PAnsiChar(name), PAnsiChar(help)); end;

function _fw_console_command(): PAnsiChar; cdecl; external FWLIB name 'fw_console_command';
function fw_console_command(): UTF8String;
begin Result := _fw_str(_fw_console_command()); end;

function _fw_console_arg(index: LongInt): PAnsiChar; cdecl; external FWLIB name 'fw_console_arg';
function fw_console_arg(index: LongInt): UTF8String;
begin Result := _fw_str(_fw_console_arg(index)); end;

function _fw_cvar_add(name: PAnsiChar; value: Single; min: Single; max: Single; help: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_cvar_add';
function fw_cvar_add(const name: UTF8String; value: Single; min: Single; max: Single; const help: UTF8String): FwBool;
begin Result := _fw_cvar_add(PAnsiChar(name), value, min, max, PAnsiChar(help)); end;

function _fw_cvar_add_text(name: PAnsiChar; value: PAnsiChar; help: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_cvar_add_text';
function fw_cvar_add_text(const name: UTF8String; const value: UTF8String; const help: UTF8String): FwBool;
begin Result := _fw_cvar_add_text(PAnsiChar(name), PAnsiChar(value), PAnsiChar(help)); end;

function _fw_cvar_get(name: PAnsiChar): Single; cdecl; external FWLIB name 'fw_cvar_get';
function fw_cvar_get(const name: UTF8String): Single;
begin Result := _fw_cvar_get(PAnsiChar(name)); end;

function _fw_cvar_get_text(name: PAnsiChar): PAnsiChar; cdecl; external FWLIB name 'fw_cvar_get_text';
function fw_cvar_get_text(const name: UTF8String): UTF8String;
begin Result := _fw_str(_fw_cvar_get_text(PAnsiChar(name))); end;

procedure _fw_cvar_set(name: PAnsiChar; value: Single); cdecl; external FWLIB name 'fw_cvar_set';
procedure fw_cvar_set(const name: UTF8String; value: Single);
begin _fw_cvar_set(PAnsiChar(name), value); end;

procedure _fw_cvar_set_text(name: PAnsiChar; value: PAnsiChar); cdecl; external FWLIB name 'fw_cvar_set_text';
procedure fw_cvar_set_text(const name: UTF8String; const value: UTF8String);
begin _fw_cvar_set_text(PAnsiChar(name), PAnsiChar(value)); end;

function _fw_cvar_changed(name: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_cvar_changed';
function fw_cvar_changed(const name: UTF8String): FwBool;
begin Result := _fw_cvar_changed(PAnsiChar(name)); end;

procedure _fw_cvar_reset(name: PAnsiChar); cdecl; external FWLIB name 'fw_cvar_reset';
procedure fw_cvar_reset(const name: UTF8String);
begin _fw_cvar_reset(PAnsiChar(name)); end;

function _fw_cvar_set_file(path: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_cvar_set_file';
function fw_cvar_set_file(const path: UTF8String): FwBool;
begin Result := _fw_cvar_set_file(PAnsiChar(path)); end;

procedure _fw_stance_set_terrain(rules: FwStance; chars: PAnsiChar; stance: LongInt); cdecl; external FWLIB name 'fw_stance_set_terrain';
procedure fw_stance_set_terrain(rules: FwStance; const chars: UTF8String; stance: LongInt);
begin _fw_stance_set_terrain(rules, PAnsiChar(chars), stance); end;

procedure _fw_stance_set_ease(rules: FwStance; chars: PAnsiChar; ease: Single); cdecl; external FWLIB name 'fw_stance_set_ease';
procedure fw_stance_set_ease(rules: FwStance; const chars: UTF8String; ease: Single);
begin _fw_stance_set_ease(rules, PAnsiChar(chars), ease); end;

procedure _fw_stance_set_cover(rules: FwStance; chars: PAnsiChar); cdecl; external FWLIB name 'fw_stance_set_cover';
procedure fw_stance_set_cover(rules: FwStance; const chars: UTF8String);
begin _fw_stance_set_cover(rules, PAnsiChar(chars)); end;

function _fw_matter_load(matter: FwMatter; data: FwData; path: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_matter_load';
function fw_matter_load(matter: FwMatter; data: FwData; const path: UTF8String): FwBool;
begin Result := _fw_matter_load(matter, data, PAnsiChar(path)); end;

procedure _fw_matter_set_property(matter: FwMatter; material: PAnsiChar; property_: PAnsiChar; value: Single); cdecl; external FWLIB name 'fw_matter_set_property';
procedure fw_matter_set_property(matter: FwMatter; const material: UTF8String; const property_: UTF8String; value: Single);
begin _fw_matter_set_property(matter, PAnsiChar(material), PAnsiChar(property_), value); end;

function _fw_matter_property(matter: FwMatter; material: PAnsiChar; property_: PAnsiChar): Single; cdecl; external FWLIB name 'fw_matter_property';
function fw_matter_property(matter: FwMatter; const material: UTF8String; const property_: UTF8String): Single;
begin Result := _fw_matter_property(matter, PAnsiChar(material), PAnsiChar(property_)); end;

procedure _fw_matter_add_rule(matter: FwMatter; cause: PAnsiChar; state: PAnsiChar; rate: Single; by_property: PAnsiChar); cdecl; external FWLIB name 'fw_matter_add_rule';
procedure fw_matter_add_rule(matter: FwMatter; const cause: UTF8String; const state: UTF8String; rate: Single; const by_property: UTF8String);
begin _fw_matter_add_rule(matter, PAnsiChar(cause), PAnsiChar(state), rate, PAnsiChar(by_property)); end;

procedure _fw_matter_add_block(matter: FwMatter; blocker: PAnsiChar; state: PAnsiChar); cdecl; external FWLIB name 'fw_matter_add_block';
procedure fw_matter_add_block(matter: FwMatter; const blocker: UTF8String; const state: UTF8String);
begin _fw_matter_add_block(matter, PAnsiChar(blocker), PAnsiChar(state)); end;

procedure _fw_matter_add_change(matter: FwMatter; property_: PAnsiChar; state: PAnsiChar; factor: Single; by_property: PAnsiChar); cdecl; external FWLIB name 'fw_matter_add_change';
procedure fw_matter_add_change(matter: FwMatter; const property_: UTF8String; const state: UTF8String; factor: Single; const by_property: UTF8String);
begin _fw_matter_add_change(matter, PAnsiChar(property_), PAnsiChar(state), factor, PAnsiChar(by_property)); end;

procedure _fw_matter_set_fade(matter: FwMatter; state: PAnsiChar; per_second: Single); cdecl; external FWLIB name 'fw_matter_set_fade';
procedure fw_matter_set_fade(matter: FwMatter; const state: UTF8String; per_second: Single);
begin _fw_matter_set_fade(matter, PAnsiChar(state), per_second); end;

function _fw_matter_thing(matter: FwMatter; material: PAnsiChar): LongInt; cdecl; external FWLIB name 'fw_matter_thing';
function fw_matter_thing(matter: FwMatter; const material: UTF8String): LongInt;
begin Result := _fw_matter_thing(matter, PAnsiChar(material)); end;

function _fw_matter_material(matter: FwMatter; thing: LongInt): PAnsiChar; cdecl; external FWLIB name 'fw_matter_material';
function fw_matter_material(matter: FwMatter; thing: LongInt): UTF8String;
begin Result := _fw_str(_fw_matter_material(matter, thing)); end;

procedure _fw_matter_expose(matter: FwMatter; thing: LongInt; cause: PAnsiChar; intensity: Single); cdecl; external FWLIB name 'fw_matter_expose';
procedure fw_matter_expose(matter: FwMatter; thing: LongInt; const cause: UTF8String; intensity: Single);
begin _fw_matter_expose(matter, thing, PAnsiChar(cause), intensity); end;

procedure _fw_matter_hit(matter: FwMatter; thing: LongInt; cause: PAnsiChar; intensity: Single); cdecl; external FWLIB name 'fw_matter_hit';
procedure fw_matter_hit(matter: FwMatter; thing: LongInt; const cause: UTF8String; intensity: Single);
begin _fw_matter_hit(matter, thing, PAnsiChar(cause), intensity); end;

function _fw_matter_state(matter: FwMatter; thing: LongInt; state: PAnsiChar): Single; cdecl; external FWLIB name 'fw_matter_state';
function fw_matter_state(matter: FwMatter; thing: LongInt; const state: UTF8String): Single;
begin Result := _fw_matter_state(matter, thing, PAnsiChar(state)); end;

procedure _fw_matter_set_state(matter: FwMatter; thing: LongInt; state: PAnsiChar; value: Single); cdecl; external FWLIB name 'fw_matter_set_state';
procedure fw_matter_set_state(matter: FwMatter; thing: LongInt; const state: UTF8String; value: Single);
begin _fw_matter_set_state(matter, thing, PAnsiChar(state), value); end;

function _fw_matter_rose(matter: FwMatter; thing: LongInt; state: PAnsiChar; level: Single): FwBool; cdecl; external FWLIB name 'fw_matter_rose';
function fw_matter_rose(matter: FwMatter; thing: LongInt; const state: UTF8String; level: Single): FwBool;
begin Result := _fw_matter_rose(matter, thing, PAnsiChar(state), level); end;

function _fw_matter_fell(matter: FwMatter; thing: LongInt; state: PAnsiChar; level: Single): FwBool; cdecl; external FWLIB name 'fw_matter_fell';
function fw_matter_fell(matter: FwMatter; thing: LongInt; const state: UTF8String; level: Single): FwBool;
begin Result := _fw_matter_fell(matter, thing, PAnsiChar(state), level); end;

function _fw_matter_value(matter: FwMatter; thing: LongInt; property_: PAnsiChar): Single; cdecl; external FWLIB name 'fw_matter_value';
function fw_matter_value(matter: FwMatter; thing: LongInt; const property_: UTF8String): Single;
begin Result := _fw_matter_value(matter, thing, PAnsiChar(property_)); end;

procedure _fw_matter_expose_all(matter: FwMatter; cause: PAnsiChar; intensity: Single); cdecl; external FWLIB name 'fw_matter_expose_all';
procedure fw_matter_expose_all(matter: FwMatter; const cause: UTF8String; intensity: Single);
begin _fw_matter_expose_all(matter, PAnsiChar(cause), intensity); end;

procedure _fw_matter_add_stat_effect(matter: FwMatter; state: PAnsiChar; stat: PAnsiChar; percent: Single); cdecl; external FWLIB name 'fw_matter_add_stat_effect';
procedure fw_matter_add_stat_effect(matter: FwMatter; const state: UTF8String; const stat: UTF8String; percent: Single);
begin _fw_matter_add_stat_effect(matter, PAnsiChar(state), PAnsiChar(stat), percent); end;

procedure _fw_matter_set_cell(matter: FwMatter; chars: PAnsiChar; material: PAnsiChar); cdecl; external FWLIB name 'fw_matter_set_cell';
procedure fw_matter_set_cell(matter: FwMatter; const chars: UTF8String; const material: UTF8String);
begin _fw_matter_set_cell(matter, PAnsiChar(chars), PAnsiChar(material)); end;

procedure _fw_matter_add_spread(matter: FwMatter; state: PAnsiChar; cause: PAnsiChar; rate: Single); cdecl; external FWLIB name 'fw_matter_add_spread';
procedure fw_matter_add_spread(matter: FwMatter; const state: UTF8String; const cause: UTF8String; rate: Single);
begin _fw_matter_add_spread(matter, PAnsiChar(state), PAnsiChar(cause), rate); end;

procedure _fw_matter_add_transform(matter: FwMatter; material: PAnsiChar; state: PAnsiChar; level: Single; to_: PAnsiChar); cdecl; external FWLIB name 'fw_matter_add_transform';
procedure fw_matter_add_transform(matter: FwMatter; const material: UTF8String; const state: UTF8String; level: Single; const to_: UTF8String);
begin _fw_matter_add_transform(matter, PAnsiChar(material), PAnsiChar(state), level, PAnsiChar(to_)); end;

function _fw_matter_hit_connected(matter: FwMatter; col: LongInt; row: LongInt; cause: PAnsiChar; intensity: Single; property_: PAnsiChar; min_value: Single; keep: Single): LongInt; cdecl; external FWLIB name 'fw_matter_hit_connected';
function fw_matter_hit_connected(matter: FwMatter; col: LongInt; row: LongInt; const cause: UTF8String; intensity: Single; const property_: UTF8String; min_value: Single; keep: Single): LongInt;
begin Result := _fw_matter_hit_connected(matter, col, row, PAnsiChar(cause), intensity, PAnsiChar(property_), min_value, keep); end;

function _fw_shop_to_data(shop: FwShop; data: FwData; path: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_shop_to_data';
function fw_shop_to_data(shop: FwShop; data: FwData; const path: UTF8String): FwBool;
begin Result := _fw_shop_to_data(shop, data, PAnsiChar(path)); end;

function _fw_shop_from_data(shop: FwShop; data: FwData; path: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_shop_from_data';
function fw_shop_from_data(shop: FwShop; data: FwData; const path: UTF8String): FwBool;
begin Result := _fw_shop_from_data(shop, data, PAnsiChar(path)); end;

function _fw_net_connect(host: PAnsiChar; port: LongInt): FwBool; cdecl; external FWLIB name 'fw_net_connect';
function fw_net_connect(const host: UTF8String; port: LongInt): FwBool;
begin Result := _fw_net_connect(PAnsiChar(host), port); end;

function _fw_net_event_text(): PAnsiChar; cdecl; external FWLIB name 'fw_net_event_text';
function fw_net_event_text(): UTF8String;
begin Result := _fw_str(_fw_net_event_text()); end;

function _fw_net_send(peer: LongInt; text: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_net_send';
function fw_net_send(peer: LongInt; const text: UTF8String): FwBool;
begin Result := _fw_net_send(peer, PAnsiChar(text)); end;

procedure _fw_net_broadcast(text: PAnsiChar); cdecl; external FWLIB name 'fw_net_broadcast';
procedure fw_net_broadcast(const text: UTF8String);
begin _fw_net_broadcast(PAnsiChar(text)); end;

function _fw_script_load(path: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_script_load';
function fw_script_load(const path: UTF8String): FwBool;
begin Result := _fw_script_load(PAnsiChar(path)); end;

function _fw_script_run(code: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_script_run';
function fw_script_run(const code: UTF8String): FwBool;
begin Result := _fw_script_run(PAnsiChar(code)); end;

procedure _fw_script_push_text(text: PAnsiChar); cdecl; external FWLIB name 'fw_script_push_text';
procedure fw_script_push_text(const text: UTF8String);
begin _fw_script_push_text(PAnsiChar(text)); end;

function _fw_script_call(function_: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_script_call';
function fw_script_call(const function_: UTF8String): FwBool;
begin Result := _fw_script_call(PAnsiChar(function_)); end;

function _fw_script_result_text(): PAnsiChar; cdecl; external FWLIB name 'fw_script_result_text';
function fw_script_result_text(): UTF8String;
begin Result := _fw_str(_fw_script_result_text()); end;

function _fw_script_has(name: PAnsiChar): FwBool; cdecl; external FWLIB name 'fw_script_has';
function fw_script_has(const name: UTF8String): FwBool;
begin Result := _fw_script_has(PAnsiChar(name)); end;

procedure _fw_script_set_number(name: PAnsiChar; value: Double); cdecl; external FWLIB name 'fw_script_set_number';
procedure fw_script_set_number(const name: UTF8String; value: Double);
begin _fw_script_set_number(PAnsiChar(name), value); end;

procedure _fw_script_set_text(name: PAnsiChar; text: PAnsiChar); cdecl; external FWLIB name 'fw_script_set_text';
procedure fw_script_set_text(const name: UTF8String; const text: UTF8String);
begin _fw_script_set_text(PAnsiChar(name), PAnsiChar(text)); end;

function _fw_script_get_number(name: PAnsiChar; fallback: Double): Double; cdecl; external FWLIB name 'fw_script_get_number';
function fw_script_get_number(const name: UTF8String; fallback: Double): Double;
begin Result := _fw_script_get_number(PAnsiChar(name), fallback); end;

function _fw_script_get_text(name: PAnsiChar): PAnsiChar; cdecl; external FWLIB name 'fw_script_get_text';
function fw_script_get_text(const name: UTF8String): UTF8String;
begin Result := _fw_str(_fw_script_get_text(PAnsiChar(name))); end;

function _fw_script_message(): PAnsiChar; cdecl; external FWLIB name 'fw_script_message';
function fw_script_message(): UTF8String;
begin Result := _fw_str(_fw_script_message()); end;

procedure _fw_profile_begin(name: PAnsiChar); cdecl; external FWLIB name 'fw_profile_begin';
procedure fw_profile_begin(const name: UTF8String);
begin _fw_profile_begin(PAnsiChar(name)); end;

function _fw_profile_ms(name: PAnsiChar): Single; cdecl; external FWLIB name 'fw_profile_ms';
function fw_profile_ms(const name: UTF8String): Single;
begin Result := _fw_profile_ms(PAnsiChar(name)); end;

function _fw_profile_max_ms(name: PAnsiChar): Single; cdecl; external FWLIB name 'fw_profile_max_ms';
function fw_profile_max_ms(const name: UTF8String): Single;
begin Result := _fw_profile_max_ms(PAnsiChar(name)); end;

initialization
  { Las bibliotecas en C (SDL, drivers de video y sonido) esperan las excepciones
    de punto flotante apagadas, como en C. Sin esto, en Linux el programa muere con SIGFPE. }
  SetExceptionMask([exInvalidOp, exDenormalized, exZeroDivide, exOverflow, exUnderflow, exPrecision]);
end.
