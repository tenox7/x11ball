/* tpbtable.c - TPinballTable: the table, which owns all components.
   Converted from TPinballTable.cpp of SpaceCadetPinball. */

#include "tpbtable.h"


#include "control.h"
#include "loader.h"
#include "sound.h"
#include "pb.h"
#include "render.h"
#include "score.h"
#include "tball.h"
#include "tblocker.h"
#include "tbumper.h"
#include "tcompgrp.h"
#include "tdemo.h"
#include "tflagspn.h"
#include "tgate.h"
#include "thole.h"
#include "timer.h"
#include "tkickbck.h"
#include "tkickout.h"
#include "tlight.h"
#include "tlightbg.h"
#include "tlightgr.h"
#include "tlightro.h"
#include "toneway.h"
#include "tpoptgt.h"
#include "tramp.h"
#include "trollovr.h"
#include "tsink.h"
#include "tsolotgt.h"
#include "tsound.h"
#include "ttbllay.h"
#include "ttextbox.h"
#include "ttimer.h"
#include "ttripwir.h"
#include "twall.h"
#include "tplunger.h"
#include "tflipper.h"
#include "tdrain.h"
#include "translat.h"

static int TPinballTable_score_multipliers[5] = {1, 2, 3, 5, 10};

const component_vtbl TPinballTable_vtbl =
{
	KIND_TPinballTable,
	0,
	TPinballTable_destroy,
	TPinballTable_Message,
	TPinballTable_port_draw,
	TPinballComponent_get_coords,
	NULL,
	NULL,
	NULL
};


TPinballTable *TPinballTable_new(void)
{
	TPinballTable *self = (TPinballTable *)xcalloc(sizeof(TPinballTable));
	TPinballTable_init(self);
	return self;
}

