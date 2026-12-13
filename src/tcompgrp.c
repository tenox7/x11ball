/* tcompgrp.c - TComponentGroup: a group of components that get the same messages. Converted from TComponentGroup.cpp of SpaceCadetPinball. */

#include "tcompgrp.h"
#include "control.h"
#include "loader.h"
#include "timer.h"
#include "tpbtable.h"

const component_vtbl TComponentGroup_vtbl =
{
	KIND_TComponentGroup,
	0,
	TComponentGroup_destroy,
	TComponentGroup_Message,
	TPinballComponent_port_draw,
	TPinballComponent_get_coords,
	NULL,
	NULL,
	NULL
};

TComponentGroup *TComponentGroup_new(TPinballTable *table, int groupIndex)
{
	TComponentGroup *self = (TComponentGroup *)xcalloc(sizeof(TComponentGroup));
	TComponentGroup_init(self, table, groupIndex);
	return self;
}

void TComponentGroup_init(TComponentGroup *self, TPinballTable *table, int groupIndex)
{
	TPinballComponent_init((TPinballComponent *)self, table, groupIndex, 0);
	self->vt = &TComponentGroup_vtbl;

	self->Timer = 0;
	if (groupIndex > 0)
	{
		int attrCount;
		i16 *shortArr = loader_query_iattribute(groupIndex, 1027, &attrCount);
		i16 *shortArrPtr = shortArr;
		int index;
		for (index = 0; index < attrCount; ++index, ++shortArrPtr)
		{
			TPinballComponent *component = TPinballTable_find_component_i(table, *shortArrPtr);
			if (component)
				ptrvec_push(&self->List, component);
		}
	}
}

void TComponentGroup_destroy(TPinballComponent *comp)
{
	TComponentGroup *self = (TComponentGroup *)comp;

	if (self->Timer)
	{
		timer_kill(self->Timer);
		self->Timer = 0;
	}
	ptrvec_free(&self->List);
	TPinballComponent_destroy(comp);
}

int TComponentGroup_Message(TPinballComponent *comp, int code, float value)
{
	TComponentGroup *self = (TComponentGroup *)comp;

	if (code == MC_TCompGroupResetNotifyTimer)
	{
		if (self->Timer)
		{
			timer_kill(self->Timer);
			self->Timer = 0;
		}
		if (value > 0.0f)
			self->Timer = timer_set(value, self, TComponentGroup_NotifyTimerExp);
	}
	else if (code < MC_Pause || (code > MC_SetTiltLock &&
		code != MC_PlayerChanged && code != MC_GameOver))
	{
		int i;
		for (i = 0; i < self->List.count; i++)
		{
			TPinballComponent *component = (TPinballComponent *)self->List.items[i];
			COMP_MESSAGE(component, code, value);
		}
	}
	return 0;
}

void TComponentGroup_NotifyTimerExp(int timerId, void *caller)
{
	TComponentGroup *compGroup = (TComponentGroup *)caller;
	(void)timerId;
	compGroup->Timer = 0;
	control_handler(MC_ControlNotifyTimerExpired, (TPinballComponent *)compGroup);
}
