/* tlightbg.c - TLightBargraph: a light group that counts down (the fuel
   bar). Converted from TLightBargraph.cpp of SpaceCadetPinball. */

#include "tlightbg.h"
#include "control.h"
#include "loader.h"
#include "timer.h"
#include "tpbtable.h"

const component_vtbl TLightBargraph_vtbl =
{
	KIND_TLightBargraph,
	0,
	TLightBargraph_destroy,
	TLightBargraph_Message,
	TPinballComponent_port_draw,
	TPinballComponent_get_coords,
	NULL,
	NULL,
	TLightBargraph_Reset
};

TLightBargraph *TLightBargraph_new(TPinballTable *table, int groupIndex)
{
	TLightBargraph *self = (TLightBargraph *)xcalloc(sizeof(TLightBargraph));
	TLightBargraph_init(self, table, groupIndex);
	return self;
}

void TLightBargraph_init(TLightBargraph *self, TPinballTable *table, int groupIndex)
{
	TLightGroup_init((TLightGroup *)self, table, groupIndex);
	self->vt = &TLightBargraph_vtbl;

	/* Member initializers */
	self->TimerBargraph = 0;
	self->TimeIndex = 0;
	memset(self->PlayerTimerIndexBackup, 0, sizeof(self->PlayerTimerIndexBackup));

	self->TimerTimeArray = NULL;
	TLightBargraph_Reset((TLightGroup *)self);
	if (groupIndex > 0)
	{
		float *floatArr = loader_query_float_attribute(groupIndex, 0, 904);
		if (floatArr)
		{
			size_t count = 2 * (size_t)self->List.count;
			self->TimerTimeArray = (float *)xmalloc(count * sizeof(float));
			if (self->TimerTimeArray)
			{
				unsigned int i;
				for (i = 0u; i < count; ++floatArr)
					self->TimerTimeArray[i++] = *floatArr;
			}
		}
	}
}

void TLightBargraph_destroy(TPinballComponent *comp)
{
	TLightBargraph *self = (TLightBargraph *)comp;
	free(self->TimerTimeArray);
	TLightGroup_destroy(comp);
}

int TLightBargraph_Message(TPinballComponent *comp, int code, float value)
{
	TLightBargraph *self = (TLightBargraph *)comp;

	switch (code)
	{
	case MC_TLightGroupGetOnCount:
		return self->TimeIndex;
	case MC_TLightGroupToggleSplitIndex:
		{
			int timeIndex, maxCount;
			if (self->TimerBargraph)
			{
				timer_kill(self->TimerBargraph);
				self->TimerBargraph = 0;
			}
			timeIndex = (int)FFLOOR(value);
			maxCount = self->List.count * 2;
			if (timeIndex >= maxCount)
				timeIndex = maxCount - 1;
			if (timeIndex >= 0)
			{
				TLightGroup_Message((TPinballComponent *)self, MC_TLightGroupToggleSplitIndex, (float)(timeIndex / 2));
				if (!(timeIndex & 1))
					TLightGroup_Message((TPinballComponent *)self, MC_TLightGroupStartFlasher, 0.0);
				if (self->TimerTimeArray)
					self->TimerBargraph = timer_set(self->TimerTimeArray[timeIndex], self,
					                                TLightBargraph_TimerExpired);
				self->TimeIndex = timeIndex;
			}
			else
			{
				TLightGroup_Message((TPinballComponent *)self, MC_TLightResetAndTurnOff, 0.0);
				self->TimeIndex = 0;
			}
			break;
		}
	case MC_SetTiltLock:
		COMP_RESET(self);
		break;
	case MC_PlayerChanged:
		if (self->TimerBargraph)
		{
			timer_kill(self->TimerBargraph);
			self->TimerBargraph = 0;
		}
		self->PlayerTimerIndexBackup[self->PinballTable->CurrentPlayer] = self->TimeIndex;
		COMP_RESET(self);
		self->TimeIndex = self->PlayerTimerIndexBackup[(int)FFLOOR(value)];
		if (self->TimeIndex)
		{
			TLightBargraph_Message((TPinballComponent *)self, MC_TLightGroupToggleSplitIndex,
			                       (float)self->TimeIndex);
		}
		break;
	case MC_Reset:
		{
			int *playerPtr;
			int index;
			COMP_RESET(self);
			playerPtr = self->PlayerTimerIndexBackup;
			for (index = 0; index < self->PinballTable->PlayerCount; ++index)
			{
				*playerPtr = self->TimeIndex;

				++playerPtr;
			}
			TLightGroup_Message((TPinballComponent *)self, MC_Reset, value);
			break;
		}
	default:
		TLightGroup_Message((TPinballComponent *)self, code, value);
		break;
	}
	return 0;
}

void TLightBargraph_Reset(TLightGroup *group)
{
	TLightBargraph *self = (TLightBargraph *)group;
	if (self->TimerBargraph)
	{
		timer_kill(self->TimerBargraph);
		self->TimerBargraph = 0;
	}
	self->TimeIndex = 0;
	TLightGroup_Reset(group);
}

void TLightBargraph_TimerExpired(int timerId, void *caller)
{
	TLightBargraph *bar = (TLightBargraph *)caller;
	(void)timerId;
	bar->TimerBargraph = 0;
	if (bar->TimeIndex)
	{
		COMP_MESSAGE(bar, MC_TLightGroupToggleSplitIndex, (float)(bar->TimeIndex - 1));
		control_handler(MC_ControlTimerExpired, (TPinballComponent *)bar);
	}
	else
	{
		COMP_MESSAGE(bar, MC_TLightResetAndTurnOff, 0.0);
		control_handler(MC_TLightGroupCountdownEnded, (TPinballComponent *)bar);
	}
}
