/* tbumper.h - TBumper: a pop bumper. ANSI C89. From TBumper.h / TBumper.cpp. */

#ifndef TBUMPER_H
#define TBUMPER_H

#include "tcollcmp.h"

struct TBumper_player_backup
{
	int MessageField;
	int BmpIndex;
};

struct TBumper
{
	TCOLLISIONCOMPONENT_FIELDS
	int BmpIndex;
	int Timer;
	float TimerTime;
	float OriginalThreshold;
	int SoundIndex4;
	int SoundIndex3;
	TBumper_player_backup PlayerData[4];
};

extern const component_vtbl TBumper_vtbl;
TBumper *TBumper_new(TPinballTable *table, int groupIndex);
void TBumper_init(TBumper *self, TPinballTable *table, int groupIndex);
int TBumper_Message(TPinballComponent *self, int code, float value);
void TBumper_Collision(TCollisionComponent *self, TBall *ball, vector2 *nextPosition, vector2 *direction,
                       float distance, TEdgeSegment *edge);
void TBumper_Fire(TBumper *self);
void TBumper_TimerExpired(int timerId, void *caller);

#endif
