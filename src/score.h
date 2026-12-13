/* score.h - the score displays and the message font. ANSI C89.
   From score.h / score.cpp. */

#ifndef SCORE_H
#define SCORE_H

#include "gdrv.h"

struct scoreStruct
{
	int Score;
	int DirtyFlag;
	gdrv_bitmap8 *BackgroundBmp;
	int OffsetX;
	int OffsetY;
	int Width;
	int Height;
	gdrv_bitmap8 *CharBmp[10];
};

/* Chars[c]: the bitmap of character c (32..127), or NULL. */
struct score_msg_font_type
{
	int GapWidth;
	int Height;
	gdrv_bitmap8 *Chars[128];
};

/* class score. A scoreStruct is freed with free() (C++ delete). */
extern score_msg_font_type *score_msg_fontp;
int score_init(void);
scoreStruct *score_create(const char *fieldName, gdrv_bitmap8 *renderBgBmp);
scoreStruct *score_dup(scoreStruct *score, int scoreIndex);
void score_load_msg_font(const char *lpName);
void score_unload_msg_font(void);
void score_erase(scoreStruct *score, int blitFlag);
void score_set(scoreStruct *score, int value);
void score_update(scoreStruct *score);
/* str has room for 36 characters */
void score_string_format(int score, char *str);

#endif
