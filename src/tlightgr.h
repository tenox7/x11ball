/* tlightgr.h - TLightGroup: a group of lamps with animations. ANSI C89.
   From TLightGroup.h / TLightGroup.cpp. */

#ifndef TLIGHTGR_H
#define TLIGHTGR_H

#include "tpbcomp.h"

struct TLightGroup_player_backup
{
	int MessageField;
	int MessageField2; /* MessageCode */
	float Timer1Time;
	int Unknown3;
};

/* List: std::vector<TLight *>, a ptrvec of TLight *. */
#define TLIGHTGROUP_FIELDS TPINBALLCOMPONENT_FIELDS \
	ptrvec List; \
	float Timer1Time; \
	float Timer1TimeDefault; \
	int MessageField2; /* MessageCode */ \
	int AnimationFlag; \
	int NotifyTimer; \
	int Timer; \
	TLightGroup_player_backup PlayerData[4];

struct TLightGroup
{
	TLIGHTGROUP_FIELDS
};

extern const component_vtbl TLightGroup_vtbl;
TLightGroup *TLightGroup_new(TPinballTable *table, int groupIndex);
void TLightGroup_init(TLightGroup *self, TPinballTable *table, int groupIndex);
/* ~TLightGroup() = default: the destroy frees List (the member destructor
   of C++), then calls TPinballComponent_destroy. */
void TLightGroup_destroy(TPinballComponent *self);
int TLightGroup_Message(TPinballComponent *self, int code, float value);
/* virtual void Reset(): the Reset slot. Call it with COMP_RESET(group);
   TLightGroup::Reset() (the base version) is TLightGroup_Reset(group). */
void TLightGroup_Reset(TLightGroup *self);
void TLightGroup_reschedule_anim(TLightGroup *self, float time); /* reschedule_animation */
void TLightGroup_start_animation(TLightGroup *self);
int TLightGroup_next_light_up(TLightGroup *self);
int TLightGroup_next_light_down(TLightGroup *self);
void TLightGroup_TimerExpired(int timerId, void *caller);
void TLightGroup_NotifyTimerExpired(int timerId, void *caller);

#endif
