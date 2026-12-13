/* pb.c - the game: data loading, frames, input, game modes. Converted
   from pb.cpp of SpaceCadetPinball. */

#include "pb.h"


#include "control.h"
#include "fullscrn.h"
#include "highscor.h"
#include "proj.h"
#include "render.h"
#include "loader.h"
#include "nudge.h"
#include "options.h"
#include "timer.h"
#include "game.h"
#include "plat.h"
#include "sound.h"
#include "tball.h"
#include "tdemo.h"
#include "tedgeseg.h"
#include "tlightgr.h"
#include "tplunger.h"
#include "ttbllay.h"
#include "grpdata.h"
#include "partman.h"
#include "score.h"
#include "tflipper.h"
#include "tpbtable.h"
#include "ttextbox.h"
#include "translat.h"

TPinballTable *pb_MainTable = NULL;
DatFile *pb_record_table = NULL;
int pb_time_ticks = 0;
int pb_game_mode = GameModes_GameOver;
float pb_time_now = 0, pb_time_next = 0, pb_time_ticks_remainder = 0;
float pb_BallMaxSpeed, pb_BallHalfRadius, pb_BallToBallCollisionDistance;
static float pb_IdleTimerMs = 0;
int pb_FullTiltMode = 0, pb_FullTiltDemoMode = 0, pb_cheat_mode = 0;
static int pb_demo_mode = 0;
int pb_CreditsActive = 0;
char *pb_DatFileName = NULL, *pb_BasePath = NULL;
/* COLORREF RGB(255, 255, 255) */
ColorRgba pb_TextBoxColor = COLOR_RGBA(255, 255, 255, 255);
int pb_quickFlag = 0;
TTextBox *pb_InfoTextBox, *pb_MissTextBox;

static float pb_BallToBallCollision(const ray_type *ray, const TBall *ball, TEdgeSegment **edge,
                                    float collisionDistance);


int pb_init(void)
{
	float projMat[12];
	char *dataFilePath;
	int useBmpFont;
	ColorRgba *plt;
	gdrv_bitmap8 *backgroundBmp;
	int cameraInfoId;
	float *cameraInfo;
	const resolution_info *resInfo;
	TBall *ball;
	int red, green, blue;
	const char *fontColor;

	/* DatFileName.empty() */
	if (!pb_DatFileName || !pb_DatFileName[0])
		return 1;
	dataFilePath = pb_make_path_name(pb_DatFileName);
	pb_record_table = partman_load_records(dataFilePath, pb_FullTiltMode);
	free(dataFilePath);

	useBmpFont = 0;
	pb_get_rc_int(Msg_TextBoxUseBitmapFont, &useBmpFont);
	if (useBmpFont)
		score_load_msg_font("pbmsg_ft");

	if (!pb_record_table)
		return 1;

	plt = (ColorRgba *)DatFile_field_labeled(pb_record_table, "background", FieldTypes_Palette);
	gdrv_display_palette(plt);

	backgroundBmp = DatFile_GetBitmap(pb_record_table, DatFile_record_labeled(pb_record_table, "background"));
	cameraInfoId = DatFile_record_labeled(pb_record_table, "camera_info") + fullscrn_GetResolution();
	cameraInfo = (float *)DatFile_field(pb_record_table, cameraInfoId, FieldTypes_FloatArray);

	/*Full tilt: table size depends on resolution*/
	resInfo = &fullscrn_resolution_array[fullscrn_GetResolution()];

	if (cameraInfo)
	{
		float projCenterX;
		float projCenterY;
		float projD;
		float zMin;
		float zScaler;

		memcpy(&projMat, cameraInfo, sizeof(float) * 4 * 3);
		cameraInfo += 12;

		projCenterX = resInfo->TableWidth * 0.5f;
		projCenterY = resInfo->TableHeight * 0.5f;
		projD = cameraInfo[0];
		zMin = cameraInfo[1];
		zScaler = cameraInfo[2];
		proj_init(projMat, projD, projCenterX, projCenterY, zMin, zScaler);
	}

	render_init(NULL, resInfo->TableWidth, resInfo->TableHeight);
	gdrv_copy_bitmap(
		render_vscreen,
		backgroundBmp->Width,
		backgroundBmp->Height,
		backgroundBmp->XPosition,
		backgroundBmp->YPosition,
		backgroundBmp,
		0,
		0);

	loader_loadfrom(pb_record_table);

	pb_mode_change(GameModes_InGame);

	pb_time_ticks = 0;
	timer_init(150);
	score_init();

	pb_MainTable = TPinballTable_new();

	high_score_read();
	ball = (TBall *)pb_MainTable->BallList.items[0];
	pb_BallMaxSpeed = ball->Radius * 200.0f;
	pb_BallHalfRadius = ball->Radius * 0.5f;
	pb_BallToBallCollisionDistance = (ball->Radius + pb_BallHalfRadius) * 2.0f;

	red = 255, green = 255, blue = 255;
	fontColor = pb_get_rc_string(Msg_TextBoxColor);
	if (fontColor)
		sscanf(fontColor, "%d %d %d", &red, &green, &blue);
	/* RGB(red, green, blue) */
	pb_TextBoxColor = COLOR_RGBA(red, green, blue, 255);

	return 0;
}

