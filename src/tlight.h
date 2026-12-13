/* tlight.h - TLight: a lamp of the table. ANSI C89. From TLight.h / TLight.cpp. */

#ifndef TLIGHT_H
#define TLIGHT_H

#include "tpbcomp.h"

struct TLight_player_backup
{
	int MessageField;
	int LightOnFlag;
	int LightOnBmpIndex;
	int FlasherOnFlag;
};

/* C++ member initializers: BmpArr {-1, 0}, PreviousBitmap -1, the others
   that have {} are 0. */
struct TLight
{
	TPINBALLCOMPONENT_FIELDS
	int BmpArr[2];
	float FlashDelay[2];
	int FlashTimer;
	int FlashLightOnFlag;
	int LightOnFlag;
	int FlasherOnFlag;
	int ToggledOffFlag;
	int ToggledOnFlag;
	int TurnOffAfterFlashingFg;
	int LightOnBmpIndex;
	float SourceDelay[2];
	int TimeoutTimer;
	int UndoOverrideTimer;
	int TemporaryOverrideFlag;
	int PreviousBitmap;
	TLight_player_backup PlayerData[4];
};

extern const component_vtbl TLight_vtbl;
TLight *TLight_new(TPinballTable *table, int groupIndex);
void TLight_init(TLight *self, TPinballTable *table, int groupIndex);
int TLight_Message(TPinballComponent *self, int code, float value);
/* Not virtual (not the TLightGroup Reset slot). */
void TLight_Reset(TLight *self);
void TLight_schedule_timeout(TLight *self, float time);
void TLight_flasher_stop(TLight *self, int bmpIndex);
void TLight_flasher_start(TLight *self, int bmpIndex);
void TLight_SetSpriteBmp(TLight *self, int index);
int TLight_light_on(const TLight *self);
void TLight_TimerExpired(int timerId, void *caller);
void TLight_flasher_callback(int timerId, void *caller);
void TLight_UndoTmpOverride(int timerId, void *caller);

#endif
