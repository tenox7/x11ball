/* timer.c - the game timers, in pb_time_ticks. Converted from timer.cpp of SpaceCadetPinball. */

#include "timer.h"

#include "pb.h"

static int timer_SetCount;
static timer_struct *timer_ActiveList;
static int timer_MaxCount;
static int timer_Count;
static timer_struct *timer_FreeList;
static timer_struct *timer_TimerBuffer;

int timer_init(int count)
{
	int index;
	timer_struct *buf = (timer_struct *)xmalloc(sizeof(timer_struct) * count);
	timer_TimerBuffer = buf;
	if (!buf)
		return 1;
	timer_Count = 0;
	timer_MaxCount = count;
	timer_SetCount = 1;

	for (index = 0; index < count - 1; index++)
		buf[index].NextTimer = &buf[index + 1];
	buf[count - 1].NextTimer = NULL;

	timer_ActiveList = NULL;
	timer_FreeList = buf;
	return 0;
}

void timer_uninit(void)
{
	free(timer_TimerBuffer);
	timer_TimerBuffer = NULL;
}

int timer_kill(int timerId)
{
	timer_struct *current = timer_ActiveList;
	int index = 0;
	timer_struct *prev = NULL;
	if (timer_Count <= 0)
		return 0;
	while (timerId != current->TimerId)
	{
		++index;
		prev = current;
		current = current->NextTimer;
		if (index >= timer_Count)
			return 0;
	}
	if (prev)
		prev->NextTimer = current->NextTimer;
	else
		timer_ActiveList = current->NextTimer;

	--timer_Count;
	current->NextTimer = timer_FreeList;
	timer_FreeList = current;
	return timerId;
}

int timer_kill_cb(timer_callback callback)
{
	int count = 0;
	int index;
	timer_struct *current = timer_ActiveList, *prev = NULL;
	for (index = 0; index < timer_Count; index++)
	{
		if (current->Callback == callback)
		{
			count++;
			if (prev)
				prev->NextTimer = current->NextTimer;
			else
				timer_ActiveList = current->NextTimer;
			current->NextTimer = timer_FreeList;
			timer_FreeList = current;
			if (--timer_Count == index)
				break;
			current = current->NextTimer;
		}
		else
		{
			prev = current;
			current = current->NextTimer;
		}
	}

	return count;
}

int timer_set(float time, void *caller, timer_callback callback)
{
	timer_struct *timer;
	timer_struct *prev;
	timer_struct *current;
	int targetTime;
	int index;

	if (timer_Count >= timer_MaxCount)
		return 0;

	timer = timer_FreeList;
	timer_FreeList = timer->NextTimer;
	timer->NextTimer = NULL;

	prev = timer_ActiveList;
	current = timer_ActiveList;

	targetTime = pb_time_ticks + (int)(time * 1000.0f);
	for (index = 0; index < timer_Count && targetTime >= current->TargetTime; ++index)
	{
		prev = current;
		current = current->NextTimer;
	}

	if (current != prev)
	{
		timer->NextTimer = prev->NextTimer;
		prev->NextTimer = timer;
	}
	else
	{
		timer->NextTimer = timer_ActiveList;
		timer_ActiveList = timer;
	}

	timer->Caller = caller;
	timer->Callback = callback;
	timer->TimerId = timer_SetCount;
	timer->TargetTime = targetTime;
	timer_Count++;

	timer_SetCount++;
	if (timer_SetCount <= 0)
		timer_SetCount = 1;
	return timer->TimerId;
}

int timer_check(void)
{
	timer_struct *current = timer_ActiveList;
	int index = 0;
	if (timer_ActiveList)
	{
		while (pb_time_ticks >= current->TargetTime)
		{
			--timer_Count;
			/* Advance active list, move current to free */
			timer_ActiveList = current->NextTimer;
			current->NextTimer = timer_FreeList;
			timer_FreeList = current;
			if (current->Callback != NULL)
				current->Callback(current->TimerId, current->Caller);

			current = timer_ActiveList;
			++index;
			if (index > 1)
				break;
			if (!current)
				return index;
		}
		while (current && pb_time_ticks >= current->TargetTime + 100)
		{
			--timer_Count;
			timer_ActiveList = current->NextTimer;
			current->NextTimer = timer_FreeList;
			timer_FreeList = current;
			if (current->Callback != NULL)
				current->Callback(current->TimerId, current->Caller);

			current = timer_ActiveList;
			++index;
		}
	}
	return index;
}