int pb_uninit(void)
{
	score_unload_msg_font();
	loader_unload();
	DatFile_delete(pb_record_table);
	high_score_write();
	comp_delete(pb_MainTable);
	pb_MainTable = NULL;
	timer_uninit();
	render_uninit();
	return 0;
}

void pb_SelectDatFile(const char **dataSearchPaths, int count)
{
	/* std::string datFileNames[3] */
	char datFileNames[3][16];
	char swapName[16];
	int pathIndex;

	if (pb_DatFileName)
		free(pb_DatFileName);
	pb_DatFileName = NULL;
	pb_FullTiltDemoMode = pb_FullTiltMode = 0;

	strcpy(datFileNames[0], "CADET.DAT");
	strcpy(datFileNames[1], "PINBALL.DAT");
	strcpy(datFileNames[2], "DEMO.DAT");

	/* Default game data test order: CADET.DAT, PINBALL.DAT, DEMO.DAT */
	if (options_Options.Prefer3DPBGameData)
	{
		strcpy(swapName, datFileNames[0]);
		strcpy(datFileNames[0], datFileNames[1]);
		strcpy(datFileNames[1], swapName);
	}
	for (pathIndex = 0; pathIndex < count; pathIndex++)
	{
		const char *path = dataSearchPaths[pathIndex];
		int nameIndex;

		if (!path)
			continue;

		if (pb_BasePath)
			free(pb_BasePath);
		pb_BasePath = xstrdup(path);
		for (nameIndex = 0; nameIndex < 3; nameIndex++)
		{
			const char *datFileName = datFileNames[nameIndex];
			char fileName[16];
			int i;

			strcpy(fileName, datFileName);
			for (i = 0; i < 2; i++)
			{
				char *datFilePath;
				FILE *datFile;

				if (i == 1)
					str_lower(fileName);

				datFilePath = pb_make_path_name(fileName);
				datFile = fopen(datFilePath, "r");
				if (datFile)
				{
					fclose(datFile);
					pb_DatFileName = xstrdup(fileName);
					if (strcmp(datFileName, "CADET.DAT") == 0)
						pb_FullTiltMode = 1;
					if (strcmp(datFileName, "DEMO.DAT") == 0)
						pb_FullTiltDemoMode = pb_FullTiltMode = 1;
					fprintf(stderr, "Loading game from: %s\n", datFilePath);
					free(datFilePath);
					return;
				}
				free(datFilePath);
			}
		}
	}
}

