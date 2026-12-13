/* xmenu.c - the menu bar (Game, Options, Help) and the message boxes of
   X11BALL, as in the Windows game. Drawn with Xlib in the game window,
   over the game picture: no toolkit and no other windows, so it works with
   any window manager and on VMS (XUI). ANSI C89. */

#include "config.h"
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include "game.h"
#include "options.h"
#include "translat.h"
#include "xmenu.h"

#define SEP (-1)
#define NMENU 3
#define MAXLINES 24
#define LINELEN 128

typedef struct
{
	int id;           /* Menu1 id, XM_KEYS, SEP, or 0 at the end */
	int msg;          /* the text, when text is NULL */
	const char *text;
	const char *key;  /* the key, at the right side */
} xm_item;

static const xm_item gameMenu[] = {
	{Menu1_New_Game, Msg_Menu1_New_Game, NULL, "F2"},
	{Menu1_Launch_Ball, Msg_Menu1_Launch_Ball, NULL, NULL},
	{Menu1_Pause_Resume_Game, Msg_Menu1_Pause_Resume_Game, NULL, "F3"},
	{SEP, 0, NULL, NULL},
	{Menu1_High_Scores, Msg_Menu1_High_Scores, NULL, NULL},
	{Menu1_Demo, Msg_Menu1_Demo, NULL, NULL},
	{SEP, 0, NULL, NULL},
	{Menu1_Exit, Msg_Menu1_Exit, NULL, NULL},
	{0, 0, NULL, NULL}
};

static const xm_item optMenu[] = {
	{Menu1_OnePlayer, Msg_Menu1_1Player, NULL, NULL},
	{Menu1_TwoPlayers, Msg_Menu1_2Players, NULL, NULL},
	{Menu1_ThreePlayers, Msg_Menu1_3Players, NULL, NULL},
	{Menu1_FourPlayers, Msg_Menu1_4Players, NULL, NULL},
	{SEP, 0, NULL, NULL},
	{Menu1_Show_Menu, Msg_Menu1_ToggleShowMenu, NULL, "F9"},
	{0, 0, NULL, NULL}
};

static const xm_item helpMenu[] = {
	{XM_KEYS, 0, "Keys", NULL},
	{Menu1_About_Pinball, Msg_Menu1_About_Pinball, NULL, NULL},
	{0, 0, NULL, NULL}
};

static const xm_item *menus[NMENU] = {gameMenu, optMenu, helpMenu};
static const int titles[NMENU] = {Msg_Menu1_Game, Msg_Menu1_Options, Msg_Menu1_Help};

static Display *xd;
static Window xw;
static GC xg;
static XFontStruct *xf;
static void (*repaintFn)(void);
static void (*otherFn)(XEvent *);
static int ready, barH, itemH, textH, asc;
static int titleX[NMENU + 1];
static int popX, popY, popW, popH;
static unsigned long cFace, cText, cGray, cSel, cSelText, cLight, cDark;

static int text_w(const char *s, int n)
{
	return XTextWidth(xf, s, n);
}

static void fill(int x, int y, int w, int h, unsigned long color)
{
	XSetForeground(xd, xg, color);
	XFillRectangle(xd, xw, xg, x, y, (unsigned int)w, (unsigned int)h);
}

static void line(int x1, int y1, int x2, int y2, unsigned long color)
{
	XSetForeground(xd, xg, color);
	XDrawLine(xd, xw, xg, x1, y1, x2, y2);
}

static void text(int x, int y, const char *s, int n, unsigned long color)
{
	XSetForeground(xd, xg, color);
	XDrawString(xd, xw, xg, x, y, s, n);
}

/* A raised 3D frame, as Windows 95 draws menus, boxes and buttons. */
static void frame(int x, int y, int w, int h)
{
	line(x, y, x + w - 2, y, cLight);
	line(x, y, x, y + h - 2, cLight);
	line(x + w - 1, y, x + w - 1, y + h - 1, cText);
	line(x, y + h - 1, x + w - 1, y + h - 1, cText);
	line(x + w - 2, y + 1, x + w - 2, y + h - 2, cDark);
	line(x + 1, y + h - 2, x + w - 2, y + h - 2, cDark);
}

