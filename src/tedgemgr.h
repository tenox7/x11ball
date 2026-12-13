/* tedgemgr.h - TEdgeManager: the collision grid of the table. ANSI C89.
   From TEdgeManager.h / TEdgeManager.cpp. */

#ifndef TEDGEMGR_H
#define TEDGEMGR_H

#include "tcollcmp.h"
#include "tedgebox.h"

struct field_effect_type
{
	char *ActiveFlag;
	int CollisionGroup;
	TCollisionComponent *CollisionComp;
};

struct TEdgeManager
{
	float AdvanceX;
	float AdvanceY;
	int MaxBoxX;
	int MaxBoxY;
	float MinX;
	float MinY;
	float MaxX;
	float MaxY;
	float Width;
	float Height;
	TEdgeBox *BoxArray; /* new TEdgeBox[MaxBoxX * MaxBoxY] */
	TEdgeSegment *EdgeArray[1000];
};

/* Not a component: _new, _init, _destroy, _delete. */
TEdgeManager *TEdgeManager_new(float xMin, float yMin, float width, float height);
void TEdgeManager_init(TEdgeManager *self, float xMin, float yMin, float width, float height);
void TEdgeManager_destroy(TEdgeManager *self);
void TEdgeManager_delete(TEdgeManager *self); /* destroy, then free; NULL is ok */
void TEdgeManager_FieldEffects(TEdgeManager *self, TBall *ball, vector2 *dstVec);
int TEdgeManager_box_x(TEdgeManager *self, float x);
int TEdgeManager_box_y(TEdgeManager *self, float y);
int TEdgeManager_increment_box_x(TEdgeManager *self, int x);
int TEdgeManager_increment_box_y(TEdgeManager *self, int y);
void TEdgeManager_add_edge_to_box(TEdgeManager *self, int x, int y, TEdgeSegment *edge);
void TEdgeManager_add_field_to_box(TEdgeManager *self, int x, int y, field_effect_type *field);
int TEdgeManager_TestGridBox(TEdgeManager *self, int x, int y, float *distPtr, TEdgeSegment **edgeDst,
                             ray_type *ray, TBall *ball, int edgeIndex);
/* FindCollisionDistance */
float TEdgeManager_FindCollDistance(TEdgeManager *self, ray_type *ray, TBall *ball, TEdgeSegment **edge);
vector2 TEdgeManager_NormalizeBox(const TEdgeManager *self, vector2 pt);
vector2 TEdgeManager_DeNormalizeBox(const TEdgeManager *self, vector2 pt);

#endif