void pb_reset_table(void)
{
	if (pb_MainTable)
		COMP_MESSAGE(pb_MainTable, MC_Reset, 0.0);
}


void pb_firsttime_setup(void)
{
	render_update();
}

void pb_mode_change(int mode)
{
	if (pb_CreditsActive && pb_MissTextBox)
		TTextBox_Clear(pb_MissTextBox, 1);
	pb_CreditsActive = 0;
	pb_IdleTimerMs = 0;

	switch (mode)
	{
	case GameModes_InGame:
		if (pb_demo_mode)
		{
			game_LaunchBallEnabled = 0;
			game_HighScoresEnabled = 0;
			game_DemoActive = 1;
			if (pb_MainTable)
			{
				if (pb_MainTable->Demo)
					pb_MainTable->Demo->ActiveFlag = 1;
			}
		}
		else
		{
			game_LaunchBallEnabled = 1;
			game_HighScoresEnabled = 1;
			game_DemoActive = 0;
			if (pb_MainTable)
			{
				if (pb_MainTable->Demo)
					pb_MainTable->Demo->ActiveFlag = 0;
			}
		}
		break;
	case GameModes_GameOver:
		game_LaunchBallEnabled = 0;
		if (!pb_demo_mode)
		{
			game_HighScoresEnabled = 1;
			game_DemoActive = 0;
		}
		if (pb_MainTable && pb_MainTable->LightGroup)
			COMP_MESSAGE(pb_MainTable->LightGroup, MC_TLightGroupGameOverAnimation, 1.4f);
		break;
	}
	pb_game_mode = mode;
}

void pb_toggle_demo(void)
{
	if (pb_demo_mode)
	{
		pb_demo_mode = 0;
		COMP_MESSAGE(pb_MainTable, MC_Reset, 0.0);
		pb_mode_change(GameModes_GameOver);
		TTextBox_Clear(pb_MissTextBox, 0);
		TTextBox_Display(pb_InfoTextBox, pb_get_rc_string(Msg_STRING125), -1.0, 0);
	}
	else
	{
		pb_replay_level(1);
	}
}

void pb_replay_level(int demoMode)
{
	pb_demo_mode = demoMode;
	pb_mode_change(GameModes_InGame);
	if (options_Options.Music)
		midi_music_play();
	COMP_MESSAGE(pb_MainTable, MC_NewGame, (float)options_Options.Players);
}

void pb_ballset(float dx, float dy)
{
	/* dx and dy are normalized to window, ideally in [-1, 1] */
	static const float sensitivity = 7000;
	int index;

	for (index = 0; index < pb_MainTable->BallList.count; index++)
	{
		TBall *ball = (TBall *)pb_MainTable->BallList.items[index];
		if (ball->ActiveFlag)
		{
			ball->Direction.X = dx * sensitivity;
			ball->Direction.Y = dy * sensitivity;
			ball->Speed = maths_normalize_2d((vector2 *)&ball->Direction);
			ball->LastActiveTime = pb_time_ticks;
		}
	}
}

void pb_frame(float dtMilliSec)
{
	float dtSec;
	int dtWhole;

	if (dtMilliSec > 100)
		dtMilliSec = 100;
	if (dtMilliSec <= 0)
		return;

	if (pb_FullTiltMode && !pb_demo_mode)
	{
		pb_IdleTimerMs += dtMilliSec;
		if (pb_IdleTimerMs >= 60000 && !pb_CreditsActive)
		{
			pb_PushCheat("credits");
		}
	}

	dtSec = dtMilliSec * 0.001f;
	pb_time_next = pb_time_now + dtSec;
	pb_timed_frame(dtSec);
	pb_time_now = pb_time_next;

	dtMilliSec += pb_time_ticks_remainder;
	dtWhole = (int)dtMilliSec;
	pb_time_ticks_remainder = dtMilliSec - (float)dtWhole;
	pb_time_ticks += dtWhole;

	if (nudge_nudged_left || nudge_nudged_right || nudge_nudged_up)
	{
		nudge_nudge_count = dtSec * 4.0f + nudge_nudge_count;
	}
	else
	{
		float nudgeDec = nudge_nudge_count - dtSec;
		if (nudgeDec <= 0.0f)
			nudgeDec = 0.0;
		nudge_nudge_count = nudgeDec;
	}
	timer_check();
	render_update();
	score_update(pb_MainTable->CurScoreStruct);
	if (!pb_MainTable->TiltLockFlag)
	{
		if (nudge_nudge_count > 0.5f)
		{
			TTextBox_Display(pb_InfoTextBox, pb_get_rc_string(Msg_STRING126), 2.0, 0);
		}
		if (nudge_nudge_count > 1.0f)
			TPinballTable_tilt(pb_MainTable, pb_time_now);
	}
}

