/* gdrv.h - colors and 8-bit bitmaps. ANSI C89. From gdrv.h / gdrv.cpp. */

#ifndef GDRV_H
#define GDRV_H

#include "types.h"

/* A pixel: A<<24 | R<<16 | G<<8 | B. The vscreen is an array of these;
   the front end converts it for the X server. */
typedef u32 ColorRgba;

/* ColorRgba(red, green, blue, alpha) */
#define COLOR_RGBA(r, g, b, a) \
	((ColorRgba)(((u32)(a) & 0xFFu) << 24 | ((u32)(r) & 0xFFu) << 16 | \
	             ((u32)(g) & 0xFFu) << 8 | ((u32)(b) & 0xFFu)))

/* GetAlpha, GetRed, GetGreen, GetBlue */
#define COLOR_GET_A(c) ((u8)((u32)(c) >> 24 & 0xFFu))
#define COLOR_GET_R(c) ((u8)((u32)(c) >> 16 & 0xFFu))
#define COLOR_GET_G(c) ((u8)((u32)(c) >> 8 & 0xFFu))
#define COLOR_GET_B(c) ((u8)((u32)(c) & 0xFFu))

/* SetAlpha, SetRed, SetGreen, SetBlue: c is a ColorRgba variable. */
#define COLOR_SET_A(c, v) ((c) = ((c) & ~(0xFFu << 24)) | ((u32)(v) & 0xFFu) << 24)
#define COLOR_SET_R(c, v) ((c) = ((c) & ~(0xFFu << 16)) | ((u32)(v) & 0xFFu) << 16)
#define COLOR_SET_G(c, v) ((c) = ((c) & ~(0xFFu << 8)) | ((u32)(v) & 0xFFu) << 8)
#define COLOR_SET_B(c, v) ((c) = ((c) & ~0xFFu) | ((u32)(v) & 0xFFu))

/* ColorRgba::Black() and the others */
#define COLOR_BLACK COLOR_RGBA(0, 0, 0, 255)
#define COLOR_WHITE COLOR_RGBA(255, 255, 255, 255)
#define COLOR_RED COLOR_RGBA(255, 0, 0, 255)
#define COLOR_GREEN COLOR_RGBA(0, 255, 0, 255)
#define COLOR_BLUE COLOR_RGBA(0, 0, 255, 255)

enum BitmapTypes
{
	BitmapTypes_None = 0,
	BitmapTypes_RawBitmap = 1,
	BitmapTypes_DibBitmap = 2,
	BitmapTypes_Spliced = 3
};

struct gdrv_bitmap8
{
	ColorRgba *BmpBufPtr1;
	char *IndexedBmpPtr;
	int Width;
	int Height;
	int Stride;
	int IndexedStride;
	int BitmapType; /* BitmapTypes */
	int XPosition;
	int YPosition;
	unsigned Resolution;
};

/* The C++ constructors gdrv_bitmap8(width, height) and (width, height,
   indexed) are new(width, height, 1, 1) and new(width, height, indexed, 1).
   The constructor from a dat8BitBmpHeader (partman.h) is _new_hdr. */
gdrv_bitmap8 *gdrv_bitmap8_new(int width, int height, int indexed, int bmpBuff);
void gdrv_bitmap8_init(gdrv_bitmap8 *self, int width, int height, int indexed, int bmpBuff);
gdrv_bitmap8 *gdrv_bitmap8_new_hdr(const dat8BitBmpHeader *header);
void gdrv_bitmap8_init_hdr(gdrv_bitmap8 *self, const dat8BitBmpHeader *header);
void gdrv_bitmap8_destroy(gdrv_bitmap8 *self);
void gdrv_bitmap8_delete(gdrv_bitmap8 *self); /* destroy, then free; NULL is ok */
void gdrv_bitmap8_ScaleIndexed(gdrv_bitmap8 *self, float scaleX, float scaleY);

/* class gdrv. current_palette is static in gdrv.c. */
int gdrv_display_palette(ColorRgba *plt);
/* fill_bitmap(..., uint8_t fillChar): a palette index */
void gdrv_fill_bitmap(gdrv_bitmap8 *bmp, int width, int height, int xOff, int yOff, u8 fillChar);
/* fill_bitmap(..., ColorRgba fillColor) */
void gdrv_fill_bitmap_rgba(gdrv_bitmap8 *bmp, int width, int height, int xOff, int yOff, ColorRgba fillColor);
void gdrv_copy_bitmap(gdrv_bitmap8 *dstBmp, int width, int height, int xOff, int yOff, gdrv_bitmap8 *srcBmp,
                      int srcXOff, int srcYOff);
void gdrv_copy_bitmap_w_transparency(gdrv_bitmap8 *dstBmp, int width, int height, int xOff, int yOff,
                                     gdrv_bitmap8 *srcBmp, int srcXOff, int srcYOff);
void gdrv_ScrollBitmapHorizontal(gdrv_bitmap8 *bmp, int xStart);
void gdrv_ApplyPalette(gdrv_bitmap8 *bmp);

#endif
