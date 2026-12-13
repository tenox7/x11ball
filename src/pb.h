/* pb.h - the game: data loading, frames, input, game modes. ANSI C89.
   From pb.h / pb.cpp. */

#ifndef PB_H
#define PB_H

#include "gdrv.h"
#include "highscor.h"
#include "options.h"

enum GameModes
{
	GameModes_InGame = 1,
	GameModes_GameOver = 2
};

/* class pb: static data. demo_mode, IdleTimerMs and BallToBallCollision
   (private) are static in pb.c. */
extern int pb_time_ticks;
extern float pb_time_now;
extern float pb_time_next;
extern float pb_time_ticks_remainder;
extern float pb_BallMaxSpeed;
extern float pb_BallHalfRadius;
extern float pb_BallToBallCollisionDistance;
extern int pb_game_mode; /* GameModes */
extern int pb_cheat_mode;
extern int pb_CreditsActive;
extern DatFile *pb_record_table;
extern TPinballTable *pb_MainTable;
extern int pb_FullTiltMode;
extern int pb_FullTiltDemoMode;
/* std::string DatFileName, BasePath: xstrdup copies (NULL before
   pb_SelectDatFile). BasePath ends with a path separator, or is "". */
extern char *pb_DatFileName;
extern char *pb_BasePath;
extern ColorRgba pb_TextBoxColor; /* COLORREF */
extern int pb_quickFlag;
extern TTextBox *pb_InfoTextBox;
extern TTextBox *pb_MissTextBox;

/* class pb: static methods */
int pb_init(void);
int pb_uninit(void);
/* SelectDatFile(const std::vector<const char*>& dataSearchPaths): count
   paths; a path is a folder that ends with a separator, or "" (the current
   directory). */
void pb_SelectDatFile(const char **dataSearchPaths, int count);
void pb_reset_table(void);
void pb_firsttime_setup(void);
void pb_mode_change(int mode); /* GameModes */
void pb_toggle_demo(void);
void pb_replay_level(int demoMode);
void pb_ballset(float dx, float dy);
void pb_frame(float dtMilliSec);
void pb_timed_frame(float timeDelta);
void pb_pause_continue(void);
void pb_loose_focus(void);
void pb_InputUp(GameInput input);
void pb_InputDown(GameInput input);
void pb_launch_ball(void);
void pb_end_game(void);
void pb_high_scores(void);
void pb_tilt_no_more(void);
int pb_chk_highscore(void);
/* PushCheat(const std::string& cheat) */
void pb_PushCheat(const char *cheat);
/* get_rc_string(Msg uID) */
const char *pb_get_rc_string(int uID);
/* get_rc_int(Msg uID, int* dst) */
int pb_get_rc_int(int uID, int *dst);
/* make_path_name(fileName): BasePath + fileName, from xmalloc; the caller
   frees it. */
char *pb_make_path_name(const char *fileName);
/* ShowMessageBox(UINT flags, title, message): plat_message_box(title,
   message). The flags are gone. */
void pb_ShowMessageBox(const char *title, const char *message);

#endif
