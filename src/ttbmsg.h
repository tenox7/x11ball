/* ttbmsg.h - TTextBoxMessage: one message in the queue of a TTextBox.
   ANSI C89. From TTextBoxMessage.h / TTextBoxMessage.cpp. */

#ifndef TTBMSG_H
#define TTBMSG_H

#include "types.h"

/* Text: a copy of the text (xmalloc), freed by the destroy. NULL when the
   C++ new char[] failed (never in C: xmalloc stops the program). */
struct TTextBoxMessage
{
	TTextBoxMessage *NextMessage;
	char *Text;
	float Time;
	int EndTicks;
	int LowPriority;
};

/* Not a component: _new, _init, _destroy, _delete. */
TTextBoxMessage *TTextBoxMessage_new(const char *text, float time, int lowPriority);
void TTextBoxMessage_init(TTextBoxMessage *self, const char *text, float time, int lowPriority);
void TTextBoxMessage_destroy(TTextBoxMessage *self);
void TTextBoxMessage_delete(TTextBoxMessage *self); /* destroy, then free; NULL is ok */
float TTextBoxMessage_TimeLeft(const TTextBoxMessage *self);
void TTextBoxMessage_Refresh(TTextBoxMessage *self, float time);

#endif
