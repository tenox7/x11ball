/* tline.c - TLine: a straight collision edge. Converted from TLine.cpp of SpaceCadetPinball. */

#include "tline.h"

#include "ttbllay.h"

const edge_vtbl TLine_vtbl =
{
	KIND_TLine,
	TEdgeSegment_destroy,
	TLine_EdgeCollision,
	TEdgeSegment_port_draw,
	TLine_place_in_grid,
	TLine_FindCollisionDistance
};

TLine *TLine_new(TCollisionComponent *collCmp, char *activeFlag, unsigned int collisionGroup, float x0, float y0,
                 float x1, float y1)
{
	TLine *self = (TLine *)xcalloc(sizeof(TLine));
	TLine_init(self, collCmp, activeFlag, collisionGroup, x0, y0, x1, y1);
	return self;
}

void TLine_init(TLine *self, TCollisionComponent *collCmp, char *activeFlag, unsigned int collisionGroup,
                float x0, float y0, float x1, float y1)
{
	TEdgeSegment_init((TEdgeSegment *)self, collCmp, activeFlag, collisionGroup);
	self->vt = &TLine_vtbl;
	memset(&self->Line, 0, sizeof self->Line); /* line_type Line{} */

	self->X0 = x0;
	self->Y0 = y0;
	self->X1 = x1;
	self->Y1 = y1;
	maths_line_init(&self->Line, x0, y0, x1, y1);
}

TLine *TLine_new_v(TCollisionComponent *collCmp, char *activeFlag, unsigned int collisionGroup,
                   const vector2 *start, const vector2 *end)
{
	TLine *self = (TLine *)xcalloc(sizeof(TLine));
	TLine_init_v(self, collCmp, activeFlag, collisionGroup, start, end);
	return self;
}

void TLine_init_v(TLine *self, TCollisionComponent *collCmp, char *activeFlag, unsigned int collisionGroup,
                  const vector2 *start, const vector2 *end)
{
	TEdgeSegment_init((TEdgeSegment *)self, collCmp, activeFlag, collisionGroup);
	self->vt = &TLine_vtbl;
	memset(&self->Line, 0, sizeof self->Line); /* line_type Line{} */

	self->X0 = start->X;
	self->Y0 = start->Y;
	self->X1 = end->X;
	self->Y1 = end->Y;
	maths_line_init(&self->Line, self->X0, self->Y0, self->X1, self->Y1);
}

void TLine_Offset(TLine *self, float offset)
{
	float offX = offset * self->Line.PerpendicularC.X;
	float offY = offset * self->Line.PerpendicularC.Y;

	self->X0 += offX;
	self->Y0 += offY;
	self->X1 += offX;
	self->Y1 += offY;
	maths_line_init(&self->Line, self->X0, self->Y0, self->X1, self->Y1);
}

float TLine_FindCollisionDistance(TEdgeSegment *self, const ray_type *ray)
{
	TLine *line = (TLine *)self;
	return maths_ray_intersect_line(ray, &line->Line);
}

void TLine_EdgeCollision(TEdgeSegment *self, TBall *ball, float distance)
{
	TLine *line = (TLine *)self;
	COMP_COLLISION(
		line->CollisionComponent,
		ball,
		&line->Line.RayIntersect,
		&line->Line.PerpendicularC,
		distance,
		self);
}

void TLine_place_in_grid(TEdgeSegment *self, RectF *aabb)
{
	TLine *line = (TLine *)self;
	TEdgeManager *edgeMan;
	int xBox0, yBox0, xBox1, yBox1;
	int dirX, dirY;

	if (aabb)
	{
		RectF box;
		box.XMax = max_f(line->X0, line->X1);
		box.YMax = max_f(line->Y0, line->Y1);
		box.XMin = min_f(line->X0, line->X1);
		box.YMin = min_f(line->Y0, line->Y1);
		RectF_Merge(aabb, box);
	}

	edgeMan = TTableLayer_edge_manager;
	xBox0 = TEdgeManager_box_x(edgeMan, line->X0);
	yBox0 = TEdgeManager_box_y(edgeMan, line->Y0);
	xBox1 = TEdgeManager_box_x(edgeMan, line->X1);
	yBox1 = TEdgeManager_box_y(edgeMan, line->Y1);

	dirX = line->X0 >= line->X1 ? -1 : 1;
	dirY = line->Y0 >= line->Y1 ? -1 : 1;

	if (yBox0 == yBox1)
	{
		if (dirX == 1)
		{
			while (xBox0 <= xBox1)
				TEdgeManager_add_edge_to_box(edgeMan, xBox0++, yBox0, self);
		}
		else
		{
			while (xBox0 >= xBox1)
				TEdgeManager_add_edge_to_box(edgeMan, xBox0--, yBox0, self);
		}
	}
	else if (xBox0 == xBox1)
	{
		if (dirY == 1)
		{
			while (yBox0 <= yBox1)
				TEdgeManager_add_edge_to_box(edgeMan, xBox0, yBox0++, self);
		}
		else
		{
			while (yBox0 >= yBox1)
				TEdgeManager_add_edge_to_box(edgeMan, xBox0, yBox0--, self);
		}
	}
	else
	{
		float dyDx, precomp;
		int xBias, yBias;
		int indexX, indexY;

		TEdgeManager_add_edge_to_box(edgeMan, xBox0, yBox0, self);

		/* Bresenham line formula: y = dYdX * (x - x0) + y0; dYdX = (y0 - y1) / (x0 - x1) */
		dyDx = (line->Y0 - line->Y1) / (line->X0 - line->X1);
		/* Precompute constant part: dYdX * (-x0) + y0 */
		precomp = -line->X0 * dyDx + line->Y0;
		/* X and Y indexes are offset by one when going forwards, not sure why */
		xBias = dirX == 1 ? 1 : 0;
		yBias = dirY == 1 ? 1 : 0;

		for (indexX = xBox0, indexY = yBox0; indexX != xBox1 || indexY != yBox1;)
		{
			/* Calculate y from indexY and from line formula */
			float yDiscrete = (indexY + yBias) * edgeMan->AdvanceY + edgeMan->MinY;
			float ylinear = ((indexX + xBias) * edgeMan->AdvanceX + edgeMan->MinX) * dyDx + precomp;
			if (dirY == 1 ? ylinear >= yDiscrete : ylinear <= yDiscrete)
			{
				/* Advance indexY when discrete value is ahead/behind
				   Advance indexX when discrete value matches linear value */
				indexY += dirY;
				if (ylinear == yDiscrete)
					indexX += dirX;
			}
			else
			{
				/* Advance indexX otherwise */
				indexX += dirX;
			}
			TEdgeManager_add_edge_to_box(edgeMan, indexX, indexY, self);
		}
	}
}
