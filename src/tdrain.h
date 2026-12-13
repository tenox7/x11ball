/* tdrain.h - TDrain: the drain under the flippers. ANSI C89.
   From TDrain.h / TDrain.cpp. */

#ifndef TDRAIN_H
#define TDRAIN_H

#include "tcollcmp.h"

struct TDrain
{
	TCOLLISIONCOMPONENT_FIELDS
	float TimerTime;
	int Timer;
};

extern const component_vtbl TDrain_vtbl;
TDrain *TDrain_new(TPinballTable *table, int groupIndex);
void TDrain_init(TDrain *self, TPinballTable *table, int groupIndex);
int TDrain_Message(TPinballComponent *self, int code, float value);
void TDrain_Collision(TCollisionComponent *self, TBall *ball, vector2 *nextPosition, vector2 *direction,
                      float distance, TEdgeSegment *edge);
void TDrain_TimerCallback(int timerId, void *caller);

#endif
