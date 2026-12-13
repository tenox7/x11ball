/* tcircle.c - TCircle: a round collision edge. Converted from TCircle.cpp of SpaceCadetPinball. */

#include "tcircle.h"

#include "tball.h"
#include "tcollcmp.h"
#include "ttbllay.h"

const edge_vtbl TCircle_vtbl =
{
	KIND_TCircle,
	TEdgeSegment_destroy,
	TCircle_EdgeCollision,
	TEdgeSegment_port_draw,
	TCircle_place_in_grid,
	TCircle_FindCollisionDistance
};

TCircle *TCircle_new(TCollisionComponent *collComp, char *activeFlag, unsigned int collisionGroup,
                     vector2 *center, float radius)
{
	TCircle *self = (TCircle *)xcalloc(sizeof(TCircle));
	TCircle_init(self, collComp, activeFlag, collisionGroup, center, radius);
	return self;
}

void TCircle_init(TCircle *self, TCollisionComponent *collComp, char *activeFlag, unsigned int collisionGroup,
                  vector2 *center, float radius)
{
	TEdgeSegment_init((TEdgeSegment *)self, collComp, activeFlag, collisionGroup);
	self->vt = &TCircle_vtbl;
	memset(&self->Circle, 0, sizeof self->Circle); /* circle_type Circle{} */

	self->Circle.RadiusSq = radius * radius;
	self->Circle.Center = *center;
}

float TCircle_FindCollisionDistance(TEdgeSegment *self, const ray_type *ray)
{
	TCircle *circle = (TCircle *)self;
	return maths_ray_intersect_circle(ray, &circle->Circle);
}

void TCircle_EdgeCollision(TEdgeSegment *self, TBall *ball, float distance)
{
	TCircle *circle = (TCircle *)self;
	vector2 direction = {0.0f, 0.0f}, nextPosition = {0.0f, 0.0f};

	nextPosition.X = distance * ball->Direction.X + ball->Position.X;
	nextPosition.Y = distance * ball->Direction.Y + ball->Position.Y;
	direction.X = nextPosition.X - circle->Circle.Center.X;
	direction.Y = nextPosition.Y - circle->Circle.Center.Y;
	maths_normalize_2d(&direction);
	COMP_COLLISION(circle->CollisionComponent, ball, &nextPosition, &direction, distance, self);
}

void TCircle_place_in_grid(TEdgeSegment *self, RectF *aabb)
{
	TCircle *circle = (TCircle *)self;
	if (aabb)
	{
		const float radius = FSQRT(circle->Circle.RadiusSq);
		RectF box;
		box.XMax = circle->Circle.Center.X + radius;
		box.YMax = circle->Circle.Center.Y + radius;
		box.XMin = circle->Circle.Center.X - radius;
		box.YMin = circle->Circle.Center.Y - radius;
		RectF_Merge(aabb, box);
	}

	TTableLayer_edges_insert_circle(&circle->Circle, self, NULL);
}
