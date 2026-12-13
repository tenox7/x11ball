/* grpdata.h - the DAT file in memory: groups of fields. ANSI C89.
   From GroupData.h / GroupData.cpp.

   The fields in memory (EntryData.Buffer), as partman_load_records makes
   them. Numbers are in the format of the host, not of the file: partman
   decodes them with rd_i16le, rd_f32le and rd_u32le, into buffers from
   xmalloc (aligned for any type). So the game can cast Buffer to i16 *,
   float * (and to vector3 * or ramp_plane_type *, which are only floats)
   and ColorRgba *, as the C++ game does.
     ShortValue (0), ShortArray (10): i16[FieldSize / 2]
     FloatArray (11):                 float[FieldSize / 4]
     Palette (5):                     ColorRgba[FieldSize / 4], each
                                      rd_u32le of the 4 file bytes
     Bitmap8bit (1):                  gdrv_bitmap8 *
     Bitmap16bit (12):                zmap_header_type *
     GroupName (3), String (9), and the Unknown types: the file bytes.
   FieldSize stays the size in the file, in bytes.

   MsgFont and MsgFontChar (packed structs of C++) are only a file layout:
   PB_MSGFT.bin (msgfont_data). They are the byte offsets below. */

#ifndef GRPDATA_H
#define GRPDATA_H

#include "types.h"

enum FieldTypes
{
	FieldTypes_ShortValue = 0,  /* one 16-bit signed integer */
	FieldTypes_Bitmap8bit = 1,  /* sprite bitmap, 8 bpp, indexed color */
	FieldTypes_Unknown2 = 2,
	FieldTypes_GroupName = 3,   /* char[]; not all groups have names */
	FieldTypes_Unknown4 = 4,
	FieldTypes_Palette = 5,     /* 256 colors, 4 bytes each */
	FieldTypes_Unknown6 = 6,
	FieldTypes_Unknown7 = 7,
	FieldTypes_Unknown8 = 8,
	FieldTypes_String = 9,      /* char[] */
	FieldTypes_ShortArray = 10, /* 16-bit signed integers */
	FieldTypes_FloatArray = 11, /* 32-bit floats */
	FieldTypes_Bitmap16bit = 12 /* sprite depth map, 16 bpp, unsigned */
};

/* struct MsgFont (packed, 136 bytes with the first MsgFontChar):
   i16 GapWidth, i16 Unknown1, i16 Height, u8 CharWidths[128], then the
   chars 32..127, each a MsgFontChar: u8 Width, then Width * Height bytes. */
#define MSGFONT_OFS_GAPWIDTH 0
#define MSGFONT_OFS_UNKNOWN1 2
#define MSGFONT_OFS_HEIGHT 4
#define MSGFONT_OFS_CHARWIDTHS 6
#define MSGFONT_OFS_DATA 134
#define MSGFONT_SIZE 136 /* sizeof(MsgFont) */
#define MSGFONTCHAR_OFS_WIDTH 0
#define MSGFONTCHAR_OFS_DATA 1

struct EntryData
{
	int EntryType; /* FieldTypes */
	int FieldSize;
	char *Buffer;
};

/* EntryData(entryType, buffer): FieldSize -1. The C++ default constructor
   (all 0) is EntryData_new(0, NULL) with FieldSize then set to 0, or
   xcalloc. */
EntryData *EntryData_new(int entryType, char *buffer);
void EntryData_init(EntryData *self, int entryType, char *buffer);
/* ~EntryData(): deletes the bitmap, the zmap, or frees the buffer. */
void EntryData_destroy(EntryData *self);
void EntryData_delete(EntryData *self); /* destroy, then free; NULL is ok */

/* GroupName: std::string, here a copy (xstrdup) or NULL, freed by
   GroupData_delete. Entries: std::vector<EntryData *>, a ptrvec; use
   self->Entries.items[i] and .count for GetEntries, GetEntry and
   EntryCount. Bitmaps, ZMaps and NeedsSort are private in C++. */
struct GroupData
{
	int GroupId;
	char *GroupName;
	ptrvec Entries;
	gdrv_bitmap8 *Bitmaps[3];
	zmap_header_type *ZMaps[3];
	int NeedsSort;
};

/* SplitSplicedBitmap, SetBitmap and SetZMap (private) are static in
   grpdata.c. ReserveEntries is not needed. */
GroupData *GroupData_new(int groupId);
void GroupData_init(GroupData *self, int groupId);
/* ~GroupData() = default: frees GroupName and the Entries list, not the
   entries (DatFile_delete deletes them first, as in C++). */
void GroupData_destroy(GroupData *self);
void GroupData_delete(GroupData *self);
void GroupData_AddEntry(GroupData *self, EntryData *entry);
void GroupData_FinalizeGroup(GroupData *self);
gdrv_bitmap8 *GroupData_GetBitmap(const GroupData *self, int resolution);
zmap_header_type *GroupData_GetZMap(const GroupData *self, int resolution);

/* AppName and Description: std::string, here copies (xstrdup) or NULL,
   freed by DatFile_delete. Groups: std::vector<GroupData *>, a ptrvec. */
struct DatFile
{
	char *AppName;
	char *Description;
	ptrvec Groups;
};

/* AddMsgFont (private) is static in grpdata.c; it reads msgfont_data. */
DatFile *DatFile_new(void);
/* ~DatFile(): deletes the entries and the groups. */
void DatFile_destroy(DatFile *self);
void DatFile_delete(DatFile *self); /* destroy, then free; NULL is ok */
char *DatFile_field_nth(DatFile *self, int groupIndex, int targetEntryType, int skipFirstN);
char *DatFile_field(DatFile *self, int groupIndex, int entryType);
int DatFile_field_size_nth(DatFile *self, int groupIndex, int targetEntryType, int skipFirstN);
int DatFile_field_size(DatFile *self, int groupIndex, int targetEntryType);
int DatFile_record_labeled(DatFile *self, const char *targetGroupName);
char *DatFile_field_labeled(DatFile *self, const char *lpString, int fieldType);
gdrv_bitmap8 *DatFile_GetBitmap(DatFile *self, int groupIndex);
zmap_header_type *DatFile_GetZMap(DatFile *self, int groupIndex);
void DatFile_Finalize(DatFile *self);

#endif
