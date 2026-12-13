/* tdrain.c - TDrain: the drain under the flippers. Converted from TDrain.cpp of SpaceCadetPinball. */

#include "tdrain.h"
#include "control.h"
#include "loader.h"
#include "tball.h"
#include "timer.h"
#include "tpbtable.h"

const component_vtbl TDrain_vtbl =
{
	KIND_TDrain,
	1,
	TCollisionComponent_destroy,
	TDrain_Message,
	TCollisionComponent_port_draw,
	TPinballComponent_get_coords,
	TDrain_Collision,
	TCollisionComponent_FieldEffect,
	NULL
};

TDrain *TDrain_new(TPinballTable *table, int groupIndex)
{
	TDrain *self = (TDrain *)xcalloc(sizeof(TDrain));
	TDrain_init(self, table, groupIndex);
	return self;
}

void TDrain_init(TDrain *self, TPinballTable *table, int groupIndex)
{
	TCollisionComponent_init((TCollisionComponent *)self, table, groupIndex, 1);
	self->vt = &TDrain_vtbl;

	self->Timer = 0;
	self->TimerTime = *loader_query_float_attribute(groupIndex, 0, 407);
}

int TDrain_Message(TPinballComponent *comp, int code, float value)
{
	TDrain *self = (TDrain *)comp;
	(void)value;

	if (code == MC_Reset)
	{
		if (self->Timer)
		{
			timer_kill(self->Timer);
			self->Timer = 0;
		}
		self->PinballTable->BallInDrainFlag = 0;
	}
	return 0;
}

void TDrain_Collision(TCollisionComponent *comp, TBall *ball, vector2 *nextPosition, vector2 *direction,
                      float distance, TEdgeSegment *edge)
{
	TDrain *self = (TDrain *)comp;
	(void)nextPosition;
	(void)direction;
	(void)distance;
	(void)edge;

	TBall_Disable(ball);
	--self->PinballTable->MultiballCount;
	if (self->PinballTable->MultiballCount <= 0)
	{
		self->PinballTable->MultiballCount = 0;
		self->PinballTable->BallInDrainFlag = 1;
		self->Timer = timer_set(self->TimerTime, self, TDrain_TimerCallback);
	}
	control_handler(MC_ControlCollision, (TPinballComponent *)self);
}

void TDrain_TimerCallback(int timerId, void *caller)
{
	TDrain *drain = (TDrain *)caller;
	(void)timerId;
	control_handler(MC_ControlTimerExpired, (TPinballComponent *)drain);
}
