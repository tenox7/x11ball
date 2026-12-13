/* tcircle.h - TCircle: a round collision edge. ANSI C89.
   From TCircle.h / TCircle.cpp. */

#ifndef TCIRCLE_H
#define TCIRCLE_H

#include "tedgeseg.h"

struct TCircle
{
	TEDGESEGMENT_FIELDS
	circle_type Circle;
};

extern const edge_vtbl TCircle_vtbl;
TCircle *TCircle_new(TCollisionComponent *collComp, char *activeFlag, unsigned int collisionGroup,
                     vector2 *center, float radius);
void TCircle_init(TCircle *self, TCollisionComponent *collComp, char *activeFlag, unsigned int collisionGroup,
                  vector2 *center, float radius);
/* Slot functions (destroy and port_draw: the TEdgeSegment ones) */
float TCircle_FindCollisionDistance(TEdgeSegment *self, const ray_type *ray);
void TCircle_EdgeCollision(TEdgeSegment *self, TBall *ball, float distance);
void TCircle_place_in_grid(TEdgeSegment *self, RectF *aabb);

#endif
