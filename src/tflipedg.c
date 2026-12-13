/* tflipedg.c - TFlipperEdge: the moving collision edge of a flipper.
   Converted from TFlipperEdge.cpp of SpaceCadetPinball. */

#include "tflipedg.h"
#include "pb.h"
#include "tline.h"
#include "tpbtable.h"
#include "ttbllay.h"

const edge_vtbl TFlipperEdge_vtbl =
{
	KIND_TFlipperEdge,
	TEdgeSegment_destroy,
	TFlipperEdge_EdgeCollision,
	TFlipperEdge_port_draw,
	TFlipperEdge_place_in_grid,
	TFlipperEdge_FindCollDistance
};

TFlipperEdge *TFlipperEdge_new(TCollisionComponent *collComp, char *activeFlag, unsigned int collisionGroup,
                               TPinballTable *table, vector3 *origin, vector3 *vecT1, vector3 *vecT2,
                               float extendSpeed, float retractSpeed, float collMult, float elasticity,
                               float smoothness)
{
	TFlipperEdge *self = (TFlipperEdge *)xcalloc(sizeof(TFlipperEdge));
	TFlipperEdge_init(self, collComp, activeFlag, collisionGroup, table, origin, vecT1, vecT2, extendSpeed,
	                  retractSpeed, collMult, elasticity, smoothness);
	return self;
}

