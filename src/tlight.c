/* tlight.c - TLight: a lamp of the table. Converted from TLight.cpp of
   SpaceCadetPinball. */

#include "tlight.h"
#include "control.h"
#include "loader.h"
#include "render.h"
#include "timer.h"
#include "tpbtable.h"

const component_vtbl TLight_vtbl =
{
	KIND_TLight,
	0,
	TPinballComponent_destroy,
	TLight_Message,
	TPinballComponent_port_draw,
	TPinballComponent_get_coords,
	NULL,
	NULL,
	NULL
};

TLight *TLight_new(TPinballTable *table, int groupIndex)
{
	TLight *self = (TLight *)xcalloc(sizeof(TLight));
	TLight_init(self, table, groupIndex);
	return self;
}

void TLight_init(TLight *self, TPinballTable *table, int groupIndex)
{
	float *floatArr1, *floatArr2;

	TPinballComponent_init((TPinballComponent *)self, table, groupIndex, 1);
	self->vt = &TLight_vtbl;

	/* Member initializers */
	self->BmpArr[0] = -1;
	self->BmpArr[1] = 0;
	self->FlashDelay[0] = 0;
	self->FlashDelay[1] = 0;
	self->FlashLightOnFlag = 0;
	self->LightOnFlag = 0;
	self->ToggledOffFlag = 0;
	self->ToggledOnFlag = 0;
	self->TurnOffAfterFlashingFg = 0;
	self->LightOnBmpIndex = 0;
	self->SourceDelay[0] = 0;
	self->SourceDelay[1] = 0;
	self->TemporaryOverrideFlag = 0;
	self->PreviousBitmap = -1;
	memset(self->PlayerData, 0, sizeof(self->PlayerData));

	self->TimeoutTimer = 0;
	self->FlasherOnFlag = 0;
	self->UndoOverrideTimer = 0;
	self->FlashTimer = 0;
	TLight_Reset(self);
	floatArr1 = loader_query_float_attribute(groupIndex, 0, 900);
	self->FlashDelay[0] = *floatArr1;
	self->SourceDelay[0] = *floatArr1;
	floatArr2 = loader_query_float_attribute(groupIndex, 0, 901);
	self->FlashDelay[1] = *floatArr2;
	self->SourceDelay[1] = *floatArr2;
}

