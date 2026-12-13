/* gdrv.c - colors and 8-bit bitmaps. Converted from gdrv.cpp of SpaceCadetPinball. */

#include "gdrv.h"

#include <assert.h>

#include "grpdata.h"
#include "partman.h"
#include "pb.h"
#include "render.h"

static ColorRgba gdrv_current_palette[256];

gdrv_bitmap8 *gdrv_bitmap8_new(int width, int height, int indexed, int bmpBuff)
{
	gdrv_bitmap8 *self = (gdrv_bitmap8 *)xcalloc(sizeof(gdrv_bitmap8));
	gdrv_bitmap8_init(self, width, height, indexed, bmpBuff);
	return self;
}

void gdrv_bitmap8_init(gdrv_bitmap8 *self, int width, int height, int indexed, int bmpBuff)
{
	assert(width >= 0 && height >= 0); /* "Negative bitmap8 dimensions" */

	self->Width = width;
	self->Height = height;
	self->Stride = width;
	self->IndexedStride = width;
	self->BitmapType = BitmapTypes_DibBitmap;
	self->IndexedBmpPtr = NULL;
	self->BmpBufPtr1 = NULL;
	self->XPosition = 0;
	self->YPosition = 0;
	self->Resolution = 0;

	if (indexed)
		self->IndexedBmpPtr = (char *)xmalloc((size_t)(self->Height * self->IndexedStride));
	if (bmpBuff)
		self->BmpBufPtr1 = (ColorRgba *)xmalloc(sizeof(ColorRgba) * (size_t)(self->Height * self->Stride));
}

gdrv_bitmap8 *gdrv_bitmap8_new_hdr(const dat8BitBmpHeader *header)
{
	gdrv_bitmap8 *self = (gdrv_bitmap8 *)xcalloc(sizeof(gdrv_bitmap8));
	gdrv_bitmap8_init_hdr(self, header);
	return self;
}

void gdrv_bitmap8_init_hdr(gdrv_bitmap8 *self, const dat8BitBmpHeader *header)
{
	int sizeInBytes;

	assert(header->Width >= 0 && header->Height >= 0); /* "Negative bitmap8 dimensions" */

	if (dat8BitBmpHeader_IsFlagSet(header, bmp8Flags_Spliced))
		self->BitmapType = BitmapTypes_Spliced;
	else if (dat8BitBmpHeader_IsFlagSet(header, bmp8Flags_DibBitmap))
		self->BitmapType = BitmapTypes_DibBitmap;
	else
		self->BitmapType = BitmapTypes_RawBitmap;

	self->Width = header->Width;
	self->Stride = header->Width;
	self->IndexedStride = header->Width;
	self->Height = header->Height;
	self->XPosition = header->XPosition;
	self->YPosition = header->YPosition;
	self->Resolution = header->Resolution;

	if (self->BitmapType == BitmapTypes_Spliced)
	{
		sizeInBytes = header->Size;
	}
	else
	{
		if (self->BitmapType == BitmapTypes_RawBitmap)
		{
			/* "Wrong raw bitmap align flag" */
			assert(self->Width % 4 == 0 || dat8BitBmpHeader_IsFlagSet(header, bmp8Flags_RawBmpUnaligned));
		}
		if (self->Width % 4)
			self->IndexedStride = self->Width - self->Width % 4 + 4;
		sizeInBytes = self->Height * self->IndexedStride;
		assert(sizeInBytes == header->Size); /* "Wrong bitmap8 size" */
	}

	self->IndexedBmpPtr = (char *)xmalloc((size_t)sizeInBytes);
	self->BmpBufPtr1 = (ColorRgba *)xmalloc(sizeof(ColorRgba) * (size_t)(self->Stride * self->Height));
}

void gdrv_bitmap8_destroy(gdrv_bitmap8 *self)
{
	if (self->BitmapType != BitmapTypes_None)
	{
		if (self->BmpBufPtr1)
			free(self->BmpBufPtr1);
		if (self->IndexedBmpPtr)
			free(self->IndexedBmpPtr);
	}
}

