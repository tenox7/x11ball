/* loader.c - the table objects of the DAT file: visuals, materials,
   kickers, attributes, sounds. Converted from loader.cpp of
   SpaceCadetPinball. */

#include "loader.h"

#include "grpdata.h"
#include "tpbcomp.h"
#include "pb.h"
#include "sound.h"
#include "zdrv.h"

/* PathSeparator of pch.h ('\\' in the Win32 game), for the SOUND folder
   of Full Tilt. Nothing in the headers defines one: '/' is right for Unix.
   On VMS a subfolder is not "sound/name" (it would be "[.SOUND]name" in
   the directory spec of pb_BasePath), so Full Tilt sounds are not found
   there; their length is then -1 as in C++ when the file is missing. */
#define LOADER_PATH_SEPARATOR '/'


static errorMsg loader_loader_errors[] =
{
	{0, "Bad Handle"},
	{1, "No Type Field"},
	{2, "No Attributes Field"},
	{3, "Wrong Type: MATERIAL Expected"},
	{4, "Wrong Type: KICKER Expected"},
	{5, "Wrong Type: AN_OBJECT Expected"},
	{6, "Wrong Type: A_STATE Expected"},
	{7, "STATES (re)defined in a state"},
	{9, "Unrecognized Attribute"},
	{0x0A, "Unrecognized float Attribute"},
	{0x0B, "No float Attributes Field"},
	{0x0D, "float Attribute not found"},
	{0x0C, "state_index out of range"},
	{0x0F, "loader_material() reports failure"},
	{0x0E, "loader_kicker() reports failure"},
	{0x10, "loader_state_id() reports failure"},
	{0x8, "# walls doesn't match data size"},
	{0x11, "loader_query_visual_states()"},
	{0x12, "loader_query_visual()"},
	{0x15, "loader_material()"},
	{0x14, "loader_kicker()"},
	{0x16, "loader_query_attribute()"},
	{0x17, "loader_query_iattribute()"},
	{0x13, "loader_query_name()"},
	{0x18, "loader_state_id()"},
	{0x19, "loader_get_sound_id()"},
	{0x1A, "sound reference is not A_SOUND record"},
	{-1, "Unknown"},
};

static int loader_sound_count = 1;
static int loader_loader_sound_count;
DatFile *loader_loader_table;
static DatFile *loader_sound_record_table;
static soundListStruct loader_sound_list[65];


SpriteDataList *SpriteDataList_new(void)
{
	SpriteDataList *list = (SpriteDataList *)xcalloc(sizeof(SpriteDataList));
	list->Items = NULL;
	list->Count = 0;
	list->Cap = 0;
	return list;
}

void SpriteDataList_push(SpriteDataList *list, SpriteData item)
{
	if (list->Count == list->Cap)
	{
		list->Cap = list->Cap ? list->Cap * 2 : 4;
		list->Items = (SpriteData *)xrealloc(list->Items, list->Cap * sizeof(SpriteData));
	}
	list->Items[list->Count] = item;
	list->Count++;
}

void SpriteDataList_delete(SpriteDataList *list)
{
	if (!list)
		return;
	if (list->Items)
		free(list->Items);
	free(list);
}


int loader_error(int errorCode, int captionCode)
{
	errorMsg *curCode = loader_loader_errors;
	const char *errorText = NULL, *errorCaption = NULL;
	int index = 0;
	while (curCode->Code >= 0)
	{
		if (errorCode == curCode->Code)
			errorText = curCode->Message;
		if (captionCode == curCode->Code)
			errorCaption = curCode->Message;
		curCode++;
		index++;
	}

	if (!errorText)
		errorText = loader_loader_errors[index].Message;
	pb_ShowMessageBox(errorCaption, errorText);
	return -1;
}

void loader_default_vsi(visualStruct *visual)
{
	visual->CollisionGroup = 0;
	visual->Kicker.Threshold = 8.9999999e10f;
	visual->Kicker.HardHitSoundId = 0;
	visual->Smoothness = 0.94999999f;
	visual->Elasticity = 0.60000002f;
	visual->FloatArrCount = 0;
	visual->SoftHitSoundId = 0;
	visual->Bitmap.Bmp = NULL;
	visual->Bitmap.ZMap = NULL;
	visual->SoundIndex3 = 0;
	visual->SoundIndex4 = 0;
}

void loader_loadfrom(DatFile *datFile)
{
	int groupIndex;

	loader_loader_table = datFile;
	loader_sound_record_table = loader_loader_table;

	for (groupIndex = 0; groupIndex < datFile->Groups.count; ++groupIndex)
	{
		i16 *value = (i16 *)DatFile_field(datFile, groupIndex, FieldTypes_ShortValue);
		if (value && *value == 202)
		{
			if (loader_sound_count < 65)
			{
				loader_sound_list[loader_sound_count].WavePtr = NULL;
				loader_sound_list[loader_sound_count].GroupIndex = groupIndex;
				loader_sound_list[loader_sound_count].Loaded = 0;
				loader_sound_list[loader_sound_count].Duration = 0;
				loader_sound_count++;
			}
		}
	}
	loader_loader_sound_count = loader_sound_count;
}

