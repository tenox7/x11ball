/* grpdata.c - the DAT file in memory: groups of fields. Converted from
   GroupData.cpp of SpaceCadetPinball. */

#include "grpdata.h"

#include <assert.h>

#include "fullscrn.h"
#include "gdrv.h"
#include "msgfont.h"
#include "partman.h"
#include "pb.h"
#include "zdrv.h"


EntryData *EntryData_new(int entryType, char *buffer)
{
	EntryData *self = (EntryData *)xcalloc(sizeof(EntryData));
	EntryData_init(self, entryType, buffer);
	return self;
}

void EntryData_init(EntryData *self, int entryType, char *buffer)
{
	self->EntryType = entryType;
	self->FieldSize = -1;
	self->Buffer = buffer;
}

void EntryData_destroy(EntryData *self)
{
	if (self->Buffer)
	{
		if (self->EntryType == FieldTypes_Bitmap8bit)
		{
			gdrv_bitmap8_delete((gdrv_bitmap8 *)self->Buffer);
		}
		else if (self->EntryType == FieldTypes_Bitmap16bit)
		{
			zmap_header_type_delete((zmap_header_type *)self->Buffer);
		}
		else
			free(self->Buffer);
	}
}

void EntryData_delete(EntryData *self)
{
	if (!self)
		return;
	EntryData_destroy(self);
	free(self);
}


static void GroupData_SplitSplicedBitmap(const gdrv_bitmap8 *srcBmp, gdrv_bitmap8 *bmp, zmap_header_type *zMap);
static void GroupData_SetBitmap(GroupData *self, gdrv_bitmap8 *bmp);
static void GroupData_SetZMap(GroupData *self, zmap_header_type *zMap);

GroupData *GroupData_new(int groupId)
{
	GroupData *self = (GroupData *)xcalloc(sizeof(GroupData));
	GroupData_init(self, groupId);
	return self;
}

void GroupData_init(GroupData *self, int groupId)
{
	self->GroupName = NULL;
	ptrvec_init(&self->Entries);
	self->NeedsSort = 0;
	self->GroupId = groupId;
}

void GroupData_destroy(GroupData *self)
{
	if (self->GroupName)
		free(self->GroupName);
	self->GroupName = NULL;
	ptrvec_free(&self->Entries);
}

void GroupData_delete(GroupData *self)
{
	if (!self)
		return;
	GroupData_destroy(self);
	free(self);
}

void GroupData_AddEntry(GroupData *self, EntryData *entry)
{
	int addEntry = 1;
	switch (entry->EntryType)
	{
	case FieldTypes_GroupName:
		if (self->GroupName)
			free(self->GroupName);
		self->GroupName = xstrdup(entry->Buffer);
		break;
	case FieldTypes_Bitmap8bit:
		{
			gdrv_bitmap8 *srcBmp = (gdrv_bitmap8 *)entry->Buffer;
			if (srcBmp->BitmapType == BitmapTypes_Spliced)
			{
				/* Get rid of spliced bitmap early on, to simplify render pipeline */
				gdrv_bitmap8 *bmp = gdrv_bitmap8_new(srcBmp->Width, srcBmp->Height, 1, 1);
				zmap_header_type *zMap = zmap_header_type_new(srcBmp->Width, srcBmp->Height, srcBmp->Width);
				GroupData_SplitSplicedBitmap(srcBmp, bmp, zMap);

				self->NeedsSort = 1;
				addEntry = 0;
				GroupData_AddEntry(self, EntryData_new(FieldTypes_Bitmap8bit, (char *)bmp));
				GroupData_AddEntry(self, EntryData_new(FieldTypes_Bitmap16bit, (char *)zMap));
				EntryData_delete(entry);
			}
			else
			{
				GroupData_SetBitmap(self, srcBmp);
			}
			break;
		}
	case FieldTypes_Bitmap16bit:
		{
			GroupData_SetZMap(self, (zmap_header_type *)entry->Buffer);
			break;
		}
	default: break;
	}

	if (addEntry)
		ptrvec_push(&self->Entries, entry);
}

