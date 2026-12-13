/* thole.c - THole: a hole that catches the ball. Converted from THole.cpp of SpaceCadetPinball. */

#include "thole.h"
#include "control.h"
#include "loader.h"
#include "pb.h"
#include "tball.h"
#include "timer.h"
#include "tpbtable.h"
#include "ttbllay.h"

const component_vtbl THole_vtbl =
{
	KIND_THole,
	1,
	TCollisionComponent_destroy,
	THole_Message,
	TCollisionComponent_port_draw,
	TPinballComponent_get_coords,
	THole_Collision,
	THole_FieldEffect,
	NULL
};

THole *THole_new(TPinballTable *table, int groupIndex)
{
	THole *self = (THole *)xcalloc(sizeof(THole));
	THole_init(self, table, groupIndex);
	return self;
}

void THole_init(THole *self, TPinballTable *table, int groupIndex)
{
	visualStruct visual;
	circle_type circle;
	TCircle *tCircle;

	TCollisionComponent_init((TCollisionComponent *)self, table, groupIndex, 0);
	self->vt = &THole_vtbl;

	/* BallCapturedFlag{}, BallCapturedSecondStage{}, Circle{}, Field{}:
	   zero from xcalloc. */
	memset(&visual, 0, sizeof(visual));
	memset(&circle, 0, sizeof(circle));

	self->Unknown4 = 0.050000001f;
	self->MessageField = 0;
	self->Timer = 0;
	self->BallCapturedFlag = 0;
	self->Unknown3 = loader_query_float_attr_def(groupIndex, 0, 407, 0.25f);
	self->GravityMult = loader_query_float_attr_def(groupIndex, 0, 701, 0.2f);
	self->GravityPull = *loader_query_float_attribute(groupIndex, 0, 305);

	loader_query_visual(groupIndex, 0, &visual);
	self->Circle.Center.X = visual.FloatArr[0];
	self->Circle.Center.Y = visual.FloatArr[1];
	self->Circle.RadiusSq = *loader_query_float_attribute(groupIndex, 0, 306) * visual.FloatArr[2];
	if (self->Circle.RadiusSq == 0.0f)
		self->Circle.RadiusSq = 0.001f;

	/* reinterpret_cast<vector3*>(visual.FloatArr), given as vector2 * */
	tCircle = TCircle_new((TCollisionComponent *)self, &self->ActiveFlag, visual.CollisionGroup,
	                      (vector2 *)visual.FloatArr,
	                      self->Circle.RadiusSq);
	EDGE_PLACE_IN_GRID(tCircle, &self->AABB);
	ptrvec_push(&self->EdgeList, tCircle);

	self->ZSetValue = loader_query_float_attribute(groupIndex, 0, 408)[2];
	self->CollisionMask = (int)FFLOOR(*loader_query_float_attribute(groupIndex, 0, 1304));

	/* CollisionMask difference: 3DPB - value given as is, FT: mask = 1 << value */
	if (pb_FullTiltMode)
		self->CollisionMask = 1 << self->CollisionMask;

	self->Circle.RadiusSq = visual.FloatArr[2] * visual.FloatArr[2];
	circle.RadiusSq = self->Circle.RadiusSq;
	circle.Center.X = self->Circle.Center.X;
	circle.Center.Y = self->Circle.Center.Y;

	self->Field.ActiveFlag = &self->ActiveFlag;
	self->Field.CollisionComp = (TCollisionComponent *)self;
	self->Field.CollisionGroup = visual.CollisionGroup;
	TTableLayer_edges_insert_circle(&circle, NULL, &self->Field);
}

int THole_Message(TPinballComponent *comp, int code, float value)
{
	THole *self = (THole *)comp;
	(void)value;

	if (code == MC_Reset && self->BallCapturedFlag)
	{
		if (self->Timer)
			timer_kill(self->Timer);
		self->Timer = 0;
		self->BallCapturedSecondStage = 1;
	}
	return 0;
}

void THole_Collision(TCollisionComponent *comp, TBall *ball, vector2 *nextPosition, vector2 *direction,
                     float distance, TEdgeSegment *edge)
{
	THole *self = (THole *)comp;
	(void)distance;
	(void)edge;

	if (!self->BallCapturedFlag)
	{
		float captureTime;

		self->BallCapturedSecondStage = 0;
		self->Threshold = 1e9f;
		self->BallCapturedFlag = 1;
		ball->CollisionComp = (TCollisionComponent *)self;
		ball->Position.X = self->Circle.Center.X;
		ball->Position.Y = self->Circle.Center.Y;
		ball->Direction.Z = 0.0;
		ball->CollisionDisabledFlag = 1;

		/* Ramp hole has no delay in FT. */
		captureTime = pb_FullTiltMode ? 0 : 0.5f;
		self->Timer = timer_set(captureTime, self, THole_TimerExpired);

		if (!self->PinballTable->TiltLockFlag)
		{
			loader_play_sound(self->HardHitSoundId, (TPinballComponent *)ball, "THole1");
			control_handler(MC_ControlBallCaptured, (TPinballComponent *)self);
		}
	}
	else
	{
		TCollisionComponent_DefaultColl((TCollisionComponent *)self, ball, nextPosition, direction);
	}
}

int THole_FieldEffect(TCollisionComponent *comp, TBall *ball, vector2 *vecDst)
{
	THole *self = (THole *)comp;
	int result;
	vector2 direction;

	memset(&direction, 0, sizeof(direction));

	if (self->BallCapturedFlag)
	{
		if (self->BallCapturedSecondStage)
		{
			ball->Direction.Z -= self->PinballTable->GravityDirVectMult * ball->TimeDelta * self->GravityMult;
			ball->Position.Z += ball->Direction.Z;
			if (ball->Position.Z <= self->ZSetValue)
			{
				self->BallCapturedFlag = 0;
				self->BallCapturedSecondStage = 0;
				ball->Position.Z = self->ZSetValue;
				ball->CollisionMask = self->CollisionMask;
				ball->CollisionComp = NULL;
				memset(&ball->Direction, 0, sizeof(ball->Direction));
				ball->Speed = 0.0f;
				loader_play_sound(self->SoftHitSoundId, (TPinballComponent *)ball, "THole2");
				control_handler(MC_ControlBallReleased, (TPinballComponent *)self);
			}
		}
		result = 0;
	}
	else
	{
		direction.X = self->Circle.Center.X - ball->Position.X;
		direction.Y = self->Circle.Center.Y - ball->Position.Y;
		if (direction.X * direction.X + direction.Y * direction.Y <= self->Circle.RadiusSq)
		{
			maths_normalize_2d(&direction);
			vecDst->X = direction.X * self->GravityPull - ball->Direction.X * ball->Speed;
			vecDst->Y = direction.Y * self->GravityPull - ball->Direction.Y * ball->Speed;
			result = 1;
		}
		else
		{
			result = 0;
		}
	}
	return result;
}

void THole_TimerExpired(int timerId, void *caller)
{
	THole *hole = (THole *)caller;
	(void)timerId;
	hole->Timer = 0;
	hole->BallCapturedSecondStage = 1;
}
