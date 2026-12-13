/* tkickout.c - TKickout: a hole that holds the ball, then throws it out. Converted from TKickout.cpp of SpaceCadetPinball. */

#include "tkickout.h"
#include "control.h"
#include "loader.h"
#include "pb.h"
#include "tball.h"
#include "tcircle.h"
#include "timer.h"
#include "tpbtable.h"
#include "ttbllay.h"

const component_vtbl TKickout_vtbl =
{
	KIND_TKickout,
	1,
	TCollisionComponent_destroy,
	TKickout_Message,
	TCollisionComponent_port_draw,
	TPinballComponent_get_coords,
	TKickout_Collision,
	TKickout_FieldEffect,
	NULL
};

TKickout *TKickout_new(TPinballTable *table, int groupIndex, int someFlag)
{
	TKickout *self = (TKickout *)xcalloc(sizeof(TKickout));
	TKickout_init(self, table, groupIndex, someFlag);
	return self;
}

void TKickout_init(TKickout *self, TPinballTable *table, int groupIndex, int someFlag)
{
	visualStruct visual;
	circle_type circle;
	TCircle *tCircle;
	float *zAttr;

	TCollisionComponent_init((TCollisionComponent *)self, table, groupIndex, 0);
	self->vt = &TKickout_vtbl;

	/* Ball{}, Circle{}, OriginalBallZ{}, BallThrowDirection{}, Field{}:
	   zero from xcalloc. */
	memset(&visual, 0, sizeof(visual));
	memset(&circle, 0, sizeof(circle));

	self->NotSomeFlag = !someFlag;
	if (!someFlag)
		self->ActiveFlag = 0;
	self->TimerTime1 = 1.5;
	self->TimerTime2 = 0.05f;
	self->MessageField = 0;
	self->Timer = 0;
	self->BallCaputeredFlag = 0;
	self->FieldMult = *loader_query_float_attribute(groupIndex, 0, 305);
	loader_query_visual(groupIndex, 0, &visual);
	self->SoftHitSoundId = visual.SoftHitSoundId;
	self->HardHitSoundId = visual.Kicker.HardHitSoundId;

	self->Circle.Center.X = visual.FloatArr[0];
	self->Circle.Center.Y = visual.FloatArr[1];
	self->Circle.RadiusSq = *loader_query_float_attribute(groupIndex, 0, 306) * visual.FloatArr[2];
	if (self->Circle.RadiusSq == 0.0f)
		self->Circle.RadiusSq = 0.001f;
	/* reinterpret_cast<vector3*>(visual.FloatArr), given as vector2 * */
	tCircle = TCircle_new((TCollisionComponent *)self, &self->ActiveFlag, visual.CollisionGroup,
	                      (vector2 *)visual.FloatArr, self->Circle.RadiusSq);
	if (tCircle)
	{
		EDGE_PLACE_IN_GRID(tCircle, &self->AABB);
		ptrvec_push(&self->EdgeList, tCircle);
	}

	self->Circle.RadiusSq = visual.FloatArr[2] * visual.FloatArr[2];
	zAttr = loader_query_float_attribute(groupIndex, 0, 408);
	self->CollisionBallSetZ = pb_FullTiltMode && !pb_FullTiltDemoMode ? zAttr[3] : zAttr[2];
	self->ThrowSpeedMult2 = visual.Kicker.ThrowBallMult * 0.01f;
	self->BallThrowDirection = visual.Kicker.ThrowBallDirection;
	self->ThrowAngleMult = visual.Kicker.ThrowBallAngleMult;
	self->ThrowSpeedMult1 = visual.Kicker.Boost;

	circle.RadiusSq = self->Circle.RadiusSq;
	circle.Center.X = self->Circle.Center.X;
	circle.Center.Y = self->Circle.Center.Y;
	self->Field.ActiveFlag = &self->ActiveFlag;
	self->Field.CollisionComp = (TCollisionComponent *)self;
	self->Field.CollisionGroup = visual.CollisionGroup;
	TTableLayer_edges_insert_circle(&circle, NULL, &self->Field);
}

