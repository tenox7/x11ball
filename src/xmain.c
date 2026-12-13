/* xmain.c - the X11 front end of X11BALL: the window, the keys and the
   mouse, the clock, and the drawing of the vscreen. ANSI C89 and Xlib.

     x11ball [-display DISPLAY] [-data DIR] [-scale N] [-mono] [-private]
             [-colors N] [-gamma G] [-demo] [-noaudio] [-reset] [-ini FILE]

   The game data (PINBALL.DAT and the others) is searched in -data DIR,
   then in $X11BALL_DATA (on VMS the logical name X11BALL_DATA), then in
   the current directory. */

#include "config.h"
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <time.h>
#include "util.h"
#include "fullscrn.h"
#include "game.h"
#include "gdrv.h"
#include "options.h"
#include "pb.h"
#include "plat.h"
#include "render.h"
#include "tpbtable.h"
#include "ostime.h"
#include "xvideo.h"
#include "xmenu.h"
#include "highscor.h"
#include "translat.h"

static Display *dpy;
static Window win;
static GC gc;
static Atom wmDelete;
static int quitFlag;
static int scale = 1;
static int vw, vh;
static u32 *shiftBuf;
static int shiftedLast;
static int mouseX, mouseY;
static char title[128] = "X11BALL";
static int menuH;      /* the height of the menu bar, 0 when hidden */
static int clockReset; /* a menu or a box was open: its time does not count */

/* plat.h */

void plat_message_box(const char *caption, const char *text)
{
	if (dpy && win && xm_ready())
	{
		xm_message(caption, text);
		clockReset = 1;
	}
	else
		fprintf(stderr, "x11ball: %s: %s\n", caption, text);
}

int plat_confirm(const char *caption, const char *text)
{
	(void)caption;
	(void)text;
	return 1;
}

void plat_set_title(const char *text)
{
	strncpy(title, text, sizeof title - 1);
	title[sizeof title - 1] = 0;
	if (dpy && win)
		XStoreName(dpy, win, title);
}

/* position -1: shows the table. A new high score: the name is the login
   name. */
int plat_high_score_dialog(int position, char *name, int nameSize, int score)
{
	const char *user = getenv("USER");
	char text[5 * 48], *p = text;
	int i;
	(void)score;
	if (position < 0)
	{
		for (i = 0; i < 5; i++)
		{
			if (high_score_highscore_table[i].Score > 0)
				sprintf(p, "%d.  %.30s\t%d\n", i + 1, high_score_highscore_table[i].Name,
				        high_score_highscore_table[i].Score);
			else
				sprintf(p, "%d.\t\n", i + 1);
			p += strlen(p);
		}
		plat_message_box(translations_GetTranslation(Msg_HIGHSCORES_Caption), text);
		return 1;
	}
	if (!user || !*user)
		user = getenv("LOGNAME");
	if (!user || !*user)
		user = "Player";
	strncpy(name, user, nameSize - 1);
	name[nameSize - 1] = 0;
	return 1;
}

void plat_request_quit(void)
{
	quitFlag = 1;
}

void plat_set_fullscreen(int on)
{
	(void)on;
}

