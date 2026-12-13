/* tsolotgt.c - TSoloTarget: a target. Converted from TSoloTarget.cpp of SpaceCadetPinball. */

#include "tsolotgt.h"
#include "control.h"
#include "loader.h"
#include "render.h"
#include "timer.h"
#include "tpbtable.h"

const component_vtbl TSoloTarget_vtbl =
{
	KIND_TSoloTarget,
	1,
	TCollisionComponent_destroy,
	TSoloTarget_Message,
	TCollisionComponent_port_draw,
	TPinballComponent_get_coords,
	TSoloTarget_Collision,
	TCollisionComponent_FieldEffect,
	NULL
};

TSoloTarget *TSoloTarget_new(TPinballTable *table, int groupIndex)
{
	TSoloTarget *self = (TSoloTarget *)xcalloc(sizeof(TSoloTarget));
	TSoloTarget_init(self, table, groupIndex);
	return self;
}

void TSoloTarget_init(TSoloTarget *self, TPinballTable *table, int groupIndex)
{
	visualStruct visual;

	TCollisionComponent_init((TCollisionComponent *)self, table, groupIndex, 1);
	self->vt = &TSoloTarget_vtbl;

	memset(&visual, 0, sizeof(visual));

	self->Timer = 0;
	self->TimerTime = 0.1f;
	loader_query_visual(groupIndex, 0, &visual);
	self->SoundIndex4 = visual.SoundIndex4;
	TSoloTarget_Message((TPinballComponent *)self, MC_TSoloTargetEnable, 0.0);
}

int TSoloTarget_Message(TPinballComponent *comp, int code, float value)
{
	TSoloTarget *self = (TSoloTarget *)comp;
	(void)value;

	switch (code)
	{
	case MC_TSoloTargetDisable:
	case MC_TSoloTargetEnable:
		self->ActiveFlag = code == MC_TSoloTargetEnable;
		break;
	case MC_Reset:
		if (self->Timer)
			timer_kill(self->Timer);
		self->Timer = 0;
		self->ActiveFlag = 1;
		break;
	default:
		return 0;
	}

	TPinballComponent_SpriteSet((TPinballComponent *)self, 1 - self->ActiveFlag);
	return 0;
}

void TSoloTarget_Collision(TCollisionComponent *comp, TBall *ball, vector2 *nextPosition, vector2 *direction,
                           float distance, TEdgeSegment *edge)
{
	TSoloTarget *self = (TSoloTarget *)comp;
	(void)distance;
	(void)edge;

	if (TCollisionComponent_DefaultColl((TCollisionComponent *)self, ball, nextPosition, direction))
	{
		COMP_MESSAGE(self, MC_TSoloTargetDisable, 0.0);
		self->Timer = timer_set(self->TimerTime, self, TSoloTarget_TimerExpired);
		control_handler(MC_ControlCollision, (TPinballComponent *)self);
	}
}

void TSoloTarget_TimerExpired(int timerId, void *caller)
{
	TSoloTarget *target = (TSoloTarget *)caller;
	(void)timerId;
	COMP_MESSAGE(target, MC_TSoloTargetEnable, 0.0);
	target->Timer = 0;
}
