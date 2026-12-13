/* tgate.h - TGate: a gate that opens and closes. ANSI C89.
   From TGate.h / TGate.cpp. */

#ifndef TGATE_H
#define TGATE_H

#include "tcollcmp.h"

struct TGate
{
	TCOLLISIONCOMPONENT_FIELDS
	int SoundIndex4;
	int SoundIndex3;
};

extern const component_vtbl TGate_vtbl;
TGate *TGate_new(TPinballTable *table, int groupIndex);
void TGate_init(TGate *self, TPinballTable *table, int groupIndex);
int TGate_Message(TPinballComponent *self, int code, float value);

#endif