void gdrv_bitmap8_delete(gdrv_bitmap8 *self)
{
	if (!self)
		return;
	gdrv_bitmap8_destroy(self);
	free(self);
}

void gdrv_bitmap8_ScaleIndexed(gdrv_bitmap8 *self, float scaleX, float scaleY)
{
	int newWidht, newHeight;
	char *newIndBuf;
	int dst, y, x;

	if (!self->IndexedBmpPtr)
	{
		assert(self->IndexedBmpPtr != NULL); /* "Scaling non-indexed bitmap" */
		return;
	}

	newWidht = (int)(self->Width * scaleX);
	newHeight = (int)(self->Height * scaleY);
	if (self->Width == newWidht && self->Height == newHeight)
		return;

	newIndBuf = (char *)xmalloc((size_t)(newHeight * newWidht));
	for (dst = 0, y = 0; y < newHeight; y++)
	{
		for (x = 0; x < newWidht; x++, dst++)
		{
			int px = (int)(x / scaleX);
			int py = (int)(y / scaleY);
			newIndBuf[dst] = self->IndexedBmpPtr[(py * self->IndexedStride) + px];
		}
	}

	self->Stride = self->IndexedStride = self->Width = newWidht;
	self->Height = newHeight;

	free(self->IndexedBmpPtr);
	self->IndexedBmpPtr = newIndBuf;
	if (self->BmpBufPtr1)
		free(self->BmpBufPtr1);
	self->BmpBufPtr1 = (ColorRgba *)xmalloc(sizeof(ColorRgba) * (size_t)(self->Stride * self->Height));
}

int gdrv_display_palette(ColorRgba *plt)
{
	/* Colors from Windows system palette */
	const ColorRgba sysPaletteColors[10] =
	{
		COLOR_RGBA(0, 0, 0, 0), /* Color 0: transparent */
		COLOR_RGBA(0x80, 0, 0, 0xff),
		COLOR_RGBA(0, 0x80, 0, 0xff),
		COLOR_RGBA(0x80, 0x80, 0, 0xff),
		COLOR_RGBA(0, 0, 0x80, 0xff),
		COLOR_RGBA(0x80, 0, 0x80, 0xff),
		COLOR_RGBA(0, 0x80, 0x80, 0xff),
		COLOR_RGBA(0xC0, 0xC0, 0xC0, 0xff),
		COLOR_RGBA(0xC0, 0xDC, 0xC0, 0xff),
		COLOR_RGBA(0xA6, 0xCA, 0xF0, 0xff)
	};
	int index, g, i;

	memset(gdrv_current_palette, 0, sizeof gdrv_current_palette);
	memcpy(gdrv_current_palette, sysPaletteColors, sizeof sysPaletteColors);

	for (index = 10; plt && index < 246; index++)
	{
		ColorRgba srcClr = plt[index];
		COLOR_SET_A(srcClr, 0xff);
		gdrv_current_palette[index] = srcClr;
		COLOR_SET_A(gdrv_current_palette[index], 2);
	}

	gdrv_current_palette[255] = COLOR_WHITE;

	for (g = 0; g < pb_record_table->Groups.count; g++)
	{
		GroupData *group = (GroupData *)pb_record_table->Groups.items[g];
		for (i = 0; i <= 2; i++)
		{
			gdrv_bitmap8 *bmp = GroupData_GetBitmap(group, i);
			if (bmp)
			{
				gdrv_ApplyPalette(bmp);
			}
		}
	}

	return 0;
}

void gdrv_fill_bitmap(gdrv_bitmap8 *bmp, int width, int height, int xOff, int yOff, u8 fillChar)
{
	gdrv_fill_bitmap_rgba(bmp, width, height, xOff, yOff, gdrv_current_palette[fillChar]);
}

