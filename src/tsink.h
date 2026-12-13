/* tsink.h - TSink: a hole that sends the ball to another place. ANSI C89.
   From TSink.h / TSink.cpp. */

#ifndef TSINK_H
#define TSINK_H

#include "maths.h"
#include "tcollcmp.h"

struct TSink
{
	TCOLLISIONCOMPONENT_FIELDS
	float TimerTime;
	vector2 BallPosition;
	vector3 BallThrowDirection;
	float ThrowAngleMult;
	float ThrowSpeedMult1;
	float ThrowSpeedMult2;
	int SoundIndex4;
	int SoundIndex3;
	int PlayerMessagefieldBackup[4];
};

extern const component_vtbl TSink_vtbl;
TSink *TSink_new(TPinballTable *table, int groupIndex);
void TSink_init(TSink *self, TPinballTable *table, int groupIndex);
int TSink_Message(TPinballComponent *self, int code, float value);
void TSink_Collision(TCollisionComponent *self, TBall *ball, vector2 *nextPosition, vector2 *direction,
                     float distance, TEdgeSegment *edge);
void TSink_TimerExpired(int timerId, void *caller);

#endif
