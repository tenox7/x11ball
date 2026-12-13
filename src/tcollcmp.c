/* tcollcmp.c - TCollisionComponent: a component with collision edges.
   Converted from TCollisionComponent.cpp of SpaceCadetPinball. */

#include "tcollcmp.h"
#include "loader.h"
#include "maths.h"
#include "tpbtable.h"
#include "tball.h"

const component_vtbl TCollisionComponent_vtbl =
{
	KIND_TCollisionComponent,
	1,
	TCollisionComponent_destroy,
	TPinballComponent_Message,
	TCollisionComponent_port_draw,
	TPinballComponent_get_coords,
	TCollisionComponent_Collision,
	TCollisionComponent_FieldEffect,
	NULL
};

void TCollisionComponent_init(TCollisionComponent *self, TPinballTable *table, int groupIndex, int createWall)
{
	visualStruct visual;

	TPinballComponent_init((TPinballComponent *)self, table, groupIndex, 1);
	self->vt = &TCollisionComponent_vtbl;
	ptrvec_init(&self->EdgeList);

	memset(&visual, 0, sizeof(visual));

	self->ActiveFlag = 1;
	self->AABB.XMax = -10000;
	self->AABB.YMax = -10000;
	self->AABB.XMin = 10000;
	self->AABB.YMin = 10000;
	if (self->GroupName != NULL)
		self->UnusedBaseFlag = 1;
	if (groupIndex <= 0)
	{
		loader_default_vsi(&visual);
	}
	else
	{
		loader_query_visual(groupIndex, 0, &visual);
		if (createWall)
		{
			float offset = table->CollisionCompOffset;
			float *floatArr = loader_query_float_attribute(groupIndex, 0, 600);
			TEdgeSegment_install_wall(floatArr, self, &self->ActiveFlag, visual.CollisionGroup, offset, 0);
		}
	}

	self->Threshold = visual.Kicker.Threshold;
	self->Elasticity = visual.Elasticity;
	self->Smoothness = visual.Smoothness;
	self->Boost = visual.Kicker.Boost;
	self->HardHitSoundId = visual.Kicker.HardHitSoundId;
	self->SoftHitSoundId = visual.SoftHitSoundId;
	self->GroupIndex = groupIndex;
}

void TCollisionComponent_destroy(TPinballComponent *comp)
{
	TCollisionComponent *self = (TCollisionComponent *)comp;
	int i;

	for (i = 0; i < self->EdgeList.count; i++)
		edge_delete((TEdgeSegment *)self->EdgeList.items[i]);
	ptrvec_free(&self->EdgeList);

	TPinballComponent_destroy(comp);
}

void TCollisionComponent_port_draw(TPinballComponent *comp)
{
	TCollisionComponent *self = (TCollisionComponent *)comp;
	int i;

	for (i = 0; i < self->EdgeList.count; i++)
	{
		TEdgeSegment *edge = (TEdgeSegment *)self->EdgeList.items[i];
		EDGE_PORT_DRAW(edge);
	}
}

int TCollisionComponent_DefaultColl(TCollisionComponent *self, TBall *ball, vector2 *nextPosition,
                                    vector2 *direction)
{
	int collision;
	float projSpeed;

	if (self->PinballTable->TiltLockFlag)
	{
		maths_basic_collision(ball, nextPosition, direction, self->Elasticity, self->Smoothness, 1000000000.0,
		                      0.0);
		return 0;
	}

	collision = 0;
	projSpeed = maths_basic_collision(ball, nextPosition, direction, self->Elasticity, self->Smoothness,
	                                  self->Threshold, self->Boost);
	if (projSpeed > self->Threshold)
	{
		loader_play_sound(self->HardHitSoundId, (TPinballComponent *)ball, "TCollisionComponent1");
		collision = 1;
	}
	else if (projSpeed > 0.2f)
		loader_play_sound(self->SoftHitSoundId, (TPinballComponent *)ball, "TCollisionComponent2");

	return collision;
}

void TCollisionComponent_Collision(TCollisionComponent *self, TBall *ball, vector2 *nextPosition,
                                   vector2 *direction, float distance, TEdgeSegment *edge)
{
	float projSpeed;

	(void)distance;
	(void)edge;

	if (self->PinballTable->TiltLockFlag)
	{
		maths_basic_collision(ball, nextPosition, direction, self->Elasticity, self->Smoothness, 1000000000.0,
		                      0.0);
		return;
	}

	projSpeed = maths_basic_collision(
		ball,
		nextPosition,
		direction,
		self->Elasticity,
		self->Smoothness,
		self->Threshold,
		self->Boost);
	if (projSpeed > self->Threshold)
		loader_play_sound(self->HardHitSoundId, (TPinballComponent *)ball, "TCollisionComponent3");
	else if (projSpeed > 0.2f)
		loader_play_sound(self->SoftHitSoundId, (TPinballComponent *)ball, "TCollisionComponent4");
}

int TCollisionComponent_FieldEffect(TCollisionComponent *self, TBall *ball, vector2 *vecDst)
{
	(void)self;
	(void)ball;
	(void)vecDst;
	return 0;
}
