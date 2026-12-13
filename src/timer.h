/* timer.h - the game timers, in pb_time_ticks (milliseconds). ANSI C89.
   From timer.h / timer.cpp. */

#ifndef TIMER_H
#define TIMER_H

#include "types.h"

/* void (*)(int timerId, void *caller) */
typedef void (*timer_callback)(int timerId, void *caller);

struct timer_struct
{
	int TargetTime;
	void *Caller;
	timer_callback Callback;
	timer_struct *NextTimer;
	int TimerId;
};

/* class timer. The private SetCount, ActiveList, MaxCount, Count, FreeList
   and TimerBuffer are static in timer.c. */
int timer_init(int count);
void timer_uninit(void);
/* kill(int timerId) */
int timer_kill(int timerId);
/* kill(void (*callback)(int, void*)): all timers with this callback */
int timer_kill_cb(timer_callback callback);
int timer_set(float time, void *caller, timer_callback callback);
int timer_check(void);

#endif
