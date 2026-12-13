/* tlightro.h - TLightRollover: a rollover with a lamp. ANSI C89.
   From TLightRollover.h / TLightRollover.cpp. */

#ifndef TLIGHTRO_H
#define TLIGHTRO_H

#include "trollovr.h"

struct TLightRollover
{
	TROLLOVER_FIELDS
	float FloatArr;
	int Timer;
};

extern const component_vtbl TLightRollover_vtbl;
TLightRollover *TLightRollover_new(TPinballTable *table, int groupIndex);
void TLightRollover_init(TLightRollover *self, TPinballTable *table, int groupIndex);
int TLightRollover_Message(TPinballComponent *self, int code, float value);
void TLightRollover_Collision(TCollisionComponent *self, TBall *ball, vector2 *nextPosition, vector2 *direction,
                              float distance, TEdgeSegment *edge);
void TLightRollover_delay_expired(int timerId, void *caller);

#endif