int TLight_Message(TPinballComponent *comp, int code, float value)
{
	TLight *self = (TLight *)comp;
	int bmpIndex;

	switch (code)
	{
	case MC_Reset:
		{
			int index;
			TLight_Reset(self);
			for (index = 0; index < self->PinballTable->PlayerCount; ++index)
			{
				TLight_player_backup *playerPtr = &self->PlayerData[index];
				playerPtr->FlasherOnFlag = self->FlasherOnFlag;
				playerPtr->LightOnBmpIndex = self->LightOnBmpIndex;
				playerPtr->LightOnFlag = self->LightOnFlag;
				playerPtr->MessageField = self->MessageField;
			}
			break;
		}
	case MC_PlayerChanged:
		{
			TLight_player_backup *playerPtr = &self->PlayerData[self->PinballTable->CurrentPlayer];
			playerPtr->FlasherOnFlag = self->FlasherOnFlag;
			playerPtr->LightOnBmpIndex = self->LightOnBmpIndex;
			playerPtr->LightOnFlag = self->LightOnFlag;
			playerPtr->MessageField = self->MessageField;

			TLight_Reset(self);

			playerPtr = &self->PlayerData[(int)FFLOOR(value)];
			self->FlasherOnFlag = playerPtr->FlasherOnFlag;
			self->LightOnBmpIndex = playerPtr->LightOnBmpIndex;
			self->LightOnFlag = playerPtr->LightOnFlag;
			self->MessageField = playerPtr->MessageField;
			if (self->LightOnBmpIndex)
			{
				COMP_MESSAGE(self, MC_TLightSetOnStateBmpIndex, (float)self->LightOnBmpIndex);
			}
			if (self->LightOnFlag)
				COMP_MESSAGE(self, MC_TLightTurnOn, 0.0);
			if (self->FlasherOnFlag)
				COMP_MESSAGE(self, MC_TLightFlasherStart, 0.0);
			break;
		}
	case MC_TLightTurnOff:
		self->LightOnFlag = 0;
		if (!self->FlasherOnFlag && !self->ToggledOffFlag && !self->ToggledOnFlag)
			TLight_SetSpriteBmp(self, self->BmpArr[0]);
		break;
	case MC_TLightTurnOn:
		self->LightOnFlag = 1;
		if (!self->FlasherOnFlag && !self->ToggledOffFlag && !self->ToggledOnFlag)
			TLight_SetSpriteBmp(self, self->BmpArr[1]);
		break;
	case MC_TLightGetLightOnFlag:
		return self->LightOnFlag;
	case MC_TLightGetFlasherOnFlag:
		return self->FlasherOnFlag;
	case MC_TLightFlasherStart:
		TLight_schedule_timeout(self, 0.0);
		if (!self->FlasherOnFlag || !self->FlashTimer)
		{
			self->FlasherOnFlag = 1;
			self->ToggledOnFlag = 0;
			self->ToggledOffFlag = 0;
			self->TurnOffAfterFlashingFg = 0;
			TLight_flasher_start(self, self->LightOnFlag);
		}
		break;
	case MC_TLightApplyMultDelay:
		self->FlashDelay[0] = value * self->SourceDelay[0];
		self->FlashDelay[1] = value * self->SourceDelay[1];
		break;
	case MC_TLightApplyDelay:
		self->FlashDelay[0] = self->SourceDelay[0];
		self->FlashDelay[1] = self->SourceDelay[1];
		break;
	case MC_TLightFlasherStartTimed:
		if (!self->FlasherOnFlag)
			TLight_flasher_start(self, self->LightOnFlag);
		self->FlasherOnFlag = 1;
		self->ToggledOnFlag = 0;
		self->TurnOffAfterFlashingFg = 0;
		self->ToggledOffFlag = 0;
		TLight_schedule_timeout(self, value);
		break;
	case MC_TLightTurnOffTimed:
		if (!self->ToggledOffFlag)
		{
			if (self->FlasherOnFlag)
			{
				TLight_flasher_stop(self, 0);
				self->FlasherOnFlag = 0;
			}
			else
			{
				TLight_SetSpriteBmp(self, self->BmpArr[0]);
			}
			self->ToggledOffFlag = 1;
			self->ToggledOnFlag = 0;
		}
		TLight_schedule_timeout(self, value);
		break;
	case MC_TLightTurnOnTimed:
		if (!self->ToggledOnFlag)
		{
			if (self->FlasherOnFlag)
			{
				TLight_flasher_stop(self, 1);
				self->FlasherOnFlag = 0;
			}
			else
			{
				TLight_SetSpriteBmp(self, self->BmpArr[1]);
			}
			self->ToggledOnFlag = 1;
			self->ToggledOffFlag = 0;
		}
		TLight_schedule_timeout(self, value);
		break;
	case MC_TLightSetOnStateBmpIndex:
		self->LightOnBmpIndex = clamp_i((int)FFLOOR(value), 0, self->ListBitmap->Count - 1);
		self->BmpArr[0] = -1;
		self->BmpArr[1] = self->LightOnBmpIndex;
		if (!self->FlasherOnFlag)
		{
			if (self->ToggledOffFlag)
				bmpIndex = 0;
			else if (self->ToggledOnFlag)
				bmpIndex = 1;
			else
				bmpIndex = self->LightOnFlag;
		}
		else
		{
			bmpIndex = self->FlashLightOnFlag;
		}
		TLight_SetSpriteBmp(self, self->BmpArr[bmpIndex]);
		break;
	case MC_TLightIncOnStateBmpIndex:
		bmpIndex = self->LightOnBmpIndex + 1;
		if (bmpIndex >= self->ListBitmap->Count)
			bmpIndex = self->ListBitmap->Count - 1;
		COMP_MESSAGE(self, MC_TLightSetOnStateBmpIndex, (float)bmpIndex);
		break;
	case MC_TLightDecOnStateBmpIndex:
		bmpIndex = self->LightOnBmpIndex - 1;
		if (bmpIndex < 0)
			bmpIndex = 0;
		COMP_MESSAGE(self, MC_TLightSetOnStateBmpIndex, (float)bmpIndex);
		break;
	case MC_TLightResetTimed:
		if (self->TimeoutTimer)
			timer_kill(self->TimeoutTimer);
		self->TimeoutTimer = 0;
		if (self->FlasherOnFlag)
			TLight_flasher_stop(self, -1);
		self->FlasherOnFlag = 0;
		self->ToggledOffFlag = 0;
		self->ToggledOnFlag = 0;
		TLight_SetSpriteBmp(self, self->BmpArr[self->LightOnFlag]);
		break;
	case MC_TLightFlashTimedThenStayOn:
		self->TurnOffAfterFlashingFg = 0;
		if (self->UndoOverrideTimer)
			timer_kill(self->UndoOverrideTimer);
		self->UndoOverrideTimer = 0;
		COMP_MESSAGE(self, MC_TLightTurnOn, 0.0);
		COMP_MESSAGE(self, MC_TLightFlasherStartTimed, value);
		break;
	case MC_TLightFlashTimedThenStayOff:
		if (self->UndoOverrideTimer)
			timer_kill(self->UndoOverrideTimer);
		self->UndoOverrideTimer = 0;
		COMP_MESSAGE(self, MC_TLightFlasherStartTimed, value);
		self->TurnOffAfterFlashingFg = 1;
		break;
	case MC_TLightToggleValue:
		COMP_MESSAGE(self, (int)FFLOOR(value) ? MC_TLightTurnOn : MC_TLightTurnOff, 0.0);
		return self->LightOnFlag;
	case MC_TLightResetAndToggleValue:
		COMP_MESSAGE(self, MC_TLightToggleValue, value);
		COMP_MESSAGE(self, MC_TLightResetTimed, 0.0);
		return self->LightOnFlag;
	case MC_TLightResetAndTurnOn:
		COMP_MESSAGE(self, MC_TLightTurnOn, 0.0);
		COMP_MESSAGE(self, MC_TLightResetTimed, 0.0);
		break;
	case MC_TLightResetAndTurnOff:
		COMP_MESSAGE(self, MC_TLightTurnOff, 0.0);
		COMP_MESSAGE(self, MC_TLightResetTimed, 0.0);
		break;
	case MC_TLightToggle:
		COMP_MESSAGE(self, MC_TLightToggleValue, (float)!self->LightOnFlag);
		return self->LightOnFlag;
	case MC_TLightResetAndToggle:
		COMP_MESSAGE(self, MC_TLightResetAndToggleValue, (float)!self->LightOnFlag);
		return self->LightOnFlag;
	case MC_TLightSetMessageField:
		self->MessageField = (int)FFLOOR(value);
		break;
	case MC_TLightFtTmpOverrideOn:
	case MC_TLightFtTmpOverrideOff:
		/* FT codes in negative to avoid overlap with 3DPB TLightGroup codes */
		TPinballComponent_SpriteSet((TPinballComponent *)self, self->BmpArr[code == MC_TLightFtTmpOverrideOn]);
		if (self->UndoOverrideTimer)
			timer_kill(self->UndoOverrideTimer);
		self->UndoOverrideTimer = 0;
		if (value > 0)
		{
			self->TemporaryOverrideFlag = 1;
			self->UndoOverrideTimer = timer_set(value, self, TLight_UndoTmpOverride);
		}
		break;
	case MC_TLightFtResetOverride:
		if (self->UndoOverrideTimer)
			timer_kill(self->UndoOverrideTimer);
		self->UndoOverrideTimer = 0;
		self->TemporaryOverrideFlag = 0;
		TPinballComponent_SpriteSet((TPinballComponent *)self, self->PreviousBitmap);
		break;
	default:
		break;
	}

	return 0;
}

