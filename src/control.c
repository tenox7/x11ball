/* control.c - the rules of the table: the control tables of the components and their handler functions. Converted from control.cpp of SpaceCadetPinball. */

#include "config.h"

#include <assert.h>
#include <stdarg.h>

#include "control.h"

#include "sound.h"
#include "pb.h"
#include "tball.h"
#include "tblocker.h"
#include "tbumper.h"
#include "tcompgrp.h"
#include "tflagspn.h"
#include "tlight.h"
#include "tlightbg.h"
#include "tlightgr.h"
#include "tlightro.h"
#include "tpbtable.h"
#include "tpoptgt.h"
#include "tsink.h"
#include "tsolotgt.h"
#include "tsound.h"
#include "ttripwir.h"
#include "tdrain.h"
#include "tflipper.h"
#include "tgate.h"
#include "thole.h"
#include "tkickbck.h"
#include "tkickout.h"
#include "toneway.h"
#include "tramp.h"
#include "tplunger.h"
#include "twall.h"
#include "ttextbox.h"
#include "translat.h"

/* snprintf(buf, size, fmt, ...): C89 has no snprintf. The text is made in
   a large buffer, then cut to size - 1 characters, as snprintf does. */
static void ctl_snprintf(char *buf, size_t size, const char *fmt, ...)
{
	char tmp[1024];
	size_t len;
	va_list ap;

	va_start(ap, fmt);
	vsprintf(tmp, fmt, ap);
	va_end(ap);
	len = strlen(tmp);
	if (len > size - 1)
		len = size - 1;
	memcpy(buf, tmp, len);
	buf[len] = '\0';
}

static int control_bump_scores1[] = {500, 1000, 1500, 2000};
static int control_roll_scores1[] = {2000};
static int control_bump_scores2[] = {1500, 2500, 3500, 4500};
static int control_roll_scores2[] = {500};
static int control_rebo_score1[] = {500};
static int control_oneway4_score1[6] = {15000, 30000, 75000, 30000, 15000, 7500};
static int control_ramp_score1[1] = {5000};
static int control_roll_score1[1] = {20000};
static int control_roll_score2[2] = {5000, 25000};
static int control_roll_score3[1] = {10000};
static int control_roll_score4[1] = {500};
static int control_flag_score1[2] = {500, 2500};
static int control_kickout_score1[5] = {10000, 0, 20000, 50000, 150000};
static int control_sink_score1[3] = {2500, 5000, 7500};
static int control_target_score1[2] = {500, 5000};
static int control_target_score2[3] = {1500, 10000, 50000};
static int control_target_score3[2] = {500, 1500};
static int control_target_score4[1] = {750};
static int control_target_score5[1] = {1000};
static int control_target_score6[1] = {750};
static int control_target_score7[1] = {750};
static int control_roll_score5[1] = {10000};
static int control_kickout_score2[1] = {20000};
static int control_kickout_score3[1] = {50000};

static component_tag control_attack_bump_tag = {"attack_bumpers", KIND_TComponentGroup, NULL};
static component_tag control_launch_bump_tag = {"launch_bumpers", KIND_TComponentGroup, NULL};
static component_tag control_block1_tag = {"v_bloc1", KIND_TBlocker, NULL};
static component_tag control_bump1_tag = {"a_bump1", KIND_TBumper, NULL};
static component_tag control_bump2_tag = {"a_bump2", KIND_TBumper, NULL};
static component_tag control_bump3_tag = {"a_bump3", KIND_TBumper, NULL};
static component_tag control_bump4_tag = {"a_bump4", KIND_TBumper, NULL};
static component_tag control_bump5_tag = {"a_bump5", KIND_TBumper, NULL};
static component_tag control_bump6_tag = {"a_bump6", KIND_TBumper, NULL};
static component_tag control_bump7_tag = {"a_bump7", KIND_TBumper, NULL};
static component_tag control_drain_tag = {"drain", KIND_TDrain, NULL};
static component_tag control_flag1_tag = {"a_flag1", KIND_TFlagSpinner, NULL};
static component_tag control_flag2_tag = {"a_flag2", KIND_TFlagSpinner, NULL};
static component_tag control_flip1_tag = {"a_flip1", KIND_TFlipper, NULL};
static component_tag control_flip2_tag = {"a_flip2", KIND_TFlipper, NULL};
static component_tag control_fuel_bargraph_tag = {"fuel_bargraph", KIND_TLightBargraph, NULL};
static component_tag control_gate1_tag = {"v_gate1", KIND_TGate, NULL};
static component_tag control_gate2_tag = {"v_gate2", KIND_TGate, NULL};
static component_tag control_info_text_box_tag = {"info_text_box", KIND_TTextBox, NULL};
static component_tag control_kicker1_tag = {"a_kick1", KIND_TKickback, NULL};
static component_tag control_kicker2_tag = {"a_kick2", KIND_TKickback, NULL};
static component_tag control_kickout1_tag = {"a_kout1", KIND_TKickout, NULL};
static component_tag control_kickout2_tag = {"a_kout2", KIND_TKickout, NULL};
static component_tag control_kickout3_tag = {"a_kout3", KIND_TKickout, NULL};
static component_tag control_lite1_tag = {"lite1", KIND_TLight, NULL};
static component_tag control_lite2_tag = {"lite2", KIND_TLight, NULL};
static component_tag control_lite3_tag = {"lite3", KIND_TLight, NULL};
static component_tag control_lite4_tag = {"lite4", KIND_TLight, NULL};
static component_tag control_lite5_tag = {"lite5", KIND_TLight, NULL};
static component_tag control_lite6_tag = {"lite6", KIND_TLight, NULL};
static component_tag control_lite7_tag = {"lite7", KIND_TLight, NULL};
static component_tag control_lite8_tag = {"lite8", KIND_TLight, NULL};
static component_tag control_lite9_tag = {"lite9", KIND_TLight, NULL};
static component_tag control_lite10_tag = {"lite10", KIND_TLight, NULL};
static component_tag control_lite11_tag = {"lite11", KIND_TLight, NULL};
static component_tag control_lite12_tag = {"lite12", KIND_TLight, NULL};
static component_tag control_lite13_tag = {"lite13", KIND_TLight, NULL};
static component_tag control_lite16_tag = {"lite16", KIND_TLight, NULL};
static component_tag control_lite17_tag = {"lite17", KIND_TLight, NULL};
static component_tag control_lite18_tag = {"lite18", KIND_TLight, NULL};
static component_tag control_lite19_tag = {"lite19", KIND_TLight, NULL};
static component_tag control_lite20_tag = {"lite20", KIND_TLight, NULL};
static component_tag control_lite21_tag = {"lite21", KIND_TLight, NULL};
static component_tag control_lite22_tag = {"lite22", KIND_TLight, NULL};
static component_tag control_lite23_tag = {"lite23", KIND_TLight, NULL};
static component_tag control_lite24_tag = {"lite24", KIND_TLight, NULL};
static component_tag control_lite25_tag = {"lite25", KIND_TLight, NULL};
static component_tag control_lite26_tag = {"lite26", KIND_TLight, NULL};
static component_tag control_lite27_tag = {"lite27", KIND_TLight, NULL};
static component_tag control_lite28_tag = {"lite28", KIND_TLight, NULL};
static component_tag control_lite29_tag = {"lite29", KIND_TLight, NULL};
static component_tag control_lite30_tag = {"lite30", KIND_TLight, NULL};
static component_tag control_lite38_tag = {"lite38", KIND_TLight, NULL};
static component_tag control_lite39_tag = {"lite39", KIND_TLight, NULL};
static component_tag control_lite40_tag = {"lite40", KIND_TLight, NULL};
static component_tag control_lite54_tag = {"lite54", KIND_TLight, NULL};
static component_tag control_lite55_tag = {"lite55", KIND_TLight, NULL};
static component_tag control_lite56_tag = {"lite56", KIND_TLight, NULL};
static component_tag control_lite58_tag = {"lite58", KIND_TLight, NULL};
static component_tag control_lite59_tag = {"lite59", KIND_TLight, NULL};
static component_tag control_lite60_tag = {"lite60", KIND_TLight, NULL};
static component_tag control_lite61_tag = {"lite61", KIND_TLight, NULL};
static component_tag control_lite62_tag = {"lite62", KIND_TLight, NULL};
static component_tag control_lite67_tag = {"lite67", KIND_TLight, NULL};
static component_tag control_lite68_tag = {"lite68", KIND_TLight, NULL};
static component_tag control_lite69_tag = {"lite69", KIND_TLight, NULL};
static component_tag control_lite70_tag = {"lite70", KIND_TLight, NULL};
static component_tag control_lite71_tag = {"lite71", KIND_TLight, NULL};
static component_tag control_lite72_tag = {"lite72", KIND_TLight, NULL};
static component_tag control_lite77_tag = {"lite77", KIND_TLight, NULL};
static component_tag control_lite84_tag = {"lite84", KIND_TLight, NULL};
static component_tag control_lite85_tag = {"lite85", KIND_TLight, NULL};
static component_tag control_lite101_tag = {"lite101", KIND_TLight, NULL};
static component_tag control_lite102_tag = {"lite102", KIND_TLight, NULL};
static component_tag control_lite103_tag = {"lite103", KIND_TLight, NULL};
static component_tag control_lite104_tag = {"lite104", KIND_TLight, NULL};
static component_tag control_lite105_tag = {"lite105", KIND_TLight, NULL};
static component_tag control_lite106_tag = {"lite106", KIND_TLight, NULL};
static component_tag control_lite107_tag = {"lite107", KIND_TLight, NULL};
static component_tag control_lite108_tag = {"lite108", KIND_TLight, NULL};
static component_tag control_lite109_tag = {"lite109", KIND_TLight, NULL};
static component_tag control_lite110_tag = {"lite110", KIND_TLight, NULL};
static component_tag control_lite130_tag = {"lite130", KIND_TLight, NULL};
static component_tag control_lite131_tag = {"lite131", KIND_TLight, NULL};
static component_tag control_lite132_tag = {"lite132", KIND_TLight, NULL};
static component_tag control_lite133_tag = {"lite133", KIND_TLight, NULL};
static component_tag control_lite169_tag = {"lite169", KIND_TLight, NULL};
static component_tag control_lite170_tag = {"lite170", KIND_TLight, NULL};
static component_tag control_lite171_tag = {"lite171", KIND_TLight, NULL};
static component_tag control_lite195_tag = {"lite195", KIND_TLight, NULL};
static component_tag control_lite196_tag = {"lite196", KIND_TLight, NULL};
static component_tag control_lite198_tag = {"lite198", KIND_TLight, NULL};
static component_tag control_lite199_tag = {"lite199", KIND_TLight, NULL};
static component_tag control_lite200_tag = {"lite200", KIND_TLight, NULL};
static component_tag control_lite300_tag = {"lite300", KIND_TLight, NULL};
static component_tag control_lite301_tag = {"lite301", KIND_TLight, NULL};
static component_tag control_lite302_tag = {"lite302", KIND_TLight, NULL};
static component_tag control_lite303_tag = {"lite303", KIND_TLight, NULL};
static component_tag control_lite304_tag = {"lite304", KIND_TLight, NULL};
static component_tag control_lite305_tag = {"lite305", KIND_TLight, NULL};
static component_tag control_lite306_tag = {"lite306", KIND_TLight, NULL};
static component_tag control_lite307_tag = {"lite307", KIND_TLight, NULL};
static component_tag control_lite308_tag = {"lite308", KIND_TLight, NULL};
static component_tag control_lite309_tag = {"lite309", KIND_TLight, NULL};
static component_tag control_lite310_tag = {"lite310", KIND_TLight, NULL};
static component_tag control_lite311_tag = {"lite311", KIND_TLight, NULL};
static component_tag control_lite312_tag = {"lite312", KIND_TLight, NULL};
static component_tag control_lite313_tag = {"lite313", KIND_TLight, NULL};
static component_tag control_lite314_tag = {"lite314", KIND_TLight, NULL};
static component_tag control_lite315_tag = {"lite315", KIND_TLight, NULL};
static component_tag control_lite316_tag = {"lite316", KIND_TLight, NULL};
static component_tag control_lite317_tag = {"lite317", KIND_TLight, NULL};
static component_tag control_lite318_tag = {"lite318", KIND_TLight, NULL};
static component_tag control_lite319_tag = {"lite319", KIND_TLight, NULL};
static component_tag control_lite320_tag = {"lite320", KIND_TLight, NULL};
static component_tag control_lite321_tag = {"lite321", KIND_TLight, NULL};
static component_tag control_lite322_tag = {"lite322", KIND_TLight, NULL};
static component_tag control_literoll179_tag = {"literoll179", KIND_TLight, NULL};
static component_tag control_literoll180_tag = {"literoll180", KIND_TLight, NULL};
static component_tag control_literoll181_tag = {"literoll181", KIND_TLight, NULL};
static component_tag control_literoll182_tag = {"literoll182", KIND_TLight, NULL};
static component_tag control_literoll183_tag = {"literoll183", KIND_TLight, NULL};
static component_tag control_literoll184_tag = {"literoll184", KIND_TLight, NULL};
static component_tag control_middle_circle_tag = {"middle_circle", KIND_TLightGroup, NULL};
static component_tag control_lchute_tgt_lights_tag = {"lchute_tgt_lights", KIND_TLightGroup, NULL};
static component_tag control_l_trek_lights_tag = {"l_trek_lights", KIND_TLightGroup, NULL};
static component_tag control_goal_lights_tag = {"goal_lights", KIND_TLightGroup, NULL};
static component_tag control_hyper_lights_tag = {"hyperspace_lights", KIND_TLightGroup, NULL};
static component_tag control_bmpr_inc_lights_tag = {"bmpr_inc_lights", KIND_TLightGroup, NULL};
static component_tag control_bpr_solotgt_lights_tag = {"bpr_solotgt_lights", KIND_TLightGroup, NULL};
static component_tag control_bsink_arrow_lights_tag = {"bsink_arrow_lights", KIND_TLightGroup, NULL};
static component_tag control_bumber_tgt_lights_tag = {"bumper_target_lights", KIND_TLightGroup, NULL};
static component_tag control_outer_circle_tag = {"outer_circle", KIND_TLightGroup, NULL};
static component_tag control_r_trek_lights_tag = {"r_trek_lights", KIND_TLightGroup, NULL};
static component_tag control_ramp_bmpr_inc_lts_tag = {"ramp_bmpr_inc_lights", KIND_TLightGroup, NULL};
static component_tag control_ramp_tgt_lights_tag = {"ramp_tgt_lights", KIND_TLightGroup, NULL};
static component_tag control_skill_shot_lights_tag = {"skill_shot_lights", KIND_TLightGroup, NULL};
static component_tag control_top_circle_tgt_lts_tag = {"top_circle_tgt_lights", KIND_TLightGroup, NULL};
static component_tag control_top_target_lights_tag = {"top_target_lights", KIND_TLightGroup, NULL};
static component_tag control_worm_hole_lights_tag = {"worm_hole_lights", KIND_TLightGroup, NULL};
static component_tag control_mission_text_box_tag = {"mission_text_box", KIND_TTextBox, NULL};
static component_tag control_oneway1_tag = {"s_onewy1", KIND_TOneway, NULL};
static component_tag control_oneway4_tag = {"s_onewy4", KIND_TOneway, NULL};
static component_tag control_oneway10_tag = {"s_onewy10", KIND_TOneway, NULL};
static component_tag control_plunger_tag = {"plunger", KIND_TPlunger, NULL};
static component_tag control_ramp_hole_tag = {"ramp_hole", KIND_THole, NULL};
static component_tag control_ramp_tag = {"ramp", KIND_TRamp, NULL};
static component_tag control_rebo1_tag = {"v_rebo1", KIND_TWall, NULL};
static component_tag control_rebo2_tag = {"v_rebo2", KIND_TWall, NULL};
static component_tag control_rebo3_tag = {"v_rebo3", KIND_TWall, NULL};
static component_tag control_rebo4_tag = {"v_rebo4", KIND_TWall, NULL};
static component_tag control_roll1_tag = {"a_roll1", KIND_TRollover, NULL};
static component_tag control_roll2_tag = {"a_roll2", KIND_TRollover, NULL};
static component_tag control_roll3_tag = {"a_roll3", KIND_TRollover, NULL};
static component_tag control_roll4_tag = {"a_roll4", KIND_TRollover, NULL};
static component_tag control_roll5_tag = {"a_roll5", KIND_TRollover, NULL};
static component_tag control_roll6_tag = {"a_roll6", KIND_TRollover, NULL};
static component_tag control_roll7_tag = {"a_roll7", KIND_TRollover, NULL};
static component_tag control_roll8_tag = {"a_roll8", KIND_TRollover, NULL};
static component_tag control_roll9_tag = {"a_roll9", KIND_TLightRollover, NULL};
static component_tag control_roll110_tag = {"a_roll110", KIND_TRollover, NULL};
static component_tag control_roll111_tag = {"a_roll111", KIND_TRollover, NULL};
static component_tag control_roll112_tag = {"a_roll112", KIND_TRollover, NULL};
static component_tag control_roll179_tag = {"a_roll179", KIND_TRollover, NULL};
static component_tag control_roll180_tag = {"a_roll180", KIND_TRollover, NULL};
static component_tag control_roll181_tag = {"a_roll181", KIND_TRollover, NULL};
static component_tag control_roll182_tag = {"a_roll182", KIND_TRollover, NULL};
static component_tag control_roll183_tag = {"a_roll183", KIND_TRollover, NULL};
static component_tag control_roll184_tag = {"a_roll184", KIND_TRollover, NULL};
static component_tag control_sink1_tag = {"v_sink1", KIND_TSink, NULL};
static component_tag control_sink2_tag = {"v_sink2", KIND_TSink, NULL};
static component_tag control_sink3_tag = {"v_sink3", KIND_TSink, NULL};
static component_tag control_sink7_tag = {"v_sink7", KIND_TSink, NULL};
static component_tag control_soundwave3_tag = {"soundwave3", KIND_TSound, NULL};
static component_tag control_soundwave7_tag = {"soundwave7", KIND_TSound, NULL};
static component_tag control_soundwave8_tag = {"soundwave8", KIND_TSound, NULL};
static component_tag control_soundwave9_tag = {"soundwave9", KIND_TSound, NULL};
static component_tag control_soundwave10_tag = {"soundwave10", KIND_TSound, NULL};
static component_tag control_soundwave14_1_tag = {"soundwave14", KIND_TSound, NULL};
static component_tag control_soundwave14_2_tag = {"soundwave14", KIND_TSound, NULL};
static component_tag control_soundwave21_tag = {"soundwave21", KIND_TSound, NULL};
static component_tag control_soundwave23_tag = {"soundwave23", KIND_TSound, NULL};
static component_tag control_soundwave24_tag = {"soundwave24", KIND_TSound, NULL};
static component_tag control_soundwave25_tag = {"soundwave25", KIND_TSound, NULL};
static component_tag control_soundwave26_tag = {"soundwave26", KIND_TSound, NULL};
static component_tag control_soundwave27_tag = {"soundwave27", KIND_TSound, NULL};
static component_tag control_soundwave28_tag = {"soundwave28", KIND_TSound, NULL};
static component_tag control_soundwave30_tag = {"soundwave30", KIND_TSound, NULL};
static component_tag control_soundwave35_1_tag = {"soundwave35", KIND_TSound, NULL};
static component_tag control_soundwave35_2_tag = {"soundwave35", KIND_TSound, NULL};
static component_tag control_soundwave36_1_tag = {"soundwave36", KIND_TSound, NULL};
static component_tag control_soundwave36_2_tag = {"soundwave36", KIND_TSound, NULL};
static component_tag control_soundwave38_tag = {"soundwave38", KIND_TSound, NULL};
static component_tag control_soundwave39_tag = {"soundwave39", KIND_TSound, NULL};
static component_tag control_soundwave40_tag = {"soundwave40", KIND_TSound, NULL};
static component_tag control_soundwave41_tag = {"soundwave41", KIND_TSound, NULL};
static component_tag control_soundwave44_tag = {"soundwave44", KIND_TSound, NULL};
static component_tag control_soundwave45_tag = {"soundwave45", KIND_TSound, NULL};
static component_tag control_soundwave46_tag = {"soundwave46", KIND_TSound, NULL};
static component_tag control_soundwave47_tag = {"soundwave47", KIND_TSound, NULL};
static component_tag control_soundwave48_tag = {"soundwave48", KIND_TSound, NULL};
static component_tag control_soundwave49D_tag = {"soundwave49D", KIND_TSound, NULL};
static component_tag control_soundwave50_1_tag = {"soundwave50", KIND_TSound, NULL};
static component_tag control_soundwave50_2_tag = {"soundwave50", KIND_TSound, NULL};
static component_tag control_soundwave52_tag = {"soundwave52", KIND_TSound, NULL};
static component_tag control_soundwave59_tag = {"soundwave59", KIND_TSound, NULL};
static component_tag control_target1_tag = {"a_targ1", KIND_TPopupTarget, NULL};
static component_tag control_target2_tag = {"a_targ2", KIND_TPopupTarget, NULL};
static component_tag control_target3_tag = {"a_targ3", KIND_TPopupTarget, NULL};
static component_tag control_target4_tag = {"a_targ4", KIND_TPopupTarget, NULL};
static component_tag control_target5_tag = {"a_targ5", KIND_TPopupTarget, NULL};
static component_tag control_target6_tag = {"a_targ6", KIND_TPopupTarget, NULL};
static component_tag control_target7_tag = {"a_targ7", KIND_TPopupTarget, NULL};
static component_tag control_target8_tag = {"a_targ8", KIND_TPopupTarget, NULL};
static component_tag control_target9_tag = {"a_targ9", KIND_TPopupTarget, NULL};
static component_tag control_target10_tag = {"a_targ10", KIND_TSoloTarget, NULL};
static component_tag control_target11_tag = {"a_targ11", KIND_TSoloTarget, NULL};
static component_tag control_target12_tag = {"a_targ12", KIND_TSoloTarget, NULL};
static component_tag control_target13_tag = {"a_targ13", KIND_TSoloTarget, NULL};
static component_tag control_target14_tag = {"a_targ14", KIND_TSoloTarget, NULL};
static component_tag control_target15_tag = {"a_targ15", KIND_TSoloTarget, NULL};
static component_tag control_target16_tag = {"a_targ16", KIND_TSoloTarget, NULL};
static component_tag control_target17_tag = {"a_targ17", KIND_TSoloTarget, NULL};
static component_tag control_target18_tag = {"a_targ18", KIND_TSoloTarget, NULL};
static component_tag control_target19_tag = {"a_targ19", KIND_TSoloTarget, NULL};
static component_tag control_target20_tag = {"a_targ20", KIND_TSoloTarget, NULL};
static component_tag control_target21_tag = {"a_targ21", KIND_TSoloTarget, NULL};
static component_tag control_target22_tag = {"a_targ22", KIND_TSoloTarget, NULL};
static component_tag control_trip1_tag = {"s_trip1", KIND_TTripwire, NULL};
static component_tag control_trip2_tag = {"s_trip2", KIND_TTripwire, NULL};
static component_tag control_trip3_tag = {"s_trip3", KIND_TTripwire, NULL};
static component_tag control_trip4_tag = {"s_trip4", KIND_TTripwire, NULL};
static component_tag control_trip5_tag = {"s_trip5", KIND_TTripwire, NULL};

