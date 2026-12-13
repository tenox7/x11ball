/* control.h - the rules of the table: the control functions of the
   components and the missions. ANSI C89. From control.h / control.cpp.

   Only what other files use is here. All the other control functions
   (BumperControl, MissionControl, the mission controllers, SpecialAddScore,
   make_component_link, ...), the score arrays (control_bump_scores1, ...),
   the tags and extraball_light_flag are static in control.c and keep their
   C++ names. Names over 31 characters:
     DeploymentChuteToEscapeChuteOneWayControl -> DeplChuteToEscapeChuteControl
     DeploymentChuteToTableOneWayControl       -> DeplChuteToTableOneWayControl
     control_bumber_target_lights_tag          -> control_bumber_tgt_lights_tag
     control_ramp_bmpr_inc_lights_tag          -> control_ramp_bmpr_inc_lts_tag
     control_top_circle_tgt_lights_tag         -> control_top_circle_tgt_lts_tag

   The C++ references to the Component of a tag ("TLight*& lite1 =
   control_lite1_tag.Component;") are macros in control.c:
     #define lite1 ((TLight *)control_lite1_tag.Component)
   A tag is "static component_tag control_lite1_tag = {"lite1", KIND_TLight,
   NULL};". */

#ifndef CONTROL_H
#define CONTROL_H

#include "tpbcomp.h"

/* void (&ControlFunc)(MessageCode, TPinballComponent*) */
typedef void (*control_func)(int code, TPinballComponent *caller);

/* component_tag_base and component_tag<T> in one struct. Kind is the KIND_
   of T. make_component_link stores the component in Component only when
   kind_derives(comp->vt->kind, Kind) (the dynamic_cast of SetComponent);
   else it stores NULL (C++ asserted). */
struct component_tag
{
	const char *Name;
	int Kind;
	TPinballComponent *Component;
};

struct component_control
{
	control_func ControlFunc;
	unsigned int ScoreCount;
	const int *Scores;
};

/* Tag: component_tag_base & */
struct component_info
{
	component_tag *Tag;
	component_control Control;
};

/* class control: static data */
extern TPinballTable *control_TableG;
extern component_info control_score_components[88];
extern component_tag *control_simple_components[145];
extern int control_waiting_deployment_flag;
extern int control_table_unlimited_balls;
extern int control_easyMode;
extern int control_RankRcArray[9];     /* Msg */
extern int control_MissionRcArray[17]; /* Msg */
extern int control_mission_select_scores[17];
/* std::reference_wrapper<TSink*> and <TLight*>: the tags; use
   (TSink *)control_WormholeSinkArray[i]->Component. */
extern component_tag *control_WormholeSinkArray[3];
extern component_tag *control_WormholeLightArray1[3];
extern component_tag *control_WormholeLightArray2[3];

/* class control: static methods used outside control.c */
void control_make_links(TPinballTable *table);
void control_ClearLinks(void);
/* handler(MessageCode code, TPinballComponent *cmp) */
void control_handler(int code, TPinballComponent *cmp);
void control_pbctrl_bdoor_controller(char key);
/* UnstuckBall(TBall& ball, int dt) */
void control_UnstuckBall(TBall *ball, int dt);
void control_cheat_bump_rank(void);
/* table_control_handler(MessageCode code) */
void control_table_control_handler(int code);

#endif
