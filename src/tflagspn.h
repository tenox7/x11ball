/* tflagspn.h - TFlagSpinner: a spinning flag. ANSI C89.
   From TFlagSpinner.h / TFlagSpinner.cpp. */

#ifndef TFLAGSPN_H
#define TFLAGSPN_H

#include "tcollcmp.h"

struct TFlagSpinner
{
	TCOLLISIONCOMPONENT_FIELDS
	float Speed;
	float MaxSpeed;
	float MinSpeed;
	float SpeedDecrement;
	int SpinDirection;
	int BmpIndex;
	int Timer;
	TEdgeSegment *PrevCollider;
};

extern const component_vtbl TFlagSpinner_vtbl;
TFlagSpinner *TFlagSpinner_new(TPinballTable *table, int groupIndex);
void TFlagSpinner_init(TFlagSpinner *self, TPinballTable *table, int groupIndex);
int TFlagSpinner_Message(TPinballComponent *self, int code, float value);
void TFlagSpinner_Collision(TCollisionComponent *self, TBall *ball, vector2 *nextPosition, vector2 *direction,
                            float distance, TEdgeSegment *edge);
void TFlagSpinner_NextFrame(TFlagSpinner *self);
void TFlagSpinner_SpinTimer(int timerId, void *caller);

#endif