/* X KeySym to the key codes of options.h. 0: not a key of the game. */
static int map_key(KeySym ks)
{
	if (ks >= XK_a && ks <= XK_z)
		return (int)(ks - XK_a + 'A');
	if (ks >= XK_space && ks <= XK_asciitilde)
		return (int)ks;
	if (ks >= XK_F1 && ks <= XK_F12)
		return (int)(X11B_KEY_F1 + (ks - XK_F1));
	switch (ks)
	{
	case XK_BackSpace: return X11B_KEY_BACKSPACE;
	case XK_Tab: return X11B_KEY_TAB;
	case XK_Return: return X11B_KEY_RETURN;
	case XK_KP_Enter: return X11B_KEY_RETURN;
	case XK_Escape: return X11B_KEY_ESCAPE;
	case XK_Delete: return X11B_KEY_DELETE;
	case XK_Up: return X11B_KEY_UP;
	case XK_Down: return X11B_KEY_DOWN;
	case XK_Left: return X11B_KEY_LEFT;
	case XK_Right: return X11B_KEY_RIGHT;
	case XK_Insert: return X11B_KEY_INSERT;
	case XK_Home: return X11B_KEY_HOME;
	case XK_End: return X11B_KEY_END;
	case XK_Prior: return X11B_KEY_PAGEUP;
	case XK_Next: return X11B_KEY_PAGEDOWN;
	case XK_Shift_L: return X11B_KEY_SHIFT_L;
	case XK_Shift_R: return X11B_KEY_SHIFT_R;
	case XK_Control_L: return X11B_KEY_CONTROL_L;
	case XK_Control_R: return X11B_KEY_CONTROL_R;
	case XK_Alt_L: return X11B_KEY_ALT_L;
	case XK_Alt_R: return X11B_KEY_ALT_R;
	default: return 0;
	}
}

/* The table part of the vscreen moved by the nudge offset, the side bar
   in its place: as ScaleShifted of the C++ game. */
static void draw_shifted(void)
{
	gdrv_bitmap8 *vs = render_vscreen;
	int sep = vs->Width, x, y, sx, sy;
	u32 *dst;
	const u32 *src;

	if (pb_MainTable && pb_MainTable->Width > 0)
		sep = min_i(pb_MainTable->Width, vs->Width);
	for (y = 0; y < vh; y++)
	{
		dst = shiftBuf + y * vw;
		sy = y - render_offset_y;
		for (x = 0; x < sep; x++)
		{
			sx = x - render_offset_x;
			dst[x] = sy >= 0 && sy < vh && sx >= 0 && sx < sep ? vs->BmpBufPtr1[sy * vs->Stride + sx] : 0;
		}
		src = vs->BmpBufPtr1 + y * vs->Stride;
		for (x = sep; x < vw; x++)
			dst[x] = src[x];
	}
	xv_put(dpy, win, gc, shiftBuf, vw, 0, 0, vw, vh);
}

static void present(void);

/* The whole window again: the game picture and the menu bar. */
static void repaint(void)
{
	render_SetFullDirty();
	present();
	if (menuH)
		xm_draw_bar();
}

static const char keysText[] =
	"Flippers\tZ and /\n"
	"Plunger\tSpace\n"
	"Bump the table\tX, . and Up\n"
	"New game\tF2\n"
	"Pause\tF3\n"
	"Menu bar\tF9\n"
	"Quit\tEsc";

/* Shows the menu bar (on) or hides it, and makes the window fit. */
static void set_menu(int on)
{
	XSizeHints *hints;
	int h = on && xm_ready() ? xm_height() : 0;
	menuH = h;
	xv_set_offset(h);
	hints = XAllocSizeHints();
	if (hints)
	{
		hints->flags = PMinSize | PMaxSize;
		hints->min_width = hints->max_width = vw * scale;
		hints->min_height = hints->max_height = vh * scale + h;
		XSetWMNormalHints(dpy, win, hints);
		XFree((void *)hints); /* char * in old Xlib.h */
	}
	XResizeWindow(dpy, win, vw * scale, vh * scale + h);
	render_SetFullDirty();
}

static void present(void)
{
	gdrv_bitmap8 *vs = render_vscreen;
	int shifted = render_offset_x != 0 || render_offset_y != 0, i;
	render_rect *r;

	if (shifted || shiftedLast)
		render_SetFullDirty();
	shiftedLast = shifted;
	if (render_FullDirty)
	{
		if (shifted)
			draw_shifted();
		else
			xv_put(dpy, win, gc, vs->BmpBufPtr1, vs->Stride, 0, 0, vw, vh);
	}
	else
		for (i = 0; i < render_DirtyCount; i++)
		{
			r = &render_DirtyRects[i];
			xv_put(dpy, win, gc, vs->BmpBufPtr1, vs->Stride, r->left, r->top,
			       r->right - r->left, r->bottom - r->top);
		}
	render_ClearDirty();
}

