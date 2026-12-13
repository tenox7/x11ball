/* maths.c - vectors, rectangles, rays and the collision math. Converted from maths.cpp of SpaceCadetPinball. */

#include "maths.h"

#include "tball.h"
#include "tflipedg.h"


void RectF_Merge(RectF *self, RectF aabb)
{
	self->XMax = max_f(self->XMax, aabb.XMax);
	self->YMax = max_f(self->YMax, aabb.YMax);
	self->XMin = min_f(self->XMin, aabb.XMin);
	self->YMin = min_f(self->YMin, aabb.YMin);
}

int vector2_eq(const vector2 *a, const vector2 *b)
{
	return a->X == b->X && a->Y == b->Y;
}

int vector2_ne(const vector2 *a, const vector2 *b)
{
	return a->X != b->X || a->Y != b->Y;
}

/* Performs AABB merge, creating rect that is just large enough to contain both source rects. */
void maths_enclosing_box(const rectangle_type *rect1, const rectangle_type *rect2, rectangle_type *dstRect)
{
	int xPos = rect1->XPosition, width = rect1->Width;
	int yPos, height;
	int xEnd2, yEnd2;
	if (rect2->XPosition < rect1->XPosition)
	{
		xPos = rect2->XPosition;
		width += rect1->XPosition - rect2->XPosition;
	}

	yPos = rect1->YPosition;
	height = rect1->Height;
	if (rect2->YPosition < rect1->YPosition)
	{
		yPos = rect2->YPosition;
		height += rect1->YPosition - rect2->YPosition;
	}

	xEnd2 = rect2->XPosition + rect2->Width;
	if (xEnd2 > xPos + width)
		width = xEnd2 - xPos;

	yEnd2 = rect2->YPosition + rect2->Height;
	if (yEnd2 > yPos + height)
		height = yEnd2 - yPos;

	dstRect->XPosition = xPos;
	dstRect->YPosition = yPos;
	dstRect->Width = width;
	dstRect->Height = height;
}

/* Creates rect that represents an intersection of rect1 and rect2.
   Return true when intersection exists. */
int maths_rectangle_clip(const rectangle_type *rect1, const rectangle_type *rect2, rectangle_type *dstRect)
{
	int xEnd2, yEnd2;
	int xPos, width, yPos, height;

	xEnd2 = rect2->XPosition + rect2->Width;
	if (rect2->XPosition >= rect1->XPosition + rect1->Width || rect1->XPosition >= xEnd2)
		return 0;

	yEnd2 = rect2->YPosition + rect2->Height;
	if (rect2->YPosition >= rect1->YPosition + rect1->Height || rect1->YPosition >= yEnd2)
		return 0;

	xPos = rect1->XPosition;
	width = rect1->Width;
	if (rect1->XPosition < rect2->XPosition)
	{
		xPos = rect2->XPosition;
		width += rect1->XPosition - rect2->XPosition;
	}

	yPos = rect1->YPosition;
	height = rect1->Height;
	if (rect1->YPosition < rect2->YPosition)
	{
		yPos = rect2->YPosition;
		height += rect1->YPosition - rect2->YPosition;
	}

	if (xPos + width > xEnd2)
		width = xEnd2 - xPos;
	if (yPos + height > yEnd2)
		height = yEnd2 - yPos;

	if (width == 0 || height == 0)
		return 0;

	if (dstRect)
	{
		dstRect->XPosition = xPos;
		dstRect->YPosition = yPos;
		dstRect->Width = width;
		dstRect->Height = height;
	}
	return 1;
}