static unsigned long get_color(Colormap cmap, int r, int g, int b, unsigned long other)
{
	XColor c;
	c.red = (unsigned short)(r * 257);
	c.green = (unsigned short)(g * 257);
	c.blue = (unsigned short)(b * 257);
	c.flags = DoRed | DoGreen | DoBlue;
	if (XAllocColor(xd, cmap, &c))
		return c.pixel;
	return other;
}

int xm_init(Display *dpy, Window win, int screen, Colormap cmap, int fewColors,
            void (*repaint)(void), void (*other)(XEvent *))
{
	static const char *fonts[] = {
		"-*-helvetica-medium-r-normal--12-*-*-*-*-*-iso8859-1",
		"-*-helvetica-medium-r-normal-*-12-*",
		"6x13",
		"fixed",
		NULL
	};
	unsigned long black = BlackPixel(dpy, screen), white = WhitePixel(dpy, screen);
	XGCValues gcv;
	int i;

	xd = dpy;
	xw = win;
	repaintFn = repaint;
	otherFn = other;
	for (i = 0; fonts[i] && !xf; i++)
		xf = XLoadQueryFont(dpy, fonts[i]);
	if (!xf)
		return 1;
	asc = xf->ascent;
	textH = xf->ascent + xf->descent;
	itemH = textH + 6;
	barH = itemH + 2;
	if (fewColors)
	{
		cFace = cLight = cSelText = white;
		cText = cGray = cSel = cDark = black;
	}
	else
	{
		cText = get_color(cmap, 0, 0, 0, black);
		cLight = cSelText = get_color(cmap, 255, 255, 255, white);
		cFace = get_color(cmap, 192, 192, 192, cLight);
		cGray = cDark = get_color(cmap, 128, 128, 128, cText);
		cSel = get_color(cmap, 0, 0, 128, cText);
	}
	gcv.font = xf->fid;
	gcv.graphics_exposures = False;
	xg = XCreateGC(dpy, win, GCFont | GCGraphicsExposures, &gcv);
	titleX[0] = 2;
	for (i = 0; i < NMENU; i++)
	{
		const char *t = translations_GetTranslation(titles[i]);
		titleX[i + 1] = titleX[i] + text_w(t, (int)strlen(t)) + 16;
	}
	ready = 1;
	return 0;
}

int xm_ready(void)
{
	return ready;
}

int xm_height(void)
{
	return ready ? barH : 0;
}

static void win_size(int *w, int *h)
{
	Window root;
	int x, y;
	unsigned int ww, wh, bw, depth;
	XGetGeometry(xd, xw, &root, &x, &y, &ww, &wh, &bw, &depth);
	*w = (int)ww;
	*h = (int)wh;
}

/* The menu bar */

static void draw_bar(int open)
{
	int i, w, h;
	const char *t;
	win_size(&w, &h);
	fill(0, 0, w, barH, cFace);
	line(0, barH - 1, w - 1, barH - 1, cDark);
	for (i = 0; i < NMENU; i++)
	{
		t = translations_GetTranslation(titles[i]);
		if (i == open)
			fill(titleX[i], 1, titleX[i + 1] - titleX[i], barH - 3, cSel);
		text(titleX[i] + 8, (barH - textH) / 2 + asc, t, (int)strlen(t), i == open ? cSelText : cText);
	}
}

void xm_draw_bar(void)
{
	if (ready)
		draw_bar(-1);
}

static int title_at(int x, int y)
{
	int i;
	if (y < 0 || y >= barH)
		return -1;
	for (i = 0; i < NMENU; i++)
		if (x >= titleX[i] && x < titleX[i + 1])
			return i;
	return -1;
}

/* The menus */

static const char *item_text(const xm_item *it)
{
	return it->text ? it->text : translations_GetTranslation(it->msg);
}

static int item_enabled(int id)
{
	if (id == Menu1_Launch_Ball)
		return game_LaunchBallEnabled;
	if (id == Menu1_High_Scores)
		return game_HighScoresEnabled;
	return id != SEP;
}

