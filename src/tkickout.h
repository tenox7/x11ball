/* tkickout.h - TKickout: a hole that holds the ball, then throws it out.
   ANSI C89. From TKickout.h / TKickout.cpp. */

#ifndef TKICKOUT_H
#define TKICKOUT_H

#include "maths.h"
#include "tcollcmp.h"
#include "tedgemgr.h"

struct TKickout
{
	TCOLLISIONCOMPONENT_FIELDS
	int BallCaputeredFlag;
	int NotSomeFlag;
	int Timer;
	float TimerTime1;
	float TimerTime2;
	float CollisionBallSetZ;
	TBall *Ball;
	float FieldMult;
	circle_type Circle;
	float OriginalBallZ;
	vector3 BallThrowDirection;
	float ThrowAngleMult;
	float ThrowSpeedMult1;
	float ThrowSpeedMult2;
	field_effect_type Field;
};

extern const component_vtbl TKickout_vtbl;
TKickout *TKickout_new(TPinballTable *table, int groupIndex, int someFlag);
void TKickout_init(TKickout *self, TPinballTable *table, int groupIndex, int someFlag);
int TKickout_Message(TPinballComponent *self, int code, float value);
void TKickout_Collision(TCollisionComponent *self, TBall *ball, vector2 *nextPosition, vector2 *direction,
                        float distance, TEdgeSegment *edge);
int TKickout_FieldEffect(TCollisionComponent *self, TBall *ball, vector2 *vecDst);
void TKickout_TimerExpired(int timerId, void *caller);
void TKickout_ResetTimerExpired(int timerId, void *caller);

#endif
