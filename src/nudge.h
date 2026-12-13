/* nudge.h - table bumps (nudge). ANSI C89. From nudge.h / nudge.cpp. */

#ifndef NUDGE_H
#define NUDGE_H

#include "types.h"

/* class nudge. The private _nudge and timer are static in nudge.c. */
void nudge_un_nudge_right(int timerId, void *caller);
void nudge_un_nudge_left(int timerId, void *caller);
void nudge_un_nudge_up(int timerId, void *caller);
void nudge_nudge_right(void);
void nudge_nudge_left(void);
void nudge_nudge_up(void);

extern int nudge_nudged_left;
extern int nudge_nudged_right;
extern int nudge_nudged_up;
extern float nudge_nudge_count;

#endif