static int is_player(int id)
{
	return id >= Menu1_OnePlayer && id <= Menu1_FourPlayers;
}

static int item_on(int id)
{
	if (id == Menu1_Demo)
		return game_DemoActive;
	if (id == Menu1_Show_Menu)
		return options_Options.ShowMenu;
	if (is_player(id))
		return options_Options.Players == id - Menu1_OnePlayer + 1;
	return 0;
}

static void pop_size(int m)
{
	const xm_item *it = menus[m];
	int i, w = 0, kw = 0, h = 4, tw, ww, wh;
	const char *t;

	for (i = 0; it[i].id; i++)
	{
		if (it[i].id == SEP)
		{
			h += 8;
			continue;
		}
		t = item_text(&it[i]);
		tw = text_w(t, (int)strlen(t));
		if (tw > w)
			w = tw;
		if (it[i].key)
		{
			tw = text_w(it[i].key, (int)strlen(it[i].key));
			if (tw > kw)
				kw = tw;
		}
		h += itemH;
	}
	popW = 22 + w + (kw ? 24 + kw : 0) + 14;
	popH = h;
	popX = titleX[m];
	popY = barH;
	win_size(&ww, &wh);
	if (popX + popW > ww)
		popX = ww - popW;
	if (popX < 0)
		popX = 0;
}

/* The item at x, y in the open menu m, or -1. */
static int item_at(int m, int x, int y)
{
	const xm_item *it = menus[m];
	int i, top = popY + 2, h;
	if (x < popX + 2 || x >= popX + popW - 2)
		return -1;
	for (i = 0; it[i].id; i++)
	{
		h = it[i].id == SEP ? 8 : itemH;
		if (y >= top && y < top + h)
			return it[i].id == SEP ? -1 : i;
		top += h;
	}
	return -1;
}

static int in_popup(int x, int y)
{
	return x >= popX && x < popX + popW && y >= popY && y < popY + popH;
}

static void mark(int x, int cy, int radio, unsigned long color)
{
	XSetForeground(xd, xg, color);
	if (radio)
		XFillArc(xd, xw, xg, x + 1, cy - 3, 7, 7, 0, 360 * 64);
	else
	{
		int k;
		for (k = 0; k < 2; k++)
		{
			XDrawLine(xd, xw, xg, x, cy - 1 + k, x + 3, cy + 2 + k);
			XDrawLine(xd, xw, xg, x + 3, cy + 2 + k, x + 8, cy - 3 + k);
		}
	}
}

static void draw_popup(int m, int sel)
{
	const xm_item *it = menus[m];
	int i, y = popY + 2, ty, en, n;
	unsigned long fg;
	const char *t;

	fill(popX, popY, popW, popH, cFace);
	frame(popX, popY, popW, popH);
	for (i = 0; it[i].id; i++)
	{
		if (it[i].id == SEP)
		{
			line(popX + 4, y + 3, popX + popW - 5, y + 3, cDark);
			line(popX + 4, y + 4, popX + popW - 5, y + 4, cLight);
			y += 8;
			continue;
		}
		en = item_enabled(it[i].id);
		fg = en ? cText : cGray;
		if (i == sel && en)
		{
			fill(popX + 3, y, popW - 6, itemH, cSel);
			fg = cSelText;
		}
		ty = y + (itemH - textH) / 2 + asc;
		if (item_on(it[i].id))
			mark(popX + 7, y + itemH / 2, is_player(it[i].id), fg);
		t = item_text(&it[i]);
		text(popX + 22, ty, t, (int)strlen(t), fg);
		if (it[i].key)
		{
			n = (int)strlen(it[i].key);
			text(popX + popW - 12 - text_w(it[i].key, n), ty, it[i].key, n, fg);
		}
		y += itemH;
	}
}

/* The next item that can be chosen, after sel in the direction dir. */
static int next_item(int m, int sel, int dir)
{
	const xm_item *it = menus[m];
	int n = 0, i, k;
	while (it[n].id)
		n++;
	i = sel < 0 ? (dir > 0 ? -1 : n) : sel;
	for (k = 0; k < n; k++)
	{
		i = (i + dir + n) % n;
		if (it[i].id != SEP && item_enabled(it[i].id))
			return i;
	}
	return sel;
}

