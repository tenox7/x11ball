/* tlightro.c - TLightRollover: a rollover with a lamp. Converted from TLightRollover.cpp of SpaceCadetPinball. */

#include "tlightro.h"
#include "control.h"
#include "loader.h"
#include "render.h"
#include "tball.h"
#include "timer.h"
#include "tpbtable.h"

const component_vtbl TLightRollover_vtbl =
{
	KIND_TLightRollover,
	1,
	TCollisionComponent_destroy,
	TLightRollover_Message,
	TCollisionComponent_port_draw,
	TPinballComponent_get_coords,
	TLightRollover_Collision,
	TCollisionComponent_FieldEffect,
	NULL
};

TLightRollover *TLightRollover_new(TPinballTable *table, int groupIndex)
{
	TLightRollover *self = (TLightRollover *)xcalloc(sizeof(TLightRollover));
	TLightRollover_init(self, table, groupIndex);
	return self;
}

void TLightRollover_init(TLightRollover *self, TPinballTable *table, int groupIndex)
{
	TRollover_init_base((TRollover *)self, table, groupIndex, 0);
	self->vt = &TLightRollover_vtbl;

	self->RolloverFlag = 0;
	self->Timer = 0;
	TPinballComponent_SpriteSet((TPinballComponent *)self, -1);
	TRollover_build_walls((TRollover *)self, groupIndex);
	self->FloatArr = *loader_query_float_attribute(groupIndex, 0, 407);
}

int TLightRollover_Message(TPinballComponent *comp, int code, float value)
{
	TLightRollover *self = (TLightRollover *)comp;
	(void)value;

	if (code == MC_Reset)
	{
		self->ActiveFlag = 1;
		self->RolloverFlag = 0;
		if (self->Timer)
			timer_kill(self->Timer);
		self->Timer = 0;
		TPinballComponent_SpriteSet((TPinballComponent *)self, -1);
	}
	return 0;
}

void TLightRollover_Collision(TCollisionComponent *comp, TBall *ball, vector2 *nextPosition, vector2 *direction,
                              float distance, TEdgeSegment *edge)
{
	TLightRollover *self = (TLightRollover *)comp;
	(void)direction;

	ball->Position.X = nextPosition->X;
	ball->Position.Y = nextPosition->Y;
	ball->RayMaxDistance -= distance;
	TBall_not_again(ball, edge);
	if (!self->PinballTable->TiltLockFlag)
	{
		if (self->RolloverFlag)
		{
			timer_set(0.1f, self, TRollover_TimerExpired);
			self->ActiveFlag = 0;
			self->RolloverFlag = self->RolloverFlag == 0;
			if (self->Timer == 0)
				self->Timer = timer_set(self->FloatArr, self, TLightRollover_delay_expired);
		}
		else
		{
			loader_play_sound(self->SoftHitSoundId, (TPinballComponent *)self, "TLightRollover");
			control_handler(MC_ControlCollision, (TPinballComponent *)self);
			self->RolloverFlag = self->RolloverFlag == 0;
			TPinballComponent_SpriteSet((TPinballComponent *)self, 0);
		}
	}
}

void TLightRollover_delay_expired(int timerId, void *caller)
{
	TLightRollover *roll = (TLightRollover *)caller;
	(void)timerId;
	TPinballComponent_SpriteSet((TPinballComponent *)roll, -1);
	roll->Timer = 0;
}
