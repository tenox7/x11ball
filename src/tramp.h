/* tramp.h - TRamp: a ramp. ANSI C89. From TRamp.h / TRamp.cpp. */

#ifndef TRAMP_H
#define TRAMP_H

#include "tcollcmp.h"
#include "tedgemgr.h"

/* RampPlane points into a FloatArray field of the DAT file (a host float
   array, see grpdata.h), cast to ramp_plane_type * as in C++. */
struct TRamp
{
	TCOLLISIONCOMPONENT_FIELDS
	field_effect_type Field;
	int CollisionGroup;
	int BallZOffsetFlag;
	int RampPlaneCount;
	float BallFieldMult;
	ramp_plane_type *RampPlane;
	TEdgeSegment *Line2;
	TEdgeSegment *Line3;
	TEdgeSegment *Line1;
	int Wall1CollisionGroup;
	int Wall2CollisionGroup;
	float Wall1BallOffset;
	float Wall2BallOffset;
};

extern const component_vtbl TRamp_vtbl;
TRamp *TRamp_new(TPinballTable *table, int groupIndex);
void TRamp_init(TRamp *self, TPinballTable *table, int groupIndex);
void TRamp_Collision(TCollisionComponent *self, TBall *ball, vector2 *nextPosition, vector2 *direction,
                     float distance, TEdgeSegment *edge);
int TRamp_FieldEffect(TCollisionComponent *self, TBall *ball, vector2 *vecDst);
void TRamp_port_draw(TPinballComponent *self);

#endif