void TPinballTable_init(TPinballTable *self)
{
	int shortArrLength;
	vector2 ballPosition;
	TBall *ball;
	scoreStruct *score1;
	int scoreIndex;
	int groupIndexObjects;
	i16 *shortArr;
	TPinballComponent *component;

	TPinballComponent_init((TPinballComponent *)self, NULL, -1, 0);
	self->vt = &TPinballTable_vtbl;
	/* The {} member initializers are zero (xcalloc). */
	ptrvec_init(&self->ComponentList);
	ptrvec_init(&self->BallList);
	ptrvec_init(&self->FlipperList);

	self->CurScoreStruct = NULL;
	self->ScoreBallcount = NULL;
	self->ScorePlayerNumber1 = NULL;
	self->BallInDrainFlag = 0;
	self->ActiveFlag = 1;
	self->TiltLockFlag = 0;
	self->EndGameTimeoutTimer = 0;
	self->LightShowTimer = 0;
	self->ReplayTimer = 0;
	self->TiltTimeoutTimer = 0;
	self->MultiballFlag = 0;
	self->PlayerCount = 0;

	ballPosition.X = 0.0f;
	ballPosition.Y = 0.0f;
	ball = TPinballTable_AddBall(self, ballPosition);
	TBall_Disable(ball);

	TTableLayer_new(self);
	self->LightGroup = TLightGroup_new(self, 0);

	score1 = score_create("score1", render_background_bitmap);
	self->CurScoreStruct = score1;
	self->PlayerScores[0].ScoreStruct = score1;
	for (scoreIndex = 1; scoreIndex < 4; scoreIndex++)
	{
		self->PlayerScores[scoreIndex].ScoreStruct = score_dup(self->CurScoreStruct, scoreIndex);
	}

	self->CurrentPlayer = 0;
	self->MaxBallCount = 3;
	self->ScoreBallcount = score_create("ballcount1", render_background_bitmap);
	self->ScorePlayerNumber1 = score_create("player_number1", render_background_bitmap);
	groupIndexObjects = loader_query_handle("table_objects");

	shortArr = loader_query_iattribute(groupIndexObjects, 1025, &shortArrLength);
	if (shortArrLength > 0)
	{
		int i;
		for (i = 0; i < shortArrLength / 2; ++i)
		{
			int objectType = *shortArr;
			i16 *shortArrPlus1 = shortArr + 1;
			int groupIndex = *shortArrPlus1;
			shortArr = shortArrPlus1 + 1;
			switch (objectType)
			{
			case 1000:
			case 1010:
				TWall_new(self, groupIndex);
				break;
			case 1001:
				self->Plunger = TPlunger_new(self, groupIndex);
				break;
			case 1002:
				ptrvec_push(&self->LightGroup->List, TLight_new(self, groupIndex));
				break;
			case 1003:
				self->FlipperL = TFlipper_new(self, groupIndex);
				break;
			case 1004:
				self->FlipperR = TFlipper_new(self, groupIndex);
				break;
			case 1005:
				TBumper_new(self, groupIndex);
				break;
			case 1006:
				TPopupTarget_new(self, groupIndex);
				break;
			case 1007:
				self->Drain = TDrain_new(self, groupIndex);
				break;
			case 1011:
				TBlocker_new(self, groupIndex);
				break;
			case 1012:
				TKickout_new(self, groupIndex, 1);
				break;
			case 1013:
				TGate_new(self, groupIndex);
				break;
			case 1014:
				TKickback_new(self, groupIndex);
				break;
			case 1015:
				TRollover_new(self, groupIndex);
				break;
			case 1016:
				TOneway_new(self, groupIndex);
				break;
			case 1017:
				TSink_new(self, groupIndex);
				break;
			case 1018:
				TFlagSpinner_new(self, groupIndex);
				break;
			case 1019:
				TSoloTarget_new(self, groupIndex);
				break;
			case 1020:
				TLightRollover_new(self, groupIndex);
				break;
			case 1021:
				TRamp_new(self, groupIndex);
				break;
			case 1022:
				THole_new(self, groupIndex);
				break;
			case 1023:
				TDemo_new(self, groupIndex);
				break;
			case 1024:
				TTripwire_new(self, groupIndex);
				break;
			case 1026:
				TLightGroup_new(self, groupIndex);
				break;
			case 1028:
				TComponentGroup_new(self, groupIndex);
				break;
			case 1029:
				TKickout_new(self, groupIndex, 0);
				break;
			case 1030:
				TLightBargraph_new(self, groupIndex);
				break;
			case 1031:
				TSound_new(self, groupIndex);
				break;
			case 1032:
				TTimer_new(self, groupIndex);
				break;
			case 1033:
				TTextBox_new(self, groupIndex);
				break;
			default:
				continue;
			}
		}
	}

	render_build_occlude_list();
	/* COMP_AS evaluates its argument twice: find_component once. */
	component = TPinballTable_find_component(self, "info_text_box");
	pb_InfoTextBox = COMP_AS(component, KIND_TTextBox, TTextBox);
	component = TPinballTable_find_component(self, "mission_text_box");
	pb_MissTextBox = COMP_AS(component, KIND_TTextBox, TTextBox);
	control_make_links(self);
}


void TPinballTable_destroy(TPinballComponent *comp)
{
	TPinballTable *self = (TPinballTable *)comp;
	int index;

	for (index = 0; index < 4; index++)
	{
		free(self->PlayerScores[index].ScoreStruct);
	}
	if (self->ScorePlayerNumber1)
	{
		free(self->ScorePlayerNumber1);
		self->ScorePlayerNumber1 = NULL;
	}
	if (self->ScoreBallcount)
	{
		free(self->ScoreBallcount);
		self->ScoreBallcount = NULL;
	}
	comp_delete(self->LightGroup);
	while (self->ComponentList.count > 0)
	{
		/* Component destructor removes it from the list. */
		comp_delete(self->ComponentList.items[0]);
	}
	control_ClearLinks();
	pb_InfoTextBox = pb_MissTextBox = NULL;

	/* The member destructors (the vectors), then the base class. */
	ptrvec_free(&self->FlipperList);
	ptrvec_free(&self->BallList);
	ptrvec_free(&self->ComponentList);
	TPinballComponent_destroy(comp);
}

