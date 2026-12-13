/* tbumper.c - TBumper: a pop bumper. Converted from TBumper.cpp of SpaceCadetPinball. */

#include "tbumper.h"
#include "control.h"
#include "loader.h"
#include "render.h"
#include "timer.h"
#include "tpbtable.h"

const component_vtbl TBumper_vtbl =
{
	KIND_TBumper,
	1,
	TCollisionComponent_destroy,
	TBumper_Message,
	TCollisionComponent_port_draw,
	TPinballComponent_get_coords,
	TBumper_Collision,
	TCollisionComponent_FieldEffect,
	NULL
};

TBumper *TBumper_new(TPinballTable *table, int groupIndex)
{
	TBumper *self = (TBumper *)xcalloc(sizeof(TBumper));
	TBumper_init(self, table, groupIndex);
	return self;
}

void TBumper_init(TBumper *self, TPinballTable *table, int groupIndex)
{
	visualStruct visual;

	TCollisionComponent_init((TCollisionComponent *)self, table, groupIndex, 1);
	self->vt = &TBumper_vtbl;

	memset(&visual, 0, sizeof(visual));

	self->BmpIndex = 0;
	self->Timer = 0;
	self->TimerTime = *loader_query_float_attribute(groupIndex, 0, 407);
	loader_query_visual(groupIndex, 0, &visual);
	self->SoundIndex4 = visual.SoundIndex4;
	self->SoundIndex3 = visual.SoundIndex3;
	self->OriginalThreshold = self->Threshold;
}

int TBumper_Message(TPinballComponent *comp, int code, float value)
{
	TBumper *self = (TBumper *)comp;

	switch (code)
	{
	case MC_TBumperSetBmpIndex:
		{
			int nextBmp = (int)FFLOOR(value);
			int maxBmp = self->ListBitmap->Count - 1;
			if (2 * nextBmp > maxBmp)
				nextBmp = maxBmp / 2;
			if (nextBmp < 0)
				nextBmp = 0;
			if (nextBmp != self->BmpIndex)
			{
				if (nextBmp >= self->BmpIndex)
					loader_play_sound(self->SoundIndex4, (TPinballComponent *)self, "TBumper1");
				if (nextBmp < self->BmpIndex)
					loader_play_sound(self->SoundIndex3, (TPinballComponent *)self, "TBumper2");
				self->BmpIndex = nextBmp;
				TBumper_Fire(self);
				control_handler(MC_TBumperSetBmpIndex, (TPinballComponent *)self);
			}
			break;
		}
	case MC_TBumperIncBmpIndex:
		{
			int nextBmp = self->BmpIndex + 1;
			int maxBmp = self->ListBitmap->Count - 1;
			if (2 * nextBmp > maxBmp)
				nextBmp = maxBmp / 2;
			TBumper_Message((TPinballComponent *)self, MC_TBumperSetBmpIndex, (float)nextBmp);
			break;
		}
	case MC_TBumperDecBmpIndex:
		{
			int nextBmp = self->BmpIndex - 1;
			if (nextBmp < 0)
				nextBmp = 0;
			TBumper_Message((TPinballComponent *)self, MC_TBumperSetBmpIndex, (float)nextBmp);
			break;
		}
	case MC_PlayerChanged:
		{
			TBumper_player_backup *playerPtr = &self->PlayerData[self->PinballTable->CurrentPlayer];
			playerPtr->BmpIndex = self->BmpIndex;
			playerPtr->MessageField = self->MessageField;

			playerPtr = &self->PlayerData[(int)FFLOOR(value)];
			self->BmpIndex = playerPtr->BmpIndex;
			self->MessageField = playerPtr->MessageField;
			TBumper_Message((TPinballComponent *)self, MC_TBumperSetBmpIndex, (float)self->BmpIndex);
			break;
		}
	case MC_Reset:
		{
			int i;
			if (self->Timer)
			{
				timer_kill(self->Timer);
				TBumper_TimerExpired(self->Timer, self);
			}
			self->BmpIndex = 0;
			self->MessageField = 0;
			for (i = 0; i < 4; i++)
			{
				self->PlayerData[i].BmpIndex = 0;
				self->PlayerData[i].MessageField = 0;
			}
			TBumper_TimerExpired(0, self);
			break;
		}
	default:
		break;
	}

	return 0;
}

void TBumper_Collision(TCollisionComponent *comp, TBall *ball, vector2 *nextPosition, vector2 *direction,
                       float distance, TEdgeSegment *edge)
{
	TBumper *self = (TBumper *)comp;
	(void)distance;
	(void)edge;

	if (TCollisionComponent_DefaultColl((TCollisionComponent *)self, ball, nextPosition, direction))
	{
		TBumper_Fire(self);
		control_handler(MC_ControlCollision, (TPinballComponent *)self);
	}
}

void TBumper_TimerExpired(int timerId, void *caller)
{
	TBumper *bump = (TBumper *)caller;
	(void)timerId;
	TPinballComponent_SpriteSet((TPinballComponent *)bump, bump->BmpIndex * 2);
	bump->Timer = 0;
	bump->Threshold = bump->OriginalThreshold;
}

void TBumper_Fire(TBumper *self)
{
	TPinballComponent_SpriteSet((TPinballComponent *)self, 2 * self->BmpIndex + 1);
	self->Timer = timer_set(self->TimerTime, self, TBumper_TimerExpired);
	self->Threshold = 1000000000.0;
}
