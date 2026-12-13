/* tpoptgt.c - TPopupTarget: a target that drops and pops up again. Converted from TPopupTarget.cpp of SpaceCadetPinball. */

#include "tpoptgt.h"
#include "control.h"
#include "loader.h"
#include "render.h"
#include "timer.h"
#include "tpbtable.h"

const component_vtbl TPopupTarget_vtbl =
{
	KIND_TPopupTarget,
	1,
	TCollisionComponent_destroy,
	TPopupTarget_Message,
	TCollisionComponent_port_draw,
	TPinballComponent_get_coords,
	TPopupTarget_Collision,
	TCollisionComponent_FieldEffect,
	NULL
};

TPopupTarget *TPopupTarget_new(TPinballTable *table, int groupIndex)
{
	TPopupTarget *self = (TPopupTarget *)xcalloc(sizeof(TPopupTarget));
	TPopupTarget_init(self, table, groupIndex);
	return self;
}

void TPopupTarget_init(TPopupTarget *self, TPinballTable *table, int groupIndex)
{
	TCollisionComponent_init((TCollisionComponent *)self, table, groupIndex, 1);
	self->vt = &TPopupTarget_vtbl;

	/* PlayerMessagefieldBackup[4]{}: zero from xcalloc. */
	self->Timer = 0;
	self->TimerTime = *loader_query_float_attribute(groupIndex, 0, 407);
}

int TPopupTarget_Message(TPinballComponent *comp, int code, float value)
{
	TPopupTarget *self = (TPopupTarget *)comp;

	switch (code)
	{
	case MC_TPopupTargetDisable:
		self->ActiveFlag = 0;
		TPinballComponent_SpriteSet((TPinballComponent *)self, -1);
		break;
	case MC_TPopupTargetEnable:
		self->Timer = timer_set(self->TimerTime, self, TPopupTarget_TimerExpired);
		break;
	case MC_PlayerChanged:
		self->PlayerMessagefieldBackup[self->PinballTable->CurrentPlayer] = self->MessageField;
		self->MessageField = self->PlayerMessagefieldBackup[(int)FFLOOR(value)];
		TPopupTarget_Message((TPinballComponent *)self,
		                     self->MessageField ? MC_TPopupTargetDisable : MC_TPopupTargetEnable, 0.0);
		break;
	case MC_Reset:
		{
			int *playerPtr;
			int index;

			self->MessageField = 0;
			playerPtr = self->PlayerMessagefieldBackup;
			for (index = 0; index < self->PinballTable->PlayerCount; ++index)
			{
				*playerPtr = 0;
				++playerPtr;
			}

			if (self->Timer)
				timer_kill(self->Timer);
			TPopupTarget_TimerExpired(0, self);
			break;
		}
	default:
		break;
	}
	return 0;
}

void TPopupTarget_Collision(TCollisionComponent *comp, TBall *ball, vector2 *nextPosition, vector2 *direction,
                            float distance, TEdgeSegment *edge)
{
	TPopupTarget *self = (TPopupTarget *)comp;
	(void)distance;
	(void)edge;

	if (self->PinballTable->TiltLockFlag)
	{
		maths_basic_collision(ball, nextPosition, direction, self->Elasticity, self->Smoothness, 1000000000.0, 0.0);
	}
	else if (maths_basic_collision(
		ball,
		nextPosition,
		direction,
		self->Elasticity,
		self->Smoothness,
		self->Threshold,
		self->Boost) > self->Threshold)
	{
		if (self->HardHitSoundId)
			loader_play_sound(self->HardHitSoundId, (TPinballComponent *)self, "TPopupTarget1");
		COMP_MESSAGE(self, MC_TPopupTargetDisable, 0.0);
		control_handler(MC_ControlCollision, (TPinballComponent *)self);
	}
}

void TPopupTarget_TimerExpired(int timerId, void *caller)
{
	TPopupTarget *target = (TPopupTarget *)caller;
	target->Timer = 0;
	target->ActiveFlag = 1;
	TPinballComponent_SpriteSet((TPinballComponent *)target, 0);
	if (timerId)
	{
		if (target->SoftHitSoundId)
			loader_play_sound(target->SoftHitSoundId, (TPinballComponent *)target, "TPopupTarget2");
	}
}