void loader_unload(void)
{
	int index;
	for (index = 1; index < loader_sound_count; ++index)
	{
		sound_FreeSound(loader_sound_list[index].WavePtr);
		loader_sound_list[index].WavePtr = NULL;
		loader_sound_list[index].GroupIndex = 0;
		loader_sound_list[index].Loaded = 0;
		loader_sound_list[index].Duration = 0.0f;
	}

	loader_sound_count = 1;
}

int loader_get_sound_id(int groupIndex)
{
	i16 soundIndex = 1;
	if (loader_sound_count <= 1)
	{
		loader_error(25, 26);
		return -1;
	}

	while (loader_sound_list[soundIndex].GroupIndex != groupIndex)
	{
		++soundIndex;
		if (soundIndex >= loader_sound_count)
		{
			loader_error(25, 26);
			return -1;
		}
	}

	if (!loader_sound_list[soundIndex].Loaded && !loader_sound_list[soundIndex].WavePtr)
	{
		/* WaveHeader wavHeader{}: the 44 bytes of the file. */
		u8 wavHeader[WAVEHDR_SIZE];
		int soundGroupId;

		memset(wavHeader, 0, sizeof wavHeader);
		soundGroupId = loader_sound_list[soundIndex].GroupIndex;
		loader_sound_list[soundIndex].Duration = 0.0;
		if (soundGroupId > 0 && !pb_quickFlag)
		{
			i16 *value = (i16 *)DatFile_field(loader_loader_table, soundGroupId, FieldTypes_ShortValue);
			if (value && *value == 202)
			{
				/* File name is in lower case, while game data is usually in upper case. */
				const char *fieldName = DatFile_field(loader_loader_table, soundGroupId, FieldTypes_String);
				char *fileName = (char *)xmalloc(strlen(fieldName) + 7);
				char *filePath = NULL;
				float duration = -1;
				int i;

				fileName[0] = 0;
				if (pb_FullTiltMode)
				{
					/* FT sounds are in SOUND subfolder */
					sprintf(fileName, "sound%c", LOADER_PATH_SEPARATOR);
				}
				strcat(fileName, fieldName);

				for (i = 0; i < 2; i++)
				{
					FILE *file;

					if (i == 1)
						str_upper(fileName);

					if (filePath)
						free(filePath);
					filePath = pb_make_path_name(fileName);
					file = fopen(filePath, "rb");
					if (file)
					{
						u32 data_size;
						u16 channels;
						u16 bits_per_sample;
						u32 sample_rate;
						double sampleCount;

						fread(wavHeader, 1, sizeof wavHeader, file);
						fclose(file);
						data_size = rd_u32le(wavHeader + WAVEHDR_OFS_DATA_SIZE);
						channels = rd_u16le(wavHeader + WAVEHDR_OFS_CHANNELS);
						bits_per_sample = rd_u16le(wavHeader + WAVEHDR_OFS_BITS_PER_SAMPLE);
						sample_rate = rd_u32le(wavHeader + WAVEHDR_OFS_SAMPLE_RATE);
						sampleCount = data_size / (channels * (bits_per_sample / 8.0));
						duration = (float)(sampleCount / sample_rate);
						break;
					}
				}

				loader_sound_list[soundIndex].Duration = duration;
				loader_sound_list[soundIndex].WavePtr = sound_LoadWaveFile(filePath);
				free(filePath);
				free(fileName);
			}
		}
	}

	++loader_sound_list[soundIndex].Loaded;
	return soundIndex;
}


int loader_query_handle(const char *lpString)
{
	return DatFile_record_labeled(loader_loader_table, lpString);
}

i16 loader_query_visual_states(int groupIndex)
{
	i16 result;
	i16 *shortArr;
	if (groupIndex < 0)
		return (i16)loader_error(0, 17);
	shortArr = (i16 *)DatFile_field(loader_loader_table, groupIndex, FieldTypes_ShortArray);
	if (shortArr && *shortArr == 100)
		result = shortArr[1];
	else
		result = 1;
	return result;
}

char *loader_query_name(int groupIndex)
{
	if (groupIndex < 0)
	{
		loader_error(0, 19);
		return NULL;
	}

	return DatFile_field(loader_loader_table, groupIndex, FieldTypes_GroupName);
}

