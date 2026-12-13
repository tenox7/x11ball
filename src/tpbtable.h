/* tpbtable.h - TPinballTable: the table, which owns all components.
   ANSI C89. From TPinballTable.h / TPinballTable.cpp. */

#ifndef TPBTABLE_H
#define TPBTABLE_H

#include "tpbcomp.h"

struct score_struct_super
{
	scoreStruct *ScoreStruct;
	int Score;
	int ScoreE9Part;
	int JackpotScore;
	int BallCount;
	int ExtraBalls;
	int BallLockedCounter;
};

/* ComponentList: ptrvec of TPinballComponent * (one entry for each
   component; the component destroy removes it). BallList: ptrvec of
   TBall *. FlipperList: ptrvec of TFlipper *. The table destroy frees the
   three lists. The private static score_multipliers is static in
   tpbtable.c. */
struct TPinballTable
{
	TPINBALLCOMPONENT_FIELDS
	TFlipper *FlipperL;
	TFlipper *FlipperR;
	scoreStruct *CurScoreStruct;
	scoreStruct *ScoreBallcount;
	scoreStruct *ScorePlayerNumber1;
	int CheatsUsed;
	int SoundIndex1;
	int SoundIndex2;
	int SoundIndex3;
	int BallInDrainFlag;
	int CurScore;
	int CurScoreE9;
	int LightShowTimer;
	int EndGameTimeoutTimer;
	int TiltTimeoutTimer;
	score_struct_super PlayerScores[4];
	int PlayerCount;
	int CurrentPlayer;
	TPlunger *Plunger;
	TDrain *Drain;
	TDemo *Demo;
	int XOffset;
	int YOffset;
	int Width;
	int Height;
	ptrvec ComponentList;
	ptrvec BallList;
	ptrvec FlipperList;
	TLightGroup *LightGroup;
	float GravityDirVectMult;
	float GravityAngleX;
	float GravityAnglY;
	float CollisionCompOffset;
	vector2 PlungerPosition;
	int ScoreMultiplier;
	int ScoreAdded;
	int ReflexShotScore;
	int BonusScore;
	int BonusScoreFlag;
	int JackpotScore;
	int JackpotScoreFlag;
	int UnknownP71;
	int BallCount;
	int MaxBallCount;
	int ExtraBalls;
	int MultiballCount;
	int BallLockedCounter;
	int MultiballFlag;
	int UnknownP78;
	int ReplayActiveFlag;
	int ReplayTimer;
	int UnknownP81;
	int UnknownP82;
	int TiltLockFlag;
};

extern const component_vtbl TPinballTable_vtbl;
TPinballTable *TPinballTable_new(void);
void TPinballTable_init(TPinballTable *self);
/* Slot functions */
void TPinballTable_destroy(TPinballComponent *self);
void TPinballTable_port_draw(TPinballComponent *self);
int TPinballTable_Message(TPinballComponent *self, int code, float value);
/* find_component(LPCSTR componentName) */
TPinballComponent *TPinballTable_find_component(TPinballTable *self, const char *componentName);
/* find_component(int groupIndex) */
TPinballComponent *TPinballTable_find_component_i(TPinballTable *self, int groupIndex);
int TPinballTable_AddScore(TPinballTable *self, int score);
void TPinballTable_ChangeBallCount(TPinballTable *self, int count);
void TPinballTable_tilt(TPinballTable *self, float time);
TBall *TPinballTable_AddBall(TPinballTable *self, vector2 position);
/* BallCountInRect(const RectF& rect) */
int TPinballTable_BallCountInRect(TPinballTable *self, const RectF *rect);
/* BallCountInRect(const vector2& pos, float margin) */
int TPinballTable_BallCountInRect2(TPinballTable *self, const vector2 *pos, float margin);
/* Static methods (timer callbacks) */
void TPinballTable_EndGame_timeout(int timerId, void *caller);
void TPinballTable_LightShow_timeout(int timerId, void *caller);
void TPinballTable_replay_timer_cb(int timerId, void *caller); /* replay_timer_callback */
void TPinballTable_tilt_timeout(int timerId, void *caller);

#endif
