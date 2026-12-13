/* ttbllay.c - TTableLayer: the table surface, its gravity and its walls. Converted from TTableLayer.cpp of SpaceCadetPinball. */

#include "ttbllay.h"
#include "fullscrn.h"
#include "loader.h"
#include "pb.h"
#include "proj.h"
#include "render.h"
#include "tball.h"
#include "tline.h"
#include "tpbtable.h"

TEdgeManager *TTableLayer_edge_manager;

const component_vtbl TTableLayer_vtbl =
{
	KIND_TTableLayer,
	1,
	TTableLayer_destroy,
	TPinballComponent_Message,
	TCollisionComponent_port_draw,
	TPinballComponent_get_coords,
	TCollisionComponent_Collision,
	TTableLayer_FieldEffect,
	NULL
};

TTableLayer *TTableLayer_new(TPinballTable *table)
{
	TTableLayer *self = (TTableLayer *)xcalloc(sizeof(TTableLayer));
	TTableLayer_init(self, table);
	return self;
}

void TTableLayer_init(TTableLayer *self, TPinballTable *table)
{
	visualStruct visual;
	rectangle_type rect;
	int groupIndex;
	SpriteData spriteData;
	float *projCenter;
	gdrv_bitmap8 *bmp;
	float *tableAngleArr;
	vector2 *edgePoints;
	float height;
	float width;
	int i;

	TCollisionComponent_init((TCollisionComponent *)self, table, -1, 0);
	self->vt = &TTableLayer_vtbl;

	/* Field{}: zero from xcalloc. */
	memset(&visual, 0, sizeof(visual));
	memset(&rect, 0, sizeof(rect));

	groupIndex = loader_query_handle("table");
	loader_query_visual(groupIndex, 0, &visual);
	spriteData = visual.Bitmap;

	/*Full tilt: proj center first value is offset by resolution*/
	projCenter = loader_query_float_attribute(groupIndex, 0, 700 + fullscrn_GetResolution());
	proj_recenter(projCenter[0], projCenter[1]);
	render_set_background_zmap(spriteData.ZMap, 0, 0);

	bmp = spriteData.Bmp;
	self->VisBmp = bmp;
	rect.XPosition = 0;
	rect.YPosition = 0;
	rect.Width = bmp->Width;
	rect.Height = bmp->Height;
	render_sprite_new(VisualTypes_Background, bmp, spriteData.ZMap, 0, 0, &rect);

	self->PinballTable->SoundIndex1 = visual.SoundIndex4;
	self->PinballTable->SoundIndex2 = visual.SoundIndex3;
	self->PinballTable->SoundIndex3 = visual.Kicker.HardHitSoundId;

	tableAngleArr = loader_query_float_attribute(groupIndex, 0, 305);
	if (tableAngleArr)
	{
		self->PinballTable->GravityDirVectMult = tableAngleArr[0];
		self->PinballTable->GravityAngleX = tableAngleArr[1];
		self->PinballTable->GravityAnglY = tableAngleArr[2];
	}
	else
	{
		self->PinballTable->GravityDirVectMult = 25.0f;
		self->PinballTable->GravityAngleX = 0.5f;
		self->PinballTable->GravityAnglY = 1.570796f;
	}

	self->GraityDirX = FCOS(self->PinballTable->GravityAnglY) * FSIN(self->PinballTable->GravityAngleX) *
		self->PinballTable->GravityDirVectMult;
	self->GraityDirY = FSIN(self->PinballTable->GravityAnglY) * FSIN(self->PinballTable->GravityAngleX) *
		self->PinballTable->GravityDirVectMult;

	/*Full tilt hack - GraityMult should be 0.2*/
	if (!pb_FullTiltMode && !pb_FullTiltDemoMode)
	{
		float *angleMultArr = loader_query_float_attribute(groupIndex, 0, 701);
		self->GraityMult = *angleMultArr;
	}
	else
		self->GraityMult = 0.2f;

	table->XOffset = bmp->XPosition;
	table->YOffset = bmp->YPosition;
	table->Width = bmp->Width;
	table->Height = bmp->Height;
	self->Threshold = visual.Kicker.Threshold;
	self->Boost = 15.0f;

	edgePoints = (vector2 *)visual.FloatArr;
	self->XMin = min_f(edgePoints[0].X, min_f(edgePoints[1].X, edgePoints[2].X));
	self->YMin = min_f(edgePoints[0].Y, min_f(edgePoints[1].Y, edgePoints[2].Y));
	self->XMax = max_f(edgePoints[0].X, max_f(edgePoints[1].X, edgePoints[2].X));
	self->YMax = max_f(edgePoints[0].Y, max_f(edgePoints[1].Y, edgePoints[2].Y));

	height = self->YMax - self->YMin;
	width = self->XMax - self->XMin;
	TTableLayer_edge_manager = TEdgeManager_new(self->XMin, self->YMin, width, height);

	for (i = 0; i < visual.FloatArrCount; i++)
	{
		TLine *line = TLine_new((TCollisionComponent *)self,
		                        &self->ActiveFlag,
		                        visual.CollisionGroup,
		                        edgePoints[i + 1].X,
		                        edgePoints[i + 1].Y,
		                        edgePoints[i].X,
		                        edgePoints[i].Y);
		EDGE_PLACE_IN_GRID(line, &self->AABB);
		ptrvec_push(&self->EdgeList, line);
	}

	self->Field.CollisionGroup = -1;
	self->Field.ActiveFlag = &self->ActiveFlag;
	self->Field.CollisionComp = (TCollisionComponent *)self;
	TTableLayer_edges_insert_square(self->YMin, self->XMin, self->YMax, self->XMax, NULL,
	                                &self->Field);
}