/* A KeyRelease followed at once by a KeyPress of the same key is the
   auto-repeat of the X server: both are skipped. */
static int is_repeat(XEvent *ev)
{
	XEvent next;
	if (ev->type != KeyRelease || !XEventsQueued(dpy, QueuedAfterReading))
		return 0;
	XPeekEvent(dpy, &next);
	if (next.type == KeyPress && next.xkey.keycode == ev->xkey.keycode &&
	    next.xkey.time - ev->xkey.time < 2)
	{
		XNextEvent(dpy, &next);
		return 1;
	}
	return 0;
}

static int map_button(unsigned int button)
{
	switch (button)
	{
	case Button1: return MouseButtonLeft;
	case Button2: return MouseButtonMiddle;
	case Button3: return MouseButtonRight;
	default: return 0;
	}
}

static void handle_event(XEvent *ev)
{
	int key, button;
	switch (ev->type)
	{
	case Expose:
		if (ev->xexpose.count == 0)
		{
			render_SetFullDirty();
			if (menuH)
				xm_draw_bar();
		}
		break;
	case KeyPress:
		key = map_key(XLookupKeysym(&ev->xkey, 0));
		if (key)
			game_key_down(key);
		break;
	case KeyRelease:
		if (is_repeat(ev))
			break;
		key = map_key(XLookupKeysym(&ev->xkey, 0));
		if (key)
			game_key_up(key);
		break;
	case ButtonPress:
		if (ev->xbutton.y < menuH)
		{
			if (ev->xbutton.button == Button1)
			{
				button = xm_press(ev->xbutton.x, ev->xbutton.y);
				clockReset = 1;
				if (button == XM_KEYS)
					xm_message("Keys", keysText);
				else if (button)
					game_menu_command(button);
			}
			break;
		}
		mouseX = ev->xbutton.x;
		mouseY = ev->xbutton.y - menuH;
		button = map_button(ev->xbutton.button);
		if (button && game_mouse_down(button, mouseX / scale, mouseY / scale))
			XGrabPointer(dpy, win, False, ButtonReleaseMask | PointerMotionMask,
			             GrabModeAsync, GrabModeAsync, win, None, CurrentTime);
		break;
	case ButtonRelease:
		button = map_button(ev->xbutton.button);
		if (button)
			game_mouse_up(button);
		if (button == MouseButtonLeft)
			XUngrabPointer(dpy, CurrentTime);
		break;
	case MotionNotify:
		mouseX = ev->xmotion.x;
		mouseY = ev->xmotion.y - menuH;
		break;
	case FocusIn:
	case FocusOut:
		/* As SDL: a grab of the window manager (a move, a global key) and
		   the focus events for the pointer do not change the focus. */
		if (ev->xfocus.mode == NotifyGrab || ev->xfocus.mode == NotifyUngrab ||
		    ev->xfocus.detail == NotifyInferior || ev->xfocus.detail == NotifyPointer)
			break;
		game_focus(ev->type == FocusIn);
		break;
	case ClientMessage:
		if ((Atom)ev->xclient.data.l[0] == wmDelete)
			quitFlag = 1;
		break;
	default:
		break;
	}
}

static void usage(void)
{
	fprintf(stderr, "usage: x11ball [-display DISPLAY] [-data DIR] [-scale N] [-mono] [-private]\n"
	                "               [-colors N] [-gamma G] [-demo] [-noaudio] [-reset] [-ini FILE]\n");
}

/* The gamma the system adds to the screen: IRIX brightens it (1.7 by
   default), so the colors are darkened by as much. 1.0 elsewhere. */
