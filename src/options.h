/* options.h - the options, the input bindings and the key codes. ANSI C89.
   From options.h / options.cpp.

   The options are the [Settings] section of a text file in INI format
   (default x11ball.ini): "key=value" lines. options.c reads and writes it
   with stdio. OptionBase, OptionBaseT, IntOption, BoolOption, FloatOption,
   StringOption and AllOptions (the C++ option objects) are gone: options.c
   has a static table of names, defaults and pointers to the fields of
   options_Options. Language is gone (English only). The player controls
   dialog is gone: the bindings are edited in the INI file. */

#ifndef OPTIONS_H
#define OPTIONS_H

#include "types.h"

/* The key codes of GameInput (Type InputTypes_Keyboard). They are the same
   on all platforms: the front end maps its keys to them. A printable key is
   its ASCII code; letters are uppercase ('A'-'Z' for both a and A).
   Others: */
#define X11B_KEY_BACKSPACE 8
#define X11B_KEY_TAB 9
#define X11B_KEY_RETURN 13
#define X11B_KEY_ESCAPE 27
#define X11B_KEY_SPACE 32
#define X11B_KEY_DELETE 127
/* Keys without an ASCII code: 0x100 and up. */
#define X11B_KEY_UP 0x100
#define X11B_KEY_DOWN 0x101
#define X11B_KEY_LEFT 0x102
#define X11B_KEY_RIGHT 0x103
#define X11B_KEY_INSERT 0x104
#define X11B_KEY_HOME 0x105
#define X11B_KEY_END 0x106
#define X11B_KEY_PAGEUP 0x107
#define X11B_KEY_PAGEDOWN 0x108
#define X11B_KEY_F1 0x110 /* F1 + n - 1 is Fn */
#define X11B_KEY_F2 0x111
#define X11B_KEY_F3 0x112
#define X11B_KEY_F4 0x113
#define X11B_KEY_F5 0x114
#define X11B_KEY_F6 0x115
#define X11B_KEY_F7 0x116
#define X11B_KEY_F8 0x117
#define X11B_KEY_F9 0x118
#define X11B_KEY_F10 0x119
#define X11B_KEY_F11 0x11A
#define X11B_KEY_F12 0x11B
#define X11B_KEY_SHIFT_L 0x120
#define X11B_KEY_SHIFT_R 0x121
#define X11B_KEY_CONTROL_L 0x122
#define X11B_KEY_CONTROL_R 0x123
#define X11B_KEY_ALT_L 0x124
#define X11B_KEY_ALT_R 0x125

/* enum class Menu1: the menu commands (game_menu_command, options_toggle). */
enum Menu1
{
	Menu1_New_Game = 101,
	Menu1_About_Pinball = 102,
	Menu1_High_Scores = 103,
	Menu1_Exit = 105,
	Menu1_Sounds = 201,
	Menu1_Music = 202,
	Menu1_SoundStereo = 203,
	Menu1_Help_Topics = 301,
	Menu1_Launch_Ball = 401,
	Menu1_Pause_Resume_Game = 402,
	Menu1_Full_Screen = 403,
	Menu1_Demo = 404,
	Menu1_Select_Table = 405,
	Menu1_Player_Controls = 406,
	Menu1_OnePlayer = 408,
	Menu1_TwoPlayers = 409,
	Menu1_ThreePlayers = 410,
	Menu1_FourPlayers = 411,
	Menu1_Show_Menu = 412,
	Menu1_MaximumResolution = 500,
	Menu1_R640x480 = 501,
	Menu1_R800x600 = 502,
	Menu1_R1024x768 = 503,
	Menu1_WindowUniformScale = 600,
	Menu1_WindowLinearFilter = 601,
	Menu1_WindowIntegerScale = 602,
	Menu1_Prefer3DPBGameData = 700
};

enum InputTypes
{
	InputTypes_None = 0,
	InputTypes_Keyboard = 1,
	InputTypes_Mouse = 2,
	InputTypes_GameController = 3
};

/* The mouse buttons of GameInput (Type InputTypes_Mouse). */
enum MouseButtons
{
	MouseButtonLeft = 1,
	MouseButtonMiddle = 2,
	MouseButtonRight = 3
};

/* GameInput() is {InputTypes_None, -1}. */
struct GameInput
{
	int Type; /* InputTypes */
	int Value;
};

/* GameInput(type, value) */
GameInput GameInput_make(int type, int value);
/* operator== */
int GameInput_eq(GameInput a, GameInput b);

