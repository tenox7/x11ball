/* tline.h - TLine: a straight collision edge. ANSI C89.
   From TLine.h / TLine.cpp. */

#ifndef TLINE_H
#define TLINE_H

#include "tedgeseg.h"

struct TLine
{
	TEDGESEGMENT_FIELDS
	line_type Line;
	float X0, Y0, X1, Y1;
};

extern const edge_vtbl TLine_vtbl;
/* TLine(collCmp, activeFlag, collisionGroup, x0, y0, x1, y1) */
TLine *TLine_new(TCollisionComponent *collCmp, char *activeFlag, unsigned int collisionGroup, float x0, float y0,
                 float x1, float y1);
void TLine_init(TLine *self, TCollisionComponent *collCmp, char *activeFlag, unsigned int collisionGroup,
                float x0, float y0, float x1, float y1);
/* TLine(collCmp, activeFlag, collisionGroup, const vector2& start, const vector2& end) */
TLine *TLine_new_v(TCollisionComponent *collCmp, char *activeFlag, unsigned int collisionGroup,
                   const vector2 *start, const vector2 *end);
void TLine_init_v(TLine *self, TCollisionComponent *collCmp, char *activeFlag, unsigned int collisionGroup,
                  const vector2 *start, const vector2 *end);
void TLine_Offset(TLine *self, float offset);
/* Slot functions (destroy and port_draw: the TEdgeSegment ones) */
float TLine_FindCollisionDistance(TEdgeSegment *self, const ray_type *ray);
void TLine_EdgeCollision(TEdgeSegment *self, TBall *ball, float distance);
void TLine_place_in_grid(TEdgeSegment *self, RectF *aabb);

#endif
