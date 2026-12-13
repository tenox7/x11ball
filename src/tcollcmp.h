/* tcollcmp.h - TCollisionComponent: a component with collision edges.
   ANSI C89. From TCollisionComponent.h / TCollisionComponent.cpp. */

#ifndef TCOLLCMP_H
#define TCOLLCMP_H

#include "tpbcomp.h"
#include "tedgeseg.h"

/* EdgeList: std::vector<TEdgeSegment *>, a ptrvec of TEdgeSegment *. The
   destroy deletes the edges (edge_delete) and frees the list. */
#define TCOLLISIONCOMPONENT_FIELDS TPINBALLCOMPONENT_FIELDS \
	ptrvec EdgeList; \
	float Elasticity; \
	float Smoothness; \
	float Boost; \
	float Threshold; \
	int SoftHitSoundId; \
	int HardHitSoundId; \
	RectF AABB;

struct TCollisionComponent
{
	TCOLLISIONCOMPONENT_FIELDS
};

/* TCollisionComponent(table, groupIndex, createWall). Only a base: no _new.
   Its vtbl is for the time its init runs. */
extern const component_vtbl TCollisionComponent_vtbl;
void TCollisionComponent_init(TCollisionComponent *self, TPinballTable *table, int groupIndex, int createWall);
/* Slot functions */
void TCollisionComponent_destroy(TPinballComponent *self);
void TCollisionComponent_port_draw(TPinballComponent *self);
void TCollisionComponent_Collision(TCollisionComponent *self, TBall *ball, vector2 *nextPosition,
                                   vector2 *direction, float distance, TEdgeSegment *edge);
int TCollisionComponent_FieldEffect(TCollisionComponent *self, TBall *ball, vector2 *vecDst);
/* bool DefaultCollision(ball, nextPosition, direction) */
int TCollisionComponent_DefaultColl(TCollisionComponent *self, TBall *ball, vector2 *nextPosition,
                                    vector2 *direction);

#endif
