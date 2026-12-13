/* tcompgrp.h - TComponentGroup: a group of components that get the same
   messages. ANSI C89. From TComponentGroup.h / TComponentGroup.cpp. */

#ifndef TCOMPGRP_H
#define TCOMPGRP_H

#include "tpbcomp.h"

/* List: std::vector<TPinballComponent *>, a ptrvec. The destroy frees it. */
struct TComponentGroup
{
	TPINBALLCOMPONENT_FIELDS
	ptrvec List;
	int Timer;
};

extern const component_vtbl TComponentGroup_vtbl;
TComponentGroup *TComponentGroup_new(TPinballTable *table, int groupIndex);
void TComponentGroup_init(TComponentGroup *self, TPinballTable *table, int groupIndex);
void TComponentGroup_destroy(TPinballComponent *self);
int TComponentGroup_Message(TPinballComponent *self, int code, float value);
void TComponentGroup_NotifyTimerExp(int timerId, void *caller); /* NotifyTimerExpired */

#endif