TPinballComponent *TPinballTable_find_component(TPinballTable *self, const char *componentName)
{
	int index;
	for (index = 0; index < self->ComponentList.count; index++)
	{
		TPinballComponent *component = (TPinballComponent *)self->ComponentList.items[index];
		const char *groupName = component->GroupName;
		if (groupName && !strcmp(groupName, componentName))
		{
			return component;
		}
	}

	pb_ShowMessageBox("Table cant find:", componentName);
	return NULL;
}

TPinballComponent *TPinballTable_find_component_i(TPinballTable *self, int groupIndex)
{
	char Buffer[40];
	int index;
	memset(Buffer, 0, sizeof Buffer);
	for (index = 0; index < self->ComponentList.count; index++)
	{
		TPinballComponent *component = (TPinballComponent *)self->ComponentList.items[index];
		if (component->GroupIndex == groupIndex)
			return component;
	}

	sprintf(Buffer, "%d", groupIndex);
	pb_ShowMessageBox("Table cant find (lh):", Buffer);
	return NULL;
}

int TPinballTable_AddScore(TPinballTable *self, int score)
{
	int addedScore;
	if (self->JackpotScoreFlag)
	{
		const int jackpotLimit = !pb_FullTiltMode ? 5000000 : 10000000;
		self->JackpotScore += score;
		if (self->JackpotScore > jackpotLimit)
			self->JackpotScore = jackpotLimit;
	}
	if (self->BonusScoreFlag)
	{
		self->BonusScore += score;
		if (self->BonusScore > 5000000)
			self->BonusScore = 5000000;
	}
	addedScore = self->ScoreAdded + score * TPinballTable_score_multipliers[self->ScoreMultiplier];
	self->CurScore += addedScore;
	if (self->CurScore > 1000000000)
	{
		++self->CurScoreE9;
		self->CurScore = self->CurScore - 1000000000;
	}
	score_set(self->CurScoreStruct, self->CurScore);
	return addedScore;
}

void TPinballTable_ChangeBallCount(TPinballTable *self, int count)
{
	self->BallCount = count;
	if (count <= 0)
	{
		score_erase(self->ScoreBallcount, 1);
	}
	else
	{
		score_set(self->ScoreBallcount, self->MaxBallCount - count + 1);
		score_update(self->ScoreBallcount);
	}
}

void TPinballTable_tilt(TPinballTable *self, float time)
{
	if (!self->TiltLockFlag && !self->BallInDrainFlag)
	{
		int index;

		TTextBox_Clear(pb_InfoTextBox, 0);
		TTextBox_Clear(pb_MissTextBox, 0);
		TTextBox_Display(pb_InfoTextBox, pb_get_rc_string(Msg_STRING136), -1.0, 0);
		loader_play_sound(self->SoundIndex3, NULL, "TPinballTable1");
		self->TiltTimeoutTimer = timer_set(30.0, self, TPinballTable_tilt_timeout);

		for (index = 0; index < self->ComponentList.count; index++)
		{
			TPinballComponent *component = (TPinballComponent *)self->ComponentList.items[index];
			COMP_MESSAGE(component, MC_SetTiltLock, time);
		}
		COMP_MESSAGE(self->LightGroup, MC_TLightTurnOffTimed, 0);
		self->TiltLockFlag = 1;
		control_table_control_handler(MC_SetTiltLock);
	}
}


void TPinballTable_port_draw(TPinballComponent *comp)
{
	TPinballTable *self = (TPinballTable *)comp;
	int index;
	for (index = 0; index < self->ComponentList.count; index++)
	{
		TPinballComponent *component = (TPinballComponent *)self->ComponentList.items[index];
		COMP_PORT_DRAW(component);
	}
}

