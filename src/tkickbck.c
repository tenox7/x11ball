/* tkickbck.c - TKickback: a kicker that throws the ball back. Converted from TKickback.cpp of SpaceCadetPinball. */

#include "tkickbck.h"
#include "control.h"
#include "loader.h"
#include "maths.h"
#include "render.h"
#include "timer.h"
#include "tpbtable.h"

const component_vtbl TKickback_vtbl =
{
	KIND_TKickback,
	1,
	TCollisionComponent_destroy,
	TKickback_Message,
	TCollisionComponent_port_draw,
	TPinballComponent_get_coords,
	TKickback_Collision,
	TCollisionComponent_FieldEffect,
	NULL
};

TKickback *TKickback_new(TPinballTable *table, int groupIndex)
{
	TKickback *self = (TKickback *)xcalloc(sizeof(TKickback));
	TKickback_init(self, table, groupIndex);
	return self;
}

void TKickback_init(TKickback *self, TPinballTable *table, int groupIndex)
{
	TCollisionComponent_init((TCollisionComponent *)self, table, groupIndex, 1);
	self->vt = &TKickback_vtbl;

	self->MessageField = 0;
	self->Timer = 0;
	self->KickActiveFlag = 0;
	self->TimerTime = 0.7f;
	self->TimerTime2 = 0.1f;
	self->Threshold = 1000000000.0f;
}

int TKickback_Message(TPinballComponent *comp, int code, float value)
{
	TKickback *self = (TKickback *)comp;
	(void)value;

	if ((code == MC_SetTiltLock || code == MC_Reset) && self->Timer)
	{
		timer_kill(self->Timer);
		TPinballComponent_SpriteSet((TPinballComponent *)self, -1);
		self->Timer = 0;
		self->KickActiveFlag = 0;
		self->Threshold = 1000000000.0;
	}
	return 0;
}

void TKickback_Collision(TCollisionComponent *comp, TBall *ball, vector2 *nextPosition, vector2 *direction,
                         float distance, TEdgeSegment *edge)
{
	TKickback *self = (TKickback *)comp;
	(void)distance;
	(void)edge;

	if (self->PinballTable->TiltLockFlag)
	{
		maths_basic_collision(ball, nextPosition, direction, self->Elasticity, self->Smoothness, 0.0,
		                      self->Boost);
	}
	else
	{
		if (!self->KickActiveFlag)
		{
			self->Threshold = 1000000000.0;
			self->KickActiveFlag = 1;
			self->Timer = timer_set(self->TimerTime, self, TKickback_TimerExpired);
		}
		if (TCollisionComponent_DefaultColl((TCollisionComponent *)self, ball, nextPosition, direction))
			self->KickActiveFlag = 0;
	}
}

void TKickback_TimerExpired(int timerId, void *caller)
{
	TKickback *kick = (TKickback *)caller;
	(void)timerId;

	if (kick->KickActiveFlag)
	{
		kick->Threshold = 0.0;
		kick->Timer = timer_set(kick->TimerTime2, kick, TKickback_TimerExpired);
		loader_play_sound(kick->HardHitSoundId, (TPinballComponent *)kick, "TKickback");
		TPinballComponent_SpriteSet((TPinballComponent *)kick, 1);
	}
	else
	{
		TPinballComponent_SpriteSet((TPinballComponent *)kick, 0);
		kick->Timer = 0;
		control_handler(MC_ControlTimerExpired, (TPinballComponent *)kick);
	}
}
