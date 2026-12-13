/* game.c - the game without a window: the start, the frame step, input,
   focus and the dialogs. Converted from winmain.cpp of SpaceCadetPinball
   (the parts that are not Win32). */

#include "game.h"

#include "fullscrn.h"
#include "gdrv.h"
#include "highscor.h"
#include "options.h"
#include "pb.h"
#include "plat.h"
#include "sound.h"
#include "translat.h"

/* class winmain: public static data */
int game_single_step = 0;
int game_LaunchBallEnabled = 1;
int game_HighScoresEnabled = 1;
int game_DemoActive = 0;
/* restart */
int game_RestartPending = 0;
double game_TargetFrameTime;
double game_UpdateToFrameRatio;
/* mouse_down */
int game_mouse_captured = 0;

/* class winmain: private static data. bQuit and return_value are in the
   front end (plat_request_quit). activated, DispFrameRate, the cursor and
   the sleep state are gone. */
static int game_has_focus = 1;
static int game_last_mouse_x;
static int game_last_mouse_y;
static int game_no_time_loss = 0;
static int game_ShowAboutDialog = 0;
static int game_ShowExitPopup = 0;

/* The command line of WinMain (game_set_startup). */
static char *game_IniPath = NULL;
static int game_StartFlags = 0;
/* 1 after a game_load that loaded the game data. */
static int game_Loaded = 0;

static void game_a_dialog(void);
static void game_FocusGained(void);
static void game_FocusLost(void);

void game_set_startup(const char *iniPath, int flags)
{
	free(game_IniPath);
	game_IniPath = iniPath ? xstrdup(iniPath) : NULL;
	game_StartFlags = flags;
}

/* WinMain, one pass of its do-while loop up to the start of play. */
int game_load(const char *dataDir)
{
	const char *searchPaths[2];
	int pathCount;
	int noAudio;

	game_Loaded = 0;
	pb_quickFlag = (game_StartFlags & GAME_QUICK) != 0;
	noAudio = (game_StartFlags & GAME_NOAUDIO) != 0;

	game_RestartPending = 0;

	/* First option initialization step: just load settings from .ini. */
	options_InitPrimary(game_IniPath);
	if (game_StartFlags & GAME_RESET)
	{
		game_StartFlags &= ~GAME_RESET;
		options_ResetAllOptions();
	}
	plat_set_title(pb_get_rc_string(Msg_STRING139));

	/* Data search order: dataDir, then the working directory. */
	pathCount = 0;
	if (dataDir && dataDir[0])
		searchPaths[pathCount++] = dataDir;
	searchPaths[pathCount++] = "";
	pb_SelectDatFile(searchPaths, pathCount);

	/* Second step: run updates that depend on .DAT file selection */
	options_InitSecondary();

	if (!sound_Init(!noAudio, options_Options.SoundChannels, options_Options.Sounds, options_Options.SoundVolume))
		options_Options.Sounds = 0;

	if (!midi_music_init(!noAudio, options_Options.MusicVolume))
		options_Options.Music = 0;

	if (pb_init())
	{
		static const char header[] = "The .dat file is missing.\n"
			"Make sure that the game data is present in any of the following locations:\n";
		static const char workDir[] = "working directory";
		size_t size = sizeof header;
		char *message;
		int i;

		for (i = 0; i < pathCount; i++)
			size += (searchPaths[i][0] ? strlen(searchPaths[i]) : sizeof workDir) + 1;
		message = (char *)xmalloc(size);
		strcpy(message, header);
		for (i = 0; i < pathCount; i++)
		{
			strcat(message, searchPaths[i][0] ? searchPaths[i] : workDir);
			strcat(message, "\n");
		}
		pb_ShowMessageBox("Could not load game data", message);
		free(message);
		midi_music_shutdown();
		sound_Close();
		return 1;
	}

	fullscrn_init();

	pb_reset_table();
	pb_firsttime_setup();

	/* UpdateMenu, the window size and ShowWindow: the front end. */
	if (game_StartFlags & GAME_FULLSCREEN)
	{
		options_Options.FullScreen = 1;
	}

	fullscrn_set_screen_mode(options_Options.FullScreen);
	fullscrn_window_size_changed();

	game_Loaded = 1;
	return 0;
}

void game_start(int demo)
{
	if (demo)
		pb_toggle_demo();
	else
		pb_replay_level(0);
}

int game_init(const char *dataDir)
{
	int demo;

	if (game_load(dataDir))
		return 1;
	demo = (game_StartFlags & GAME_DEMO) != 0;
	/* -demo and -fullscreen: the first game_init only. */
	game_StartFlags &= ~(GAME_DEMO | GAME_FULLSCREEN);
	game_start(demo);
	return 0;
}

/* After MainLoop in WinMain. */
void game_shutdown(void)
{
	if (!game_Loaded)
		return;
	game_Loaded = 0;

	midi_music_shutdown();
	sound_Close();
	pb_uninit();
	/* After pb_uninit, which puts the high scores in the settings. */
	options_uninit();
}