int TPinballTable_Message(TPinballComponent *comp, int code, float value)
{
	TPinballTable *self = (TPinballTable *)comp;
	const char *rc_text;
	int index;

	switch (code)
	{
	case MC_LeftFlipperInputPressed:
		if (!self->TiltLockFlag)
		{
			COMP_MESSAGE(self->FlipperL, MC_TFlipperExtend, value);
		}
		break;
	case MC_LeftFlipperInputReleased:
		if (!self->TiltLockFlag)
		{
			COMP_MESSAGE(self->FlipperL, MC_TFlipperRetract, value);
		}
		break;
	case MC_RightFlipperInputPressed:
		if (!self->TiltLockFlag)
		{
			COMP_MESSAGE(self->FlipperR, MC_TFlipperExtend, value);
		}
		break;
	case MC_RightFlipperInputReleased:
		if (!self->TiltLockFlag)
		{
			COMP_MESSAGE(self->FlipperR, MC_TFlipperRetract, value);
		}
		break;
	case MC_PlungerInputPressed:
	case MC_PlungerInputReleased:
		COMP_MESSAGE(self->Plunger, code, value);
		break;
	case MC_Pause:
	case MC_Resume:
	case MC_LooseFocus:
		for (index = 0; index < self->ComponentList.count; index++)
		{
			TPinballComponent *component = (TPinballComponent *)self->ComponentList.items[index];
			COMP_MESSAGE(component, code, value);
		}
		break;
	case MC_ClearTiltLock:
		COMP_MESSAGE(self->LightGroup, MC_TLightResetTimed, 0.0);
		if (self->TiltLockFlag)
		{
			self->TiltLockFlag = 0;
			if (self->TiltTimeoutTimer)
				timer_kill(self->TiltTimeoutTimer);
			self->TiltTimeoutTimer = 0;
		}
		break;
	case MC_StartGamePlayer1:
		COMP_MESSAGE(self->LightGroup, MC_TLightGroupReset, 0.0);
		COMP_MESSAGE(self->LightGroup, MC_TLightResetAndTurnOff, 0.0);
		COMP_MESSAGE(self->Plunger, MC_PlungerStartFeedTimer, 0.0);
		if (self->Demo && self->Demo->ActiveFlag)
			rc_text = pb_get_rc_string(Msg_STRING131);
		else
			rc_text = pb_get_rc_string(Msg_STRING127);
		TTextBox_Display(pb_InfoTextBox, rc_text, -1.0, 0);
		if (self->Demo)
			COMP_MESSAGE(self->Demo, MC_NewGame, 0.0);
		break;
	case MC_NewGame:
		if (self->EndGameTimeoutTimer)
		{
			timer_kill(self->EndGameTimeoutTimer);
			TPinballTable_EndGame_timeout(0, self);
			pb_mode_change(GameModes_InGame);
		}
		if (self->LightShowTimer)
		{
			timer_kill(self->LightShowTimer);
			self->LightShowTimer = 0;
			COMP_MESSAGE(self, MC_StartGamePlayer1, 0.0);
		}
		else
		{
			TBall *ball;
			int playerCount;
			scoreStruct *plr1Score;
			int plrIndex;
			int scoreIndex;
			float time;

			/* Some of the control cheats persist across games.
			   Was this loose anti-cheat by design? */
			self->CheatsUsed = 0;
			COMP_MESSAGE(self, MC_Reset, 0.0);
			ball = (TBall *)self->BallList.items[0];
			ball->Position.Y = 0.0;
			ball->Position.X = 0.0;
			ball->Position.Z = -0.8f;

			playerCount = (int)FFLOOR(value);
			self->PlayerCount = playerCount;
			if (playerCount >= 1)
			{
				if (playerCount > 4)
					self->PlayerCount = 4;
			}
			else
			{
				self->PlayerCount = 1;
			}

			plr1Score = self->PlayerScores[0].ScoreStruct;
			self->CurrentPlayer = 0;
			self->CurScoreStruct = plr1Score;
			self->CurScore = 0;
			score_set(plr1Score, 0);
			self->ScoreMultiplier = 0;

			for (plrIndex = 1; plrIndex < self->PlayerCount; ++plrIndex)
			{
				score_struct_super *scorePtr = &self->PlayerScores[plrIndex];
				score_set(scorePtr->ScoreStruct, 0);
				scorePtr->Score = 0;
				scorePtr->ScoreE9Part = 0;
				scorePtr->BallCount = self->MaxBallCount;
				scorePtr->ExtraBalls = self->ExtraBalls;
				scorePtr->BallLockedCounter = self->BallLockedCounter;
				scorePtr->JackpotScore = self->JackpotScore;
			}

			self->BallCount = self->MaxBallCount;
			TPinballTable_ChangeBallCount(self, self->BallCount);
			score_set(self->ScorePlayerNumber1, self->CurrentPlayer + 1);
			score_update(self->ScorePlayerNumber1);

			for (scoreIndex = 4 - self->PlayerCount; scoreIndex > 0; scoreIndex--)
			{
				score_set(self->PlayerScores[scoreIndex].ScoreStruct, -1);
			}

			self->JackpotScoreFlag = 0;
			self->BonusScoreFlag = 0;
			self->UnknownP71 = 0;
			TTextBox_Clear(pb_InfoTextBox, 0);
			TTextBox_Clear(pb_MissTextBox, 0);
			COMP_MESSAGE(self->LightGroup, MC_TLightGroupLightShowAnim, 0.2f);
			time = loader_play_sound(self->SoundIndex1, NULL, "TPinballTable2");
			if (time < 0)
				time = 5.0f;
			self->LightShowTimer = timer_set(time, self, TPinballTable_LightShow_timeout);
		}

		if (pb_FullTiltMode)
		{
			/* Multi-ball is FT exclusive feature, at least for now. */
			self->MultiballFlag = 1;
			self->JackpotScore = 500000;
		}
		midi_play_track(MidiTracks_Track1, 1);
		break;
	case MC_PlungerRelaunchBall:
		if (self->ReplayTimer)
			timer_kill(self->ReplayTimer);
		self->ReplayTimer = timer_set(FFLOOR(value), self, TPinballTable_replay_timer_cb);
		self->ReplayActiveFlag = 1;
		break;
	case MC_SwitchToNextPlayer:
		{
			const char *textboxText;
			int nextPlayer;
			score_struct_super *nextScorePtr;

			if (self->PlayerCount <= 1)
			{
				if (self->Demo->ActiveFlag)
					textboxText = pb_get_rc_string(Msg_STRING131);
				else
					textboxText = pb_get_rc_string(Msg_STRING127);
				TTextBox_Display(pb_InfoTextBox, textboxText, -1.0, 0);
				break;
			}

			nextPlayer = (self->CurrentPlayer + 1) % self->PlayerCount;
			nextScorePtr = &self->PlayerScores[nextPlayer];
			if (nextScorePtr->BallCount <= 0)
				break;

			self->PlayerScores[self->CurrentPlayer].Score = self->CurScore;
			self->PlayerScores[self->CurrentPlayer].ScoreE9Part = self->CurScoreE9;
			self->PlayerScores[self->CurrentPlayer].BallCount = self->BallCount;
			self->PlayerScores[self->CurrentPlayer].ExtraBalls = self->ExtraBalls;
			self->PlayerScores[self->CurrentPlayer].BallLockedCounter = self->BallLockedCounter;
			self->PlayerScores[self->CurrentPlayer].JackpotScore = self->JackpotScore;

			self->CurScore = nextScorePtr->Score;
			self->CurScoreE9 = nextScorePtr->ScoreE9Part;
			self->BallCount = nextScorePtr->BallCount;
			self->ExtraBalls = nextScorePtr->ExtraBalls;
			self->BallLockedCounter = nextScorePtr->BallLockedCounter;
			self->JackpotScore = nextScorePtr->JackpotScore;

			self->CurScoreStruct = nextScorePtr->ScoreStruct;
			score_set(self->CurScoreStruct, self->CurScore);
			self->CurScoreStruct->DirtyFlag = 1;

			TPinballTable_ChangeBallCount(self, self->BallCount);
			score_set(self->ScorePlayerNumber1, nextPlayer + 1);
			score_update(self->ScorePlayerNumber1);

			for (index = 0; index < self->ComponentList.count; index++)
			{
				TPinballComponent *component = (TPinballComponent *)self->ComponentList.items[index];
				COMP_MESSAGE(component, MC_PlayerChanged, (float)nextPlayer);
			}

			textboxText = NULL;
			switch (nextPlayer)
			{
			case 0:
				if (self->Demo->ActiveFlag)
					textboxText = pb_get_rc_string(Msg_STRING131);
				else
					textboxText = pb_get_rc_string(Msg_STRING127);
				break;
			case 1:
				if (self->Demo->ActiveFlag)
					textboxText = pb_get_rc_string(Msg_STRING132);
				else
					textboxText = pb_get_rc_string(Msg_STRING128);
				break;
			case 2:
				if (self->Demo->ActiveFlag)
					textboxText = pb_get_rc_string(Msg_STRING133);
				else
					textboxText = pb_get_rc_string(Msg_STRING129);
				break;
			case 3:
				if (self->Demo->ActiveFlag)
					textboxText = pb_get_rc_string(Msg_STRING134);
				else
					textboxText = pb_get_rc_string(Msg_STRING130);
				break;
			default:
				break;
			}

			if (textboxText != NULL)
				TTextBox_Display(pb_InfoTextBox, textboxText, -1, 0);
			self->JackpotScoreFlag = 0;
			self->BonusScoreFlag = 0;
			self->UnknownP71 = 0;
			self->CurrentPlayer = nextPlayer;
		}
		break;
	case MC_GameOver:
		loader_play_sound(self->SoundIndex2, NULL, "TPinballTable3");
		TTextBox_Clear(pb_MissTextBox, 0);
		TTextBox_Display(pb_InfoTextBox, pb_get_rc_string(Msg_STRING135), -1.0, 0);
		self->EndGameTimeoutTimer = timer_set(3.0, self, TPinballTable_EndGame_timeout);
		break;
	case MC_Reset:
		for (index = 0; index < self->ComponentList.count; index++)
		{
			TPinballComponent *component = (TPinballComponent *)self->ComponentList.items[index];
			COMP_MESSAGE(component, MC_Reset, 0);
		}
		if (self->ReplayTimer)
			timer_kill(self->ReplayTimer);
		self->ReplayTimer = 0;
		if (self->LightShowTimer)
		{
			timer_kill(self->LightShowTimer);
			COMP_MESSAGE(self->LightGroup, MC_TLightGroupReset, 0.0);
		}
		self->LightShowTimer = 0;
		self->ScoreMultiplier = 0;
		self->ScoreAdded = 0;
		self->ReflexShotScore = 0;
		self->BonusScore = 10000;
		self->BonusScoreFlag = 0;
		self->JackpotScore = 20000;
		self->JackpotScoreFlag = 0;
		self->UnknownP71 = 0;
		self->ExtraBalls = 0;
		self->MultiballCount = 0;
		self->BallLockedCounter = 0;
		self->MultiballFlag = 0;
		self->UnknownP78 = 0;
		self->ReplayActiveFlag = 0;
		self->ReplayTimer = 0;
		self->TiltLockFlag = 0;
		break;

	default: break;
	}

	control_table_control_handler(code);
	return 0;
}

