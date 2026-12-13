/* partman.h - reads the DAT file. ANSI C89. From partman.h / partman.cpp.

   The C++ headers (packed structs, read with fread) are here plain structs
   in the format of the host, and the byte offsets of their fields in the
   file. partman.c reads the bytes of a header into a u8 buffer, then each
   field with rd_u16le, rd_i16le, rd_i32le (util.h). See grpdata.h for the
   fields in memory. */

#ifndef PARTMAN_H
#define PARTMAN_H

#include "types.h"

enum bmp8Flags
{
	bmp8Flags_RawBmpUnaligned = 1 << 0,
	bmp8Flags_DibBitmap = 1 << 1,
	bmp8Flags_Spliced = 1 << 2
};

/* datFileHeader: 183 bytes */
#define DATHDR_OFS_SIGNATURE 0     /* char[21] */
#define DATHDR_OFS_APPNAME 21      /* char[50] */
#define DATHDR_OFS_DESCRIPTION 71  /* char[100] */
#define DATHDR_OFS_FILESIZE 171    /* i32 */
#define DATHDR_OFS_NUMGROUPS 175   /* u16 */
#define DATHDR_OFS_SIZEOFBODY 177  /* i32 */
#define DATHDR_OFS_UNKNOWN 181     /* u16 */
#define DATHDR_SIZE 183

struct datFileHeader
{
	char FileSignature[21];
	char AppName[50];
	char Description[100];
	i32 FileSize;
	u16 NumberOfGroups;
	i32 SizeOfBody;
	u16 Unknown;
};

/* dat8BitBmpHeader: 14 bytes */
#define BMP8HDR_OFS_RESOLUTION 0   /* u8 */
#define BMP8HDR_OFS_WIDTH 1        /* i16 */
#define BMP8HDR_OFS_HEIGHT 3       /* i16 */
#define BMP8HDR_OFS_XPOSITION 5    /* i16 */
#define BMP8HDR_OFS_YPOSITION 7    /* i16 */
#define BMP8HDR_OFS_SIZE 9         /* i32 */
#define BMP8HDR_OFS_FLAGS 13       /* u8, bmp8Flags */
#define BMP8HDR_SIZE 14

struct dat8BitBmpHeader
{
	u8 Resolution;
	i16 Width;
	i16 Height;
	i16 XPosition;
	i16 YPosition;
	i32 Size;
	u8 Flags; /* bmp8Flags */
};

/* bool IsFlagSet(bmp8Flags flag) const */
#define dat8BitBmpHeader_IsFlagSet(self, flag) (((self)->Flags & (flag)) != 0)

/* dat16BitBmpHeader: 14 bytes */
#define BMP16HDR_OFS_WIDTH 0       /* i16 */
#define BMP16HDR_OFS_HEIGHT 2      /* i16 */
#define BMP16HDR_OFS_STRIDE 4      /* i16 */
#define BMP16HDR_OFS_UNKNOWN0 6    /* i32 */
#define BMP16HDR_OFS_UNKNOWN1_0 10 /* i16 */
#define BMP16HDR_OFS_UNKNOWN1_1 12 /* i16 */
#define BMP16HDR_SIZE 14

struct dat16BitBmpHeader
{
	i16 Width;
	i16 Height;
	i16 Stride;
	i32 Unknown0;
	i16 Unknown1_0;
	i16 Unknown1_1;
};

/* class partman. _field_size and LRead (a template) are static in
   partman.c (LRead<uint8_t>, LRead<uint32_t>: read the bytes, then rd_*). */
DatFile *partman_load_records(const char *lpFileName, int fullTiltMode);

#endif
