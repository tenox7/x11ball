/* tkickbck.h - TKickback: a kicker that throws the ball back. ANSI C89.
   From TKickback.h / TKickback.cpp. */

#ifndef TKICKBCK_H
#define TKICKBCK_H

#include "tcollcmp.h"

struct TKickback
{
	TCOLLISIONCOMPONENT_FIELDS
	float TimerTime;
	float TimerTime2;
	int Timer;
	int KickActiveFlag;
};

extern const component_vtbl TKickback_vtbl;
TKickback *TKickback_new(TPinballTable *table, int groupIndex);
void TKickback_init(TKickback *self, TPinballTable *table, int groupIndex);
int TKickback_Message(TPinballComponent *self, int code, float value);
void TKickback_Collision(TCollisionComponent *self, TBall *ball, vector2 *nextPosition, vector2 *direction,
                         float distance, TEdgeSegment *edge);
void TKickback_TimerExpired(int timerId, void *caller);

#endif
