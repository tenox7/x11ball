/* proj.c - the 3D to 2D projection. Converted from proj.cpp of SpaceCadetPinball. */

#include "proj.h"

static mat4_row_major proj_matrix;
static float proj_d_, proj_centerx, proj_centery;
static float proj_zscaler, proj_zmin, proj_zmax;

void proj_init(float *mat4x3, float d, float centerX, float centerY, float zMin, float zScaler)
{
	memcpy(&proj_matrix, mat4x3, sizeof(float) * 4 * 3);

	proj_matrix.Row3.X = 0.0;
	proj_matrix.Row3.Y = 0.0;
	proj_matrix.Row3.Z = 0.0;
	proj_matrix.Row3.W = 1.0;

	proj_d_ = d;
	proj_centerx = centerX;
	proj_centery = centerY;

	proj_zscaler = zScaler;
	proj_zmin = zMin;
	proj_zmax = (float)0xffFFffFF / zScaler + zMin;
}

vector3 proj_matrix_vector_multiply(const mat4_row_major *mat, const vector3 *vec)
{
	vector3 dstVec;
	const float x = vec->X, y = vec->Y, z = vec->Z;
	dstVec.X = z * mat->Row0.Z + y * mat->Row0.Y + x * mat->Row0.X + mat->Row0.W;
	dstVec.Y = z * mat->Row1.Z + y * mat->Row1.Y + x * mat->Row1.X + mat->Row1.W;
	dstVec.Z = z * mat->Row2.Z + y * mat->Row2.Y + x * mat->Row2.X + mat->Row2.W;
	return dstVec;
}

float proj_z_distance(const vector3 *vec)
{
	vector3 projVec = proj_matrix_vector_multiply(&proj_matrix, vec);
	return maths_magnitude(&projVec);
}

vector2i proj_xform_to_2d_v2(const vector2 *vec)
{
	vector3 vec3;
	vec3.X = vec->X;
	vec3.Y = vec->Y;
	vec3.Z = 0;
	return proj_xform_to_2d_v3(&vec3);
}

vector3 proj_ReverseXForm(const vector2i *vec)
{
	float A, B, F, G, D;
	float x2, y2, z0;
	float y0, x0;
	vector3 res;

	/* Pinball perspective projection matrix, the same for all tables resolutions:
	   X: 1.000000      Y: 0.000000      Z: 0.000000      W: 0.000000
	   X: 0.000000      Y: -0.913545     Z: 0.406737      W: 3.791398
	   X: 0.000000      Y: -0.406737     Z: -0.913545     W: 24.675402
	   X: 0.000000      Y: 0.000000      Z: 0.000000      W: 1.000000
	   Let A = -0.913545, B = 0.406737, F = 3.791398, G = 24.675402
	   Then forward projection can be expressed as:
	   x1 = x0
	   y1 = y0 * A + z0 * B + F
	   z1 = -y0 * B + z0 * A + G
	   x2 = x1 / z1 = x0 / z1
	   y2 = y1 / z1
	   z2 = z1 / z1 = 1

	   Reverse projection: find x0, y0, z0 given x2 and y2
	   y0 from y2 and z0, based on substitution in y2 = y1 / z1
	   y0 =  (y2 * (A * z0 + G) - B * z0 - F)/(A + B * y2)
	   x0 from x2, y0 and z0,  based on substitution in x2 = x0 / z1
	   x0 = (x2 * (A * z0 - B * y0 + G)
	   This pair of equations is solvable with fixed z0; most commonly z0 = 0

	   PB projection also includes scaling and offset, this can be undone before the main calculations
	   x2 = x0 * D / z1 + cX
	   x0 = ((x2 - cX) / D) * z1 */
	A = proj_matrix.Row1.Y;
	B = proj_matrix.Row1.Z;
	F = proj_matrix.Row1.W;
	G = proj_matrix.Row2.W;
	D = proj_d_;
	x2 = (vec->X - proj_centerx) / D;
	y2 = (vec->Y - proj_centery) / D;
	z0 = 0.0f;

	y0 = (y2 * (A * z0 + G) - B * z0 - F) / (A + B * y2);
	x0 = x2 * (A * z0 - B * y0 + G);
	res.X = x0;
	res.Y = y0;
	res.Z = z0;
	return res;
}

vector2i proj_xform_to_2d_v3(const vector3 *vec)
{
	float projCoef;
	vector3 projVec;
	vector2i res;

	projVec = proj_matrix_vector_multiply(&proj_matrix, vec);
	if (projVec.Z == 0.0f)
		projCoef = 999999.88f;
	else
		projCoef = proj_d_ / projVec.Z;
	res.X = (int)(projVec.X * projCoef + proj_centerx);
	res.Y = (int)(projVec.Y * projCoef + proj_centery);
	return res;
}

void proj_recenter(float centerX, float centerY)
{
	proj_centerx = centerX;
	proj_centery = centerY;
}

u16 proj_NormalizeDepth(float depth)
{
	u16 result = 0;
	if (depth >= proj_zmin)
	{
		float depthScaled = (depth - proj_zmin) * proj_zscaler;
		if (depthScaled <= proj_zmax)
			result = (u16)depthScaled;
		else
			result = 0xffFF;
	}
	return result;
}
