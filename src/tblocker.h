/* tblocker.h - TBlocker: a wall that opens and closes. ANSI C89.
   From TBlocker.h / TBlocker.cpp. */

#ifndef TBLOCKER_H
#define TBLOCKER_H

#include "tcollcmp.h"

struct TBlocker
{
	TCOLLISIONCOMPONENT_FIELDS
	int InitialDuration;
	int ExtendedDuration;
	int Timer;
	int SoundIndex4;
	int SoundIndex3;
};

extern const component_vtbl TBlocker_vtbl;
TBlocker *TBlocker_new(TPinballTable *table, int groupIndex);
void TBlocker_init(TBlocker *self, TPinballTable *table, int groupIndex);
int TBlocker_Message(TPinballComponent *self, int code, float value);
void TBlocker_TimerExpired(int timerId, void *caller);

#endif
