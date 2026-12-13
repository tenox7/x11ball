/* ostime.c - the clock, and a wait for X input or the time. Unix and VMS.
   ANSI C89. */

#include <stddef.h>
#include <X11/Xlib.h>
#include "ostime.h"

#ifdef __VMS

#include <starlet.h>

int lib$get_ef();

/* Milliseconds from sys$gettim (100 ns units since 1858). */
double os_now_ms(void)
{
	unsigned int q[2];
	sys$gettim(q);
	return (q[1] * 4294967296.0 + q[0]) / 10000.0;
}

/* VMS Xlib sets the event flag of the connection when input comes. The
   timer has its own flag in the same cluster, so one wait gets both. */
void os_wait(Display *dpy, int ms)
{
	static unsigned int tefn;
	unsigned int xefn = (unsigned int)ConnectionNumber(dpy);
	int delta[2];
	int both;

	if (ms <= 0)
		return;
	if (!tefn && !(lib$get_ef(&tefn) & 1))
		tefn = 0xFFFF;
	if (tefn == 0xFFFF)
		return;
	both = xefn > 0 && xefn < 128 && xefn / 32 == tefn / 32;
	if (!both && ms > 20)
		ms = 20;
	delta[0] = -ms * 10000;
	delta[1] = -1;
	sys$clref(tefn);
	sys$setimr(tefn, delta, 0, 4711, 0);
	if (both)
		sys$wflor(tefn, (1 << (tefn % 32)) | (1 << (xefn % 32)));
	else
		sys$waitfr(tefn);
	sys$cantim(4711, 0);
}

void os_clear_input(Display *dpy)
{
	unsigned int xefn = (unsigned int)ConnectionNumber(dpy);
	if (xefn > 0 && xefn < 128)
		sys$clref(xefn);
}

#else

#include <sys/types.h>
#include <sys/time.h>
#ifdef X11B_SELECT_H
#include <sys/select.h>
#endif
#include <string.h> /* memset, for FD_ZERO */
#ifdef _AIX
#include <strings.h> /* bzero, for FD_ZERO */
#endif

double os_now_ms(void)
{
	struct timeval tv;
	gettimeofday(&tv, NULL);
	return tv.tv_sec * 1000.0 + tv.tv_usec / 1000.0;
}

void os_wait(Display *dpy, int ms)
{
	fd_set fds;
	struct timeval tv;
	int fd = ConnectionNumber(dpy);

	if (ms <= 0)
		return;
	FD_ZERO(&fds);
	FD_SET(fd, &fds);
	tv.tv_sec = ms / 1000;
	tv.tv_usec = (ms % 1000) * 1000;
	/* void *: HP-UX 9 declares the sets as int *, others as fd_set *. */
	select(fd + 1, (void *)&fds, NULL, NULL, &tv);
}

void os_clear_input(Display *dpy)
{
	(void)dpy;
}

#endif