/* Returns the distance from ray origin to the first ray-circle intersection point. */
float maths_ray_intersect_circle(const ray_type *ray, const circle_type *circle)
{
	vector2 L;
	float Tca, LMagSq, ThcSq, T0;

	/* O - ray origin
	   D - ray direction
	   C - circle center
	   R - circle radius
	   L, C - O, vector between O and C */
	L = maths_vector_sub_v2(&circle->Center, &ray->Origin);

	/* Tca, L dot D, projection of L on D */
	Tca = maths_DotProduct(&L, &ray->Direction);
	if (Tca < 0.0f) /* No intersection if Tca is negative */
		return 1000000000.0f;

	/* L dot L, distance from ray origin to circle center */
	LMagSq = maths_DotProduct(&L, &L);

	/* Thc^2 = rad^2 - d^2; d = sqrt(L dot L - Tca * Tca) */
	ThcSq = circle->RadiusSq - LMagSq + Tca * Tca;

	/* T0 = Tca - Thc, distance from origin to first intersection
	   If ray origin is inside of the circle, then T0 is negative */
	if (LMagSq < circle->RadiusSq)
		return Tca - FSQRT(ThcSq);

	/* No intersection if ThcSq is negative, that is if d > rad */
	if (ThcSq < 0.0f)
		return 1000000000.0f;

	/* T0 should be positive and less that max ray distance */
	T0 = Tca - FSQRT(ThcSq);
	if (T0 < 0.0f || T0 > ray->MaxDistance)
		return 1000000000.0f;
	return T0;
}

float maths_normalize_2d(vector2 *vec)
{
	float mag = FSQRT(vec->X * vec->X + vec->Y * vec->Y);
	if (mag != 0.0f)
	{
		vec->X /= mag;
		vec->Y /= mag;
	}
	return mag;
}


void maths_line_init(line_type *line, float x0, float y0, float x1, float y1)
{
	float lineStart, lineEnd;

	line->Origin.X = x0;
	line->Origin.Y = y0;
	line->End.X = x1;
	line->End.Y = y1;
	line->Direction.X = x1 - x0;
	line->Direction.Y = y1 - y0;
	maths_normalize_2d(&line->Direction);

	/* Clockwise perpendicular to the line direction vector */
	line->PerpendicularC.X = line->Direction.Y;
	line->PerpendicularC.Y = -line->Direction.X;

	lineStart = x0;
	lineEnd = x1;
	if (FFABS(line->Direction.X) < 0.000000001f)
	{
		line->Direction.X = 0.0;
		lineStart = y0;
		lineEnd = y1;
	}

	line->MinCoord = min_f(lineStart, lineEnd);
	line->MaxCoord = max_f(lineStart, lineEnd);
}

/* Returns the distance from ray origin to the ray-line segment intersection point.
   Stores ray-line intersection point in line.RayIntersect */
float maths_ray_intersect_line(const ray_type *ray, line_type *line)
{
	vector2 v1, v2, v3;
	float v2DotV3;

	/* V1 vector between ray origin and line origin
	   V2 ray direction
	   V3 line perpendicular clockwise */
	v1 = maths_vector_sub_v2(&ray->Origin, &line->Origin);
	v2 = line->Direction;
	v3.X = -ray->Direction.Y;
	v3.Y = ray->Direction.X;

	/* Project line on ray perpendicular, no intersection if ray is pointing away from the line */
	v2DotV3 = maths_DotProduct(&v2, &v3);
	if (v2DotV3 < 0.0f)
	{
		/* Distance to the intersect point: (V2 X V1) / (V2 dot V3) */
		float distance = maths_cross_v2(&v2, &v1) / v2DotV3;
		if (distance >= -ray->MinDistance && distance <= ray->MaxDistance)
		{
			float testPoint;
			line->RayIntersect.X = distance * ray->Direction.X + ray->Origin.X;
			line->RayIntersect.Y = distance * ray->Direction.Y + ray->Origin.Y;

			/* Check if intersection point is inside line segment */
			testPoint = line->Direction.X != 0.0f ? line->RayIntersect.X : line->RayIntersect.Y;
			if (testPoint >= line->MinCoord && testPoint <= line->MaxCoord)
			{
				return distance;
			}
		}
	}

	return 1000000000.0;
}

void maths_cross_v3(const vector3 *vec1, const vector3 *vec2, vector3 *dstVec)
{
	dstVec->X = vec2->Z * vec1->Y - vec2->Y * vec1->Z;
	dstVec->Y = vec2->X * vec1->Z - vec1->X * vec2->Z;
	dstVec->Z = vec1->X * vec2->Y - vec2->X * vec1->Y;
}