void pb_timed_frame(float timeDelta)
{
	int ballSteps[20];
	float ballStepsDistance[20];
	int maxStep;
	float deltaAngle[4];
	int flipperSteps[4];
	ray_type ray;
	int step;
	int index;

	for (index = 0; index < pb_MainTable->BallList.count; index++)
	{
		TBall *ball = (TBall *)pb_MainTable->BallList.items[index];
		if (!ball->ActiveFlag || ball->HasGroupFlag || ball->CollisionComp || ball->Speed >= 0.8f)
		{
			if (ball->StuckCounter > 0)
			{
				vector2 dist;
				float radiusX2;
				dist.X = ball->Position.X - ball->PrevPosition.X;
				dist.Y = ball->Position.Y - ball->PrevPosition.Y;
				radiusX2 = ball->Radius * 2.0f;
				if (radiusX2 * radiusX2 < maths_magnitudeSq_v2(&dist))
					ball->StuckCounter = 0;
			}
			ball->LastActiveTime = pb_time_ticks;
		}
		else if (pb_time_ticks - ball->LastActiveTime > 500)
		{
			vector2 dist;
			float radiusD2;
			dist.X = ball->Position.X - ball->PrevPosition.X;
			dist.Y = ball->Position.Y - ball->PrevPosition.Y;
			radiusD2 = ball->Radius / 2.0f;
			ball->PrevPosition = ball->Position;
			if (radiusD2 * radiusD2 < maths_magnitudeSq_v2(&dist))
				ball->StuckCounter = 0;
			else
				ball->StuckCounter++;
			control_UnstuckBall(ball, pb_time_ticks - ball->LastActiveTime);
		}
	}

	for (index = 0; index < 20; index++)
	{
		ballSteps[index] = 0;
		ballStepsDistance[index] = 0.0f;
	}
	maxStep = -1;
	for (index = 0; index < pb_MainTable->BallList.count; index++)
	{
		TBall *ball = (TBall *)pb_MainTable->BallList.items[index];
		ballSteps[index] = -1;
		if (ball->ActiveFlag != 0)
		{
			vector2 vecDst;
			vecDst.X = 0.0f;
			vecDst.Y = 0.0f;
			ball->TimeDelta = timeDelta;
			if (ball->TimeDelta > 0.01f && ball->Speed < 0.8f)
				ball->TimeDelta = 0.01f;
			ball->CollisionDisabledFlag = 0;
			if (ball->CollisionComp)
			{
				COMP_FIELD_EFFECT(ball->CollisionComp, ball, &vecDst);
			}
			else
			{
				int ballStep;
				TEdgeManager_FieldEffects(TTableLayer_edge_manager, ball, &vecDst);
				vecDst.X *= ball->TimeDelta;
				vecDst.Y *= ball->TimeDelta;
				ball->Direction.X *= ball->Speed;
				ball->Direction.Y *= ball->Speed;
				maths_vector_add((vector2 *)&ball->Direction, &vecDst);
				ball->Speed = maths_normalize_2d((vector2 *)&ball->Direction);
				if (ball->Speed > pb_BallMaxSpeed)
					ball->Speed = pb_BallMaxSpeed;

				ballStepsDistance[index] = ball->Speed * ball->TimeDelta;
				ballStep = (int)FCEIL(ballStepsDistance[index] / pb_BallHalfRadius) - 1;
				ballSteps[index] = ballStep;
				if (ballStep > maxStep)
					maxStep = ballStep;
			}
		}
	}

	for (index = 0; index < 4; index++)
	{
		deltaAngle[index] = 0.0f;
		flipperSteps[index] = 0;
	}
	for (index = 0; index < pb_MainTable->FlipperList.count; index++)
	{
		int flipStep = TFlipper_GetFlipperStepAngle((TFlipper *)pb_MainTable->FlipperList.items[index], timeDelta,
		                                            &deltaAngle[index]) - 1;
		flipperSteps[index] = flipStep;
		if (flipStep > maxStep)
			maxStep = flipStep;
	}

	memset(&ray, 0, sizeof ray);
	ray.MinDistance = 0.002f;
	for (step = 0; step <= maxStep; step++)
	{
		int ballIndex;
		int flipIndex;

		for (ballIndex = 0; ballIndex < pb_MainTable->BallList.count; ballIndex++)
		{
			TBall *ball = (TBall *)pb_MainTable->BallList.items[ballIndex];
			if (!ball->CollisionDisabledFlag && ballSteps[ballIndex] >= step)
			{
				float distanceSum;

				ray.CollisionMask = ball->CollisionMask;

				for (distanceSum = 0.0f; distanceSum < pb_BallHalfRadius;)
				{
					TEdgeSegment *edge;
					float distance;

					/* ray.Origin = ball->Position; ray.Direction = ball->Direction (vector2 part) */
					ray.Origin.X = ball->Position.X;
					ray.Origin.Y = ball->Position.Y;
					ray.Direction.X = ball->Direction.X;
					ray.Direction.Y = ball->Direction.Y;
					if (ballSteps[ballIndex] <= step)
					{
						ray.MaxDistance = ballStepsDistance[ballIndex] - ballSteps[ballIndex] * pb_BallHalfRadius;
					}
					else
					{
						ray.MaxDistance = pb_BallHalfRadius;
					}

					edge = NULL;
					distance = TEdgeManager_FindCollDistance(TTableLayer_edge_manager, &ray, ball, &edge);
					if (distance > 0.0f)
					{
						distance = pb_BallToBallCollision(&ray, ball, &edge, distance);
					}
					if (ball->EdgeCollisionResetFlag)
					{
						ball->EdgeCollisionResetFlag = 0;
					}
					else
					{
						ball->EdgeCollisionCount = 0;
						ball->EdgeCollisionResetFlag = 1;
					}
					if (distance >= 1e9f)
					{
						ball->Position.X += ray.MaxDistance * ray.Direction.X;
						ball->Position.Y += ray.MaxDistance * ray.Direction.Y;
						break;
					}

					EDGE_COLLISION(edge, ball, distance);
					if (distance <= 0.0f || ball->CollisionDisabledFlag)
						break;
					distanceSum += distance;
				}
			}
		}

		for (flipIndex = 0; flipIndex < pb_MainTable->FlipperList.count; flipIndex++)
		{
			if (flipperSteps[flipIndex] >= step)
				TFlipper_FlipperCollision((TFlipper *)pb_MainTable->FlipperList.items[flipIndex],
				                          deltaAngle[flipIndex]);
		}
	}

	for (index = 0; index < pb_MainTable->FlipperList.count; index++)
	{
		TFlipper_UpdateSprite((TFlipper *)pb_MainTable->FlipperList.items[index]);
	}

	for (index = 0; index < pb_MainTable->BallList.count; index++)
	{
		TBall *ball = (TBall *)pb_MainTable->BallList.items[index];
		if (ball->ActiveFlag)
			TBall_Repaint(ball);
	}
}

