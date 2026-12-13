/* tdemo.c - TDemo: plays the table in demo mode. Converted from TDemo.cpp
   of SpaceCadetPinball. */

#include "tdemo.h"
#include "loader.h"
#include "pb.h"
#include "tedgeseg.h"
#include "timer.h"
#include "tpbtable.h"
#include "tball.h"

const component_vtbl TDemo_vtbl =
{
	KIND_TDemo,
	1,
	TCollisionComponent_destroy,
	TDemo_Message,
	TCollisionComponent_port_draw,
	TPinballComponent_get_coords,
	TDemo_Collision,
	TCollisionComponent_FieldEffect,
	NULL
};

TDemo *TDemo_new(TPinballTable *table, int groupIndex)
{
	TDemo *self = (TDemo *)xcalloc(sizeof(TDemo));
	TDemo_init(self, table, groupIndex);
	return self;
}

void TDemo_init(TDemo *self, TPinballTable *table, int groupIndex)
{
	visualStruct visual;
	float *floatArr1, *v5, *v6, *v7, *v8, *v9;

	TCollisionComponent_init((TCollisionComponent *)self, table, groupIndex, 0);
	self->vt = &TDemo_vtbl;

	memset(&visual, 0, sizeof(visual));

	self->RestartGameTimer = 0;
	self->PlungerFlag = 0;
	self->FlipLeftTimer = 0;
	self->FlipRightTimer = 0;
	self->MessageField = 0;
	self->UnusedBaseFlag = 0;
	self->ActiveFlag = 0;
	self->FlipRightFlag = 0;
	self->FlipLeftFlag = 0;
	table->Demo = self;
	floatArr1 = loader_query_float_attribute(groupIndex, 0, 407);
	if (floatArr1)
	{
		self->FlipTimerTime1 = floatArr1[0];
		self->FlipTimerTime2 = floatArr1[1];
		self->UnFlipTimerTime1 = floatArr1[2];
		self->UnFlipTimerTime2 = floatArr1[3];
	}
	else
	{
		self->FlipTimerTime1 = 0.2f;
		self->FlipTimerTime2 = 0.1f;
		self->UnFlipTimerTime1 = 0.2f;
		self->UnFlipTimerTime2 = 0.1f;
	}
	loader_query_visual(groupIndex, 0, &visual);
	v5 = loader_query_float_attribute(groupIndex, 0, 1400);
	self->Edge1 = TEdgeSegment_install_wall(v5, (TCollisionComponent *)self, &self->ActiveFlag,
	                                        visual.CollisionGroup, 0.0, 1400);

	v6 = loader_query_float_attribute(groupIndex, 0, 1401);
	TEdgeSegment_install_wall(v6, (TCollisionComponent *)self, &self->ActiveFlag, visual.CollisionGroup, 0.0,
	                          1401);

	v7 = loader_query_float_attribute(groupIndex, 0, 1402);
	self->Edge2 = TEdgeSegment_install_wall(v7, (TCollisionComponent *)self, &self->ActiveFlag,
	                                        visual.CollisionGroup, 0.0, 1402);

	v8 = loader_query_float_attribute(groupIndex, 0, 1403);
	TEdgeSegment_install_wall(v8, (TCollisionComponent *)self, &self->ActiveFlag, visual.CollisionGroup, 0.0,
	                          1403);

	v9 = loader_query_float_attribute(groupIndex, 0, 1404);
	self->Edge3 = TEdgeSegment_install_wall(v9, (TCollisionComponent *)self, &self->ActiveFlag,
	                                        visual.CollisionGroup, table->CollisionCompOffset, 1404);
}

int TDemo_Message(TPinballComponent *comp, int code, float value)
{
	TDemo *self = (TDemo *)comp;

	(void)value;
	switch (code)
	{
	case MC_NewGame:
		if (self->RestartGameTimer)
			timer_kill(self->RestartGameTimer);
		self->RestartGameTimer = 0;
		break;
	case MC_GameOver:
		if (self->RestartGameTimer)
			timer_kill(self->RestartGameTimer);
		self->RestartGameTimer = 0;
		if (self->ActiveFlag != 0)
			self->RestartGameTimer = timer_set(5.0, self, TDemo_NewGameRestartTimer);
		break;
	case MC_Reset:
		if (self->FlipLeftTimer)
			timer_kill(self->FlipLeftTimer);
		self->FlipLeftTimer = 0;
		if (self->FlipRightTimer)
			timer_kill(self->FlipRightTimer);
		self->FlipRightTimer = 0;

		if (self->FlipLeftFlag != 0)
			TDemo_UnFlipLeft(0, self);
		if (self->FlipRightFlag)
			TDemo_UnFlipRight(0, self);
		if (self->PlungerFlag)
			TDemo_PlungerRelease(0, self);
		break;
	default:
		break;
	}
	return 0;
}

