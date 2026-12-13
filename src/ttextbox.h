/* ttextbox.h - TTextBox: a text box of the table (info and mission text).
   ANSI C89. From TTextBox.h / TTextBox.cpp.

   The private TimerExpired, Draw, DrawSystemText and LayoutTextLine, and
   the private struct LayoutResult, are static in ttextbox.c. The text is
   drawn with the bitmap font of the game (score_msg_fontp), never with a
   system font. */

#ifndef TTEXTBOX_H
#define TTEXTBOX_H

#include "score.h"
#include "tpbcomp.h"
#include "ttbmsg.h"

struct TTextBox
{
	TPINBALLCOMPONENT_FIELDS
	int OffsetX;
	int OffsetY;
	int Width;
	int Height;
	int Timer;
	gdrv_bitmap8 *BgBmp;
	score_msg_font_type *Font;
	TTextBoxMessage *CurrentMessage;
	TTextBoxMessage *PreviousMessage;
};

extern const component_vtbl TTextBox_vtbl;
TTextBox *TTextBox_new(TPinballTable *table, int groupIndex);
void TTextBox_init(TTextBox *self, TPinballTable *table, int groupIndex);
void TTextBox_destroy(TPinballComponent *self);
int TTextBox_Message(TPinballComponent *self, int code, float value);
/* Clear(bool lowPriorityOnly = false) */
void TTextBox_Clear(TTextBox *self, int lowPriorityOnly);
/* Display(const char* text, float time, bool lowPriority = false) */
void TTextBox_Display(TTextBox *self, const char *text, float time, int lowPriority);

#endif
