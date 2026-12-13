/* tramp.c - TRamp: a ramp. Converted from TRamp.cpp of
   SpaceCadetPinball. */

#include "tramp.h"
#include "control.h"
#include "loader.h"
#include "tball.h"
#include "tedgeseg.h"
#include "tline.h"
#include "tpbtable.h"
#include "ttbllay.h"

const component_vtbl TRamp_vtbl =
{
	KIND_TRamp,
	1,
	TCollisionComponent_destroy,
	TPinballComponent_Message,
	TRamp_port_draw,
	TPinballComponent_get_coords,
	TRamp_Collision,
	TRamp_FieldEffect,
	NULL
};

TRamp *TRamp_new(TPinballTable *table, int groupIndex)
{
	TRamp *self = (TRamp *)xcalloc(sizeof(TRamp));
	TRamp_init(self, table, groupIndex);
	return self;
}

void TRamp_init(TRamp *self, TPinballTable *table, int groupIndex)
{
	visualStruct visual;
	vector2 wall1End, wall1Start, wall2Start, wall2End;
	float *floatArr3Plane;
	float *wall0Arr, *wall1Arr, *wall2Arr;
	int wall0CollisionGroup;
	wall_point_type *wall0Pts;
	int wall1Enabled, wall2Enabled;
	float xMin, yMin, yMax, xMax;
	float x1, y1, x0, y0;
	int index;

	TCollisionComponent_init((TCollisionComponent *)self, table, groupIndex, 0);
	self->vt = &TRamp_vtbl;

	/* Member initializers */
	memset(&self->Field, 0, sizeof(self->Field));

	memset(&visual, 0, sizeof(visual));
	memset(&wall1End, 0, sizeof(wall1End));
	memset(&wall1Start, 0, sizeof(wall1Start));
	memset(&wall2Start, 0, sizeof(wall2Start));
	memset(&wall2End, 0, sizeof(wall2End));

	self->MessageField = 0;
	self->UnusedBaseFlag = 1;
	loader_query_visual(groupIndex, 0, &visual);
	self->CollisionGroup = visual.CollisionGroup;

	self->BallFieldMult = loader_query_float_attr_def(groupIndex, 0, 701, 0.2f);
	self->BallZOffsetFlag = (int)loader_query_float_attr_def(groupIndex, 0, 1305, 0) != 0;

	floatArr3Plane = loader_query_float_attribute(groupIndex, 0, 1300);
	self->RampPlaneCount = (int)FFLOOR(*floatArr3Plane);
	self->RampPlane = (ramp_plane_type *)(floatArr3Plane + 1);

	wall0Arr = loader_query_float_attribute(groupIndex, 0, 1303);
	wall0CollisionGroup = 1 << (int)FFLOOR(wall0Arr[0]);
	wall0Pts = (wall_point_type *)(wall0Arr + 2);
	self->Line1 = (TEdgeSegment *)TLine_new_v((TCollisionComponent *)self, &self->ActiveFlag, wall0CollisionGroup,
	                                          &wall0Pts->Pt1, &wall0Pts->Pt0);
	self->Line1->WallValue = NULL;
	EDGE_PLACE_IN_GRID(self->Line1, &self->AABB);
	ptrvec_push(&self->EdgeList, self->Line1);

	wall1Arr = loader_query_float_attribute(groupIndex, 0, 1301);
	self->Wall1CollisionGroup = 1 << (int)FFLOOR(wall1Arr[0]);
	wall1Enabled = (int)FFLOOR(wall1Arr[1]);
	self->Wall1BallOffset = wall1Arr[7];
	maths_find_closest_edge(
		self->RampPlane,
		self->RampPlaneCount,
		(wall_point_type *)(wall1Arr + 3),
		&wall1End,
		&wall1Start);

	self->Line2 = (TEdgeSegment *)TLine_new_v((TCollisionComponent *)self, &self->ActiveFlag, self->CollisionGroup,
	                                          &wall1Start, &wall1End);
	self->Line2->WallValue = NULL;
	EDGE_PLACE_IN_GRID(self->Line2, &self->AABB);
	ptrvec_push(&self->EdgeList, self->Line2);

	wall2Arr = loader_query_float_attribute(groupIndex, 0, 1302);
	self->Wall2CollisionGroup = 1 << (int)FFLOOR(wall2Arr[0]);
	wall2Enabled = (int)FFLOOR(wall2Arr[1]);
	self->Wall2BallOffset = wall2Arr[7];
	maths_find_closest_edge(
		self->RampPlane,
		self->RampPlaneCount,
		(wall_point_type *)(wall2Arr + 3),
		&wall2End,
		&wall2Start);

	self->Line3 = (TEdgeSegment *)TLine_new_v((TCollisionComponent *)self, &self->ActiveFlag, self->CollisionGroup,
	                                          &wall2Start, &wall2End);
	self->Line3->WallValue = NULL;
	EDGE_PLACE_IN_GRID(self->Line3, &self->AABB);
	ptrvec_push(&self->EdgeList, self->Line3);


	xMin = 1000000000.0f;
	yMin = 1000000000.0f;
	yMax = -1000000000.0f;
	xMax = -1000000000.0f;
	for (index = 0; index < self->RampPlaneCount; index++)
	{
		ramp_plane_type *plane = &self->RampPlane[index];
		vector2 *pointOrder[4];
		int pt;

		pointOrder[0] = &plane->V1;
		pointOrder[1] = &plane->V2;
		pointOrder[2] = &plane->V3;
		pointOrder[3] = &plane->V1;

		xMin = min_f(min_f(min_f(plane->V3.X, plane->V1.X), plane->V2.X), xMin);
		yMin = min_f(min_f(min_f(plane->V3.Y, plane->V1.Y), plane->V2.Y), xMin); /* Sic */
		xMax = max_f(max_f(max_f(plane->V3.X, plane->V1.X), plane->V2.X), xMin);
		yMax = max_f(max_f(max_f(plane->V3.Y, plane->V1.Y), plane->V2.Y), xMin);

		for (pt = 0; pt < 3; pt++)
		{
			/* auto& point1 = ..., point2 = ...: point1 is a reference, point2 a copy. */
			vector2 *point1 = pointOrder[pt];
			vector2 point2 = *pointOrder[pt + 1];
			int collisionGroup = 0;

			if (vector2_eq(point1, &wall1End) && vector2_eq(&point2, &wall1Start))
			{
				if (wall1Enabled)
					collisionGroup = self->Wall1CollisionGroup;
			}
			else if (vector2_eq(point1, &wall2End) && vector2_eq(&point2, &wall2Start))
			{
				if (wall2Enabled)
					collisionGroup = self->Wall2CollisionGroup;
			}
			else
				collisionGroup = visual.CollisionGroup;

			if (collisionGroup)
			{
				TLine *line = TLine_new_v((TCollisionComponent *)self, &self->ActiveFlag, collisionGroup, point1,
				                          &point2);
				line->WallValue = plane;
				EDGE_PLACE_IN_GRID(line, &self->AABB);
				ptrvec_push(&self->EdgeList, line);
			}
		}

		plane->FieldForce.X = FCOS(plane->GravityAngle2) * FSIN(plane->GravityAngle1) *
			self->PinballTable->GravityDirVectMult;
		plane->FieldForce.Y = FSIN(plane->GravityAngle2) * FSIN(plane->GravityAngle1) *
			self->PinballTable->GravityDirVectMult;
	}

	self->Field.ActiveFlag = &self->ActiveFlag;
	self->Field.CollisionComp = (TCollisionComponent *)self;
	self->Field.CollisionGroup = visual.CollisionGroup;

	x1 = xMax;
	y1 = yMax;
	x0 = xMin;
	y0 = yMin;
	TTableLayer_edges_insert_square(y0, x0, y1, x1, NULL, &self->Field);
}

