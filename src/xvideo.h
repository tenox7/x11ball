/* xvideo.h - puts the game picture (ColorRgba pixels) into an X window, for
   any visual: TrueColor, DirectColor, PseudoColor, StaticColor, GrayScale,
   StaticGray, and 1-bit mono (dithered). ANSI C89 and Xlib only. */

#ifndef XVIDEO_H
#define XVIDEO_H

#include <X11/Xlib.h>
#include "config.h"

/* Opens the image of width x height game pixels, each shown as scale x scale
   screen pixels. privateCmap: a colormap of its own on a PseudoColor screen.
   mono: 1-bit dithered output on any screen. Gives the visual, depth and
   colormap for the window. Returns 0 on success. */
int xv_init(Display *dpy, int screen, int width, int height, int scale,
            int privateCmap, int mono, Visual **visual, int *depth, Colormap *cmap);

/* Converts the rectangle x, y, w, h (game pixels) of pix and puts it into
   the window. pix has stride pixels per row. */
void xv_put(Display *dpy, Drawable win, GC gc, const u32 *pix, int stride,
            int x, int y, int w, int h);

void xv_shutdown(Display *dpy);

#endif
