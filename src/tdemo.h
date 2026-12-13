/* tdemo.h - TDemo: plays the table in demo mode. ANSI C89.
   From TDemo.h / TDemo.cpp. */

#ifndef TDEMO_H
#define TDEMO_H

#include "tcollcmp.h"

struct TDemo
{
	TCOLLISIONCOMPONENT_FIELDS
	float FlipTimerTime1;
	float FlipTimerTime2;
	float UnFlipTimerTime1;
	float UnFlipTimerTime2;
	int FlipLeftFlag;
	int FlipRightFlag;
	int FlipLeftTimer;
	int FlipRightTimer;
	int PlungerFlag;
	int RestartGameTimer;
	TEdgeSegment *Edge1;
	TEdgeSegment *Edge2;
	TEdgeSegment *Edge3;
};

extern const component_vtbl TDemo_vtbl;
TDemo *TDemo_new(TPinballTable *table, int groupIndex);
void TDemo_init(TDemo *self, TPinballTable *table, int groupIndex);
int TDemo_Message(TPinballComponent *self, int code, float value);
void TDemo_Collision(TCollisionComponent *self, TBall *ball, vector2 *nextPosition, vector2 *direction,
                     float distance, TEdgeSegment *edge);
void TDemo_PlungerRelease(int timerId, void *caller);
void TDemo_UnFlipRight(int timerId, void *caller);
void TDemo_UnFlipLeft(int timerId, void *caller);
void TDemo_FlipRight(int timerId, void *caller);
void TDemo_FlipLeft(int timerId, void *caller);
void TDemo_NewGameRestartTimer(int timerId, void *caller);

#endif
