/* proj.h - the 3D to 2D projection. ANSI C89. From proj.h / proj.cpp. */

#ifndef PROJ_H
#define PROJ_H

#include "maths.h"

struct vector_type4
{
	float X;
	float Y;
	float Z;
	float W;
};

struct mat4_row_major
{
	vector_type4 Row0;
	vector_type4 Row1;
	vector_type4 Row2;
	vector_type4 Row3;
};

/* class proj. The private matrix, d_, centerx, centery, zscaler, zmin and
   zmax are static in proj.c. */
void proj_init(float *mat4x3, float d, float centerX, float centerY, float zMin, float zScaler);
vector3 proj_matrix_vector_multiply(const mat4_row_major *mat, const vector3 *vec);
float proj_z_distance(const vector3 *vec);
vector2i proj_xform_to_2d_v3(const vector3 *vec);
vector2i proj_xform_to_2d_v2(const vector2 *vec);
vector3 proj_ReverseXForm(const vector2i *vec);
void proj_recenter(float centerX, float centerY);
u16 proj_NormalizeDepth(float depth);

#endif
