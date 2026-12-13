/* tlightgr.c - TLightGroup: a group of lamps with animations. Converted
   from TLightGroup.cpp of SpaceCadetPinball. */

#include "tlightgr.h"
#include "util.h"
#include "control.h"
#include "loader.h"
#include "timer.h"
#include "tlight.h"
#include "tpbtable.h"

const component_vtbl TLightGroup_vtbl =
{
	KIND_TLightGroup,
	0,
	TLightGroup_destroy,
	TLightGroup_Message,
	TPinballComponent_port_draw,
	TPinballComponent_get_coords,
	NULL,
	NULL,
	TLightGroup_Reset
};

#define LIGHT_AT(i) ((TLight *)self->List.items[(i)])

TLightGroup *TLightGroup_new(TPinballTable *table, int groupIndex)
{
	TLightGroup *self = (TLightGroup *)xcalloc(sizeof(TLightGroup));
	TLightGroup_init(self, table, groupIndex);
	return self;
}

void TLightGroup_init(TLightGroup *self, TPinballTable *table, int groupIndex)
{
	TPinballComponent_init((TPinballComponent *)self, table, groupIndex, 0);
	self->vt = &TLightGroup_vtbl;

	/* Member initializers */
	ptrvec_init(&self->List);
	self->Timer1Time = 0;
	self->MessageField2 = MC_TLightGroupNull;
	self->AnimationFlag = 0;
	memset(self->PlayerData, 0, sizeof(self->PlayerData));

	self->Timer = 0;
	self->NotifyTimer = 0;
	TLightGroup_Reset(self);
	if (groupIndex > 0)
	{
		int count;
		i16 *groupIndArr;
		int index;
		self->Timer1TimeDefault = *loader_query_float_attribute(groupIndex, 0, 903);
		groupIndArr = loader_query_iattribute(groupIndex, 1027, &count);
		for (index = 0; index < count; ++groupIndArr)
		{
			TPinballComponent *found = TPinballTable_find_component_i(table, *groupIndArr);
			TLight *comp = COMP_AS(found, KIND_TLight, TLight);
			if (comp)
				ptrvec_push(&self->List, comp);
			++index;
		}
	}
}

void TLightGroup_destroy(TPinballComponent *comp)
{
	TLightGroup *self = (TLightGroup *)comp;
	ptrvec_free(&self->List);
	TPinballComponent_destroy(comp);
}

