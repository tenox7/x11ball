/* tsolotgt.h - TSoloTarget: a target. ANSI C89.
   From TSoloTarget.h / TSoloTarget.cpp. */

#ifndef TSOLOTGT_H
#define TSOLOTGT_H

#include "tcollcmp.h"

struct TSoloTarget
{
	TCOLLISIONCOMPONENT_FIELDS
	int Timer;
	float TimerTime;
	int SoundIndex4;
};

extern const component_vtbl TSoloTarget_vtbl;
TSoloTarget *TSoloTarget_new(TPinballTable *table, int groupIndex);
void TSoloTarget_init(TSoloTarget *self, TPinballTable *table, int groupIndex);
int TSoloTarget_Message(TPinballComponent *self, int code, float value);
void TSoloTarget_Collision(TCollisionComponent *self, TBall *ball, vector2 *nextPosition, vector2 *direction,
                           float distance, TEdgeSegment *edge);
void TSoloTarget_TimerExpired(int timerId, void *caller);

#endif