void pb_pause_continue(void)
{
	game_single_step ^= 1;
	TTextBox_Clear(pb_InfoTextBox, 0);
	TTextBox_Clear(pb_MissTextBox, 0);
	if (game_single_step)
	{
		if (pb_MainTable)
			COMP_MESSAGE(pb_MainTable, MC_Pause, pb_time_now);
		TTextBox_Display(pb_InfoTextBox, pb_get_rc_string(Msg_STRING123), -1.0, 0);
		midi_music_stop();
		sound_Deactivate();
	}
	else
	{
		if (pb_MainTable)
			COMP_MESSAGE(pb_MainTable, MC_Resume, 0.0);
		if (!pb_demo_mode)
		{
			const char *text;
			float textTime;
			if (pb_game_mode == GameModes_GameOver)
			{
				textTime = -1.0;
				text = pb_get_rc_string(Msg_STRING125);
			}
			else
			{
				textTime = 5.0;
				text = pb_get_rc_string(Msg_STRING124);
			}
			TTextBox_Display(pb_InfoTextBox, text, textTime, 0);
		}
		if (options_Options.Music && !game_single_step)
			midi_music_play();
		sound_Activate();
	}
}

void pb_loose_focus(void)
{
	if (pb_MainTable)
		COMP_MESSAGE(pb_MainTable, MC_LooseFocus, pb_time_now);
}