/* The lambda of std::sort in FinalizeGroup. */
static int GroupData_EntryLess(const void *lhs, const void *rhs)
{
	return ((const EntryData *)lhs)->EntryType < ((const EntryData *)rhs)->EntryType;
}

void GroupData_FinalizeGroup(GroupData *self)
{
	if (self->NeedsSort)
	{
		/* Entries within a group are sorted by EntryType, in ascending order.
		   Dat files follow this rule, zMaps inserted in the middle break it. */
		self->NeedsSort = 0;
		sort_ptrs(self->Entries.items, self->Entries.count, GroupData_EntryLess);
	}
}

gdrv_bitmap8 *GroupData_GetBitmap(const GroupData *self, int resolution)
{
	return self->Bitmaps[resolution];
}

zmap_header_type *GroupData_GetZMap(const GroupData *self, int resolution)
{
	return self->ZMaps[resolution];
}

/* The spliced bitmap in IndexedBmpPtr is the file data: little-endian
   uint16_t values (stride, count, then count times depth and a pixel byte),
   not aligned. C++ read them through a uint16_t pointer; here they are read
   with rd_i16le and rd_u16le from a byte pointer, which moves the same way
   (2 bytes for each uint16_t, 1 byte for the pixel). */
static void GroupData_SplitSplicedBitmap(const gdrv_bitmap8 *srcBmp, gdrv_bitmap8 *bmp, zmap_header_type *zMap)
{
	i16 tableWidth;
	const u8 *src;
	int dstInd;

	assert(srcBmp->BitmapType == BitmapTypes_Spliced);

	memset(bmp->IndexedBmpPtr, 0xff, bmp->Stride * bmp->Height);
	bmp->XPosition = srcBmp->XPosition;
	bmp->YPosition = srcBmp->YPosition;
	bmp->Resolution = srcBmp->Resolution;

	zdrv_fill(zMap, zMap->Width, zMap->Height, 0, 0, 0xFFFF);
	zMap->Resolution = srcBmp->Resolution;

	tableWidth = fullscrn_resolution_array[srcBmp->Resolution].TableWidth;
	src = (const u8 *)srcBmp->IndexedBmpPtr;
	for (dstInd = 0;;)
	{
		i16 stride = rd_i16le(src);
		u16 count;
		src += 2;
		if (stride < 0)
			break;

		/* Stride is in terms of dst stride, hardcoded to match vScreen width in current resolution */
		if (stride > bmp->Width)
		{
			stride += bmp->Width - tableWidth;
			assert(stride >= 0);
		}

		dstInd += stride;
		count = rd_u16le(src);
		src += 2;
		for (; count; count--)
		{
			u16 depth = rd_u16le(src);
			src += 2;
			bmp->IndexedBmpPtr[dstInd] = *(const char *)src;
			zMap->ZPtr1[dstInd] = depth;

			src++;
			dstInd++;
		}
	}
}

static void GroupData_SetBitmap(GroupData *self, gdrv_bitmap8 *bmp)
{
	zmap_header_type *zMap;

	assert(self->Bitmaps[bmp->Resolution] == NULL);
	self->Bitmaps[bmp->Resolution] = bmp;

	zMap = self->ZMaps[bmp->Resolution];
	if (zMap)
	{
		assert(bmp->Width == zMap->Width && bmp->Height == zMap->Height);
	}
}

static void GroupData_SetZMap(GroupData *self, zmap_header_type *zMap)
{
	gdrv_bitmap8 *bmp;

	/* Flip zMap to match with flipped non-indexed bitmaps */
	zdrv_FlipZMapHorizontally(zMap);

	assert(self->ZMaps[zMap->Resolution] == NULL);
	self->ZMaps[zMap->Resolution] = zMap;

	bmp = self->Bitmaps[zMap->Resolution];
	if (bmp)
	{
		assert(bmp->Width == zMap->Width && bmp->Height == zMap->Height);
	}
}


static void DatFile_AddMsgFont(DatFile *self, const u8 *font, const char *fontName);

