/* tedgemgr.c - TEdgeManager: the collision grid of the table. Converted from TEdgeManager.cpp of SpaceCadetPinball. */

#include "tedgemgr.h"

#include <assert.h>

#include "maths.h"
#include "tball.h"
#include "tedgebox.h"
#include "tedgeseg.h"
#include "ttbllay.h"

TEdgeManager *TEdgeManager_new(float xMin, float yMin, float width, float height)
{
	TEdgeManager *self = (TEdgeManager *)xcalloc(sizeof(TEdgeManager));
	TEdgeManager_init(self, xMin, yMin, width, height);
	return self;
}

void TEdgeManager_init(TEdgeManager *self, float xMin, float yMin, float width, float height)
{
	int i;
	for (i = 0; i < 1000; i++)
		self->EdgeArray[i] = NULL; /* TEdgeSegment* EdgeArray[1000]{} */

	self->Width = width;
	self->Height = height;
	self->MinX = xMin;
	self->MinY = yMin;
	self->MaxX = self->MinX + width;
	self->MaxY = self->MinY + height;
	self->MaxBoxX = 10;
	self->MaxBoxY = 15;
	self->AdvanceX = width / (float)self->MaxBoxX;
	self->AdvanceY = height / (float)self->MaxBoxY;
	self->BoxArray = (TEdgeBox *)xcalloc(sizeof(TEdgeBox) * self->MaxBoxX * self->MaxBoxY);
}

void TEdgeManager_destroy(TEdgeManager *self)
{
	int i;
	for (i = 0; i < self->MaxBoxX * self->MaxBoxY; i++)
	{
		ptrvec_free(&self->BoxArray[i].EdgeList);
		ptrvec_free(&self->BoxArray[i].FieldList);
	}
	free(self->BoxArray);
}

void TEdgeManager_delete(TEdgeManager *self)
{
	if (!self)
		return;
	TEdgeManager_destroy(self);
	free(self);
}

int TEdgeManager_box_x(TEdgeManager *self, float x)
{
	return max_i(0, min_i((int)FFLOOR((x - self->MinX) / self->AdvanceX), self->MaxBoxX - 1));
}

int TEdgeManager_box_y(TEdgeManager *self, float y)
{
	return max_i(0, min_i((int)FFLOOR((y - self->MinY) / self->AdvanceY), self->MaxBoxY - 1));
}

int TEdgeManager_increment_box_x(TEdgeManager *self, int x)
{
	return min_i(x + 1, self->MaxBoxX - 1);
}

int TEdgeManager_increment_box_y(TEdgeManager *self, int y)
{
	return min_i(y + 1, self->MaxBoxY - 1);
}

void TEdgeManager_add_edge_to_box(TEdgeManager *self, int x, int y, TEdgeSegment *edge)
{
	ptrvec *list;
	/* "Box coordinates out of range" */
	assert((unsigned)x < (unsigned)self->MaxBoxX && (unsigned)y < (unsigned)self->MaxBoxY);

	list = &self->BoxArray[x + y * self->MaxBoxX].EdgeList;
	assert(ptrvec_find(list, edge) < 0); /* "Duplicate inserted into box" */
	ptrvec_push(list, edge);
}

void TEdgeManager_add_field_to_box(TEdgeManager *self, int x, int y, field_effect_type *field)
{
	ptrvec *list;
	/* "Box coordinates out of range" */
	assert((unsigned)x < (unsigned)self->MaxBoxX && (unsigned)y < (unsigned)self->MaxBoxY);

	list = &self->BoxArray[x + y * self->MaxBoxX].FieldList;
	assert(ptrvec_find(list, field) < 0); /* "Duplicate inserted into box" */
	ptrvec_push(list, field);
}

int TEdgeManager_TestGridBox(TEdgeManager *self, int x, int y, float *distPtr, TEdgeSegment **edgeDst,
                             ray_type *ray, TBall *ball, int edgeIndex)
{
	if (x >= 0 && x < self->MaxBoxX && y >= 0 && y < self->MaxBoxY)
	{
		TEdgeBox *edgeBox = &self->BoxArray[x + y * self->MaxBoxX];
		TEdgeSegment **edgePtr = &self->EdgeArray[edgeIndex];
		int it;
		for (it = edgeBox->EdgeList.count - 1; it >= 0; --it)
		{
			TEdgeSegment *edge = (TEdgeSegment *)edgeBox->EdgeList.items[it];
			if (!edge->ProcessedFlag && *edge->ActiveFlagPtr && (edge->CollisionGroup & ray->CollisionMask) != 0)
			{
				if (!TBall_already_hit(ball, edge))
				{
					float dist;
					++edgeIndex;
					*edgePtr = edge;
					++edgePtr;
					edge->ProcessedFlag = 1;
					dist = EDGE_FIND_COLLISION_DISTANCE(edge, ray);
					if (dist < *distPtr)
					{
						*distPtr = dist;
						*edgeDst = edge;
					}
				}
			}
		}
	}
	return edgeIndex;
}

