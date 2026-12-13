/* game.h - the game without a window: what winmain.cpp did, less Win32.
   ANSI C89. New (from winmain.h / winmain.cpp).

   The front end (X11, VMS, ...) owns the window, the event loop and the
   clock. It:
     1. maybe calls game_set_startup, then game_init(dataDir);
     2. gives the window size with fullscrn_SetWindowSize (fullscrn.h);
     3. each update: game_mouse_move while game_mouse_captured, then
        game_frame(milliseconds since the last update), then
        game_run_dialogs(); when that returns 1, it does not count the time
        the dialog was open;
     4. draws render_vscreen (render.h) game_UpdateToFrameRatio times less
        often than it updates, then render_ClearDirty();
     5. sends input with game_key_down/up, game_mouse_down/up/move and
        game_focus;
     6. stops when plat_request_quit is called. If game_RestartPending is then 1,
        it calls game_shutdown and game_init again (the window stays); else
        game_shutdown and exit.
   Time: game_TargetFrameTime is the time of one update in milliseconds
   (1000 / UpdatesPerSecond). */

#ifndef GAME_H
#define GAME_H

#include "types.h"

#define GAME_VERSION "2.1.1 X11BALL" /* winmain::Version */

/* Flags of game_set_startup: the command line options of WinMain. */
#define GAME_DEMO 0x01       /* -demo: start the demo, not a game */
#define GAME_NOAUDIO 0x02    /* -noaudio */
#define GAME_RESET 0x04      /* -reset: all options to their defaults */
#define GAME_FULLSCREEN 0x08 /* -fullscreen */
#define GAME_QUICK 0x10      /* -quick: pb_quickFlag, no sounds loaded */

/* class winmain: public static data */
extern int game_single_step;      /* the game is paused */
extern int game_LaunchBallEnabled; /* menu state: Launch Ball */
extern int game_HighScoresEnabled; /* menu state: High Scores */
extern int game_DemoActive;        /* menu state: Demo (checked) */
/* New public state for the front end */
extern int game_RestartPending;              /* 1: init again after the quit */
extern double game_TargetFrameTime;   /* ms per update */
extern double game_UpdateToFrameRatio; /* updates per drawn frame (>= 1) */
extern int game_mouse_captured;       /* 1: the cheat ball follows the mouse */

/* Before the first game_init: the INI file (NULL: "x11ball.ini" in the
   current directory) and the GAME_ flags. game_init keeps a copy of
   iniPath. The flags GAME_RESET, GAME_DEMO and GAME_FULLSCREEN apply to
   the first game_init only. */
void game_set_startup(const char *iniPath, int flags);
/* WinMain without the window: options, the DAT file (searched in dataDir,
   then in the current directory; dataDir NULL or "": only the current
   directory; it ends with a path separator, for VMS a ']' or ':'), sound,
   pb_init, fullscrn_init, the table, then a new game or the demo. On an
   error it calls plat_message_box and returns 1; on success 0. */
int game_init(const char *dataDir);
/* game_init in two parts, in the order of WinMain, so that a test program
   can call them apart (game_load, srand, then pb_toggle_demo or
   game_new_game):
   game_load: everything up to and including pb_firsttime_setup and the
   fullscrn calls (set_screen_mode, window_size_changed). Returns 1 on an
   error (after plat_message_box), 0 on success.
   game_start: the start of play: pb_toggle_demo (demo 1) or
   pb_replay_level(0). */
int game_load(const char *dataDir);
void game_start(int demo);
/* The end of WinMain: sound, pb_uninit, options_uninit (writes the INI
   file). After a game_init that failed it only frees what was made. */
void game_shutdown(void);
/* One update of MainLoop: pb_frame(dtMilliSec), unless the game is paused
   or the time must not count (after a pause, a dialog, focus). */
void game_frame(float dtMilliSec);
/* RunDialogs(): the About box, the high score dialog and the "Exit the
   game?" question, each modal through plat.h. Returns 1 when one was
   shown. */
int game_run_dialogs(void);

/* class winmain: public static methods */
void game_end_pause(void);
void game_new_game(void);
/* pause(bool toggle = true) */
void game_pause(int toggle);
/* Restart(): sets game_RestartPending, then game_request_quit. */
void game_Restart(void);
void game_UpdateFrameRate(void);
/* HandleGameBinding(GameBindings binding, bool shortcut). Exit: with
   shortcut 1 it asks "Exit the game?" (at the next game_run_dialogs);
   with 0 it quits. */
void game_HandleGameBinding(int binding, int shortcut);
/* RequestQuit(): end_pause, fullscrn_shutdown, plat_request_quit. */
void game_request_quit(void);
/* OnMenuCommand for the Menu1 ids (options.h): Launch_Ball, High_Scores,
   Demo, OnePlayer..FourPlayers, About_Pinball, SoundStereo,
   WindowUniformScale, WindowIntegerScale, Prefer3DPBGameData,
   MaximumResolution, R640x480..R1024x768; New_Game, Pause_Resume_Game,
   Full_Screen, Sounds, Music, Show_Menu, Exit as the bindings. A cheat
   from the menu is pb_PushCheat(name). */
void game_menu_command(int menu1);

/* Input. key: an X11B_KEY_ code (options.h). Auto-repeated key presses
   must not come to game_key_down. In cheat mode game_key_down also does
   'O' (gray palette), 'Y' (no effect: no frame rate in the title), F1 (one
   frame of 10 ms) and F10 (single step). */
void game_key_down(int key);
void game_key_up(int key);
/* button: MouseButtonLeft/Middle/Right; x, y: window coordinates. Returns
   1 when the cheat ball capture starts (left button in cheat mode): the
   front end grabs the pointer until game_mouse_up(MouseButtonLeft). */
int game_mouse_down(int button, int x, int y);
void game_mouse_up(int button);
/* While game_mouse_captured, once each update before game_frame (as the
   C++ main loop read the cursor position each update, moved or not):
   x, y is the pointer, width, height the size of the window. Moves the
   ball (pb_ballset). Returns 1 when the pointer is at the window edge: the
   front end then warps it to *warpX, *warpY. */
int game_mouse_move(int x, int y, int width, int height, int *warpX, int *warpY);
/* FocusGained (gained 1) and FocusLost (gained 0). */
void game_focus(int gained);

#endif
