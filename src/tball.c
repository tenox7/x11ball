/* tball.c - TBall: the ball. Converted from TBall.cpp of
   SpaceCadetPinball. */

#include "tball.h"
#include "fullscrn.h"
#include "loader.h"
#include "maths.h"
#include "pb.h"
#include "proj.h"
#include "render.h"
#include "tpbtable.h"
#include "ttbllay.h"

const component_vtbl TBall_vtbl =
{
	KIND_TBall,
	1,
	TCollisionComponent_destroy,
	TBall_Message,
	TCollisionComponent_port_draw,
	TBall_get_coordinates,
	TCollisionComponent_Collision,
	TCollisionComponent_FieldEffect,
	NULL
};

const edge_vtbl TBall_edge_vtbl =
{
	KIND_TBall,
	TEdgeSegment_destroy,
	TBall_EdgeCollision,
	TEdgeSegment_port_draw,
	TBall_place_in_grid,
	TBall_FindCollisionDistance
};

TBall *TBall_new(TPinballTable *table, int groupIndex)
{
	TBall *self = (TBall *)xcalloc(sizeof(TBall));
	TBall_init(self, table, groupIndex);
	return self;
}

void TBall_init(TBall *self, TPinballTable *table, int groupIndex)
{
	visualStruct visual;
	char ballGroupName[10];
	int visualCount;
	int index;

	TCollisionComponent_init((TCollisionComponent *)self, table, groupIndex, 0);
	TEdgeSegment_init(&self->EdgeSeg, (TCollisionComponent *)self, &self->ActiveFlag, 0);
	self->vt = &TBall_vtbl;
	self->EdgeSeg.vt = &TBall_edge_vtbl;

	/* Member initializers */
	self->Position.X = 0;
	self->Position.Y = 0;
	self->Position.Z = 0;
	self->PrevPosition.X = 0;
	self->PrevPosition.Y = 0;
	self->PrevPosition.Z = 0;
	self->Direction.X = 0;
	self->Direction.Y = 0;
	self->Direction.Z = 0;
	self->RampFieldForce.X = 0;
	self->RampFieldForce.Y = 0;
	for (index = 0; index < 16; index++)
		self->Collisions[index] = NULL;
	self->EdgeCollisionResetFlag = 0;
	self->CollisionOffset.X = 0;
	self->CollisionOffset.Y = 0;
	self->CollisionOffset.Z = 0;
	self->StuckCounter = 0;
	self->LastActiveTime = 0;
	for (index = 0; index < 50; index++)
		self->VisualZArray[index] = 0;
	self->CollisionDisabledFlag = 0;

	memset(&visual, 0, sizeof(visual));
	memset(ballGroupName, 0, sizeof(ballGroupName));
	strcpy(ballGroupName, "ball");

	self->RayMaxDistance = 0.0;
	self->ActiveFlag = 1;
	self->CollisionComp = NULL;
	self->EdgeCollisionCount = 0;
	self->TimeDelta = 0.0;
	self->CollisionFlag = 0;
	self->Speed = 0.0;
	self->Direction.Y = 0.0;
	self->Direction.X = 0.0;
	self->ListBitmap = SpriteDataList_new();

	if (groupIndex == -1)
	{
		self->HasGroupFlag = 0;
		self->Position.X = 0;
		self->Position.Y = 0;
		self->Position.Z = 0;
		self->CollisionMask = 1;
	}
	else
	{
		float *floatArr;
		self->HasGroupFlag = 1;
		loader_query_visual(groupIndex, 0, &visual);
		self->CollisionMask = visual.CollisionGroup;
		floatArr = loader_query_float_attribute(groupIndex, 0, 408);
		self->Position.X = floatArr[0];
		self->Position.Y = floatArr[1];
		self->Position.Z = floatArr[3];
	}

	/* Full tilt: ball is ballN, where N[0,2] resolution */
	groupIndex = loader_query_handle(ballGroupName);
	if (groupIndex < 0)
	{
		ballGroupName[4] = (char)('0' + fullscrn_GetResolution());
		groupIndex = loader_query_handle(ballGroupName);
	}

	self->Radius = *loader_query_float_attribute(groupIndex, 0, 500);

	visualCount = loader_query_visual_states(groupIndex);
	for (index = 0; index < visualCount; ++index)
	{
		vector3 *visVec;
		float zDepth;
		loader_query_visual(groupIndex, index, &visual);
		SpriteDataList_push(self->ListBitmap, visual.Bitmap);
		visVec = (vector3 *)loader_query_float_attribute(groupIndex, index, 501);
		zDepth = proj_z_distance(visVec);
		self->VisualZArray[index] = zDepth;
	}
	self->RenderSprite = render_sprite_new(VisualTypes_Ball, NULL, NULL, 0, 0, NULL);
	self->PinballTable->CollisionCompOffset = self->Radius;
	self->Position.Z = self->Radius;
	self->GroupIndex = groupIndex;
}