enum GameBindings
{
	GameBindings_Min = 0,
	GameBindings_LeftFlipper = 0,
	GameBindings_RightFlipper,
	GameBindings_Plunger,
	GameBindings_LeftTableBump,
	GameBindings_RightTableBump,
	GameBindings_BottomTableBump,
	GameBindings_NewGame,
	GameBindings_TogglePause,
	GameBindings_ToggleFullScreen,
	GameBindings_ToggleSounds,
	GameBindings_ToggleMusic,
	GameBindings_ShowControlDialog,
	GameBindings_ToggleMenuDisplay,
	GameBindings_Exit,
	GameBindings_Max
};

/* One binding: Inputs[0] keyboard, [1] mouse, [2] game controller. Saved
   as "<Name> <i> type" and "<Name> <i> input". Defaults (keyboard; mouse):
   LeftFlipper 'Z'; Left. RightFlipper '/'; Right. Plunger ' '; Middle.
   LeftTableBump 'X'. RightTableBump '.'. BottomTableBump X11B_KEY_UP.
   NewGame F2, TogglePause F3, ToggleFullScreen F4, ToggleSounds F5,
   ToggleMusic F6, ShowControlDialog F8, ToggleMenuDisplay F9,
   Exit X11B_KEY_ESCAPE. */
struct ControlOption
{
	const char *Name;
	int Description; /* Msg */
	GameInput Defaults[3];
	GameInput Inputs[3];
};

/* The BoolOption fields are 0 or 1. */
struct optionsStruct
{
	ControlOption Key[GameBindings_Max];
	int Sounds;                   /* "Sounds", 1 */
	int Music;                    /* "Music", 0 */
	int FullScreen;               /* "FullScreen", 0 */
	int Players;                  /* "Players", 1 */
	int Resolution;               /* "Screen Resolution", -1 (maximum) */
	int UniformScaling;           /* "Uniform scaling", 1 */
	int FramesPerSecond;          /* "Frames Per Second", options_DefFps */
	int UpdatesPerSecond;         /* "Updates Per Second", options_DefUps */
	int ShowMenu;                 /* "ShowMenu", 1 */
	int UncappedUpdatesPerSecond; /* "Uncapped Updates Per Second", 0 */
	int SoundChannels;            /* "Sound Channels", options_DefSoundChannels */
	int HybridSleep;              /* "HybridSleep", 0 */
	int Prefer3DPBGameData;       /* "Prefer 3DPB Game Data", 0 */
	int IntegerScaling;           /* "Integer Scaling", 0 */
	int SoundVolume;              /* "Sound Volume", options_DefVolume */
	int MusicVolume;              /* "Music Volume", options_DefVolume */
	int SoundStereo;              /* "Stereo Sound Effects", 0 */
	int HideCursor;               /* "Hide Cursor", 0 */
};

/* static constexpr int of class options */
enum OptionLimits
{
	options_MaxUps = 360,
	options_MaxFps = 360,
	options_MinUps = 60,
	options_MinFps = 60,
	options_DefUps = 120,
	options_DefFps = 60,
	options_MaxSoundChannels = 32,
	options_MinSoundChannels = 1,
	options_DefSoundChannels = 8,
	options_MaxVolume = 128,
	options_MinVolume = 0,
	options_DefVolume = 128
};

/* class options. settings, IniPath, ShowDialog, LoadSettings,
   SaveSettings, PostProcessOptions, GetInput and SetInput are static in
   options.c. */
extern optionsStruct options_Options;

/* InitPrimary(iniPath): reads the file (a missing file is no error), then
   loads all options from the settings. NULL: "x11ball.ini". */
void options_InitPrimary(const char *iniPath);
void options_InitSecondary(void);
/* Saves all options to the settings, then writes the file. */
void options_uninit(void);
/* GetSetting(key, defaultValue): the value, or defaultValue. The text
   belongs to options.c: it stays valid until the next SetSetting of the
   key or options_uninit. Copy it to keep it. */
const char *options_GetSetting(const char *key, const char *defaultValue);
/* SetSetting(key, value): options.c keeps a copy. */
void options_SetSetting(const char *key, const char *value);
int options_get_int(const char *lpValueName, int defaultValue);
void options_set_int(const char *lpValueName, int data);
float options_get_float(const char *lpValueName, float defaultValue);
void options_set_float(const char *lpValueName, float data);
/* toggle(Menu1 uIDCheckItem). Show_Menu only flips Options.ShowMenu: the
   front end reads it. */
void options_toggle(int uIDCheckItem);
void options_InputDown(GameInput input); /* does nothing */
void options_ShowControlDialog(void);    /* does nothing (no dialog) */
int options_WaitingForInput(void);       /* always 0 */
/* MapGameInput(key): writes the GameBindings that key is bound to into
   bindings (room for GameBindings_Max) and returns how many. */
int options_MapGameInput(GameInput key, int *bindings);
void options_ResetAllOptions(void);

#endif
