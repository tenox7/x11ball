/* toneway.h - TOneway: a wall that the ball passes in one direction only.
   ANSI C89. From TOneway.h / TOneway.cpp. */

#ifndef TONEWAY_H
#define TONEWAY_H

#include "tcollcmp.h"

struct TOneway
{
	TCOLLISIONCOMPONENT_FIELDS
	TLine *Line;
};

extern const component_vtbl TOneway_vtbl;
TOneway *TOneway_new(TPinballTable *table, int groupIndex);
void TOneway_init(TOneway *self, TPinballTable *table, int groupIndex);
void TOneway_Collision(TCollisionComponent *self, TBall *ball, vector2 *nextPosition, vector2 *direction,
                       float distance, TEdgeSegment *edge);

#endif