void TEdgeManager_FieldEffects(TEdgeManager *self, TBall *ball, vector2 *dstVec)
{
	vector2 vec = {0.0f, 0.0f};
	TEdgeBox *edgeBox = &self->BoxArray[TEdgeManager_box_x(self, ball->Position.X) +
		TEdgeManager_box_y(self, ball->Position.Y) * self->MaxBoxX];
	int it;

	for (it = edgeBox->FieldList.count - 1; it >= 0; --it)
	{
		field_effect_type *field = (field_effect_type *)edgeBox->FieldList.items[it];
		if (*field->ActiveFlag && (ball->CollisionMask & field->CollisionGroup))
		{
			if (COMP_FIELD_EFFECT(field->CollisionComp, ball, &vec))
			{
				maths_vector_add(dstVec, &vec);
			}
		}
	}
}

float TEdgeManager_FindCollDistance(TEdgeManager *self, ray_type *ray, TBall *ball, TEdgeSegment **edge)
{
	float distance = 1000000000.0f;
	int edgeIndex = 0;
	float x0, y0, x1, y1;
	int xBox0, yBox0, xBox1, yBox1;
	int dirX, dirY;
	TEdgeSegment **edgePtr;

	x0 = ray->Origin.X;
	y0 = ray->Origin.Y;
	x1 = ray->Direction.X * ray->MaxDistance + ray->Origin.X;
	y1 = ray->Direction.Y * ray->MaxDistance + ray->Origin.Y;

	xBox0 = TEdgeManager_box_x(self, x0);
	yBox0 = TEdgeManager_box_y(self, y0);
	xBox1 = TEdgeManager_box_x(self, x1);
	yBox1 = TEdgeManager_box_y(self, y1);

	dirX = x0 >= x1 ? -1 : 1;
	dirY = y0 >= y1 ? -1 : 1;

	if (yBox0 == yBox1)
	{
		int indexX;
		if (dirX == 1)
		{
			for (indexX = xBox0; indexX <= xBox1; indexX++)
			{
				edgeIndex = TEdgeManager_TestGridBox(self, indexX, yBox0, &distance, edge, ray, ball, edgeIndex);
			}
		}
		else
		{
			for (indexX = xBox0; indexX >= xBox1; indexX--)
			{
				edgeIndex = TEdgeManager_TestGridBox(self, indexX, yBox0, &distance, edge, ray, ball, edgeIndex);
			}
		}
	}
	else if (xBox0 == xBox1)
	{
		int indexY;
		if (dirY == 1)
		{
			for (indexY = yBox0; indexY <= yBox1; indexY++)
			{
				edgeIndex = TEdgeManager_TestGridBox(self, xBox0, indexY, &distance, edge, ray, ball, edgeIndex);
			}
		}
		else
		{
			for (indexY = yBox0; indexY >= yBox1; indexY--)
			{
				edgeIndex = TEdgeManager_TestGridBox(self, xBox0, indexY, &distance, edge, ray, ball, edgeIndex);
			}
		}
	}
	else
	{
		float dyDx, precomp;
		int xBias, yBias;
		int indexX, indexY;

		edgeIndex = TEdgeManager_TestGridBox(self, xBox0, yBox0, &distance, edge, ray, ball, 0);

		/* Bresenham line formula: y = dYdX * (x - x0) + y0; dYdX = (y0 - y1) / (x0 - x1) */
		dyDx = (y0 - y1) / (x0 - x1);
		/* Precompute constant part: dYdX * (-x0) + y0 */
		precomp = -x0 * dyDx + y0;
		/* X and Y indexes are offset by one when going forwards, not sure why */
		xBias = dirX == 1 ? 1 : 0;
		yBias = dirY == 1 ? 1 : 0;

		for (indexX = xBox0, indexY = yBox0; indexX != xBox1 || indexY != yBox1;)
		{
			/* Calculate y from indexY and from line formula */
			float yDiscrete = (indexY + yBias) * self->AdvanceY + self->MinY;
			float ylinear = ((indexX + xBias) * self->AdvanceX + self->MinX) * dyDx + precomp;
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
			edgeIndex = TEdgeManager_TestGridBox(self, indexX, indexY, &distance, edge, ray, ball, edgeIndex);
		}
	}


	for (edgePtr = self->EdgeArray; edgeIndex > 0; --edgeIndex, ++edgePtr)
	{
		(*edgePtr)->ProcessedFlag = 0;
	}

	return distance;
}

vector2 TEdgeManager_NormalizeBox(const TEdgeManager *self, vector2 pt)
{
	float x, y;
	vector2 res;

	/* Standard PB Box ranges: X [-8, 8]; Y [-14, 15]; Top right corner: (-8, -14)
	   Bring them to: X [0, 16]; Y [0, 29]; Top right corner: (0, 0) */
	x = clamp_f(pt.X, self->MinX, self->MaxX) + FFABS(self->MinX);
	y = clamp_f(pt.Y, self->MinY, self->MaxY) + FFABS(self->MinY);

	/* Normalize and invert to: X [0, 1]; Y [0, 1]; Top right corner: (1, 1) */
	x /= self->Width; y /= self->Height;
	res.X = 1 - x;
	res.Y = 1 - y;
	return res;
}

vector2 TEdgeManager_DeNormalizeBox(const TEdgeManager *self, vector2 pt)
{
	vector2 res;
	/* Undo normalization by applying steps in reverse */
	float x = (1 - pt.X) * self->Width - FFABS(self->MinX);
	float y = (1 - pt.Y) * self->Height - FFABS(self->MinY);
	res.X = x;
	res.Y = y;
	return res;
}