i16 *loader_query_iattribute(int groupIndex, int firstValue, int *arraySize)
{
	int skipIndex;

	if (groupIndex < 0)
	{
		loader_error(0, 22);
		return NULL;
	}

	for (skipIndex = 0;; ++skipIndex)
	{
		i16 *shortArr = (i16 *)DatFile_field_nth(loader_loader_table, groupIndex,
		                                         FieldTypes_ShortArray, skipIndex);
		if (!shortArr)
			break;
		if (*shortArr == firstValue)
		{
			*arraySize = DatFile_field_size(loader_loader_table, groupIndex, FieldTypes_ShortArray) / 2 - 1;
			return shortArr + 1;
		}
	}

	loader_error(2, 23);
	*arraySize = 0;
	return NULL;
}

float *loader_query_float_attribute(int groupIndex, int groupIndexOffset, int firstValue)
{
	int stateId;
	int skipIndex;

	if (groupIndex < 0)
	{
		loader_error(0, 22);
		return NULL;
	}

	stateId = loader_state_id(groupIndex, groupIndexOffset);
	if (stateId < 0)
	{
		loader_error(16, 22);
		return NULL;
	}

	for (skipIndex = 0;; ++skipIndex)
	{
		float *floatArr = (float *)DatFile_field_nth(loader_loader_table, stateId, FieldTypes_FloatArray,
		                                             skipIndex);
		if (!floatArr)
			break;
		if ((i16)FFLOOR(*floatArr) == firstValue)
			return floatArr + 1;
	}

	loader_error(13, 22);
	return NULL;
}

/* C++ returned NAN on an error, and took a NAN defVal as "no default". C
   has no NaN: the game always gives a default, which is returned when the
   attribute is not found (the C++ !isnan(defVal) branch); the other errors
   return 0.0f after loader_error. */
float loader_query_float_attr_def(int groupIndex, int groupIndexOffset, int firstValue, float defVal)
{
	int stateId;
	int skipIndex;

	if (groupIndex < 0)
	{
		loader_error(0, 22);
		return 0.0f;
	}

	stateId = loader_state_id(groupIndex, groupIndexOffset);
	if (stateId < 0)
	{
		loader_error(16, 22);
		return 0.0f;
	}

	for (skipIndex = 0;; ++skipIndex)
	{
		float *floatArr = (float *)DatFile_field_nth(loader_loader_table,
		                                             stateId, FieldTypes_FloatArray, skipIndex);
		if (!floatArr)
			break;
		if ((i16)FFLOOR(*floatArr) == firstValue)
			return floatArr[1];
	}

	return defVal;
}

int loader_material(int groupIndex, visualStruct *visual)
{
	i16 *shortArr;
	float *floatArr;
	int floatArrLength;
	int index;

	if (groupIndex < 0)
		return loader_error(0, 21);
	shortArr = (i16 *)DatFile_field(loader_loader_table, groupIndex, FieldTypes_ShortValue);
	if (!shortArr)
		return loader_error(1, 21);
	if (*shortArr != 300)
		return loader_error(3, 21);
	floatArr = (float *)DatFile_field(loader_loader_table, groupIndex, FieldTypes_FloatArray);
	if (!floatArr)
		return loader_error(11, 21);

	floatArrLength = DatFile_field_size(loader_loader_table, groupIndex, FieldTypes_FloatArray) / 4;
	for (index = 0; index < floatArrLength; index += 2)
	{
		switch ((int)FFLOOR(floatArr[index]))
		{
		case 301:
			visual->Smoothness = floatArr[index + 1];
			break;
		case 302:
			visual->Elasticity = floatArr[index + 1];
			break;
		case 304:
			visual->SoftHitSoundId = loader_get_sound_id((int)FFLOOR(floatArr[index + 1]));
			break;
		default:
			return loader_error(9, 21);
		}
	}
	return 0;
}

float loader_play_sound(int soundIndex, TPinballComponent *soundSource, const char *info)
{
	if (soundIndex <= 0)
		return 0.0;
	sound_PlaySound(loader_sound_list[soundIndex].WavePtr, pb_time_ticks, soundSource, info);
	return loader_sound_list[soundIndex].Duration;
}

int loader_state_id(int groupIndex, int groupIndexOffset)
{
	i16 *shortArr;
	i16 visualState = loader_query_visual_states(groupIndex);
	if (visualState <= 0)
		return loader_error(12, 24);
	shortArr = (i16 *)DatFile_field(loader_loader_table, groupIndex, FieldTypes_ShortValue);
	if (!shortArr)
		return loader_error(1, 24);
	if (*shortArr != 200)
		return loader_error(5, 24);
	if (groupIndexOffset > visualState)
		return loader_error(12, 24);
	if (!groupIndexOffset)
		return groupIndex;

	groupIndex += groupIndexOffset;
	shortArr = (i16 *)DatFile_field(loader_loader_table, groupIndex, FieldTypes_ShortValue);
	if (!shortArr)
		return loader_error(1, 24);
	if (*shortArr != 201)
		return loader_error(6, 24);
	return groupIndex;
}