float maths_cross_v2(const vector2 *vec1, const vector2 *vec2)
{
	return vec1->X * vec2->Y - vec1->Y * vec2->X;
}

float maths_magnitude(const vector3 *vec)
{
	float result;
	float magSq = vec->X * vec->X + vec->Y * vec->Y + vec->Z * vec->Z;
	if (magSq == 0.0f)
		result = 0.0;
	else
		result = FSQRT(magSq);
	return result;
}

float maths_magnitudeSq_v2(const vector2 *vec)
{
	return vec->X * vec->X + vec->Y * vec->Y;
}

int maths_magnitudeSq_v2i(const vector2i *vec)
{
	return vec->X * vec->X + vec->Y * vec->Y;
}

void maths_vector_add(vector2 *vec1Dst, const vector2 *vec2)
{
	vec1Dst->X += vec2->X;
	vec1Dst->Y += vec2->Y;
}

vector2 maths_vector_sub_v2(const vector2 *vec1, const vector2 *vec2)
{
	vector2 res;
	res.X = vec1->X - vec2->X;
	res.Y = vec1->Y - vec2->Y;
	return res;
}

vector3 maths_vector_sub_v3(const vector3 *vec1, const vector3 *vec2)
{
	vector3 res;
	res.X = vec1->X - vec2->X;
	res.Y = vec1->Y - vec2->Y;
	res.Z = vec1->Z - vec2->Z;
	return res;
}

vector2 maths_vector_mul(const vector2 *vec1, float val)
{
	vector2 res;
	res.X = vec1->X * val;
	res.Y = vec1->Y * val;
	return res;
}

float maths_basic_collision(TBall *ball, vector2 *nextPosition, vector2 *direction, float elasticity,
                            float smoothness, float threshold, float boost)
{
	float reboundProj, reboundSpeed;

	ball->Position.X = nextPosition->X + direction->X * 0.0005f;
	ball->Position.Y = nextPosition->Y + direction->Y * 0.0005f;

	/* Project ball direction on collision rebound direction */
	reboundProj = -maths_DotProduct(direction, (vector2 *)&ball->Direction);
	if (reboundProj < 0)
	{
		/* Negative projection means no rebound, both direction vectors point the same way. */
		reboundProj = -reboundProj;
	}
	else
	{
		/* Apply rebound to ball direction */
		float dx1 = reboundProj * direction->X;
		float dy1 = reboundProj * direction->Y;
		ball->Direction.X = (dx1 + ball->Direction.X) * smoothness + dx1 * elasticity;
		ball->Direction.Y = (dy1 + ball->Direction.Y) * smoothness + dy1 * elasticity;
		maths_normalize_2d((vector2 *)&ball->Direction);
	}

	/* Apply rebound to ball speed */
	reboundSpeed = reboundProj * ball->Speed;
	ball->Speed -= (1.0f - elasticity) * reboundSpeed;

	if (reboundSpeed >= threshold)
	{
		/* Change ball direction if rebound speed is above threshold */
		ball->Direction.X = ball->Speed * ball->Direction.X + direction->X * boost;
		ball->Direction.Y = ball->Speed * ball->Direction.Y + direction->Y * boost;
		ball->Speed = maths_normalize_2d((vector2 *)&ball->Direction);
	}
	return reboundSpeed;
}

float maths_Distance_Squared(const vector2 *vec1, const vector2 *vec2)
{
	float dx = vec1->X - vec2->X;
	float dy = vec1->Y - vec2->Y;
	return dy * dy + dx * dx;
}

float maths_DotProduct(const vector2 *vec1, const vector2 *vec2)
{
	return vec1->X * vec2->X + vec1->Y * vec2->Y;
}

float maths_Distance(const vector2 *vec1, const vector2 *vec2)
{
	return FSQRT(maths_Distance_Squared(vec1, vec2));
}

void maths_SinCos(float angle, float *sinOut, float *cosOut)
{
	*sinOut = FSIN(angle);
	*cosOut = FCOS(angle);
}