void TBall_Repaint(TBall *self)
{
	vector2i pos2D;
	float zDepth;
	unsigned int index;

	if (self->CollisionFlag)
	{
		self->Position.Z =
			self->CollisionOffset.X * self->Position.X +
			self->CollisionOffset.Y * self->Position.Y +
			self->Radius + self->CollisionOffset.Z;
	}

	pos2D = proj_xform_to_2d_v3(&self->Position);
	zDepth = proj_z_distance(&self->Position);

	index = 0u;
	for (; index < (unsigned int)self->ListBitmap->Count - 1; ++index)
	{
		if (self->VisualZArray[index] <= zDepth) break;
	}

	TPinballComponent_SpriteSetBall((TPinballComponent *)self, (int)index, pos2D, zDepth);
}

void TBall_not_again(TBall *self, TEdgeSegment *edge)
{
	if (self->EdgeCollisionCount < 16)
	{
		self->Collisions[self->EdgeCollisionCount] = edge;
		++self->EdgeCollisionCount;
	}
	else
	{
		int i;
		for (i = 0; i < 8; i++)
			self->Collisions[i] = self->Collisions[i + 8];
		self->Collisions[8] = edge;
		self->EdgeCollisionCount = 9;
	}
	self->EdgeCollisionResetFlag = 1;
}

int TBall_already_hit(const TBall *self, const TEdgeSegment *edge)
{
	int i;
	for (i = 0; i < self->EdgeCollisionCount; i++)
	{
		if (self->Collisions[i] == edge)
			return 1;
	}

	return 0;
}

int TBall_Message(TPinballComponent *comp, int code, float value)
{
	TBall *self = (TBall *)comp;

	(void)value;
	if (code == MC_Reset)
	{
		vector2i pos;
		pos.X = 0;
		pos.Y = 0;
		TPinballComponent_SpriteSetBall((TPinballComponent *)self, -1, pos, 0.0f);
		self->Position.X = 0.0;
		self->CollisionComp = NULL;
		self->Position.Y = 0.0;
		self->ActiveFlag = 0;
		self->CollisionFlag = 0;
		self->CollisionMask = 1;
		self->Direction.Y = 0.0;
		self->Position.Z = self->Radius;
		self->Direction.X = 0.0;
		self->Speed = 0.0;
		self->RayMaxDistance = 0.0;
	}
	return 0;
}

void TBall_throw_ball(TBall *self, vector3 *direction, float angleMult, float speedMult1, float speedMult2)
{
	float rnd;
	float angle;

	self->CollisionComp = NULL;
	self->Direction = *direction;
	rnd = rand_float();
	angle = (1.0f - (rnd + rnd)) * angleMult;
	maths_RotateVector((vector2 *)&self->Direction, angle);
	rnd = rand_float();
	self->Speed = (1.0f - (rnd + rnd)) * (speedMult1 * speedMult2) + speedMult1;
}

void TBall_EdgeCollision(TEdgeSegment *edge, TBall *ball, float distance)
{
	TBall *self = BALL_FROM_EDGE(edge);
	vector2 AB, BA, delta;
	float projAB, projBA;

	ball->CollisionDisabledFlag = 1;
	ball->Position.X += ball->Direction.X * distance;
	ball->Position.Y += ball->Direction.Y * distance;
	ball->Direction.X *= ball->Speed;
	ball->Direction.Y *= ball->Speed;
	self->Direction.X *= self->Speed;
	self->Direction.Y *= self->Speed;

	/* AB - vector from ball to this, BA - from this to ball; collision direction */
	AB.X = ball->Position.X - self->Position.X;
	AB.Y = ball->Position.Y - self->Position.Y;
	maths_normalize_2d(&AB);
	BA.X = -AB.X;
	BA.Y = -AB.Y;

	/* Projection = difference between ball directions and collision direction */
	projAB = -maths_DotProduct((vector2 *)&ball->Direction, &AB);
	projBA = -maths_DotProduct((vector2 *)&self->Direction, &BA);
	delta.X = AB.X * projAB - BA.X * projBA;
	delta.Y = AB.Y * projAB - BA.Y * projBA;

	ball->Direction.X += delta.X;
	ball->Direction.Y += delta.Y;
	ball->Speed = maths_normalize_2d((vector2 *)&ball->Direction);
	self->Direction.X -= delta.X;
	self->Direction.Y -= delta.Y;
	self->Speed = maths_normalize_2d((vector2 *)&self->Direction);
}

float TBall_FindCollisionDistance(TEdgeSegment *edge, const ray_type *ray)
{
	TBall *self = BALL_FROM_EDGE(edge);
	/* Original inherits TCircle and aliases position. */
	circle_type ballCircle;
	ballCircle.Center.X = self->Position.X;
	ballCircle.Center.Y = self->Position.Y;
	ballCircle.RadiusSq = self->Radius * self->Radius * 4.0f;
	return maths_ray_intersect_circle(ray, &ballCircle);
}

void TBall_place_in_grid(TEdgeSegment *edge, RectF *aabb)
{
	(void)edge;
	(void)aabb;
}

vector2 TBall_get_coordinates(TPinballComponent *comp)
{
	TBall *self = (TBall *)comp;
	vector2 pos;
	pos.X = self->Position.X;
	pos.Y = self->Position.Y;
	return TEdgeManager_NormalizeBox(TTableLayer_edge_manager, pos);
}

void TBall_Disable(TBall *self)
{
	self->ActiveFlag = 0;
	self->CollisionDisabledFlag = 1;
	TPinballComponent_SpriteSet((TPinballComponent *)self, -1);
}
