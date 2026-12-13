/* loader.h - the table objects of the DAT file: visuals, materials,
   kickers, attributes, sounds. ANSI C89. From loader.h / loader.cpp. */

#ifndef LOADER_H
#define LOADER_H

#include "maths.h"

struct errorMsg
{
	int Code;
	const char *Message;
};

struct soundListStruct
{
	WaveSample *WavePtr;
	int GroupIndex;
	int Loaded;
	float Duration;
};

struct visualKickerStruct
{
	float Threshold;
	float Boost;
	float ThrowBallMult;
	vector3 ThrowBallDirection;
	float ThrowBallAngleMult;
	int HardHitSoundId;
};

struct SpriteData
{
	gdrv_bitmap8 *Bmp;
	zmap_header_type *ZMap;
};

/* std::vector<SpriteData>: TPinballComponent.ListBitmap. */
struct SpriteDataList
{
	SpriteData *Items;
	int Count;
	int Cap;
};

/* new std::vector<SpriteData>(), push_back, delete. In loader.c. */
SpriteDataList *SpriteDataList_new(void);
void SpriteDataList_push(SpriteDataList *list, SpriteData item);
void SpriteDataList_delete(SpriteDataList *list); /* NULL is ok */

struct visualStruct
{
	float Smoothness;
	float Elasticity;
	int FloatArrCount;
	float *FloatArr;
	int SoftHitSoundId;
	visualKickerStruct Kicker;
	int CollisionGroup;
	int SoundIndex4;
	int SoundIndex3;
	SpriteData Bitmap;
};

/* struct WaveHeader (packed, 44 bytes): only a file layout, read from the
   bytes with rd_u16le and rd_u32le. */
#define WAVEHDR_OFS_RIFF 0              /* u8[4] */
#define WAVEHDR_OFS_OVERALL_SIZE 4      /* u32 */
#define WAVEHDR_OFS_WAVE 8              /* u8[4] */
#define WAVEHDR_OFS_FMT_CHUNK_MARKER 12 /* u8[4] */
#define WAVEHDR_OFS_LENGTH_OF_FMT 16    /* u32 */
#define WAVEHDR_OFS_FORMAT_TYPE 20      /* u16 */
#define WAVEHDR_OFS_CHANNELS 22         /* u16 */
#define WAVEHDR_OFS_SAMPLE_RATE 24      /* u32 */
#define WAVEHDR_OFS_BYTERATE 28         /* u32 */
#define WAVEHDR_OFS_BLOCK_ALIGN 32      /* u16 */
#define WAVEHDR_OFS_BITS_PER_SAMPLE 34  /* u16 */
#define WAVEHDR_OFS_DATA_CHUNK_HEADER 36 /* u8[4] */
#define WAVEHDR_OFS_DATA_SIZE 40        /* u32 */
#define WAVEHDR_SIZE 44

/* class loader. The private loader_errors, sound_record_table,
   sound_count, loader_sound_count and sound_list are static in loader.c. */
extern DatFile *loader_loader_table;
int loader_error(int errorCode, int captionCode);
void loader_default_vsi(visualStruct *visual);
int loader_get_sound_id(int groupIndex);
void loader_unload(void);
void loader_loadfrom(DatFile *datFile);
int loader_query_handle(const char *lpString);
i16 loader_query_visual_states(int groupIndex);
int loader_material(int groupIndex, visualStruct *visual);
int loader_kicker(int groupIndex, visualKickerStruct *kicker);
int loader_state_id(int groupIndex, int groupIndexOffset);
int loader_query_visual(int groupIndex, int groupIndexOffset, visualStruct *visual);
char *loader_query_name(int groupIndex);
/* query_float_attribute(groupIndex, groupIndexOffset, firstValue) */
float *loader_query_float_attribute(int groupIndex, int groupIndexOffset, int firstValue);
/* query_float_attribute(groupIndex, groupIndexOffset, firstValue, defVal):
   C++ returned NAN on an error and took NAN as "no default". C has no NaN:
   the game always gives a default, which is returned when the attribute
   is not found; on the other errors (after loader_error) it returns 0. */
float loader_query_float_attr_def(int groupIndex, int groupIndexOffset, int firstValue, float defVal);
i16 *loader_query_iattribute(int groupIndex, int firstValue, int *arraySize);
float loader_play_sound(int soundIndex, TPinballComponent *soundSource, const char *info);

#endif