void TLight_Reset(TLight *self)
{
	if (self->TimeoutTimer)
		timer_kill(self->TimeoutTimer);
	if (self->UndoOverrideTimer)
		timer_kill(self->UndoOverrideTimer);
	if (self->FlasherOnFlag)
		TLight_flasher_stop(self, -1);
	self->TimeoutTimer = 0;
	self->UndoOverrideTimer = 0;
	self->LightOnFlag = 0;
	self->LightOnBmpIndex = 0;
	self->ToggledOffFlag = 0;
	self->ToggledOnFlag = 0;
	self->FlasherOnFlag = 0;
	self->TemporaryOverrideFlag = 0;
	self->TurnOffAfterFlashingFg = 0;
	self->PreviousBitmap = -1;
	self->BmpArr[0] = -1;
	self->BmpArr[1] = 0;
	TLight_SetSpriteBmp(self, self->BmpArr[0]);
	self->MessageField = 0;
}

void TLight_schedule_timeout(TLight *self, float time)
{
	self->FlashDelay[0] = self->SourceDelay[0];
	self->FlashDelay[1] = self->SourceDelay[1];
	if (self->TimeoutTimer)
		timer_kill(self->TimeoutTimer);
	self->TimeoutTimer = 0;
	if (time > 0.0f)
		self->TimeoutTimer = timer_set(time, self, TLight_TimerExpired);
}