/* Component shortcuts for easier access without indirection through tags */
#define attack_bump ((TComponentGroup *)control_attack_bump_tag.Component)
#define launch_bump ((TComponentGroup *)control_launch_bump_tag.Component)
#define block1 ((TBlocker *)control_block1_tag.Component)
#define bump1 ((TBumper *)control_bump1_tag.Component)
#define bump2 ((TBumper *)control_bump2_tag.Component)
#define bump3 ((TBumper *)control_bump3_tag.Component)
#define bump4 ((TBumper *)control_bump4_tag.Component)
#define bump5 ((TBumper *)control_bump5_tag.Component)
#define bump6 ((TBumper *)control_bump6_tag.Component)
#define bump7 ((TBumper *)control_bump7_tag.Component)
#define drain ((TDrain *)control_drain_tag.Component)
#define flag1 ((TFlagSpinner *)control_flag1_tag.Component)
#define flag2 ((TFlagSpinner *)control_flag2_tag.Component)
#define flip1 ((TFlipper *)control_flip1_tag.Component)
#define flip2 ((TFlipper *)control_flip2_tag.Component)
#define fuel_bargraph ((TLightBargraph *)control_fuel_bargraph_tag.Component)
#define gate1 ((TGate *)control_gate1_tag.Component)
#define gate2 ((TGate *)control_gate2_tag.Component)
#define info_text_box ((TTextBox *)control_info_text_box_tag.Component)
#define kicker1 ((TKickback *)control_kicker1_tag.Component)
#define kicker2 ((TKickback *)control_kicker2_tag.Component)
#define kickout1 ((TKickout *)control_kickout1_tag.Component)
#define kickout2 ((TKickout *)control_kickout2_tag.Component)
#define kickout3 ((TKickout *)control_kickout3_tag.Component)
#define lite1 ((TLight *)control_lite1_tag.Component)
#define lite2 ((TLight *)control_lite2_tag.Component)
#define lite3 ((TLight *)control_lite3_tag.Component)
#define lite4 ((TLight *)control_lite4_tag.Component)
#define lite5 ((TLight *)control_lite5_tag.Component)
#define lite6 ((TLight *)control_lite6_tag.Component)
#define lite7 ((TLight *)control_lite7_tag.Component)
#define lite8 ((TLight *)control_lite8_tag.Component)
#define lite9 ((TLight *)control_lite9_tag.Component)
#define lite10 ((TLight *)control_lite10_tag.Component)
#define lite11 ((TLight *)control_lite11_tag.Component)
#define lite12 ((TLight *)control_lite12_tag.Component)
#define lite13 ((TLight *)control_lite13_tag.Component)
#define lite16 ((TLight *)control_lite16_tag.Component)
#define lite17 ((TLight *)control_lite17_tag.Component)
#define lite18 ((TLight *)control_lite18_tag.Component)
#define lite19 ((TLight *)control_lite19_tag.Component)
#define lite20 ((TLight *)control_lite20_tag.Component)
#define lite21 ((TLight *)control_lite21_tag.Component)
#define lite22 ((TLight *)control_lite22_tag.Component)
#define lite23 ((TLight *)control_lite23_tag.Component)
#define lite24 ((TLight *)control_lite24_tag.Component)
#define lite25 ((TLight *)control_lite25_tag.Component)
#define lite26 ((TLight *)control_lite26_tag.Component)
#define lite27 ((TLight *)control_lite27_tag.Component)
#define lite28 ((TLight *)control_lite28_tag.Component)
#define lite29 ((TLight *)control_lite29_tag.Component)
#define lite30 ((TLight *)control_lite30_tag.Component)
#define lite38 ((TLight *)control_lite38_tag.Component)
#define lite39 ((TLight *)control_lite39_tag.Component)
#define lite40 ((TLight *)control_lite40_tag.Component)
#define lite54 ((TLight *)control_lite54_tag.Component)
#define lite55 ((TLight *)control_lite55_tag.Component)
#define lite56 ((TLight *)control_lite56_tag.Component)
#define lite58 ((TLight *)control_lite58_tag.Component)
#define lite59 ((TLight *)control_lite59_tag.Component)
#define lite60 ((TLight *)control_lite60_tag.Component)
#define lite61 ((TLight *)control_lite61_tag.Component)
#define lite62 ((TLight *)control_lite62_tag.Component)
#define lite67 ((TLight *)control_lite67_tag.Component)
#define lite68 ((TLight *)control_lite68_tag.Component)
#define lite69 ((TLight *)control_lite69_tag.Component)
#define lite70 ((TLight *)control_lite70_tag.Component)
#define lite71 ((TLight *)control_lite71_tag.Component)
#define lite72 ((TLight *)control_lite72_tag.Component)
#define lite77 ((TLight *)control_lite77_tag.Component)
#define lite84 ((TLight *)control_lite84_tag.Component)
#define lite85 ((TLight *)control_lite85_tag.Component)
#define lite101 ((TLight *)control_lite101_tag.Component)
#define lite102 ((TLight *)control_lite102_tag.Component)
#define lite103 ((TLight *)control_lite103_tag.Component)
#define lite104 ((TLight *)control_lite104_tag.Component)
#define lite105 ((TLight *)control_lite105_tag.Component)
#define lite106 ((TLight *)control_lite106_tag.Component)
#define lite107 ((TLight *)control_lite107_tag.Component)
#define lite108 ((TLight *)control_lite108_tag.Component)
#define lite109 ((TLight *)control_lite109_tag.Component)
#define lite110 ((TLight *)control_lite110_tag.Component)
#define lite130 ((TLight *)control_lite130_tag.Component)
#define lite131 ((TLight *)control_lite131_tag.Component)
#define lite132 ((TLight *)control_lite132_tag.Component)
#define lite133 ((TLight *)control_lite133_tag.Component)
#define lite169 ((TLight *)control_lite169_tag.Component)
#define lite170 ((TLight *)control_lite170_tag.Component)
#define lite171 ((TLight *)control_lite171_tag.Component)
#define lite195 ((TLight *)control_lite195_tag.Component)
#define lite196 ((TLight *)control_lite196_tag.Component)
#define lite198 ((TLight *)control_lite198_tag.Component)
#define lite199 ((TLight *)control_lite199_tag.Component)
#define lite200 ((TLight *)control_lite200_tag.Component)
#define lite300 ((TLight *)control_lite300_tag.Component)
#define lite301 ((TLight *)control_lite301_tag.Component)
#define lite302 ((TLight *)control_lite302_tag.Component)
#define lite303 ((TLight *)control_lite303_tag.Component)
#define lite304 ((TLight *)control_lite304_tag.Component)
#define lite305 ((TLight *)control_lite305_tag.Component)
#define lite306 ((TLight *)control_lite306_tag.Component)
#define lite307 ((TLight *)control_lite307_tag.Component)
#define lite308 ((TLight *)control_lite308_tag.Component)
#define lite309 ((TLight *)control_lite309_tag.Component)
#define lite310 ((TLight *)control_lite310_tag.Component)
#define lite311 ((TLight *)control_lite311_tag.Component)
#define lite312 ((TLight *)control_lite312_tag.Component)
#define lite313 ((TLight *)control_lite313_tag.Component)
#define lite314 ((TLight *)control_lite314_tag.Component)
#define lite315 ((TLight *)control_lite315_tag.Component)
#define lite316 ((TLight *)control_lite316_tag.Component)
#define lite317 ((TLight *)control_lite317_tag.Component)
#define lite318 ((TLight *)control_lite318_tag.Component)
#define lite319 ((TLight *)control_lite319_tag.Component)
#define lite320 ((TLight *)control_lite320_tag.Component)
#define lite321 ((TLight *)control_lite321_tag.Component)
#define lite322 ((TLight *)control_lite322_tag.Component)
#define literoll179 ((TLight *)control_literoll179_tag.Component)
#define literoll180 ((TLight *)control_literoll180_tag.Component)
#define literoll181 ((TLight *)control_literoll181_tag.Component)
#define literoll182 ((TLight *)control_literoll182_tag.Component)
#define literoll183 ((TLight *)control_literoll183_tag.Component)
#define literoll184 ((TLight *)control_literoll184_tag.Component)
#define middle_circle ((TLightGroup *)control_middle_circle_tag.Component)
#define lchute_tgt_lights ((TLightGroup *)control_lchute_tgt_lights_tag.Component)
#define l_trek_lights ((TLightGroup *)control_l_trek_lights_tag.Component)
#define goal_lights ((TLightGroup *)control_goal_lights_tag.Component)
#define hyper_lights ((TLightGroup *)control_hyper_lights_tag.Component)
#define bmpr_inc_lights ((TLightGroup *)control_bmpr_inc_lights_tag.Component)
#define bpr_solotgt_lights ((TLightGroup *)control_bpr_solotgt_lights_tag.Component)
#define bsink_arrow_lights ((TLightGroup *)control_bsink_arrow_lights_tag.Component)
#define bumber_target_lights ((TLightGroup *)control_bumber_tgt_lights_tag.Component)
#define outer_circle ((TLightGroup *)control_outer_circle_tag.Component)
#define r_trek_lights ((TLightGroup *)control_r_trek_lights_tag.Component)
#define ramp_bmpr_inc_lights ((TLightGroup *)control_ramp_bmpr_inc_lts_tag.Component)
#define ramp_tgt_lights ((TLightGroup *)control_ramp_tgt_lights_tag.Component)
#define skill_shot_lights ((TLightGroup *)control_skill_shot_lights_tag.Component)
#define top_circle_tgt_lights ((TLightGroup *)control_top_circle_tgt_lts_tag.Component)
#define top_target_lights ((TLightGroup *)control_top_target_lights_tag.Component)
#define worm_hole_lights ((TLightGroup *)control_worm_hole_lights_tag.Component)
#define mission_text_box ((TTextBox *)control_mission_text_box_tag.Component)
#define oneway1 ((TOneway *)control_oneway1_tag.Component)
#define oneway4 ((TOneway *)control_oneway4_tag.Component)
#define oneway10 ((TOneway *)control_oneway10_tag.Component)
#define plunger ((TPlunger *)control_plunger_tag.Component)
#define ramp_hole ((THole *)control_ramp_hole_tag.Component)
#define ramp ((TRamp *)control_ramp_tag.Component)
#define rebo1 ((TWall *)control_rebo1_tag.Component)
#define rebo2 ((TWall *)control_rebo2_tag.Component)
#define rebo3 ((TWall *)control_rebo3_tag.Component)
#define rebo4 ((TWall *)control_rebo4_tag.Component)
#define roll1 ((TRollover *)control_roll1_tag.Component)
#define roll2 ((TRollover *)control_roll2_tag.Component)
#define roll3 ((TRollover *)control_roll3_tag.Component)
#define roll4 ((TRollover *)control_roll4_tag.Component)
#define roll5 ((TRollover *)control_roll5_tag.Component)
#define roll6 ((TRollover *)control_roll6_tag.Component)
#define roll7 ((TRollover *)control_roll7_tag.Component)
#define roll8 ((TRollover *)control_roll8_tag.Component)
#define roll9 ((TLightRollover *)control_roll9_tag.Component)
#define roll110 ((TRollover *)control_roll110_tag.Component)
#define roll111 ((TRollover *)control_roll111_tag.Component)
#define roll112 ((TRollover *)control_roll112_tag.Component)
#define roll179 ((TRollover *)control_roll179_tag.Component)
#define roll180 ((TRollover *)control_roll180_tag.Component)
#define roll181 ((TRollover *)control_roll181_tag.Component)
#define roll182 ((TRollover *)control_roll182_tag.Component)
#define roll183 ((TRollover *)control_roll183_tag.Component)
#define roll184 ((TRollover *)control_roll184_tag.Component)
#define sink1 ((TSink *)control_sink1_tag.Component)
#define sink2 ((TSink *)control_sink2_tag.Component)
#define sink3 ((TSink *)control_sink3_tag.Component)
#define sink7 ((TSink *)control_sink7_tag.Component)
#define soundwave3 ((TSound *)control_soundwave3_tag.Component)
#define soundwave7 ((TSound *)control_soundwave7_tag.Component)
#define soundwave8 ((TSound *)control_soundwave8_tag.Component)
#define soundwave9 ((TSound *)control_soundwave9_tag.Component)
#define soundwave10 ((TSound *)control_soundwave10_tag.Component)
#define soundwave14_1 ((TSound *)control_soundwave14_1_tag.Component)
#define soundwave14_2 ((TSound *)control_soundwave14_2_tag.Component)
#define soundwave21 ((TSound *)control_soundwave21_tag.Component)
#define soundwave23 ((TSound *)control_soundwave23_tag.Component)
#define soundwave24 ((TSound *)control_soundwave24_tag.Component)
#define soundwave25 ((TSound *)control_soundwave25_tag.Component)
#define soundwave26 ((TSound *)control_soundwave26_tag.Component)
#define soundwave27 ((TSound *)control_soundwave27_tag.Component)
#define soundwave28 ((TSound *)control_soundwave28_tag.Component)
#define soundwave30 ((TSound *)control_soundwave30_tag.Component)
#define soundwave35_1 ((TSound *)control_soundwave35_1_tag.Component)
#define soundwave35_2 ((TSound *)control_soundwave35_2_tag.Component)
#define soundwave36_1 ((TSound *)control_soundwave36_1_tag.Component)
#define soundwave36_2 ((TSound *)control_soundwave36_2_tag.Component)
#define soundwave38 ((TSound *)control_soundwave38_tag.Component)
#define soundwave39 ((TSound *)control_soundwave39_tag.Component)
#define soundwave40 ((TSound *)control_soundwave40_tag.Component)
#define soundwave41 ((TSound *)control_soundwave41_tag.Component)
#define soundwave44 ((TSound *)control_soundwave44_tag.Component)
#define soundwave45 ((TSound *)control_soundwave45_tag.Component)
#define soundwave46 ((TSound *)control_soundwave46_tag.Component)
#define soundwave47 ((TSound *)control_soundwave47_tag.Component)
#define soundwave48 ((TSound *)control_soundwave48_tag.Component)
#define soundwave49D ((TSound *)control_soundwave49D_tag.Component)
#define soundwave50_1 ((TSound *)control_soundwave50_1_tag.Component)
#define soundwave50_2 ((TSound *)control_soundwave50_2_tag.Component)
#define soundwave52 ((TSound *)control_soundwave52_tag.Component)
#define soundwave59 ((TSound *)control_soundwave59_tag.Component)
#define target1 ((TPopupTarget *)control_target1_tag.Component)
#define target2 ((TPopupTarget *)control_target2_tag.Component)
#define target3 ((TPopupTarget *)control_target3_tag.Component)
#define target4 ((TPopupTarget *)control_target4_tag.Component)
#define target5 ((TPopupTarget *)control_target5_tag.Component)
#define target6 ((TPopupTarget *)control_target6_tag.Component)
#define target7 ((TPopupTarget *)control_target7_tag.Component)
#define target8 ((TPopupTarget *)control_target8_tag.Component)
#define target9 ((TPopupTarget *)control_target9_tag.Component)
#define target10 ((TSoloTarget *)control_target10_tag.Component)
#define target11 ((TSoloTarget *)control_target11_tag.Component)
#define target12 ((TSoloTarget *)control_target12_tag.Component)
#define target13 ((TSoloTarget *)control_target13_tag.Component)
#define target14 ((TSoloTarget *)control_target14_tag.Component)
#define target15 ((TSoloTarget *)control_target15_tag.Component)
#define target16 ((TSoloTarget *)control_target16_tag.Component)
#define target17 ((TSoloTarget *)control_target17_tag.Component)
#define target18 ((TSoloTarget *)control_target18_tag.Component)
#define target19 ((TSoloTarget *)control_target19_tag.Component)
#define target20 ((TSoloTarget *)control_target20_tag.Component)
#define target21 ((TSoloTarget *)control_target21_tag.Component)
#define target22 ((TSoloTarget *)control_target22_tag.Component)
#define trip1 ((TTripwire *)control_trip1_tag.Component)
#define trip2 ((TTripwire *)control_trip2_tag.Component)
#define trip3 ((TTripwire *)control_trip3_tag.Component)
#define trip4 ((TTripwire *)control_trip4_tag.Component)
#define trip5 ((TTripwire *)control_trip5_tag.Component)

static TPinballComponent *make_component_link(component_tag *tag);
static void table_add_extra_ball(float count);
static void table_set_bonus_hold(void);
static void table_set_bonus(void);
static void table_set_jackpot(void);
static void table_set_flag_lights(void);
static void table_set_multiball(float time);
static void table_bump_ball_sink_lock(void);
static void table_set_replay(float value);
static int CheckBallInControlBounds(const TBall *ball, const TCollisionComponent *cmp);
/* SpecialAddScore(int score, bool mission = false) */
static int SpecialAddScore(int score, int mission);
static int AddRankProgress(int rank);
static void AdvanceWormHoleDestination(int flag);
static void FlipperRebounderControl1(int code, TPinballComponent *caller);
static void FlipperRebounderControl2(int code, TPinballComponent *caller);
static void RebounderControl(int code, TPinballComponent *caller);
static void BumperControl(int code, TPinballComponent *caller);
static void LeftKickerControl(int code, TPinballComponent *caller);
static void RightKickerControl(int code, TPinballComponent *caller);
static void LeftKickerGateControl(int code, TPinballComponent *caller);
static void RightKickerGateControl(int code, TPinballComponent *caller);
static void DeplChuteToEscapeChuteControl(int code, TPinballComponent *caller);
static void DeplChuteToTableOneWayControl(int code, TPinballComponent *caller);
static void DrainBallBlockerControl(int code, TPinballComponent *caller);
static void LaunchRampControl(int code, TPinballComponent *caller);
static void LaunchRampHoleControl(int code, TPinballComponent *caller);
static void SpaceWarpRolloverControl(int code, TPinballComponent *caller);
static void ReentryLanesRolloverControl(int code, TPinballComponent *caller);
static void BumperGroupControl(int code, TPinballComponent *caller);
static void LaunchLanesRolloverControl(int code, TPinballComponent *caller);
static void OutLaneRolloverControl(int code, TPinballComponent *caller);
static void ExtraBallLightControl(int code, TPinballComponent *caller);
static void ReturnLaneRolloverControl(int code, TPinballComponent *caller);
static void BonusLaneRolloverControl(int code, TPinballComponent *caller);
static void FuelRollover1Control(int code, TPinballComponent *caller);
static void FuelRollover2Control(int code, TPinballComponent *caller);
static void FuelRollover3Control(int code, TPinballComponent *caller);
static void FuelRollover4Control(int code, TPinballComponent *caller);
static void FuelRollover5Control(int code, TPinballComponent *caller);
static void FuelRollover6Control(int code, TPinballComponent *caller);
static void HyperspaceLightGroupControl(int code, TPinballComponent *caller);
static void WormHoleControl(int code, TPinballComponent *caller);
static void LeftFlipperControl(int code, TPinballComponent *caller);
static void RightFlipperControl(int code, TPinballComponent *caller);
static void JackpotLightControl(int code, TPinballComponent *caller);
static void BonusLightControl(int code, TPinballComponent *caller);
static void BoosterTargetControl(int code, TPinballComponent *caller);
static void MedalLightGroupControl(int code, TPinballComponent *caller);
static void MultiplierLightGroupControl(int code, TPinballComponent *caller);
static void FuelSpotTargetControl(int code, TPinballComponent *caller);
static void MissionSpotTargetControl(int code, TPinballComponent *caller);
static void LeftHazardSpotTargetControl(int code, TPinballComponent *caller);
static void RightHazardSpotTargetControl(int code, TPinballComponent *caller);
static void WormHoleDestinationControl(int code, TPinballComponent *caller);
static void BlackHoleKickoutControl(int code, TPinballComponent *caller);
static void FlagControl(int code, TPinballComponent *caller);
static void GravityWellKickoutControl(int code, TPinballComponent *caller);
static void SkillShotGate1Control(int code, TPinballComponent *caller);
static void SkillShotGate2Control(int code, TPinballComponent *caller);
static void SkillShotGate3Control(int code, TPinballComponent *caller);
static void SkillShotGate4Control(int code, TPinballComponent *caller);
static void SkillShotGate5Control(int code, TPinballComponent *caller);
static void SkillShotGate6Control(int code, TPinballComponent *caller);
static void ShootAgainLightControl(int code, TPinballComponent *caller);
static void EscapeChuteSinkControl(int code, TPinballComponent *caller);
static void MissionControl(int code, TPinballComponent *caller);
static void HyperspaceKickOutControl(int code, TPinballComponent *caller);
static void PlungerControl(int code, TPinballComponent *caller);
static void MedalTargetControl(int code, TPinballComponent *caller);
static void MultiplierTargetControl(int code, TPinballComponent *caller);
static void BallDrainControl(int code, TPinballComponent *caller);
static void AlienMenaceController(int code, TPinballComponent *caller);
static void AlienMenacePartTwoController(int code, TPinballComponent *caller);
static void BlackHoleThreatController(int code, TPinballComponent *caller);
static void BugHuntController(int code, TPinballComponent *caller);
static void CosmicPlagueController(int code, TPinballComponent *caller);
static void CosmicPlaguePartTwoController(int code, TPinballComponent *caller);
static void DoomsdayMachineController(int code, TPinballComponent *caller);
static void GameoverController(int code, TPinballComponent *caller);
static void LaunchTrainingController(int code, TPinballComponent *caller);
static void MaelstromController(int code, TPinballComponent *caller);
static void MaelstromPartEightController(int code, TPinballComponent *caller);
static void MaelstromPartFiveController(int code, TPinballComponent *caller);
static void MaelstromPartFourController(int code, TPinballComponent *caller);
static void MaelstromPartSevenController(int code, TPinballComponent *caller);
static void MaelstromPartSixController(int code, TPinballComponent *caller);
static void MaelstromPartThreeController(int code, TPinballComponent *caller);
static void MaelstromPartTwoController(int code, TPinballComponent *caller);
static void PracticeMissionController(int code, TPinballComponent *caller);
static void ReconnaissanceController(int code, TPinballComponent *caller);
static void ReentryTrainingController(int code, TPinballComponent *caller);
static void RescueMissionController(int code, TPinballComponent *caller);
static void SatelliteController(int code, TPinballComponent *caller);
static void ScienceMissionController(int code, TPinballComponent *caller);
static void SecretMissionGreenController(int code, TPinballComponent *caller);
static void SecretMissionRedController(int code, TPinballComponent *caller);
static void SecretMissionYellowController(int code, TPinballComponent *caller);
static void SelectMissionController(int code, TPinballComponent *caller);
static void SpaceRadiationController(int code, TPinballComponent *caller);
static void StrayCometController(int code, TPinballComponent *caller);
static void TimeWarpController(int code, TPinballComponent *caller);
static void TimeWarpPartTwoController(int code, TPinballComponent *caller);
static void UnselectMissionController(int code, TPinballComponent *caller);
static void WaitingDeploymentController(int code, TPinballComponent *caller);