static double system_gamma(void)
{
#ifdef __sgi
	FILE *f = fopen("/etc/config/system.glGammaVal", "r");
	double g = 0.0;
	if (f)
	{
		if (fscanf(f, "%lf", &g) != 1)
			g = 0.0;
		fclose(f);
	}
	if (g > 0.1 && g < 10.0)
		return g;
#endif
	return 1.0;
}

/* The data directory, with the separator at the end (none on VMS). */
static void data_dir(const char *arg, char *dir, int size)
{
	const char *src = arg;
	int len;
	if (!src || !*src)
		src = getenv("X11BALL_DATA");
	if (!src)
		src = "";
	strncpy(dir, src, size - 2);
	dir[size - 2] = 0;
	len = (int)strlen(dir);
#ifndef __VMS
	if (len && dir[len - 1] != '/')
		strcat(dir, "/");
#else
	/* A logical name: X11BALL_DATA: */
	if (len && dir[len - 1] != ']' && dir[len - 1] != ':' && dir[len - 1] != '>')
		strcat(dir, ":");
#endif
}

int main(int argc, char *argv[])
{
	const char *display = NULL, *dataArg = NULL, *iniPath = NULL;
	char dataDir[512], iniBuf[512];
	int mono = 0, privateCmap = 0, flags = 0, i, depth, screen, waitMs, wx, wy;
	Visual *visual;
	Colormap cmap;
	XSetWindowAttributes attr;
	XClassHint classHint;
	XWMHints *wmHints;
	XGCValues gcv;
	XEvent ev;
	double now, lastUpdate, lastDraw, drawTime, gammaArg = 0.0;
	float dt;

	for (i = 1; i < argc; i++)
	{
		if (!strcmp(argv[i], "-display") && i + 1 < argc)
			display = argv[++i];
		else if (!strcmp(argv[i], "-data") && i + 1 < argc)
			dataArg = argv[++i];
		else if (!strcmp(argv[i], "-scale") && i + 1 < argc)
			scale = atoi(argv[++i]);
		else if (!strcmp(argv[i], "-ini") && i + 1 < argc)
			iniPath = argv[++i];
		else if (!strcmp(argv[i], "-gamma") && i + 1 < argc)
			gammaArg = atof(argv[++i]);
		else if (!strcmp(argv[i], "-colors") && i + 1 < argc)
			xv_set_colors(atoi(argv[++i]));
		else if (!strcmp(argv[i], "-mono"))
			mono = 1;
		else if (!strcmp(argv[i], "-private"))
			privateCmap = 1;
		else if (!strcmp(argv[i], "-demo"))
			flags |= GAME_DEMO;
		else if (!strcmp(argv[i], "-noaudio"))
			flags |= GAME_NOAUDIO;
		else if (!strcmp(argv[i], "-reset"))
			flags |= GAME_RESET;
		else
		{
			usage();
			return 2;
		}
	}
	if (scale < 1 || scale > 4)
		scale = 1;

	dpy = XOpenDisplay(display);
	if (!dpy)
	{
		fprintf(stderr, "x11ball: cannot open display %s\n", XDisplayName(display));
		return 1;
	}
	screen = DefaultScreen(dpy);

	if (!iniPath)
	{
#ifdef __VMS
		iniPath = "SYS$LOGIN:X11BALL.INI";
#else
		const char *home = getenv("HOME");
		if (home && strlen(home) < sizeof iniBuf - 16)
		{
			sprintf(iniBuf, "%s/.x11ball.ini", home);
			iniPath = iniBuf;
		}
#endif
	}
	game_set_startup(iniPath, flags);
	rand_seed((unsigned long)time(NULL));
	data_dir(dataArg, dataDir, sizeof dataDir);
	if (game_init(dataDir))
		return 1;

	vw = render_vscreen->Width;
	vh = render_vscreen->Height;
	shiftBuf = (u32 *)xmalloc((size_t)vw * vh * sizeof(u32));
	xv_set_gamma(gammaArg > 0.0 ? gammaArg : system_gamma());
	if (xv_init(dpy, screen, vw, vh, scale, privateCmap, mono, &visual, &depth, &cmap))
	{
		fprintf(stderr, "x11ball: cannot make the image for this display\n");
		return 1;
	}

	attr.background_pixel = BlackPixel(dpy, screen);
	attr.border_pixel = BlackPixel(dpy, screen);
	attr.colormap = cmap;
	attr.event_mask = ExposureMask | KeyPressMask | KeyReleaseMask | ButtonPressMask |
		ButtonReleaseMask | PointerMotionMask | FocusChangeMask | StructureNotifyMask;
	win = XCreateWindow(dpy, RootWindow(dpy, screen), 0, 0, vw * scale, vh * scale, 0, depth,
	                    InputOutput, visual,
	                    CWBackPixel | CWBorderPixel | CWColormap | CWEventMask, &attr);
	gcv.foreground = WhitePixel(dpy, screen);
	gcv.background = BlackPixel(dpy, screen);
	gcv.graphics_exposures = False;
	gc = XCreateGC(dpy, win, GCForeground | GCBackground | GCGraphicsExposures, &gcv);
	/* The menu bar: black and white on a 1-bit or 16-color screen. */
	xm_init(dpy, win, screen, cmap, mono || visual->map_entries <= 64, repaint, handle_event);
	set_menu(options_Options.ShowMenu);
	classHint.res_name = "x11ball";
	classHint.res_class = "X11ball";
	XSetClassHint(dpy, win, &classHint);
	/* OpenLook and some other window managers give the keyboard only to a
	   window that asks for it. */
	wmHints = XAllocWMHints();
	if (wmHints)
	{
		wmHints->flags = InputHint | StateHint;
		wmHints->input = True;
		wmHints->initial_state = NormalState;
		XSetWMHints(dpy, win, wmHints);
		XFree((void *)wmHints);
	}
	XStoreName(dpy, win, title);
	wmDelete = XInternAtom(dpy, "WM_DELETE_WINDOW", False);
	XSetWMProtocols(dpy, win, &wmDelete, 1);
	XMapWindow(dpy, win);

	fullscrn_SetWindowSize(vw, vh);
	render_SetFullDirty();

	lastUpdate = lastDraw = os_now_ms();
	while (!quitFlag)
	{
		while (!quitFlag && XPending(dpy))
		{
			XNextEvent(dpy, &ev);
			handle_event(&ev);
		}
		os_clear_input(dpy);
		if (quitFlag)
			break;
		if (clockReset)
		{
			lastUpdate = os_now_ms();
			clockReset = 0;
		}
		/* F9 or the Options menu */
		if ((options_Options.ShowMenu ? xm_height() : 0) != menuH)
			set_menu(options_Options.ShowMenu);

		now = os_now_ms();
		if (now - lastUpdate >= game_TargetFrameTime)
		{
			dt = (float)(now - lastUpdate);
			lastUpdate = now;
			/* As the C++ loop: the captured ball follows the pointer at
			   each update, also when the mouse does not move. */
			if (game_mouse_captured &&
			    game_mouse_move(mouseX, mouseY, vw * scale, vh * scale, &wx, &wy))
			{
				XWarpPointer(dpy, None, win, 0, 0, 0, 0, wx, wy + menuH);
				mouseX = wx;
				mouseY = wy;
			}
			game_frame(dt > 100.0f ? 100.0f : dt);
			if (game_run_dialogs())
				lastUpdate = os_now_ms();
			drawTime = game_TargetFrameTime * game_UpdateToFrameRatio;
			if (now - lastDraw >= drawTime - 0.5)
			{
				present();
				XFlush(dpy);
				lastDraw = now;
			}
		}
		waitMs = (int)(lastUpdate + game_TargetFrameTime - os_now_ms());
		if (waitMs > 0)
			os_wait(dpy, waitMs);
	}

	game_shutdown();
	xv_shutdown(dpy);
	XCloseDisplay(dpy);
	return 0;
}
