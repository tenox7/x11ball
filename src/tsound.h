/* tsound.h - TSound: a sound of the table. ANSI C89. From TSound.h / TSound.cpp. */

#ifndef TSOUND_H
#define TSOUND_H

#include "tpbcomp.h"

struct TSound
{
	TPINBALLCOMPONENT_FIELDS
	int SoundIndex;
};

extern const component_vtbl TSound_vtbl;
TSound *TSound_new(TPinballTable *table, int groupIndex);
void TSound_init(TSound *self, TPinballTable *table, int groupIndex);
float TSound_Play(TSound *self, TPinballComponent *soundSource, const char *info);

#endif
