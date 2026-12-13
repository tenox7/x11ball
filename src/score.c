/* score.c - the score displays and the message font. Converted from
   score.cpp of SpaceCadetPinball. */

#include "score.h"

#include "fullscrn.h"
#include "loader.h"
#include "grpdata.h"
#include "pb.h"
#include "render.h"


score_msg_font_type *score_msg_fontp;

int score_init(void)
{
	return 1;
}

scoreStruct *score_create(const char *fieldName, gdrv_bitmap8 *renderBgBmp)
{
	int dimensionsId;
	i16 *dimensions;
	int groupIndex;
	int index;
	scoreStruct *score = (scoreStruct *)xcalloc(sizeof(scoreStruct));
	if (!score)
		return NULL;
	score->Score = -9999;
	score->BackgroundBmp = renderBgBmp;

	/*Full tilt: score box dimensions index is offset by resolution*/
	dimensionsId = DatFile_record_labeled(pb_record_table, fieldName) + fullscrn_GetResolution();
	dimensions = (i16 *)DatFile_field(loader_loader_table, dimensionsId, FieldTypes_ShortArray);
	if (!dimensions)
	{
		free(score);
		return NULL;
	}
	groupIndex = *dimensions++;
	score->OffsetX = *dimensions++;
	score->OffsetY = *dimensions++;
	score->Width = *dimensions++;
	score->Height = *dimensions;

	for (index = 0; index < 10; index++)
	{
		score->CharBmp[index] = DatFile_GetBitmap(loader_loader_table, groupIndex);
		++groupIndex;
	}
	return score;
}

scoreStruct *score_dup(scoreStruct *score, int scoreIndex)
{
	scoreStruct *copy = (scoreStruct *)xmalloc(sizeof(scoreStruct));
	(void)scoreIndex;
	*copy = *score;
	return copy;
}

void score_load_msg_font(const char *lpName)
{
	int groupIndex;
	i16 *gapArray;
	int charIndex;
	gdrv_bitmap8 *bmp;

	if (!pb_record_table)
		return;

	groupIndex = DatFile_record_labeled(pb_record_table, lpName);
	if (groupIndex < 0)
		return;

	score_msg_fontp = (score_msg_font_type *)xcalloc(sizeof(score_msg_font_type));

	/* FT font has multiple resolutions */
	gapArray = (i16 *)DatFile_field(pb_record_table, groupIndex, FieldTypes_ShortArray);
	if (gapArray)
		score_msg_fontp->GapWidth = gapArray[fullscrn_GetResolution()];
	else
		score_msg_fontp->GapWidth = 0;

	for (charIndex = 32; charIndex < 128; charIndex++, ++groupIndex)
	{
		bmp = DatFile_GetBitmap(pb_record_table, groupIndex);
		if (!bmp)
			break;
		if (!score_msg_fontp->Height)
			score_msg_fontp->Height = bmp->Height;
		score_msg_fontp->Chars[charIndex] = bmp;
	}
}


void score_unload_msg_font(void)
{
	if (score_msg_fontp)
	{
		free(score_msg_fontp);
		score_msg_fontp = NULL;
	}
}

void score_erase(scoreStruct *score, int blitFlag)
{
	(void)blitFlag;
	if (score)
	{
		if (score->BackgroundBmp)
			gdrv_copy_bitmap(
				render_vscreen,
				score->Width,
				score->Height,
				score->OffsetX,
				score->OffsetY,
				score->BackgroundBmp,
				score->OffsetX,
				score->OffsetY);
		else
			gdrv_fill_bitmap(render_vscreen, score->Width, score->Height, score->OffsetX, score->OffsetY, 0);
	}
}

void score_set(scoreStruct *score, int value)
{
	if (score)
	{
		score->Score = value;
		score->DirtyFlag = 1;
	}
}


void score_update(scoreStruct *score)
{
	char scoreBuf[12];
	memset(scoreBuf, 0, sizeof scoreBuf);
	if (score && score->DirtyFlag && score->Score <= 1000000000)
	{
		int x;
		int y;
		ptrdiff_t index;
		score->DirtyFlag = 0;
		x = score->Width + score->OffsetX;
		y = score->OffsetY;
		score_erase(score, 0);
		if (score->Score >= 0)
		{
			sprintf(scoreBuf, "%d", score->Score);
			for (index = (ptrdiff_t)strlen(scoreBuf) - 1; index >= 0; index--)
			{
				unsigned char curChar = scoreBuf[index];
				gdrv_bitmap8 *bmp;
				int height;
				int width;
				curChar -= '0';
				bmp = score->CharBmp[curChar % 10u];
				x -= bmp->Width;
				height = bmp->Height;
				width = bmp->Width;
				if (render_background_bitmap)
					gdrv_copy_bitmap_w_transparency(render_vscreen, width, height, x, y, bmp, 0, 0);
				else
					gdrv_copy_bitmap(render_vscreen, width, height, x, y, bmp, 0, 0);
			}
		}
	}
}

void score_string_format(int score, char *str)
{
	if (score == -999)
	{
		*str = 0;
	}
	else
	{
		int scoreMillions = score % 1000000000 / 1000000;
		if (score / 1000000000 <= 0)
		{
			if (scoreMillions <= 0)
			{
				if (score % 1000000 / 1000 <= 0)
					sprintf(str, "%d", score);
				else
					sprintf(str, "%d,%03d", score % 1000000 / 1000, score % 1000);
			}
			else
			{
				sprintf(str, "%d,%03d,%03d", scoreMillions, score % 1000000 / 1000, score % 1000);
			}
		}
		else
		{
			sprintf(
				str,
				"%d,%03d,%03d,%03d",
				score / 1000000000,
				scoreMillions,
				score % 1000000 / 1000,
				score % 1000);
		}
	}
}
