/* fullscrn.c - the table resolution, full screen, and the scale of the table in the window. Converted from fullscrn.cpp of SpaceCadetPinball. */

#include "fullscrn.h"

#include <assert.h>

#include "options.h"
#include "pb.h"
#include "plat.h"
#include "render.h"


int fullscrn_screen_mode;
int fullscrn_display_changed;

static int fullscrn_resolution = 0;
const resolution_info fullscrn_resolution_array[3] =
{
	{640, 480, 600, 416, 501},
	{800, 600, 752, 520, 502},
	{1024, 768, 960, 666, 503},
};
float fullscrn_ScaleX = 1;
float fullscrn_ScaleY = 1;
int fullscrn_OffsetX = 0;
int fullscrn_OffsetY = 0;

/* The client area size of the window, from fullscrn_SetWindowSize (C++:
   GetClientRect of winmain::MainWindow). 0: not known yet. */
static int fullscrn_window_width = 0;
static int fullscrn_window_height = 0;

static int fullscrn_enableFullscreen(void);
static int fullscrn_disableFullscreen(void);

void fullscrn_init(void)
{
	fullscrn_window_size_changed();
}

void fullscrn_shutdown(void)
{
	if (fullscrn_display_changed)
		fullscrn_set_screen_mode(0);
}

int fullscrn_set_screen_mode(int isFullscreen)
{
	int result = isFullscreen;
	if (isFullscreen == fullscrn_screen_mode)
		return result;
	fullscrn_screen_mode = isFullscreen;
	if (isFullscreen)
	{
		fullscrn_enableFullscreen();
		result = 1;
	}
	else
	{
		fullscrn_disableFullscreen();
		result = 1;
	}
	return result;
}

/* Full screen: the front end makes its window cover the screen
   (plat_set_fullscreen), then gives the new size. */
static int fullscrn_enableFullscreen(void)
{
	if (!fullscrn_display_changed)
	{
		plat_set_fullscreen(1);
		fullscrn_display_changed = 1;
		return 1;
	}
	return 0;
}

static int fullscrn_disableFullscreen(void)
{
	if (fullscrn_display_changed)
	{
		plat_set_fullscreen(0);
		fullscrn_display_changed = 0;
	}

	return 0;
}

void fullscrn_activate(int flag)
{
	if (fullscrn_screen_mode)
	{
		if (!flag)
		{
			fullscrn_set_screen_mode(0);
		}
	}
}

int fullscrn_GetResolution(void)
{
	return fullscrn_resolution;
}

void fullscrn_SetResolution(int value)
{
	if (!pb_FullTiltMode || pb_FullTiltDemoMode)
		value = 0;
	assert(value >= 0 && value <= 2); /* "Resolution value out of bounds" */
	fullscrn_resolution = value;
}

int fullscrn_GetMaxResolution(void)
{
	return pb_FullTiltMode && !pb_FullTiltDemoMode ? 2 : 0;
}

void fullscrn_window_size_changed(void)
{
	int width, height;
	const resolution_info *res;
	int offset2X, offset2Y;

	/* The menu bar is not in the client area, so the full client area is for the table. */
	width = fullscrn_window_width;
	height = fullscrn_window_height;
	if (width <= 0 || height <= 0)
		return; /* The window is minimized, or its size is not known yet. */

	res = &fullscrn_resolution_array[fullscrn_resolution];
	fullscrn_ScaleX = (float)width / res->TableWidth;
	fullscrn_ScaleY = (float)height / res->TableHeight;
	fullscrn_OffsetX = fullscrn_OffsetY = 0;
	offset2X = 0;
	offset2Y = 0;

	if (options_Options.IntegerScaling)
	{
		fullscrn_ScaleX = fullscrn_ScaleX < 1 ? fullscrn_ScaleX : FFLOOR(fullscrn_ScaleX);
		fullscrn_ScaleY = fullscrn_ScaleY < 1 ? fullscrn_ScaleY : FFLOOR(fullscrn_ScaleY);
	}

	if (options_Options.UniformScaling)
	{
		fullscrn_ScaleY = fullscrn_ScaleX = min_f(fullscrn_ScaleX, fullscrn_ScaleY);
	}

	offset2X = (int)FFLOOR(width - res->TableWidth * fullscrn_ScaleX);
	offset2Y = (int)FFLOOR(height - res->TableHeight * fullscrn_ScaleY);
	fullscrn_OffsetX = offset2X / 2;
	fullscrn_OffsetY = offset2Y / 2;

	/* C++: render::SetDestination(OffsetX, OffsetY, width - offset2X, height - offset2Y),
	   which made the whole picture dirty. */
	render_SetFullDirty();
}

void fullscrn_SetWindowSize(int width, int height)
{
	fullscrn_window_width = width;
	fullscrn_window_height = height;
	fullscrn_window_size_changed();
}