void TTableLayer_destroy(TPinballComponent *comp)
{
	/* As in C++, edge_manager is not set to NULL after the delete. */
	if (TTableLayer_edge_manager)
		TEdgeManager_delete(TTableLayer_edge_manager);
	TCollisionComponent_destroy(comp);
}

int TTableLayer_FieldEffect(TCollisionComponent *comp, TBall *ball, vector2 *vecDst)
{
	TTableLayer *self = (TTableLayer *)comp;

	vecDst->X = self->GraityDirX - (0.5f - rand_float() + ball->Direction.X) *
		ball->Speed * self->GraityMult;
	vecDst->Y = self->GraityDirY - ball->Direction.Y * ball->Speed * self->GraityMult;
	return 1;
}

void TTableLayer_edges_insert_square(float y0, float x0, float y1, float x1, TEdgeSegment *edge,
                                     field_effect_type *field)
{
	TEdgeManager *edge_manager = TTableLayer_edge_manager;
	float widthM = (float)(int)(edge_manager->AdvanceX * 0.001f); /* Sic */
	float heightM = (float)(int)(edge_manager->AdvanceY * 0.001f);
	float xMin = x0 - widthM;
	float xMax = x1 + widthM;
	float yMin = y0 - heightM;
	float yMax = y1 + heightM;

	int xMinBox = TEdgeManager_box_x(edge_manager, xMin);
	int yMinBox = TEdgeManager_box_y(edge_manager, yMin);
	int xMaxBox = TEdgeManager_box_x(edge_manager, xMax);
	int yMaxBox = TEdgeManager_box_y(edge_manager, yMax);

	float boxX = (float)xMinBox * edge_manager->AdvanceX + edge_manager->MinX;
	int indexX;
	for (indexX = xMinBox; indexX <= xMaxBox; ++indexX)
	{
		float boxY = (float)yMinBox * edge_manager->AdvanceY + edge_manager->MinY;
		int indexY;
		for (indexY = yMinBox; indexY <= yMaxBox; ++indexY)
		{
			if (xMax >= boxX && xMin <= boxX + edge_manager->AdvanceX &&
				yMax >= boxY && yMin <= boxY + edge_manager->AdvanceY)
			{
				if (edge)
				{
					TEdgeManager_add_edge_to_box(edge_manager, indexX, indexY, edge);
				}
				if (field)
				{
					TEdgeManager_add_field_to_box(edge_manager, indexX, indexY, field);
				}
			}
			boxY += edge_manager->AdvanceY;
		}
		boxX += edge_manager->AdvanceX;
	}
}

