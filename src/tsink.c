/* tsink.c - TSink: a hole that sends the ball to another place. Converted from TSink.cpp of SpaceCadetPinball. */

#include "tsink.h"
#include <assert.h>
#include "control.h"
#include "loader.h"
#include "render.h"
#include "tpbtable.h"
#include "tball.h"
#include "tdrain.h"
#include "timer.h"

const component_vtbl TSink_vtbl =
{
	KIND_TSink,
	1,
	TCollisionComponent_destroy,
	TSink_Message,
	TCollisionComponent_port_draw,
	TPinballComponent_get_coords,
	TSink_Collision,
	TCollisionComponent_FieldEffect,
	NULL
};

TSink *TSink_new(TPinballTable *table, int groupIndex)
{
	TSink *self = (TSink *)xcalloc(sizeof(TSink));
	TSink_init(self, table, groupIndex);
	return self;
}

void TSink_init(TSink *self, TPinballTable *table, int groupIndex)
{
	visualStruct visual;
	float *floatArr;

	TCollisionComponent_init((TCollisionComponent *)self, table, groupIndex, 1);
	self->vt = &TSink_vtbl;

	/* BallPosition{}, BallThrowDirection{}, PlayerMessagefieldBackup[4]{}:
	   zero from xcalloc. */
	memset(&visual, 0, sizeof(visual));

	self->MessageField = 0;
	loader_query_visual(groupIndex, 0, &visual);
	self->BallThrowDirection = visual.Kicker.ThrowBallDirection;
	self->ThrowAngleMult = visual.Kicker.ThrowBallAngleMult;
	self->ThrowSpeedMult1 = visual.Kicker.Boost;
	self->ThrowSpeedMult2 = visual.Kicker.ThrowBallMult * 0.01f;
	self->SoundIndex4 = visual.SoundIndex4;
	self->SoundIndex3 = visual.SoundIndex3;
	floatArr = loader_query_float_attribute(groupIndex, 0, 601);
	self->BallPosition.X = floatArr[0];
	self->BallPosition.Y = floatArr[1];
	self->TimerTime = *loader_query_float_attribute(groupIndex, 0, 407);
}

int TSink_Message(TPinballComponent *comp, int code, float value)
{
	TSink *self = (TSink *)comp;

	switch (code)
	{
	case MC_TSinkResetTimer:
		if (value < 0.0f)
			value = self->TimerTime;
		timer_set(value, self, TSink_TimerExpired);
		break;
	case MC_PlayerChanged:
		timer_kill_cb(TSink_TimerExpired);
		self->PlayerMessagefieldBackup[self->PinballTable->CurrentPlayer] = self->MessageField;
		self->MessageField = self->PlayerMessagefieldBackup[(int)FFLOOR(value)];
		break;
	case MC_Reset:
		{
			int i;
			timer_kill_cb(TSink_TimerExpired);
			self->MessageField = 0;
			for (i = 0; i < 4; i++)
				self->PlayerMessagefieldBackup[i] = 0;
			break;
		}
	default:
		break;
	}
	return 0;
}

void TSink_Collision(TCollisionComponent *comp, TBall *ball, vector2 *nextPosition, vector2 *direction,
                     float distance, TEdgeSegment *edge)
{
	TSink *self = (TSink *)comp;

	if (self->PinballTable->TiltLockFlag)
	{
		COMP_COLLISION(self->PinballTable->Drain, ball, nextPosition, direction, distance, edge);
	}
	else
	{
		TBall_Disable(ball);
		loader_play_sound(self->SoundIndex4, (TPinballComponent *)ball, "TSink1");
		control_handler(MC_ControlCollision, (TPinballComponent *)self);
	}
}

void TSink_TimerExpired(int timerId, void *caller)
{
	TSink *sink = (TSink *)caller;
	TPinballTable *table = sink->PinballTable;
	(void)timerId;
	if (TPinballTable_BallCountInRect2(table, &sink->BallPosition, table->CollisionCompOffset * 2.0f))
	{
		timer_set(0.5f, sink, TSink_TimerExpired);
	}
	else
	{
		TBall *ball = TPinballTable_AddBall(table, sink->BallPosition);
		assert(ball != NULL); /* "Failure to create ball in sink" */
		ball->CollisionDisabledFlag = 1;
		TBall_throw_ball(ball, &sink->BallThrowDirection, sink->ThrowAngleMult, sink->ThrowSpeedMult1,
		                 sink->ThrowSpeedMult2);
		if (sink->SoundIndex3)
			loader_play_sound(sink->SoundIndex3, (TPinballComponent *)ball, "TSink2");
	}
}
