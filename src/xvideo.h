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

/* Darkens the colors to the power g before they go to the screen, for a
   system that brightens them, such as IRIX (system gamma 1.7). 1.0: no
   change. Call it before xv_init. */
void xv_set_gamma(double g);

/* The most colormap cells to take on a shared colormap of 256 cells or
   less (64 if not called), so the desktop keeps the others. Call it before
   xv_init. */
void xv_set_colors(int n);

/* Draws the picture y pixels lower in the window (under the menu bar). */
void xv_set_offset(int y);

void xv_shutdown(Display *dpy);

#endif
