/* twall.c - TWall: a wall. Converted from TWall.cpp of SpaceCadetPinball. */

#include "twall.h"
#include "control.h"
#include "render.h"
#include "timer.h"

const component_vtbl TWall_vtbl =
{
	KIND_TWall,
	1,
	TCollisionComponent_destroy,
	TWall_Message,
	TCollisionComponent_port_draw,
	TPinballComponent_get_coords,
	TWall_Collision,
	TCollisionComponent_FieldEffect,
	NULL
};

TWall *TWall_new(TPinballTable *table, int groupIndex)
{
	TWall *self = (TWall *)xcalloc(sizeof(TWall));
	TWall_init(self, table, groupIndex);
	return self;
}

void TWall_init(TWall *self, TPinballTable *table, int groupIndex)
{
	TCollisionComponent_init((TCollisionComponent *)self, table, groupIndex, 1);
	self->vt = &TWall_vtbl;

	/* Timer{}: zero from xcalloc. */
	if (self->RenderSprite)
		TPinballComponent_SpriteSet((TPinballComponent *)self, -1);
}

int TWall_Message(TPinballComponent *comp, int code, float value)
{
	TWall *self = (TWall *)comp;
	(void)value;

	if (code == MC_Reset && self->Timer)
	{
		timer_kill(self->Timer);
		TWall_TimerExpired(self->Timer, self);
	}
	return 0;
}

void TWall_Collision(TCollisionComponent *comp, TBall *ball, vector2 *nextPosition, vector2 *direction,
                     float distance, TEdgeSegment *edge)
{
	TWall *self = (TWall *)comp;
	(void)distance;
	(void)edge;

	if (TCollisionComponent_DefaultColl((TCollisionComponent *)self, ball, nextPosition, direction))
	{
		if (self->ListBitmap)
		{
			TPinballComponent_SpriteSet((TPinballComponent *)self, 0);
			self->Timer = timer_set(0.1f, self, TWall_TimerExpired);
		}
		control_handler(MC_ControlCollision, (TPinballComponent *)self);
	}
}

void TWall_TimerExpired(int timerId, void *caller)
{
	TWall *wall = (TWall *)caller;
	(void)timerId;
	TPinballComponent_SpriteSet((TPinballComponent *)wall, -1);
	wall->Timer = 0;
	wall->MessageField = 0;
}
