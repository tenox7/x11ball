/* tflagspn.c - TFlagSpinner: a spinning flag. Converted from TFlagSpinner.cpp of SpaceCadetPinball. */

#include "tflagspn.h"
#include "control.h"
#include "loader.h"
#include "render.h"
#include "tball.h"
#include "timer.h"
#include "tline.h"
#include "tpbtable.h"

const component_vtbl TFlagSpinner_vtbl =
{
	KIND_TFlagSpinner,
	1,
	TCollisionComponent_destroy,
	TFlagSpinner_Message,
	TCollisionComponent_port_draw,
	TPinballComponent_get_coords,
	TFlagSpinner_Collision,
	TCollisionComponent_FieldEffect,
	NULL
};

TFlagSpinner *TFlagSpinner_new(TPinballTable *table, int groupIndex)
{
	TFlagSpinner *self = (TFlagSpinner *)xcalloc(sizeof(TFlagSpinner));
	TFlagSpinner_init(self, table, groupIndex);
	return self;
}

void TFlagSpinner_init(TFlagSpinner *self, TPinballTable *table, int groupIndex)
{
	visualStruct visual;
	vector2 end, start;
	TLine *line;
	float *speedDec;
	float *maxSpeed;
	float *minSpeed;

	TCollisionComponent_init((TCollisionComponent *)self, table, groupIndex, 0);
	self->vt = &TFlagSpinner_vtbl;

	/* Speed{}, SpinDirection{}, BmpIndex{}: zero from xcalloc. */
	memset(&visual, 0, sizeof(visual));
	memset(&end, 0, sizeof(end));
	memset(&start, 0, sizeof(start));

	self->Timer = 0;
	loader_query_visual(groupIndex, 0, &visual);
	end.X = visual.FloatArr[0];
	end.Y = visual.FloatArr[1];
	start.X = visual.FloatArr[2];
	start.Y = visual.FloatArr[3];
	line = TLine_new_v((TCollisionComponent *)self, &self->ActiveFlag, visual.CollisionGroup, &start, &end);
	if (line)
	{
		EDGE_PLACE_IN_GRID(line, &self->AABB);
		ptrvec_push(&self->EdgeList, line);
	}

	line = TLine_new_v((TCollisionComponent *)self, &self->ActiveFlag, visual.CollisionGroup, &end, &start);
	self->PrevCollider = (TEdgeSegment *)line;
	if (line)
	{
		EDGE_PLACE_IN_GRID(line, &self->AABB);
		ptrvec_push(&self->EdgeList, line);
	}

	self->SpeedDecrement = 0.64999998f;
	self->MaxSpeed = 50000.0f;
	self->MinSpeed = 5.0f;
	speedDec = loader_query_float_attribute(groupIndex, 0, 1202);
	if (speedDec)
		self->SpeedDecrement = *speedDec;
	maxSpeed = loader_query_float_attribute(groupIndex, 0, 1200);
	if (maxSpeed)
		self->MaxSpeed = *maxSpeed;
	minSpeed = loader_query_float_attribute(groupIndex, 0, 1201);
	if (minSpeed)
		self->MinSpeed = *minSpeed;
}

int TFlagSpinner_Message(TPinballComponent *comp, int code, float value)
{
	TFlagSpinner *self = (TFlagSpinner *)comp;
	(void)value;

	if (code == MC_Reset)
	{
		if (self->Timer)
		{
			timer_kill(self->Timer);
			self->Timer = 0;
		}
		self->BmpIndex = 0;
		TPinballComponent_SpriteSet((TPinballComponent *)self, self->BmpIndex);
	}
	return 0;
}

void TFlagSpinner_Collision(TCollisionComponent *comp, TBall *ball, vector2 *nextPosition, vector2 *direction,
                            float distance, TEdgeSegment *edge)
{
	TFlagSpinner *self = (TFlagSpinner *)comp;
	(void)direction;

	ball->Position.X = nextPosition->X;
	ball->Position.Y = nextPosition->Y;
	ball->RayMaxDistance = ball->RayMaxDistance - distance;
	TBall_not_again(ball, edge);

	self->SpinDirection = 2 * (self->PrevCollider != edge) - 1;
	if (ball->Speed == 0.0f)
		self->Speed = self->MinSpeed;
	else
		self->Speed = ball->Speed * 20.0f;
	if (self->Speed < self->MinSpeed)
		self->Speed = self->MinSpeed;
	if (self->Speed > self->MaxSpeed)
		self->Speed = self->MaxSpeed;
	TFlagSpinner_NextFrame(self);
}

void TFlagSpinner_NextFrame(TFlagSpinner *self)
{
	int bmpIndex;
	int bmpCount;

	self->BmpIndex += self->SpinDirection;
	bmpIndex = self->BmpIndex;
	bmpCount = self->ListBitmap->Count;
	if (bmpIndex >= bmpCount)
		self->BmpIndex = 0;
	else if (bmpIndex < 0)
		self->BmpIndex = bmpCount - 1;

	if (!self->PinballTable->TiltLockFlag)
	{
		control_handler(MC_ControlCollision, (TPinballComponent *)self);
		if (self->SoftHitSoundId)
			loader_play_sound(self->SoftHitSoundId, (TPinballComponent *)self, "TFlagSpinner");
		if (!self->BmpIndex)
			control_handler(MC_ControlSpinnerLoopReset, (TPinballComponent *)self);
	}

	TPinballComponent_SpriteSet((TPinballComponent *)self, self->BmpIndex);
	self->Speed *= self->SpeedDecrement;
	if (self->Speed >= self->MinSpeed)
	{
		timer_set(1.0f / self->Speed, self, TFlagSpinner_SpinTimer);
	}
}

void TFlagSpinner_SpinTimer(int timerId, void *caller)
{
	TFlagSpinner *spinner = (TFlagSpinner *)caller;
	(void)timerId;
	spinner->Timer = 0;
	TFlagSpinner_NextFrame(spinner);
}
