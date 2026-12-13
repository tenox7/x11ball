/* tblocker.c - TBlocker: a wall that opens and closes. Converted from TBlocker.cpp of SpaceCadetPinball. */

#include "tblocker.h"
#include "control.h"
#include "loader.h"
#include "render.h"
#include "timer.h"

const component_vtbl TBlocker_vtbl =
{
	KIND_TBlocker,
	1,
	TCollisionComponent_destroy,
	TBlocker_Message,
	TCollisionComponent_port_draw,
	TPinballComponent_get_coords,
	TCollisionComponent_Collision,
	TCollisionComponent_FieldEffect,
	NULL
};

TBlocker *TBlocker_new(TPinballTable *table, int groupIndex)
{
	TBlocker *self = (TBlocker *)xcalloc(sizeof(TBlocker));
	TBlocker_init(self, table, groupIndex);
	return self;
}

void TBlocker_init(TBlocker *self, TPinballTable *table, int groupIndex)
{
	visualStruct visual;

	TCollisionComponent_init((TCollisionComponent *)self, table, groupIndex, 1);
	self->vt = &TBlocker_vtbl;

	memset(&visual, 0, sizeof(visual));

	loader_query_visual(groupIndex, 0, &visual);
	self->SoundIndex4 = visual.SoundIndex4;
	self->SoundIndex3 = visual.SoundIndex3;
	self->InitialDuration = 55;
	self->ExtendedDuration = 5;
	self->Threshold = 1000000000.0f;
	self->Timer = 0;
	self->MessageField = 0;
	self->ActiveFlag = 0;
	TPinballComponent_SpriteSet((TPinballComponent *)self, -1);
}

int TBlocker_Message(TPinballComponent *comp, int code, float value)
{
	TBlocker *self = (TBlocker *)comp;

	switch (code)
	{
	case MC_SetTiltLock:
	case MC_PlayerChanged:
	case MC_Reset:
	case MC_TBlockerDisable:
		if (self->Timer)
		{
			timer_kill(self->Timer);
			self->Timer = 0;
		}
		self->MessageField = 0;
		self->ActiveFlag = 0;
		TPinballComponent_SpriteSet((TPinballComponent *)self, -1);
		if (code == MC_TBlockerDisable)
			loader_play_sound(self->SoundIndex3, (TPinballComponent *)self, "TBlocker1");
		break;
	case MC_TBlockerEnable:
		self->ActiveFlag = 1;
		loader_play_sound(self->SoundIndex4, (TPinballComponent *)self, "TBlocker2");
		TPinballComponent_SpriteSet((TPinballComponent *)self, 0);
		if (self->Timer)
			timer_kill(self->Timer);
		self->Timer = 0;
		if (value >= 0)
			self->Timer = timer_set(value, self, TBlocker_TimerExpired);
		break;
	case MC_TBlockerRestartTimeout:
		if (self->Timer)
			timer_kill(self->Timer);
		self->Timer = timer_set(max_f(value, 0.0f), self, TBlocker_TimerExpired);
		break;
	default:
		break;
	}

	return 0;
}

void TBlocker_TimerExpired(int timerId, void *caller)
{
	TBlocker *blocker = (TBlocker *)caller;
	(void)timerId;
	blocker->Timer = 0;
	control_handler(MC_ControlTimerExpired, (TPinballComponent *)blocker);
}
