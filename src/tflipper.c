/* tflipper.c - TFlipper: a flipper. Converted from TFlipper.cpp of
   SpaceCadetPinball. */

#include "tflipper.h"
#include "control.h"
#include "loader.h"
#include "pb.h"
#include "render.h"
#include "tball.h"
#include "tflipedg.h"
#include "timer.h"
#include "tpbtable.h"

const component_vtbl TFlipper_vtbl =
{
	KIND_TFlipper,
	1,
	TFlipper_destroy,
	TFlipper_Message,
	TFlipper_port_draw,
	TPinballComponent_get_coords,
	TFlipper_Collision,
	TCollisionComponent_FieldEffect,
	NULL
};

TFlipper *TFlipper_new(TPinballTable *table, int groupIndex)
{
	TFlipper *self = (TFlipper *)xcalloc(sizeof(TFlipper));
	TFlipper_init(self, table, groupIndex);
	return self;
}

void TFlipper_init(TFlipper *self, TPinballTable *table, int groupIndex)
{
	visualStruct visual;
	float collMult, retractTime, extendTime;
	vector3 *vecT2, *vecT1, *origin;
	TFlipperEdge *flipperEdge;

	TCollisionComponent_init((TCollisionComponent *)self, table, groupIndex, 0);
	self->vt = &TFlipper_vtbl;

	memset(&visual, 0, sizeof(visual));

	loader_query_visual(groupIndex, 0, &visual);
	self->HardHitSoundId = visual.SoundIndex4;
	self->SoftHitSoundId = visual.SoundIndex3;
	self->Elasticity = visual.Elasticity;
	self->Smoothness = visual.Smoothness;

	collMult = *loader_query_float_attribute(groupIndex, 0, 803);
	retractTime = *loader_query_float_attribute(groupIndex, 0, 805);
	extendTime = *loader_query_float_attribute(groupIndex, 0, 804);
	vecT2 = (vector3 *)loader_query_float_attribute(groupIndex, 0, 802);
	vecT1 = (vector3 *)loader_query_float_attribute(groupIndex, 0, 801);
	origin = (vector3 *)loader_query_float_attribute(groupIndex, 0, 800);
	flipperEdge = TFlipperEdge_new(
		(TCollisionComponent *)self,
		&self->ActiveFlag,
		visual.CollisionGroup,
		table,
		origin,
		vecT1,
		vecT2,
		extendTime,
		retractTime,
		collMult,
		self->Elasticity,
		self->Smoothness);
	EDGE_PLACE_IN_GRID(flipperEdge, &self->AABB);

	self->FlipperEdge = flipperEdge;
	self->BmpIndex = 0;
	if (table)
		ptrvec_push(&table->FlipperList, self);
}

void TFlipper_destroy(TPinballComponent *comp)
{
	TFlipper *self = (TFlipper *)comp;

	edge_delete(self->FlipperEdge);
	if (self->PinballTable)
	{
		ptrvec *flippers = &self->PinballTable->FlipperList;
		int position = ptrvec_find(flippers, self);
		if (position >= 0)
			ptrvec_erase(flippers, position);
	}

	TCollisionComponent_destroy(comp);
}

int TFlipper_Message(TPinballComponent *comp, int code, float value)
{
	TFlipper *self = (TFlipper *)comp;

	(void)value;
	switch (code)
	{
	case MC_TFlipperExtend:
	case MC_TFlipperRetract:
	case MC_Resume:
	case MC_LooseFocus:
	case MC_SetTiltLock:
	case MC_GameOver:
		if (code == MC_TFlipperExtend)
		{
			control_handler(MC_TFlipperExtend, (TPinballComponent *)self);
			loader_play_sound(self->HardHitSoundId, (TPinballComponent *)self, "TFlipper1");
		}
		else if (code == MC_TFlipperRetract)
		{
			loader_play_sound(self->SoftHitSoundId, (TPinballComponent *)self, "TFlipper2");
		}
		else
		{
			/* Retract for all non-input messages */
			code = MC_TFlipperRetract;
		}

		self->MessageField = TFlipperEdge_SetMotion(self->FlipperEdge, code);
		break;
	case MC_PlayerChanged:
	case MC_Reset:
		if (self->MessageField)
		{
			self->FlipperEdge->CurrentAngle = 0;
			TFlipperEdge_set_control_points(self->FlipperEdge, 0);
			self->MessageField = 0;
			TFlipperEdge_SetMotion(self->FlipperEdge, MC_Reset);
			TFlipper_UpdateSprite(self);
		}
		break;
	default: break;
	}

	return 0;
}

