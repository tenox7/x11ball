/* tplunger.h - TPlunger: the plunger. ANSI C89. From TPlunger.h / TPlunger.cpp. */

#ifndef TPLUNGER_H
#define TPLUNGER_H

#include "tcollcmp.h"

/* The fields PullbackTimer_ and BallFeedTimer_ keep their C++ names; the
   functions TPlunger_PullbackTimer and TPlunger_BallFeedTimer are the
   static methods. */
struct TPlunger
{
	TCOLLISIONCOMPONENT_FIELDS
	int PullbackTimer_;
	int BallFeedTimer_;
	float MaxPullback;
	float PullbackIncrement;
	float PullbackDelay;
	int SoundIndexP1;
	int SoundIndexP2;
	int PullbackStartedFlag;
	int SomeCounter;
};

extern const component_vtbl TPlunger_vtbl;
TPlunger *TPlunger_new(TPinballTable *table, int groupIndex);
void TPlunger_init(TPlunger *self, TPinballTable *table, int groupIndex);
void TPlunger_Collision(TCollisionComponent *self, TBall *ball, vector2 *nextPosition, vector2 *direction,
                        float distance, TEdgeSegment *edge);
int TPlunger_Message(TPinballComponent *self, int code, float value);
void TPlunger_BallFeedTimer(int timerId, void *caller);
void TPlunger_PullbackTimer(int timerId, void *caller);
void TPlunger_ReleasedTimer(int timerId, void *caller);

#endif
