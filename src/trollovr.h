/* trollovr.h - TRollover: a rollover switch. ANSI C89.
   From TRollover.h / TRollover.cpp. */

#ifndef TROLLOVR_H
#define TROLLOVR_H

#include "tcollcmp.h"

#define TROLLOVER_FIELDS TCOLLISIONCOMPONENT_FIELDS \
	char RolloverFlag;

struct TRollover
{
	TROLLOVER_FIELDS
};

extern const component_vtbl TRollover_vtbl;
/* TRollover(table, groupIndex): the public constructor. */
TRollover *TRollover_new(TPinballTable *table, int groupIndex);
void TRollover_init(TRollover *self, TPinballTable *table, int groupIndex);
/* TRollover(table, groupIndex, createWall): the protected constructor, for
   TLightRollover and TTripwire. It sets vt to TRollover_vtbl. */
void TRollover_init_base(TRollover *self, TPinballTable *table, int groupIndex, int createWall);
int TRollover_Message(TPinballComponent *self, int code, float value);
void TRollover_Collision(TCollisionComponent *self, TBall *ball, vector2 *nextPosition, vector2 *direction,
                         float distance, TEdgeSegment *edge);
void TRollover_build_walls(TRollover *self, int groupIndex);
void TRollover_TimerExpired(int timerId, void *caller);

#endif
