/* tflipedg.h - TFlipperEdge: the moving collision edge of a flipper.
   ANSI C89. From TFlipperEdge.h / TFlipperEdge.cpp. */

#ifndef TFLIPEDG_H
#define TFLIPEDG_H

#include "tedgeseg.h"

struct TFlipperEdge
{
	TEDGESEGMENT_FIELDS
	int FlipperFlag; /* MessageCode */
	float Elasticity;
	float Smoothness;
	vector2 RotOrigin;
	float CirclebaseRadius;
	float CircleT1Radius;
	float CirclebaseRadiusSq;
	float CircleT1RadiusSq;
	float CirclebaseRadiusMSq;
	float CircleT1RadiusMSq;
	float AngleMax;
	float AngleRemainder;
	float AngleDst;
	float CurrentAngle;
	vector2 CollisionLinePerp;
	vector2 A1Src;
	vector2 A2Src;
	vector2 B1Src;
	vector2 B2Src;
	float CollisionMult;
	vector2 T1Src;
	vector2 T2Src;
	float DistanceDiv, DistanceDivSq;
	vector2 CollisionDirection;
	float ExtendSpeed;
	float RetractSpeed;
	float MoveSpeed;
	vector2 NextBallPosition;
	vector2 A1, A2, B1, B2, T1;
	line_type LineA, LineB;
	circle_type circlebase, circleT1;
	float InvT1Radius;
	float YMin, YMax, XMin, XMax;
	int ControlPointDirtyFlag;
};

extern const edge_vtbl TFlipperEdge_vtbl;
TFlipperEdge *TFlipperEdge_new(TCollisionComponent *collComp, char *activeFlag, unsigned int collisionGroup,
                               TPinballTable *table, vector3 *origin, vector3 *vecT1, vector3 *vecT2,
                               float extendSpeed, float retractSpeed, float collMult, float elasticity,
                               float smoothness);
void TFlipperEdge_init(TFlipperEdge *self, TCollisionComponent *collComp, char *activeFlag,
                       unsigned int collisionGroup, TPinballTable *table, vector3 *origin, vector3 *vecT1,
                       vector3 *vecT2, float extendSpeed, float retractSpeed, float collMult, float elasticity,
                       float smoothness);
/* Slot functions (destroy: the TEdgeSegment one) */
void TFlipperEdge_port_draw(TEdgeSegment *self);
float TFlipperEdge_FindCollDistance(TEdgeSegment *self, const ray_type *ray); /* FindCollisionDistance */
void TFlipperEdge_EdgeCollision(TEdgeSegment *self, TBall *ball, float distance);
void TFlipperEdge_place_in_grid(TEdgeSegment *self, RectF *aabb);
/* Non-virtual methods */
void TFlipperEdge_set_control_points(TFlipperEdge *self, float angle);
float TFlipperEdge_flip_angle_delta(TFlipperEdge *self, float timeDelta); /* flipper_angle_delta */
int TFlipperEdge_SetMotion(TFlipperEdge *self, int code);

#endif
