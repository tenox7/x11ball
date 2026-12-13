/* ttimer.c - TTimer: a timer of the table. Converted from TTimer.cpp of SpaceCadetPinball. */

#include "ttimer.h"
#include "control.h"
#include "timer.h"

const component_vtbl TTimer_vtbl =
{
	KIND_TTimer,
	0,
	TPinballComponent_destroy,
	TTimer_Message,
	TPinballComponent_port_draw,
	TPinballComponent_get_coords,
	NULL,
	NULL,
	NULL
};

TTimer *TTimer_new(TPinballTable *table, int groupIndex)
{
	TTimer *self = (TTimer *)xcalloc(sizeof(TTimer));
	TTimer_init(self, table, groupIndex);
	return self;
}

void TTimer_init(TTimer *self, TPinballTable *table, int groupIndex)
{
	TPinballComponent_init((TPinballComponent *)self, table, groupIndex, 1);
	self->vt = &TTimer_vtbl;

	self->Timer = 0;
}

int TTimer_Message(TPinballComponent *comp, int code, float value)
{
	TTimer *self = (TTimer *)comp;

	switch (code)
	{
	case MC_TTimerResetTimer:
		if (self->Timer)
			timer_kill(self->Timer);
		self->Timer = timer_set(value, self, TTimer_TimerExpired);
		break;
	case MC_SetTiltLock:
	case MC_GameOver:
	case MC_Reset:
		if (self->Timer)
		{
			timer_kill(self->Timer);
			self->Timer = 0;
		}
		break;
	default: break;
	}
	return 0;
}

void TTimer_TimerExpired(int timerId, void *caller)
{
	TTimer *timer = (TTimer *)caller;
	(void)timerId;
	timer->Timer = 0;
	control_handler(MC_ControlTimerExpired, (TPinballComponent *)timer);
}