TPinballTable *control_TableG;
component_info control_score_components[88] =
{
	{&control_bump1_tag, {BumperControl, 4, control_bump_scores1}},
	{&control_bump2_tag, {BumperControl, 4, control_bump_scores1}},
	{&control_bump3_tag, {BumperControl, 4, control_bump_scores1}},
	{&control_bump4_tag, {BumperControl, 4, control_bump_scores1}},
	{&control_roll3_tag, {ReentryLanesRolloverControl, 1, control_roll_scores1}},
	{&control_roll2_tag, {ReentryLanesRolloverControl, 1, control_roll_scores1}},
	{&control_roll1_tag, {ReentryLanesRolloverControl, 1, control_roll_scores1}},
	{&control_attack_bump_tag, {BumperGroupControl, 0, NULL}},
	{&control_bump5_tag, {BumperControl, 4, control_bump_scores2}},
	{&control_bump6_tag, {BumperControl, 4, control_bump_scores2}},
	{&control_bump7_tag, {BumperControl, 4, control_bump_scores2}},
	{&control_roll112_tag, {LaunchLanesRolloverControl, 1, control_roll_scores2}},
	{&control_roll111_tag, {LaunchLanesRolloverControl, 1, control_roll_scores2}},
	{&control_roll110_tag, {LaunchLanesRolloverControl, 1, control_roll_scores2}},
	{&control_launch_bump_tag, {BumperGroupControl, 0, NULL}},
	{&control_rebo1_tag, {FlipperRebounderControl1, 1, control_rebo_score1}},
	{&control_rebo2_tag, {FlipperRebounderControl2, 1, control_rebo_score1}},
	{&control_rebo3_tag, {RebounderControl, 1, control_rebo_score1}},
	{&control_rebo4_tag, {RebounderControl, 1, control_rebo_score1}},
	{&control_kicker1_tag, {LeftKickerControl, 0, NULL}},
	{&control_kicker2_tag, {RightKickerControl, 0, NULL}},
	{&control_gate1_tag, {LeftKickerGateControl, 0, NULL}},
	{&control_gate2_tag, {RightKickerGateControl, 0, NULL}},
	{&control_oneway4_tag, {DeplChuteToEscapeChuteControl, 6, control_oneway4_score1}},
	{&control_oneway10_tag, {DeplChuteToTableOneWayControl, 0, NULL}},
	{&control_block1_tag, {DrainBallBlockerControl, 0, NULL}},
	{&control_ramp_tag, {LaunchRampControl, 1, control_ramp_score1}},
	{&control_ramp_hole_tag, {LaunchRampHoleControl, 0, NULL}},
	{&control_roll4_tag, {OutLaneRolloverControl, 1, control_roll_score1}},
	{&control_roll8_tag, {OutLaneRolloverControl, 1, control_roll_score1}},
	{&control_lite17_tag, {ExtraBallLightControl, 0, NULL}},
	{&control_roll6_tag, {ReturnLaneRolloverControl, 2, control_roll_score2}},
	{&control_roll7_tag, {ReturnLaneRolloverControl, 2, control_roll_score2}},
	{&control_roll5_tag, {BonusLaneRolloverControl, 1, control_roll_score3}},
	{&control_roll179_tag, {FuelRollover1Control, 1, control_roll_score4}},
	{&control_roll180_tag, {FuelRollover2Control, 1, control_roll_score4}},
	{&control_roll181_tag, {FuelRollover3Control, 1, control_roll_score4}},
	{&control_roll182_tag, {FuelRollover4Control, 1, control_roll_score4}},
	{&control_roll183_tag, {FuelRollover5Control, 1, control_roll_score4}},
	{&control_roll184_tag, {FuelRollover6Control, 1, control_roll_score4}},
	{&control_flag1_tag, {FlagControl, 2, control_flag_score1}},
	{&control_kickout2_tag, {HyperspaceKickOutControl, 5, control_kickout_score1}},
	{&control_hyper_lights_tag, {HyperspaceLightGroupControl, 0, NULL}},
	{&control_flag2_tag, {FlagControl, 2, control_flag_score1}},
	{&control_sink1_tag, {WormHoleControl, 3, control_sink_score1}},
	{&control_sink2_tag, {WormHoleControl, 3, control_sink_score1}},
	{&control_sink3_tag, {WormHoleControl, 3, control_sink_score1}},
	{&control_flip1_tag, {LeftFlipperControl, 0, NULL}},
	{&control_flip2_tag, {RightFlipperControl, 0, NULL}},
	{&control_plunger_tag, {PlungerControl, 0, NULL}},
	{&control_target1_tag, {BoosterTargetControl, 2, control_target_score1}},
	{&control_target2_tag, {BoosterTargetControl, 2, control_target_score1}},
	{&control_target3_tag, {BoosterTargetControl, 2, control_target_score1}},
	{&control_lite60_tag, {JackpotLightControl, 0, NULL}},
	{&control_lite59_tag, {BonusLightControl, 0, NULL}},
	{&control_target6_tag, {MedalTargetControl, 3, control_target_score2}},
	{&control_target5_tag, {MedalTargetControl, 3, control_target_score2}},
	{&control_target4_tag, {MedalTargetControl, 3, control_target_score2}},
	{&control_bumber_tgt_lights_tag, {MedalLightGroupControl, 0, NULL}},
	{&control_target9_tag, {MultiplierTargetControl, 2, control_target_score3}},
	{&control_target8_tag, {MultiplierTargetControl, 2, control_target_score3}},
	{&control_target7_tag, {MultiplierTargetControl, 2, control_target_score3}},
	{&control_top_target_lights_tag, {MultiplierLightGroupControl, 0, NULL}},
	{&control_target10_tag, {FuelSpotTargetControl, 1, control_target_score4}},
	{&control_target11_tag, {FuelSpotTargetControl, 1, control_target_score4}},
	{&control_target12_tag, {FuelSpotTargetControl, 1, control_target_score4}},
	{&control_target13_tag, {MissionSpotTargetControl, 1, control_target_score5}},
	{&control_target14_tag, {MissionSpotTargetControl, 1, control_target_score5}},
	{&control_target15_tag, {MissionSpotTargetControl, 1, control_target_score5}},
	{&control_target16_tag, {LeftHazardSpotTargetControl, 1, control_target_score6}},
	{&control_target17_tag, {LeftHazardSpotTargetControl, 1, control_target_score6}},
	{&control_target18_tag, {LeftHazardSpotTargetControl, 1, control_target_score6}},
	{&control_target19_tag, {RightHazardSpotTargetControl, 1, control_target_score6}},
	{&control_target20_tag, {RightHazardSpotTargetControl, 1, control_target_score6}},
	{&control_target21_tag, {RightHazardSpotTargetControl, 1, control_target_score6}},
	{&control_target22_tag, {WormHoleDestinationControl, 1, control_target_score7}},
	{&control_roll9_tag, {SpaceWarpRolloverControl, 1, control_roll_score5}},
	{&control_kickout3_tag, {BlackHoleKickoutControl, 1, control_kickout_score2}},
	{&control_kickout1_tag, {GravityWellKickoutControl, 1, control_kickout_score3}},
	{&control_drain_tag, {BallDrainControl, 0, NULL}},
	{&control_oneway1_tag, {SkillShotGate1Control, 0, NULL}},
	{&control_trip1_tag, {SkillShotGate2Control, 0, NULL}},
	{&control_trip2_tag, {SkillShotGate3Control, 0, NULL}},
	{&control_trip3_tag, {SkillShotGate4Control, 0, NULL}},
	{&control_trip4_tag, {SkillShotGate5Control, 0, NULL}},
	{&control_trip5_tag, {SkillShotGate6Control, 0, NULL}},
	{&control_lite200_tag, {ShootAgainLightControl, 0, NULL}},
	{&control_sink7_tag, {EscapeChuteSinkControl, 0, NULL}},
};


component_tag *control_simple_components[145] =
{
	&control_lite8_tag,
	&control_lite9_tag,
	&control_lite10_tag,
	&control_bmpr_inc_lights_tag,
	&control_lite171_tag,
	&control_lite170_tag,
	&control_lite169_tag,
	&control_ramp_bmpr_inc_lts_tag,
	&control_lite30_tag,
	&control_lite29_tag,
	&control_lite1_tag,
	&control_lite54_tag,
	&control_lite55_tag,
	&control_lite56_tag,
	&control_lite18_tag,
	&control_lite27_tag,
	&control_lite28_tag,
	&control_lite16_tag,
	&control_lite21_tag,
	&control_lite22_tag,
	&control_lite23_tag,
	&control_lite24_tag,
	&control_lite25_tag,
	&control_lite26_tag,
	&control_lite130_tag,
	&control_lite5_tag,
	&control_lite6_tag,
	&control_lite7_tag,
	&control_worm_hole_lights_tag,
	&control_lite4_tag,
	&control_lite2_tag,
	&control_lite3_tag,
	&control_bsink_arrow_lights_tag,
	&control_l_trek_lights_tag,
	&control_r_trek_lights_tag,
	&control_literoll179_tag,
	&control_literoll180_tag,
	&control_literoll181_tag,
	&control_literoll182_tag,
	&control_literoll183_tag,
	&control_literoll184_tag,
	&control_fuel_bargraph_tag,
	&control_lite20_tag,
	&control_lite19_tag,
	&control_lite61_tag,
	&control_lite58_tag,
	&control_lite11_tag,
	&control_lite12_tag,
	&control_lite13_tag,
	&control_lite70_tag,
	&control_lite71_tag,
	&control_lite72_tag,
	&control_top_circle_tgt_lts_tag,
	&control_lite101_tag,
	&control_lite102_tag,
	&control_lite103_tag,
	&control_ramp_tgt_lights_tag,
	&control_lite104_tag,
	&control_lite105_tag,
	&control_lite106_tag,
	&control_lite107_tag,
	&control_lite108_tag,
	&control_lite109_tag,
	&control_lchute_tgt_lights_tag,
	&control_bpr_solotgt_lights_tag,
	&control_lite110_tag,
	&control_lite62_tag,
	&control_lite67_tag,
	&control_lite68_tag,
	&control_lite69_tag,
	&control_lite131_tag,
	&control_lite132_tag,
	&control_lite133_tag,
	&control_skill_shot_lights_tag,
	&control_lite77_tag,
	&control_lite198_tag,
	&control_middle_circle_tag,
	&control_outer_circle_tag,
	&control_soundwave9_tag,
	&control_soundwave10_tag,
	&control_soundwave21_tag,
	&control_soundwave23_tag,
	&control_soundwave24_tag,
	&control_soundwave30_tag,
	&control_soundwave28_tag,
	&control_soundwave50_1_tag,
	&control_soundwave8_tag,
	&control_soundwave40_tag,
	&control_soundwave41_tag,
	&control_soundwave36_1_tag,
	&control_soundwave50_2_tag,
	&control_soundwave35_1_tag,
	&control_soundwave36_2_tag,
	&control_soundwave35_2_tag,
	&control_soundwave38_tag,
	&control_soundwave39_tag,
	&control_soundwave44_tag,
	&control_soundwave45_tag,
	&control_soundwave46_tag,
	&control_soundwave47_tag,
	&control_soundwave48_tag,
	&control_soundwave52_tag,
	&control_soundwave14_1_tag,
	&control_soundwave59_tag,
	&control_lite199_tag,
	&control_lite196_tag,
	&control_lite195_tag,
	&control_info_text_box_tag,
	&control_mission_text_box_tag,
	&control_soundwave27_tag,
	&control_lite84_tag,
	&control_lite85_tag,
	&control_soundwave14_2_tag,
	&control_soundwave3_tag,
	&control_soundwave26_tag,
	&control_soundwave49D_tag,
	&control_lite300_tag,
	&control_lite301_tag,
	&control_lite302_tag,
	&control_lite303_tag,
	&control_lite304_tag,
	&control_lite305_tag,
	&control_lite306_tag,
	&control_lite307_tag,
	&control_lite308_tag,
	&control_lite309_tag,
	&control_lite310_tag,
	&control_lite311_tag,
	&control_lite312_tag,
	&control_lite313_tag,
	&control_lite314_tag,
	&control_lite315_tag,
	&control_lite316_tag,
	&control_lite317_tag,
	&control_lite318_tag,
	&control_lite319_tag,
	&control_lite320_tag,
	&control_lite321_tag,
	&control_lite322_tag,
	&control_goal_lights_tag,
	&control_soundwave25_tag,
	&control_soundwave7_tag,
	&control_lite38_tag,
	&control_lite39_tag,
	&control_lite40_tag,
};

int control_waiting_deployment_flag;
int control_table_unlimited_balls = 0, control_easyMode = 0;
static int extraball_light_flag;
int control_RankRcArray[9] =
{
	Msg_STRING185,
	Msg_STRING186,
	Msg_STRING187,
	Msg_STRING188,
	Msg_STRING189,
	Msg_STRING190,
	Msg_STRING191,
	Msg_STRING192,
	Msg_STRING193
};
int control_MissionRcArray[17] =
{
	Msg_STRING161,
	Msg_STRING162,
	Msg_STRING163,
	Msg_STRING164,
	Msg_STRING165,
	Msg_STRING166,
	Msg_STRING167,
	Msg_STRING168,
	Msg_STRING169,
	Msg_STRING170,
	Msg_STRING171,
	Msg_STRING172,
	Msg_STRING173,
	Msg_STRING174,
	Msg_STRING175,
	Msg_STRING176,
	Msg_STRING177
};
int control_mission_select_scores[17] =
{
	10000,
	10000,
	10000,
	10000,
	20000,
	20000,
	20000,
	20000,
	20000,
	20000,
	20000,
	20000,
	20000,
	30000,
	30000,
	30000,
	30000
};

component_tag *control_WormholeSinkArray[3] =
{
	&control_sink1_tag, &control_sink2_tag, &control_sink3_tag
};

component_tag *control_WormholeLightArray1[3] =
{
	&control_lite5_tag, &control_lite6_tag, &control_lite7_tag
};

component_tag *control_WormholeLightArray2[3] =
{
	&control_lite4_tag, &control_lite2_tag, &control_lite3_tag
};


void control_make_links(TPinballTable *table)
{
	int i;

	control_TableG = table;

	for (i = 0; i < 88; i++)
	{
		component_info *score_component = &control_score_components[i];
		TPinballComponent *linkedComp = make_component_link(score_component->Tag);
		if (linkedComp)
		{
			linkedComp->Control = &score_component->Control;
		}
	}

	for (i = 0; i < 145; i++)
		make_component_link(control_simple_components[i]);
}

/* SetComponent(comp): the dynamic_cast<T*> of component_tag<T>. */
static void tag_SetComponent(component_tag *tag, TPinballComponent *comp)
{
	tag->Component = comp != NULL && kind_derives(comp->vt->kind, tag->Kind) ? comp : NULL;
	if (comp)
		assert(tag->Component); /* "Wrong component type" */
}

void control_ClearLinks(void)
{
	int i;

	control_TableG = NULL;
	for (i = 0; i < 88; i++)
		tag_SetComponent(control_score_components[i].Tag, NULL);
	for (i = 0; i < 145; i++)
		tag_SetComponent(control_simple_components[i], NULL);
}

static TPinballComponent *make_component_link(component_tag *tag)
{
	int i;

	if (tag->Component)
		return tag->Component;

	for (i = 0; i < control_TableG->ComponentList.count; i++)
	{
		TPinballComponent *component = (TPinballComponent *)control_TableG->ComponentList.items[i];
		if (component->GroupName)
		{
			if (!strcmp(component->GroupName, tag->Name))
			{
				tag_SetComponent(tag, component);
				return component;
			}
		}
	}

	return NULL;
}

void control_handler(int code, TPinballComponent *cmp)
{
	component_control *control = cmp->Control;

	if (control)
	{
		control->ControlFunc(code, cmp);
	}
	MissionControl(code, cmp);
}

void control_pbctrl_bdoor_controller(char key)
{
	/* Buffer large enough for longest cheat + null */
	static char cheatBuffer[11 + 1];
	static const char *bufferEnd = &cheatBuffer[11];
	static const char *quotes[8] =
	{
		"Hey, is that a screen saver?",
		"I guess it has been a good week",
		"She may already be a glue bottle",
		"If you don't come in Saturday,\n...\n",
		"don't even bother coming in Sunday.",
		"Tomorrow already sucks",
		"I knew it worked too good to be right.",
		"World's most expensive flippers"
	};
	static const char *credits[35] =
	{
		"Full Tilt! was created by Cinematronics",
		"for Maxis.",
		"Cinematronics Team:",
		"Programming\nMichael Sandige\nJohn Taylor",
		"Art\nJohn Frantz Jr.\nRyan Medeiros",
		"Design\nKevin Gliner",
		"Sound Effects\nMatt Ridgeway",
		"Donald S. Griffin",
		"Design Consultant\nMark Sprenger",
		"Music\nMatt Ridgeway",
		"Producer\nKevin Gliner",
		"Voices\nMike McGeary\nWilliam Rice",
		"Grand Poobah\nDavid Stafford",
		"Special Thanks\nPaula Sandige\nAlex St. John",
		"Brad Silverberg\nJeff Camp",
		"Danny Thorpe\nGreg Hospelhorn",
		"Maxis Team:",
		"Producer\nJohn Csicsery",
		"Product Manager\nLarry Lee",
		"Lead Tester\nMichael Gilmartin",
		"QA Manager\nAlan Barton",
		"Additional Testing\nJoe Longworth\nScott Shicoff",
		"Owen Nelson\nJohn \"Jussi\" Ylinen",
		"John Landes\nMarc Meyer",
		"Cathy Castro\nKeith Meyer",
		"Additional Art\nOcean Quigley",
		"Rick Macaraeg\nCharlie Aquilina",
		"Art Director\nSharon Barr",
		"Install Program\nKevin O'Hare",
		"Intro Music",
		"Brian Conrad",
		"John Csicsery",
		"Special Thanks\nSam Poole\nJoe Scirica",
		"Jeff Braun\nBob Derber\nAshley Csicsery",
		"Tom Forge\nWill \"Burr\" Wright",
	};

	/* Original allowed to enter cheats only before the first launch. */
	memmove(&cheatBuffer[0], &cheatBuffer[1], 10);
	cheatBuffer[10] = key;

	if (strcmp(bufferEnd - 11, "hidden test") == 0 ||
		strcmp(bufferEnd - 11, "hidden\ttest") == 0)
	{
		pb_cheat_mode ^= 1;
	}
	else if (strcmp(bufferEnd - 4, "gmax") == 0)
	{
		GravityWellKickoutControl(MC_ControlEnableMultiplier, NULL);
	}
	else if (strcmp(bufferEnd - 4, "1max") == 0)
	{
		table_add_extra_ball(2.0);
	}
	else if (strcmp(bufferEnd - 4, "bmax") == 0)
	{
		control_table_unlimited_balls ^= 1;
	}
	else if (strcmp(bufferEnd - 4, "rmax") == 0)
	{
		control_cheat_bump_rank();
	}
	else if (pb_FullTiltMode && strcmp(bufferEnd - 5, "quote") == 0)
	{
		/* Developer easter egg type 'cheat' from Full Tilt */
		float time = 0;
		int i;
		for (i = 0; i < 8; i++)
			TTextBox_Display(mission_text_box, quotes[i], time += 3, 1);
		return;
	}
	else if (pb_FullTiltMode && strcmp(bufferEnd - 7, "credits") == 0)
	{
		/* Full Tilt in-game credits, shown when idle for 60sec */
		float time = 0;
		int i;
		for (i = 0; i < 35; i++)
			TTextBox_Display(mission_text_box, credits[i], time += 2, 1);
		pb_CreditsActive = 1;
		return;
	}
	else if (strcmp(bufferEnd - 9, "easy mode") == 0)
	{
		control_easyMode ^= 1;
		if (control_easyMode) 
		{
			DrainBallBlockerControl(MC_TBlockerEnable, (TPinballComponent *)block1);
			COMP_MESSAGE(gate1, MC_TGateDisable, 0.0);
			COMP_MESSAGE(gate2, MC_TGateDisable, 0.0);
		}
		else
			DrainBallBlockerControl(MC_ControlTimerExpired, (TPinballComponent *)block1);
	}
	else
	{
		return;
	}

	control_TableG->CheatsUsed = 1;
}

static void table_add_extra_ball(float count)
{
	++control_TableG->ExtraBalls;
	TSound_Play(soundwave28, NULL, "table_add_extra_ball");
	TTextBox_Display(info_text_box, pb_get_rc_string(Msg_STRING110), count, 0);
}

static void table_set_bonus_hold(void)
{
	COMP_MESSAGE(lite58, MC_TLightResetAndTurnOn, 0.0);
	TTextBox_Display(info_text_box, pb_get_rc_string(Msg_STRING153), 2.0, 0);
}

static void table_set_bonus(void)
{
	control_TableG->BonusScoreFlag = 1;
	COMP_MESSAGE(lite59, MC_TLightTurnOnTimed, 60.0);
	TTextBox_Display(info_text_box, pb_get_rc_string(Msg_STRING105), 2.0, 0);
}

static void table_set_jackpot(void)
{
	control_TableG->JackpotScoreFlag = 1;
	COMP_MESSAGE(lite60, MC_TLightTurnOnTimed, 60.0);
	TTextBox_Display(info_text_box, pb_get_rc_string(Msg_STRING116), 2.0, 0);
}

static void table_set_flag_lights(void)
{
	COMP_MESSAGE(lite20, MC_TLightTurnOnTimed, 60.0);
	COMP_MESSAGE(lite19, MC_TLightTurnOnTimed, 60.0);
	COMP_MESSAGE(lite61, MC_TLightTurnOnTimed, 60.0);
	TTextBox_Display(info_text_box, pb_get_rc_string(Msg_STRING152), 2.0, 0);
}

static void table_set_multiball(float time)
{
	if (control_TableG->MultiballCount <= 1)
	{
		control_TableG->MultiballCount += 3;
		COMP_MESSAGE(sink1, MC_TSinkResetTimer, time);
		COMP_MESSAGE(sink2, MC_TSinkResetTimer, time);
		COMP_MESSAGE(sink3, MC_TSinkResetTimer, time);
		COMP_MESSAGE(lite38, MC_TLightFlasherStartTimed, -1.0f);
		COMP_MESSAGE(lite39, MC_TLightFlasherStartTimed, -1.0f);
		COMP_MESSAGE(lite40, MC_TLightFlasherStartTimed, -1.0f);
		TTextBox_Display(info_text_box, pb_get_rc_string(Msg_STRING117), 2.0, 0);
		midi_play_track(MidiTracks_Track3, 1);
	}
}

static void table_bump_ball_sink_lock(void)
{
	if (control_TableG->MultiballCount <= 1)
	{
		control_TableG->MultiballCount--;
		if (control_TableG->BallLockedCounter == 2)
		{
			TSound_Play(soundwave41, NULL, "table_bump_ball_sink_lock_set_multiball");
			table_set_multiball(2.0);
			control_TableG->BallLockedCounter = 0;
		}
		else
		{
			control_TableG->BallLockedCounter = control_TableG->BallLockedCounter + 1;
			TSound_Play(soundwave44, NULL, "table_bump_ball_sink_lock");
			TTextBox_Display(info_text_box, pb_get_rc_string(Msg_STRING102), 2.0, 0);
			COMP_MESSAGE(control_TableG->Plunger, MC_PlungerRelaunchBall, 2.0f);
		}
	}
}

static void table_set_replay(float value)
{
	COMP_MESSAGE(lite199, MC_TLightResetAndTurnOn, 0.0);
	TTextBox_Display(info_text_box, pb_get_rc_string(Msg_STRING101), value, 0);
}

void control_cheat_bump_rank(void)
{
	char Buffer[64];
	int rank;

	memset(Buffer, 0, sizeof Buffer);
	rank = COMP_MESSAGE(middle_circle, MC_TLightGroupGetOnCount, 0.0);
	if (rank < 9)
	{
		const char *rankText;
		COMP_MESSAGE(middle_circle, MC_TLightGroupResetAndTurnOn, 2.0f);
		rankText = pb_get_rc_string(control_RankRcArray[rank]);
		ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING184), rankText);
		TTextBox_Display(mission_text_box, Buffer, 8.0, 0);
		TSound_Play(soundwave10, NULL, "cheat_bump_rank");
	}
}

void control_UnstuckBall(TBall *ball, int dt)
{
	(void)dt;
	if (!CheckBallInControlBounds(ball, (const TCollisionComponent *)flip1) &&
		!CheckBallInControlBounds(ball, (const TCollisionComponent *)flip2) &&
		!CheckBallInControlBounds(ball, (const TCollisionComponent *)plunger))
	{
		if (ball->StuckCounter <= 20)
		{
			vector3 throwDir;
			throwDir.X = 0.0f;
			throwDir.Y = -1.0f;
			throwDir.Z = 0.0f;
			TBall_throw_ball(ball, &throwDir, 90.0f, 1.0f, 0.0f);
		}
		else
		{
			TBall_Disable(ball);
			control_TableG->MultiballCount--;
			COMP_MESSAGE(plunger, MC_PlungerRelaunchBall, 0);
		}
	}
}

static int CheckBallInControlBounds(const TBall *ball, const TCollisionComponent *cmp)
{
	float offset = control_TableG->CollisionCompOffset / 2.0f;
	return ball->ActiveFlag &&
		ball->Position.X >= cmp->AABB.XMin - offset &&
		ball->Position.X <= cmp->AABB.XMax + offset &&
		ball->Position.Y >= cmp->AABB.YMin - offset &&
		ball->Position.Y <= cmp->AABB.YMax + offset;
}

static int SpecialAddScore(int score, int mission)
{
	int bonus;
	int jackpot;
	int scoreMult;
	int addedScore;

	/* FT: mission completion applies current jackpot */
	if (mission && pb_FullTiltMode)
		score += control_TableG->JackpotScore;

	bonus = control_TableG->BonusScoreFlag;
	jackpot = control_TableG->JackpotScoreFlag;
	scoreMult = control_TableG->ScoreMultiplier;

	control_TableG->BonusScoreFlag = 0;
	control_TableG->JackpotScoreFlag = 0;
	control_TableG->ScoreMultiplier = 0;
	addedScore = TPinballTable_AddScore(control_TableG, score);
	control_TableG->BonusScoreFlag = bonus;
	control_TableG->JackpotScoreFlag = jackpot;
	control_TableG->ScoreMultiplier = scoreMult;

	/* FT: each mission starts with jackpot set to 5e5 */
	if (mission && pb_FullTiltMode)
		control_TableG->JackpotScore = 500000;

	return addedScore;
}

static int AddRankProgress(int rank)
{
	char Buffer[64];
	int result = 0;
	int index;
	int activeCount;
	int totalCount;

	COMP_MESSAGE(lite16, MC_TLightResetAndTurnOn, 0.0);
	for (index = rank; index; --index)
	{
		COMP_MESSAGE(outer_circle, MC_TLightGroupResetAndTurnOn, 2.0);
	}

	activeCount = COMP_MESSAGE(outer_circle, MC_TLightGroupGetOnCount, 0.0);
	totalCount = COMP_MESSAGE(outer_circle, MC_TLightGroupGetLightCount, 0.0);
	if (activeCount == totalCount)
	{
		int midActiveCount;
		result = 1;
		COMP_MESSAGE(outer_circle, MC_TLightFlashTimedThenStayOff, 5.0);
		COMP_MESSAGE(middle_circle, MC_TLightGroupReset, 0.0);
		midActiveCount = COMP_MESSAGE(middle_circle, MC_TLightGroupGetOnCount, 0.0);
		if (midActiveCount < 9)
		{
			const char *rankText;
			COMP_MESSAGE(middle_circle, MC_TLightGroupResetAndTurnOn, 5.0);
			rankText = pb_get_rc_string(control_RankRcArray[midActiveCount]);
			ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING184), rankText);
			TTextBox_Display(mission_text_box, Buffer, 8.0, 0);
			TSound_Play(soundwave10, NULL, "AddRankProgress");
		}
	}
	else if (activeCount >= 3 * totalCount / 4)
	{
		COMP_MESSAGE(middle_circle, MC_TLightGroupAnimationForward, -1.0);
	}
	return result;
}