/* The events that are not for the menu or the box: the window manager may
   give the focus while they are open. */
static void pass_on(XEvent *ev)
{
	if (otherFn && (ev->type == FocusIn || ev->type == FocusOut || ev->type == KeyRelease))
		otherFn(ev);
}

static void open_menu(int m, int sel)
{
	pop_size(m);
	draw_bar(m);
	draw_popup(m, sel);
}

int xm_press(int x, int y)
{
	XEvent ev;
	KeySym ks;
	int open, sel = -1, result = 0, done = 0, n;

	if (!ready || (open = title_at(x, y)) < 0)
		return 0;
	XGrabPointer(xd, xw, False, ButtonPressMask | ButtonReleaseMask | PointerMotionMask,
	             GrabModeAsync, GrabModeAsync, None, None, CurrentTime);
	open_menu(open, sel);
	while (!done)
	{
		XNextEvent(xd, &ev);
		switch (ev.type)
		{
		case Expose:
			if (ev.xexpose.count == 0)
			{
				repaintFn();
				open_menu(open, sel);
			}
			break;
		case MotionNotify:
			while (XCheckTypedWindowEvent(xd, xw, MotionNotify, &ev))
				;
			n = title_at(ev.xmotion.x, ev.xmotion.y);
			if (n >= 0 && n != open)
			{
				repaintFn();
				open = n;
				sel = -1;
				open_menu(open, sel);
			}
			else
			{
				n = item_at(open, ev.xmotion.x, ev.xmotion.y);
				if (n != sel && (n < 0 || item_enabled(menus[open][n].id)))
				{
					sel = n;
					draw_popup(open, sel);
				}
			}
			break;
		case ButtonPress:
			n = title_at(ev.xbutton.x, ev.xbutton.y);
			if (n == open)
				done = 1; /* a click on the open title closes the menu */
			else if (n >= 0)
			{
				repaintFn();
				open = n;
				sel = -1;
				open_menu(open, sel);
			}
			else if (!in_popup(ev.xbutton.x, ev.xbutton.y))
				done = 1;
			break;
		case ButtonRelease:
			n = item_at(open, ev.xbutton.x, ev.xbutton.y);
			if (n >= 0)
			{
				if (item_enabled(menus[open][n].id))
				{
					result = menus[open][n].id;
					done = 1;
				}
			}
			else if (title_at(ev.xbutton.x, ev.xbutton.y) < 0 &&
			         !in_popup(ev.xbutton.x, ev.xbutton.y))
				done = 1; /* dragged out of the menu and let go */
			break;
		case KeyPress:
			ks = XLookupKeysym(&ev.xkey, 0);
			if (ks == XK_Escape)
				done = 1;
			else if (ks == XK_Return || ks == XK_KP_Enter)
			{
				if (sel >= 0)
					result = menus[open][sel].id;
				done = 1;
			}
			else if (ks == XK_Down || ks == XK_Up)
			{
				sel = next_item(open, sel, ks == XK_Down ? 1 : -1);
				draw_popup(open, sel);
			}
			else if (ks == XK_Left || ks == XK_Right)
			{
				repaintFn();
				open = (open + (ks == XK_Right ? 1 : NMENU - 1)) % NMENU;
				sel = -1;
				open_menu(open, sel);
			}
			break;
		case ClientMessage:
			XPutBackEvent(xd, &ev); /* the close button: for the main loop */
			done = 1;
			break;
		default:
			pass_on(&ev);
			break;
		}
	}
	XUngrabPointer(xd, CurrentTime);
	repaintFn();
	XFlush(xd);
	return result;
}

/* The message box */

/* Breaks text into lines of at most maxw pixels, at the spaces. A line
   with a '\t' is not broken. Returns the number of lines. */