/* One update of MainLoop, while the window has the focus. The mouse part
   is game_mouse_move; the frame time, the drawing and the sleep are in the
   front end. */
void game_frame(float dtMilliSec)
{
	if (game_has_focus)
	{
		if (!game_single_step && !game_no_time_loss)
		{
			pb_frame(dtMilliSec);
		}
		game_no_time_loss = 0;
	}
}

/* RunDialogs: shows the dialogs that the game asked for. Returns 1 when a
   dialog was shown. */
int game_run_dialogs(void)
{
	int shown = 0;
	if (game_ShowAboutDialog)
	{
		game_ShowAboutDialog = 0;
		game_a_dialog();
		shown = 1;
	}

	if (high_score_RenderDialog())
		shown = 1;
	/* options::RenderControlDialog: the controls dialog is gone. */

	if (game_ShowExitPopup)
	{
		game_ShowExitPopup = 0;
		game_pause(0);
		if (plat_confirm(translations_GetTranslation(Msg_Menu1_Exit), "Exit the game?"))
			game_request_quit();
		else
			game_end_pause();
		shown = 1;
	}

	/* MainLoop: the time of the dialogs does not count. */
	if (shown)
		game_no_time_loss = 1;
	return shown;
}

void game_key_down(int key)
{
	GameInput input = GameInput_make(InputTypes_Keyboard, key);

	pb_InputDown(input);
	if (pb_cheat_mode)
	{
		switch (key)
		{
		case 'O':
			{
				ColorRgba *plt = (ColorRgba *)xcalloc(sizeof(ColorRgba) * 4 * 256);
				ColorRgba *pltPtr = &plt[10]; /* first 10 entries are system colors hardcoded in display_palette() */
				int i1, i2;
				for (i1 = 0, i2 = 0; i1 < 256 - 10; ++i1, i2 += 8)
				{
					unsigned char blue = (unsigned char)i2, redGreen = (unsigned char)i2;
					if (i2 > 255)
					{
						blue = 255;
						redGreen = (unsigned char)i1;
					}

					*pltPtr++ = COLOR_RGBA(blue, redGreen, redGreen, 0);
				}
				gdrv_display_palette(plt);
				free(plt);
			}
			break;
		case 'Y':
			/* The frame rate in the title (DispFrameRate) is gone. */
			plat_set_title(pb_get_rc_string(Msg_STRING139));
			break;
		case X11B_KEY_F1:
			pb_frame(10);
			break;
		case X11B_KEY_F10:
			game_single_step ^= 1;
			if (!game_single_step)
				game_no_time_loss = 1;
			break;
		default:
			break;
		}
	}
}

void game_key_up(int key)
{
	pb_InputUp(GameInput_make(InputTypes_Keyboard, key));
}

/* OnMouseButton, button down. SetCapture and ClipCursor: the front end. */
int game_mouse_down(int button, int x, int y)
{
	if (button == MouseButtonLeft && pb_cheat_mode)
	{
		/* Move the ball with the mouse; the cursor stays in the window. */
		game_mouse_captured = 1;
		game_last_mouse_x = x;
		game_last_mouse_y = y;
		return 1;
	}
	pb_InputDown(GameInput_make(InputTypes_Mouse, button));
	return 0;
}

/* OnMouseButton, button up. */
void game_mouse_up(int button)
{
	int noInput = 0;
	if (button == MouseButtonLeft && game_mouse_captured)
	{
		game_mouse_captured = 0;
		noInput = 1;
	}
	if (!noInput)
		pb_InputUp(GameInput_make(InputTypes_Mouse, button));
}

/* The mouse part of MainLoop. */
int game_mouse_move(int x, int y, int width, int height, int *warpX, int *warpY)
{
	int warp = 0;
	int w = width, h = height;

	if (!game_has_focus || !game_mouse_captured)
		return 0;

	if (w > 2 && h > 2)
	{
		int xMod = 0, yMod = 0;
		float dx = (float)(game_last_mouse_x - x) / (float)w;
		float dy = (float)(y - game_last_mouse_y) / (float)h;
		pb_ballset(dx, dy);

		/* Original creates continuous mouse movement with mouse capture.
		   Alternative solution: mouse warp at window edges. */
		if (x <= 0 || x >= w - 1)
			xMod = w - 2;
		if (y <= 0 || y >= h - 1)
			yMod = h - 2;
		if (xMod != 0 || yMod != 0)
		{
			x = abs(x - xMod);
			y = abs(y - yMod);
			*warpX = x;
			*warpY = y;
			warp = 1;
		}

		game_last_mouse_x = x;
		game_last_mouse_y = y;
	}
	return warp;
}

void game_focus(int gained)
{
	if (gained)
		game_FocusGained();
	else
		game_FocusLost();
}

static void game_FocusGained(void)
{
	if (game_has_focus)
		return;

	sound_Activate();
	if (options_Options.Music && !game_single_step)
		midi_music_play();
	game_no_time_loss = 1;
	game_has_focus = 1;
}

/* ClipCursor and ReleaseCapture: the front end ungrabs the pointer when
   game_mouse_captured is 0. */