int TLightGroup_Message(TPinballComponent *comp, int code, float value)
{
	TLightGroup *self = (TLightGroup *)comp;
	int const count = self->List.count;

	switch (code)
	{
	case MC_SetTiltLock:
	case MC_GameOver:
		break;
	case MC_PlayerChanged:
		{
			TLightGroup_player_backup *playerPtr = &self->PlayerData[self->PinballTable->CurrentPlayer];
			playerPtr->MessageField = self->MessageField;
			playerPtr->MessageField2 = self->MessageField2;
			playerPtr->Timer1Time = self->Timer1Time;

			COMP_RESET(self);

			playerPtr = &self->PlayerData[(int)FFLOOR(value)];
			self->MessageField = playerPtr->MessageField;
			self->MessageField2 = playerPtr->MessageField2;
			self->Timer1Time = playerPtr->Timer1Time;
			if (!(self->MessageField == 0))
				TLightGroup_TimerExpired(0, self);
			break;
		}
	case MC_Reset:
		{
			int index;
			COMP_RESET(self);
			for (index = 0; index < self->PinballTable->PlayerCount; index++)
			{
				TLightGroup_player_backup *playerPtr = &self->PlayerData[index];
				playerPtr->MessageField = self->MessageField;
				playerPtr->MessageField2 = self->MessageField2;
				playerPtr->Timer1Time = self->Timer1Time;
			}
			break;
		}
	case MC_TLightGroupStepBackward:
		{
			TLight *lastLight = LIGHT_AT(count - 1);
			int lastMessage, lastStatus;
			int index;
			TLight *firstLight;
			if (lastLight->FlasherOnFlag || lastLight->ToggledOnFlag || lastLight->ToggledOffFlag)
				break;
			if (self->MessageField2 != MC_TLightGroupNull)
			{
				TLightGroup_Message((TPinballComponent *)self, MC_TLightGroupReset, 0.0);
			}
			self->AnimationFlag = 1;
			self->MessageField2 = code;
			lastMessage = lastLight->MessageField;
			lastStatus = lastLight->LightOnFlag;
			for (index = count - 1; index > 0; --index)
			{
				TLight *lightCur = LIGHT_AT(index);
				TLight *lightPrev = LIGHT_AT(index - 1);
				COMP_MESSAGE(lightCur, lightPrev->LightOnFlag ? MC_TLightTurnOn : MC_TLightTurnOff, 0.0);
				lightCur->MessageField = lightPrev->MessageField;
			}
			firstLight = LIGHT_AT(0);
			COMP_MESSAGE(firstLight, lastStatus ? MC_TLightTurnOn : MC_TLightTurnOff, 0.0);
			firstLight->MessageField = lastMessage;
			TLightGroup_reschedule_anim(self, value);
			break;
		}
	case MC_TLightGroupStepForward:
		{
			TLight *lastLight = LIGHT_AT(count - 1);
			TLight *firstLight;
			int firstMessage, firstStatus;
			int index;
			if (lastLight->FlasherOnFlag || lastLight->ToggledOnFlag || lastLight->ToggledOffFlag)
				break;
			if (self->MessageField2 != MC_TLightGroupNull)
			{
				TLightGroup_Message((TPinballComponent *)self, MC_TLightGroupReset, 0.0);
			}
			firstLight = LIGHT_AT(0);
			self->AnimationFlag = 1;
			self->MessageField2 = code;
			firstMessage = firstLight->MessageField;
			firstStatus = firstLight->LightOnFlag;
			for (index = 0; index < count - 1; index++)
			{
				TLight *lightCur = LIGHT_AT(index);
				TLight *lightNext = LIGHT_AT(index + 1);
				COMP_MESSAGE(lightCur, lightNext->LightOnFlag ? MC_TLightTurnOn : MC_TLightTurnOff, 0.0);
				lightCur->MessageField = lightNext->MessageField;
			}
			COMP_MESSAGE(lastLight, firstStatus ? MC_TLightTurnOn : MC_TLightTurnOff, 0.0);
			lastLight->MessageField = firstMessage;
			TLightGroup_reschedule_anim(self, value);
			break;
		}
	case MC_TLightGroupAnimationBackward:
		{
			TLight *lastLight, *firstLight;
			int lastStatus;
			int i;
			if (self->AnimationFlag || self->MessageField2 == MC_TLightGroupNull)
				TLightGroup_start_animation(self);
			self->MessageField2 = code;
			self->AnimationFlag = 0;
			lastLight = LIGHT_AT(count - 1);
			lastStatus = lastLight->ToggledOnFlag;
			for (i = count - 1; i > 0; --i)
			{
				TLight *lightCur = LIGHT_AT(i);
				TLight *lightPrev = LIGHT_AT(i - 1);
				COMP_MESSAGE(lightCur, lightPrev->ToggledOnFlag ? MC_TLightTurnOnTimed : MC_TLightTurnOffTimed,
				             0.0);
			}
			firstLight = LIGHT_AT(0);
			COMP_MESSAGE(firstLight, lastStatus ? MC_TLightTurnOnTimed : MC_TLightTurnOffTimed, 0);
			TLightGroup_reschedule_anim(self, value);
			break;
		}
	case MC_TLightGroupAnimationForward:
		{
			TLight *firstLight, *lastLight;
			int firstStatus;
			int i;
			if (self->AnimationFlag || self->MessageField2 == MC_TLightGroupNull)
				TLightGroup_start_animation(self);
			self->MessageField2 = code;
			self->AnimationFlag = 0;
			firstLight = LIGHT_AT(0);
			firstStatus = firstLight->ToggledOnFlag;
			for (i = 0; i < count - 1; i++)
			{
				TLight *lightCur = LIGHT_AT(i);
				TLight *lightNext = LIGHT_AT(i + 1);
				COMP_MESSAGE(lightCur, lightNext->ToggledOnFlag ? MC_TLightTurnOnTimed : MC_TLightTurnOffTimed,
				             0.0);
			}
			lastLight = LIGHT_AT(count - 1);
			COMP_MESSAGE(lastLight, firstStatus ? MC_TLightTurnOnTimed : MC_TLightTurnOffTimed, 0);
			TLightGroup_reschedule_anim(self, value);
			break;
		}
	case MC_TLightGroupLightShowAnim:
		{
			int i;
			if (self->AnimationFlag || self->MessageField2 == MC_TLightGroupNull)
				TLightGroup_start_animation(self);
			self->MessageField2 = code;
			self->AnimationFlag = 0;
			for (i = 0; i < self->List.count; i++)
			{
				TLight *light = LIGHT_AT(i);
				if (rand_int() % 100 > 70)
				{
					float randVal = rand_float() * value * 3.0f + 0.1f;
					COMP_MESSAGE(light, MC_TLightTurnOnTimed, randVal);
				}
			}
			TLightGroup_reschedule_anim(self, value);
			break;
		}
	case MC_TLightGroupGameOverAnimation:
		{
			int i;
			if (self->AnimationFlag || self->MessageField2 == MC_TLightGroupNull)
				TLightGroup_start_animation(self);
			self->MessageField2 = code;
			self->AnimationFlag = 0;
			for (i = 0; i < self->List.count; i++)
			{
				TLight *light = LIGHT_AT(i);
				float randVal = (float)(rand_int() % 100 > 70);
				COMP_MESSAGE(light, MC_TLightResetAndToggleValue, randVal);
			}
			TLightGroup_reschedule_anim(self, value);
			break;
		}
	case MC_TLightGroupRandomAnimSat:
		{
			int noBmpInd1Count = 0;
			int randModCount;
			int i;
			for (i = 0; i < self->List.count; i++)
			{
				TLight *light = LIGHT_AT(i);
				if (!light->LightOnFlag)
					++noBmpInd1Count;
			}
			if (!noBmpInd1Count)
				break;

			randModCount = (int)(rand_int() % noBmpInd1Count);
			for (i = self->List.count - 1; i >= 0; i--)
			{
				TLight *light = LIGHT_AT(i);
				if (!light->LightOnFlag && randModCount-- == 0)
				{
					COMP_MESSAGE(light, MC_TLightTurnOn, 0.0);
					break;
				}
			}

			if (self->MessageField2 != MC_TLightGroupNull)
				TLightGroup_start_animation(self);
			break;
		}
	case MC_TLightGroupRandomAnimDesat:
		{
			int bmpInd1Count = 0;
			int randModCount;
			int i;
			for (i = 0; i < self->List.count; i++)
			{
				TLight *light = LIGHT_AT(i);
				if (light->LightOnFlag)
					++bmpInd1Count;
			}
			if (!bmpInd1Count)
				break;

			randModCount = (int)(rand_int() % bmpInd1Count);
			for (i = self->List.count - 1; i >= 0; i--)
			{
				TLight *light = LIGHT_AT(i);
				if (light->LightOnFlag && randModCount-- == 0)
				{
					COMP_MESSAGE(light, MC_TLightTurnOff, 0.0);
					break;
				}
			}

			if (self->MessageField2 != MC_TLightGroupNull)
				TLightGroup_start_animation(self);
			break;
		}
	case MC_TLightGroupOffsetAnimFwd:
		{
			int index = TLightGroup_next_light_up(self);
			TLight *light;
			if (index < 0)
				break;
			light = LIGHT_AT(index);
			COMP_MESSAGE(light, MC_TLightTurnOn, 0.0);
			if (self->MessageField2 != MC_TLightGroupNull)
				TLightGroup_start_animation(self);
			return 1;
		}
	case MC_TLightGroupOffsetAnimBack:
		{
			int index = TLightGroup_next_light_down(self);
			TLight *light;
			if (index < 0)
				break;
			light = LIGHT_AT(index);
			COMP_MESSAGE(light, MC_TLightTurnOff, 0.0);
			if (self->MessageField2 != MC_TLightGroupNull)
				TLightGroup_start_animation(self);
			return 1;
		}
	case MC_TLightGroupReset:
		{
			if (self->Timer)
				timer_kill(self->Timer);
			self->Timer = 0;
			if (self->MessageField2 == MC_TLightGroupAnimationBackward ||
				self->MessageField2 == MC_TLightGroupAnimationForward ||
				self->MessageField2 == MC_TLightGroupLightShowAnim)
				TLightGroup_Message((TPinballComponent *)self, MC_TLightResetTimed, 0.0);
			self->MessageField2 = MC_TLightGroupNull;
			self->AnimationFlag = 0;
			break;
		}
	case MC_TLightGroupTurnOnAtIndex:
		{
			int index = (int)FFLOOR(value);
			TLight *light;
			if (index >= count || index < 0)
				break;

			light = LIGHT_AT(index);
			COMP_MESSAGE(light, MC_TLightTurnOn, 0.0);
			if (self->MessageField2 != MC_TLightGroupNull)
				TLightGroup_start_animation(self);
			break;
		}
	case MC_TLightGroupTurnOffAtIndex:
		{
			int index = (int)FFLOOR(value);
			TLight *light;
			if (index >= count || index < 0)
				break;

			light = LIGHT_AT(index);
			COMP_MESSAGE(light, MC_TLightTurnOff, 0.0);
			if (self->MessageField2 != MC_TLightGroupNull)
				TLightGroup_start_animation(self);
			break;
		}
	case MC_TLightGroupGetOnCount:
		{
			int bmp1Count = 0;
			int i;
			for (i = 0; i < self->List.count; i++)
			{
				TLight *light = LIGHT_AT(i);
				if (light->LightOnFlag)
					++bmp1Count;
			}
			return bmp1Count;
		}
	case MC_TLightGroupGetLightCount:
		return count;
	case MC_TLightGroupGetMessage2:
		return self->MessageField2;
	case MC_TLightGroupGetAnimationFlag:
		return self->AnimationFlag;
	case MC_TLightGroupResetAndTurnOn:
		{
			int index = TLightGroup_next_light_up(self);
			TLight *light;
			if (index < 0)
				break;
			if (self->MessageField2 != MC_TLightGroupNull || self->AnimationFlag)
				TLightGroup_Message((TPinballComponent *)self, MC_TLightGroupReset, 0.0);
			light = LIGHT_AT(index);
			COMP_MESSAGE(light, MC_TLightFlashTimedThenStayOn, value);
			return 1;
		}
	case MC_TLightGroupResetAndTurnOff:
		{
			int index = TLightGroup_next_light_down(self);
			TLight *light;
			if (index < 0)
				break;
			if (self->MessageField2 != MC_TLightGroupNull || self->AnimationFlag)
				TLightGroup_Message((TPinballComponent *)self, MC_TLightGroupReset, 0.0);
			light = LIGHT_AT(index);
			COMP_MESSAGE(light, MC_TLightFlashTimedThenStayOff, value);
			return 1;
		}
	case MC_TLightGroupRestartNotifyTmr:
		if (self->NotifyTimer)
			timer_kill(self->NotifyTimer);
		self->NotifyTimer = 0;
		if (value > 0.0f)
			self->NotifyTimer = timer_set(value, self, TLightGroup_NotifyTimerExpired);
		break;
	case MC_TLightGroupFlashWhenOn:
		{
			int i;
			for (i = self->List.count - 1; i >= 0; i--)
			{
				TLight *light = LIGHT_AT(i);
				if (light->LightOnFlag)
				{
					COMP_MESSAGE(light, MC_TLightTurnOff, 0.0);
					COMP_MESSAGE(light, MC_TLightFlashTimedThenStayOff, value);
				}
			}

			break;
		}
	case MC_TLightGroupToggleSplitIndex:
		{
			int index;
			control_handler(code, (TPinballComponent *)self);
			index = (int)FFLOOR(value);
			if (index >= 0 && index < count)
			{
				int i;
				/* Turn off lights (index, end] */
				for (i = count - 1; i > index; i--)
				{
					TLight *light = LIGHT_AT(i);
					COMP_MESSAGE(light, MC_TLightResetAndTurnOff, 0.0);
				}

				/* Turn on lights [begin, index] */
				for (i = index; i >= 0; i--)
				{
					TLight *light = LIGHT_AT(i);
					COMP_MESSAGE(light, MC_TLightResetAndTurnOn, 0.0);
				}
			}
			break;
		}
	case MC_TLightGroupStartFlasher:
		{
			int index = TLightGroup_next_light_down(self);
			if (index >= 0)
			{
				TLight *light = LIGHT_AT(index);
				COMP_MESSAGE(light, MC_TLightFlasherStart, 0.0);
			}
			break;
		}
	default:
		{
			int i;
			for (i = self->List.count - 1; i >= 0; i--)
			{
				TLight *light = LIGHT_AT(i);
				COMP_MESSAGE(light, code, value);
			}
			break;
		}
	}
	return 0;
}

