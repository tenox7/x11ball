/* partman.c - reads the DAT file. Converted from partman.cpp of
   SpaceCadetPinball. */

#include "partman.h"

#include <assert.h>

#include "gdrv.h"
#include "grpdata.h"
#include "zdrv.h"

static short partman__field_size[] =
{
	2, -1, 2, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0
};

/* LRead<uint8_t>: 0 at the end of the file. */
static u8 partman_LRead_u8(FILE *file)
{
	u8 Buffer = 0;
	fread(&Buffer, 1, 1, file);
	return Buffer;
}

/* LRead<uint32_t>: little-endian in the file; 0 at the end of the file. */
static u32 partman_LRead_u32(FILE *file)
{
	u8 Buffer[4];
	memset(Buffer, 0, sizeof Buffer);
	fread(Buffer, 1, sizeof Buffer, file);
	return rd_u32le(Buffer);
}

/* The number fields in memory are arrays of the host (see grpdata.h):
   decode the file bytes in place. Each value is read from its own bytes
   before it is written to the same place, and has the same size. */
static void partman_decode_field(int entryType, char *buffer, size_t fieldSize)
{
	size_t index;
	u8 *bytes = (u8 *)buffer;

	switch (entryType)
	{
	case FieldTypes_ShortValue:
	case FieldTypes_ShortArray:
		for (index = 0; index < fieldSize / 2; index++)
			((i16 *)buffer)[index] = rd_i16le(bytes + index * 2);
		break;
	case FieldTypes_FloatArray:
		for (index = 0; index < fieldSize / 4; index++)
			((float *)buffer)[index] = rd_f32le(bytes + index * 4);
		break;
	case FieldTypes_Palette:
		for (index = 0; index < fieldSize / 4; index++)
			((ColorRgba *)buffer)[index] = (ColorRgba)rd_u32le(bytes + index * 4);
		break;
	default:
		break;
	}
}

