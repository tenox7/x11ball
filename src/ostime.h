/* ostime.h - the clock, and a wait for X input or the time. */

#ifndef OSTIME_H
#define OSTIME_H

/* Milliseconds from some fixed time. */
double os_now_ms(void);

/* Waits up to ms milliseconds, or until X input comes. */
void os_wait(Display *dpy, int ms);

/* After the X events are read: VMS clears the event flag of the connection. */
void os_clear_input(Display *dpy);

#endif
