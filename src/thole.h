/* thole.h - THole: a hole that catches the ball. ANSI C89.
   From THole.h / THole.cpp. */

#ifndef THOLE_H
#define THOLE_H

#include "tcollcmp.h"
#include "tcircle.h"
#include "tedgemgr.h"

struct THole
{
	TCOLLISIONCOMPONENT_FIELDS
	int BallCapturedFlag;
	int BallCapturedSecondStage;
	int Timer;
	float Unknown3;
	float Unknown4;
	float GravityMult;
	float ZSetValue;
	int CollisionMask;
	float GravityPull;
	circle_type Circle;
	field_effect_type Field;
};

extern const component_vtbl THole_vtbl;
THole *THole_new(TPinballTable *table, int groupIndex);
void THole_init(THole *self, TPinballTable *table, int groupIndex);
int THole_Message(TPinballComponent *self, int code, float value);
void THole_Collision(TCollisionComponent *self, TBall *ball, vector2 *nextPosition, vector2 *direction,
                     float distance, TEdgeSegment *edge);
int THole_FieldEffect(TCollisionComponent *self, TBall *ball, vector2 *vecDst);
void THole_TimerExpired(int timerId, void *caller);

#endif
