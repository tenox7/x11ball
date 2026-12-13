/* types.h - the typedef of every struct of the game, once. ANSI C89.

   C89 forbids a typedef twice, so all headers get their struct names from
   here, and define the struct body with "struct X { ... };" only. */

#ifndef TYPES_H
#define TYPES_H

#include "util.h"

/* maths.h */
typedef struct vector2 vector2;
typedef struct vector3 vector3;
typedef struct vector2i vector2i;
typedef struct rectangle_type rectangle_type;
typedef struct circle_type circle_type;
typedef struct ray_type ray_type;
typedef struct line_type line_type;
typedef struct wall_point_type wall_point_type;
typedef struct ramp_plane_type ramp_plane_type;
typedef struct RectF RectF;

/* proj.h */
typedef struct vector_type4 vector_type4;
typedef struct mat4_row_major mat4_row_major;

/* gdrv.h, zdrv.h, render.h */
typedef struct gdrv_bitmap8 gdrv_bitmap8;
typedef struct zmap_header_type zmap_header_type;
typedef struct render_sprite render_sprite;
typedef struct render_rect render_rect;

/* grpdata.h, partman.h, loader.h */
typedef struct EntryData EntryData;
typedef struct GroupData GroupData;
typedef struct DatFile DatFile;
typedef struct datFileHeader datFileHeader;
typedef struct dat8BitBmpHeader dat8BitBmpHeader;
typedef struct dat16BitBmpHeader dat16BitBmpHeader;
typedef struct errorMsg errorMsg;
typedef struct soundListStruct soundListStruct;
typedef struct visualKickerStruct visualKickerStruct;
typedef struct SpriteData SpriteData;
typedef struct SpriteDataList SpriteDataList;
typedef struct visualStruct visualStruct;

/* score.h, timer.h, highscor.h, fullscrn.h, sound.h, options.h */
typedef struct scoreStruct scoreStruct;
typedef struct score_msg_font_type score_msg_font_type;
typedef struct timer_struct timer_struct;
typedef struct high_score_struct high_score_struct;
typedef struct high_score_entry high_score_entry;
typedef struct resolution_info resolution_info;
typedef struct WaveSample WaveSample;
typedef struct ChannelInfo ChannelInfo;
typedef struct GameInput GameInput;
typedef struct ControlOption ControlOption;
typedef struct optionsStruct optionsStruct;

/* control.h */
typedef struct component_tag component_tag;
typedef struct component_control component_control;
typedef struct component_info component_info;

/* The virtual function tables. */
typedef struct component_vtbl component_vtbl;
typedef struct edge_vtbl edge_vtbl;

/* The TPinballComponent classes. */
typedef struct TPinballComponent TPinballComponent;
typedef struct TCollisionComponent TCollisionComponent;
typedef struct TPinballTable TPinballTable;
typedef struct score_struct_super score_struct_super;
typedef struct TTableLayer TTableLayer;
typedef struct TBall TBall;
typedef struct TBlocker TBlocker;
typedef struct TBumper TBumper;
typedef struct TBumper_player_backup TBumper_player_backup;
typedef struct TComponentGroup TComponentGroup;
typedef struct TDemo TDemo;
typedef struct TDrain TDrain;
typedef struct TFlagSpinner TFlagSpinner;
typedef struct TFlipper TFlipper;
typedef struct TGate TGate;
typedef struct THole THole;
typedef struct TKickback TKickback;
typedef struct TKickout TKickout;
typedef struct TLight TLight;
typedef struct TLight_player_backup TLight_player_backup;
typedef struct TLightBargraph TLightBargraph;
typedef struct TLightGroup TLightGroup;
typedef struct TLightGroup_player_backup TLightGroup_player_backup;
typedef struct TLightRollover TLightRollover;
typedef struct TOneway TOneway;
typedef struct TPlunger TPlunger;
typedef struct TPopupTarget TPopupTarget;
typedef struct TRamp TRamp;
typedef struct TRollover TRollover;
typedef struct TSink TSink;
typedef struct TSoloTarget TSoloTarget;
typedef struct TSound TSound;
typedef struct TTextBox TTextBox;
typedef struct TTimer TTimer;
typedef struct TTripwire TTripwire;
typedef struct TWall TWall;

/* The TEdgeSegment classes, and the classes that are not components. */
typedef struct TEdgeSegment TEdgeSegment;
typedef struct TCircle TCircle;
typedef struct TLine TLine;
typedef struct TFlipperEdge TFlipperEdge;
typedef struct TEdgeBox TEdgeBox;
typedef struct TEdgeManager TEdgeManager;
typedef struct field_effect_type field_effect_type;
typedef struct TTextBoxMessage TTextBoxMessage;

#endif
