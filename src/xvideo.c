/* xvideo.c - puts the game picture (ColorRgba pixels) into an X window.
   ANSI C89 and Xlib only. */

#include "xvideo.h"
#include <X11/Xutil.h>

#define CKEY(c) ((((c) >> 9) & 0x7C00) | (((c) >> 6) & 0x3E0) | (((c) >> 3) & 0x1F))
#define MAXCOLORS 256

static XImage *image;
static int imgW, imgH, scl;
static int visClass, isMono;
static Colormap colormap;
static int ownCmap;
static unsigned long rtab[256], gtab[256], btab[256];
static unsigned long *ctab;
static unsigned char *cknown;
static unsigned long blackPix;
/* Mono: a brighter curve, so that the dark table shows in the dither. */
static unsigned char monoCurve[256];

/* The colors allocated on a PseudoColor screen, for the nearest match. */
static unsigned long apix[MAXCOLORS];
static int ared[MAXCOLORS], agreen[MAXCOLORS], ablue[MAXCOLORS];
static int nalloc;
static Display *xdpy;

/* The gamma table: identity unless xv_set_gamma was called. */
static unsigned char gam[256];
static int gamOn;

/* The picture starts this many pixels from the top of the window. */
static int dstY;

void xv_set_offset(int y)
{
	dstY = y;
}

void xv_set_gamma(double g)
{
	int i;
	gamOn = g > 0.0 && (g < 0.99 || g > 1.01);
	for (i = 0; i < 256; i++)
		gam[i] = (unsigned char)(gamOn ? 255.0 * pow(i / 255.0, g) + 0.5 : i);
}

static u32 gam_color(u32 c)
{
	if (!gamOn)
		return c;
	return (c & 0xFF000000UL) | (u32)gam[c >> 16 & 0xFF] << 16 | (u32)gam[c >> 8 & 0xFF] << 8 |
		(u32)gam[c & 0xFF];
}

