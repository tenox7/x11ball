/* tplunger.c - TPlunger: the plunger. Converted from TPlunger.cpp of
   SpaceCadetPinball. */

#include "tplunger.h"
#include <assert.h>
#include "control.h"
#include "loader.h"
#include "maths.h"
#include "pb.h"
#include "render.h"
#include "tball.h"
#include "timer.h"
#include "tpbtable.h"

const component_vtbl TPlunger_vtbl =
{
	KIND_TPlunger,
	1,
	TCollisionComponent_destroy,
	TPlunger_Message,
	TCollisionComponent_port_draw,
	TPinballComponent_get_coords,
	TPlunger_Collision,
	TCollisionComponent_FieldEffect,
	NULL
};

TPlunger *TPlunger_new(TPinballTable *table, int groupIndex)
{
	TPlunger *self = (TPlunger *)xcalloc(sizeof(TPlunger));
	TPlunger_init(self, table, groupIndex);
	return self;
}

void TPlunger_init(TPlunger *self, TPinballTable *table, int groupIndex)
{
	visualStruct visual;
	float *floatArr;

	TCollisionComponent_init((TCollisionComponent *)self, table, groupIndex, 1);
	self->vt = &TPlunger_vtbl;

	/* Member initializers */
	self->PullbackStartedFlag = 0;
	self->SomeCounter = 0;

	memset(&visual, 0, sizeof(visual));

	loader_query_visual(groupIndex, 0, &visual);
	self->Boost = 0.0;
	self->BallFeedTimer_ = 0;
	self->PullbackTimer_ = 0;
	self->SoundIndexP1 = visual.SoundIndex4;
	self->SoundIndexP2 = visual.SoundIndex3;
	self->HardHitSoundId = visual.Kicker.HardHitSoundId;
	self->Threshold = 1000000000.0;

	/* FT:MaxPullback = 50; 3DPB: MaxPullback = 100, PullbackIncrement is floored. */
	if (pb_FullTiltMode)
	{
		self->MaxPullback = 50;
		self->PullbackIncrement = self->MaxPullback / (self->ListBitmap->Count * 8.0f);
	}
	else
	{
		self->MaxPullback = 100;
		self->PullbackIncrement = FFLOOR(self->MaxPullback / (self->ListBitmap->Count * 8.0f));
	}

	self->Elasticity = 0.5f;
	self->Smoothness = 0.5f;

	self->PullbackDelay = 0.025f;
	floatArr = loader_query_float_attribute(groupIndex, 0, 601);
	table->PlungerPosition.X = floatArr[0];
	table->PlungerPosition.Y = floatArr[1];
}

void TPlunger_Collision(TCollisionComponent *comp, TBall *ball, vector2 *nextPosition, vector2 *direction,
                        float distance, TEdgeSegment *edge)
{
	TPlunger *self = (TPlunger *)comp;

	(void)distance;
	(void)edge;

	if (self->PinballTable->TiltLockFlag || self->SomeCounter > 0)
	{
		float boost = rand_float() * self->MaxPullback * 0.1f + self->MaxPullback;
		maths_basic_collision(ball, nextPosition, direction, self->Elasticity, self->Smoothness, 0, boost);
		if (self->SomeCounter)
			self->SomeCounter--;
		COMP_MESSAGE(self, MC_PlungerInputReleased, 0.0);
	}
	else
	{
		float boost = rand_float() * self->Boost * 0.1f + self->Boost;
		maths_basic_collision(ball, nextPosition, direction, self->Elasticity, self->Smoothness, self->Threshold,
		                      boost);
	}
}

