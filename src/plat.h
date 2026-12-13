/* plat.h - what the game asks of the front end (X11, VMS, ...). ANSI C89.
   New. The front end implements these functions; the game calls them.
   They replace the Win32 calls of the C++ game (MessageBox, SetWindowText,
   the high score dialog, PostQuitMessage, the full screen window). */

#ifndef PLAT_H
#define PLAT_H

#include "types.h"

/* MessageBox with an OK button. Modal: returns when the user closed it.
   The text may have '\n'. May be called before the window exists (then
   it prints to stderr). */
void plat_message_box(const char *title, const char *text);
/* A question with OK and Cancel ("Exit the game?"). Modal. Returns 1 for
   OK. */
int plat_confirm(const char *title, const char *text);
/* The window title (SetWindowText). */
void plat_set_title(const char *text);
/* The high score dialog (IDD_HIGHSCORES). Modal. Texts: Msg_HIGHSCORES_*,
   Msg_GenericOk, Msg_GenericCancel (pb_get_rc_string). It shows 5 rows:
   rank, name, score (score_string_format; cleared rows have Score -999).
   position -1: the rows are high_score_highscore_table[0..4], no name.
   position 0..4: row position is the new score (score points) with an
   edit field for the name; the rows above are table[row], the rows below
   table[row - 1]. name (nameSize bytes with the 0) holds the default name;
   on OK the front end writes the typed name into it. The Clear button
   asks plat_confirm(Msg_HIGHSCORES_Caption, Msg_STRING141); on OK it calls
   high_score_clear_table and shows the rows again. high_score.c puts the
   name in the table after OK. Returns 1 for OK, 0 for Cancel. */
int plat_high_score_dialog(int position, char *name, int nameSize, int score);
/* The game wants to end (window closed, Exit). The front end leaves its
   loop after the current event, then calls game_shutdown. */
void plat_request_quit(void);
/* Full screen on (1) or off (0). The front end then gives the new size
   with fullscrn_SetWindowSize. */
void plat_set_fullscreen(int on);

#endif