void TFlipper_port_draw(TPinballComponent *comp)
{
	TFlipper *self = (TFlipper *)comp;
	EDGE_PORT_DRAW(self->FlipperEdge);
}

void TFlipper_Collision(TCollisionComponent *self, TBall *ball, vector2 *nextPosition, vector2 *direction,
                        float distance, TEdgeSegment *edge)
{
	(void)self;
	(void)ball;
	(void)nextPosition;
	(void)direction;
	(void)distance;
	(void)edge;
}

void TFlipper_UpdateSprite(TFlipper *self)
{
	int bmpCountSub1 = self->ListBitmap->Count - 1;
	int newBmpIndex = (int)FFLOOR(self->FlipperEdge->CurrentAngle / self->FlipperEdge->AngleMax * bmpCountSub1 +
	                              0.5f);
	newBmpIndex = clamp_i(newBmpIndex, 0, bmpCountSub1);
	if (self->BmpIndex == newBmpIndex)
		return;

	self->BmpIndex = newBmpIndex;
	TPinballComponent_SpriteSet((const TPinballComponent *)self, self->BmpIndex);
}

int TFlipper_GetFlipperStepAngle(const TFlipper *self, float dt, float *dst)
{
	float deltaAngle, step;

	if (!self->MessageField)
		return 0;

	deltaAngle = TFlipperEdge_flip_angle_delta(self->FlipperEdge, dt);
	step = FFABS(FCEIL(self->FlipperEdge->DistanceDiv * deltaAngle * self->FlipperEdge->InvT1Radius));
	if (step > 3.0f)
		step = 3.0f;
	if (step >= 2.0f)
	{
		*dst = deltaAngle / step;
		return (int)step;
	}

	*dst = deltaAngle;
	return 1;
}

void TFlipper_FlipperCollision(TFlipper *self, float deltaAngle)
{
	ray_type ray, rayDst;
	int collisionFlag;
	int i;
	TFlipperEdge *flipperEdge;

	if (!self->MessageField)
		return;

	flipperEdge = self->FlipperEdge;
	memset(&ray, 0, sizeof(ray));
	memset(&rayDst, 0, sizeof(rayDst));
	ray.MinDistance = 0.002f;
	collisionFlag = 0;
	for (i = 0; i < pb_MainTable->BallList.count; i++)
	{
		TBall *ball = (TBall *)pb_MainTable->BallList.items[i];
		if ((flipperEdge->CollisionGroup & ball->CollisionMask) != 0 &&
			flipperEdge->YMax >= ball->Position.Y && flipperEdge->YMin <= ball->Position.Y &&
			flipperEdge->XMax >= ball->Position.X && flipperEdge->XMin <= ball->Position.X)
		{
			float sinA, cosA;
			vector2 ballPosRot;
			float distance;

			if (flipperEdge->ControlPointDirtyFlag)
				TFlipperEdge_set_control_points(flipperEdge, flipperEdge->CurrentAngle);
			ray.CollisionMask = ball->CollisionMask;
			ray.Origin.X = ball->Position.X;
			ray.Origin.Y = ball->Position.Y;

			ballPosRot = ray.Origin;
			maths_SinCos(-deltaAngle, &sinA, &cosA);
			maths_RotatePt(&ballPosRot, sinA, cosA, &flipperEdge->RotOrigin);
			ray.Direction.X = ballPosRot.X - ray.Origin.X;
			ray.Direction.Y = ballPosRot.Y - ray.Origin.Y;
			ray.MaxDistance = maths_normalize_2d(&ray.Direction);
			distance = maths_distance_to_flipper(flipperEdge, &ray, &rayDst);
			if (distance < 1e9f)
			{
				flipperEdge->NextBallPosition.X = ball->Position.X;
				flipperEdge->NextBallPosition.Y = ball->Position.Y;
				flipperEdge->CollisionDirection = rayDst.Direction;
				EDGE_COLLISION(flipperEdge, ball, distance);
				collisionFlag = 1;
			}
		}
	}

	if (collisionFlag)
	{
		float angleAdvance = deltaAngle / (FFABS(flipperEdge->MoveSpeed) * 5.0f);
		flipperEdge->CurrentAngle -= angleAdvance;
		flipperEdge->AngleRemainder += FFABS(angleAdvance);
	}
	else
	{
		flipperEdge->CurrentAngle += deltaAngle;
		flipperEdge->AngleRemainder -= FFABS(deltaAngle);
	}

	if (flipperEdge->AngleRemainder <= 0.0001f)
	{
		flipperEdge->CurrentAngle = flipperEdge->AngleDst;
		flipperEdge->FlipperFlag = MC_TFlipperNull;
		self->MessageField = 0;
	}
	flipperEdge->ControlPointDirtyFlag = 1;
}
