/* options.c - the options, the input bindings and the INI file. Converted
   from options.cpp of SpaceCadetPinball. */

#include "options.h"

#include <ctype.h>

#include "fullscrn.h"
#include "game.h"
#include "sound.h"
#include "translat.h"

/* GameInput{} */
#define GI_NONE {InputTypes_None, -1}
#define GI_KEY(value) {InputTypes_Keyboard, value}
#define GI_MOUSE(button) {InputTypes_Mouse, button}
/* ControlOption(name, description, defaultKeyboard, defaultMouse, {}):
   Inputs start as the defaults. */
#define CONTROL(name, desc, keyboard, mouse) {name, desc, {keyboard, mouse, GI_NONE}, {keyboard, mouse, GI_NONE}}

optionsStruct options_Options =
{
	{
		CONTROL("Left Flipper key", Msg_KEYMAPPER_FlipperL, GI_KEY('Z'), GI_MOUSE(MouseButtonLeft)),
		CONTROL("Right Flipper key", Msg_KEYMAPPER_FlipperR, GI_KEY('/'), GI_MOUSE(MouseButtonRight)),
		CONTROL("Plunger key", Msg_KEYMAPPER_Plunger, GI_KEY(X11B_KEY_SPACE), GI_MOUSE(MouseButtonMiddle)),
		CONTROL("Left Table Bump key", Msg_KEYMAPPER_BumpLeft, GI_KEY('X'), GI_NONE),
		CONTROL("Right Table Bump key", Msg_KEYMAPPER_BumpRight, GI_KEY('.'), GI_NONE),
		CONTROL("Bottom Table Bump key", Msg_KEYMAPPER_BumpBottom, GI_KEY(X11B_KEY_UP), GI_NONE),
		CONTROL("New Game", Msg_Menu1_New_Game, GI_KEY(X11B_KEY_F2), GI_NONE),
		CONTROL("Toggle Pause", Msg_Menu1_Pause_Resume_Game, GI_KEY(X11B_KEY_F3), GI_NONE),
		CONTROL("Toggle FullScreen", Msg_Menu1_Full_Screen, GI_KEY(X11B_KEY_F4), GI_NONE),
		CONTROL("Toggle Sounds", Msg_Menu1_Sounds, GI_KEY(X11B_KEY_F5), GI_NONE),
		CONTROL("Toggle Music", Msg_Menu1_Music, GI_KEY(X11B_KEY_F6), GI_NONE),
		CONTROL("Show Control Dialog", Msg_Menu1_Player_Controls, GI_KEY(X11B_KEY_F8), GI_NONE),
		CONTROL("Toggle Menu Display", Msg_Menu1_ToggleShowMenu, GI_KEY(X11B_KEY_F9), GI_NONE),
		CONTROL("Exit", Msg_Menu1_Exit, GI_KEY(X11B_KEY_ESCAPE), GI_NONE)
	},
	/* The other options get their values from the INI file or option_defs
	   (InitPrimary); C++ started them at 0 too (V()). */
	0, /* Sounds */
	0, /* Music */
	0, /* FullScreen */
	0, /* Players */
	0, /* Resolution */
	0, /* UniformScaling */
	0, /* FramesPerSecond */
	0, /* UpdatesPerSecond */
	0, /* ShowMenu */
	0, /* UncappedUpdatesPerSecond */
	0, /* SoundChannels */
	0, /* HybridSleep */
	0, /* Prefer3DPBGameData */
	0, /* IntegerScaling */
	0, /* SoundVolume */
	0, /* MusicVolume */
	0, /* SoundStereo */
	0  /* HideCursor */
};

/* IntOption and BoolOption: the name, the field and the default value.
   The order is the order of AllOptions (after the ControlOptions). The
   StringOption Language is gone. */
struct option_def
{
	const char *Name;
	int *Value;
	int DefaultValue;
	int IsBool;
};

static const struct option_def option_defs[] =
{
	{"Sounds", &options_Options.Sounds, 1, 1},
	{"Music", &options_Options.Music, 0, 1},
	{"FullScreen", &options_Options.FullScreen, 0, 1},
	{"Players", &options_Options.Players, 1, 0},
	{"Screen Resolution", &options_Options.Resolution, -1, 0},
	{"Uniform scaling", &options_Options.UniformScaling, 1, 1},
	{"Frames Per Second", &options_Options.FramesPerSecond, options_DefFps, 0},
	{"Updates Per Second", &options_Options.UpdatesPerSecond, options_DefUps, 0},
	{"ShowMenu", &options_Options.ShowMenu, 1, 1},
	{"Uncapped Updates Per Second", &options_Options.UncappedUpdatesPerSecond, 0, 1},
	{"Sound Channels", &options_Options.SoundChannels, options_DefSoundChannels, 0},
	{"HybridSleep", &options_Options.HybridSleep, 0, 1},
	{"Prefer 3DPB Game Data", &options_Options.Prefer3DPBGameData, 0, 1},
	{"Integer Scaling", &options_Options.IntegerScaling, 0, 1},
	{"Sound Volume", &options_Options.SoundVolume, options_DefVolume, 0},
	{"Music Volume", &options_Options.MusicVolume, options_DefVolume, 0},
	{"Stereo Sound Effects", &options_Options.SoundStereo, 0, 1},
	{"Hide Cursor", &options_Options.HideCursor, 0, 1}
};

