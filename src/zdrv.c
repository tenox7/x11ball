/* zdrv.c - depth maps (z-buffers). Converted from zdrv.cpp of SpaceCadetPinball. */

#include "zdrv.h"

#include <assert.h>

#include "render.h"

static int zmap_header_type_pad(int width);

zmap_header_type *zmap_header_type_new(int width, int height, int stride)
{
	zmap_header_type *self = (zmap_header_type *)xcalloc(sizeof(zmap_header_type));
	zmap_header_type_init(self, width, height, stride);
	return self;
}

void zmap_header_type_init(zmap_header_type *self, int width, int height, int stride)
{
	self->Resolution = 0;
	self->Width = width;
	self->Height = height;
	self->Stride = stride >= 0 ? stride : zmap_header_type_pad(width);
	self->ZPtr1 = (u16 *)xmalloc(sizeof(u16) * (size_t)(self->Stride * self->Height));
}

void zmap_header_type_destroy(zmap_header_type *self)
{
	if (self->ZPtr1)
		free(self->ZPtr1);
}

void zmap_header_type_delete(zmap_header_type *self)
{
	if (!self)
		return;
	zmap_header_type_destroy(self);
	free(self);
}

static int zmap_header_type_pad(int width)
{
	int result = width;
	if (width & 3)
		result = width - (width & 3) + 4;
	return result;
}


void zdrv_fill(zmap_header_type *zmap, int width, int height, int xOff, int yOff, u16 fillWord)
{
	u16 *dstPtr = &zmap->ZPtr1[zmap->Stride * yOff + xOff];
	int y, x;
	for (y = height; y > 0; --y)
	{
		for (x = width; x > 0; --x)
		{
			*dstPtr++ = fillWord;
		}
		dstPtr += zmap->Stride - width;
	}
}


void zdrv_paint(int width, int height, gdrv_bitmap8 *dstBmp, int dstBmpXOff, int dstBmpYOff,
                zmap_header_type *dstZMap, int dstZMapXOff, int dstZMapYOff, gdrv_bitmap8 *srcBmp, int srcBmpXOff,
                int srcBmpYOff, zmap_header_type *srcZMap, int srcZMapXOff, int srcZMapYOff)
{
	ColorRgba *srcPtr, *dstPtr;
	u16 *srcPtrZ, *dstPtrZ;
	int y, x;

	assert(srcBmp->BitmapType != BitmapTypes_Spliced); /* "Wrong bmp type" */
	if (dstBmp == render_vscreen)
		render_MarkDirty(dstBmpXOff, dstBmpYOff, width, height);

	srcPtr = &srcBmp->BmpBufPtr1[srcBmp->Stride * srcBmpYOff + srcBmpXOff];
	dstPtr = &dstBmp->BmpBufPtr1[dstBmp->Stride * dstBmpYOff + dstBmpXOff];
	srcPtrZ = &srcZMap->ZPtr1[srcZMap->Stride * srcZMapYOff + srcZMapXOff];
	dstPtrZ = &dstZMap->ZPtr1[dstZMap->Stride * dstZMapYOff + dstZMapXOff];

	for (y = height; y > 0; y--)
	{
		for (x = width; x > 0; --x)
		{
			if (*dstPtrZ >= *srcPtrZ)
			{
				*dstPtr = *srcPtr;
				*dstPtrZ = *srcPtrZ;
			}
			++srcPtr;
			++dstPtr;
			++srcPtrZ;
			++dstPtrZ;
		}

		srcPtr += srcBmp->Stride - width;
		dstPtr += dstBmp->Stride - width;
		srcPtrZ += srcZMap->Stride - width;
		dstPtrZ += dstZMap->Stride - width;
	}
}

void zdrv_paint_flat(int width, int height, gdrv_bitmap8 *dstBmp, int dstBmpXOff, int dstBmpYOff,
                     zmap_header_type *zMap, int dstZMapXOff, int dstZMapYOff, gdrv_bitmap8 *srcBmp,
                     int srcBmpXOff, int srcBmpYOff, u16 depth)
{
	ColorRgba *dstPtr, *srcPtr;
	u16 *zPtr;
	int y, x;

	assert(srcBmp->BitmapType != BitmapTypes_Spliced); /* "Wrong bmp type" */
	if (dstBmp == render_vscreen)
		render_MarkDirty(dstBmpXOff, dstBmpYOff, width, height);

	dstPtr = &dstBmp->BmpBufPtr1[dstBmp->Stride * dstBmpYOff + dstBmpXOff];
	srcPtr = &srcBmp->BmpBufPtr1[srcBmp->Stride * srcBmpYOff + srcBmpXOff];
	zPtr = &zMap->ZPtr1[zMap->Stride * dstZMapYOff + dstZMapXOff];

	for (y = height; y > 0; y--)
	{
		for (x = width; x > 0; --x)
		{
			if (*srcPtr && *zPtr > depth)
			{
				*dstPtr = *srcPtr;
			}
			++srcPtr;
			++dstPtr;
			++zPtr;
		}

		srcPtr += srcBmp->Stride - width;
		dstPtr += dstBmp->Stride - width;
		zPtr += zMap->Stride - width;
	}
}

void zdrv_FlipZMapHorizontally(const zmap_header_type *zMap)
{
	/* Flip in-place, iterate over Height/2 lines */
	u16 *dst = zMap->ZPtr1;
	u16 *src = zMap->ZPtr1 + zMap->Stride * (zMap->Height - 1);
	int y, x;
	for (y = zMap->Height - 1; y >= zMap->Height / 2; y--)
	{
		for (x = 0; x < zMap->Width; x++)
		{
			/* std::swap(*dst++, *src++) */
			u16 tmp = *dst;
			*dst = *src;
			*src = tmp;
			dst++;
			src++;
		}
		dst += zMap->Stride - zMap->Width;
		src -= zMap->Stride + zMap->Width;
	}
}
