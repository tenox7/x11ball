/* ttimer.h - TTimer: a timer of the table. ANSI C89. From TTimer.h / TTimer.cpp. */

#ifndef TTIMER_H
#define TTIMER_H

#include "tpbcomp.h"

struct TTimer
{
	TPINBALLCOMPONENT_FIELDS
	int Timer;
};

extern const component_vtbl TTimer_vtbl;
TTimer *TTimer_new(TPinballTable *table, int groupIndex);
void TTimer_init(TTimer *self, TPinballTable *table, int groupIndex);
int TTimer_Message(TPinballComponent *self, int code, float value);
void TTimer_TimerExpired(int timerId, void *caller);

#endif