#define OPTION_DEF_COUNT ((int)(sizeof option_defs / sizeof option_defs[0]))

/* std::vector<std::pair<std::string, std::string>> settings: the
   [Settings] section of the INI file, in the order of the file, then in
   the order of the first GetSetting or SetSetting of each new key. */
struct setting_pair
{
	char *Key;
	char *Value;
};

static struct setting_pair *options_settings = NULL;
static int options_SettingCount = 0;
static int options_SettingCap = 0;
static char *options_IniPath = NULL;

static void LoadSettings(void);
static void SaveSettings(void);
static void PostProcessOptions(void);

GameInput GameInput_make(int type, int value)
{
	GameInput input;
	input.Type = type;
	input.Value = value;
	return input;
}

int GameInput_eq(GameInput a, GameInput b)
{
	return a.Type == b.Type && a.Value == b.Value;
}

/* OptionBase::Load, Save and Reset of option i of AllOptions: first the
   GameBindings_Max ControlOptions, then option_defs. */
static void ControlOption_Load(ControlOption *self)
{
	char name[80];
	int i;

	for (i = 0; i <= 2; i++)
	{
		sprintf(name, "%s %d type", self->Name, i);
		self->Inputs[i].Type = options_get_int(name, self->Defaults[i].Type);
		sprintf(name, "%s %d input", self->Name, i);
		self->Inputs[i].Value = options_get_int(name, self->Defaults[i].Value);
	}
}

static void ControlOption_Save(const ControlOption *self)
{
	char name[80];
	int i;

	for (i = 0; i <= 2; i++)
	{
		sprintf(name, "%s %d type", self->Name, i);
		options_set_int(name, self->Inputs[i].Type);
		sprintf(name, "%s %d input", self->Name, i);
		options_set_int(name, self->Inputs[i].Value);
	}
}

static void ControlOption_Reset(ControlOption *self)
{
	int i;
	for (i = 0; i < 3; i++)
		self->Inputs[i] = self->Defaults[i];
}

static void AllOptions_Load(void)
{
	int i;

	for (i = 0; i < GameBindings_Max; i++)
		ControlOption_Load(&options_Options.Key[i]);
	for (i = 0; i < OPTION_DEF_COUNT; i++)
	{
		const struct option_def *opt = &option_defs[i];
		int value = options_get_int(opt->Name, opt->DefaultValue);
		/* BoolOption: the int goes into a C++ bool. */
		*opt->Value = opt->IsBool ? value != 0 : value;
	}
}

static void AllOptions_Save(void)
{
	int i;

	for (i = 0; i < GameBindings_Max; i++)
		ControlOption_Save(&options_Options.Key[i]);
	for (i = 0; i < OPTION_DEF_COUNT; i++)
		options_set_int(option_defs[i].Name, *option_defs[i].Value);
}

static void AllOptions_Reset(void)
{
	int i;

	for (i = 0; i < GameBindings_Max; i++)
		ControlOption_Reset(&options_Options.Key[i]);
	for (i = 0; i < OPTION_DEF_COUNT; i++)
		*option_defs[i].Value = option_defs[i].DefaultValue;
}

void options_InitPrimary(const char *iniPath)
{
	free(options_IniPath);
	options_IniPath = xstrdup(iniPath ? iniPath : "x11ball.ini");
	LoadSettings();

	AllOptions_Load();
	PostProcessOptions();
}

void options_InitSecondary(void)
{
	int maxRes = fullscrn_GetMaxResolution();
	if (options_Options.Resolution >= 0 && options_Options.Resolution > maxRes)
		options_Options.Resolution = maxRes;
	fullscrn_SetResolution(options_Options.Resolution == -1 ? maxRes : options_Options.Resolution);
}

static void ClearSettings(void)
{
	int i;

	for (i = 0; i < options_SettingCount; i++)
	{
		free(options_settings[i].Key);
		free(options_settings[i].Value);
	}
	options_SettingCount = 0;
}

