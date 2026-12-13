/* highscor.h - the high score table. ANSI C89.
   From high_score.h / high_score.cpp.

   The table is kept in the options (x11ball.ini, keys "0.Name",
   "0.Score" ... "Verification"). The Win32 dialog is gone:
   high_score_RenderDialog asks the front end with plat_high_score_dialog. */

#ifndef HIGHSCOR_H
#define HIGHSCOR_H

#include "types.h"

struct high_score_struct
{
	char Name[32];
	int Score;
};

struct high_score_entry
{
	high_score_struct Entry;
	int Position;
};

/* class high_score. The private dlg_enter_name, DlgData, ShowDialog,
   ScoreQueue (std::vector: a pointer and a count) and place_new_score_into
   are static in highscor.c. */
extern high_score_struct high_score_highscore_table[5];

int high_score_read(void);
int high_score_write(void);
int high_score_get_score_position(int score);
/* show_high_score_dialog(): the dialog shows at the next RenderDialog. */
void high_score_show_dialog(void);
/* show_and_set_high_score_dialog(score): a new score, for the name entry. */
void high_score_show_and_set_dialog(high_score_entry score);
/* RenderHighScoreDialog(): when a dialog was asked for, calls
   plat_high_score_dialog for each new score in the queue (or once to show
   the table), and puts the names in the table. Returns 1 when a dialog was
   shown. game_run_dialogs calls it. */
int high_score_RenderDialog(void);
/* clear_table() (private in C++): public, for the Clear button of the
   front end's dialog. */
void high_score_clear_table(void);

#endif