void TLight_TimerExpired(int timerId, void *caller)
{
	TLight *light = (TLight *)caller;
	(void)timerId;
	if (light->FlasherOnFlag)
		TLight_flasher_stop(light, -1);
	TLight_SetSpriteBmp(light, light->BmpArr[light->LightOnFlag]);
	light->ToggledOffFlag = 0;
	light->ToggledOnFlag = 0;
	light->FlasherOnFlag = 0;
	light->TimeoutTimer = 0;
	if (light->TurnOffAfterFlashingFg)
	{
		light->TurnOffAfterFlashingFg = 0;
		COMP_MESSAGE(light, MC_TLightResetAndTurnOff, 0.0);
	}
	if (light->Control)
		control_handler(MC_ControlTimerExpired, (TPinballComponent *)light);
}


void TLight_flasher_stop(TLight *self, int bmpIndex)
{
	if (self->FlashTimer)
		timer_kill(self->FlashTimer);
	self->FlashTimer = 0;
	if (bmpIndex >= 0)
	{
		self->FlashLightOnFlag = bmpIndex != 0;
		TLight_SetSpriteBmp(self, self->BmpArr[self->FlashLightOnFlag]);
	}
}

void TLight_flasher_start(TLight *self, int bmpIndex)
{
	self->FlashLightOnFlag = bmpIndex != 0;
	TLight_flasher_callback(0, self);
}

void TLight_SetSpriteBmp(TLight *self, int index)
{
	self->PreviousBitmap = index;
	if (!self->TemporaryOverrideFlag)
		TPinballComponent_SpriteSet((TPinballComponent *)self, index);
}

void TLight_flasher_callback(int timerId, void *caller)
{
	TLight *light = (TLight *)caller;
	(void)timerId;
	light->FlashLightOnFlag ^= 1;
	TLight_SetSpriteBmp(light, light->BmpArr[light->FlashLightOnFlag]);
	light->FlashTimer = timer_set(light->FlashDelay[light->FlashLightOnFlag], light, TLight_flasher_callback);
}

void TLight_UndoTmpOverride(int timerId, void *caller)
{
	TLight *light = (TLight *)caller;
	(void)timerId;
	COMP_MESSAGE(light, MC_TLightFtResetOverride, 0.0f);
}

int TLight_light_on(const TLight *self)
{
	return self->LightOnFlag || self->ToggledOnFlag || self->FlasherOnFlag;
}