static void AdvanceWormHoleDestination(int flag)
{
	int lite198Msg = lite198->MessageField;
	if (lite198Msg != 16 && lite198Msg != 22 && lite198Msg != 23)
	{
		int lite4Msg = lite4->MessageField;
		if (flag || lite4Msg)
		{
			int val1 = lite4Msg + 1;
			int val2 = val1;
			if (val1 == 4)
			{
				val1 = 1;
				val2 = 1;
			}
			COMP_MESSAGE(bsink_arrow_lights, MC_TLightSetMessageField, ((float)(val2)));
			COMP_MESSAGE(bsink_arrow_lights, MC_TLightSetOnStateBmpIndex, ((float)(3 - val1)));
			if (!TLight_light_on(lite4))
			{
				COMP_MESSAGE(worm_hole_lights, MC_TLightResetAndTurnOn, 0.0);
				COMP_MESSAGE(bsink_arrow_lights, MC_TLightResetAndTurnOn, 0.0);
			}
		}
	}
}

static void FlipperRebounderControl1(int code, TPinballComponent *caller)
{
	if (code == MC_ControlCollision)
	{
		int score;
		COMP_MESSAGE(lite84, MC_TLightTurnOnTimed, 0.1f);
		score = TPinballComponent_get_scoring(caller, 0);
		TPinballTable_AddScore(control_TableG, score);
	}
}

static void FlipperRebounderControl2(int code, TPinballComponent *caller)
{
	if (code == MC_ControlCollision)
	{
		int score;
		COMP_MESSAGE(lite85, MC_TLightTurnOnTimed, 0.1f);
		score = TPinballComponent_get_scoring(caller, 0);
		TPinballTable_AddScore(control_TableG, score);
	}
}

static void RebounderControl(int code, TPinballComponent *caller)
{
	if (code == MC_ControlCollision)
	{
		TPinballTable_AddScore(control_TableG, TPinballComponent_get_scoring(caller, 0));
	}
}

static void BumperControl(int code, TPinballComponent *caller)
{
	if (code == MC_ControlCollision)
	{
		TPinballTable_AddScore(control_TableG, TPinballComponent_get_scoring(caller, ((TBumper *)(caller))->BmpIndex));
	}
}

static void LeftKickerControl(int code, TPinballComponent *caller)
{
	(void)caller;
	if (code == MC_ControlTimerExpired && !control_easyMode)
		COMP_MESSAGE(gate1, MC_TGateEnable, 0.0);
}

static void RightKickerControl(int code, TPinballComponent *caller)
{
	(void)caller;
	if (code == MC_ControlTimerExpired && !control_easyMode)
		COMP_MESSAGE(gate2, MC_TGateEnable, 0.0);
}

static void LeftKickerGateControl(int code, TPinballComponent *caller)
{
	(void)caller;
	if (code == MC_TGateDisable)
	{
		COMP_MESSAGE(lite30, MC_TLightFlashTimedThenStayOn, 5.0);
		COMP_MESSAGE(lite196, MC_TLightFlasherStartTimed, 5.0);
	}
	else if (code == MC_TGateEnable)
	{
		COMP_MESSAGE(lite30, MC_TLightResetAndTurnOff, 0.0);
		COMP_MESSAGE(lite196, MC_TLightResetAndTurnOff, 0.0);
	}
}

static void RightKickerGateControl(int code, TPinballComponent *caller)
{
	(void)caller;
	if (code == MC_TGateDisable)
	{
		COMP_MESSAGE(lite29, MC_TLightFlashTimedThenStayOn, 5.0);
		COMP_MESSAGE(lite195, MC_TLightFlasherStartTimed, 5.0);
	}
	else if (code == MC_TGateEnable)
	{
		COMP_MESSAGE(lite29, MC_TLightResetAndTurnOff, 0.0);
		COMP_MESSAGE(lite195, MC_TLightResetAndTurnOff, 0.0);
	}
}

static void DeplChuteToEscapeChuteControl(int code, TPinballComponent *caller)
{
	char Buffer[64];
	if (code == MC_ControlCollision)
	{
		int count = COMP_MESSAGE(skill_shot_lights, MC_TLightGroupGetOnCount, 0.0);
		if (count)
		{
			int score;
			TSound_Play(soundwave3, NULL, "DeploymentChuteToEscapeChuteOneWayControl");
			score = TPinballTable_AddScore(control_TableG, TPinballComponent_get_scoring(caller, count - 1));
			ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING122), (long)score);
			TTextBox_Display(info_text_box, Buffer, 2.0, 0);
			if (!TLight_light_on(lite56))
			{
				COMP_MESSAGE(l_trek_lights, MC_TLightGroupReset, 0.0);
				COMP_MESSAGE(l_trek_lights, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(r_trek_lights, MC_TLightGroupReset, 0.0);
				COMP_MESSAGE(r_trek_lights, MC_TLightResetAndTurnOff, 0.0);
			}
			COMP_MESSAGE(skill_shot_lights, MC_TLightGroupFlashWhenOn, 1.0);
		}
	}
}

static void DeplChuteToTableOneWayControl(int code, TPinballComponent *caller)
{
	(void)caller;
	if (code == MC_ControlCollision)
		COMP_MESSAGE(skill_shot_lights, MC_TLightResetAndTurnOff, 0.0);
}

static void DrainBallBlockerControl(int code, TPinballComponent *caller)
{
	TBlocker *block = ((TBlocker *)(caller));
	switch (code)
	{
	case MC_TBlockerEnable:
		{
			float blockerDuration;
			block->MessageField = 1;
			blockerDuration = !control_easyMode ? ((float)(block->InitialDuration)) : -1;
			COMP_MESSAGE(block, MC_TBlockerEnable, blockerDuration);
			COMP_MESSAGE(lite1, MC_TLightTurnOnTimed, blockerDuration);
			break;
		}
	case MC_ControlTimerExpired:
		{
			if (block->MessageField == 1)
			{
				float blockerDuration;
				block->MessageField = 2;
				blockerDuration = ((float)(block->ExtendedDuration));
				COMP_MESSAGE(block, MC_TBlockerRestartTimeout, blockerDuration);
				COMP_MESSAGE(lite1, MC_TLightFlasherStartTimed, blockerDuration);
				break;
			}
			else
			{
				block->MessageField = 0;
				COMP_MESSAGE(block, MC_TBlockerDisable, 0.0);
				break;
			}
		}
	default: break;
	}
}

static void LaunchRampControl(int code, TPinballComponent *caller)
{
	TSound* sound;
	char Buffer[64];

	if (code == MC_ControlCollision)
	{
		int someFlag = 0;
		if (TLight_light_on(lite54))
		{
			int addedScore;
			someFlag = 1;
			addedScore = SpecialAddScore(control_TableG->ReflexShotScore, 0);
			ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING111), (long)addedScore);
			TTextBox_Display(info_text_box, Buffer, 2.0, 0);
		}
		if (TLight_light_on(lite55))
			someFlag |= 2u;
		if (TLight_light_on(lite56))
			someFlag |= 4u;
		if (someFlag)
		{
			if (someFlag == 1)
			{
				sound = soundwave21;
			}
			else if (someFlag < 1 || someFlag > 3)
			{
				sound = soundwave24;
			}
			else
			{
				sound = soundwave23;
			}
		}
		else
		{
			TPinballTable_AddScore(control_TableG, TPinballComponent_get_scoring(caller, 0));
			sound = soundwave30;
		}
		TSound_Play(sound, (TPinballComponent *)lite198, "LaunchRampControl");
	}
}

static void LaunchRampHoleControl(int code, TPinballComponent *caller)
{
	(void)caller;
	if (code == MC_ControlBallReleased)
		COMP_MESSAGE(lite54, MC_TLightFlasherStartTimed, 5.0);
}

static void SpaceWarpRolloverControl(int code, TPinballComponent *caller)
{
	(void)caller;
	if (code == MC_ControlCollision)
	{
		COMP_MESSAGE(lite27, MC_TLightResetAndTurnOn, 0.0);
		COMP_MESSAGE(lite28, MC_TLightResetAndTurnOn, 0.0);
	}
}

static void ReentryLanesRolloverControl(int code, TPinballComponent *caller)
{
	if (code == MC_ControlCollision)
	{
		TLight *light;
		if (!TLight_light_on(lite56) && COMP_MESSAGE(l_trek_lights, MC_TLightGroupGetMessage2, 0.0))
		{
			COMP_MESSAGE(l_trek_lights, MC_TLightGroupReset, 0.0);
			COMP_MESSAGE(l_trek_lights, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(r_trek_lights, MC_TLightGroupReset, 0.0);
			COMP_MESSAGE(r_trek_lights, MC_TLightResetAndTurnOff, 0.0);
		}

		if ((TPinballComponent *)roll3 == caller)
		{
			light = lite8;
		}
		else if ((TPinballComponent *)roll2 == caller)
		{
			light = lite9;
		}
		else
		{
			light = lite10;
		}
		if (!light->FlasherOnFlag)
		{
			if (light->LightOnFlag)
			{
				if (!pb_FullTiltMode)
				{
					COMP_MESSAGE(light, MC_TLightResetAndTurnOff, 0.0);
				}
			}
			else
			{
				int activeCount;
				COMP_MESSAGE(light, MC_TLightResetAndTurnOn, 0.0);
				activeCount = COMP_MESSAGE(bmpr_inc_lights, MC_TLightGroupGetOnCount, 0.0);
				if (activeCount == COMP_MESSAGE(bmpr_inc_lights, MC_TLightGroupGetLightCount, 0.0))
				{
					COMP_MESSAGE(bmpr_inc_lights, MC_TLightFlasherStartTimed, 5.0);
					COMP_MESSAGE(bmpr_inc_lights, MC_TLightTurnOff, 0.0);
					if (bump1->BmpIndex < 3)
					{
						COMP_MESSAGE(attack_bump, MC_TBumperIncBmpIndex, 0.0);
						TTextBox_Display(info_text_box, pb_get_rc_string(Msg_STRING106), 2.0, 0);
					}
					COMP_MESSAGE(attack_bump, MC_TCompGroupResetNotifyTimer, 60.0);
				}
			}
		}
		TPinballTable_AddScore(control_TableG, TPinballComponent_get_scoring(caller, 0));
	}
}

static void BumperGroupControl(int code, TPinballComponent *caller)
{
	if (code == MC_ControlNotifyTimerExpired)
	{
		COMP_MESSAGE(caller, MC_TCompGroupResetNotifyTimer, 60.0);
		COMP_MESSAGE(caller, MC_TBumperDecBmpIndex, 0.0);
	}
}

static void LaunchLanesRolloverControl(int code, TPinballComponent *caller)
{
	TLight *light;

	if (code == MC_ControlCollision)
	{
		if ((TPinballComponent *)roll112 == caller)
		{
			light = lite171;
		}
		else
		{
			light = lite170;
			if ((TPinballComponent *)roll111 != caller)
				light = lite169;
		}
		if (!light->FlasherOnFlag)
		{
			if (light->LightOnFlag)
			{
				if (!pb_FullTiltMode)
				{
					COMP_MESSAGE(light, MC_TLightResetAndTurnOff, 0.0);
				}
			}
			else
			{
				int msg1;
				COMP_MESSAGE(light, MC_TLightResetAndTurnOn, 0.0);
				msg1 = COMP_MESSAGE(ramp_bmpr_inc_lights, MC_TLightGroupGetOnCount, 0.0);
				if (msg1 == COMP_MESSAGE(ramp_bmpr_inc_lights, MC_TLightGroupGetLightCount, 0.0))
				{
					COMP_MESSAGE(ramp_bmpr_inc_lights, MC_TLightFlasherStartTimed, 5.0);
					COMP_MESSAGE(ramp_bmpr_inc_lights, MC_TLightTurnOff, 0.0);
					if (bump5->BmpIndex < 3)
					{
						COMP_MESSAGE(launch_bump, MC_TBumperIncBmpIndex, 0.0);
						TTextBox_Display(info_text_box, pb_get_rc_string(Msg_STRING107), 2.0, 0);
					}
					COMP_MESSAGE(launch_bump, MC_TCompGroupResetNotifyTimer, 60.0);
				}
			}
		}
		TPinballTable_AddScore(control_TableG, TPinballComponent_get_scoring(caller, 0));
	}
}

static void OutLaneRolloverControl(int code, TPinballComponent *caller)
{
	if (code == MC_ControlCollision)
	{
		if (TLight_light_on(lite17) || TLight_light_on(lite18))
		{
			table_add_extra_ball(2.0);
			COMP_MESSAGE(lite17, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(lite18, MC_TLightResetAndTurnOff, 0.0);
		}
		else
		{
			TSound_Play(soundwave26, caller, "OutLaneRolloverControl");
		}
		if ((TPinballComponent *)roll4 == caller)
		{
			if (TLight_light_on(lite30))
			{
				COMP_MESSAGE(lite30, MC_TLightFlasherStart, 0.0);
				COMP_MESSAGE(lite196, MC_TLightFlasherStart, 0.0);
			}
		}
		else if (TLight_light_on(lite29))
		{
			COMP_MESSAGE(lite29, MC_TLightFlasherStart, 0.0);
			COMP_MESSAGE(lite195, MC_TLightFlasherStart, 0.0);
		}
		TPinballTable_AddScore(control_TableG, TPinballComponent_get_scoring(caller, 0));
	}
}

static void ExtraBallLightControl(int code, TPinballComponent *caller)
{
	(void)caller;
	if (code == MC_TLightResetAndTurnOn)
	{
		COMP_MESSAGE(lite17, MC_TLightTurnOnTimed, 55.0);
		COMP_MESSAGE(lite18, MC_TLightTurnOnTimed, 55.0);
		extraball_light_flag = 1;
	}
	else if (code == MC_ControlTimerExpired)
	{
		if (extraball_light_flag)
		{
			COMP_MESSAGE(lite17, MC_TLightFlasherStartTimed, 5.0);
			COMP_MESSAGE(lite18, MC_TLightFlasherStartTimed, 5.0);
			extraball_light_flag = 0;
		}
	}
}

static void ReturnLaneRolloverControl(int code, TPinballComponent *caller)
{
	if (code == MC_ControlCollision)
	{
		if ((TPinballComponent *)roll6 == caller)
		{
			if (TLight_light_on(lite27))
			{
				COMP_MESSAGE(lite59, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(lite27, MC_TLightResetAndTurnOff, 0.0);
				TPinballTable_AddScore(control_TableG, TPinballComponent_get_scoring(caller, 1));
			}
			else
				TPinballTable_AddScore(control_TableG, TPinballComponent_get_scoring(caller, 0));
		}
		else if ((TPinballComponent *)roll7 == caller)
		{
			if (TLight_light_on(lite28))
			{
				COMP_MESSAGE(lite59, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(lite28, MC_TLightResetAndTurnOff, 0.0);
				TPinballTable_AddScore(control_TableG, TPinballComponent_get_scoring(caller, 1));
			}
			else
				TPinballTable_AddScore(control_TableG, TPinballComponent_get_scoring(caller, 0));
		}
	}
}

static void BonusLaneRolloverControl(int code, TPinballComponent *caller)
{
	char Buffer[64];

	if (code == MC_ControlCollision)
	{
		if (TLight_light_on(lite16))
		{
			int addedScore = SpecialAddScore(control_TableG->BonusScore, 0);
			ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING104), (long)addedScore);
			TTextBox_Display(info_text_box, Buffer, 2.0, 0);
			COMP_MESSAGE(lite16, MC_TLightResetAndTurnOff, 0.0);
			TSound_Play(soundwave50_1, caller, "BonusLaneRolloverControl1");
		}
		else
		{
			TPinballTable_AddScore(control_TableG, TPinballComponent_get_scoring(caller, 0));
			TSound_Play(soundwave25, caller, "BonusLaneRolloverControl2");
			TTextBox_Display(info_text_box, pb_get_rc_string(Msg_STRING145), 2.0, 0);
		}
		COMP_MESSAGE(fuel_bargraph, MC_TLightGroupToggleSplitIndex, 11.0);
	}
}

static void FuelRollover1Control(int code, TPinballComponent *caller)
{
	if (code == MC_ControlCollision)
	{
		if (COMP_MESSAGE(fuel_bargraph, MC_TLightGroupGetOnCount, 0.0) > 1)
		{
			COMP_MESSAGE(literoll179, MC_TLightTurnOffTimed, 0.05f);
		}
		else
		{
			COMP_MESSAGE(fuel_bargraph, MC_TLightGroupToggleSplitIndex, 1.0);
			TTextBox_Display(info_text_box, pb_get_rc_string(Msg_STRING145), 2.0, 0);
		}
		TPinballTable_AddScore(control_TableG, TPinballComponent_get_scoring(caller, 0));
	}
}

static void FuelRollover2Control(int code, TPinballComponent *caller)
{
	if (code == MC_ControlCollision)
	{
		if (COMP_MESSAGE(fuel_bargraph, MC_TLightGroupGetOnCount, 0.0) > 3)
		{
			COMP_MESSAGE(literoll180, MC_TLightTurnOffTimed, 0.05f);
		}
		else
		{
			COMP_MESSAGE(fuel_bargraph, MC_TLightGroupToggleSplitIndex, 3.0);
			TTextBox_Display(info_text_box, pb_get_rc_string(Msg_STRING145), 2.0, 0);
		}
		TPinballTable_AddScore(control_TableG, TPinballComponent_get_scoring(caller, 0));
	}
}

static void FuelRollover3Control(int code, TPinballComponent *caller)
{
	if (code == MC_ControlCollision)
	{
		if (COMP_MESSAGE(fuel_bargraph, MC_TLightGroupGetOnCount, 0.0) > 5)
		{
			COMP_MESSAGE(literoll181, MC_TLightTurnOffTimed, 0.05f);
		}
		else
		{
			COMP_MESSAGE(fuel_bargraph, MC_TLightGroupToggleSplitIndex, 5.0);
			TTextBox_Display(info_text_box, pb_get_rc_string(Msg_STRING145), 2.0, 0);
		}
		TPinballTable_AddScore(control_TableG, TPinballComponent_get_scoring(caller, 0));
	}
}

static void FuelRollover4Control(int code, TPinballComponent *caller)
{
	if (code == MC_ControlCollision)
	{
		if (COMP_MESSAGE(fuel_bargraph, MC_TLightGroupGetOnCount, 0.0) > 7)
		{
			COMP_MESSAGE(literoll182, MC_TLightTurnOffTimed, 0.05f);
		}
		else
		{
			COMP_MESSAGE(fuel_bargraph, MC_TLightGroupToggleSplitIndex, 7.0);
			TTextBox_Display(info_text_box, pb_get_rc_string(Msg_STRING145), 2.0, 0);
		}
		TPinballTable_AddScore(control_TableG, TPinballComponent_get_scoring(caller, 0));
	}
}

static void FuelRollover5Control(int code, TPinballComponent *caller)
{
	if (code == MC_ControlCollision)
	{
		if (COMP_MESSAGE(fuel_bargraph, MC_TLightGroupGetOnCount, 0.0) > 9)
		{
			COMP_MESSAGE(literoll183, MC_TLightTurnOffTimed, 0.05f);
		}
		else
		{
			COMP_MESSAGE(fuel_bargraph, MC_TLightGroupToggleSplitIndex, 9.0);
			TTextBox_Display(info_text_box, pb_get_rc_string(Msg_STRING145), 2.0, 0);
		}
		TPinballTable_AddScore(control_TableG, TPinballComponent_get_scoring(caller, 0));
	}
}

static void FuelRollover6Control(int code, TPinballComponent *caller)
{
	if (code == MC_ControlCollision)
	{
		if (COMP_MESSAGE(fuel_bargraph, MC_TLightGroupGetOnCount, 0.0) > 11)
		{
			COMP_MESSAGE(literoll184, MC_TLightTurnOffTimed, 0.05f);
		}
		else
		{
			COMP_MESSAGE(fuel_bargraph, MC_TLightGroupToggleSplitIndex, 11.0);
			TTextBox_Display(info_text_box, pb_get_rc_string(Msg_STRING145), 2.0, 0);
		}
		TPinballTable_AddScore(control_TableG, TPinballComponent_get_scoring(caller, 0));
	}
}

static void HyperspaceLightGroupControl(int code, TPinballComponent *caller)
{
	switch (code)
	{
	case MC_TLightGroupNull:
		COMP_MESSAGE(caller, MC_TLightTurnOff, 0.0);
		break;
	case MC_TLightGroupResetAndTurnOn:
		COMP_MESSAGE(caller, MC_TLightGroupResetAndTurnOn, 2.0);
		COMP_MESSAGE(caller, MC_TLightGroupRestartNotifyTmr, 60.0);
		break;
	case MC_ControlNotifyTimerExpired:
		COMP_MESSAGE(caller, MC_TLightGroupOffsetAnimBack, 0.0);
		if (COMP_MESSAGE(caller, MC_TLightGroupGetOnCount, 0.0))
			COMP_MESSAGE(caller, MC_TLightGroupRestartNotifyTmr, 60.0);
		break;
	default: break;
	}
}

static void WormHoleControl(int code, TPinballComponent *caller)
{
	int sinkFlag2;
	TSink *sink = ((TSink *)(caller));

	if (code == MC_ControlCollision)
	{
		int sinkFlag = 0;
		int lite4Msg;
		if (sink1 != sink)
		{
			sinkFlag = sink2 != sink;
			++sinkFlag;
		}

		lite4Msg = lite4->MessageField;
		if (lite4Msg)
		{
			lite4->MessageField = 0;
			COMP_MESSAGE(worm_hole_lights, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(bsink_arrow_lights, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(lite110, MC_TLightResetAndTurnOff, 0.0);
			if (lite4Msg == sinkFlag + 1)
			{
				if (control_TableG->MultiballFlag)
				{
					if (control_TableG->MultiballCount == 1)
					{
						table_bump_ball_sink_lock();
						TPinballTable_AddScore(control_TableG, 10000);
						return;
					}
					else
					{
						table_set_replay(4.0);
						TPinballTable_AddScore(control_TableG, 50000);
					}
				}
				else
				{

					table_set_replay(4.0);
					TPinballTable_AddScore(control_TableG, TPinballComponent_get_scoring((TPinballComponent *)sink, 1));
				}

				TTextBox_Display(info_text_box, pb_get_rc_string(Msg_STRING150), 2.0, 0);
				COMP_MESSAGE(((TLight *)control_WormholeLightArray1[sinkFlag]->Component), MC_TLightFlashTimedThenStayOff, sink->TimerTime);
				COMP_MESSAGE(((TLight *)control_WormholeLightArray2[sinkFlag]->Component), MC_TLightSetOnStateBmpIndex, ((float)(2 - sinkFlag)));
				COMP_MESSAGE(((TLight *)control_WormholeLightArray2[sinkFlag]->Component), MC_TLightFlashTimedThenStayOff, sink->TimerTime);
				COMP_MESSAGE(((TSink *)control_WormholeSinkArray[sinkFlag]->Component), MC_TSinkResetTimer, sink->TimerTime);
				return;
			}
			TPinballTable_AddScore(control_TableG, TPinballComponent_get_scoring((TPinballComponent *)sink, 2));
			sinkFlag2 = lite4Msg - 1;
		}
		else
		{
			TPinballTable_AddScore(control_TableG, TPinballComponent_get_scoring((TPinballComponent *)sink, 0));
			sinkFlag2 = sinkFlag;
		}

		COMP_MESSAGE(((TLight *)control_WormholeLightArray1[sinkFlag2]->Component), MC_TLightFlashTimedThenStayOff, sink->TimerTime);
		COMP_MESSAGE(((TLight *)control_WormholeLightArray2[sinkFlag2]->Component), MC_TLightSetOnStateBmpIndex, ((float)(2 - sinkFlag2)));
		COMP_MESSAGE(((TLight *)control_WormholeLightArray2[sinkFlag2]->Component), MC_TLightFlashTimedThenStayOff, sink->TimerTime);
		COMP_MESSAGE(((TSink *)control_WormholeSinkArray[sinkFlag2]->Component), MC_TSinkResetTimer, sink->TimerTime);
		TTextBox_Display(info_text_box, pb_get_rc_string(Msg_STRING150), 2.0, 0);
	}
}

static void LeftFlipperControl(int code, TPinballComponent *caller)
{
	(void)caller;
	if (code == MC_TLightTurnOn)
	{
		COMP_MESSAGE(bmpr_inc_lights, MC_TLightGroupStepBackward, 0.0);
		COMP_MESSAGE(ramp_bmpr_inc_lights, MC_TLightGroupStepBackward, 0.0);
	}
}

static void RightFlipperControl(int code, TPinballComponent *caller)
{
	(void)caller;
	if (code == MC_TLightTurnOn)
	{
		COMP_MESSAGE(bmpr_inc_lights, MC_TLightGroupStepForward, 0.0);
		COMP_MESSAGE(ramp_bmpr_inc_lights, MC_TLightGroupStepForward, 0.0);
	}
}

static void JackpotLightControl(int code, TPinballComponent *caller)
{
	(void)caller;
	if (code == MC_ControlTimerExpired)
		control_TableG->JackpotScoreFlag = 0;
}

static void BonusLightControl(int code, TPinballComponent *caller)
{
	(void)caller;
	if (code == MC_ControlTimerExpired)
		control_TableG->BonusScoreFlag = 0;
}

static void BoosterTargetControl(int code, TPinballComponent *caller)
{
	TSound *sound = NULL;

	if (code == MC_ControlCollision && !caller->MessageField)
	{
		caller->MessageField = 1;
		if (target1->MessageField
			+ target2->MessageField
			+ target3->MessageField != 3)
		{
			TPinballTable_AddScore(control_TableG, TPinballComponent_get_scoring(caller, 0));
			return;
		}
		if (TLight_light_on(lite61))
		{
			if (TLight_light_on(lite60))
			{
				if (TLight_light_on(lite59))
				{
					if (TLight_light_on(lite58))
					{
						TPinballTable_AddScore(control_TableG, TPinballComponent_get_scoring(caller, 1));
					}
					else
					{
						table_set_bonus_hold();
					}
					sound = soundwave48;
				}
				else
				{
					table_set_bonus();
					sound = soundwave46;
				}
			}
			else
			{
				table_set_jackpot();
				sound = soundwave45;
			}
		}
		else
		{
			int msg = lite198->MessageField;
			if (msg != 15 && msg != 29)
			{
				table_set_flag_lights();
				sound = soundwave47;
			}
		}
		if (sound)
			TSound_Play(sound, caller, "BoosterTargetControl");

		target1->MessageField = 0;
		COMP_MESSAGE(target1, MC_TPopupTargetEnable, 0.0);
		target2->MessageField = 0;
		COMP_MESSAGE(target2, MC_TPopupTargetEnable, 0.0);
		target3->MessageField = 0;
		COMP_MESSAGE(target3, MC_TPopupTargetEnable, 0.0);
		TPinballTable_AddScore(control_TableG, TPinballComponent_get_scoring(caller, 1));
	}
}

static void MedalLightGroupControl(int code, TPinballComponent *caller)
{
	switch (code)
	{
	case MC_TLightGroupNull:
		COMP_MESSAGE(caller, MC_TLightTurnOff, 0.0);
		break;
	case MC_TLightGroupResetAndTurnOn:
		COMP_MESSAGE(caller, MC_TLightGroupResetAndTurnOn, 2.0);
		COMP_MESSAGE(caller, MC_TLightGroupRestartNotifyTmr, 30.0);
		break;
	case MC_ControlNotifyTimerExpired:
		COMP_MESSAGE(caller, MC_TLightGroupOffsetAnimBack, 0.0);
		if (COMP_MESSAGE(caller, MC_TLightGroupGetOnCount, 0.0))
			COMP_MESSAGE(caller, MC_TLightGroupRestartNotifyTmr, 30.0);
		break;
	default: break;
	}
}

static void MultiplierLightGroupControl(int code, TPinballComponent *caller)
{
	switch (code)
	{
	case MC_TLightGroupNull:
		COMP_MESSAGE(caller, MC_TLightTurnOff, 0.0);
		break;
	case MC_TLightGroupResetAndTurnOn:
		COMP_MESSAGE(caller, MC_TLightGroupResetAndTurnOn, 2.0);
		COMP_MESSAGE(caller, MC_TLightGroupRestartNotifyTmr, 30.0);
		break;
	case MC_ControlNotifyTimerExpired:
		if (control_TableG->ScoreMultiplier)
			control_TableG->ScoreMultiplier = control_TableG->ScoreMultiplier - 1;
		COMP_MESSAGE(caller, MC_TLightGroupOffsetAnimBack, 0.0);
		if (COMP_MESSAGE(caller, MC_TLightGroupGetOnCount, 0.0))
			COMP_MESSAGE(caller, MC_TLightGroupRestartNotifyTmr, 30.0);
		break;
	case MC_ControlEnableMultiplier:
		control_TableG->ScoreMultiplier = 4;
		COMP_MESSAGE(caller, MC_TLightResetAndTurnOn, 0.0);
		COMP_MESSAGE(caller, MC_TLightGroupRestartNotifyTmr, 30.0);
		TTextBox_Display(info_text_box, pb_get_rc_string(Msg_STRING160), 2.0, 0);
		break;
	case MC_ControlDisableMultiplier:
		control_TableG->ScoreMultiplier = 0;
		COMP_MESSAGE(caller, MC_TLightResetAndTurnOff, 0.0);
		COMP_MESSAGE(caller, MC_TLightGroupRestartNotifyTmr, -1.0);
		break;
	default:
		break;
	}
}

static void FuelSpotTargetControl(int code, TPinballComponent *caller)
{
	TPinballComponent *liteComp;

	if (code == MC_ControlCollision)
	{
		if ((TPinballComponent *)target10 == caller)
		{
			liteComp = (TPinballComponent *)lite70;
		}
		else
		{
			liteComp = (TPinballComponent *)lite71;
			if ((TPinballComponent *)target11 != caller)
				liteComp = (TPinballComponent *)lite72;
		}
		COMP_MESSAGE(liteComp, MC_TLightFlashTimedThenStayOn, 2.0);
		TPinballTable_AddScore(control_TableG, TPinballComponent_get_scoring(caller, 0));
		if (COMP_MESSAGE(top_circle_tgt_lights, MC_TLightGroupGetOnCount, 0.0) == 3)
		{
			COMP_MESSAGE(top_circle_tgt_lights, MC_TLightFlashTimedThenStayOff, 2.0);
			COMP_MESSAGE(fuel_bargraph, MC_TLightGroupToggleSplitIndex, 11.0);
			TSound_Play(soundwave25, caller, "FuelSpotTargetControl1");
			TTextBox_Display(info_text_box, pb_get_rc_string(Msg_STRING145), 2.0, 0);
		}
		else
		{
			TSound_Play(soundwave49D, caller, "FuelSpotTargetControl2");
		}
	}
}

static void MissionSpotTargetControl(int code, TPinballComponent *caller)
{
	if (code == MC_ControlCollision)
	{
		TPinballComponent *lite;
		TSound *sound;
		if ((TPinballComponent *)target13 == caller)
		{
			lite101->MessageField |= 1u;
			lite = (TPinballComponent *)lite101;
		}
		else if ((TPinballComponent *)target14 == caller)
		{
			lite101->MessageField |= 2u;
			lite = (TPinballComponent *)lite102;
		}
		else
		{
			lite101->MessageField |= 4u;
			lite = (TPinballComponent *)lite103;
		}
		COMP_MESSAGE(lite, MC_TLightFlashTimedThenStayOn, 2.0);

		if (!TLight_light_on(lite198) || lite198->FlasherOnFlag)
		{
			sound = soundwave52;
		}
		else
			sound = soundwave49D;
		TSound_Play(sound, caller, "MissionSpotTargetControl");
		TPinballTable_AddScore(control_TableG, TPinballComponent_get_scoring(caller, 0));
		if (COMP_MESSAGE(ramp_tgt_lights, MC_TLightGroupGetOnCount, 0.0) == 3)
			COMP_MESSAGE(ramp_tgt_lights, MC_TLightFlashTimedThenStayOff, 2.0);
	}
}

static void LeftHazardSpotTargetControl(int code, TPinballComponent *caller)
{
	TPinballComponent *lite;

	if (code == MC_ControlCollision)
	{
		if ((TPinballComponent *)target16 == caller)
		{
			lite104->MessageField |= 1u;
			lite = (TPinballComponent *)lite104;
		}
		else if ((TPinballComponent *)target17 == caller)
		{
			lite104->MessageField |= 2u;
			lite = (TPinballComponent *)lite105;
		}
		else
		{
			lite104->MessageField |= 4u;
			lite = (TPinballComponent *)lite106;
		}
		COMP_MESSAGE(lite, MC_TLightFlashTimedThenStayOn, 2.0);
		TPinballTable_AddScore(control_TableG, TPinballComponent_get_scoring(caller, 0));
		if (COMP_MESSAGE(lchute_tgt_lights, MC_TLightGroupGetOnCount, 0.0) == 3)
		{
			TSound_Play(soundwave14_1, caller, "LeftHazardSpotTargetControl1");
			COMP_MESSAGE(gate1, MC_TGateDisable, 0.0);
			COMP_MESSAGE(lchute_tgt_lights, MC_TLightFlashTimedThenStayOff, 2.0);
		}
		else
		{
			TSound_Play(soundwave49D, caller, "LeftHazardSpotTargetControl2");
		}
	}
}

static void RightHazardSpotTargetControl(int code, TPinballComponent *caller)
{
	TPinballComponent *light;

	if (code == MC_ControlCollision)
	{
		if ((TPinballComponent *)target19 == caller)
		{
			lite107->MessageField |= 1u;
			light = (TPinballComponent *)lite107;
		}
		else if ((TPinballComponent *)target20 == caller)
		{
			lite107->MessageField |= 2u;
			light = (TPinballComponent *)lite108;
		}
		else
		{
			lite107->MessageField |= 4u;
			light = (TPinballComponent *)lite109;
		}
		COMP_MESSAGE(light, MC_TLightFlashTimedThenStayOn, 2.0);
		TPinballTable_AddScore(control_TableG, TPinballComponent_get_scoring(caller, 0));
		if (COMP_MESSAGE(bpr_solotgt_lights, MC_TLightGroupGetOnCount, 0.0) == 3)
		{
			TSound_Play(soundwave14_1, caller, "RightHazardSpotTargetControl1");
			COMP_MESSAGE(gate2, MC_TGateDisable, 0.0);
			COMP_MESSAGE(bpr_solotgt_lights, MC_TLightFlashTimedThenStayOff, 2.0);
		}
		else
		{
			TSound_Play(soundwave49D, caller, "RightHazardSpotTargetControl2");
		}
	}
}

static void WormHoleDestinationControl(int code, TPinballComponent *caller)
{
	if (code == MC_ControlCollision)
	{
		if (!TLight_light_on(lite110))
		{
			COMP_MESSAGE(lite110, MC_TLightFlashTimedThenStayOn, 3.0);
			TTextBox_Display(info_text_box, pb_get_rc_string(Msg_STRING194), 2.0, 0);
		}
		TPinballTable_AddScore(control_TableG, TPinballComponent_get_scoring(caller, 0));
		AdvanceWormHoleDestination(1);
	}
}

static void BlackHoleKickoutControl(int code, TPinballComponent *caller)
{
	char Buffer[64];

	if (code == MC_ControlCollision)
	{
		int addedScore = TPinballTable_AddScore(control_TableG, TPinballComponent_get_scoring(caller, 0));
		ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING181), (long)addedScore);
		TTextBox_Display(info_text_box, Buffer, 2.0, 0);
		COMP_MESSAGE(caller, MC_TKickoutRestartTimer, -1.0);
	}
}

static void FlagControl(int code, TPinballComponent *caller)
{
	if (code == MC_ControlSpinnerLoopReset)
	{
		AdvanceWormHoleDestination(0);
	}
	else if (code == MC_ControlCollision)
	{
		int score = TPinballComponent_get_scoring(caller, TLight_light_on(lite20));
		TPinballTable_AddScore(control_TableG, score);
	}
}

static void GravityWellKickoutControl(int code, TPinballComponent *caller)
{
	char Buffer[64];

	switch (code)
	{
	case MC_ControlCollision:
		{
			int addedScore;
			float duration;
			addedScore = TPinballTable_AddScore(control_TableG, TPinballComponent_get_scoring(caller, 0));
			ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING182), (long)addedScore);
			TTextBox_Display(info_text_box, Buffer, 2.0, 0);
			COMP_MESSAGE(lite62, MC_TLightResetAndTurnOff, 0.0);
			caller->ActiveFlag = 0;
			duration = TSound_Play(soundwave7, (TPinballComponent *)lite62, "GravityWellKickoutControl");
			COMP_MESSAGE(caller, MC_TKickoutRestartTimer, duration);
			break;
		}
	case MC_ControlEnableMultiplier:
		{
			/* reinterpret_cast<size_t>(caller): the caller is a score, see
			   HyperspaceKickOutControl. */
			long score = (long)caller;
			if (score)
			{
				ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING183), (long)score);
			}
			else
			{
				ctl_snprintf(Buffer, sizeof Buffer, "%s", pb_get_rc_string(Msg_STRING146));
			}
			TTextBox_Display(info_text_box, Buffer, 2.0, 0);
			COMP_MESSAGE(lite62, MC_TLightFlasherStart, 0.0);
			kickout1->ActiveFlag = 1;
			break;
		}
	case MC_Reset:
		kickout1->ActiveFlag = 0;
		break;
	default: break;
	}
}

