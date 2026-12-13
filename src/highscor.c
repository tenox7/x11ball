/* highscor.c - the high score table, kept in the options. Converted from
   high_score.cpp of SpaceCadetPinball. */

#include "highscor.h"

#include "options.h"
#include "plat.h"

high_score_struct high_score_highscore_table[5];

static int high_score_dlg_enter_name;
static int high_score_ShowDialog = 0;
static high_score_entry high_score_DlgData;
/* std::vector<high_score_entry> ScoreQueue */
static high_score_entry *high_score_ScoreQueue = NULL;
static int high_score_QueueCount = 0;
static int high_score_QueueCap = 0;

static void place_new_score_into(high_score_entry data);

int high_score_read(void)
{
	char Buffer[20];
	int position;
	int checkSum = 0;
	int verification;

	high_score_clear_table();
	for (position = 0; position < 5; ++position)
	{
		high_score_struct *tablePtr = &high_score_highscore_table[position];
		const char *name;
		int i;

		sprintf(Buffer, "%d", position);
		strcat(Buffer, ".Name");
		name = options_GetSetting(Buffer, "");
		strncpy(tablePtr->Name, name, sizeof tablePtr->Name);
		/* C++ could leave a name of 32 or more characters without its 0,
		   and strlen went on into Score. */
		tablePtr->Name[sizeof tablePtr->Name - 1] = 0;

		sprintf(Buffer, "%d", position);
		strcat(Buffer, ".Score");
		tablePtr->Score = options_get_int(Buffer, tablePtr->Score);

		/* char is signed in the C++ game (MSVC). */
		for (i = (int)strlen(tablePtr->Name); --i >= 0; checkSum += (signed char)tablePtr->Name[i])
		{
		}
		checkSum += tablePtr->Score;
	}

	verification = options_get_int("Verification", 7);
	if (checkSum != verification)
		high_score_clear_table();
	return 0;
}

int high_score_write(void)
{
	char Buffer[20];
	int position;
	int checkSum = 0;

	for (position = 0; position < 5; ++position)
	{
		high_score_struct *tablePtr = &high_score_highscore_table[position];
		int i;

		sprintf(Buffer, "%d", position);
		strcat(Buffer, ".Name");
		options_SetSetting(Buffer, tablePtr->Name);

		sprintf(Buffer, "%d", position);
		strcat(Buffer, ".Score");
		options_set_int(Buffer, tablePtr->Score);

		for (i = (int)strlen(tablePtr->Name); --i >= 0; checkSum += (signed char)tablePtr->Name[i])
		{
		}
		checkSum += tablePtr->Score;
	}

	options_set_int("Verification", checkSum);
	return 0;
}

void high_score_clear_table(void)
{
	int index;
	for (index = 0; index < 5; index++)
	{
		high_score_highscore_table[index].Score = -999;
		high_score_highscore_table[index].Name[0] = 0;
	}
}

int high_score_get_score_position(int score)
{
	int position;

	if (score <= 0)
		return -1;

	for (position = 0; position < 5; position++)
	{
		if (high_score_highscore_table[position].Score < score)
			return position;
	}
	return -1;
}

static void place_new_score_into(high_score_entry data)
{
	int i;

	if (data.Position >= 0 && data.Position < 5)
	{
		for (i = 4; i > data.Position; i--)
		{
			high_score_highscore_table[i] = high_score_highscore_table[i - 1];
		}

		data.Entry.Name[31] = 0;
		high_score_highscore_table[data.Position] = data.Entry;
	}
}

void high_score_show_dialog(void)
{
	high_score_ShowDialog = 1;
}

void high_score_show_and_set_dialog(high_score_entry score)
{
	/* ScoreQueue.insert(ScoreQueue.begin(), score) */
	if (high_score_QueueCount == high_score_QueueCap)
	{
		high_score_QueueCap = high_score_QueueCap ? high_score_QueueCap * 2 : 8;
		high_score_ScoreQueue = (high_score_entry *)xrealloc(high_score_ScoreQueue,
		                                                     sizeof(high_score_entry) * high_score_QueueCap);
	}
	memmove(&high_score_ScoreQueue[1], &high_score_ScoreQueue[0], sizeof(high_score_entry) * high_score_QueueCount);
	high_score_ScoreQueue[0] = score;
	high_score_QueueCount++;
	high_score_ShowDialog = 1;
}

/* Shows the high score dialog, if show_high_score_dialog asked for it. A new
   score gets an edit field for the name of the player. Returns 1 when the
   dialog was shown. */
int high_score_RenderDialog(void)
{
	if (!high_score_ShowDialog)
		return 0;
	high_score_ShowDialog = 0;

	do
	{
		char name[sizeof high_score_DlgData.Entry.Name];
		int position;
		int score;

		high_score_dlg_enter_name = 0;
		while (high_score_QueueCount > 0)
		{
			high_score_DlgData = high_score_ScoreQueue[high_score_QueueCount - 1];
			high_score_QueueCount--;
			if (high_score_DlgData.Position < 0 || high_score_DlgData.Position > 4)
			{
				high_score_DlgData.Position = high_score_get_score_position(high_score_DlgData.Entry.Score);
			}

			if (high_score_DlgData.Position != -1)
			{
				high_score_dlg_enter_name = 1;
				break;
			}
		}

		/* DialogBoxParam(IDD_HIGHSCORES): the front end shows it. */
		position = -1;
		score = 0;
		name[0] = 0;
		if (high_score_dlg_enter_name)
		{
			high_score_DlgData.Entry.Name[sizeof high_score_DlgData.Entry.Name - 1] = 0;
			strcpy(name, high_score_DlgData.Entry.Name);
			position = high_score_DlgData.Position;
			score = high_score_DlgData.Entry.Score;
		}
		if (plat_high_score_dialog(position, name, (int)sizeof name, score) && high_score_dlg_enter_name)
		{
			name[sizeof name - 1] = 0;
			strcpy(high_score_DlgData.Entry.Name, name);
			place_new_score_into(high_score_DlgData);
		}
	}
	/* Show the dialog again for the next score in the queue */
	while (high_score_QueueCount > 0);

	return 1;
}