static int wrap(const char *s, char lines[MAXLINES][LINELEN], int maxw)
{
	int n = 0, len, cut, k;
	const char *e;

	while (*s && n < MAXLINES)
	{
		e = strchr(s, '\n');
		len = e ? (int)(e - s) : (int)strlen(s);
		if (len >= LINELEN)
			len = LINELEN - 1;
		cut = len;
		if (!memchr(s, '\t', (size_t)len))
			while (cut > 0 && text_w(s, cut) > maxw)
			{
				for (k = cut - 1; k > 0 && s[k] != ' '; k--)
					;
				cut = k > 0 ? k : cut - 1;
			}
		if (cut <= 0)
			cut = len > 0 ? 1 : 0;
		memcpy(lines[n], s, (size_t)cut);
		lines[n][cut] = 0;
		n++;
		s += cut;
		if (cut < len)
		{
			while (*s == ' ')
				s++;
		}
		else if (*s == '\n')
			s++;
	}
	return n;
}

static int line_w(const char *s)
{
	const char *tab = strchr(s, '\t');
	if (!tab)
		return text_w(s, (int)strlen(s));
	return text_w(s, (int)(tab - s)) + 32 + text_w(tab + 1, (int)strlen(tab + 1));
}

void xm_message(const char *title, const char *msg)
{
	char lines[MAXLINES][LINELEN];
	XEvent ev;
	KeySym ks;
	int n, i, w, h, bw, bh, bx, by, lw, th, okx, oky, okw, okh, y, done = 0;
	const char *tab;

	if (!ready)
	{
		fprintf(stderr, "x11ball: %s: %s\n", title, msg);
		return;
	}
	win_size(&w, &h);
	n = wrap(msg, lines, w - 64);
	lw = text_w(title, (int)strlen(title)) + 24;
	for (i = 0; i < n; i++)
		if (line_w(lines[i]) > lw)
			lw = line_w(lines[i]);
	if (lw < 160)
		lw = 160;
	th = itemH;
	okw = 75;
	okh = itemH + 4;
	bw = lw + 32;
	bh = 4 + th + 12 + n * (textH + 2) + 12 + okh + 10;
	bx = (w - bw) / 2;
	by = (h - bh) / 2;
	okx = bx + (bw - okw) / 2;
	oky = by + bh - 10 - okh;

	while (!done)
	{
		fill(bx, by, bw, bh, cFace);
		frame(bx, by, bw, bh);
		fill(bx + 3, by + 3, bw - 6, th, cSel);
		text(bx + 8, by + 3 + (th - textH) / 2 + asc, title, (int)strlen(title), cSelText);
		y = by + 4 + th + 12 + asc;
		for (i = 0; i < n; i++)
		{
			tab = strchr(lines[i], '\t');
			if (tab)
			{
				text(bx + 16, y, lines[i], (int)(tab - lines[i]), cText);
				text(bx + bw - 16 - text_w(tab + 1, (int)strlen(tab + 1)), y, tab + 1,
				     (int)strlen(tab + 1), cText);
			}
			else
				text(bx + 16, y, lines[i], (int)strlen(lines[i]), cText);
			y += textH + 2;
		}
		fill(okx, oky, okw, okh, cFace);
		frame(okx, oky, okw, okh);
		text(okx + (okw - text_w("OK", 2)) / 2, oky + (okh - textH) / 2 + asc, "OK", 2, cText);
		XFlush(xd);

		for (;;)
		{
			XNextEvent(xd, &ev);
			if (ev.type == Expose)
			{
				if (ev.xexpose.count == 0)
				{
					repaintFn();
					break; /* draw the box again */
				}
			}
			else if (ev.type == ButtonRelease)
			{
				if (ev.xbutton.x >= okx && ev.xbutton.x < okx + okw &&
				    ev.xbutton.y >= oky && ev.xbutton.y < oky + okh)
				{
					done = 1;
					break;
				}
			}
			else if (ev.type == KeyPress)
			{
				ks = XLookupKeysym(&ev.xkey, 0);
				if (ks == XK_Return || ks == XK_KP_Enter || ks == XK_Escape || ks == XK_space)
				{
					done = 1;
					break;
				}
			}
			else if (ev.type == ClientMessage)
			{
				XPutBackEvent(xd, &ev);
				done = 1;
				break;
			}
			else
				pass_on(&ev);
		}
	}
	repaintFn();
	XFlush(xd);
}
