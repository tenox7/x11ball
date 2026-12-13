/* tlightbg.h - TLightBargraph: a light group that counts down (the fuel
   bar). ANSI C89. From TLightBargraph.h / TLightBargraph.cpp. */

#ifndef TLIGHTBG_H
#define TLIGHTBG_H

#include "tlightgr.h"

struct TLightBargraph
{
	TLIGHTGROUP_FIELDS
	float *TimerTimeArray;
	int TimerBargraph;
	int TimeIndex;
	int PlayerTimerIndexBackup[4];
};

extern const component_vtbl TLightBargraph_vtbl;
TLightBargraph *TLightBargraph_new(TPinballTable *table, int groupIndex);
void TLightBargraph_init(TLightBargraph *self, TPinballTable *table, int groupIndex);
void TLightBargraph_destroy(TPinballComponent *self);
int TLightBargraph_Message(TPinballComponent *self, int code, float value);
void TLightBargraph_Reset(TLightGroup *self);
void TLightBargraph_TimerExpired(int timerId, void *caller); /* BargraphTimerExpired */

#endif