void TDemo_Collision(TCollisionComponent *comp, TBall *ball, vector2 *nextPosition, vector2 *direction,
                     float distance, TEdgeSegment *edge)
{
	TDemo *self = (TDemo *)comp;

	(void)direction;

	TBall_not_again(ball, edge);
	ball->Position.X = nextPosition->X;
	ball->Position.Y = nextPosition->Y;
	ball->RayMaxDistance -= distance;

	switch ((size_t)edge->WallValue)
	{
	case 1400:
		if (!self->FlipLeftTimer && !self->FlipLeftFlag)
		{
			float time1 = self->FlipTimerTime1 + self->FlipTimerTime2 - rand_float() *
				(self->FlipTimerTime2 + self->FlipTimerTime2);
			self->FlipLeftTimer = timer_set(time1, self, TDemo_FlipLeft);
		}
		break;
	case 1401:
		TDemo_FlipLeft(0, self);
		break;
	case 1402:
		if (!self->FlipRightTimer && !self->FlipRightFlag)
		{
			float time1 = self->FlipTimerTime1 + self->FlipTimerTime2 - rand_float() *
				(self->FlipTimerTime2 + self->FlipTimerTime2);
			self->FlipRightTimer = timer_set(time1, self, TDemo_FlipRight);
		}
		break;
	case 1403:
		TDemo_FlipRight(0, self);
		break;
	case 1404:
		if (!self->PlungerFlag)
		{
			float time1;
			COMP_MESSAGE(self->PinballTable, MC_PlungerInputPressed, 0);
			time1 = rand_float() + 2.0f;
			self->PlungerFlag = timer_set(time1, self, TDemo_PlungerRelease);
		}
		break;
	default:
		break;
	}
}

void TDemo_PlungerRelease(int timerId, void *caller)
{
	TDemo *demo = (TDemo *)caller;
	(void)timerId;
	demo->PlungerFlag = 0;
	COMP_MESSAGE(demo->PinballTable, MC_PlungerInputReleased, pb_time_next);
}

void TDemo_UnFlipRight(int timerId, void *caller)
{
	TDemo *demo = (TDemo *)caller;
	(void)timerId;
	if (demo->FlipRightFlag)
		COMP_MESSAGE(demo->PinballTable, MC_RightFlipperInputReleased, pb_time_next);
	demo->FlipRightFlag = 0;
}

void TDemo_UnFlipLeft(int timerId, void *caller)
{
	TDemo *demo = (TDemo *)caller;
	(void)timerId;
	if (demo->FlipLeftFlag)
		COMP_MESSAGE(demo->PinballTable, MC_LeftFlipperInputReleased, pb_time_next);
	demo->FlipLeftFlag = 0;
}

void TDemo_FlipRight(int timerId, void *caller)
{
	TDemo *demo = (TDemo *)caller;
	(void)timerId;
	if (!demo->FlipRightFlag)
	{
		float time1;
		if (demo->FlipRightTimer)
		{
			timer_kill(demo->FlipRightTimer);
			demo->FlipRightTimer = 0;
		}
		COMP_MESSAGE(demo->PinballTable, MC_RightFlipperInputPressed, pb_time_next);
		demo->FlipRightFlag = 1;
		time1 = demo->UnFlipTimerTime1 + demo->UnFlipTimerTime2 - rand_float() *
			(demo->UnFlipTimerTime2 + demo->UnFlipTimerTime2);
		timer_set(time1, demo, TDemo_UnFlipRight);
	}
}

void TDemo_FlipLeft(int timerId, void *caller)
{
	TDemo *demo = (TDemo *)caller;
	(void)timerId;
	if (!demo->FlipLeftFlag)
	{
		float time1;
		if (demo->FlipLeftTimer)
		{
			timer_kill(demo->FlipLeftTimer);
			demo->FlipLeftTimer = 0;
		}
		COMP_MESSAGE(demo->PinballTable, MC_LeftFlipperInputPressed, pb_time_next);
		demo->FlipLeftFlag = 1;
		time1 = demo->UnFlipTimerTime1 + demo->UnFlipTimerTime2 - rand_float() *
			(demo->UnFlipTimerTime2 + demo->UnFlipTimerTime2);
		timer_set(time1, demo, TDemo_UnFlipLeft);
	}
}

void TDemo_NewGameRestartTimer(int timerId, void *caller)
{
	TDemo *demo = (TDemo *)caller;
	(void)timerId;
	pb_replay_level(1);
	COMP_MESSAGE(demo->PinballTable, MC_NewGame, (float)demo->PinballTable->PlayerCount);
	demo->RestartGameTimer = 0;
}
