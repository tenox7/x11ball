/* tedgeseg.c - TEdgeSegment, the base of the collision edges. Converted from TEdgeSegment.cpp of SpaceCadetPinball. */

#include "tedgeseg.h"

#include "tcircle.h"
#include "tcollcmp.h"
#include "tline.h"

void TEdgeSegment_init(TEdgeSegment *self, TCollisionComponent *collComp, char *activeFlag,
                       unsigned int collisionGroup)
{
	self->vt = NULL;
	self->WallValue = NULL;
	self->CollisionComponent = collComp;
	self->ActiveFlagPtr = activeFlag;
	self->CollisionGroup = collisionGroup;
	self->ProcessedFlag = 0;
}

/* virtual ~TEdgeSegment() = default */
void TEdgeSegment_destroy(TEdgeSegment *self)
{
	(void)self;
}

void TEdgeSegment_port_draw(TEdgeSegment *self)
{
	(void)self;
}

void edge_free(TEdgeSegment *edge)
{
	if (!edge)
		return;
	edge->vt->destroy(edge);
	free(edge);
}

TEdgeSegment *TEdgeSegment_install_wall(float *floatArr, TCollisionComponent *collComp, char *activeFlagPtr,
                                        unsigned int collisionGroup, float offset, size_t wallValue)
{
	vector2 center = {0.0f, 0.0f}, start = {0.0f, 0.0f}, end = {0.0f, 0.0f}, prevCenter = {0.0f, 0.0f};
	vector3 vec1 = {0.0f, 0.0f, 0.0f}, vec2 = {0.0f, 0.0f, 0.0f}, dstVec = {0.0f, 0.0f, 0.0f};
	TEdgeSegment *edge = NULL;
	int wallType;

	wallType = (int)(FFLOOR(*floatArr) - 1.0f);
	switch (wallType)
	{
	case wall_type_Circle:
		{
			float radius;
			TCircle *circle;
			center.X = floatArr[1];
			center.Y = floatArr[2];
			radius = offset + floatArr[3];
			circle = TCircle_new(collComp, activeFlagPtr, collisionGroup, &center, radius);
			circle->WallValue = (void *)wallValue;
			EDGE_PLACE_IN_GRID(circle, &collComp->AABB);
			ptrvec_push(&collComp->EdgeList, circle);
			edge = (TEdgeSegment *)circle;
			break;
		}
	case wall_type_Line:
		{
			TLine *line;
			start.X = floatArr[1];
			start.Y = floatArr[2];
			end.X = floatArr[3];
			end.Y = floatArr[4];
			line = TLine_new_v(collComp, activeFlagPtr, collisionGroup, &start, &end);
			line->WallValue = (void *)wallValue;
			TLine_Offset(line, offset);
			EDGE_PLACE_IN_GRID(line, &collComp->AABB);
			ptrvec_push(&collComp->EdgeList, line);
			edge = (TEdgeSegment *)line;
			break;
		}
	default:
		{
			int wallTypeI = wallType;
			float *floatArrPtr = floatArr + 1;
			int index;
			prevCenter.X = floatArr[2 * wallTypeI - 1];
			prevCenter.Y = floatArr[2 * wallTypeI];

			for (index = 0; index < wallTypeI; index++, floatArrPtr += 2)
			{
				float centerX2, centerY2;
				float centerX1, centerY1;
				TLine *line;
				if (index >= wallTypeI - 1)
				{
					centerX2 = floatArr[1];
					centerY2 = floatArr[2];
				}
				else
				{
					centerX2 = floatArrPtr[2];
					centerY2 = floatArrPtr[3];
				}
				centerX1 = floatArrPtr[0];
				centerY1 = floatArrPtr[1];

				center.X = centerX1;
				center.Y = centerY1;
				if (offset != 0.0f)
				{
					vec1.X = centerX1 - prevCenter.X;
					vec1.Y = center.Y - prevCenter.Y;
					vec2.X = centerX2 - centerX1;
					vec2.Y = centerY2 - center.Y;
					maths_cross_v3(&vec1, &vec2, &dstVec);
					if ((dstVec.Z > 0.0f && offset > 0.0f) ||
						(dstVec.Z < 0.0f && offset < 0.0f))
					{
						float radius = offset * 1.001f;
						TCircle *circle = TCircle_new(collComp, activeFlagPtr, collisionGroup, &center, radius);
						circle->WallValue = (void *)wallValue;
						EDGE_PLACE_IN_GRID(circle, &collComp->AABB);
						ptrvec_push(&collComp->EdgeList, circle);
					}
				}

				start.X = floatArrPtr[0];
				start.Y = floatArrPtr[1];
				end.X = floatArrPtr[2];
				end.Y = floatArrPtr[3];
				line = TLine_new_v(collComp, activeFlagPtr, collisionGroup, &start, &end);
				line->WallValue = (void *)wallValue;
				TLine_Offset(line, offset);
				EDGE_PLACE_IN_GRID(line, &collComp->AABB);
				ptrvec_push(&collComp->EdgeList, line);

				edge = (TEdgeSegment *)line;
				prevCenter = center;
			}
		}
	}

	return edge;
}