static const unsigned char bayer[4][4] = {
	{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};

static void mask_table(unsigned long mask, unsigned long *tab)
{
	int shift = 0, bits = 0, i;
	unsigned long v;
	if (mask)
	{
		while (!(mask >> shift & 1))
			shift++;
		while (mask >> (shift + bits) & 1)
			bits++;
	}
	for (i = 0; i < 256; i++)
	{
		v = bits >= 8 ? (unsigned long)i << (bits - 8) : (unsigned long)i >> (8 - bits);
		tab[i] = v << shift & mask;
	}
}

/* The pixel of a color on a screen with a colormap: allocated once, or the
   nearest color allocated before when the colormap is full. */
static unsigned long cmap_pixel(u32 c)
{
	int key = (int)CKEY(c), i, best = 0;
	long d, bestd = -1, dr, dg, db;
	XColor xc;
	int r = (int)(c >> 16 & 0xFF), g = (int)(c >> 8 & 0xFF), b = (int)(c & 0xFF);

	if (cknown[key])
		return ctab[key];
	xc.red = (unsigned short)(r * 257);
	xc.green = (unsigned short)(g * 257);
	xc.blue = (unsigned short)(b * 257);
	xc.flags = DoRed | DoGreen | DoBlue;
	if (nalloc < MAXCOLORS && XAllocColor(xdpy, colormap, &xc))
	{
		apix[nalloc] = xc.pixel;
		ared[nalloc] = xc.red >> 8;
		agreen[nalloc] = xc.green >> 8;
		ablue[nalloc] = xc.blue >> 8;
		nalloc++;
		ctab[key] = xc.pixel;
	}
	else
	{
		for (i = 0; i < nalloc; i++)
		{
			dr = r - ared[i];
			dg = g - agreen[i];
			db = b - ablue[i];
			d = dr * dr * 3 + dg * dg * 4 + db * db * 2;
			if (bestd < 0 || d < bestd)
			{
				bestd = d;
				best = i;
			}
		}
		ctab[key] = nalloc ? apix[best] : blackPix;
	}
	cknown[key] = 1;
	return ctab[key];
}

/* A colormap shared with other programs (256 cells or less, such as an
   8-bit screen or the 16 colors of a VAXstation GPX): at most maxCells free
   cells get the main colors of the first table picture (median cut), so the
   desktop keeps the other cells. The colors other programs share are used
   too, and an ordered dither shows the colors between them. */
#define SMALLMAP 64
#define PALMAX 254 /* dtab keeps 255 for "not known" */
static int maxCells = 64;

void xv_set_colors(int n)
{
	maxCells = n < 2 ? 2 : n > PALMAX ? PALMAX : n;
}
static int smallMap, palReady, spread, mapEntries;
static unsigned char *dtab; /* 16 dither steps x 32768 colors: palette index, 255 = not known */
static unsigned long *hist;
static int *keys;
static int sortAxis;

static int key_part(int key, int axis)
{
	return key >> (10 - axis * 5) & 31;
}

static int cmp_keys(const void *a, const void *b)
{
	return key_part(*(const int *)a, sortAxis) - key_part(*(const int *)b, sortAxis);
}

static int has_color(int r, int g, int b)
{
	int i;
	for (i = 0; i < nalloc; i++)
		if (ared[i] == r && agreen[i] == g && ablue[i] == b)
			return 1;
	return 0;
}

static void add_color(XColor *xc)
{
	if (nalloc >= PALMAX || has_color(xc->red >> 8, xc->green >> 8, xc->blue >> 8))
		return;
	apix[nalloc] = xc->pixel;
	ared[nalloc] = xc->red >> 8;
	agreen[nalloc] = xc->green >> 8;
	ablue[nalloc] = xc->blue >> 8;
	nalloc++;
}

/* Takes all the cells nobody has taken, into pix (entries long). Returns
   their number. */
static int hold_cells(int entries, unsigned long *pix)
{
	int lo = 0, hi = entries, mid;
	if (visClass != PseudoColor && visClass != GrayScale)
		return 0;
	while (lo < hi)
	{
		mid = (lo + hi + 1) / 2;
		if (XAllocColorCells(xdpy, colormap, False, NULL, 0, pix, (unsigned int)mid))
		{
			XFreeColors(xdpy, colormap, pix, mid, 0);
			lo = mid;
		}
		else
			hi = mid - 1;
	}
	if (lo > 0 && !XAllocColorCells(xdpy, colormap, False, NULL, 0, pix, (unsigned int)lo))
		lo = 0;
	return lo;
}

/* The number of cells nobody has taken. */
static int free_cells(int entries)
{
	unsigned long pix[256];
	int n = hold_cells(entries, pix);
	if (n > 0)
		XFreeColors(xdpy, colormap, pix, n, 0);
	return n;
}

/* Median cut of the colors in hist into at most want boxes; allocates a
   cell for each box, the box with the most pixels first. */
static void cut_colors(int nk, int want)
{
	int bstart[PALMAX], bend[PALMAX], nb = 1, i, j, best, axis, lo[3], hi[3], a, range;
	double score, bestScore, half, sum;
	double wsum[PALMAX], rs, gs, bs;
	int order[PALMAX];
	XColor xc;

	bstart[0] = 0;
	bend[0] = nk;
	while (nb < want)
	{
		best = -1;
		bestScore = 0.0;
		axis = 0;
		for (i = 0; i < nb; i++)
		{
			if (bend[i] - bstart[i] < 2)
				continue;
			for (a = 0; a < 3; a++)
			{
				lo[a] = 31;
				hi[a] = 0;
			}
			sum = 0.0;
			for (j = bstart[i]; j < bend[i]; j++)
			{
				for (a = 0; a < 3; a++)
				{
					int v = key_part(keys[j], a);
					if (v < lo[a]) lo[a] = v;
					if (v > hi[a]) hi[a] = v;
				}
				sum += (double)hist[keys[j]];
			}
			for (a = 0; a < 3; a++)
			{
				range = hi[a] - lo[a];
				score = range * sqrt(sum);
				if (score > bestScore)
				{
					bestScore = score;
					best = i;
					axis = a;
				}
			}
		}
		if (best < 0)
			break;
		sortAxis = axis;
		qsort(keys + bstart[best], (size_t)(bend[best] - bstart[best]), sizeof(int), cmp_keys);
		half = 0.0;
		for (j = bstart[best]; j < bend[best]; j++)
			half += (double)hist[keys[j]];
		half /= 2.0;
		sum = 0.0;
		for (j = bstart[best]; j < bend[best] - 1; j++)
		{
			sum += (double)hist[keys[j]];
			if (sum >= half)
				break;
		}
		j++;
		bstart[nb] = j;
		bend[nb] = bend[best];
		bend[best] = j;
		nb++;
	}

	/* The mean color of each box, the biggest box first. */
	for (i = 0; i < nb; i++)
	{
		wsum[i] = 0.0;
		for (j = bstart[i]; j < bend[i]; j++)
			wsum[i] += (double)hist[keys[j]];
		order[i] = i;
	}
	for (i = 1; i < nb; i++)
		for (j = i; j > 0 && wsum[order[j]] > wsum[order[j - 1]]; j--)
		{
			a = order[j];
			order[j] = order[j - 1];
			order[j - 1] = a;
		}
	for (i = 0; i < nb; i++)
	{
		int b = order[i];
		rs = gs = bs = 0.0;
		for (j = bstart[b]; j < bend[b]; j++)
		{
			double w = (double)hist[keys[j]];
			rs += key_part(keys[j], 0) * w;
			gs += key_part(keys[j], 1) * w;
			bs += key_part(keys[j], 2) * w;
		}
		if (wsum[b] <= 0.0)
			continue;
		xc.red = (unsigned short)(rs / wsum[b] * 65535.0 / 31.0 + 0.5);
		xc.green = (unsigned short)(gs / wsum[b] * 65535.0 / 31.0 + 0.5);
		xc.blue = (unsigned short)(bs / wsum[b] * 65535.0 / 31.0 + 0.5);
		xc.flags = DoRed | DoGreen | DoBlue;
		if (!XAllocColor(xdpy, colormap, &xc))
			break;
		add_color(&xc);
	}
}

/* Makes the palette from a picture. Returns 0 if the picture has too few
   colors (a black screen): then the next picture is tried. */
static int make_palette(const u32 *pix, int stride, int x, int y, int w, int h)
{
	int entries = mapEntries, i, j, nk = 0, nfree, nhold, d, nd, dmin, k;
	XColor cells[256];
	unsigned long held[256];
	unsigned char isHeld[256];
	u32 c;

	if (w * h < imgW * imgH / 2)
		return 0;
	memset(hist, 0, 32768 * sizeof(unsigned long));
	for (j = 0; j < h; j++)
		for (i = 0; i < w; i++)
		{
			c = gam_color(pix[(y + j) * stride + x + i]);
			hist[CKEY(c)]++;
		}
	for (i = 0; i < 32768; i++)
		if (hist[i])
		{
			/* The square root: small bright parts (lights) count more. */
			hist[i] = (unsigned long)(sqrt((double)hist[i]) * 16.0) + 1;
			keys[nk++] = i;
		}
	if (nk < 16)
		return 0;

	nalloc = 0;
	nfree = free_cells(entries);
	if (nfree > 0)
		cut_colors(nk, nfree < maxCells ? nfree : maxCells);
	/* The colors of the other programs. The free cells are held meanwhile,
	   so XAllocColor only shares a cell that has the same color. */
	nhold = hold_cells(entries, held);
	memset(isHeld, 0, sizeof isHeld);
	for (i = 0; i < nhold; i++)
		if (held[i] < 256)
			isHeld[held[i]] = 1;
	for (i = 0; i < entries; i++)
		cells[i].pixel = (unsigned long)i;
	XQueryColors(xdpy, colormap, cells, entries);
	for (i = 0; i < entries; i++)
	{
		if (isHeld[i] || has_color(cells[i].red >> 8, cells[i].green >> 8, cells[i].blue >> 8))
			continue;
		if (visClass == PseudoColor || visClass == GrayScale)
		{
			cells[i].flags = DoRed | DoGreen | DoBlue;
			if (!XAllocColor(xdpy, colormap, &cells[i]))
				continue;
		}
		add_color(&cells[i]);
	}
	if (nhold > 0)
		XFreeColors(xdpy, colormap, held, nhold, 0);
	if (!nalloc)
		return 0;

	/* The dither step: the mean distance of a color to its nearest. */
	nd = 0;
	d = 0;
	for (i = 0; i < nalloc; i++)
	{
		dmin = -1;
		for (j = 0; j < nalloc; j++)
		{
			if (j == i)
				continue;
			k = abs(ared[i] - ared[j]) + abs(agreen[i] - agreen[j]) + abs(ablue[i] - ablue[j]);
			if (dmin < 0 || k < dmin)
				dmin = k;
		}
		if (dmin > 0)
		{
			d += dmin / 3;
			nd++;
		}
	}
	spread = nd ? d / nd : 32;
	if (spread < 16)
		spread = 16;
	if (spread > 96)
		spread = 96;
	memset(dtab, 255, 16 * 32768);
	return 1;
}

static int clamp255(int v)
{
	return v < 0 ? 0 : v > 255 ? 255 : v;
}

static unsigned long dither_pixel(u32 c, int sx, int sy)
{
	int t = bayer[sy & 3][sx & 3], key = (int)CKEY(c), off, r, g, b, i, best = 0;
	unsigned char *e = dtab + t * 32768 + key;
	long dd, bestd = -1, dr, dg, db;

	if (*e == 255)
	{
		c = gam_color(c);
		off = (t * 2 - 15) * spread / 32;
		r = clamp255((int)(c >> 16 & 0xFF) + off);
		g = clamp255((int)(c >> 8 & 0xFF) + off);
		b = clamp255((int)(c & 0xFF) + off);
		for (i = 0; i < nalloc; i++)
		{
			dr = r - ared[i];
			dg = g - agreen[i];
			db = b - ablue[i];
			dd = dr * dr * 3 + dg * dg * 4 + db * db * 2;
			if (bestd < 0 || dd < bestd)
			{
				bestd = dd;
				best = i;
			}
		}
		*e = (unsigned char)best;
	}
	return apix[*e];
}

int xv_init(Display *dpy, int screen, int width, int height, int scale,
            int privateCmap, int mono, Visual **visual, int *depth, Colormap *cmap)
{
	Visual *vis = DefaultVisual(dpy, screen);
	int dep = DefaultDepth(dpy, screen);
	char *data;

	xdpy = dpy;
	imgW = width;
	imgH = height;
	scl = scale < 1 ? 1 : scale;
	colormap = DefaultColormap(dpy, screen);
	ownCmap = 0;
	blackPix = BlackPixel(dpy, screen);
	visClass = vis->class;
	isMono = mono || dep == 1;

	if (isMono)
	{
		int i;
		for (i = 0; i < 256; i++)
			monoCurve[i] = (unsigned char)(255.0 * pow(i / 255.0, 0.55) + 0.5);
	}
	else if (visClass == TrueColor || visClass == DirectColor)
	{
		mask_table(vis->red_mask, rtab);
		mask_table(vis->green_mask, gtab);
		mask_table(vis->blue_mask, btab);
		if (visClass == DirectColor)
		{
			/* A colormap of its own, with a straight ramp. */
			XColor xc;
			int i, n = vis->map_entries;
			colormap = XCreateColormap(dpy, RootWindow(dpy, screen), vis, AllocAll);
			ownCmap = 1;
			for (i = 0; i < n; i++)
			{
				int v = n > 1 ? i * 65535 / (n - 1) : 0;
				xc.pixel = rtab[i * 255 / (n > 1 ? n - 1 : 1)] | gtab[i * 255 / (n > 1 ? n - 1 : 1)] |
					btab[i * 255 / (n > 1 ? n - 1 : 1)];
				xc.red = xc.green = xc.blue = (unsigned short)v;
				xc.flags = DoRed | DoGreen | DoBlue;
				XStoreColor(dpy, colormap, &xc);
			}
		}
	}
	else
	{
		ctab = (unsigned long *)calloc(32768, sizeof(unsigned long));
		cknown = (unsigned char *)calloc(32768, 1);
		if (!ctab || !cknown)
			return -1;
		mapEntries = vis->map_entries;
		palReady = 0;
		if (privateCmap && (visClass == PseudoColor || visClass == GrayScale))
		{
			colormap = XCreateColormap(dpy, RootWindow(dpy, screen), vis, AllocNone);
			ownCmap = 1;
		}
		smallMap = mapEntries > 1 && (mapEntries <= SMALLMAP || (mapEntries <= 256 && !ownCmap));
		if (smallMap)
		{
			dtab = (unsigned char *)malloc(16 * 32768);
			hist = (unsigned long *)malloc(32768 * sizeof(unsigned long));
			keys = (int *)malloc(32768 * sizeof(int));
			if (!dtab || !hist || !keys)
				return -1;
		}
	}

	if (isMono)
	{
		dep = 1;
		image = XCreateImage(dpy, vis, 1, XYBitmap, 0, NULL, imgW * scl, imgH * scl, 32, 0);
	}
	else
		image = XCreateImage(dpy, vis, dep, ZPixmap, 0, NULL, imgW * scl, imgH * scl, 32, 0);
	if (!image)
		return -1;
	data = (char *)malloc((size_t)image->bytes_per_line * image->height);
	if (!data)
		return -1;
	image->data = data;

	*visual = vis;
	*depth = DefaultDepth(dpy, screen);
	*cmap = colormap;
	return 0;
}

static unsigned long pixel_of(u32 c)
{
	c = gam_color(c);
	if (visClass == TrueColor || visClass == DirectColor)
		return rtab[c >> 16 & 0xFF] | gtab[c >> 8 & 0xFF] | btab[c & 0xFF];
	return cmap_pixel(c);
}

static void put_mono(const u32 *pix, int stride, int x, int y, int w, int h)
{
	int i, j, si, sj, lum, sx, sy;
	u32 c;
	for (j = 0; j < h; j++)
		for (i = 0; i < w; i++)
		{
			c = pix[(y + j) * stride + x + i];
			lum = monoCurve[(int)((c >> 16 & 0xFF) * 77 + (c >> 8 & 0xFF) * 150 + (c & 0xFF) * 29) >> 8];
			for (sj = 0; sj < scl; sj++)
				for (si = 0; si < scl; si++)
				{
					sx = (x + i) * scl + si;
					sy = (y + j) * scl + sj;
					/* XYBitmap: 1 is the foreground (white), 0 the background. */
					XPutPixel(image, sx, sy, lum * 17 / 256 > bayer[sy & 3][sx & 3] ? 1 : 0);
				}
		}
}

static void put_rows(const u32 *pix, int stride, int x, int y, int w, int h)
{
	int bpp = image->bits_per_pixel, bpl = image->bytes_per_line;
	int lsb = image->byte_order == LSBFirst;
	int i, j, s, sj;
	unsigned long p;
	unsigned char *row, *d;
	const u32 *src;

	for (j = 0; j < h; j++)
	{
		src = pix + (y + j) * stride + x;
		row = (unsigned char *)image->data + (size_t)(y + j) * scl * bpl;
		for (i = 0; i < w; i++)
		{
			if (!smallMap)
				p = pixel_of(src[i]);
			for (s = 0; s < scl; s++)
			{
				int px = (x + i) * scl + s;
				if (smallMap)
					p = palReady ? dither_pixel(src[i], px, (y + j) * scl) : blackPix;
				switch (bpp)
				{
				case 8:
					row[px] = (unsigned char)p;
					break;
				case 16:
					d = row + px * 2;
					if (lsb) { d[0] = (unsigned char)p; d[1] = (unsigned char)(p >> 8); }
					else { d[0] = (unsigned char)(p >> 8); d[1] = (unsigned char)p; }
					break;
				case 24:
					d = row + px * 3;
					if (lsb) { d[0] = (unsigned char)p; d[1] = (unsigned char)(p >> 8); d[2] = (unsigned char)(p >> 16); }
					else { d[0] = (unsigned char)(p >> 16); d[1] = (unsigned char)(p >> 8); d[2] = (unsigned char)p; }
					break;
				case 32:
					d = row + px * 4;
					if (lsb)
					{
						d[0] = (unsigned char)p; d[1] = (unsigned char)(p >> 8);
						d[2] = (unsigned char)(p >> 16); d[3] = (unsigned char)(p >> 24);
					}
					else
					{
						d[0] = (unsigned char)(p >> 24); d[1] = (unsigned char)(p >> 16);
						d[2] = (unsigned char)(p >> 8); d[3] = (unsigned char)p;
					}
					break;
				default:
					XPutPixel(image, px, (y + j) * scl, p);
					break;
				}
			}
		}
		/* The other rows of a scaled pixel are copies of the first. */
		for (sj = 1; sj < scl; sj++)
		{
			if (bpp % 8 == 0)
				memcpy(row + (size_t)sj * bpl + x * scl * bpp / 8, row + x * scl * bpp / 8,
				       (size_t)w * scl * bpp / 8);
			else
				for (i = 0; i < w * scl; i++)
					XPutPixel(image, x * scl + i, (y + j) * scl + sj,
					          XGetPixel(image, x * scl + i, (y + j) * scl));
		}
	}
}

void xv_put(Display *dpy, Drawable win, GC gc, const u32 *pix, int stride,
            int x, int y, int w, int h)
{
	if (x < 0) { w += x; x = 0; }
	if (y < 0) { h += y; y = 0; }
	if (x + w > imgW) w = imgW - x;
	if (y + h > imgH) h = imgH - y;
	if (w <= 0 || h <= 0 || !image)
		return;
	if (smallMap && !palReady)
		palReady = make_palette(pix, stride, x, y, w, h);
	if (isMono)
		put_mono(pix, stride, x, y, w, h);
	else
		put_rows(pix, stride, x, y, w, h);
	XPutImage(dpy, win, gc, image, x * scl, y * scl, x * scl, y * scl + dstY, w * scl, h * scl);
}

void xv_shutdown(Display *dpy)
{
	if (image)
	{
		XDestroyImage(image);
		image = NULL;
	}
	if (ownCmap)
		XFreeColormap(dpy, colormap);
	ownCmap = 0;
	if (ctab)
		free(ctab);
	if (cknown)
		free(cknown);
	ctab = NULL;
	cknown = NULL;
	nalloc = 0;
	if (dtab)
		free(dtab);
	if (hist)
		free(hist);
	if (keys)
		free(keys);
	dtab = NULL;
	hist = NULL;
	keys = NULL;
	smallMap = palReady = 0;
}
