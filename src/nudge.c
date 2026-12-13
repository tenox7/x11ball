/* nudge.c - table bumps (nudge). Converted from nudge.cpp of SpaceCadetPinball. */

#include "nudge.h"


#include "pb.h"
#include "render.h"
#include "tball.h"
#include "timer.h"
#include "tpbtable.h"

int nudge_nudged_left;
int nudge_nudged_right;
int nudge_nudged_up;
static int nudge_timer; /* nudge::timer */
float nudge_nudge_count;

static void nudge__nudge(float xDiff, float yDiff);

void nudge_un_nudge_right(int timerId, void *caller)
{
	(void)timerId;
	(void)caller;
	if (nudge_nudged_right)
		nudge__nudge(-2.0, -1.0);
	nudge_nudged_right = 0;
}

void nudge_un_nudge_left(int timerId, void *caller)
{
	(void)timerId;
	(void)caller;
	if (nudge_nudged_left)
		nudge__nudge(2.0, -1.0);
	nudge_nudged_left = 0;
}

void nudge_un_nudge_up(int timerId, void *caller)
{
	(void)timerId;
	(void)caller;
	if (nudge_nudged_up)
		nudge__nudge(0.0, -1.0);
	nudge_nudged_up = 0;
}

void nudge_nudge_right(void)
{
	nudge__nudge(2.0, 1.0);
	if (nudge_timer)
		timer_kill(nudge_timer);
	nudge_timer = timer_set(0.4f, NULL, nudge_un_nudge_right);
	nudge_nudged_right = 1;
}

void nudge_nudge_left(void)
{
	nudge__nudge(-2.0, 1.0);
	if (nudge_timer)
		timer_kill(nudge_timer);
	nudge_timer = timer_set(0.4f, NULL, nudge_un_nudge_left);
	nudge_nudged_left = 1;
}

void nudge_nudge_up(void)
{
	nudge__nudge(0.0, 1.0);
	if (nudge_timer)
		timer_kill(nudge_timer);
	nudge_timer = timer_set(0.4f, NULL, nudge_un_nudge_up);
	nudge_nudged_up = 1;
}

/* nudge::_nudge */
static void nudge__nudge(float xDiff, float yDiff)
{
	vector2 accelMod;
	int i;

	accelMod.X = xDiff * 0.5f;
	accelMod.Y = yDiff * 0.5f;
	for (i = 0; i < pb_MainTable->BallList.count; i++)
	{
		TBall *ball = (TBall *)pb_MainTable->BallList.items[i];
		if (ball->ActiveFlag && !ball->CollisionComp)
		{
			ball->Direction.X = ball->Direction.X * ball->Speed;
			ball->Direction.Y = ball->Direction.Y * ball->Speed;
			maths_vector_add((vector2 *)&ball->Direction, &accelMod);
			ball->Speed = maths_normalize_2d((vector2 *)&ball->Direction);
		}
	}

	render_shift((int)FFLOOR(xDiff + 0.5f), (int)FFLOOR(0.5f - yDiff));
}