static void SkillShotGate1Control(int code, TPinballComponent *caller)
{
	(void)caller;
	if (code == MC_ControlCollision)
	{
		COMP_MESSAGE(lite200, MC_TLightTurnOnTimed, 5.0);
		if (TLight_light_on(lite67))
		{
			COMP_MESSAGE(skill_shot_lights, MC_TLightGroupReset, 0.0);
			COMP_MESSAGE(skill_shot_lights, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(lite67, MC_TLightResetAndTurnOn, 0.0);
			COMP_MESSAGE(lite54, MC_TLightFlasherStartTimed, 5.0);
			COMP_MESSAGE(lite25, MC_TLightFlasherStartTimed, 5.0);
			COMP_MESSAGE(fuel_bargraph, MC_TLightGroupToggleSplitIndex, 11.0);
			TSound_Play(soundwave14_2, (TPinballComponent *)lite67, "SkillShotGate1Control");
		}
	}
}

static void SkillShotGate2Control(int code, TPinballComponent *caller)
{
	(void)caller;
	if (code == MC_ControlCollision)
	{
		if (TLight_light_on(lite67))
		{
			COMP_MESSAGE(lite68, MC_TLightResetAndTurnOn, 0.0);
			TSound_Play(soundwave14_2, (TPinballComponent *)lite68, "SkillShotGate2Control");
		}
	}
}

static void SkillShotGate3Control(int code, TPinballComponent *caller)
{
	(void)caller;
	if (code == MC_ControlCollision)
	{
		if (TLight_light_on(lite67))
		{
			COMP_MESSAGE(lite69, MC_TLightResetAndTurnOn, 0.0);
			TSound_Play(soundwave14_2, (TPinballComponent *)lite69, "SkillShotGate3Control");
		}
	}
}

static void SkillShotGate4Control(int code, TPinballComponent *caller)
{
	(void)caller;
	if (code == MC_ControlCollision)
	{
		if (TLight_light_on(lite67))
		{
			COMP_MESSAGE(lite131, MC_TLightResetAndTurnOn, 0.0);
			TSound_Play(soundwave14_2, (TPinballComponent *)lite131, "SkillShotGate4Control");
		}
	}
}

static void SkillShotGate5Control(int code, TPinballComponent *caller)
{
	(void)caller;
	if (code == MC_ControlCollision)
	{
		if (TLight_light_on(lite67))
		{
			COMP_MESSAGE(lite132, MC_TLightResetAndTurnOn, 0.0);
			TSound_Play(soundwave14_2, (TPinballComponent *)lite132, "SkillShotGate5Control");
		}
	}
}

static void SkillShotGate6Control(int code, TPinballComponent *caller)
{
	(void)caller;
	if (code == MC_ControlCollision)
	{
		if (TLight_light_on(lite67))
		{
			COMP_MESSAGE(lite133, MC_TLightResetAndTurnOn, 0.0);
			TSound_Play(soundwave14_2, (TPinballComponent *)lite133, "SkillShotGate6Control");
		}
	}
}

static void ShootAgainLightControl(int code, TPinballComponent *caller)
{
	if (code == MC_ControlTimerExpired)
	{
		if (caller->MessageField)
		{
			caller->MessageField = 0;
		}
		else
		{
			COMP_MESSAGE(caller, MC_TLightFlashTimedThenStayOff, 5.0);
			caller->MessageField = 1;
		}
	}
}

static void EscapeChuteSinkControl(int code, TPinballComponent *caller)
{
	if (code == MC_ControlCollision)
	{
		COMP_MESSAGE(caller, MC_TSinkResetTimer, -1.0f);
	}
}

static void MissionControl(int code, TPinballComponent *caller)
{
	int lite198Msg;

	if (!lite198)
		return;

	lite198Msg = lite198->MessageField;
	switch (code)
	{
	case MC_TLightGroupCountdownEnded:
		if ((TPinballComponent *)fuel_bargraph == caller && lite198Msg > 1)
		{
			COMP_MESSAGE(l_trek_lights, MC_TLightGroupReset, 0.0);
			COMP_MESSAGE(l_trek_lights, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(r_trek_lights, MC_TLightGroupReset, 0.0);
			COMP_MESSAGE(r_trek_lights, MC_TLightResetAndTurnOff, 0.0);
			TTextBox_Display(mission_text_box, pb_get_rc_string(Msg_STRING210), 4.0, 0);
			lite198->MessageField = 1;
			MissionControl(MC_ControlMissionComplete, NULL);
		}
		break;
	case MC_ControlTimerExpired:
		if ((TPinballComponent *)fuel_bargraph == caller && lite198Msg)
		{
			if (COMP_MESSAGE(fuel_bargraph, MC_TLightGroupGetOnCount, 0.0) == 1)
			{
				TTextBox_Display(mission_text_box, pb_get_rc_string(Msg_STRING217), 4.0, 0);
			}
			break;
		}
		if ((TPinballComponent *)mission_text_box == caller)
			code = MC_ControlMissionStarted;
		break;
	case MC_Resume:
		code = MC_ControlMissionStarted;
		break;
	default:
		break;
	}

	switch (lite198Msg)
	{
	case 0:
		WaitingDeploymentController(code, caller);
		break;
	case 1:
		SelectMissionController(code, caller);
		break;
	case 2:
		PracticeMissionController(code, caller);
		break;
	case 3:
		LaunchTrainingController(code, caller);
		break;
	case 4:
		ReentryTrainingController(code, caller);
		break;
	case 5:
		ScienceMissionController(code, caller);
		break;
	case 6:
		StrayCometController(code, caller);
		break;
	case 7:
		BlackHoleThreatController(code, caller);
		break;
	case 8:
		SpaceRadiationController(code, caller);
		break;
	case 9:
		BugHuntController(code, caller);
		break;
	case 10:
		AlienMenaceController(code, caller);
		break;
	case 11:
		RescueMissionController(code, caller);
		break;
	case 12:
		SatelliteController(code, caller);
		break;
	case 13:
		ReconnaissanceController(code, caller);
		break;
	case 14:
		DoomsdayMachineController(code, caller);
		break;
	case 15:
		CosmicPlagueController(code, caller);
		break;
	case 16:
		SecretMissionYellowController(code, caller);
		break;
	case 17:
		TimeWarpController(code, caller);
		break;
	case 18:
		MaelstromController(code, caller);
		break;
	/*case 19: QuoteController*/
	case 20:
		AlienMenacePartTwoController(code, caller);
		break;
	case 21:
		CosmicPlaguePartTwoController(code, caller);
		break;
	case 22:
		SecretMissionRedController(code, caller);
		break;
	case 23:
		SecretMissionGreenController(code, caller);
		break;
	case 24:
		TimeWarpPartTwoController(code, caller);
		break;
	case 25:
		MaelstromPartTwoController(code, caller);
		break;
	case 26:
		MaelstromPartThreeController(code, caller);
		break;
	case 27:
		MaelstromPartFourController(code, caller);
		break;
	case 28:
		MaelstromPartFiveController(code, caller);
		break;
	case 29:
		MaelstromPartSixController(code, caller);
		break;
	case 30:
		MaelstromPartSevenController(code, caller);
		break;
	case 31:
		MaelstromPartEightController(code, caller);
		break;
	case 32:
		GameoverController(code, caller);
		break;
	default:
		UnselectMissionController(code, caller);
		break;
	}
}

static void HyperspaceKickOutControl(int code, TPinballComponent *caller)
{
	char Buffer[64];
	int activeCount;
	int someFlag;
	TSound *sound;
	float duration;

	if (code != MC_ControlCollision)
		return;

	activeCount = COMP_MESSAGE(hyper_lights, MC_TLightGroupGetOnCount, 0.0);
	HyperspaceLightGroupControl(MC_TLightGroupResetAndTurnOn, (TPinballComponent *)hyper_lights);
	switch (activeCount)
	{
	case 0:
		{
			int addedScore = TPinballTable_AddScore(control_TableG, TPinballComponent_get_scoring(caller, 0));
			ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING113), (long)addedScore);
			TTextBox_Display(info_text_box, Buffer, 2.0, 0);
			break;
		}
	case 1:
		{
			if (!pb_FullTiltMode)
			{
				int addedScore = SpecialAddScore(control_TableG->JackpotScore, 0);
				ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING115), (long)addedScore);
				TTextBox_Display(info_text_box, Buffer, 2.0, 0);
				control_TableG->JackpotScore = 20000;
			}
			else
			{
				control_TableG->JackpotScore *= 2;
				if (control_TableG->JackpotScore > 10000000)
					control_TableG->JackpotScore = 10000000;
				TTextBox_Display(info_text_box, pb_get_rc_string(Msg_ControlJackpotDoubled), 2.0, 0);
			}
			break;
		}
	case 2:
		{
			int addedScore;
			DrainBallBlockerControl(MC_TBlockerEnable, (TPinballComponent *)block1);
			addedScore = TPinballTable_AddScore(control_TableG, TPinballComponent_get_scoring(caller, 2));
			ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING103), (long)addedScore);
			TTextBox_Display(info_text_box, Buffer, 2.0, 0);
			break;
		}
	case 3:
		{
			int addedScore;
			ExtraBallLightControl(MC_TLightResetAndTurnOn, NULL);
			addedScore = TPinballTable_AddScore(control_TableG, TPinballComponent_get_scoring(caller, 3));
			ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING109), (long)addedScore);
			TTextBox_Display(info_text_box, Buffer, 2.0, 0);
			break;
		}
	case 4:
		{
			/* size_t addedScore; the score goes in the caller pointer
			   (reinterpret_cast). */
			long addedScore;
			COMP_MESSAGE(hyper_lights, MC_TLightTurnOff, 0.0);
			addedScore = TPinballTable_AddScore(control_TableG, TPinballComponent_get_scoring(caller, 4));
			GravityWellKickoutControl(MC_ControlEnableMultiplier, (TPinballComponent *)addedScore);
			break;
		}
	default:
		break;
	}

	someFlag = 0;
	if (TLight_light_on(lite25))
	{
		int addedScore;
		someFlag = 1;
		addedScore = SpecialAddScore(control_TableG->ReflexShotScore, 0);
		ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING111), (long)addedScore);
		TTextBox_Display(info_text_box, Buffer, 2.0, 0);
	}
	if (TLight_light_on(lite26))
		someFlag |= 2u;
	if (TLight_light_on(lite130))
	{
		someFlag |= 4u;
		COMP_MESSAGE(lite130, MC_TLightResetAndTurnOff, 0.0);
		MultiplierLightGroupControl(MC_ControlEnableMultiplier, (TPinballComponent *)top_target_lights);
		COMP_MESSAGE(bumber_target_lights, MC_TLightResetAndTurnOn, 0.0);
		table_set_jackpot();
		table_set_bonus();
		table_set_flag_lights();
		table_set_bonus_hold();
		COMP_MESSAGE(lite27, MC_TLightResetAndTurnOn, 0.0);
		COMP_MESSAGE(lite28, MC_TLightResetAndTurnOn, 0.0);
		ExtraBallLightControl(MC_TLightResetAndTurnOn, NULL);
		DrainBallBlockerControl(MC_TBlockerEnable, (TPinballComponent *)block1);

		if (control_TableG->MultiballFlag)
		{
			float duration = TSound_Play(soundwave41, NULL, "HyperspaceKickOutControl_setMultiball");
			table_set_multiball(duration);
		}
		if (control_TableG->JackpotScore < 100000)
			control_TableG->JackpotScore = 100000;
		if (control_TableG->BonusScore < 100000)
			control_TableG->BonusScore = 100000;
		GravityWellKickoutControl(MC_ControlEnableMultiplier, NULL);
	}

	if (someFlag)
	{
		if (someFlag == 1)
		{
			sound = soundwave21;
		}
		else
		{
			if (someFlag < (!pb_FullTiltMode ? 1 : 2) || someFlag > 3)
			{
				float duration = TSound_Play(soundwave41, (TPinballComponent *)lite24, "HyperspaceKickOutControl1");
				TSound_Play(soundwave36_1, (TPinballComponent *)lite24, "HyperspaceKickOutControl2");
				TSound_Play(soundwave50_2, (TPinballComponent *)lite24, "HyperspaceKickOutControl3");
				COMP_MESSAGE(lite25, MC_TLightFlasherStartTimed, duration + 5.0f);
				COMP_MESSAGE(caller, MC_TKickoutRestartTimer, duration);
				return;
			}
			sound = soundwave40;
		}
	}
	else
	{
		switch (activeCount)
		{
		case 1:
			sound = soundwave36_2;
			break;
		case 2:
			sound = soundwave35_2;
			break;
		case 3:
			sound = soundwave38;
			break;
		case 4:
			sound = soundwave39;
			break;
		default:
			sound = soundwave35_1;
			break;
		}
	}
	duration = TSound_Play(sound, (TPinballComponent *)lite24, "HyperspaceKickOutControl4");
	COMP_MESSAGE(lite25, MC_TLightFlasherStartTimed, 5.0);
	COMP_MESSAGE(caller, MC_TKickoutRestartTimer, duration);
}