void maths_RotatePt(vector2 *point, float sinA, float cosA, const vector2 *origin)
{
	float xOffset = point->X - origin->X;
	float yOffset = point->Y - origin->Y;
	point->X = xOffset * cosA - yOffset * sinA + origin->X;
	point->Y = xOffset * sinA + yOffset * cosA + origin->Y;
}

/* Return the distance from ray1 origin to the intersection point with the closest flipper feature.
   Sets ray2 origin to intersection point, direction to collision direction */
float maths_distance_to_flipper(TFlipperEdge *flipper, const ray_type *ray1, ray_type *ray2)
{
	float distance = 1000000000.0f;
	int distanceType = FlipperIntersect_none;
	float newDistance = maths_ray_intersect_line(ray1, &flipper->LineA);
	if (newDistance < distance)
	{
		distance = newDistance;
		distanceType = FlipperIntersect_lineA;
	}
	newDistance = maths_ray_intersect_circle(ray1, &flipper->circlebase);
	if (newDistance < distance)
	{
		distance = newDistance;
		distanceType = FlipperIntersect_circlebase;
	}
	newDistance = maths_ray_intersect_circle(ray1, &flipper->circleT1);
	if (newDistance < distance)
	{
		distance = newDistance;
		distanceType = FlipperIntersect_circleT1;
	}
	newDistance = maths_ray_intersect_line(ray1, &flipper->LineB);
	if (newDistance < distance)
	{
		distance = newDistance;
		distanceType = FlipperIntersect_lineB;
	}

	switch (distanceType)
	{
	case FlipperIntersect_lineA:
		ray2->Direction = flipper->LineA.PerpendicularC;
		ray2->Origin = flipper->LineA.RayIntersect;
		break;
	case FlipperIntersect_lineB:
		ray2->Direction = flipper->LineB.PerpendicularC;
		ray2->Origin = flipper->LineB.RayIntersect;
		break;
	case FlipperIntersect_circlebase:
	case FlipperIntersect_circleT1:
		ray2->Origin.X = distance * ray1->Direction.X + ray1->Origin.X;
		ray2->Origin.Y = distance * ray1->Direction.Y + ray1->Origin.Y;
		ray2->Direction = maths_vector_sub_v2(&ray2->Origin, distanceType == FlipperIntersect_circlebase ?
			&flipper->circlebase.Center : &flipper->circleT1.Center);
		maths_normalize_2d(&ray2->Direction);
		break;
	case FlipperIntersect_none:
	default:
		break;
	}

	return distance;
}

void maths_RotateVector(vector2 *vec, float angle)
{
	float s = FSIN(angle), c = FCOS(angle);
	vec->X = c * vec->X - s * vec->Y;
	vec->Y = s * vec->X + c * vec->Y;
	/* Error in the original, should be:
	 * auto newX = c * vec.X - s * vec.Y;
	 * vec.Y = s * vec.X + c * vec.Y;
	 * vec.X = newX;
	 */
	/* Original code rotates the point on a figure eight curve.
	   Luckily, it is never used with angle always set to 0. */
}

void maths_find_closest_edge(ramp_plane_type *planes, int planeCount, wall_point_type *wall, vector2 *lineEnd,
                             vector2 *lineStart)
{
	float distance = 1000000000.0f;
	int index, pt;
	for (index = 0; index < planeCount; index++)
	{
		ramp_plane_type *plane = &planes[index];
		vector2 *pointOrder[4];
		pointOrder[0] = &plane->V1;
		pointOrder[1] = &plane->V2;
		pointOrder[2] = &plane->V3;
		pointOrder[3] = &plane->V1;

		for (pt = 0; pt < 3; pt++)
		{
			vector2 *point1 = pointOrder[pt];
			vector2 point2 = *pointOrder[pt + 1];

			float newDistance = maths_Distance(&wall->Pt0, point1) + maths_Distance(&wall->Pt1, &point2);
			if (newDistance < distance)
			{
				distance = newDistance;
				*lineEnd = *point1;
				*lineStart = point2;
			}
		}
	}
}