void TFlipperEdge_init(TFlipperEdge *self, TCollisionComponent *collComp, char *activeFlag,
                       unsigned int collisionGroup, TPinballTable *table, vector3 *origin, vector3 *vecT1,
                       vector3 *vecT2, float extendSpeed, float retractSpeed, float collMult, float elasticity,
                       float smoothness)
{
	vector3 crossProd, vecOriginT1, vecOriginT2;
	vector2 perpOriginT1Cc, perpOriginT1C;
	float dx, dy, distance1;

	TEdgeSegment_init((TEdgeSegment *)self, collComp, activeFlag, collisionGroup);
	self->vt = &TFlipperEdge_vtbl;

	/* Member initializers */
	self->FlipperFlag = MC_TFlipperNull;
	self->RotOrigin.X = 0;
	self->RotOrigin.Y = 0;
	self->AngleRemainder = 0;
	self->CurrentAngle = 0;
	self->CollisionLinePerp.X = 0;
	self->CollisionLinePerp.Y = 0;
	self->A1Src.X = 0;
	self->A1Src.Y = 0;
	self->A2Src.X = 0;
	self->A2Src.Y = 0;
	self->B1Src.X = 0;
	self->B1Src.Y = 0;
	self->B2Src.X = 0;
	self->B2Src.Y = 0;
	self->T1Src.X = 0;
	self->T1Src.Y = 0;
	self->T2Src.X = 0;
	self->T2Src.Y = 0;
	self->CollisionDirection.X = 0;
	self->CollisionDirection.Y = 0;
	self->NextBallPosition.X = 0;
	self->NextBallPosition.Y = 0;
	self->ControlPointDirtyFlag = 0;

	memset(&crossProd, 0, sizeof(crossProd));
	memset(&vecOriginT1, 0, sizeof(vecOriginT1));
	memset(&vecOriginT2, 0, sizeof(vecOriginT2));

	self->Elasticity = elasticity;
	self->Smoothness = smoothness;
	self->CollisionMult = collMult;

	self->T1Src.X = vecT1->X;
	self->T1Src.Y = vecT1->Y;
	self->T2Src.X = vecT2->X;
	self->T2Src.Y = vecT2->Y;
	self->RotOrigin.X = origin->X;
	self->RotOrigin.Y = origin->Y;

	self->CirclebaseRadius = origin->Z + table->CollisionCompOffset;
	self->CirclebaseRadiusMSq = self->CirclebaseRadius * 1.01f * (self->CirclebaseRadius * 1.01f);
	self->CirclebaseRadiusSq = self->CirclebaseRadius * self->CirclebaseRadius;

	self->CircleT1Radius = vecT1->Z + table->CollisionCompOffset;
	self->CircleT1RadiusMSq = self->CircleT1Radius * 1.01f * (self->CircleT1Radius * 1.01f);
	self->CircleT1RadiusSq = self->CircleT1Radius * self->CircleT1Radius;

	vecOriginT1.X = vecT1->X - origin->X;
	vecOriginT1.Y = vecT1->Y - origin->Y;
	vecOriginT1.Z = 0.0;
	maths_normalize_2d((vector2 *)&vecOriginT1);

	vecOriginT2.X = vecT2->X - origin->X;
	vecOriginT2.Y = vecT2->Y - origin->Y;
	vecOriginT2.Z = 0.0;
	maths_normalize_2d((vector2 *)&vecOriginT2);

	self->AngleMax = FACOS(maths_DotProduct((vector2 *)&vecOriginT1, (vector2 *)&vecOriginT2));
	maths_cross_v3(&vecOriginT1, &vecOriginT2, &crossProd);
	if (crossProd.Z < 0.0f)
		self->AngleMax = -self->AngleMax;

	self->FlipperFlag = MC_TFlipperNull;
	self->AngleDst = 0.0;

	/* 3DPB and FT have different formats for flipper speed:
	   3DPB: Time it takes for flipper to go from source to destination, in sec.
	   FT: Flipper movement speed, in radians per sec. */
	if (!pb_FullTiltMode)
	{
		float angleMax = FFABS(self->AngleMax);
		retractSpeed = angleMax / retractSpeed;
		extendSpeed = angleMax / extendSpeed;
	}
	self->ExtendSpeed = extendSpeed;
	self->RetractSpeed = retractSpeed;

	perpOriginT1Cc.X = -vecOriginT1.Y;
	perpOriginT1Cc.Y = vecOriginT1.X;
	self->A2Src.X = perpOriginT1Cc.X * self->CirclebaseRadius + origin->X;
	self->A2Src.Y = perpOriginT1Cc.Y * self->CirclebaseRadius + origin->Y;
	self->A1Src.X = perpOriginT1Cc.X * self->CircleT1Radius + vecT1->X;
	self->A1Src.Y = perpOriginT1Cc.Y * self->CircleT1Radius + vecT1->Y;

	perpOriginT1C.X = vecOriginT1.Y;
	perpOriginT1C.Y = -vecOriginT1.X;
	self->B1Src.X = perpOriginT1C.X * self->CirclebaseRadius + origin->X;
	self->B1Src.Y = perpOriginT1C.Y * self->CirclebaseRadius + origin->Y;
	self->B2Src.X = perpOriginT1C.X * self->CircleT1Radius + vecT1->X;
	self->B2Src.Y = perpOriginT1C.Y * self->CircleT1Radius + vecT1->Y;

	if (self->AngleMax < 0.0f)
	{
		vector2 tmp;
		tmp = self->A1Src;
		self->A1Src = self->B1Src;
		self->B1Src = tmp;
		tmp = self->A2Src;
		self->A2Src = self->B2Src;
		self->B2Src = tmp;
	}

	dx = vecT1->X - self->RotOrigin.X;
	dy = vecT1->Y - self->RotOrigin.Y;
	distance1 = FSQRT(dy * dy + dx * dx) + table->CollisionCompOffset + vecT1->Z;
	self->DistanceDiv = distance1;
	self->DistanceDivSq = distance1 * distance1;
	self->InvT1Radius = 1.0f / self->CircleT1Radius * 1.5f;

	if (self->AngleMax <= 0.0f)
	{
		self->ExtendSpeed = -self->ExtendSpeed;
	}
	else
	{
		self->RetractSpeed = -self->RetractSpeed;
	}
	TFlipperEdge_set_control_points(self, self->CurrentAngle);
}