void TRamp_Collision(TCollisionComponent *comp, TBall *ball, vector2 *nextPosition, vector2 *direction,
                     float distance, TEdgeSegment *edge)
{
	TRamp *self = (TRamp *)comp;
	ramp_plane_type *plane;

	(void)direction;

	TBall_not_again(ball, edge);
	ball->Position.X = nextPosition->X;
	ball->Position.Y = nextPosition->Y;
	ball->RayMaxDistance -= distance;

	plane = (ramp_plane_type *)edge->WallValue;
	if (plane)
	{
		ball->CollisionFlag = 1;
		ball->CollisionOffset.X = plane->BallCollisionOffset.X;
		ball->CollisionOffset.Y = plane->BallCollisionOffset.Y;
		ball->CollisionOffset.Z = plane->BallCollisionOffset.Z;
		ball->RampFieldForce.X = plane->FieldForce.X;
		ball->RampFieldForce.Y = plane->FieldForce.Y;
		ball->Position.Z = ball->Position.X * ball->CollisionOffset.X + ball->Position.Y * ball->CollisionOffset.Y +
			ball->Radius + ball->CollisionOffset.Z;
		ball->CollisionMask = self->CollisionGroup;
		return;
	}

	if (edge == self->Line1)
	{
		if (!self->PinballTable->TiltLockFlag)
		{
			loader_play_sound(self->SoftHitSoundId, (TPinballComponent *)ball, "TRamp");
			control_handler(MC_ControlCollision, (TPinballComponent *)self);
		}
	}
	else
	{
		ball->CollisionFlag = 0;
		if (edge == self->Line2)
		{
			ball->CollisionMask = self->Wall1CollisionGroup;
			if (self->BallZOffsetFlag)
				ball->Position.Z = ball->Radius + self->Wall1BallOffset;
		}
		else
		{
			ball->CollisionMask = self->Wall2CollisionGroup;
			if (self->BallZOffsetFlag)
				ball->Position.Z = ball->Radius + self->Wall2BallOffset;
		}
	}
}

int TRamp_FieldEffect(TCollisionComponent *comp, TBall *ball, vector2 *vecDst)
{
	TRamp *self = (TRamp *)comp;
	vecDst->X = ball->RampFieldForce.X - ball->Direction.X * ball->Speed * self->BallFieldMult;
	vecDst->Y = ball->RampFieldForce.Y - ball->Direction.Y * ball->Speed * self->BallFieldMult;
	return 1;
}

void TRamp_port_draw(TPinballComponent *comp)
{
	TCollisionComponent_port_draw(comp);
}
