/* twall.h - TWall: a wall. ANSI C89. From TWall.h / TWall.cpp. */

#ifndef TWALL_H
#define TWALL_H

#include "tcollcmp.h"

struct TWall
{
	TCOLLISIONCOMPONENT_FIELDS
	int Timer;
};

extern const component_vtbl TWall_vtbl;
TWall *TWall_new(TPinballTable *table, int groupIndex);
void TWall_init(TWall *self, TPinballTable *table, int groupIndex);
int TWall_Message(TPinballComponent *self, int code, float value);
void TWall_Collision(TCollisionComponent *self, TBall *ball, vector2 *nextPosition, vector2 *direction,
                     float distance, TEdgeSegment *edge);
void TWall_TimerExpired(int timerId, void *caller);

#endif