int loader_kicker(int groupIndex, visualKickerStruct *kicker)
{
	i16 *shortArr;
	float *floatArr;
	int floatArrLength;
	int index;

	if (groupIndex < 0)
		return loader_error(0, 20);
	shortArr = (i16 *)DatFile_field(loader_loader_table, groupIndex, FieldTypes_ShortValue);
	if (!shortArr)
		return loader_error(1, 20);
	if (*shortArr != 400)
		return loader_error(4, 20);
	floatArr = (float *)DatFile_field(loader_loader_table, groupIndex, FieldTypes_FloatArray);
	if (!floatArr)
		return loader_error(11, 20);
	floatArrLength = DatFile_field_size(loader_loader_table, groupIndex, FieldTypes_FloatArray) / 4;
	if (floatArrLength <= 0)
		return 0;

	for (index = 0; index < floatArrLength;)
	{
		/* floor(*floatArr++) */
		int floorVal = (int)FFLOOR(*floatArr);
		floatArr++;
		switch (floorVal)
		{
		case 401:
			kicker->Threshold = *floatArr;
			break;
		case 402:
			kicker->Boost = *floatArr;
			break;
		case 403:
			kicker->ThrowBallMult = *floatArr;
			break;
		case 404:
			kicker->ThrowBallDirection = *(vector3 *)floatArr;
			floatArr += 3;
			index += 4;
			break;
		case 405:
			kicker->ThrowBallAngleMult = *floatArr;
			break;
		case 406:
			kicker->HardHitSoundId = loader_get_sound_id((int)FFLOOR(*floatArr));
			break;
		default:
			return loader_error(10, 20);
		}
		if (floorVal != 404)
		{
			floatArr++;
			index += 2;
		}
	}
	return 0;
}


int loader_query_visual(int groupIndex, int groupIndexOffset, visualStruct *visual)
{
	int stateId;
	gdrv_bitmap8 *bmp;
	zmap_header_type *zMap;
	i16 *shortArr;
	float *floatArr;
	int floatVal;

	loader_default_vsi(visual);
	if (groupIndex < 0)
		return loader_error(0, 18);
	stateId = loader_state_id(groupIndex, groupIndexOffset);
	if (stateId < 0)
		return loader_error(16, 18);

	bmp = DatFile_GetBitmap(loader_loader_table, stateId);
	zMap = DatFile_GetZMap(loader_loader_table, stateId);
	visual->Bitmap.Bmp = bmp;
	visual->Bitmap.ZMap = zMap;

	shortArr = (i16 *)DatFile_field(loader_loader_table, stateId, FieldTypes_ShortArray);
	if (shortArr)
	{
		unsigned int shortArrSize = DatFile_field_size(loader_loader_table, stateId, FieldTypes_ShortArray);
		unsigned int index;
		for (index = 0u; index < shortArrSize / 2;)
		{
			switch (shortArr[0])
			{
			case 100:
				if (groupIndexOffset)
					return loader_error(7, 18);
				break;
			case 300:
				if (loader_material(shortArr[1], visual))
					return loader_error(15, 18);
				break;
			case 304:
				visual->SoftHitSoundId = loader_get_sound_id(shortArr[1]);
				break;
			case 400:
				if (loader_kicker(shortArr[1], &visual->Kicker))
					return loader_error(14, 18);
				break;
			case 406:
				visual->Kicker.HardHitSoundId = loader_get_sound_id(shortArr[1]);
				break;
			case 602:
				visual->CollisionGroup |= 1 << shortArr[1];
				break;
			case 1100:
				visual->SoundIndex4 = loader_get_sound_id(shortArr[1]);
				break;
			case 1101:
				visual->SoundIndex3 = loader_get_sound_id(shortArr[1]);
				break;
			case 1500:
				shortArr += 7;
				index += 7;
				break;
			default:
				return loader_error(9, 18);
			}
			shortArr += 2;
			index += 2;
		}
	}

	if (!visual->CollisionGroup)
		visual->CollisionGroup = 1;
	floatArr = (float *)DatFile_field(loader_loader_table, stateId, FieldTypes_FloatArray);
	if (!floatArr)
		return 0;
	if (*floatArr != 600.0f)
		return 0;

	visual->FloatArrCount = DatFile_field_size(loader_loader_table, stateId, FieldTypes_FloatArray) / 4 / 2 - 2;
	floatVal = (int)(FFLOOR(floatArr[1]) - 1.0f);
	switch (floatVal)
	{
	case 0:
		visual->FloatArrCount = 1;
		break;
	case 1:
		visual->FloatArrCount = 2;
		break;
	default:
		if (floatVal != visual->FloatArrCount)
			return loader_error(8, 18);
		break;
	}

	visual->FloatArr = floatArr + 2;
	return 0;
}
