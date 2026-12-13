/* tball.h - TBall: the ball. ANSI C89. From TBall.h / TBall.cpp.

   TBall derives from TCollisionComponent and from TEdgeSegment. In C it has
   the component fields first (so it casts to TPinballComponent * and
   TCollisionComponent *), then its edge part EdgeSeg. &ball->EdgeSeg is the
   ball as a TEdgeSegment *; BALL_FROM_EDGE(edge) gets the ball back. */

#ifndef TBALL_H
#define TBALL_H

#include "tcollcmp.h"
#include "tedgeseg.h"

struct TBall
{
	TCOLLISIONCOMPONENT_FIELDS
	TEdgeSegment EdgeSeg; /* vt = &TBall_edge_vtbl */
	vector3 Position;
	vector3 PrevPosition;
	vector3 Direction;
	float Speed;
	float RayMaxDistance;
	float TimeDelta;
	vector2 RampFieldForce;
	TCollisionComponent *CollisionComp;
	int CollisionMask;
	TEdgeSegment *Collisions[16];
	int EdgeCollisionCount;
	int EdgeCollisionResetFlag;
	vector3 CollisionOffset;
	int CollisionFlag;
	float Radius;
	int HasGroupFlag;
	int StuckCounter;
	int LastActiveTime;
	float VisualZArray[50];
	int CollisionDisabledFlag;
};

/* The TBall that holds the edge (edge->vt->kind == KIND_TBall). */
#define BALL_FROM_EDGE(edge) ((TBall *)((char *)(edge) - offsetof(TBall, EdgeSeg)))

extern const component_vtbl TBall_vtbl;
extern const edge_vtbl TBall_edge_vtbl;
TBall *TBall_new(TPinballTable *table, int groupIndex);
void TBall_init(TBall *self, TPinballTable *table, int groupIndex);
/* Component slot functions (destroy: TCollisionComponent_destroy) */
int TBall_Message(TPinballComponent *self, int code, float value);
vector2 TBall_get_coordinates(TPinballComponent *self);
/* Edge slot functions (destroy: TEdgeSegment_destroy, port_draw:
   TEdgeSegment_port_draw). self is &ball->EdgeSeg. place_in_grid does
   nothing. pb.c calls TBall_FindCollisionDistance(&ball->EdgeSeg, &ray). */
void TBall_place_in_grid(TEdgeSegment *self, RectF *aabb);
void TBall_EdgeCollision(TEdgeSegment *self, TBall *ball, float distance);
float TBall_FindCollisionDistance(TEdgeSegment *self, const ray_type *ray);
/* Non-virtual methods */
void TBall_Repaint(TBall *self);
void TBall_not_again(TBall *self, TEdgeSegment *edge);
int TBall_already_hit(const TBall *self, const TEdgeSegment *edge);
void TBall_Disable(TBall *self);
void TBall_throw_ball(TBall *self, vector3 *direction, float angleMult, float speedMult1, float speedMult2);

#endif