DatFile *DatFile_new(void)
{
	DatFile *self = (DatFile *)xcalloc(sizeof(DatFile));
	self->AppName = NULL;
	self->Description = NULL;
	ptrvec_init(&self->Groups);
	return self;
}

void DatFile_destroy(DatFile *self)
{
	int groupIndex, entryIndex;
	for (groupIndex = 0; groupIndex < self->Groups.count; groupIndex++)
	{
		GroupData *group = (GroupData *)self->Groups.items[groupIndex];
		if (!group)
			continue;

		for (entryIndex = 0; entryIndex < group->Entries.count; entryIndex++)
		{
			EntryData_delete((EntryData *)group->Entries.items[entryIndex]);
		}
		GroupData_delete(group);
	}
	ptrvec_free(&self->Groups);
	if (self->AppName)
		free(self->AppName);
	self->AppName = NULL;
	if (self->Description)
		free(self->Description);
	self->Description = NULL;
}

void DatFile_delete(DatFile *self)
{
	if (!self)
		return;
	DatFile_destroy(self);
	free(self);
}

char *DatFile_field(DatFile *self, int groupIndex, int targetEntryType)
{
	GroupData *group;
	int index;

	assert(targetEntryType != FieldTypes_Bitmap8bit && targetEntryType != FieldTypes_Bitmap16bit);

	group = (GroupData *)self->Groups.items[groupIndex];
	for (index = 0; index < group->Entries.count; index++)
	{
		EntryData *entry = (EntryData *)group->Entries.items[index];
		if (entry->EntryType == targetEntryType)
		{
			return entry->Buffer;
		}
		if (entry->EntryType > targetEntryType)
			break;
	}
	return NULL;
}


char *DatFile_field_nth(DatFile *self, int groupIndex, int targetEntryType, int skipFirstN)
{
	GroupData *group;
	int skipCount;
	int index;

	assert(targetEntryType != FieldTypes_Bitmap8bit && targetEntryType != FieldTypes_Bitmap16bit);

	group = (GroupData *)self->Groups.items[groupIndex];
	skipCount = 0;
	for (index = 0; index < group->Entries.count; index++)
	{
		EntryData *entry = (EntryData *)group->Entries.items[index];
		if (entry->EntryType > targetEntryType)
			break;
		if (entry->EntryType == targetEntryType)
			if (skipCount++ == skipFirstN)
				return entry->Buffer;
	}
	return NULL;
}

int DatFile_field_size_nth(DatFile *self, int groupIndex, int targetEntryType, int skipFirstN)
{
	GroupData *group = (GroupData *)self->Groups.items[groupIndex];
	int skipCount = 0;
	int index;
	for (index = 0; index < group->Entries.count; index++)
	{
		EntryData *entry = (EntryData *)group->Entries.items[index];
		if (entry->EntryType > targetEntryType)
			return 0;
		if (entry->EntryType == targetEntryType)
			if (skipCount++ == skipFirstN)
				return entry->FieldSize;
	}
	return 0;
}

int DatFile_field_size(DatFile *self, int groupIndex, int targetEntryType)
{
	return DatFile_field_size_nth(self, groupIndex, targetEntryType, 0);
}

int DatFile_record_labeled(DatFile *self, const char *targetGroupName)
{
	size_t targetLength = strlen(targetGroupName);
	int groupIndex;
	for (groupIndex = self->Groups.count - 1; groupIndex >= 0; --groupIndex)
	{
		unsigned int index;
		char *groupName = DatFile_field(self, groupIndex, FieldTypes_GroupName);
		if (!groupName)
			continue;

		index = 0u;
		for (; index < targetLength; index++)
			if (targetGroupName[index] != groupName[index])
				break;
		if (index == targetLength && !targetGroupName[index] && !groupName[index])
			return groupIndex;
	}

	return -1;
}

char *DatFile_field_labeled(DatFile *self, const char *lpString, int fieldType)
{
	int groupIndex = DatFile_record_labeled(self, lpString);
	return groupIndex < 0 ? NULL : DatFile_field(self, groupIndex, fieldType);
}

