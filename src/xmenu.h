/* xmenu.h - the menu bar (Game, Options, Help) and the message boxes of
   X11BALL. Drawn with Xlib in the game window, over the game picture: no
   toolkit and no other windows. ANSI C89. */

#ifndef XMENU_H
#define XMENU_H

#include <X11/Xlib.h>

/* The Keys item of the Help menu (not a Menu1 id). */
#define XM_KEYS 9001

/* Gets a font and the colors for win. fewColors: black and white only (a
   monochrome or 16-color screen). repaint draws the game picture and the
   bar again. other gets the events that come while a menu or a box is
   open and are not for it (focus changes, key releases). Returns 0 when
   the menu is ready. */
int xm_init(Display *dpy, Window win, int screen, Colormap cmap, int fewColors,
            void (*repaint)(void), void (*other)(XEvent *));

/* 1 after a good xm_init. */
int xm_ready(void);

/* The height of the bar in pixels, 0 when the menu is not ready. */
int xm_height(void);

/* Draws the bar at the top of the window. */
void xm_draw_bar(void);

/* A button press at x, y in the bar. Opens the menu there and follows the
   pointer and the keys until a choice. Modal. Returns a Menu1 id, XM_KEYS,
   or 0 for no choice. */
int xm_press(int x, int y);

/* A box with the text and an OK button, in the middle of the window.
   Modal. The text may have '\n'. A line with a '\t' has its second part
   at the right side. */
void xm_message(const char *title, const char *text);

#endif
