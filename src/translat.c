/* translat.c - the texts of the game, English only. Converted from
   translations.cpp of SpaceCadetPinball. */

#include "translat.h"

/* The English text of each Msg, in the order of enum Msg. */
static const char *const translations_English[] =
{
	"Replay Awarded", /* Msg_STRING101 */
	"Ball Locked", /* Msg_STRING102 */
	"Center Post\n%ld", /* Msg_STRING103 */
	"Bonus Awarded\n%ld", /* Msg_STRING104 */
	"Bonus Activated", /* Msg_STRING105 */
	"Weapons Upgraded", /* Msg_STRING106 */
	"Engine Upgraded", /* Msg_STRING107 */
	"Bonus up 1 Million", /* Msg_STRING108 */
	"Extra Ball Available\n%ld", /* Msg_STRING109 */
	"Extra Ball", /* Msg_STRING110 */
	"Reflex Shot Award\n%ld", /* Msg_STRING111 */
	"Final Battle Won", /* Msg_STRING112 */
	"Hyperspace Bonus\n%ld", /* Msg_STRING113 */
	"Hyperspace Bonus Available", /* Msg_STRING114 */
	"Jackpot Awarded\n%ld", /* Msg_STRING115 */
	"Jackpot Activated", /* Msg_STRING116 */
	"Multiball", /* Msg_STRING117 */
	"Ramp Bonus Awarded", /* Msg_STRING118 */
	"Light Added", /* Msg_STRING119 */
	"Ramp Bonus On", /* Msg_STRING120 */
	"Light Reset Off", /* Msg_STRING121 */
	"Skill Shot\n%ld", /* Msg_STRING122 */
	"Game Paused\nF3 to Resume", /* Msg_STRING123 */
	"Continue Play", /* Msg_STRING124 */
	"F2 Starts New Game", /* Msg_STRING125 */
	"Careful...", /* Msg_STRING126 */
	"Player 1", /* Msg_STRING127 */
	"Player 2", /* Msg_STRING128 */
	"Player 3", /* Msg_STRING129 */
	"Player 4", /* Msg_STRING130 */
	"Demo\nPlayer 1", /* Msg_STRING131 */
	"Demo\nPlayer 2", /* Msg_STRING132 */
	"Demo\nPlayer 3", /* Msg_STRING133 */
	"Demo\nPlayer 4", /* Msg_STRING134 */
	"Game Over", /* Msg_STRING135 */
	"TILT!", /* Msg_STRING136 */
	"X11BALL", /* Msg_STRING139 */
	"Clear High Scores?", /* Msg_STRING141 */
	"Confirm", /* Msg_STRING142 */
	"Warning:", /* Msg_STRING144 */
	"Ship Re-Fueled", /* Msg_STRING145 */
	"Gravity Well", /* Msg_STRING146 */
	"Time Warp Forward", /* Msg_STRING147 */
	"Time Warp Backward", /* Msg_STRING148 */
	"Maelstrom!", /* Msg_STRING149 */
	"Wormhole", /* Msg_STRING150 */
	"Awaiting Deployment", /* Msg_STRING151 */
	"Flags Upgraded", /* Msg_STRING152 */
	"Bonus Hold", /* Msg_STRING153 */
	"Level One Commendation", /* Msg_STRING154 */
	"Level Two Commendation", /* Msg_STRING155 */
	"Level Three Commendation", /* Msg_STRING156 */
	"Field Multiplier 2x", /* Msg_STRING157 */
	"Field Multiplier 3x", /* Msg_STRING158 */
	"Field Multiplier 5x", /* Msg_STRING159 */
	"Field Multiplier 10x", /* Msg_STRING160 */
	"Target Practice", /* Msg_STRING161 */
	"Launch Training", /* Msg_STRING162 */
	"Re-Entry Training", /* Msg_STRING163 */
	"Science", /* Msg_STRING164 */
	"Stray Comet", /* Msg_STRING165 */
	"Black Hole", /* Msg_STRING166 */
	"Space Radiation", /* Msg_STRING167 */
	"Bug Hunt", /* Msg_STRING168 */
	"Alien Menace", /* Msg_STRING169 */
	"Rescue", /* Msg_STRING170 */
	"Satellite Retrieval", /* Msg_STRING171 */
	"Recon", /* Msg_STRING172 */
	"Doomsday Machine", /* Msg_STRING173 */
	"Cosmic Plague", /* Msg_STRING174 */
	"Secret", /* Msg_STRING175 */
	"Time Warp", /* Msg_STRING176 */
	"Maelstrom", /* Msg_STRING177 */
	"Mission Accepted\n%ld", /* Msg_STRING178 */
	"Mission Completed\n%ld", /* Msg_STRING179 */
	"%s Mission Selected", /* Msg_STRING180 */
	"Black Hole\n%ld", /* Msg_STRING181 */
	"Gravity Normalized\n%ld", /* Msg_STRING182 */
	"Gravity Well\n%ld", /* Msg_STRING183 */
	"Promotion to %s", /* Msg_STRING184 */
	"Cadet", /* Msg_STRING185 */
	"Ensign", /* Msg_STRING186 */
	"Lieutenant", /* Msg_STRING187 */
	"Captain", /* Msg_STRING188 */
	"Lt Commander", /* Msg_STRING189 */
	"Commander", /* Msg_STRING190 */
	"Commodore", /* Msg_STRING191 */
	"Admiral", /* Msg_STRING192 */
	"Fleet Admiral", /* Msg_STRING193 */
	"Wormhole Opened", /* Msg_STRING194 */
	"Crash Bonus\n%ld", /* Msg_STRING195 */
	"Replay Ball", /* Msg_STRING196 */
	"Re-Deploy", /* Msg_STRING197 */
	"Player 1 Shoot Again", /* Msg_STRING198 */
	"Player 2 Shoot Again", /* Msg_STRING199 */
	"Player 3 Shoot Again", /* Msg_STRING200 */
	"Player 4 Shoot Again", /* Msg_STRING201 */
	"About X11BALL", /* Msg_STRING204 */
	"Hit Mission Targets To Select Mission", /* Msg_STRING205 */
	"Re-Fuel Ship", /* Msg_STRING206 */
	"Launch Ramp To Accept %s Mission", /* Msg_STRING207 */
	"Attack Bumpers Hits\nLeft: %d", /* Msg_STRING208 */
	"Target Training Passed", /* Msg_STRING209 */
	"Mission Aborted", /* Msg_STRING210 */
	"Launches Left: %d", /* Msg_STRING211 */
	"Launch Training Passed", /* Msg_STRING212 */
	"Re-Entries Left: %d", /* Msg_STRING213 */
	"Re-Entry Training Passed", /* Msg_STRING214 */
	"Drop Targets\nLeft: %d", /* Msg_STRING215 */
	"Science Mission Completed", /* Msg_STRING216 */
	"Warning -- Low Fuel", /* Msg_STRING217 */
	"Fill Right Hazard Banks", /* Msg_STRING218 */
	"Hyperspace Launch", /* Msg_STRING219 */
	"Comet Destroyed", /* Msg_STRING220 */
	"Enter Wormhole", /* Msg_STRING221 */
	"Radiation Eliminated", /* Msg_STRING222 */
	"Upgrade Launch Bumpers", /* Msg_STRING223 */
	"Enter Black Hole", /* Msg_STRING224 */
	"Black Hole Eliminated", /* Msg_STRING225 */
	"Targets\nLeft: %d", /* Msg_STRING226 */
	"Xenomorphs Destroyed", /* Msg_STRING227 */
	"Upgrade Flags", /* Msg_STRING228 */
	"Hyperspace Launch", /* Msg_STRING229 */
	"Survivors Rescued", /* Msg_STRING230 */
	"Aliens Repelled", /* Msg_STRING231 */
	"Hit Fuel Targets", /* Msg_STRING232 */
	"Remote Attack Bumper Hits\nLeft: %d", /* Msg_STRING233 */
	"Satellite Repaired", /* Msg_STRING234 */
	"Lane Passes\nLeft: %d", /* Msg_STRING235 */
	"Shoot Ball Up Fuel Chute", /* Msg_STRING236 */
	"Survey Complete", /* Msg_STRING237 */
	"Out Lane Passes\nLeft: %d", /* Msg_STRING238 */
	"Doomsday Machine Destroyed", /* Msg_STRING239 */
	"Roll Flags: %d", /* Msg_STRING240 */
	"Hit Space Warp Rollover", /* Msg_STRING241 */
	"Plague Eliminated", /* Msg_STRING242 */
	"Hit Yellow Wormhole", /* Msg_STRING243 */
	"Hit Red Wormhole", /* Msg_STRING244 */
	"Hit Green Wormhole", /* Msg_STRING245 */
	"Plans Recovered", /* Msg_STRING246 */
	"Rebound Hits\nLeft: %d", /* Msg_STRING247 */
	"Hit Hyperspace Chute or Launch Ramp", /* Msg_STRING248 */
	"Drop Target Hits\nLeft: %d", /* Msg_STRING249 */
	"Spot Target Hits\nLeft: %d", /* Msg_STRING250 */
	"Lanes Passes\nLeft: %d", /* Msg_STRING251 */
	"Shoot Ball Up Fuel Chute", /* Msg_STRING252 */
	"Hit Launch Ramp", /* Msg_STRING253 */
	"Hit Flags", /* Msg_STRING254 */
	"Hit Worm Hole", /* Msg_STRING255 */
	"Hyperspace Chute to end Maelstrom", /* Msg_STRING256 */
	"1 UseBitmapFont", /* Msg_TextBoxUseBitmapFont */
	"Error:", /* Msg_STRING270 */
	"Unable to find other tables.", /* Msg_STRING271 */
	"X11BALL\nSpace Cadet", /* Msg_STRING272 */
	"Promotion to %s", /* Msg_STRING273 */
	"Demotion to %s", /* Msg_STRING274 */
	"Upgrade Attack Bumpers", /* Msg_STRING275 */
	"Fill Left Hazard Banks", /* Msg_STRING276 */
	"HIGH SCORE", /* Msg_STRING277 */
	"Not enough memory to run X11BALL.", /* Msg_STRING279 */
	"Player 1's Score\n%ld", /* Msg_STRING280 */
	"Player 2's Score\n%ld", /* Msg_STRING281 */
	"Player 3's Score\n%ld", /* Msg_STRING282 */
	"Player 4's Score\n%ld", /* Msg_STRING283 */
	"High Score 1\n%ld", /* Msg_STRING284 */
	"High Score 2\n%ld", /* Msg_STRING285 */
	"High Score 3\n%ld", /* Msg_STRING286 */
	"High Score 4\n%ld", /* Msg_STRING287 */
	"High Score 5\n%ld", /* Msg_STRING288 */
	"Jackpot Doubled", /* Msg_ControlJackpotDoubled */
	"255 255 255   (R G B default font color)", /* Msg_TextBoxColor */
	"High Scores", /* Msg_HIGHSCORES_Caption */
	"OK", /* Msg_GenericOk */
	"Cancel", /* Msg_GenericCancel */
	"Clear", /* Msg_HIGHSCORES_Clear */
	"Name", /* Msg_HIGHSCORES_Name */
	"Score", /* Msg_HIGHSCORES_Score */
	"Rank", /* Msg_HIGHSCORES_Rank */
	"X11BALL: Player Controls", /* Msg_KEYMAPPER_Caption */
	"Left Flipper", /* Msg_KEYMAPPER_FlipperL */
	"Right Flipper", /* Msg_KEYMAPPER_FlipperR */
	"Plunger", /* Msg_KEYMAPPER_Plunger */
	"Left Table Bump", /* Msg_KEYMAPPER_BumpLeft */
	"Right Table Bump", /* Msg_KEYMAPPER_BumpRight */
	"Bottom Table Bump", /* Msg_KEYMAPPER_BumpBottom */
	"Default", /* Msg_KEYMAPPER_Default */
	"To change game controls, choose the control options you want, click the Arrow buttons to change specific keys, and then choose OK.", /* Msg_KEYMAPPER_Help1 */
	"To restore X11BALL to its original settings, choose Default, and then choose OK. To use the Arrow keys on the numeric keypad, make sure NUMLOCK is off.", /* Msg_KEYMAPPER_Help2 */
	"Control Options", /* Msg_KEYMAPPER_Groupbox1 */
	"Instructions", /* Msg_KEYMAPPER_Groupbox2 */
	"New Game", /* Msg_Menu1_New_Game */
	"About X11BALL", /* Msg_Menu1_About_Pinball */
	"High Scores...", /* Msg_Menu1_High_Scores */
	"Exit", /* Msg_Menu1_Exit */
	"Sounds", /* Msg_Menu1_Sounds */
	"Music", /* Msg_Menu1_Music */
	"Help Topics", /* Msg_Menu1_Help_Topics */
	"Launch Ball", /* Msg_Menu1_Launch_Ball */
	"Pause/Resume Game", /* Msg_Menu1_Pause_Resume_Game */
	"Full Screen", /* Msg_Menu1_Full_Screen */
	"Demo", /* Msg_Menu1_Demo */
	"Select Table", /* Msg_Menu1_Select_Table */
	"Player Controls...", /* Msg_Menu1_Player_Controls */
	"1 Player", /* Msg_Menu1_1Player */
	"2 Players", /* Msg_Menu1_2Players */
	"3 Players", /* Msg_Menu1_3Players */
	"4 Players", /* Msg_Menu1_4Players */
	"Uniform Scaling", /* Msg_Menu1_WindowUniformScale */
	"Game", /* Msg_Menu1_Game */
	"Options", /* Msg_Menu1_Options */
	"Select Players", /* Msg_Menu1_Select_Players */
	"Table Resolution", /* Msg_Menu1_Table_Resolution */
	"Help", /* Msg_Menu1_Help */
	"Show Menu", /* Msg_Menu1_ToggleShowMenu */
	"Use Maximum Resolution (640 x 480)", /* Msg_Menu1_MaxRes_640x480 */
	"Use Maximum Resolution (800 x 600)", /* Msg_Menu1_MaxRes_800x600 */
	"Use Maximum Resolution (1024 x 768)", /* Msg_Menu1_MaxRes_1024x768 */
};

/* The table must have one text for each Msg. */
typedef char translations_check[sizeof translations_English / sizeof translations_English[0] == Msg_Max ? 1 : -1];

const char *translations_GetTranslation(int id)
{
	if (id < Msg_Min || id >= Msg_Max)
		return "";
	return translations_English[id];
}