void TFlipperEdge_port_draw(TEdgeSegment *edge)
{
	TFlipperEdge *self = (TFlipperEdge *)edge;
	TFlipperEdge_set_control_points(self, self->CurrentAngle);
}

float TFlipperEdge_FindCollDistance(TEdgeSegment *edge, const ray_type *ray)
{
	TFlipperEdge *self = (TFlipperEdge *)edge;
	ray_type dstRay;
	float distance;

	memset(&dstRay, 0, sizeof(dstRay));
	if (self->ControlPointDirtyFlag)
		TFlipperEdge_set_control_points(self, self->CurrentAngle);
	distance = maths_distance_to_flipper(self, ray, &dstRay);
	if (distance >= 1e9f)
		return 1e9f;

	self->NextBallPosition = dstRay.Origin;
	self->CollisionDirection = dstRay.Direction;
	return distance;
}

void TFlipperEdge_EdgeCollision(TEdgeSegment *edge, TBall *ball, float distance)
{
	TFlipperEdge *self = (TFlipperEdge *)edge;
	vector2 t1NextPos, t1RotOrigin;
	float crossProduct;
	int frontCollision;
	float dx, dy, distanceSq;

	(void)distance;

	if (self->FlipperFlag == MC_TFlipperNull)
	{
		maths_basic_collision(
			ball,
			&self->NextBallPosition,
			&self->CollisionDirection,
			self->Elasticity,
			self->Smoothness,
			1e9f,
			0);
		return;
	}

	t1NextPos.X = self->NextBallPosition.X - self->T1.X;
	t1NextPos.Y = self->NextBallPosition.Y - self->T1.Y;
	t1RotOrigin.X = self->RotOrigin.X - self->T1.X;
	t1RotOrigin.Y = self->RotOrigin.Y - self->T1.Y;
	crossProduct = maths_cross_v2(&t1RotOrigin, &t1NextPos);

	frontCollision = 0;
	if (crossProduct <= 0)
	{
		if (self->AngleMax > 0)
			frontCollision = 1;
	}
	else if (self->AngleMax <= 0)
	{
		frontCollision = 1;
	}

	if (self->FlipperFlag == MC_TFlipperRetract)
	{
		frontCollision ^= 1;
		self->CollisionLinePerp = self->LineB.PerpendicularC;
	}
	else
	{
		self->CollisionLinePerp = self->LineA.PerpendicularC;
	}

	dx = self->NextBallPosition.X - self->RotOrigin.X;
	dy = self->NextBallPosition.Y - self->RotOrigin.Y;
	distanceSq = dy * dy + dx * dx;
	if (frontCollision)
	{
		float boost = 0;
		float threshold;
		if (self->circlebase.RadiusSq * 1.01f < distanceSq)
		{
			float v21 = FFABS(self->MoveSpeed) * FSQRT(distanceSq / self->DistanceDivSq);
			float dot1 = maths_DotProduct(&self->CollisionLinePerp, &self->CollisionDirection);
			if (dot1 >= 0)
				boost = self->CollisionMult * dot1 * v21;
		}

		threshold = boost <= 0.0f ? 1e9f : -1.0f;
		maths_basic_collision(
			ball,
			&self->NextBallPosition,
			&self->CollisionDirection,
			self->Elasticity,
			self->Smoothness,
			threshold,
			boost);
	}
	else
	{
		float elasticity = self->Elasticity;
		if (self->circlebase.RadiusSq * 1.01f < distanceSq)
			elasticity = (1.0f - FSQRT(distanceSq / self->DistanceDivSq)) * self->Elasticity;
		maths_basic_collision(ball, &self->NextBallPosition, &self->CollisionDirection, elasticity,
		                      self->Smoothness, 1e9f, 0.0);
	}
}

