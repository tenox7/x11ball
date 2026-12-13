/* fullscrn.h - the table resolution, full screen, and the scale of the
   table in the window. ANSI C89. From fullscrn.h / fullscrn.cpp.

   The Win32 window code is gone. The front end gives the size of the
   window with fullscrn_SetWindowSize, then reads ScaleX, ScaleY, OffsetX
   and OffsetY to draw the vscreen. */

#ifndef FULLSCRN_H
#define FULLSCRN_H

#include "types.h"

struct resolution_info
{
	i16 ScreenWidth;
	i16 ScreenHeight;
	i16 TableWidth;
	i16 TableHeight;
	i16 ResolutionMenuId;
};

/* class fullscrn. The private resolution is static in fullscrn.c. */
extern int fullscrn_screen_mode;
extern int fullscrn_display_changed;
extern const resolution_info fullscrn_resolution_array[3];
extern float fullscrn_ScaleX;
extern float fullscrn_ScaleY;
extern int fullscrn_OffsetX;
extern int fullscrn_OffsetY;

void fullscrn_init(void);
void fullscrn_shutdown(void);
/* Calls plat_set_fullscreen when the mode changes. */
int fullscrn_set_screen_mode(int isFullscreen);
void fullscrn_activate(int flag);
int fullscrn_GetResolution(void);
void fullscrn_SetResolution(int value);
int fullscrn_GetMaxResolution(void);
/* Computes ScaleX, ScaleY, OffsetX, OffsetY from the last window size (as
   C++ did from the client area), then render_SetFullDirty(). Nothing when
   the size is not known yet or is 0. */
void fullscrn_window_size_changed(void);
/* New: the front end gives the client area size of its window (at start
   and when it changes); this stores it and calls window_size_changed. */
void fullscrn_SetWindowSize(int width, int height);

#endif