void pb_InputUp(GameInput input)
{
	int bindings[GameBindings_Max];
	int bindingCount;
	int index;

	if (pb_game_mode != GameModes_InGame || game_single_step || pb_demo_mode)
		return;

	bindingCount = options_MapGameInput(input, bindings);
	for (index = 0; index < bindingCount; index++)
	{
		switch (bindings[index])
		{
		case GameBindings_LeftFlipper:
			COMP_MESSAGE(pb_MainTable, MC_LeftFlipperInputReleased, pb_time_now);
			break;
		case GameBindings_RightFlipper:
			COMP_MESSAGE(pb_MainTable, MC_RightFlipperInputReleased, pb_time_now);
			break;
		case GameBindings_Plunger:
			COMP_MESSAGE(pb_MainTable, MC_PlungerInputReleased, pb_time_now);
			break;
		case GameBindings_LeftTableBump:
			nudge_un_nudge_right(0, NULL);
			break;
		case GameBindings_RightTableBump:
			nudge_un_nudge_left(0, NULL);
			break;
		case GameBindings_BottomTableBump:
			nudge_un_nudge_up(0, NULL);
			break;
		default: break;
		}
	}
}

/* Input values of the keyboard are key codes (X11B_KEY_, options.h; the
   virtual-key codes in C++). The cheat codes are lowercase texts: give the
   letters, digits and space as characters, and 0 for all other keys. */
static char VirtualKeyToCheatChar(int virtualKey)
{
	if (virtualKey >= 'A' && virtualKey <= 'Z')
		return (char)(virtualKey - 'A' + 'a');
	if ((virtualKey >= '0' && virtualKey <= '9') || virtualKey == X11B_KEY_SPACE)
		return (char)virtualKey;
	if (virtualKey == X11B_KEY_TAB)
		return '\t';
	return 0;
}