gdrv_bitmap8 *DatFile_GetBitmap(DatFile *self, int groupIndex)
{
	GroupData *group = (GroupData *)self->Groups.items[groupIndex];
	return GroupData_GetBitmap(group, fullscrn_GetResolution());
}

zmap_header_type *DatFile_GetZMap(DatFile *self, int groupIndex)
{
	GroupData *group = (GroupData *)self->Groups.items[groupIndex];
	return GroupData_GetZMap(group, fullscrn_GetResolution());
}

void DatFile_Finalize(DatFile *self)
{
	int index;

	if (!pb_FullTiltMode)
	{
		int groupIndex = DatFile_record_labeled(self, "pbmsg_ft");
		assert(groupIndex < 0);
		(void)groupIndex;

		/* Load 3DPB font into dat to simplify pipeline.
		   The font is PB_MSGFT.bin: the C++ game had it as an RCDATA
		   resource, here it is the array msgfont_data (msgfont.h). */
		if (msgfont_size >= MSGFONT_SIZE)
			DatFile_AddMsgFont(self, msgfont_data, "pbmsg_ft");

		/* PINBALL2.MID is an alternative font provided in 3DPB data.
		   Scaled down because it is too large for top text box. The C++
		   code that loads it is commented out. */
	}

	for (index = 0; index < self->Groups.count; index++)
	{
		GroupData_FinalizeGroup((GroupData *)self->Groups.items[index]);
	}
}

/* font: the bytes of a MsgFont (PB_MSGFT.bin), see MSGFONT_OFS_* in
   grpdata.h. */
static void DatFile_AddMsgFont(DatFile *self, const u8 *font, const char *fontName)
{
	int groupId = ((GroupData *)self->Groups.items[self->Groups.count - 1])->GroupId + 1;
	const u8 *ptrToData = font + MSGFONT_OFS_DATA;
	i16 fontHeight = rd_i16le(font + MSGFONT_OFS_HEIGHT);
	int charInd;
	for (charInd = 32; charInd < 128; charInd++, groupId++)
	{
		const u8 *curChar = ptrToData;
		u8 curCharWidth = curChar[MSGFONTCHAR_OFS_WIDTH];
		gdrv_bitmap8 *bmp;
		const u8 *srcPtr;
		char *dstPtr;
		int y;
		GroupData *group;

		assert(curCharWidth == font[MSGFONT_OFS_CHARWIDTHS + charInd]);
		ptrToData += curCharWidth * fontHeight + 1;

		bmp = gdrv_bitmap8_new(curCharWidth, fontHeight, 1, 1);
		srcPtr = curChar + MSGFONTCHAR_OFS_DATA;
		dstPtr = &bmp->IndexedBmpPtr[bmp->Stride * (bmp->Height - 1)];
		for (y = 0; y < fontHeight; ++y)
		{
			memcpy(dstPtr, srcPtr, curCharWidth);
			srcPtr += curCharWidth;
			dstPtr -= bmp->Stride;
		}

		group = GroupData_new(groupId);
		GroupData_AddEntry(group, EntryData_new(FieldTypes_Bitmap8bit, (char *)bmp));
		if (charInd == 32)
		{
			/* First font group holds font name and gap width */
			char *groupName = (char *)xmalloc(strlen(fontName) + 1);
			char *gaps;
			strcpy(groupName, fontName);
			GroupData_AddEntry(group, EntryData_new(FieldTypes_GroupName, groupName));

			/* A ShortArray field in memory is an i16 array of the host. */
			gaps = (char *)xmalloc(2);
			*(i16 *)gaps = rd_i16le(font + MSGFONT_OFS_GAPWIDTH);
			GroupData_AddEntry(group, EntryData_new(FieldTypes_ShortArray, gaps));
		}
		else
		{
			char *groupName = (char *)xmalloc(30);
			sprintf(groupName, "char %d='%c'", charInd, charInd);
			GroupData_AddEntry(group, EntryData_new(FieldTypes_GroupName, groupName));
		}

		ptrvec_push(&self->Groups, group);
	}
}