static void game_FocusLost(void)
{
	if (!game_has_focus)
		return;

	fullscrn_activate(0);
	options_Options.FullScreen = 0;
	sound_Deactivate();
	midi_music_stop();
	game_has_focus = 0;
	pb_loose_focus();

	if (game_mouse_captured)
	{
		game_mouse_captured = 0;
	}
}

/* RequestQuit: bQuit is plat_request_quit. */
void game_request_quit(void)
{
	game_end_pause();
	plat_request_quit();
	fullscrn_shutdown();
}

static void game_a_dialog(void)
{
	char text[1024];
	sprintf(text,
	        "%s\nOriginal game by Cinematronics, Microsoft\n\n"
	        "Decompiled -> Ported to SDL -> Ported to Win32 for PINT -> Converted to C and X11\n"
	        "Version %s\nBased on: https://github.com/k4zmu2a/SpaceCadetPinball\n\n"
	        "Full Tilt! was created by Cinematronics for Maxis.",
	        pb_get_rc_string(Msg_STRING139), GAME_VERSION);
	plat_message_box(pb_get_rc_string(Msg_STRING204), text);
}

void game_end_pause(void)
{
	if (game_single_step)
	{
		pb_pause_continue();
		game_no_time_loss = 1;
	}
}

void game_new_game(void)
{
	game_end_pause();
	pb_replay_level(0);
}

void game_pause(int toggle)
{
	if (toggle || !game_single_step)
	{
		pb_pause_continue();
		game_no_time_loss = 1;
	}
}

void game_Restart(void)
{
	game_RestartPending = 1;
	game_request_quit();
}

void game_UpdateFrameRate(void)
{
	/* UPS >= FPS */
	int fps = options_Options.FramesPerSecond, ups = options_Options.UpdatesPerSecond;
	game_UpdateToFrameRatio = (double)ups / fps;
	game_TargetFrameTime = 1000.0 / ups;
}

void game_HandleGameBinding(int binding, int shortcut)
{
	switch (binding)
	{
	case GameBindings_TogglePause:
		game_pause(1);
		break;
	case GameBindings_NewGame:
		game_new_game();
		break;
	case GameBindings_ToggleFullScreen:
		options_toggle(Menu1_Full_Screen);
		break;
	case GameBindings_ToggleSounds:
		options_toggle(Menu1_Sounds);
		break;
	case GameBindings_ToggleMusic:
		options_toggle(Menu1_Music);
		break;
	case GameBindings_ShowControlDialog:
		game_pause(0);
		options_ShowControlDialog();
		break;
	case GameBindings_ToggleMenuDisplay:
		options_toggle(Menu1_Show_Menu);
		break;
	case GameBindings_Exit:
		if (!shortcut)
			game_request_quit();
		else
			game_ShowExitPopup = 1;
		break;
	default:
		break;
	}
}

/* OnMenuCommand for the Menu1 ids. The menu items of the bindings
   (BindingMenuId + binding in C++) are their Menu1 ids here. The other
   menu ids of C++ (language, volume, channels, UPS, FPS, cheats, ...) are
   for the front end. */
void game_menu_command(int menu1)
{
	switch (menu1)
	{
	case Menu1_New_Game:
		game_HandleGameBinding(GameBindings_NewGame, 0);
		break;
	case Menu1_Pause_Resume_Game:
		game_HandleGameBinding(GameBindings_TogglePause, 0);
		break;
	case Menu1_Full_Screen:
		game_HandleGameBinding(GameBindings_ToggleFullScreen, 0);
		break;
	case Menu1_Sounds:
		game_HandleGameBinding(GameBindings_ToggleSounds, 0);
		break;
	case Menu1_Music:
		game_HandleGameBinding(GameBindings_ToggleMusic, 0);
		break;
	case Menu1_Player_Controls:
		game_HandleGameBinding(GameBindings_ShowControlDialog, 0);
		break;
	case Menu1_Show_Menu:
		game_HandleGameBinding(GameBindings_ToggleMenuDisplay, 0);
		break;
	case Menu1_Exit:
		game_HandleGameBinding(GameBindings_Exit, 0);
		break;
	case Menu1_Launch_Ball:
		game_end_pause();
		pb_launch_ball();
		break;
	case Menu1_High_Scores:
		game_pause(0);
		pb_high_scores();
		break;
	case Menu1_Demo:
		game_end_pause();
		pb_toggle_demo();
		break;
	case Menu1_OnePlayer:
	case Menu1_TwoPlayers:
	case Menu1_ThreePlayers:
	case Menu1_FourPlayers:
		options_toggle(menu1);
		game_new_game();
		break;
	case Menu1_SoundStereo:
	case Menu1_WindowUniformScale:
	case Menu1_WindowIntegerScale:
	case Menu1_Prefer3DPBGameData:
	case Menu1_MaximumResolution:
	case Menu1_R640x480:
	case Menu1_R800x600:
	case Menu1_R1024x768:
		options_toggle(menu1);
		break;
	case Menu1_About_Pinball:
		game_pause(0);
		game_ShowAboutDialog = 1;
		break;
	default:
		break;
	}
}