int TPlunger_Message(TPinballComponent *comp, int code, float value)
{
	TPlunger *self = (TPlunger *)comp;

	switch (code)
	{
	case MC_PlungerInputPressed:
		if (!self->PullbackStartedFlag && (!pb_FullTiltMode || (self->PinballTable->MultiballCount > 0 && !self->
			PinballTable->TiltLockFlag)))
		{
			self->PullbackStartedFlag = 1;
			self->Boost = 0.0;
			self->Threshold = 1000000000.0;
			loader_play_sound(self->HardHitSoundId, (TPinballComponent *)self, "TPlunger1");
			TPlunger_PullbackTimer(0, self);
		}
		break;
	case MC_PlungerFeedBall:
		{
			if (TPinballTable_BallCountInRect2(self->PinballTable, &self->PinballTable->PlungerPosition,
			                                   self->PinballTable->CollisionCompOffset * 1.2f))
			{
				timer_set(1.0f, self, TPlunger_BallFeedTimer);
			}
			else
			{
				TBall *ball = TPinballTable_AddBall(self->PinballTable, self->PinballTable->PlungerPosition);
				assert(ball != NULL); /* "Failure to create ball in plunger" */
				(void)ball;
				self->PinballTable->MultiballCount++;
				self->PinballTable->BallInDrainFlag = 0;
				pb_tilt_no_more();
			}
			break;
		}
	case MC_PlungerStartFeedTimer:
		timer_set(0.95999998f, self, TPlunger_BallFeedTimer);
		loader_play_sound(self->SoundIndexP1, (TPinballComponent *)self, "TPlunger2");
		break;
	case MC_PlungerLaunchBall:
		self->PullbackStartedFlag = 1;
		self->Boost = self->MaxPullback;
		COMP_MESSAGE(self, MC_PlungerInputReleased, 0.0f);
		break;
	case MC_PlungerRelaunchBall:
		self->SomeCounter++;
		timer_set(value, self, TPlunger_BallFeedTimer);
		loader_play_sound(self->SoundIndexP1, (TPinballComponent *)self, "TPlunger2_1");
		self->PullbackStartedFlag = 1;
		TPlunger_PullbackTimer(0, self);
		break;
	case MC_PlayerChanged:
		self->PullbackStartedFlag = 0;
		self->Boost = 0.0f;
		self->Threshold = 1000000000.0f;
		self->SomeCounter = 0;
		timer_kill_cb(TPlunger_BallFeedTimer);
		timer_kill_cb(TPlunger_PullbackTimer);
		timer_kill_cb(TPlunger_ReleasedTimer);
		break;
	case MC_SetTiltLock:
		self->SomeCounter = 0;
		timer_kill_cb(TPlunger_BallFeedTimer);
		break;
	case MC_PlungerInputReleased:
	case MC_Resume:
	case MC_LooseFocus:
		if (self->PullbackStartedFlag && !self->SomeCounter)
		{
			self->PullbackStartedFlag = 0;
			self->Threshold = 0.0;
			if (self->PullbackTimer_)
				timer_kill(self->PullbackTimer_);
			self->PullbackTimer_ = 0;
			loader_play_sound(self->SoundIndexP2, (TPinballComponent *)self, "TPlunger3");
			TPinballComponent_SpriteSet((TPinballComponent *)self, 0);
			timer_set(self->PullbackDelay, self, TPlunger_ReleasedTimer);
		}
		break;
	case MC_Reset:
		{
			self->PullbackStartedFlag = 0;
			self->Boost = 0.0f;
			self->Threshold = 1000000000.0f;
			self->SomeCounter = 0;

			timer_kill_cb(TPlunger_BallFeedTimer);
			timer_kill_cb(TPlunger_PullbackTimer);
			timer_kill_cb(TPlunger_ReleasedTimer);

			TPinballComponent_SpriteSet((TPinballComponent *)self, 0);
			break;
		}
	default:
		break;
	}

	control_handler(code, (TPinballComponent *)self);
	return 0;
}

void TPlunger_BallFeedTimer(int timerId, void *caller)
{
	TPlunger *plunger = (TPlunger *)caller;
	(void)timerId;
	COMP_MESSAGE(plunger, MC_PlungerFeedBall, 0.0);
}

void TPlunger_PullbackTimer(int timerId, void *caller)
{
	TPlunger *plunger = (TPlunger *)caller;
	int index;

	(void)timerId;
	plunger->Boost += plunger->PullbackIncrement;
	if (plunger->Boost <= plunger->MaxPullback)
	{
		if (plunger->SomeCounter)
		{
			plunger->PullbackTimer_ = timer_set(plunger->PullbackDelay / 4.0f, plunger, TPlunger_PullbackTimer);
		}
		else
		{
			plunger->PullbackTimer_ = timer_set(plunger->PullbackDelay, plunger, TPlunger_PullbackTimer);
		}
	}
	else
	{
		plunger->PullbackTimer_ = 0;
		plunger->Boost = plunger->MaxPullback;
	}

	index = (int)FFLOOR(
		(float)(plunger->ListBitmap->Count - 1) *
		(plunger->Boost / plunger->MaxPullback));
	TPinballComponent_SpriteSet((TPinballComponent *)plunger, index);
}

void TPlunger_ReleasedTimer(int timerId, void *caller)
{
	TPlunger *plunger = (TPlunger *)caller;
	(void)timerId;
	plunger->Threshold = 1000000000.0;
	plunger->Boost = 0.0;
}
