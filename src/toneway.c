/* toneway.c - TOneway: a wall that the ball passes in one direction only. Converted from TOneway.cpp of SpaceCadetPinball. */

#include "toneway.h"
#include "control.h"
#include "loader.h"
#include "tball.h"
#include "tline.h"
#include "tpbtable.h"

const component_vtbl TOneway_vtbl =
{
	KIND_TOneway,
	1,
	TCollisionComponent_destroy,
	TPinballComponent_Message,
	TCollisionComponent_port_draw,
	TPinballComponent_get_coords,
	TOneway_Collision,
	TCollisionComponent_FieldEffect,
	NULL
};

TOneway *TOneway_new(TPinballTable *table, int groupIndex)
{
	TOneway *self = (TOneway *)xcalloc(sizeof(TOneway));
	TOneway_init(self, table, groupIndex);
	return self;
}

void TOneway_init(TOneway *self, TPinballTable *table, int groupIndex)
{
	visualStruct visual;
	vector2 linePt1, linePt2;

	TCollisionComponent_init((TCollisionComponent *)self, table, groupIndex, 0);
	self->vt = &TOneway_vtbl;

	memset(&visual, 0, sizeof(visual));
	memset(&linePt1, 0, sizeof(linePt1));
	memset(&linePt2, 0, sizeof(linePt2));

	loader_query_visual(groupIndex, 0, &visual);
	if (visual.FloatArrCount == 2)
	{
		TLine *line;

		linePt2.X = visual.FloatArr[0];
		linePt2.Y = visual.FloatArr[1];
		linePt1.X = visual.FloatArr[2];
		linePt1.Y = visual.FloatArr[3];

		line = TLine_new_v((TCollisionComponent *)self, &self->ActiveFlag, visual.CollisionGroup, &linePt2, &linePt1);
		if (line)
		{
			TLine_Offset(line, table->CollisionCompOffset);
			EDGE_PLACE_IN_GRID(line, &self->AABB);
			ptrvec_push(&self->EdgeList, line);
		}

		line = TLine_new_v((TCollisionComponent *)self, &self->ActiveFlag, visual.CollisionGroup, &linePt1, &linePt2);
		self->Line = line;
		if (line)
		{
			TLine_Offset(line, -table->CollisionCompOffset * 0.8f);
			EDGE_PLACE_IN_GRID(self->Line, &self->AABB);
			ptrvec_push(&self->EdgeList, self->Line);
		}
	}
}

void TOneway_Collision(TCollisionComponent *comp, TBall *ball, vector2 *nextPosition, vector2 *direction,
                       float distance, TEdgeSegment *edge)
{
	TOneway *self = (TOneway *)comp;

	if (edge == (TEdgeSegment *)self->Line)
	{
		TBall_not_again(ball, edge);
		ball->Position.X = nextPosition->X;
		ball->Position.Y = nextPosition->Y;
		ball->RayMaxDistance -= distance;
		if (!self->PinballTable->TiltLockFlag)
		{
			if (self->HardHitSoundId)
				loader_play_sound(self->HardHitSoundId, (TPinballComponent *)ball, "TOneway1");
			control_handler(MC_ControlCollision, (TPinballComponent *)self);
		}
	}
	else if (self->PinballTable->TiltLockFlag)
	{
		maths_basic_collision(ball, nextPosition, direction, self->Elasticity, self->Smoothness, 1000000000.0, 0.0);
	}
	else if (maths_basic_collision(
		ball,
		nextPosition,
		direction,
		self->Elasticity,
		self->Smoothness,
		self->Threshold,
		self->Boost) > 0.2f)
	{
		if (self->SoftHitSoundId)
			loader_play_sound(self->SoftHitSoundId, (TPinballComponent *)ball, "TOneway2");
	}
}