TBall *TPinballTable_AddBall(TPinballTable *self, vector2 position)
{
	TBall *ball = NULL;
	int index;

	for (index = 0; index < self->BallList.count; index++)
	{
		TBall *curBall = (TBall *)self->BallList.items[index];
		if (!curBall->ActiveFlag)
		{
			ball = curBall;
			break;
		}
	}

	if (ball != NULL)
	{
		ball->ActiveFlag = 1;
		ball->Position.Z = ball->Radius;
		ball->Direction.X = 0.0f;
		ball->Direction.Y = 0.0f;
		ball->Direction.Z = 0.0f;
		ball->Speed = 0;
		ball->TimeDelta = 0;
		ball->EdgeCollisionCount = 0;
		ball->CollisionFlag = 0;
		ball->CollisionMask = 1;
		ball->CollisionComp = NULL;
	}
	else
	{
		if (self->BallList.count >= 20)
			return NULL;
		ball = TBall_new(self, -1);
		ptrvec_push(&self->BallList, ball);
	}

	ball->Position.X = position.X;
	ball->Position.Y = position.Y;
	ball->PrevPosition = ball->Position;
	ball->StuckCounter = 0;
	ball->LastActiveTime = pb_time_ticks;

	return ball;
}

int TPinballTable_BallCountInRect(TPinballTable *self, const RectF *rect)
{
	int count = 0;
	int index;
	for (index = 0; index < self->BallList.count; index++)
	{
		const TBall *ball = (const TBall *)self->BallList.items[index];
		if (ball->ActiveFlag &&
			ball->Position.X >= rect->XMin &&
			ball->Position.Y >= rect->YMin &&
			ball->Position.X <= rect->XMax &&
			ball->Position.Y <= rect->YMax)
		{
			count++;
		}
	}
	return count;
}