void gdrv_fill_bitmap_rgba(gdrv_bitmap8 *bmp, int width, int height, int xOff, int yOff, ColorRgba fillColor)
{
	ColorRgba *bmpPtr;
	int x;

	if (bmp == render_vscreen)
		render_MarkDirty(xOff, yOff, width, height);

	bmpPtr = &bmp->BmpBufPtr1[bmp->Width * yOff + xOff];
	for (; height > 0; --height)
	{
		for (x = width; x > 0; --x)
			*bmpPtr++ = fillColor;
		bmpPtr += bmp->Stride - width;
	}
}

void gdrv_copy_bitmap(gdrv_bitmap8 *dstBmp, int width, int height, int xOff, int yOff, gdrv_bitmap8 *srcBmp,
                      int srcXOff, int srcYOff)
{
	ColorRgba *srcPtr, *dstPtr;
	int y;

	if (dstBmp == render_vscreen)
		render_MarkDirty(xOff, yOff, width, height);

	srcPtr = &srcBmp->BmpBufPtr1[srcBmp->Stride * srcYOff + srcXOff];
	dstPtr = &dstBmp->BmpBufPtr1[dstBmp->Stride * yOff + xOff];

	for (y = height; y > 0; --y)
	{
		memcpy(dstPtr, srcPtr, width * sizeof(ColorRgba));
		srcPtr += srcBmp->Stride;
		dstPtr += dstBmp->Stride;
	}
}

void gdrv_copy_bitmap_w_transparency(gdrv_bitmap8 *dstBmp, int width, int height, int xOff, int yOff,
                                     gdrv_bitmap8 *srcBmp, int srcXOff, int srcYOff)
{
	ColorRgba *srcPtr, *dstPtr;
	int y, x;

	if (dstBmp == render_vscreen)
		render_MarkDirty(xOff, yOff, width, height);

	srcPtr = &srcBmp->BmpBufPtr1[srcBmp->Stride * srcYOff + srcXOff];
	dstPtr = &dstBmp->BmpBufPtr1[dstBmp->Stride * yOff + xOff];

	for (y = height; y > 0; --y)
	{
		for (x = width; x > 0; --x)
		{
			if (*srcPtr)
				*dstPtr = *srcPtr;
			++srcPtr;
			++dstPtr;
		}

		srcPtr += srcBmp->Stride - width;
		dstPtr += dstBmp->Stride - width;
	}
}

void gdrv_ScrollBitmapHorizontal(gdrv_bitmap8 *bmp, int xStart)
{
	ColorRgba *srcPtr;
	int startOffset, endOffset, length;
	int y;

	if (bmp == render_vscreen)
		render_MarkDirty(0, 0, bmp->Width, bmp->Height);

	srcPtr = bmp->BmpBufPtr1;
	startOffset = xStart >= 0 ? 0 : -xStart;
	endOffset = xStart >= 0 ? xStart : 0;
	length = bmp->Width - abs(xStart);
	for (y = bmp->Height; y > 0; --y)
	{
		memmove(srcPtr + endOffset, srcPtr + startOffset, length * sizeof(ColorRgba));
		srcPtr += bmp->Stride;
	}
}

void gdrv_ApplyPalette(gdrv_bitmap8 *bmp)
{
	ColorRgba *dst;
	int y, x;

	if (bmp->BitmapType == BitmapTypes_None)
		return;
	assert(bmp->BitmapType != BitmapTypes_Spliced); /* "gdrv: wrong bitmap type" */
	assert(bmp->IndexedBmpPtr != NULL); /* "gdrv: non-indexed bitmap" */

	/* Apply palette, flip horizontally */
	dst = bmp->BmpBufPtr1;
	for (y = bmp->Height - 1; y >= 0; y--)
	{
		u8 *src = (u8 *)bmp->IndexedBmpPtr + bmp->IndexedStride * y;
		for (x = 0; x < bmp->Width; x++)
		{
			*dst++ = gdrv_current_palette[*src++];
		}
	}
}