static void PlungerControl(int code, TPinballComponent *caller)
{
	(void)caller;
	if (code == MC_PlungerFeedBall)
	{
		MissionControl(MC_ControlMissionStarted, NULL);
		if (control_easyMode && !block1->ActiveFlag)
			DrainBallBlockerControl(MC_TBlockerEnable, (TPinballComponent *)block1);
	}
	else if (code == MC_PlungerStartFeedTimer)
	{
		control_table_unlimited_balls = 0;
		if (!COMP_MESSAGE(middle_circle, MC_TLightGroupGetOnCount, 0.0))
			COMP_MESSAGE(middle_circle, MC_TLightGroupOffsetAnimFwd, 0.0);
		if (!TLight_light_on(lite200))
		{
			COMP_MESSAGE(skill_shot_lights, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(lite67, MC_TLightResetAndTurnOn, 0.0);
			COMP_MESSAGE(skill_shot_lights, MC_TLightGroupAnimationBackward, 0.25f);
			COMP_MESSAGE(l_trek_lights, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(l_trek_lights, MC_TLightGroupOffsetAnimFwd, 0.2f);
			COMP_MESSAGE(l_trek_lights, MC_TLightGroupAnimationBackward, 0.2f);
			COMP_MESSAGE(r_trek_lights, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(r_trek_lights, MC_TLightGroupOffsetAnimFwd, 0.2f);
			COMP_MESSAGE(r_trek_lights, MC_TLightGroupAnimationBackward, 0.2f);
			control_TableG->ReflexShotScore = 25000;
			MultiplierLightGroupControl(MC_ControlDisableMultiplier, (TPinballComponent *)top_target_lights);
			COMP_MESSAGE(fuel_bargraph, MC_TLightResetAndTurnOn, 0.0);
			COMP_MESSAGE(lite200, MC_TLightResetAndTurnOn, 0.0);
			COMP_MESSAGE(gate1, MC_TGateDisable, 0.0);
			COMP_MESSAGE(gate2, MC_TGateDisable, 0.0);
		}
		lite200->MessageField = 0;
	}
}

static void MedalTargetControl(int code, TPinballComponent *caller)
{
	if (code == MC_ControlCollision && !caller->MessageField)
	{
		caller->MessageField = 1;
		if (target6->MessageField
			+ target5->MessageField
			+ target4->MessageField == 3)
		{
			int activeCount;
			const char *text;
			MedalLightGroupControl(MC_TLightGroupResetAndTurnOn, (TPinballComponent *)bumber_target_lights);
			activeCount = COMP_MESSAGE(bumber_target_lights, MC_TLightGroupGetOnCount, 0.0) - 1;
			switch (activeCount)
			{
			case 0:
				TPinballTable_AddScore(control_TableG, TPinballComponent_get_scoring(caller, 1));
				text = pb_get_rc_string(Msg_STRING154);
				break;
			case 1:
				TPinballTable_AddScore(control_TableG, TPinballComponent_get_scoring(caller, 2));
				text = pb_get_rc_string(Msg_STRING155);
				break;
			default:
				table_add_extra_ball(4.0);
				text = pb_get_rc_string(Msg_STRING156);
				break;
			}
			TTextBox_Display(info_text_box, text, 2.0, 0);
			target6->MessageField = 0;
			COMP_MESSAGE(target6, MC_TPopupTargetEnable, 0.0);
			target5->MessageField = 0;
			COMP_MESSAGE(target5, MC_TPopupTargetEnable, 0.0);
			target4->MessageField = 0;
			COMP_MESSAGE(target4, MC_TPopupTargetEnable, 0.0);
			return;
		}
		TPinballTable_AddScore(control_TableG, TPinballComponent_get_scoring(caller, 0));
	}
}

static void MultiplierTargetControl(int code, TPinballComponent *caller)
{
	if (code == MC_ControlCollision && !caller->MessageField)
	{
		caller->MessageField = 1;
		if (target9->MessageField + target8->MessageField + target7->MessageField == 3)
		{
			int activeCount;
			const char *text;
			TPinballTable_AddScore(control_TableG, TPinballComponent_get_scoring(caller, 1));
			MultiplierLightGroupControl(MC_TLightGroupResetAndTurnOn, (TPinballComponent *)top_target_lights);
			activeCount = COMP_MESSAGE(top_target_lights, MC_TLightGroupGetOnCount, 0.0);
			switch (activeCount)
			{
			case 1:
				control_TableG->ScoreMultiplier = 1;
				text = pb_get_rc_string(Msg_STRING157);
				break;
			case 2:
				control_TableG->ScoreMultiplier = 2;
				text = pb_get_rc_string(Msg_STRING158);
				break;
			case 3:
				control_TableG->ScoreMultiplier = 3;
				text = pb_get_rc_string(Msg_STRING159);
				break;
			default:
				control_TableG->ScoreMultiplier = 4;
				text = pb_get_rc_string(Msg_STRING160);
				break;
			}

			TTextBox_Display(info_text_box, text, 2.0, 0);
			target9->MessageField = 0;
			COMP_MESSAGE(target9, MC_TPopupTargetEnable, 0.0);
			target8->MessageField = 0;
			COMP_MESSAGE(target8, MC_TPopupTargetEnable, 0.0);
			target7->MessageField = 0;
			COMP_MESSAGE(target7, MC_TPopupTargetEnable, 0.0);
		}
		else
		{
			TPinballTable_AddScore(control_TableG, TPinballComponent_get_scoring(caller, 0));
		}
	}
}

static void BallDrainControl(int code, TPinballComponent *caller)
{
	char Buffer[64];

	(void)caller;
	if (code == MC_ControlTimerExpired)
	{
		if (lite199->MessageField)
		{
			COMP_MESSAGE(control_TableG, MC_GameOver, 0.0);
			if (pb_chk_highscore())
			{
				TSound_Play(soundwave3, NULL, "BallDrainControl1");
				COMP_MESSAGE(control_TableG->LightGroup, MC_TLightFlashTimedThenStayOff, 3.0);
				TTextBox_Display(mission_text_box, pb_get_rc_string(Msg_STRING277), -1.0, 0);
			}
		}
		else
		{
			COMP_MESSAGE(plunger, MC_PlungerStartFeedTimer, 0.0);
		}
	}
	else if (code == MC_ControlCollision)
	{
		if (control_table_unlimited_balls)
		{
			COMP_MESSAGE(drain, MC_Reset, 0.0);
			COMP_MESSAGE(sink3, MC_TSinkResetTimer, 0.0);
		}
		else
		{
			if (control_TableG->TiltLockFlag)
			{
				COMP_MESSAGE(lite200, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(lite199, MC_TLightResetAndTurnOff, 0.0);
				midi_play_track(MidiTracks_Track1, 0);
			}
			if (TLight_light_on(lite200))
			{
				TSound_Play(soundwave27, NULL, "BallDrainControl2");
				COMP_MESSAGE(lite200, MC_TLightResetAndTurnOn, 0.0);
				TTextBox_Display(info_text_box, pb_get_rc_string(Msg_STRING197), -1.0, 0);
				TSound_Play(soundwave59, NULL, "BallDrainControl3");
			}
			else if (TLight_light_on(lite199))
			{
				TSound_Play(soundwave27, NULL, "BallDrainControl4");
				COMP_MESSAGE(lite199, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(lite200, MC_TLightResetAndTurnOn, 0.0);
				TTextBox_Display(info_text_box, pb_get_rc_string(Msg_STRING196), 2.0, 0);
				TSound_Play(soundwave59, NULL, "BallDrainControl5");
				--control_TableG->UnknownP78;
			}
			else if (control_TableG->MultiballCount)
			{
				if (control_TableG->MultiballCount == 1)
				{
					COMP_MESSAGE(lite38, MC_TLightResetAndTurnOff, 0.0f);
					COMP_MESSAGE(lite39, MC_TLightResetAndTurnOff, 0.0f);
					midi_play_track(MidiTracks_Track1, 0);
				}
				else if (control_TableG->MultiballCount == 2)
				{
					COMP_MESSAGE(lite40, MC_TLightResetAndTurnOff, 0.0f);
				}
			}
			else
			{
				if (!control_TableG->TiltLockFlag)
				{
					int time = SpecialAddScore(control_TableG->BonusScore, 0);
					ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING195), (long)time);
					TTextBox_Display(info_text_box, Buffer, 2.0, 0);
				}
				if (control_TableG->ExtraBalls)
				{
					const char *shootAgainText;
					control_TableG->ExtraBalls--;

					TSound_Play(soundwave59, NULL, "BallDrainControl7");
					switch (control_TableG->CurrentPlayer)
					{
					case 0:
						shootAgainText = pb_get_rc_string(Msg_STRING198);
						break;
					case 1:
						shootAgainText = pb_get_rc_string(Msg_STRING199);
						break;
					case 2:
						shootAgainText = pb_get_rc_string(Msg_STRING200);
						break;
					default:
					case 3:
						shootAgainText = pb_get_rc_string(Msg_STRING201);
						break;
					}
					TTextBox_Display(info_text_box, shootAgainText, -1.0, 0);
				}
				else
				{
					TPinballTable_ChangeBallCount(control_TableG, control_TableG->BallCount - 1);
					if (control_TableG->CurrentPlayer + 1 != control_TableG->PlayerCount || control_TableG->BallCount)
					{
						COMP_MESSAGE(control_TableG, MC_SwitchToNextPlayer, 0.0);
						lite199->MessageField = 0;
					}
					else
					{
						lite199->MessageField = 1;
					}
					TSound_Play(soundwave27, NULL, "BallDrainControl8");
				}
				COMP_MESSAGE(bmpr_inc_lights, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(ramp_bmpr_inc_lights, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(lite30, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(lite29, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(lite1, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(lite54, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(lite55, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(lite56, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(lite17, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(lite18, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(lite27, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(lite28, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(lite16, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(lite20, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(hyper_lights, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(lite25, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(lite26, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(lite130, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(lite19, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(worm_hole_lights, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(bsink_arrow_lights, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(l_trek_lights, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(r_trek_lights, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(lite60, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(lite59, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(lite61, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(bumber_target_lights, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(top_target_lights, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(top_circle_tgt_lights, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(ramp_tgt_lights, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(lchute_tgt_lights, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(bpr_solotgt_lights, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(lite110, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(skill_shot_lights, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(lite77, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(lite198, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(lite196, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(lite195, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(fuel_bargraph, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(fuel_bargraph, MC_Reset, 0.0);
				GravityWellKickoutControl(MC_Reset, NULL);
				COMP_MESSAGE(lite62, MC_TLightResetAndTurnOff, 0.0);
				lite4->MessageField = 0;
				lite101->MessageField = 0;
				lite102->MessageField = 0;
				lite103->MessageField = 0;
				ramp_tgt_lights->MessageField = 0;
				COMP_MESSAGE(outer_circle, MC_TLightGroupReset, 0.0);
				COMP_MESSAGE(middle_circle, MC_TLightGroupReset, 0.0);
				COMP_MESSAGE(attack_bump, MC_Reset, 0.0);
				COMP_MESSAGE(launch_bump, MC_Reset, 0.0);
				COMP_MESSAGE(gate1, MC_Reset, 0.0);
				COMP_MESSAGE(gate2, MC_Reset, 0.0);
				COMP_MESSAGE(block1, MC_Reset, 0.0);
				COMP_MESSAGE(target1, MC_Reset, 0.0);
				COMP_MESSAGE(target2, MC_Reset, 0.0);
				COMP_MESSAGE(target3, MC_Reset, 0.0);
				COMP_MESSAGE(target6, MC_Reset, 0.0);
				COMP_MESSAGE(target5, MC_Reset, 0.0);
				COMP_MESSAGE(target4, MC_Reset, 0.0);
				COMP_MESSAGE(target9, MC_Reset, 0.0);
				COMP_MESSAGE(target8, MC_Reset, 0.0);
				COMP_MESSAGE(target7, MC_Reset, 0.0);
				if (lite199->MessageField)
					lite198->MessageField = 32;
				else
					lite198->MessageField = 0;
				MissionControl(MC_ControlMissionComplete, NULL);
				COMP_MESSAGE(control_TableG, MC_ClearTiltLock, 0.0);
				if (TLight_light_on(lite58))
					COMP_MESSAGE(lite58, MC_TLightResetAndTurnOff, 0.0);
				else
					control_TableG->BonusScore = 25000;
			}
		}
	}
}


void control_table_control_handler(int code)
{
	if (code == MC_SetTiltLock)
	{
		control_table_unlimited_balls = 0;
		COMP_MESSAGE(lite77, MC_TLightFlasherStartTimed, 0.0);
	}
}


static void AlienMenaceController(int code, TPinballComponent *caller)
{
	if (code != MC_TBumperSetBmpIndex)
	{
		if (code == MC_ControlMissionComplete)
		{
			COMP_MESSAGE(attack_bump, MC_TBumperSetBmpIndex, 0.0);
			COMP_MESSAGE(l_trek_lights, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(l_trek_lights, MC_TLightGroupOffsetAnimFwd, 0.2f);
			COMP_MESSAGE(l_trek_lights, MC_TLightGroupAnimationBackward, 0.2f);
			COMP_MESSAGE(r_trek_lights, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(r_trek_lights, MC_TLightGroupOffsetAnimFwd, 0.2f);
			COMP_MESSAGE(r_trek_lights, MC_TLightGroupAnimationBackward, 0.2f);
			COMP_MESSAGE(lite307, MC_TLightFlasherStartTimed, 0.0);
		}
		else if (code != MC_ControlMissionStarted)
		{
			return;
		}
		TTextBox_Display(mission_text_box, pb_get_rc_string(Msg_STRING275), -1.0, 0);
		return;
	}
	if ((TPinballComponent *)bump1 == caller)
	{
		if (bump1->BmpIndex)
		{
			COMP_MESSAGE(lite307, MC_TLightResetAndTurnOff, 0.0);
			lite198->MessageField = 20;
			MissionControl(MC_ControlMissionComplete, NULL);
		}
	}
}

static void AlienMenacePartTwoController(int code, TPinballComponent *caller)
{
	char Buffer[64];

	if (code != MC_ControlCollision)
	{
		if (code == MC_ControlMissionComplete)
		{
			lite56->MessageField = 8;
			COMP_MESSAGE(l_trek_lights, MC_TLightGroupReset, 0.0);
			COMP_MESSAGE(l_trek_lights, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(r_trek_lights, MC_TLightGroupReset, 0.0);
			COMP_MESSAGE(r_trek_lights, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(lite308, MC_TLightFlasherStartTimed, 0.0);
			COMP_MESSAGE(lite311, MC_TLightFlasherStartTimed, 0.0);
		}
		else if (code != MC_ControlMissionStarted)
		{
			return;
		}
		ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING208),
		          lite56->MessageField);
		TTextBox_Display(mission_text_box, Buffer, -1.0, 0);
		return;
	}
	if ((TPinballComponent *)bump1 == caller
		|| (TPinballComponent *)bump2 == caller
		|| (TPinballComponent *)bump3 == caller
		|| (TPinballComponent *)bump4 == caller)
	{
		lite56->MessageField = lite56->MessageField - 1;
		if (lite56->MessageField)
		{
			MissionControl(MC_ControlMissionStarted, caller);
		}
		else
		{
			int addedScore;
			COMP_MESSAGE(lite308, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(lite311, MC_TLightResetAndTurnOff, 0.0);
			lite198->MessageField = 1;
			MissionControl(MC_ControlMissionComplete, NULL);
			TTextBox_Display(mission_text_box, pb_get_rc_string(Msg_STRING231), 4.0, 0);
			addedScore = SpecialAddScore(750000, 1);
			ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING179), (long)addedScore);
			if (!AddRankProgress(7))
			{
				TTextBox_Display(mission_text_box, Buffer, 8.0, 0);
				TSound_Play(soundwave9, NULL, "AlienMenacePartTwoController");
			}
		}
	}
}

static void BlackHoleThreatController(int code, TPinballComponent *caller)
{
	char Buffer[64];

	if (code == MC_TBumperSetBmpIndex)
	{
		if ((TPinballComponent *)bump5 == caller)
			MissionControl(MC_ControlMissionStarted, caller);
	}
	else if (code == MC_ControlCollision)
	{
		if ((TPinballComponent *)kickout3 == caller
			&& bump5->BmpIndex)
		{
			int addedScore;
			if (TLight_light_on(lite316))
				COMP_MESSAGE(lite316, MC_TLightResetAndTurnOff, 0.0);
			if (TLight_light_on(lite314))
				COMP_MESSAGE(lite314, MC_TLightResetAndTurnOff, 0.0);
			lite198->MessageField = 1;
			MissionControl(MC_ControlMissionComplete, NULL);
			TTextBox_Display(mission_text_box, pb_get_rc_string(Msg_STRING225), 4.0, 0);
			addedScore = SpecialAddScore(1000000, 1);
			ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING179), (long)addedScore);
			if (!AddRankProgress(8))
			{
				TTextBox_Display(mission_text_box, Buffer, 8.0, 0);
				TSound_Play(soundwave9, NULL, "BlackHoleThreatController");
			}
		}
	}
	else
	{
		if (code == MC_ControlMissionComplete)
		{
			COMP_MESSAGE(launch_bump, MC_TBumperSetBmpIndex, 0.0);
		}
		else if (code != MC_ControlMissionStarted)
		{
			return;
		}
		if (bump5->BmpIndex)
		{
			TTextBox_Display(mission_text_box, pb_get_rc_string(Msg_STRING224), -1.0, 0);
			if (TLight_light_on(lite316))
				COMP_MESSAGE(lite316, MC_TLightResetAndTurnOff, 0.0);
			if (!TLight_light_on(lite314))
			{
				COMP_MESSAGE(lite314, MC_TLightFlasherStartTimed, 0.0);
			}
		}
		else
		{
			TTextBox_Display(mission_text_box, pb_get_rc_string(Msg_STRING223), -1.0, 0);
			if (TLight_light_on(lite314))
				COMP_MESSAGE(lite314, MC_TLightResetAndTurnOff, 0.0);
			if (!TLight_light_on(lite316))
			{
				COMP_MESSAGE(lite316, MC_TLightFlasherStartTimed, 0.0);
			}
		}
	}
}

static void BugHuntController(int code, TPinballComponent *caller)
{
	char Buffer[64];

	if (code != MC_ControlCollision)
	{
		if (code == MC_ControlMissionComplete)
		{
			lite56->MessageField = 15;
			target1->MessageField = 0;
			COMP_MESSAGE(target1, MC_TPopupTargetEnable, 0.0);
			target2->MessageField = 0;
			COMP_MESSAGE(target2, MC_TPopupTargetEnable, 0.0);
			target3->MessageField = 0;
			COMP_MESSAGE(target3, MC_TPopupTargetEnable, 0.0);
			target6->MessageField = 0;
			COMP_MESSAGE(target6, MC_TPopupTargetEnable, 0.0);
			target5->MessageField = 0;
			COMP_MESSAGE(target5, MC_TPopupTargetEnable, 0.0);
			target4->MessageField = 0;
			COMP_MESSAGE(target4, MC_TPopupTargetEnable, 0.0);
			target9->MessageField = 0;
			COMP_MESSAGE(target9, MC_TPopupTargetEnable, 0.0);
			target8->MessageField = 0;
			COMP_MESSAGE(target8, MC_TPopupTargetEnable, 0.0);
			target7->MessageField = 0;
			COMP_MESSAGE(target7, MC_TPopupTargetEnable, 0.0);
			COMP_MESSAGE(top_circle_tgt_lights, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(ramp_tgt_lights, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(lchute_tgt_lights, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(bpr_solotgt_lights, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(lite306, MC_TLightFlasherStartTimed, 0.0);
			COMP_MESSAGE(lite308, MC_TLightFlasherStartTimed, 0.0);
			COMP_MESSAGE(lite310, MC_TLightFlasherStartTimed, 0.0);
			COMP_MESSAGE(lite313, MC_TLightFlasherStartTimed, 0.0);
			COMP_MESSAGE(lite319, MC_TLightFlasherStartTimed, 0.0);
		}
		else if (code != MC_ControlMissionStarted)
		{
			return;
		}
		ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING226), lite56->MessageField);
		TTextBox_Display(mission_text_box, Buffer, -1.0, 0);
		return;
	}
	if ((TPinballComponent *)target1 == caller
		|| (TPinballComponent *)target2 == caller
		|| (TPinballComponent *)target3 == caller
		|| (TPinballComponent *)target6 == caller
		|| (TPinballComponent *)target5 == caller
		|| (TPinballComponent *)target4 == caller
		|| (TPinballComponent *)target9 == caller
		|| (TPinballComponent *)target8 == caller
		|| (TPinballComponent *)target7 == caller
		|| (TPinballComponent *)target10 == caller
		|| (TPinballComponent *)target11 == caller
		|| (TPinballComponent *)target12 == caller
		|| (TPinballComponent *)target13 == caller
		|| (TPinballComponent *)target14 == caller
		|| (TPinballComponent *)target15 == caller
		|| (TPinballComponent *)target16 == caller
		|| (TPinballComponent *)target17 == caller
		|| (TPinballComponent *)target18 == caller
		|| (TPinballComponent *)target19 == caller
		|| (TPinballComponent *)target20 == caller
		|| (TPinballComponent *)target21 == caller
		|| (TPinballComponent *)target22 == caller)
	{
		lite56->MessageField = lite56->MessageField - 1;
		if (lite56->MessageField)
		{
			MissionControl(MC_ControlMissionStarted, caller);
		}
		else
		{
			int addedScore;
			COMP_MESSAGE(lite306, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(lite308, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(lite310, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(lite313, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(lite319, MC_TLightResetAndTurnOff, 0.0);
			lite198->MessageField = 1;
			MissionControl(MC_ControlMissionComplete, NULL);
			TTextBox_Display(mission_text_box, pb_get_rc_string(Msg_STRING227), 4.0, 0);
			addedScore = SpecialAddScore(750000, 1);
			ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING179), (long)addedScore);
			if (!AddRankProgress(7))
			{
				TTextBox_Display(mission_text_box, Buffer, 8.0, 0);
				TSound_Play(soundwave9, NULL, "BugHuntController");
			}
		}
	}
}

static void CosmicPlagueController(int code, TPinballComponent *caller)
{
	char Buffer[64];

	if (code != MC_ControlCollision)
	{
		if (code == MC_ControlMissionComplete)
		{
			lite56->MessageField = 75;
			COMP_MESSAGE(lite20, MC_TLightResetAndTurnOn, 0.0);
			COMP_MESSAGE(lite19, MC_TLightResetAndTurnOn, 0.0);
			COMP_MESSAGE(lite305, MC_TLightFlasherStartTimed, 0.0);
			COMP_MESSAGE(lite312, MC_TLightFlasherStartTimed, 0.0);
		}
		else if (code != MC_ControlMissionStarted)
		{
			return;
		}
		ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING240), lite56->MessageField);
		TTextBox_Display(mission_text_box, Buffer, -1.0, 0);
		return;
	}
	if ((TPinballComponent *)flag1 == caller || (TPinballComponent *)flag2 == caller)
	{
		lite56->MessageField = lite56->MessageField - 1;
		if (lite56->MessageField)
		{
			MissionControl(MC_ControlMissionStarted, caller);
		}
		else
		{
			COMP_MESSAGE(lite305, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(lite312, MC_TLightResetAndTurnOff, 0.0);
			lite198->MessageField = 21;
			MissionControl(MC_ControlMissionComplete, NULL);
			COMP_MESSAGE(lite20, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(lite19, MC_TLightResetAndTurnOff, 0.0);
		}
	}
}

static void CosmicPlaguePartTwoController(int code, TPinballComponent *caller)
{
	char Buffer[64];

	if (code != MC_ControlCollision)
	{
		if (code == MC_ControlMissionComplete)
		{
			COMP_MESSAGE(lite310, MC_TLightFlasherStartTimed, 0.0);
		}
		else if (code != MC_ControlMissionStarted)
		{
			return;
		}
		TTextBox_Display(mission_text_box, pb_get_rc_string(Msg_STRING241), -1.0, 0);
		return;
	}
	if ((TPinballComponent *)roll9 == caller)
	{
		int addedScore;
		COMP_MESSAGE(lite310, MC_TLightResetAndTurnOff, 0.0);
		lite198->MessageField = 1;
		MissionControl(MC_ControlMissionComplete, NULL);
		TTextBox_Display(mission_text_box, pb_get_rc_string(Msg_STRING242), 4.0, 0);
		addedScore = SpecialAddScore(1750000, 1);
		ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING179), (long)addedScore);
		if (!AddRankProgress(11))
		{
			TTextBox_Display(mission_text_box, Buffer, 8.0, 0);
			TSound_Play(soundwave9, NULL, "CosmicPlaguePartTwoController");
		}
	}
}

static void DoomsdayMachineController(int code, TPinballComponent *caller)
{
	char Buffer[64];

	if (code != MC_ControlCollision)
	{
		if (code == MC_ControlMissionComplete)
		{
			lite56->MessageField = 3;
			COMP_MESSAGE(lite301, MC_TLightFlasherStartTimed, 0.0);
			COMP_MESSAGE(lite320, MC_TLightFlasherStartTimed, 0.0);
		}
		else if (code != MC_ControlMissionStarted)
		{
			return;
		}
		ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING238), lite56->MessageField);
		TTextBox_Display(mission_text_box, Buffer, -1.0, 0);
		return;
	}
	if ((TPinballComponent *)roll4 == caller || (TPinballComponent *)roll8 == caller)
	{
		lite56->MessageField = lite56->MessageField - 1;
		if (lite56->MessageField)
		{
			MissionControl(MC_ControlMissionStarted, caller);
		}
		else
		{
			int addedScore;
			COMP_MESSAGE(lite301, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(lite320, MC_TLightResetAndTurnOff, 0.0);
			lite198->MessageField = 1;
			MissionControl(MC_ControlMissionComplete, NULL);
			TTextBox_Display(mission_text_box, pb_get_rc_string(Msg_STRING239), 4.0, 0);
			addedScore = SpecialAddScore(1250000, 1);
			ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING179), (long)addedScore);
			if (!AddRankProgress(9))
			{
				TTextBox_Display(mission_text_box, Buffer, 8.0, 0);
				TSound_Play(soundwave9, NULL, "DoomsdayMachineController");
			}
		}
	}
}

static void GameoverController(int code, TPinballComponent *caller)
{
	char Buffer[128];
	int missionMsg;

	(void)caller;
	if (code == MC_ControlMissionComplete)
	{
		COMP_MESSAGE(goal_lights, MC_TLightResetAndTurnOff, 0.0);
		pb_mode_change(GameModes_GameOver);
		COMP_MESSAGE(flip1, MC_GameOver, 0.0);
		COMP_MESSAGE(flip2, MC_GameOver, 0.0);
		mission_text_box->MessageField = 0;
		midi_play_track(MidiTracks_Track1, 0);
		return;
	}
	if (code != MC_ControlMissionStarted)
		return;

	missionMsg = mission_text_box->MessageField;
	if (missionMsg & 0x100)
	{
		int playerId = missionMsg % 4;
		int playerScore = control_TableG->PlayerScores[playerId].ScoreStruct->Score;
		int nextPlayerId = playerId + 1;
		if (playerScore >= 0)
		{
			const char *playerNScoreText = NULL;
			switch (nextPlayerId)
			{
			case 1:
				playerNScoreText = pb_get_rc_string(Msg_STRING280);
				break;
			case 2:
				playerNScoreText = pb_get_rc_string(Msg_STRING281);
				break;
			case 3:
				playerNScoreText = pb_get_rc_string(Msg_STRING282);
				break;
			case 4:
				playerNScoreText = pb_get_rc_string(Msg_STRING283);
				break;
			default:
				break;
			}
			if (playerNScoreText != NULL)
			{
				int msgField;
				ctl_snprintf(Buffer, sizeof Buffer, playerNScoreText, (long)playerScore);
				TTextBox_Display(mission_text_box, Buffer, 3.0, 0);
				msgField = nextPlayerId == control_TableG->PlayerCount ? 0x200 : nextPlayerId | 0x100;
				mission_text_box->MessageField = msgField;
				return;
			}
		}
		mission_text_box->MessageField = 0x200;
	}

	if (missionMsg & 0x200)
	{
		int highscoreId = missionMsg % 5;
		int highScore = high_score_highscore_table[highscoreId].Score;
		int nextHidhscoreId = highscoreId + 1;
		if (highScore > 0)
		{
			const char *highScoreNText = NULL;
			switch (nextHidhscoreId)
			{
			case 1:
				highScoreNText = pb_get_rc_string(Msg_STRING284);
				break;
			case 2:
				highScoreNText = pb_get_rc_string(Msg_STRING285);
				break;
			case 3:
				highScoreNText = pb_get_rc_string(Msg_STRING286);
				break;
			case 4:
				highScoreNText = pb_get_rc_string(Msg_STRING287);
				break;
			case 5:
				highScoreNText = pb_get_rc_string(Msg_STRING288);
				break;
			default:
				break;
			}
			if (highScoreNText != NULL)
			{
				int msgField;
				ctl_snprintf(Buffer, sizeof Buffer, highScoreNText, (long)highScore);
				TTextBox_Display(mission_text_box, Buffer, 3.0, 0);
				msgField = nextHidhscoreId == 5 ? 0 : nextHidhscoreId | 0x200;
				mission_text_box->MessageField = msgField;
				return;
			}
		}
	}

	mission_text_box->MessageField = 0x100;
	TTextBox_Display(mission_text_box, pb_get_rc_string(Msg_STRING272), 10.0, 0);
}

static void LaunchTrainingController(int code, TPinballComponent *caller)
{
	char Buffer[64];

	if (code != MC_ControlCollision)
	{
		if (code == MC_ControlMissionComplete)
		{
			COMP_MESSAGE(lite317, MC_TLightFlasherStartTimed, 0.0);
			lite56->MessageField = 3;
		}
		else if (code != MC_ControlMissionStarted)
		{
			return;
		}
		ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING211), lite56->MessageField);
		TTextBox_Display(mission_text_box, Buffer, -1.0, 0);
		return;
	}
	if ((TPinballComponent *)ramp == caller)
	{
		lite56->MessageField = lite56->MessageField - 1;
		if (lite56->MessageField)
		{
			MissionControl(MC_ControlMissionStarted, caller);
		}
		else
		{
			int addedScore;
			COMP_MESSAGE(lite317, MC_TLightResetAndTurnOff, 0.0);
			lite198->MessageField = 1;
			MissionControl(MC_ControlMissionComplete, NULL);
			TTextBox_Display(mission_text_box, pb_get_rc_string(Msg_STRING212), 4.0, 0);
			addedScore = SpecialAddScore(500000, 1);
			ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING179), (long)addedScore);
			if (!AddRankProgress(6))
			{
				TTextBox_Display(mission_text_box, Buffer, 8.0, 0);
				TSound_Play(soundwave9, NULL, "LaunchTrainingController");
			}
		}
	}
}

static void MaelstromController(int code, TPinballComponent *caller)
{
	char Buffer[64];

	if (code != MC_ControlCollision)
	{
		if (code == MC_ControlMissionComplete)
		{
			lite56->MessageField = 3;
			COMP_MESSAGE(lite303, MC_TLightFlasherStartTimed, 0.0);
			COMP_MESSAGE(lite309, MC_TLightFlasherStartTimed, 0.0);
			COMP_MESSAGE(lite315, MC_TLightFlasherStartTimed, 0.0);
		}
		else if (code != MC_ControlMissionStarted)
		{
			return;
		}
		ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING249), lite56->MessageField);
		TTextBox_Display(mission_text_box, Buffer, -1.0, 0);
		return;
	}
	if ((TPinballComponent *)target1 == caller
		|| (TPinballComponent *)target2 == caller
		|| (TPinballComponent *)target3 == caller
		|| (TPinballComponent *)target6 == caller
		|| (TPinballComponent *)target5 == caller
		|| (TPinballComponent *)target4 == caller
		|| (TPinballComponent *)target9 == caller
		|| (TPinballComponent *)target8 == caller
		|| (TPinballComponent *)target7 == caller)
	{
		lite56->MessageField = lite56->MessageField - 1;
		if (lite56->MessageField)
		{
			MissionControl(MC_ControlMissionStarted, caller);
		}
		else
		{
			COMP_MESSAGE(lite303, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(lite309, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(lite315, MC_TLightResetAndTurnOff, 0.0);
			lite198->MessageField = 25;
			MissionControl(MC_ControlMissionComplete, NULL);
		}
	}
}

static void MaelstromPartEightController(int code, TPinballComponent *caller)
{
	char Buffer[64];

	if (code != MC_ControlCollision)
	{
		if (code == MC_ControlMissionComplete)
		{
			COMP_MESSAGE(lite130, MC_TLightResetAndTurnOn, 0.0);
			COMP_MESSAGE(lite304, MC_TLightFlasherStartTimed, 0.0);
		}
		else if (code != MC_ControlMissionStarted)
		{
			return;
		}
		TTextBox_Display(mission_text_box, pb_get_rc_string(Msg_STRING256), -1.0, 0);
		return;
	}
	if ((TPinballComponent *)kickout2 == caller)
	{
		int addedScore;
		COMP_MESSAGE(lite304, MC_TLightResetAndTurnOff, 0.0);
		COMP_MESSAGE(lite130, MC_TLightResetAndTurnOff, 0.0);
		lite198->MessageField = 1;
		MissionControl(MC_ControlMissionComplete, NULL);
		addedScore = SpecialAddScore(5000000, 1);
		ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING179), (long)addedScore);
		TTextBox_Display(info_text_box, pb_get_rc_string(Msg_STRING149), 4.0, 0);
		if (!AddRankProgress(18))
		{
			TTextBox_Display(mission_text_box, Buffer, 8.0, 0);
			TSound_Play(soundwave9, NULL, "MaelstromPartEightController");
		}
	}
}

static void MaelstromPartFiveController(int code, TPinballComponent *caller)
{
	if (code != MC_ControlCollision)
	{
		if (code == MC_ControlMissionComplete)
		{
			COMP_MESSAGE(lite317, MC_TLightFlasherStartTimed, 0.0);
		}
		else if (code != MC_ControlMissionStarted)
		{
			return;
		}
		TTextBox_Display(mission_text_box, pb_get_rc_string(Msg_STRING253), -1.0, 0);
		return;
	}
	if ((TPinballComponent *)ramp == caller)
	{
		COMP_MESSAGE(lite317, MC_TLightResetAndTurnOff, 0.0);
		lite198->MessageField = 29;
		MissionControl(MC_ControlMissionComplete, NULL);
	}
}

static void MaelstromPartFourController(int code, TPinballComponent *caller)
{
	if (code != MC_ControlCollision)
	{
		if (code == MC_ControlMissionComplete)
		{
			lite56->MessageField = 0;
			COMP_MESSAGE(lite318, MC_TLightFlasherStartTimed, 0.0);
		}
		else if (code != MC_ControlMissionStarted)
		{
			return;
		}
		TTextBox_Display(mission_text_box, pb_get_rc_string(Msg_STRING252), -1.0, 0);
		return;
	}
	if ((TPinballComponent *)roll184 == caller)
	{
		COMP_MESSAGE(lite318, MC_TLightResetAndTurnOff, 0.0);
		lite198->MessageField = 28;
		MissionControl(MC_ControlMissionComplete, NULL);
	}
}

static void MaelstromPartSevenController(int code, TPinballComponent *caller)
{
	if (code != MC_ControlCollision)
	{
		if (code == MC_ControlMissionComplete)
		{
			AdvanceWormHoleDestination(1);
			COMP_MESSAGE(sink1, MC_TSinkUnknown7, 0.0);
			COMP_MESSAGE(sink2, MC_TSinkUnknown7, 0.0);
			COMP_MESSAGE(sink3, MC_TSinkUnknown7, 0.0);
		}
		else if (code != MC_ControlMissionStarted)
		{
			return;
		}
		TTextBox_Display(mission_text_box, pb_get_rc_string(Msg_STRING255), -1.0, 0);
		return;
	}
	if ((TPinballComponent *)sink1 == caller
		|| (TPinballComponent *)sink2 == caller
		|| (TPinballComponent *)sink3 == caller)
	{
		lite198->MessageField = 31;
		MissionControl(MC_ControlMissionComplete, NULL);
	}
}

static void MaelstromPartSixController(int code, TPinballComponent *caller)
{
	if (code != MC_ControlCollision)
	{
		if (code == MC_ControlMissionComplete)
		{
			COMP_MESSAGE(lite20, MC_TLightResetAndTurnOn, 0.0);
			COMP_MESSAGE(lite19, MC_TLightResetAndTurnOn, 0.0);
			COMP_MESSAGE(lite305, MC_TLightFlasherStartTimed, 0.0);
			COMP_MESSAGE(lite312, MC_TLightFlasherStartTimed, 0.0);
		}
		else if (code != MC_ControlMissionStarted)
		{
			return;
		}
		TTextBox_Display(mission_text_box, pb_get_rc_string(Msg_STRING254), -1.0, 0);
		return;
	}
	if ((TPinballComponent *)flag1 == caller || (TPinballComponent *)flag2 == caller)
	{
		COMP_MESSAGE(lite305, MC_TLightResetAndTurnOff, 0.0);
		COMP_MESSAGE(lite312, MC_TLightResetAndTurnOff, 0.0);
		lite198->MessageField = 30;
		MissionControl(MC_ControlMissionComplete, NULL);
		COMP_MESSAGE(lite20, MC_TLightResetAndTurnOff, 0.0);
		COMP_MESSAGE(lite19, MC_TLightResetAndTurnOff, 0.0);
	}
}

static void MaelstromPartThreeController(int code, TPinballComponent *caller)
{
	char Buffer[64];

	if (code != MC_ControlCollision)
	{
		if (code == MC_ControlMissionComplete)
		{
			lite56->MessageField = 5;
			COMP_MESSAGE(lite301, MC_TLightFlasherStartTimed, 0.0);
			COMP_MESSAGE(lite302, MC_TLightFlasherStartTimed, 0.0);
			COMP_MESSAGE(lite307, MC_TLightFlasherStartTimed, 0.0);
			COMP_MESSAGE(lite316, MC_TLightFlasherStartTimed, 0.0);
			COMP_MESSAGE(lite320, MC_TLightFlasherStartTimed, 0.0);
			COMP_MESSAGE(lite321, MC_TLightFlasherStartTimed, 0.0);
		}
		else if (code != MC_ControlMissionStarted)
		{
			return;
		}
		ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING251), lite56->MessageField);
		TTextBox_Display(mission_text_box, Buffer, -1.0, 0);
		return;
	}
	if ((TPinballComponent *)roll3 == caller
		|| (TPinballComponent *)roll2 == caller
		|| (TPinballComponent *)roll1 == caller
		|| (TPinballComponent *)roll112 == caller
		|| (TPinballComponent *)roll111 == caller
		|| (TPinballComponent *)roll110 == caller
		|| (TPinballComponent *)roll4 == caller
		|| (TPinballComponent *)roll8 == caller
		|| (TPinballComponent *)roll6 == caller
		|| (TPinballComponent *)roll7 == caller
		|| (TPinballComponent *)roll5 == caller)
	{
		lite56->MessageField = lite56->MessageField - 1;
		if (lite56->MessageField)
		{
			MissionControl(MC_ControlMissionStarted, caller);
		}
		else
		{
			COMP_MESSAGE(lite301, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(lite302, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(lite307, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(lite316, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(lite320, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(lite321, MC_TLightResetAndTurnOff, 0.0);
			lite198->MessageField = 27;
			MissionControl(MC_ControlMissionComplete, NULL);
		}
	}
}

static void MaelstromPartTwoController(int code, TPinballComponent *caller)
{
	char Buffer[64];

	if (code != MC_ControlCollision)
	{
		if (code == MC_ControlMissionComplete)
		{
			lite56->MessageField = 3;
			COMP_MESSAGE(lite306, MC_TLightFlasherStartTimed, 0.0);
			COMP_MESSAGE(lite308, MC_TLightFlasherStartTimed, 0.0);
			COMP_MESSAGE(lite310, MC_TLightFlasherStartTimed, 0.0);
			COMP_MESSAGE(lite313, MC_TLightFlasherStartTimed, 0.0);
			COMP_MESSAGE(lite319, MC_TLightFlasherStartTimed, 0.0);
		}
		else if (code != MC_ControlMissionStarted)
		{
			return;
		}
		ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING250), lite56->MessageField);
		TTextBox_Display(mission_text_box, Buffer, -1.0, 0);
		return;
	}
	if ((TPinballComponent *)target10 == caller
		|| (TPinballComponent *)target11 == caller
		|| (TPinballComponent *)target12 == caller
		|| (TPinballComponent *)target13 == caller
		|| (TPinballComponent *)target14 == caller
		|| (TPinballComponent *)target15 == caller
		|| (TPinballComponent *)target16 == caller
		|| (TPinballComponent *)target17 == caller
		|| (TPinballComponent *)target18 == caller
		|| (TPinballComponent *)target19 == caller
		|| (TPinballComponent *)target20 == caller
		|| (TPinballComponent *)target21 == caller
		|| (TPinballComponent *)target22 == caller)
	{
		lite56->MessageField = lite56->MessageField - 1;
		if (lite56->MessageField)
		{
			MissionControl(MC_ControlMissionStarted, caller);
		}
		else
		{
			COMP_MESSAGE(lite306, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(lite308, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(lite310, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(lite313, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(lite319, MC_TLightResetAndTurnOff, 0.0);
			lite198->MessageField = 26;
			MissionControl(MC_ControlMissionComplete, NULL);
		}
	}
}

static void PracticeMissionController(int code, TPinballComponent *caller)
{
	char Buffer[64];

	if (code != MC_ControlCollision)
	{
		if (code == MC_ControlMissionComplete)
		{
			COMP_MESSAGE(lite308, MC_TLightFlasherStartTimed, 0.0);
			COMP_MESSAGE(lite311, MC_TLightFlasherStartTimed, 0.0);
			lite56->MessageField = 8;
		}
		else if (code != MC_ControlMissionStarted)
		{
			return;
		}
		ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING208), lite56->MessageField);
		TTextBox_Display(mission_text_box, Buffer, -1.0, 0);
		return;
	}

	if ((TPinballComponent *)bump1 == caller
		|| (TPinballComponent *)bump2 == caller
		|| (TPinballComponent *)bump3 == caller
		|| (TPinballComponent *)bump4 == caller)
	{
		lite56->MessageField = lite56->MessageField - 1;
		if (lite56->MessageField)
		{
			MissionControl(MC_ControlMissionStarted, caller);
		}
		else
		{
			int addedScore;
			COMP_MESSAGE(lite308, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(lite311, MC_TLightResetAndTurnOff, 0.0);
			lite198->MessageField = 1;
			MissionControl(MC_ControlMissionComplete, NULL);
			TTextBox_Display(mission_text_box, pb_get_rc_string(Msg_STRING209), 4.0, 0);
			addedScore = SpecialAddScore(500000, 1);
			ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING179), (long)addedScore);
			if (!AddRankProgress(6))
			{
				TTextBox_Display(mission_text_box, Buffer, 8.0, 0);
				TSound_Play(soundwave9, NULL, "PracticeMissionController");
			}
		}
	}
}

static void ReconnaissanceController(int code, TPinballComponent *caller)
{
	char Buffer[64];

	if (code != MC_ControlCollision)
	{
		if (code == MC_ControlMissionComplete)
		{
			lite56->MessageField = 15;
			COMP_MESSAGE(lite301, MC_TLightFlasherStartTimed, 0.0);
			COMP_MESSAGE(lite302, MC_TLightFlasherStartTimed, 0.0);
			COMP_MESSAGE(lite307, MC_TLightFlasherStartTimed, 0.0);
			COMP_MESSAGE(lite316, MC_TLightFlasherStartTimed, 0.0);
			COMP_MESSAGE(lite320, MC_TLightFlasherStartTimed, 0.0);
			COMP_MESSAGE(lite321, MC_TLightFlasherStartTimed, 0.0);
		}
		else if (code != MC_ControlMissionStarted)
		{
			return;
		}
		ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING235), lite56->MessageField);
		TTextBox_Display(mission_text_box, Buffer, -1.0, 0);
		return;
	}
	if ((TPinballComponent *)roll3 == caller
		|| (TPinballComponent *)roll2 == caller
		|| (TPinballComponent *)roll1 == caller
		|| (TPinballComponent *)roll112 == caller
		|| (TPinballComponent *)roll111 == caller
		|| (TPinballComponent *)roll110 == caller
		|| (TPinballComponent *)roll4 == caller
		|| (TPinballComponent *)roll8 == caller
		|| (TPinballComponent *)roll6 == caller
		|| (TPinballComponent *)roll7 == caller
		|| (TPinballComponent *)roll5 == caller)
	{
		lite56->MessageField = lite56->MessageField - 1;
		if (lite56->MessageField)
		{
			MissionControl(MC_ControlMissionStarted, NULL);
		}
		else
		{
			int addedScore;
			COMP_MESSAGE(lite301, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(lite302, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(lite307, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(lite316, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(lite320, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(lite321, MC_TLightResetAndTurnOff, 0.0);
			lite198->MessageField = 1;
			MissionControl(MC_ControlMissionComplete, NULL);
			TTextBox_Display(mission_text_box, pb_get_rc_string(Msg_STRING237), 4.0, 0);
			addedScore = SpecialAddScore(1250000, 1);
			ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING179), (long)addedScore);
			if (!AddRankProgress(9))
			{
				TTextBox_Display(mission_text_box, Buffer, 8.0, 0);
				TSound_Play(soundwave9, NULL, "ReconnaissanceController");
			}
		}
	}
}

static void ReentryTrainingController(int code, TPinballComponent *caller)
{
	char Buffer[64];

	if (code != MC_ControlCollision)
	{
		if (code == MC_ControlMissionComplete)
		{
			lite56->MessageField = 3;
			COMP_MESSAGE(l_trek_lights, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(l_trek_lights, MC_TLightGroupOffsetAnimFwd, 0.2f);
			COMP_MESSAGE(l_trek_lights, MC_TLightGroupAnimationBackward, 0.2f);
			COMP_MESSAGE(r_trek_lights, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(r_trek_lights, MC_TLightGroupOffsetAnimFwd, 0.2f);
			COMP_MESSAGE(r_trek_lights, MC_TLightGroupAnimationBackward, 0.2f);
			COMP_MESSAGE(lite307, MC_TLightFlasherStartTimed, 0.0);
		}
		else if (code != MC_ControlMissionStarted)
		{
			return;
		}
		ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING213), lite56->MessageField);
		TTextBox_Display(mission_text_box, Buffer, -1.0, 0);
		return;
	}
	if ((TPinballComponent *)roll3 == caller
		|| (TPinballComponent *)roll2 == caller
		|| (TPinballComponent *)roll1 == caller)
	{
		lite56->MessageField = lite56->MessageField - 1;
		if (lite56->MessageField)
		{
			MissionControl(MC_ControlMissionStarted, caller);
		}
		else
		{
			int addedScore;
			COMP_MESSAGE(lite307, MC_TLightResetAndTurnOff, 0.0);
			lite198->MessageField = 1;
			MissionControl(MC_ControlMissionComplete, NULL);
			TTextBox_Display(mission_text_box, pb_get_rc_string(Msg_STRING214), 4.0, 0);
			addedScore = SpecialAddScore(500000, 1);
			ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING179), (long)addedScore);
			if (!AddRankProgress(6))
			{
				TTextBox_Display(mission_text_box, Buffer, 8.0, 0);
				TSound_Play(soundwave9, NULL, "ReentryTrainingController");
			}
		}
	}
}

static void RescueMissionController(int code, TPinballComponent *caller)
{
	char Buffer[64];

	switch (code)
	{
	case MC_ControlCollision:
		{
			int addedScore;
			if ((TPinballComponent *)target1 == caller
				|| (TPinballComponent *)target2 == caller
				|| (TPinballComponent *)target3 == caller)
			{
				MissionControl(MC_ControlMissionStarted, caller);
				return;
			}
			if ((TPinballComponent *)kickout2 != caller || !TLight_light_on(lite20))
				return;
			lite56->MessageField = lite56->MessageField - 1;
			if (lite56->MessageField)
			{
				MissionControl(MC_ControlMissionStarted, caller);
				return;
			}
			if (TLight_light_on(lite303))
				COMP_MESSAGE(lite303, MC_TLightResetAndTurnOff, 0.0);
			if (TLight_light_on(lite304))
				COMP_MESSAGE(lite304, MC_TLightResetAndTurnOff, 0.0);
			lite198->MessageField = 1;
			MissionControl(MC_ControlMissionComplete, NULL);
			TTextBox_Display(mission_text_box, pb_get_rc_string(Msg_STRING230), 4.0, 0);
			addedScore = SpecialAddScore(750000, 1);
			ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING179), (long)addedScore);
			if (!AddRankProgress(7))
			{
				TTextBox_Display(mission_text_box, Buffer, 8.0, 0);
				TSound_Play(soundwave9, NULL, "RescueMissionController");
			}
			break;
		}
	case MC_ControlMissionComplete:
		COMP_MESSAGE(lite20, MC_TLightResetAndTurnOff, 0.0);
		COMP_MESSAGE(lite19, MC_TLightResetAndTurnOff, 0.0);
		lite56->MessageField = 1;
		break;
	case MC_ControlMissionStarted:
		if (TLight_light_on(lite20))
		{
			TTextBox_Display(mission_text_box, pb_get_rc_string(Msg_STRING229), -1.0, 0);
			if (TLight_light_on(lite303))
				COMP_MESSAGE(lite303, MC_TLightResetAndTurnOff, 0.0);
			if (!TLight_light_on(lite304))
			{
				COMP_MESSAGE(lite304, MC_TLightFlasherStartTimed, 0.0);
			}
		}
		else
		{
			TTextBox_Display(mission_text_box, pb_get_rc_string(Msg_STRING228), -1.0, 0);
			if (TLight_light_on(lite304))
				COMP_MESSAGE(lite304, MC_TLightResetAndTurnOff, 0.0);
			if (!TLight_light_on(lite303))
			{
				COMP_MESSAGE(lite303, MC_TLightFlasherStartTimed, 0.0);
			}
		}
		break;
	default:
		break;
	}
}

static void SatelliteController(int code, TPinballComponent *caller)
{
	char Buffer[64];

	if (code != MC_ControlCollision)
	{
		if (code == MC_ControlMissionComplete)
		{
			lite56->MessageField = 3;
			COMP_MESSAGE(lite308, MC_TLightFlasherStartTimed, 0.0);
		}
		else if (code != MC_ControlMissionStarted)
		{
			return;
		}
		ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING233), lite56->MessageField);
		TTextBox_Display(mission_text_box, Buffer, -1.0, 0);
		return;
	}
	if ((TPinballComponent *)bump4 == caller)
	{
		lite56->MessageField = lite56->MessageField - 1;
		if (lite56->MessageField)
		{
			MissionControl(MC_ControlMissionStarted, caller);
		}
		else
		{
			int addedScore;
			COMP_MESSAGE(lite308, MC_TLightResetAndTurnOff, 0.0);
			lite198->MessageField = 1;
			MissionControl(MC_ControlMissionComplete, NULL);
			TTextBox_Display(mission_text_box, pb_get_rc_string(Msg_STRING234), 4.0, 0);
			addedScore = SpecialAddScore(1250000, 1);
			ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING179), (long)addedScore);
			if (!AddRankProgress(9))
			{
				TTextBox_Display(mission_text_box, Buffer, 8.0, 0);
				TSound_Play(soundwave9, NULL, "SatelliteController");
			}
		}
	}
}

static void ScienceMissionController(int code, TPinballComponent *caller)
{
	char Buffer[64];

	if (code != MC_ControlCollision)
	{
		if (code == MC_ControlMissionComplete)
		{
			lite56->MessageField = 9;
			target1->MessageField = 0;
			COMP_MESSAGE(target1, MC_TPopupTargetEnable, 0.0);
			target2->MessageField = 0;
			COMP_MESSAGE(target2, MC_TPopupTargetEnable, 0.0);
			target3->MessageField = 0;
			COMP_MESSAGE(target3, MC_TPopupTargetEnable, 0.0);
			target6->MessageField = 0;
			COMP_MESSAGE(target6, MC_TPopupTargetEnable, 0.0);
			target5->MessageField = 0;
			COMP_MESSAGE(target5, MC_TPopupTargetEnable, 0.0);
			target4->MessageField = 0;
			COMP_MESSAGE(target4, MC_TPopupTargetEnable, 0.0);
			target9->MessageField = 0;
			COMP_MESSAGE(target9, MC_TPopupTargetEnable, 0.0);
			target8->MessageField = 0;
			COMP_MESSAGE(target8, MC_TPopupTargetEnable, 0.0);
			target7->MessageField = 0;
			COMP_MESSAGE(target7, MC_TPopupTargetEnable, 0.0);
			COMP_MESSAGE(lite303, MC_TLightFlasherStartTimed, 0.0);
			COMP_MESSAGE(lite309, MC_TLightFlasherStartTimed, 0.0);
			COMP_MESSAGE(lite315, MC_TLightFlasherStartTimed, 0.0);
		}
		else if (code != MC_ControlMissionStarted)
		{
			return;
		}
		ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING215), lite56->MessageField);
		TTextBox_Display(mission_text_box, Buffer, -1.0, 0);
		return;
	}
	if ((TPinballComponent *)target1 == caller
		|| (TPinballComponent *)target2 == caller
		|| (TPinballComponent *)target3 == caller
		|| (TPinballComponent *)target6 == caller
		|| (TPinballComponent *)target5 == caller
		|| (TPinballComponent *)target4 == caller
		|| (TPinballComponent *)target9 == caller
		|| (TPinballComponent *)target8 == caller
		|| (TPinballComponent *)target7 == caller)
	{
		lite56->MessageField = lite56->MessageField - 1;
		if (lite56->MessageField)
		{
			MissionControl(MC_ControlMissionStarted, caller);
		}
		else
		{
			int addedScore;
			COMP_MESSAGE(lite303, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(lite309, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(lite315, MC_TLightResetAndTurnOff, 0.0);
			lite198->MessageField = 1;
			MissionControl(MC_ControlMissionComplete, NULL);
			TTextBox_Display(mission_text_box, pb_get_rc_string(Msg_STRING216), 4.0, 0);
			addedScore = SpecialAddScore(750000, 1);
			ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING179), (long)addedScore);
			if (!AddRankProgress(9))
			{
				TTextBox_Display(mission_text_box, Buffer, 8.0, 0);
				TSound_Play(soundwave9, NULL, "ScienceMissionController");
			}
		}
	}
}

static void SecretMissionGreenController(int code, TPinballComponent *caller)
{
	char Buffer[64];

	if (code != MC_ControlCollision)
	{
		const char *v2;
		if (code == MC_ControlMissionComplete)
		{
			COMP_MESSAGE(lite6, MC_TLightResetAndTurnOn, 0.0);
			COMP_MESSAGE(lite2, MC_TLightSetOnStateBmpIndex, 1.0);
			COMP_MESSAGE(lite2, MC_TLightResetAndTurnOn, 0.0);
			COMP_MESSAGE(lite2, MC_TLightFlasherStartTimed, 0.0);
		}
		else if (code != MC_ControlMissionStarted)
		{
			return;
		}
		v2 = pb_get_rc_string(Msg_STRING245);
		TTextBox_Display(mission_text_box, v2, -1.0, 0);
		return;
	}
	if ((TPinballComponent *)sink2 == caller)
	{
		int addedScore;
		lite198->MessageField = 1;
		MissionControl(MC_ControlMissionComplete, NULL);
		TTextBox_Display(mission_text_box, pb_get_rc_string(Msg_STRING246), 4.0, 0);
		addedScore = SpecialAddScore(1500000, 1);
		ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING179), (long)addedScore);
		if (!AddRankProgress(10))
		{
			TTextBox_Display(mission_text_box, Buffer, 8.0, 0);
			TSound_Play(soundwave9, NULL, "SecretMissionGreenController");
		}
	}
}

static void SecretMissionRedController(int code, TPinballComponent *caller)
{
	if (code != MC_ControlCollision)
	{
		if (code == MC_ControlMissionComplete)
		{
			COMP_MESSAGE(lite5, MC_TLightResetAndTurnOn, 0.0);
			COMP_MESSAGE(lite4, MC_TLightSetOnStateBmpIndex, 2.0);
			COMP_MESSAGE(lite4, MC_TLightResetAndTurnOn, 0.0);
			COMP_MESSAGE(lite4, MC_TLightFlasherStartTimed, 0.0);
		}
		else if (code != MC_ControlMissionStarted)
		{
			return;
		}
		TTextBox_Display(mission_text_box, pb_get_rc_string(Msg_STRING244), -1.0, 0);
		return;
	}
	if ((TPinballComponent *)sink1 == caller)
	{
		lite198->MessageField = 23;
		MissionControl(MC_ControlMissionComplete, NULL);
	}
}

static void SecretMissionYellowController(int code, TPinballComponent *caller)
{
	if (code != MC_ControlCollision)
	{
		if (code == MC_ControlMissionComplete)
		{
			COMP_MESSAGE(worm_hole_lights, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(bsink_arrow_lights, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(bsink_arrow_lights, MC_TLightSetMessageField, 0.0);
			COMP_MESSAGE(lite110, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(lite7, MC_TLightResetAndTurnOn, 0.0);
			COMP_MESSAGE(lite3, MC_TLightSetOnStateBmpIndex, 0.0);
			COMP_MESSAGE(lite3, MC_TLightResetAndTurnOn, 0.0);
			COMP_MESSAGE(lite3, MC_TLightFlasherStartTimed, 0.0);
		}
		else if (code != MC_ControlMissionStarted)
		{
			return;
		}
		TTextBox_Display(mission_text_box, pb_get_rc_string(Msg_STRING243), -1.0, 0);
		return;
	}
	if ((TPinballComponent *)sink3 == caller)
	{
		lite198->MessageField = 22;
		MissionControl(MC_ControlMissionComplete, NULL);
	}
}

static void SelectMissionController(int code, TPinballComponent *caller)
{
	char Buffer[64];

	switch (code)
	{
	case MC_TLightGroupToggleSplitIndex:
	case MC_TLightGroupCountdownEnded:
		if ((TPinballComponent *)fuel_bargraph != caller)
			return;
		MissionControl(MC_ControlMissionStarted, caller);
		return;
	case MC_ControlCollision:
		{
			int missionLevel = 0;
			int missionId;
			int activeCount;
			if ((TPinballComponent *)target13 == caller)
				missionLevel = 1;
			if ((TPinballComponent *)target14 == caller)
				missionLevel = 2;
			if ((TPinballComponent *)target15 == caller)
				missionLevel = 3;
			if (!missionLevel)
			{
				if ((TPinballComponent *)ramp == caller
					&& TLight_light_on(lite56)
					&& COMP_MESSAGE(fuel_bargraph, MC_TLightGroupGetOnCount, 0.0))
				{
					int scoreId;
					int score;
					int addedScore;
					COMP_MESSAGE(lite56, MC_TLightResetAndTurnOff, 0.0);
					COMP_MESSAGE(lite198, MC_TLightResetAndTurnOn, 0.0);
					COMP_MESSAGE(outer_circle, MC_TLightGroupAnimationBackward, -1.0);
					if (TLight_light_on(lite317))
						COMP_MESSAGE(lite317, MC_TLightResetAndTurnOff, 0.0);
					if (TLight_light_on(lite318))
						COMP_MESSAGE(lite318, MC_TLightResetAndTurnOff, 0.0);
					if (TLight_light_on(lite319))
						COMP_MESSAGE(lite319, MC_TLightResetAndTurnOff, 0.0);
					lite198->MessageField = lite56->MessageField;
					scoreId = lite56->MessageField - 2;
					MissionControl(MC_ControlMissionComplete, NULL);
					score = !pb_FullTiltMode ? control_mission_select_scores[scoreId] : 100000;
					addedScore = SpecialAddScore(score, 0);
					ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING178), (long)addedScore);
					TTextBox_Display(mission_text_box, Buffer, 4.0, 0);
					midi_play_track(MidiTracks_Track2, 1);
				}
				return;
			}

			if (lite101->MessageField == 7)
			{
				lite101->MessageField = 0;
				missionLevel = 4;
			}

			activeCount = COMP_MESSAGE(middle_circle, MC_TLightGroupGetOnCount, 0.0);
			switch (activeCount)
			{
			case 1:
				switch (missionLevel)
				{
				case 1:
					missionId = 3;
					break;
				case 2:
					missionId = 4;
					break;
				case 3:
					missionId = 2;
					break;
				default:
					missionId = 5;
					break;
				}
				break;
			case 2:
			case 3:
				switch (missionLevel)
				{
				case 1:
					missionId = 9;
					break;
				case 2:
					missionId = 11;
					break;
				case 3:
					missionId = 10;
					break;
				default:
					missionId = 16;
					break;
				}
				break;
			case 4:
			case 5:
				switch (missionLevel)
				{
				case 1:
					missionId = 6;
					break;
				case 2:
					missionId = 8;
					break;
				case 3:
					missionId = 7;
					break;
				default:
					missionId = 15;
					break;
				}
				break;
			case 6:
			case 7:
				switch (missionLevel)
				{
				case 1:
					missionId = 12;
					break;
				case 2:
					missionId = 13;
					break;
				case 3:
					missionId = 14;
					break;
				default:
					missionId = 17;
					break;
				}
				break;
			case 8:
			case 9:
				switch (missionLevel)
				{
				case 1:
					missionId = 15;
					break;
				case 2:
					missionId = 16;
					break;
				case 3:
					missionId = 17;
					break;
				default:
					missionId = 18;
					break;
				}
				break;
			default:
				return;
			}
			lite56->MessageField = missionId;
			COMP_MESSAGE(lite56, MC_TLightFlashTimedThenStayOn, 2.0);
			COMP_MESSAGE(lite198, MC_TLightFlasherStart, 0.0);
			MissionControl(MC_ControlMissionStarted, caller);
			return;
		}
	case MC_ControlMissionComplete:
		midi_play_track(MidiTracks_Track1, 0);
		COMP_MESSAGE(lite198, MC_TLightResetAndTurnOff, 0.0);
		COMP_MESSAGE(outer_circle, MC_TLightGroupReset, 0.0);
		COMP_MESSAGE(ramp_tgt_lights, MC_TLightResetAndTurnOff, 0.0);
		lite56->MessageField = 0;
		lite101->MessageField = 0;
		COMP_MESSAGE(l_trek_lights, MC_TLightGroupReset, 0.0);
		COMP_MESSAGE(l_trek_lights, MC_TLightResetAndTurnOff, 0.0);
		COMP_MESSAGE(r_trek_lights, MC_TLightGroupReset, 0.0);
		COMP_MESSAGE(r_trek_lights, MC_TLightResetAndTurnOff, 0.0);
		COMP_MESSAGE(goal_lights, MC_TLightResetAndTurnOff, 0.0);
		COMP_MESSAGE(worm_hole_lights, MC_TLightResetAndTurnOff, 0.0);
		COMP_MESSAGE(bsink_arrow_lights, MC_TLightResetAndTurnOff, 0.0);
		break;
	case MC_ControlMissionStarted:
		break;
	default:
		return;
	}

	if (COMP_MESSAGE(fuel_bargraph, MC_TLightGroupGetOnCount, 0.0))
	{
		if (TLight_light_on(lite56) && lite56->MessageField >= 2)
		{
			const char *missionText = pb_get_rc_string(control_MissionRcArray[lite56->MessageField - 2]);
			ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING207), missionText);
			TTextBox_Display(mission_text_box, Buffer, -1.0, 0);
			if (TLight_light_on(lite318))
				COMP_MESSAGE(lite318, MC_TLightResetAndTurnOff, 0.0);
			if (TLight_light_on(lite319))
				COMP_MESSAGE(lite319, MC_TLightResetAndTurnOff, 0.0);
			if (!TLight_light_on(lite317))
				COMP_MESSAGE(lite317, MC_TLightFlasherStartTimed, 0.0);
		}
		else
		{
			TTextBox_Display(mission_text_box, pb_get_rc_string(Msg_STRING205), -1.0, 0);
			if (TLight_light_on(lite317))
				COMP_MESSAGE(lite317, MC_TLightResetAndTurnOff, 0.0);
			if (TLight_light_on(lite318))
				COMP_MESSAGE(lite318, MC_TLightResetAndTurnOff, 0.0);
			if (!TLight_light_on(lite319))
			{
				COMP_MESSAGE(lite319, MC_TLightFlasherStartTimed, 0.0);
			}
		}
	}
	else
	{
		TTextBox_Display(mission_text_box, pb_get_rc_string(Msg_STRING206), -1.0, 0);
		if (TLight_light_on(lite317))
			COMP_MESSAGE(lite317, MC_TLightResetAndTurnOff, 0.0);
		if (TLight_light_on(lite319))
			COMP_MESSAGE(lite319, MC_TLightResetAndTurnOff, 0.0);
		if (!TLight_light_on(lite318))
		{
			COMP_MESSAGE(lite318, MC_TLightFlasherStartTimed, 0.0);
		}
	}
}

static void SpaceRadiationController(int code, TPinballComponent *caller)
{
	char Buffer[64];

	if (code == MC_ControlCollision)
	{
		if ((TPinballComponent *)target16 == caller
			|| (TPinballComponent *)target17 == caller
			|| (TPinballComponent *)target18 == caller)
		{
			if (lite104->MessageField == 7)
			{
				lite104->MessageField = 15;
				COMP_MESSAGE(bsink_arrow_lights, MC_TLightFlasherStartTimed, 0.0);
				COMP_MESSAGE(lite313, MC_TLightResetAndTurnOff, 0.0);
				MissionControl(MC_ControlMissionStarted, caller);
				AdvanceWormHoleDestination(1);
			}
		}
		else if (((TPinballComponent *)sink1 == caller
				|| (TPinballComponent *)sink2 == caller
				|| (TPinballComponent *)sink3 == caller)
			&& lite104->MessageField == 15)
		{
			int addedScore;
			lite198->MessageField = 1;
			MissionControl(MC_ControlMissionComplete, NULL);
			TTextBox_Display(mission_text_box, pb_get_rc_string(Msg_STRING222), 4.0, 0);
			addedScore = SpecialAddScore(1000000, 1);
			ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING179), (long)addedScore);
			if (!AddRankProgress(8))
			{
				TTextBox_Display(mission_text_box, Buffer, 8.0, 0);
				TSound_Play(soundwave9, NULL, "SpaceRadiationController");
			}
		}
	}
	else
	{
		if (code == MC_ControlMissionComplete)
		{
			COMP_MESSAGE(lchute_tgt_lights, MC_TLightResetAndTurnOff, 0.0);
			lite104->MessageField = 0;
			COMP_MESSAGE(lite313, MC_TLightFlasherStartTimed, 0.0);
		}
		else if (code == MC_ControlMissionStarted)
		{
			const char* text;
			if (lite104->MessageField == 15)
				text = pb_get_rc_string(Msg_STRING221);
			else
				text = pb_get_rc_string(Msg_STRING276);
			TTextBox_Display(mission_text_box, text, -1.0, 0);
		}
	}
}

static void StrayCometController(int code, TPinballComponent *caller)
{
	char Buffer[64];

	if (code == MC_ControlCollision)
	{
		if ((TPinballComponent *)target19 == caller
			|| (TPinballComponent *)target20 == caller
			|| (TPinballComponent *)target21 == caller)
		{
			if (lite107->MessageField == 7)
			{
				COMP_MESSAGE(lite306, MC_TLightResetAndTurnOff, 0.0);
				COMP_MESSAGE(lite304, MC_TLightFlasherStartTimed, 0.0);
				lite107->MessageField = 15;
				MissionControl(MC_ControlMissionStarted, caller);
			}
		}
		else if ((TPinballComponent *)kickout2 == caller && lite107->MessageField == 15)
		{
			int addedScore;
			COMP_MESSAGE(lite304, MC_TLightResetAndTurnOff, 0.0);
			lite198->MessageField = 1;
			MissionControl(MC_ControlMissionComplete, NULL);
			TTextBox_Display(mission_text_box, pb_get_rc_string(Msg_STRING220), 4.0, 0);
			addedScore = SpecialAddScore(1000000, 1);
			ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING179), (long)addedScore);
			if (!AddRankProgress(8))
			{
				TTextBox_Display(mission_text_box, Buffer, 8.0, 0);
				TSound_Play(soundwave9, NULL, "StrayCometController");
			}
		}
	}
	else
	{
		if (code == MC_ControlMissionComplete)
		{
			COMP_MESSAGE(bpr_solotgt_lights, MC_TLightResetAndTurnOff, 0.0);
			lite107->MessageField = 0;
			COMP_MESSAGE(lite306, MC_TLightFlasherStartTimed, 0.0);
		}
		else if (code == MC_ControlMissionStarted)
		{
			const char* text;
			if (lite107->MessageField == 15)
				text = pb_get_rc_string(Msg_STRING219);
			else
				text = pb_get_rc_string(Msg_STRING218);
			TTextBox_Display(mission_text_box, text, -1.0, 0);
		}
	}
}

static void TimeWarpController(int code, TPinballComponent *caller)
{
	char Buffer[64];

	if (code != MC_ControlCollision)
	{
		if (code == MC_ControlMissionComplete)
		{
			lite56->MessageField = 25;
			COMP_MESSAGE(lite300, MC_TLightFlasherStartTimed, 0.0);
			COMP_MESSAGE(lite322, MC_TLightFlasherStartTimed, 0.0);
		}
		else if (code != MC_ControlMissionStarted)
		{
			return;
		}
		ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING247), lite56->MessageField);
		TTextBox_Display(mission_text_box, Buffer, -1.0, 0);
		return;
	}
	if ((TPinballComponent *)rebo1 == caller
		|| (TPinballComponent *)rebo2 == caller
		|| (TPinballComponent *)rebo3 == caller
		|| (TPinballComponent *)rebo4 == caller)
	{
		lite56->MessageField = lite56->MessageField - 1;
		if (lite56->MessageField)
		{
			MissionControl(MC_ControlMissionStarted, caller);
		}
		else
		{
			COMP_MESSAGE(lite300, MC_TLightResetAndTurnOff, 0.0);
			COMP_MESSAGE(lite322, MC_TLightResetAndTurnOff, 0.0);
			lite198->MessageField = 24;
			MissionControl(MC_ControlMissionComplete, NULL);
		}
	}
}

static void TimeWarpPartTwoController(int code, TPinballComponent *caller)
{
	char Buffer[64];

	if (code != MC_ControlCollision)
	{
		if (code == MC_ControlMissionComplete)
		{
			COMP_MESSAGE(lite55, MC_TLightFlasherStartTimed, -1.0);
			COMP_MESSAGE(lite26, MC_TLightFlasherStartTimed, -1.0);
			COMP_MESSAGE(lite304, MC_TLightFlasherStartTimed, 0.0);
			COMP_MESSAGE(lite317, MC_TLightFlasherStartTimed, 0.0);
		}
		else if (code != MC_ControlMissionStarted)
		{
			return;
		}
		TTextBox_Display(mission_text_box, pb_get_rc_string(Msg_STRING248), -1.0, 0);
		return;
	}
	if ((TPinballComponent *)kickout2 == caller)
	{
		TTextBox_Display(mission_text_box, pb_get_rc_string(Msg_STRING148), 4.0, 0);
		if (COMP_MESSAGE(middle_circle, MC_TLightGroupGetOnCount, 0.0) > 1)
		{
			int rank;
			COMP_MESSAGE(middle_circle, MC_TLightGroupOffsetAnimBack, 5.0);
			rank = COMP_MESSAGE(middle_circle, MC_TLightGroupGetOnCount, 0.0);
			ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING274), pb_get_rc_string(control_RankRcArray[rank - 1]));
			TTextBox_Display(mission_text_box, Buffer, 8.0, 0);
		}
	}
	else
	{
		if ((TPinballComponent *)ramp != caller)
			return;
		TTextBox_Display(mission_text_box, pb_get_rc_string(Msg_STRING147), 4.0, 0);
		if (COMP_MESSAGE(middle_circle, MC_TLightGroupGetOnCount, 0.0) < 9)
		{
			int rank = COMP_MESSAGE(middle_circle, MC_TLightGroupGetOnCount, 0.0);
			COMP_MESSAGE(middle_circle, MC_TLightGroupResetAndTurnOn, 5.0);
			ctl_snprintf(Buffer, sizeof Buffer, pb_get_rc_string(Msg_STRING273), pb_get_rc_string(control_RankRcArray[rank]));
		}
		if (!AddRankProgress(12))
		{
			TTextBox_Display(mission_text_box, Buffer, 8.0, 0);
			TSound_Play(soundwave10, NULL, "TimeWarpPartTwoController");
		}
	}
	SpecialAddScore(2000000, 0);
	COMP_MESSAGE(lite55, MC_TLightResetAndTurnOff, 0.0);
	COMP_MESSAGE(lite26, MC_TLightResetAndTurnOff, 0.0);
	COMP_MESSAGE(lite304, MC_TLightResetAndTurnOff, 0.0);
	COMP_MESSAGE(lite317, MC_TLightResetAndTurnOff, 0.0);
	lite198->MessageField = 1;
	MissionControl(MC_ControlMissionComplete, NULL);
	/* SpecialAddScore sets the score dirty flag. So next tick it will be redrawn. */
}

static void UnselectMissionController(int code, TPinballComponent *caller)
{
	(void)code;
	(void)caller;
	lite198->MessageField = 1;
	MissionControl(MC_ControlMissionComplete, NULL);
}

static void WaitingDeploymentController(int code, TPinballComponent *caller)
{
	switch (code)
	{
	case MC_ControlCollision:
		if ((TPinballComponent *)oneway4 == caller || (TPinballComponent *)oneway10 == caller)
		{
			lite198->MessageField = 1;
			MissionControl(MC_ControlMissionComplete, NULL);
		}
		break;
	case MC_ControlMissionComplete:
		TTextBox_Clear(mission_text_box, 0);
		control_waiting_deployment_flag = 0;
		midi_play_track(MidiTracks_Track1, 0);
		break;
	case MC_ControlMissionStarted:
		TTextBox_Display(mission_text_box, pb_get_rc_string(Msg_STRING151), -1.0, 0);
		break;
	default:
		break;
	}
}