DatFile *partman_load_records(const char *lpFileName, int fullTiltMode)
{
	datFileHeader header;
	dat8BitBmpHeader bmpHeader;
	dat16BitBmpHeader zMapHeader;
	/* The bytes of datFileHeader, and a 0 after them for the strings. */
	u8 headerBuf[DATHDR_SIZE + 1];
	u8 bmpHeaderBuf[BMP8HDR_SIZE];
	u8 zMapHeaderBuf[BMP16HDR_SIZE];
	FILE *fileHandle;
	DatFile *datFile;
	int abortRead;
	int groupIndex;

	memset(&header, 0, sizeof header);
	memset(&bmpHeader, 0, sizeof bmpHeader);
	memset(&zMapHeader, 0, sizeof zMapHeader);
	memset(headerBuf, 0, sizeof headerBuf);

	fileHandle = fopen(lpFileName, "rb");
	if (fileHandle == NULL)
		return NULL;

	fread(headerBuf, 1, DATHDR_SIZE, fileHandle);
	memcpy(header.FileSignature, headerBuf + DATHDR_OFS_SIGNATURE, sizeof header.FileSignature);
	memcpy(header.AppName, headerBuf + DATHDR_OFS_APPNAME, sizeof header.AppName);
	memcpy(header.Description, headerBuf + DATHDR_OFS_DESCRIPTION, sizeof header.Description);
	header.FileSize = rd_i32le(headerBuf + DATHDR_OFS_FILESIZE);
	header.NumberOfGroups = rd_u16le(headerBuf + DATHDR_OFS_NUMGROUPS);
	header.SizeOfBody = rd_i32le(headerBuf + DATHDR_OFS_SIZEOFBODY);
	header.Unknown = rd_u16le(headerBuf + DATHDR_OFS_UNKNOWN);
	/* The strings are compared and copied from the bytes, as C++ did from
	   the packed struct (a string without its 0 goes on into the next
	   field). */
	if (strcmp("PARTOUT(4.0)RESOURCE", (const char *)headerBuf + DATHDR_OFS_SIGNATURE) != 0)
	{
		fclose(fileHandle);
		return NULL;
	}

	datFile = DatFile_new();
	if (!datFile)
	{
		fclose(fileHandle);
		return NULL;
	}

	datFile->AppName = xstrdup((const char *)headerBuf + DATHDR_OFS_APPNAME);
	datFile->Description = xstrdup((const char *)headerBuf + DATHDR_OFS_DESCRIPTION);

	if (header.Unknown)
	{
		char *unknownBuf = (char *)xmalloc(header.Unknown);
		if (!unknownBuf)
		{
			fclose(fileHandle);
			DatFile_delete(datFile);
			return NULL;
		}
		fread(unknownBuf, 1, header.Unknown, fileHandle);
		free(unknownBuf);
	}

	abortRead = 0;
	for (groupIndex = 0; !abortRead && groupIndex < header.NumberOfGroups; ++groupIndex)
	{
		u8 entryCount = partman_LRead_u8(fileHandle);
		GroupData *groupData = GroupData_new(groupIndex);
		int entryIndex;

		for (entryIndex = 0; entryIndex < entryCount; ++entryIndex)
		{
			EntryData *entryData = (EntryData *)xcalloc(sizeof(EntryData));
			int entryType = partman_LRead_u8(fileHandle);
			int fixedSize;
			size_t fieldSize;
			entryData->EntryType = entryType;

			fixedSize = partman__field_size[entryType];
			fieldSize = fixedSize >= 0 ? (u32)fixedSize : partman_LRead_u32(fileHandle);
			entryData->FieldSize = (int)fieldSize;

			if (entryType == FieldTypes_Bitmap8bit)
			{
				gdrv_bitmap8 *bmp;

				memset(bmpHeaderBuf, 0, sizeof bmpHeaderBuf);
				fread(bmpHeaderBuf, 1, BMP8HDR_SIZE, fileHandle);
				bmpHeader.Resolution = bmpHeaderBuf[BMP8HDR_OFS_RESOLUTION];
				bmpHeader.Width = rd_i16le(bmpHeaderBuf + BMP8HDR_OFS_WIDTH);
				bmpHeader.Height = rd_i16le(bmpHeaderBuf + BMP8HDR_OFS_HEIGHT);
				bmpHeader.XPosition = rd_i16le(bmpHeaderBuf + BMP8HDR_OFS_XPOSITION);
				bmpHeader.YPosition = rd_i16le(bmpHeaderBuf + BMP8HDR_OFS_YPOSITION);
				bmpHeader.Size = rd_i32le(bmpHeaderBuf + BMP8HDR_OFS_SIZE);
				bmpHeader.Flags = bmpHeaderBuf[BMP8HDR_OFS_FLAGS];
				assert((size_t)bmpHeader.Size + (size_t)BMP8HDR_SIZE == fieldSize);
				assert(bmpHeader.Resolution <= 2);

				bmp = gdrv_bitmap8_new_hdr(&bmpHeader);
				entryData->Buffer = (char *)bmp;
				/* 8-bit pixels, or the bytes of a spliced bitmap: GroupData
				   decodes those with rd_u16le. */
				fread(bmp->IndexedBmpPtr, 1, bmpHeader.Size, fileHandle);
			}
			else if (entryType == FieldTypes_Bitmap16bit)
			{
				/*Full tilt has extra byte(@0:resolution) in zMap*/
				unsigned int zMapResolution = 0u;
				size_t length;
				zmap_header_type *zMap;

				if (fullTiltMode)
				{
					zMapResolution = partman_LRead_u8(fileHandle);
					fieldSize--;

					/* -1 means universal resolution, maybe. FT demo .006 is the only known user. */
					if (zMapResolution == 0xff)
						zMapResolution = 0;

					assert(zMapResolution <= 2);
				}

				memset(zMapHeaderBuf, 0, sizeof zMapHeaderBuf);
				fread(zMapHeaderBuf, 1, BMP16HDR_SIZE, fileHandle);
				zMapHeader.Width = rd_i16le(zMapHeaderBuf + BMP16HDR_OFS_WIDTH);
				zMapHeader.Height = rd_i16le(zMapHeaderBuf + BMP16HDR_OFS_HEIGHT);
				zMapHeader.Stride = rd_i16le(zMapHeaderBuf + BMP16HDR_OFS_STRIDE);
				zMapHeader.Unknown0 = rd_i32le(zMapHeaderBuf + BMP16HDR_OFS_UNKNOWN0);
				zMapHeader.Unknown1_0 = rd_i16le(zMapHeaderBuf + BMP16HDR_OFS_UNKNOWN1_0);
				zMapHeader.Unknown1_1 = rd_i16le(zMapHeaderBuf + BMP16HDR_OFS_UNKNOWN1_1);
				length = fieldSize - BMP16HDR_SIZE;

				if (zMapHeader.Stride * zMapHeader.Height * 2u == length)
				{
					/* The depths are little-endian uint16_t in the file. */
					u8 *zBytes = (u8 *)xcalloc(length);
					size_t index;
					zMap = zmap_header_type_new(zMapHeader.Width, zMapHeader.Height, zMapHeader.Stride);
					zMap->Resolution = zMapResolution;
					fread(zBytes, 1, length, fileHandle);
					for (index = 0; index < length / 2; index++)
						zMap->ZPtr1[index] = rd_u16le(zBytes + index * 2);
					free(zBytes);
				}
				else
				{
					/* 3DPB .dat has zeroed zMap headers, in groups 497 and 498, skip them. */
					fseek(fileHandle, (int)length, SEEK_CUR);
					zMap = zmap_header_type_new(0, 0, 0);
				}
				entryData->Buffer = (char *)zMap;
			}
			else
			{
				char *entryBuffer = (char *)xmalloc(fieldSize);
				entryData->Buffer = entryBuffer;
				if (!entryBuffer)
				{
					abortRead = 1;
					break;
				}
				fread(entryBuffer, 1, fieldSize, fileHandle);
				partman_decode_field(entryType, entryBuffer, fieldSize);
			}

			GroupData_AddEntry(groupData, entryData);
		}

		ptrvec_push(&datFile->Groups, groupData);
	}

	fclose(fileHandle);
	if (datFile->Groups.count == header.NumberOfGroups)
	{
		DatFile_Finalize(datFile);
		return datFile;
	}
	DatFile_delete(datFile);
	return NULL;
}
