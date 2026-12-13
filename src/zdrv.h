/* zdrv.h - depth maps (z-buffers). ANSI C89. From zdrv.h / zdrv.cpp. */

#ifndef ZDRV_H
#define ZDRV_H

#include "gdrv.h"

struct zmap_header_type
{
	int Width;
	int Height;
	int Stride;
	unsigned Resolution;
	u16 *ZPtr1;
};

/* zmap_header_type(width, height, stride). A stride < 0 means: the width
   padded to 4 (the private pad() is static in zdrv.c). */
zmap_header_type *zmap_header_type_new(int width, int height, int stride);
void zmap_header_type_init(zmap_header_type *self, int width, int height, int stride);
void zmap_header_type_destroy(zmap_header_type *self);
void zmap_header_type_delete(zmap_header_type *self); /* destroy, then free; NULL is ok */

/* class zdrv */
void zdrv_fill(zmap_header_type *zmap, int width, int height, int xOff, int yOff, u16 fillWord);
void zdrv_paint(int width, int height, gdrv_bitmap8 *dstBmp, int dstBmpXOff, int dstBmpYOff,
                zmap_header_type *dstZMap, int dstZMapXOff, int dstZMapYOff, gdrv_bitmap8 *srcBmp, int srcBmpXOff,
                int srcBmpYOff, zmap_header_type *srcZMap, int srcZMapXOff, int srcZMapYOff);
void zdrv_paint_flat(int width, int height, gdrv_bitmap8 *dstBmp, int dstBmpXOff, int dstBmpYOff,
                     zmap_header_type *zMap, int dstZMapXOff, int dstZMapYOff, gdrv_bitmap8 *srcBmp,
                     int srcBmpXOff, int srcBmpYOff, u16 depth);
void zdrv_FlipZMapHorizontally(const zmap_header_type *zMap);

#endif