int TKickout_Message(TPinballComponent *comp, int code, float value)
{
	TKickout *self = (TKickout *)comp;

	switch (code)
	{
	case MC_TKickoutRestartTimer:
		if (self->BallCaputeredFlag)
		{
			if (value < 0.0f)
				value = self->TimerTime1;
			self->Timer = timer_set(value, self, TKickout_TimerExpired);
		}
		break;
	case MC_SetTiltLock:
		if (self->NotSomeFlag)
			self->ActiveFlag = 0;
		break;
	case MC_Reset:
		if (self->BallCaputeredFlag)
		{
			if (self->Timer)
				timer_kill(self->Timer);
			TKickout_TimerExpired(0, self);
		}
		if (self->NotSomeFlag)
			self->ActiveFlag = 0;
		break;
	default:
		break;
	}

	return 0;
}

void TKickout_Collision(TCollisionComponent *comp, TBall *ball, vector2 *nextPosition, vector2 *direction,
                        float distance, TEdgeSegment *edge)
{
	TKickout *self = (TKickout *)comp;
	(void)direction;

	if (!self->BallCaputeredFlag)
	{
		self->Ball = ball;
		self->Threshold = 1000000000.0;
		self->BallCaputeredFlag = 1;
		ball->CollisionComp = (TCollisionComponent *)self;
		ball->Position.X = self->Circle.Center.X;
		ball->Position.Y = self->Circle.Center.Y;
		self->OriginalBallZ = ball->Position.Z;
		ball->Position.Z = self->CollisionBallSetZ;
		ball->CollisionDisabledFlag = 1;
		if (self->PinballTable->TiltLockFlag)
		{
			COMP_MESSAGE(self, MC_TKickoutRestartTimer, 0.1f);
		}
		else
		{
			loader_play_sound(self->SoftHitSoundId, (TPinballComponent *)ball, "TKickout1");
			control_handler(MC_ControlCollision, (TPinballComponent *)self);
		}
	}
	else
	{
		ball->Position.X = nextPosition->X;
		ball->Position.Y = nextPosition->Y;
		ball->RayMaxDistance -= distance;
		TBall_not_again(ball, edge);
	}
}

int TKickout_FieldEffect(TCollisionComponent *comp, TBall *ball, vector2 *dstVec)
{
	TKickout *self = (TKickout *)comp;
	vector2 direction;

	memset(&direction, 0, sizeof(direction));

	if (self->BallCaputeredFlag)
		return 0;
	direction.X = self->Circle.Center.X - ball->Position.X;
	direction.Y = self->Circle.Center.Y - ball->Position.Y;
	if (direction.Y * direction.Y + direction.X * direction.X > self->Circle.RadiusSq)
		return 0;
	maths_normalize_2d(&direction);
	dstVec->X = direction.X * self->FieldMult - ball->Direction.X * ball->Speed;
	dstVec->Y = direction.Y * self->FieldMult - ball->Direction.Y * ball->Speed;
	return 1;
}

void TKickout_TimerExpired(int timerId, void *caller)
{
	TKickout *kick = (TKickout *)caller;
	(void)timerId;
	if (kick->BallCaputeredFlag)
	{
		kick->BallCaputeredFlag = 0;
		kick->Timer = timer_set(kick->TimerTime2, kick, TKickout_ResetTimerExpired);
		if (kick->Ball)
		{
			loader_play_sound(kick->HardHitSoundId, (TPinballComponent *)kick->Ball, "TKickout2");
			kick->Ball->Position.Z = kick->OriginalBallZ;
			TBall_throw_ball(kick->Ball, &kick->BallThrowDirection, kick->ThrowAngleMult, kick->ThrowSpeedMult1,
			                 kick->ThrowSpeedMult2);
			kick->ActiveFlag = 0;
			kick->Ball = NULL;
		}
	}
}

void TKickout_ResetTimerExpired(int timerId, void *caller)
{
	TKickout *kick = (TKickout *)caller;
	(void)timerId;
	if (!kick->NotSomeFlag)
		kick->ActiveFlag = 1;
	kick->Timer = 0;
}