void pb_InputDown(GameInput input)
{
	int bindings[GameBindings_Max];
	int bindingCount;
	int index;

	if (options_WaitingForInput())
	{
		options_InputDown(input);
		return;
	}

	bindingCount = options_MapGameInput(input, bindings);
	for (index = 0; index < bindingCount; index++)
	{
		game_HandleGameBinding(bindings[index], 1);
	}

	if (pb_game_mode != GameModes_InGame || game_single_step || pb_demo_mode)
		return;

	if (pb_CreditsActive)
		TTextBox_Clear(pb_MissTextBox, 1);
	pb_CreditsActive = 0;
	pb_IdleTimerMs = 0;

	if (input.Type == InputTypes_Keyboard)
		control_pbctrl_bdoor_controller(VirtualKeyToCheatChar(input.Value));

	for (index = 0; index < bindingCount; index++)
	{
		switch (bindings[index])
		{
		case GameBindings_LeftFlipper:
			COMP_MESSAGE(pb_MainTable, MC_LeftFlipperInputPressed, pb_time_now);
			break;
		case GameBindings_RightFlipper:
			COMP_MESSAGE(pb_MainTable, MC_RightFlipperInputPressed, pb_time_now);
			break;
		case GameBindings_Plunger:
			COMP_MESSAGE(pb_MainTable, MC_PlungerInputPressed, pb_time_now);
			break;
		case GameBindings_LeftTableBump:
			if (!pb_MainTable->TiltLockFlag)
				nudge_nudge_right();
			break;
		case GameBindings_RightTableBump:
			if (!pb_MainTable->TiltLockFlag)
				nudge_nudge_left();
			break;
		case GameBindings_BottomTableBump:
			if (!pb_MainTable->TiltLockFlag)
				nudge_nudge_up();
			break;
		default: break;
		}
	}

	if (pb_cheat_mode && input.Type == InputTypes_Keyboard)
	{
		switch (input.Value)
		{
		case 'B':
			{
				vector2 pos;
				pos.X = 6.0f;
				pos.Y = 7.0f;
				if (!TPinballTable_BallCountInRect2(pb_MainTable, &pos, pb_MainTable->CollisionCompOffset * 1.2f) &&
					TPinballTable_AddBall(pb_MainTable, pos))
					pb_MainTable->MultiballCount++;
				break;
			}
		case 'H':
			{
				high_score_struct entry;
				high_score_entry score;
				memset(&entry, 0, sizeof entry);
				entry.Score = 1000000000;
				strncpy(entry.Name, pb_get_rc_string(Msg_STRING127), sizeof entry.Name - 1);
				score.Entry = entry;
				score.Position = 1;
				high_score_show_and_set_dialog(score);
				break;
			}
		case 'R':
			control_cheat_bump_rank();
			break;
		case 'S':
			TPinballTable_AddScore(pb_MainTable, (int)(rand_float() * 1000000.0f));
			break;
		case X11B_KEY_F12:
			COMP_PORT_DRAW(pb_MainTable);
			break;
		case 'I':
			COMP_MESSAGE(pb_MainTable->LightGroup, MC_TLightFtTmpOverrideOn, 1.0f);
			break;
		case 'J':
			COMP_MESSAGE(pb_MainTable->LightGroup, MC_TLightFtTmpOverrideOff, 1.0f);
			break;
		}
	}
}

void pb_launch_ball(void)
{
	COMP_MESSAGE(pb_MainTable->Plunger, MC_PlungerLaunchBall, 0.0f);
}

