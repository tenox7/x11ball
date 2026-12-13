/* maths.h - vectors, rectangles, rays and the collision math. ANSI C89.
   From maths.h / maths.cpp. */

#ifndef MATHS_H
#define MATHS_H

#include "types.h"

struct vector2
{
	float X;
	float Y;
};

/* C++ vector3 derives from vector2: X and Y come first, so a vector3 * can
   be given where a vector2 * is asked for: (vector2 *)&vec3. */
struct vector3
{
	float X;
	float Y;
	float Z;
};

struct vector2i
{
	int X;
	int Y;
};

struct rectangle_type
{
	int XPosition;
	int YPosition;
	int Width;
	int Height;
};

struct circle_type
{
	vector2 Center;
	float RadiusSq;
};

struct ray_type
{
	vector2 Origin;
	vector2 Direction;
	float MaxDistance;
	float MinDistance;
	int CollisionMask;
};

struct line_type
{
	vector2 PerpendicularC;
	vector2 Direction;
	vector2 Origin;
	vector2 End;
	float MinCoord;
	float MaxCoord;
	vector2 RayIntersect;
};

struct wall_point_type
{
	vector2 Pt0;
	vector2 Pt1;
};

struct ramp_plane_type
{
	vector3 BallCollisionOffset;
	vector2 V1;
	vector2 V2;
	vector2 V3;
	float GravityAngle1;
	float GravityAngle2;
	vector2 FieldForce;
};

struct RectF
{
	float XMax, YMax, XMin, YMin;
};

/* RectF::Merge(RectF aabb) */
void RectF_Merge(RectF *self, RectF aabb);

enum FlipperIntersect
{
	FlipperIntersect_none = -1,
	FlipperIntersect_lineA = 0,
	FlipperIntersect_lineB = 1,
	FlipperIntersect_circlebase = 2,
	FlipperIntersect_circleT1 = 3
};

/* vector2::operator== and operator!= */
int vector2_eq(const vector2 *a, const vector2 *b);
int vector2_ne(const vector2 *a, const vector2 *b);

/* class maths. References are pointers. */
void maths_enclosing_box(const rectangle_type *rect1, const rectangle_type *rect2, rectangle_type *dstRect);
int maths_rectangle_clip(const rectangle_type *rect1, const rectangle_type *rect2, rectangle_type *dstRect);
float maths_ray_intersect_circle(const ray_type *ray, const circle_type *circle);
float maths_normalize_2d(vector2 *vec);
void maths_line_init(line_type *line, float x0, float y0, float x1, float y1);
float maths_ray_intersect_line(const ray_type *ray, line_type *line);
void maths_cross_v3(const vector3 *vec1, const vector3 *vec2, vector3 *dstVec);
float maths_cross_v2(const vector2 *vec1, const vector2 *vec2);
float maths_magnitude(const vector3 *vec);
float maths_magnitudeSq_v2(const vector2 *vec);
int maths_magnitudeSq_v2i(const vector2i *vec);
void maths_vector_add(vector2 *vec1Dst, const vector2 *vec2);
vector2 maths_vector_sub_v2(const vector2 *vec1, const vector2 *vec2);
vector3 maths_vector_sub_v3(const vector3 *vec1, const vector3 *vec2);
vector2 maths_vector_mul(const vector2 *vec1, float val);
float maths_basic_collision(TBall *ball, vector2 *nextPosition, vector2 *direction, float elasticity,
                            float smoothness, float threshold, float boost);
float maths_Distance_Squared(const vector2 *vec1, const vector2 *vec2);
float maths_DotProduct(const vector2 *vec1, const vector2 *vec2);
float maths_Distance(const vector2 *vec1, const vector2 *vec2);
void maths_SinCos(float angle, float *sinOut, float *cosOut);
void maths_RotatePt(vector2 *point, float sinA, float cosA, const vector2 *origin);
float maths_distance_to_flipper(TFlipperEdge *flipper, const ray_type *ray1, ray_type *ray2);
void maths_RotateVector(vector2 *vec, float angle);
void maths_find_closest_edge(ramp_plane_type *plane, int planeCount, wall_point_type *wall, vector2 *lineEnd,
                             vector2 *lineStart);

#endif