void TTableLayer_edges_insert_circle(circle_type *circle, TEdgeSegment *edge, field_effect_type *field)
{
	TEdgeManager *edge_manager = TTableLayer_edge_manager;
	ray_type ray;
	vector2 vec1;
	float radiusM;
	float radiusMSq;
	float xMin, yMin, xMax, yMax;
	int xMinBox, yMinBox, xMaxBox, yMaxBox;
	int dirX, dirY;
	int indexX;

	memset(&ray, 0, sizeof(ray));
	memset(&vec1, 0, sizeof(vec1));

	radiusM = FSQRT(circle->RadiusSq) + edge_manager->AdvanceX * 0.001f;
	radiusMSq = radiusM * radiusM;

	xMin = circle->Center.X - radiusM;
	yMin = circle->Center.Y - radiusM;
	xMax = radiusM + circle->Center.X;
	yMax = radiusM + circle->Center.Y;

	xMinBox = TEdgeManager_box_x(edge_manager, xMin);
	yMinBox = TEdgeManager_box_y(edge_manager, yMin);
	xMaxBox = TEdgeManager_box_x(edge_manager, xMax);
	yMaxBox = TEdgeManager_box_y(edge_manager, yMax);

	dirX = xMinBox - 1 <= 0 ? 0 : xMinBox - 1;
	dirY = yMinBox - 1 <= 0 ? 0 : yMinBox - 1;

	xMaxBox = TEdgeManager_increment_box_x(edge_manager, xMaxBox);
	yMaxBox = TEdgeManager_increment_box_y(edge_manager, yMaxBox);

	vec1.X = (float)dirX * edge_manager->AdvanceX + edge_manager->MinX;
	for (indexX = dirX; indexX <= xMaxBox; ++indexX)
	{
		int indexY;
		vec1.Y = (float)dirY * edge_manager->AdvanceY + edge_manager->MinY;
		for (indexY = dirY; indexY <= yMaxBox; ++indexY)
		{
			float vec1XAdv = vec1.X + edge_manager->AdvanceX;
			float vec1YAdv = vec1.Y + edge_manager->AdvanceY;
			if (xMax >= vec1.X && xMin <= vec1XAdv &&
				yMax >= vec1.Y && yMin <= vec1YAdv)
			{
				int collision = 1;
				do
				{
					vector2 vec2;

					if (circle->Center.X <= vec1XAdv && circle->Center.X >= vec1.X &&
						circle->Center.Y <= vec1YAdv && circle->Center.Y >= vec1.Y)
						break;

					vec2 = vec1;
					if (maths_Distance_Squared(&vec1, &circle->Center) <= radiusMSq)
						break;

					vec2.X = vec2.X + edge_manager->AdvanceX;
					if (maths_Distance_Squared(&vec2, &circle->Center) <= radiusMSq)
						break;

					vec2.Y = vec2.Y + edge_manager->AdvanceY;
					if (maths_Distance_Squared(&vec2, &circle->Center) <= radiusMSq)
						break;

					vec2.X = vec2.X - edge_manager->AdvanceX;
					if (maths_Distance_Squared(&vec2, &circle->Center) <= radiusMSq)
						break;

					ray.Origin = vec1;
					ray.Direction.X = 1.0;
					ray.Direction.Y = 0.0;
					ray.MaxDistance = edge_manager->AdvanceX;
					if (maths_ray_intersect_circle(&ray, circle) < 1000000000.0f)
						break;

					ray.Direction.X = -1.0;
					ray.Origin.X = ray.Origin.X + edge_manager->AdvanceX;
					if (maths_ray_intersect_circle(&ray, circle) < 1000000000.0f)
						break;

					ray.Direction.X = 0.0;
					ray.Direction.Y = 1.0;
					ray.MaxDistance = edge_manager->AdvanceY;
					if (maths_ray_intersect_circle(&ray, circle) < 1000000000.0f)
						break;

					ray.Direction.Y = -1.0;
					ray.Origin.Y = ray.Origin.Y + edge_manager->AdvanceY;
					if (maths_ray_intersect_circle(&ray, circle) < 1000000000.0f)
						break;

					ray.Direction.Y = 0.0;
					ray.Direction.X = -1.0;
					ray.MaxDistance = edge_manager->AdvanceX;
					if (maths_ray_intersect_circle(&ray, circle) < 1000000000.0f)
						break;

					ray.Direction.X = 1.0;
					ray.Origin.X = ray.Origin.X - edge_manager->AdvanceX;
					if (maths_ray_intersect_circle(&ray, circle) < 1000000000.0f)
						break;

					ray.Direction.X = 0.0;
					ray.Direction.Y = -1.0;
					ray.MaxDistance = edge_manager->AdvanceY;
					if (maths_ray_intersect_circle(&ray, circle) < 1000000000.0f)
						break;

					ray.Direction.Y = 1.0;
					ray.Origin.Y = ray.Origin.Y - edge_manager->AdvanceY;
					if (maths_ray_intersect_circle(&ray, circle) < 1000000000.0f)
						break;

					collision = 0;
				}
				while (0);
				if (collision)
				{
					if (edge)
					{
						TEdgeManager_add_edge_to_box(edge_manager, indexX, indexY, edge);
					}
					if (field)
					{
						TEdgeManager_add_field_to_box(edge_manager, indexX, indexY, field);
					}
				}
			}
			vec1.Y += edge_manager->AdvanceY;
		}
		vec1.X += edge_manager->AdvanceX;
	}
}
