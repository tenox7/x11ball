/* trollovr.c - TRollover: a rollover switch. Converted from TRollover.cpp of SpaceCadetPinball. */

#include "trollovr.h"
#include "control.h"
#include "gdrv.h"
#include "loader.h"
#include "render.h"
#include "tball.h"
#include "tedgeseg.h"
#include "timer.h"
#include "tpbtable.h"

const component_vtbl TRollover_vtbl =
{
	KIND_TRollover,
	1,
	TCollisionComponent_destroy,
	TRollover_Message,
	TCollisionComponent_port_draw,
	TPinballComponent_get_coords,
	TRollover_Collision,
	TCollisionComponent_FieldEffect,
	NULL
};

/* TRollover(table, groupIndex, createWall): protected. RolloverFlag{}:
   zero from xcalloc. */
void TRollover_init_base(TRollover *self, TPinballTable *table, int groupIndex, int createWall)
{
	TCollisionComponent_init((TCollisionComponent *)self, table, groupIndex, createWall);
	self->vt = &TRollover_vtbl;
}

TRollover *TRollover_new(TPinballTable *table, int groupIndex)
{
	TRollover *self = (TRollover *)xcalloc(sizeof(TRollover));
	TRollover_init(self, table, groupIndex);
	return self;
}

void TRollover_init(TRollover *self, TPinballTable *table, int groupIndex)
{
	TCollisionComponent_init((TCollisionComponent *)self, table, groupIndex, 0);
	self->vt = &TRollover_vtbl;

	TPinballComponent_SpriteSet((TPinballComponent *)self, 0);
	TRollover_build_walls(self, groupIndex);
}

int TRollover_Message(TPinballComponent *comp, int code, float value)
{
	TRollover *self = (TRollover *)comp;
	(void)value;

	if (code == MC_Reset)
	{
		self->ActiveFlag = 1;
		self->RolloverFlag = 0;
		TPinballComponent_SpriteSet((TPinballComponent *)self, 0);
	}
	return 0;
}

void TRollover_Collision(TCollisionComponent *comp, TBall *ball, vector2 *nextPosition, vector2 *direction,
                         float distance, TEdgeSegment *edge)
{
	TRollover *self = (TRollover *)comp;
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
		}
		else
		{
			loader_play_sound(self->SoftHitSoundId, (TPinballComponent *)ball, "TRollover");
			control_handler(MC_ControlCollision, (TPinballComponent *)self);
		}
		self->RolloverFlag = self->RolloverFlag == 0;
		TPinballComponent_SpriteSet((TPinballComponent *)self, self->RolloverFlag ? -1 : 0);
	}
}

void TRollover_build_walls(TRollover *self, int groupIndex)
{
	visualStruct visual;
	float *arr1;
	float *arr2;

	memset(&visual, 0, sizeof(visual));

	loader_query_visual(groupIndex, 0, &visual);
	arr1 = loader_query_float_attribute(groupIndex, 0, 600);
	TEdgeSegment_install_wall(arr1, (TCollisionComponent *)self, &self->ActiveFlag, visual.CollisionGroup, 0.0, 600);
	arr2 = loader_query_float_attribute(groupIndex, 0, 603);
	TEdgeSegment_install_wall(arr2, (TCollisionComponent *)self, &self->RolloverFlag, visual.CollisionGroup, 0.0, 603);
}

void TRollover_TimerExpired(int timerId, void *caller)
{
	TRollover *roll = (TRollover *)caller;
	(void)timerId;
	roll->ActiveFlag = 1;
}