int TPinballTable_BallCountInRect2(TPinballTable *self, const vector2 *pos, float margin)
{
	RectF rect;
	memset(&rect, 0, sizeof rect);
	rect.XMin = pos->X - margin;
	rect.XMax = pos->X + margin;
	rect.YMin = pos->Y - margin;
	rect.YMax = pos->Y + margin;
	return TPinballTable_BallCountInRect(self, &rect);
}

void TPinballTable_EndGame_timeout(int timerId, void *caller)
{
	TPinballTable *table = (TPinballTable *)caller;
	int index;
	(void)timerId;

	table->EndGameTimeoutTimer = 0;
	pb_end_game();

	for (index = 0; index < table->ComponentList.count; index++)
	{
		TPinballComponent *component = (TPinballComponent *)table->ComponentList.items[index];
		COMP_MESSAGE(component, MC_GameOver, 0);
	}
	if (table->Demo)
		COMP_MESSAGE(table->Demo, MC_GameOver, 0.0);
	control_handler(MC_ControlMissionStarted, (TPinballComponent *)pb_MissTextBox);
	TTextBox_Display(pb_InfoTextBox, pb_get_rc_string(Msg_STRING125), -1.0, 0);
}

void TPinballTable_LightShow_timeout(int timerId, void *caller)
{
	TPinballTable *table = (TPinballTable *)caller;
	(void)timerId;
	table->LightShowTimer = 0;
	COMP_MESSAGE(table, MC_StartGamePlayer1, 0.0);
}

void TPinballTable_replay_timer_cb(int timerId, void *caller)
{
	TPinballTable *table = (TPinballTable *)caller;
	(void)timerId;
	table->ReplayActiveFlag = 0;
	table->ReplayTimer = 0;
}

void TPinballTable_tilt_timeout(int timerId, void *caller)
{
	TPinballTable *table = (TPinballTable *)caller;
	vector2 vec;
	int index;
	(void)timerId;

	vec.X = 0.0f;
	vec.Y = 0.0f;

	table->TiltTimeoutTimer = 0;
	if (table->TiltLockFlag)
	{
		for (index = 0; index < table->BallList.count; index++)
		{
			TBall *ball = (TBall *)table->BallList.items[index];
			COMP_COLLISION(table->Drain, ball, &vec, &vec, 0.0, NULL);
		}
	}
}