void pb_end_game(void)
{
	int scores[4];
	int scoreIndex[4];
	int playerCount;
	score_struct_super *scorePtr;
	int index, i, j;

	for (index = 0; index < 4; index++)
	{
		scores[index] = 0;
		scoreIndex[index] = 0;
	}

	pb_mode_change(GameModes_GameOver);
	playerCount = pb_MainTable->PlayerCount;

	scorePtr = pb_MainTable->PlayerScores;
	for (index = 0; index < playerCount; ++index)
	{
		scores[index] = scorePtr->ScoreStruct->Score;
		scoreIndex[index] = index;
		++scorePtr;
	}

	for (i = 0; i < playerCount; ++i)
	{
		for (j = i + 1; j < playerCount; ++j)
		{
			if (scores[j] > scores[i])
			{
				int score = scores[j];
				int scoreIdx;
				scores[j] = scores[i];
				scores[i] = score;

				scoreIdx = scoreIndex[j];
				scoreIndex[j] = scoreIndex[i];
				scoreIndex[i] = scoreIdx;
			}
		}
	}

	if (!pb_demo_mode && !pb_MainTable->CheatsUsed)
	{
		for (i = 0; i < playerCount; ++i)
		{
			int position = high_score_get_score_position(scores[i]);
			if (position >= 0)
			{
				high_score_struct entry;
				high_score_entry newScore;
				const char *playerName;

				memset(&entry, 0, sizeof entry);
				entry.Score = scores[i];

				switch (scoreIndex[i])
				{
				default:
				case 0: playerName = pb_get_rc_string(Msg_STRING127);
					break;
				case 1: playerName = pb_get_rc_string(Msg_STRING128);
					break;
				case 2: playerName = pb_get_rc_string(Msg_STRING129);
					break;
				case 3: playerName = pb_get_rc_string(Msg_STRING130);
					break;
				}

				strncpy(entry.Name, playerName, sizeof entry.Name - 1);
				newScore.Entry = entry;
				newScore.Position = -1;
				high_score_show_and_set_dialog(newScore);
			}
		}
	}
}

void pb_high_scores(void)
{
	high_score_show_dialog();
}

void pb_tilt_no_more(void)
{
	if (pb_MainTable->TiltLockFlag)
		TTextBox_Clear(pb_InfoTextBox, 0);
	pb_MainTable->TiltLockFlag = 0;
	nudge_nudge_count = -2.0;
}

int pb_chk_highscore(void)
{
	int i;
	if (pb_demo_mode)
		return 0;
	for (i = 0; i < pb_MainTable->PlayerCount; ++i)
	{
		if (high_score_get_score_position(pb_MainTable->PlayerScores[i].ScoreStruct->Score) >= 0)
			return 1;
	}
	return 0;
}

void pb_PushCheat(const char *cheat)
{
	for (; *cheat; cheat++)
		control_pbctrl_bdoor_controller(*cheat);
}

const char *pb_get_rc_string(int uID)
{
	return translations_GetTranslation(uID);
}

int pb_get_rc_int(int uID, int *dst)
{
	*dst = atoi(pb_get_rc_string(uID));
	return 1;
}

/* BasePath + fileName. BasePath ends with its separator ('/' on Unix, ']'
   or ':' on VMS), or is "": nothing is put between them. */
char *pb_make_path_name(const char *fileName)
{
	const char *basePath = pb_BasePath ? pb_BasePath : "";
	char *path = (char *)xmalloc(strlen(basePath) + strlen(fileName) + 1);
	strcpy(path, basePath);
	strcat(path, fileName);
	return path;
}

/* wintext::ToWide made a NULL text "". */
void pb_ShowMessageBox(const char *title, const char *message)
{
	plat_message_box(title ? title : "", message ? message : "");
}

static float pb_BallToBallCollision(const ray_type *ray, const TBall *ball, TEdgeSegment **edge,
                                    float collisionDistance)
{
	int index;
	for (index = 0; index < pb_MainTable->BallList.count; index++)
	{
		TBall *curBall = (TBall *)pb_MainTable->BallList.items[index];
		if (curBall->ActiveFlag && curBall != ball && (curBall->CollisionMask & ball->CollisionMask) != 0 &&
			FFABS(curBall->Position.X - ball->Position.X) < pb_BallToBallCollisionDistance &&
			FFABS(curBall->Position.Y - ball->Position.Y) < pb_BallToBallCollisionDistance)
		{
			float distance = TBall_FindCollisionDistance(&curBall->EdgeSeg, ray);
			if (distance < 1e9f)
			{
				distance = max_f(0.0f, distance - 0.002f);
				if (distance < collisionDistance)
				{
					collisionDistance = distance;
					*edge = &curBall->EdgeSeg;
				}
			}
		}
	}

	return collisionDistance;
}