void TLightGroup_Reset(TLightGroup *self)
{
	if (self->Timer)
		timer_kill(self->Timer);
	self->Timer = 0;
	if (self->NotifyTimer)
		timer_kill(self->NotifyTimer);
	self->NotifyTimer = 0;
	self->MessageField2 = MC_TLightGroupNull;
	self->AnimationFlag = 0;
	self->Timer1Time = self->Timer1TimeDefault;
}

void TLightGroup_reschedule_anim(TLightGroup *self, float time)
{
	if (self->Timer)
		timer_kill(self->Timer);
	self->Timer = 0;
	if (time == 0)
	{
		self->MessageField2 = MC_TLightGroupNull;
		self->AnimationFlag = 0;
		return;
	}

	self->Timer1Time = time > 0.0f ? time : self->Timer1TimeDefault;
	self->Timer = timer_set(self->Timer1Time, self, TLightGroup_TimerExpired);
}

void TLightGroup_start_animation(TLightGroup *self)
{
	int i;
	for (i = self->List.count - 1; i >= 0; i--)
	{
		TLight *light = LIGHT_AT(i);
		if (light->LightOnFlag)
			COMP_MESSAGE(light, MC_TLightTurnOnTimed, 0.0);
		else
			COMP_MESSAGE(light, MC_TLightTurnOffTimed, 0.0);
	}
}

int TLightGroup_next_light_up(TLightGroup *self)
{
	int index;
	for (index = 0; index < self->List.count; ++index)
	{
		if (!LIGHT_AT(index)->LightOnFlag)
			return index;
	}
	return -1;
}

int TLightGroup_next_light_down(TLightGroup *self)
{
	int index;
	for (index = self->List.count - 1; index >= 0; --index)
	{
		if (LIGHT_AT(index)->LightOnFlag)
			return index;
	}
	return -1;
}

void TLightGroup_TimerExpired(int timerId, void *caller)
{
	TLightGroup *group = (TLightGroup *)caller;
	(void)timerId;
	group->Timer = 0;
	COMP_MESSAGE(group, group->MessageField2, group->Timer1Time);
}

void TLightGroup_NotifyTimerExpired(int timerId, void *caller)
{
	TLightGroup *group = (TLightGroup *)caller;
	(void)timerId;
	group->NotifyTimer = 0;
	control_handler(MC_ControlNotifyTimerExpired, (TPinballComponent *)group);
}