/* Adds a key at the end; both strings are copied. */
static struct setting_pair *PushSetting(const char *key, const char *value)
{
	struct setting_pair *setting;

	if (options_SettingCount == options_SettingCap)
	{
		options_SettingCap = options_SettingCap ? options_SettingCap * 2 : 64;
		options_settings = (struct setting_pair *)xrealloc(options_settings,
		                                                   sizeof(struct setting_pair) * options_SettingCap);
	}
	setting = &options_settings[options_SettingCount++];
	setting->Key = xstrdup(key);
	setting->Value = xstrdup(value);
	return setting;
}

/* Saves the options in the settings, then writes the INI file. Call it after
   pb_uninit, which writes the high scores to the settings. Then the
   settings are freed: the next InitPrimary reads the file again. */
void options_uninit(void)
{
	AllOptions_Save();
	SaveSettings();

	ClearSettings();
	free(options_settings);
	options_settings = NULL;
	options_SettingCap = 0;
	free(options_IniPath);
	options_IniPath = NULL;
}

/* Removes the white space at the end of str. */
static void TrimEnd(char *str)
{
	size_t length = strlen(str);
	while (length > 0 && isspace((unsigned char)str[length - 1]))
		str[--length] = 0;
}

static char *SkipSpace(char *str)
{
	while (*str && isspace((unsigned char)*str))
		str++;
	return str;
}

/* GetPrivateProfileSection("Settings"): the "key=value" lines of the
   [Settings] section. White space around the line, the key and the value
   is removed; lines that start with ';' are comments. */
static void LoadSettings(void)
{
	FILE *file;
	char line[1024];
	int inSection = 0;

	ClearSettings();
	if (!options_IniPath || !options_IniPath[0])
		return;

	file = fopen(options_IniPath, "r");
	if (!file)
		return;

	while (fgets(line, sizeof line, file))
	{
		char *entry, *separator;
		size_t length = strlen(line);

		/* A line longer than the buffer: the rest is dropped. */
		if (length > 0 && line[length - 1] != '\n')
		{
			int ch;
			while ((ch = fgetc(file)) != EOF && ch != '\n')
			{
			}
		}

		TrimEnd(line);
		entry = SkipSpace(line);
		if (*entry == '[')
		{
			char *end = strchr(entry, ']');
			if (end)
				*end = 0;
			entry = SkipSpace(entry + 1);
			TrimEnd(entry);
			inSection = str_icmp(entry, "Settings") == 0;
			continue;
		}
		if (!inSection || *entry == ';')
			continue;

		separator = strchr(entry, '=');
		if (separator && separator != entry)
		{
			*separator = 0;
			TrimEnd(entry);
			PushSetting(entry, SkipSpace(separator + 1));
		}
	}
	fclose(file);
}

/* WritePrivateProfileSection("Settings"): the file gets the [Settings]
   section only. */
static void SaveSettings(void)
{
	FILE *file;
	int i;

	if (!options_IniPath || !options_IniPath[0])
		return;

	file = fopen(options_IniPath, "w");
	if (!file)
		return;

	fputs("[Settings]\n", file);
	for (i = 0; i < options_SettingCount; i++)
	{
		fputs(options_settings[i].Key, file);
		fputc('=', file);
		fputs(options_settings[i].Value, file);
		fputc('\n', file);
	}
	fclose(file);
}

/* std::stoi: a value that is not a number (C++ threw an exception) gives
   defaultValue. */
int options_get_int(const char *lpValueName, int defaultValue)
{
	char buffer[32];
	const char *value;
	char *end;
	long result;

	sprintf(buffer, "%d", defaultValue);
	value = options_GetSetting(lpValueName, buffer);
	result = strtol(value, &end, 10);
	if (end == value)
		return defaultValue;
	return (int)result;
}

void options_set_int(const char *lpValueName, int data)
{
	char buffer[32];
	sprintf(buffer, "%d", data);
	options_SetSetting(lpValueName, buffer);
}

/* std::to_string(float) is "%f"; std::stof. */
float options_get_float(const char *lpValueName, float defaultValue)
{
	char buffer[64];
	const char *value;
	char *end;
	double result;

	sprintf(buffer, "%f", (double)defaultValue);
	value = options_GetSetting(lpValueName, buffer);
	result = strtod(value, &end);
	if (end == value)
		return defaultValue;
	return (float)result;
}

void options_set_float(const char *lpValueName, float data)
{
	char buffer[64];
	sprintf(buffer, "%f", (double)data);
	options_SetSetting(lpValueName, buffer);
}

