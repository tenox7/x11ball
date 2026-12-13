/* tpoptgt.h - TPopupTarget: a target that drops and pops up again.
   ANSI C89. From TPopupTarget.h / TPopupTarget.cpp. */

#ifndef TPOPTGT_H
#define TPOPTGT_H

#include "tcollcmp.h"

struct TPopupTarget
{
	TCOLLISIONCOMPONENT_FIELDS
	int Timer;
	float TimerTime;
	int PlayerMessagefieldBackup[4];
};

extern const component_vtbl TPopupTarget_vtbl;
TPopupTarget *TPopupTarget_new(TPinballTable *table, int groupIndex);
void TPopupTarget_init(TPopupTarget *self, TPinballTable *table, int groupIndex);
int TPopupTarget_Message(TPinballComponent *self, int code, float value);
void TPopupTarget_Collision(TCollisionComponent *self, TBall *ball, vector2 *nextPosition, vector2 *direction,
                            float distance, TEdgeSegment *edge);
void TPopupTarget_TimerExpired(int timerId, void *caller);

#endif
