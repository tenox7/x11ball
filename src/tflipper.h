/* tflipper.h - TFlipper: a flipper. ANSI C89. From TFlipper.h / TFlipper.cpp. */

#ifndef TFLIPPER_H
#define TFLIPPER_H

#include "tcollcmp.h"

struct TFlipper
{
	TCOLLISIONCOMPONENT_FIELDS
	int BmpIndex;
	TFlipperEdge *FlipperEdge;
};

extern const component_vtbl TFlipper_vtbl;
TFlipper *TFlipper_new(TPinballTable *table, int groupIndex);
void TFlipper_init(TFlipper *self, TPinballTable *table, int groupIndex);
void TFlipper_destroy(TPinballComponent *self);
int TFlipper_Message(TPinballComponent *self, int code, float value);
void TFlipper_port_draw(TPinballComponent *self);
void TFlipper_Collision(TCollisionComponent *self, TBall *ball, vector2 *nextPosition, vector2 *direction,
                        float distance, TEdgeSegment *edge);
void TFlipper_UpdateSprite(TFlipper *self);
int TFlipper_GetFlipperStepAngle(const TFlipper *self, float dt, float *dst);
void TFlipper_FlipperCollision(TFlipper *self, float deltaAngle);

#endif