void options_toggle(int uIDCheckItem)
{
	switch (uIDCheckItem)
	{
	case Menu1_Sounds:
		options_Options.Sounds ^= 1;
		sound_Enable(options_Options.Sounds);
		return;
	case Menu1_SoundStereo:
		options_Options.SoundStereo ^= 1;
		return;
	case Menu1_Music:
		options_Options.Music ^= 1;
		if (!options_Options.Music)
			midi_music_stop();
		else
			midi_music_play();
		return;
	case Menu1_Show_Menu:
		/* winmain::UpdateMenuVisibility: the front end reads ShowMenu. */
		options_Options.ShowMenu ^= 1;
		return;
	case Menu1_Full_Screen:
		options_Options.FullScreen ^= 1;
		fullscrn_set_screen_mode(options_Options.FullScreen);
		return;
	case Menu1_OnePlayer:
	case Menu1_TwoPlayers:
	case Menu1_ThreePlayers:
	case Menu1_FourPlayers:
		options_Options.Players = uIDCheckItem - Menu1_OnePlayer + 1;
		break;
	case Menu1_MaximumResolution:
	case Menu1_R640x480:
	case Menu1_R800x600:
	case Menu1_R1024x768:
		{
			int restart = 0;
			int newResolution = uIDCheckItem - Menu1_R640x480;
			if (uIDCheckItem == Menu1_MaximumResolution)
			{
				restart = fullscrn_GetResolution() != fullscrn_GetMaxResolution();
				options_Options.Resolution = -1;
			}
			else if (newResolution <= fullscrn_GetMaxResolution())
			{
				restart = newResolution != (options_Options.Resolution == -1
					                            ? fullscrn_GetMaxResolution()
					                            : fullscrn_GetResolution());
				options_Options.Resolution = newResolution;
			}

			if (restart)
				game_Restart();
			break;
		}
	case Menu1_WindowUniformScale:
		options_Options.UniformScaling ^= 1;
		fullscrn_window_size_changed();
		break;
	case Menu1_Prefer3DPBGameData:
		options_Options.Prefer3DPBGameData ^= 1;
		game_Restart();
		break;
	case Menu1_WindowIntegerScale:
		options_Options.IntegerScaling ^= 1;
		fullscrn_window_size_changed();
		break;
	default:
		break;
	}
}

/* The controls dialog is gone: the game window does not wait for input. */
void options_InputDown(GameInput input)
{
	(void)input;
}

/* No dialog: the bindings are edited in the INI file. */
void options_ShowControlDialog(void)
{
}

int options_WaitingForInput(void)
{
	return 0;
}

int options_MapGameInput(GameInput key, int *bindings)
{
	int count = 0;
	int inputId;

	for (inputId = GameBindings_Min; inputId < GameBindings_Max; inputId++)
	{
		int i;
		for (i = 0; i < 3; i++)
		{
			if (GameInput_eq(key, options_Options.Key[inputId].Inputs[i]))
			{
				bindings[count++] = inputId;
				break;
			}
		}
	}
	return count;
}

void options_ResetAllOptions(void)
{
	AllOptions_Reset();
	PostProcessOptions();
}

static void PostProcessOptions(void)
{
	options_Options.FramesPerSecond = clamp_i(options_Options.FramesPerSecond, options_MinFps, options_MaxFps);
	options_Options.UpdatesPerSecond = clamp_i(options_Options.UpdatesPerSecond, options_MinUps, options_MaxUps);
	options_Options.UpdatesPerSecond = max_i(options_Options.UpdatesPerSecond, options_Options.FramesPerSecond);
	options_Options.SoundChannels = clamp_i(options_Options.SoundChannels, options_MinSoundChannels,
	                                        options_MaxSoundChannels);
	options_Options.SoundVolume = clamp_i(options_Options.SoundVolume, options_MinVolume, options_MaxVolume);
	options_Options.MusicVolume = clamp_i(options_Options.MusicVolume, options_MinVolume, options_MaxVolume);
	/* translations::SetCurrentLanguage: English only. */
	game_UpdateFrameRate();
}

const char *options_GetSetting(const char *key, const char *defaultValue)
{
	int i;

	for (i = 0; i < options_SettingCount; i++)
	{
		if (strcmp(options_settings[i].Key, key) == 0)
			return options_settings[i].Value;
	}
	return PushSetting(key, defaultValue)->Value;
}

void options_SetSetting(const char *key, const char *value)
{
	int i;

	for (i = 0; i < options_SettingCount; i++)
	{
		if (strcmp(options_settings[i].Key, key) == 0)
		{
			char *copy = xstrdup(value);
			free(options_settings[i].Value);
			options_settings[i].Value = copy;
			return;
		}
	}
	PushSetting(key, value);
}
