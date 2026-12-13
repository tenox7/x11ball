/* ttripwir.h - TTripwire: a rollover without a sprite. ANSI C89.
   From TTripwire.h / TTripwire.cpp. */

#ifndef TTRIPWIR_H
#define TTRIPWIR_H

#include "trollovr.h"

struct TTripwire
{
	TROLLOVER_FIELDS
};

extern const component_vtbl TTripwire_vtbl;
TTripwire *TTripwire_new(TPinballTable *table, int groupIndex);
void TTripwire_init(TTripwire *self, TPinballTable *table, int groupIndex);
void TTripwire_Collision(TCollisionComponent *self, TBall *ball, vector2 *nextPosition, vector2 *direction,
                         float distance, TEdgeSegment *edge);

#endif