void TFlipperEdge_place_in_grid(TEdgeSegment *edge, RectF *aabb)
{
	TFlipperEdge *self = (TFlipperEdge *)edge;
	float xMax, yMax, xMin, yMin, offset;

	xMax = max_f(max_f(self->T2Src.X + self->CircleT1Radius, self->T1Src.X + self->CircleT1Radius),
	             self->RotOrigin.X + self->CirclebaseRadius);
	yMax = max_f(max_f(self->T2Src.Y + self->CircleT1Radius, self->T1Src.Y + self->CircleT1Radius),
	             self->RotOrigin.Y + self->CirclebaseRadius);
	xMin = min_f(min_f(self->T2Src.X - self->CircleT1Radius, self->T1Src.X - self->CircleT1Radius),
	             self->RotOrigin.X - self->CirclebaseRadius);
	yMin = min_f(min_f(self->T2Src.Y - self->CircleT1Radius, self->T1Src.Y - self->CircleT1Radius),
	             self->RotOrigin.Y - self->CirclebaseRadius);

	if (aabb)
	{
		RectF box;
		box.XMax = xMax;
		box.YMax = yMax;
		box.XMin = xMin;
		box.YMin = yMin;
		RectF_Merge(aabb, box);
	}

	TTableLayer_edges_insert_square(yMin, xMin, yMax, xMax, (TEdgeSegment *)self, NULL);

	offset = 1.0f / self->InvT1Radius + pb_BallHalfRadius;
	self->XMin = xMin - offset;
	self->YMin = yMin - offset;
	self->XMax = xMax + offset;
	self->YMax = yMax + offset;
}

void TFlipperEdge_set_control_points(TFlipperEdge *self, float angle)
{
	float sinA, cosA;
	maths_SinCos(angle, &sinA, &cosA);
	self->A1 = self->A1Src;
	self->A2 = self->A2Src;
	self->B1 = self->B1Src;
	self->B2 = self->B2Src;
	self->T1 = self->T1Src;
	maths_RotatePt(&self->A1, sinA, cosA, &self->RotOrigin);
	maths_RotatePt(&self->A2, sinA, cosA, &self->RotOrigin);
	maths_RotatePt(&self->T1, sinA, cosA, &self->RotOrigin);
	maths_RotatePt(&self->B1, sinA, cosA, &self->RotOrigin);
	maths_RotatePt(&self->B2, sinA, cosA, &self->RotOrigin);
	maths_line_init(&self->LineA, self->A1.X, self->A1.Y, self->A2.X, self->A2.Y);
	maths_line_init(&self->LineB, self->B1.X, self->B1.Y, self->B2.X, self->B2.Y);
	self->circlebase.Center = self->RotOrigin;
	self->circlebase.RadiusSq = self->CirclebaseRadiusSq;
	self->circleT1.Center = self->T1;
	self->circleT1.RadiusSq = self->CircleT1RadiusSq;
	self->ControlPointDirtyFlag = 0;
}

float TFlipperEdge_flip_angle_delta(TFlipperEdge *self, float timeDelta)
{
	float deltaAngle;

	if (self->FlipperFlag == MC_TFlipperNull)
		return 0.0f;

	deltaAngle = self->MoveSpeed * timeDelta;
	if (FFABS(deltaAngle) > self->AngleRemainder)
		return self->AngleDst - self->CurrentAngle;
	return deltaAngle;
}

int TFlipperEdge_SetMotion(TFlipperEdge *self, int code)
{
	switch (code)
	{
	case MC_TFlipperExtend:
		self->AngleRemainder = FFABS(self->AngleMax - self->CurrentAngle);
		self->AngleDst = self->AngleMax;
		self->MoveSpeed = self->ExtendSpeed;
		break;
	case MC_TFlipperRetract:
		self->AngleRemainder = FFABS(self->CurrentAngle);
		self->AngleDst = 0.0f;
		self->MoveSpeed = self->RetractSpeed;
		break;
	case MC_Reset:
		self->AngleRemainder = 0.0f;
		self->AngleDst = 0.0f;
		break;
	default: break;
	}

	if (self->AngleRemainder == 0.0f)
		code = MC_TFlipperNull;

	self->FlipperFlag = code;
	return code;
}
