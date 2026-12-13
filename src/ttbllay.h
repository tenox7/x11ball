/* ttbllay.h - TTableLayer: the table surface, its gravity and its walls.
   ANSI C89. From TTableLayer.h / TTableLayer.cpp. */

#ifndef TTBLLAY_H
#define TTBLLAY_H

#include "tcollcmp.h"
#include "tedgemgr.h"

struct TTableLayer
{
	TCOLLISIONCOMPONENT_FIELDS
	gdrv_bitmap8 *VisBmp;
	float XMin;
	float YMin;
	float XMax;
	float YMax;
	float GraityDirX;
	float GraityDirY;
	float GraityMult;
	field_effect_type Field;
};

/* static TTableLayer::edge_manager */
extern TEdgeManager *TTableLayer_edge_manager;

extern const component_vtbl TTableLayer_vtbl;
TTableLayer *TTableLayer_new(TPinballTable *table);
void TTableLayer_init(TTableLayer *self, TPinballTable *table);
/* Slot functions */
void TTableLayer_destroy(TPinballComponent *self);
int TTableLayer_FieldEffect(TCollisionComponent *self, TBall *ball, vector2 *vecDst);
/* Static methods */
void TTableLayer_edges_insert_square(float y0, float x0, float y1, float x1, TEdgeSegment *edge,
                                     field_effect_type *field);
void TTableLayer_edges_insert_circle(circle_type *circle, TEdgeSegment *edge, field_effect_type *field);

#endif
