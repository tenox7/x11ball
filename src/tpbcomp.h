/* tpbcomp.h - TPinballComponent, the base of all table components, its
   virtual function table, the message codes and the class kinds. ANSI C89.
   From TPinballComponent.h / TPinballComponent.cpp. */

#ifndef TPBCOMP_H
#define TPBCOMP_H

#include "maths.h"

/* enum class MessageCode: MessageCode::X is MC_X. Values < 1000 are private
   codes, with a different meaning for each component; 1000 and up apply to
   all components. Some values are the same (TFlipperExtend == TLightTurnOn).
   Names shortened to 31 characters are marked with the C++ name. */
enum MessageCode
{
	MC_TFlipperNull = 0,
	MC_TFlipperExtend = 1,
	MC_TFlipperRetract = 2,

	MC_TLightTurnOff = 0,
	MC_TLightTurnOn = 1,
	MC_TLightGetLightOnFlag = 2,
	MC_TLightGetFlasherOnFlag = 3,
	MC_TLightFlasherStart = 4,
	MC_TLightApplyMultDelay = 5,
	MC_TLightApplyDelay = 6,
	MC_TLightFlasherStartTimed = 7,
	MC_TLightTurnOffTimed = 8,
	MC_TLightTurnOnTimed = 9,
	MC_TLightSetOnStateBmpIndex = 11,
	MC_TLightIncOnStateBmpIndex = 12,
	MC_TLightDecOnStateBmpIndex = 13,
	MC_TLightResetTimed = 14,
	MC_TLightFlashTimedThenStayOn = 15,  /* TLightFlasherStartTimedThenStayOn */
	MC_TLightFlashTimedThenStayOff = 16, /* TLightFlasherStartTimedThenStayOff */
	MC_TLightToggleValue = 17,
	MC_TLightResetAndToggleValue = 18,
	MC_TLightResetAndTurnOn = 19,
	MC_TLightResetAndTurnOff = 20,
	MC_TLightToggle = 21,
	MC_TLightResetAndToggle = 22,
	MC_TLightSetMessageField = 23,
	MC_TLightFtTmpOverrideOn = -24,
	MC_TLightFtTmpOverrideOff = -25,
	MC_TLightFtResetOverride = -26,

	MC_TLightGroupNull = 0,
	MC_TLightGroupStepBackward = 24,
	MC_TLightGroupStepForward = 25,
	MC_TLightGroupAnimationBackward = 26,
	MC_TLightGroupAnimationForward = 27,
	MC_TLightGroupLightShowAnim = 28,     /* TLightGroupLightShowAnimation */
	MC_TLightGroupGameOverAnimation = 29,
	MC_TLightGroupRandomAnimSat = 30,     /* TLightGroupRandomAnimationSaturation */
	MC_TLightGroupRandomAnimDesat = 31,   /* TLightGroupRandomAnimationDesaturation */
	MC_TLightGroupOffsetAnimFwd = 32,     /* TLightGroupOffsetAnimationForward */
	MC_TLightGroupOffsetAnimBack = 33,    /* TLightGroupOffsetAnimationBackward */
	MC_TLightGroupReset = 34,
	MC_TLightGroupTurnOnAtIndex = 35,
	MC_TLightGroupTurnOffAtIndex = 36,
	MC_TLightGroupGetOnCount = 37,
	MC_TLightGroupGetLightCount = 38,
	MC_TLightGroupGetMessage2 = 39,
	MC_TLightGroupGetAnimationFlag = 40,
	MC_TLightGroupResetAndTurnOn = 41,
	MC_TLightGroupResetAndTurnOff = 42,
	MC_TLightGroupRestartNotifyTmr = 43,  /* TLightGroupRestartNotifyTimer */
	MC_TLightGroupFlashWhenOn = 44,
	MC_TLightGroupToggleSplitIndex = 45,
	MC_TLightGroupStartFlasher = 46,
	MC_TLightGroupCountdownEnded = 47,

	MC_TBumperSetBmpIndex = 11,
	MC_TBumperIncBmpIndex = 12,
	MC_TBumperDecBmpIndex = 13,

	MC_TCompGroupResetNotifyTimer = 48,   /* TComponentGroupResetNotifyTimer */

	MC_TPopupTargetDisable = 49,
	MC_TPopupTargetEnable = 50,

	MC_TBlockerDisable = 51,
	MC_TBlockerEnable = 52,
	MC_TBlockerRestartTimeout = 59,

	MC_TGateDisable = 53,
	MC_TGateEnable = 54,

	MC_TKickoutRestartTimer = 55,

	MC_TSinkUnknown7 = 7,
	MC_TSinkResetTimer = 56,

	MC_TSoloTargetDisable = 49,
	MC_TSoloTargetEnable = 50,

	MC_TTimerResetTimer = 59,

	MC_ControlBallCaptured = 57,
	MC_ControlBallReleased = 58,
	MC_ControlTimerExpired = 60,
	MC_ControlNotifyTimerExpired = 61,
	MC_ControlSpinnerLoopReset = 62,
	MC_ControlCollision = 63,
	MC_ControlEnableMultiplier = 64,
	MC_ControlDisableMultiplier = 65,
	MC_ControlMissionComplete = 66,
	MC_ControlMissionStarted = 67,

	MC_LeftFlipperInputPressed = 1000,
	MC_LeftFlipperInputReleased = 1001,
	MC_RightFlipperInputPressed = 1002,
	MC_RightFlipperInputReleased = 1003,
	MC_PlungerInputPressed = 1004,
	MC_PlungerInputReleased = 1005,
	MC_Pause = 1008,
	MC_Resume = 1009,
	MC_LooseFocus = 1010,
	MC_SetTiltLock = 1011,
	MC_ClearTiltLock = 1012,
	MC_StartGamePlayer1 = 1013,
	MC_NewGame = 1014,
	MC_PlungerFeedBall = 1015,
	MC_PlungerStartFeedTimer = 1016,
	MC_PlungerLaunchBall = 1017,
	MC_PlungerRelaunchBall = 1018,
	MC_PlayerChanged = 1020,
	MC_SwitchToNextPlayer = 1021,
	MC_GameOver = 1022,
	MC_Reset = 1024
};

/* The class of an object, for dynamic_cast: one value per class of both
   hierarchies (TPinballComponent and TEdgeSegment). component_vtbl.kind and
   edge_vtbl.kind hold it. TBall has both: its component table and its edge
   table both have KIND_TBall. */
enum ClassKind
{
	KIND_TPinballComponent = 0, /* base class, no instance */
	KIND_TCollisionComponent,   /* base class, no instance */
	KIND_TPinballTable,
	KIND_TTableLayer,
	KIND_TBall,
	KIND_TBlocker,
	KIND_TBumper,
	KIND_TComponentGroup,
	KIND_TDemo,
	KIND_TDrain,
	KIND_TFlagSpinner,
	KIND_TFlipper,
	KIND_TGate,
	KIND_THole,
	KIND_TKickback,
	KIND_TKickout,
	KIND_TLight,
	KIND_TLightBargraph,
	KIND_TLightGroup,
	KIND_TLightRollover,
	KIND_TOneway,
	KIND_TPlunger,
	KIND_TPopupTarget,
	KIND_TRamp,
	KIND_TRollover,
	KIND_TSink,
	KIND_TSoloTarget,
	KIND_TSound,
	KIND_TTextBox,
	KIND_TTimer,
	KIND_TTripwire,
	KIND_TWall,
	KIND_TEdgeSegment,          /* base class, no instance */
	KIND_TCircle,
	KIND_TLine,
	KIND_TFlipperEdge,
	KIND_COUNT
};

/* The virtual functions of the TPinballComponent hierarchy. Each class has
   "const component_vtbl Class_vtbl = { ... };" in its .c file, in this
   order; a slot that the class does not override holds the function of
   the nearest base class. Collision and FieldEffect are NULL in classes
   that do not derive from TCollisionComponent, Reset is NULL in classes
   that do not derive from TLightGroup.
   A function that fills a slot takes the pointer type of the slot (for
   example TPinballComponent *self) and casts it to its own class. */
struct component_vtbl
{
	int kind;         /* KIND_ of the class */
	int is_collision; /* 1: the class derives from TCollisionComponent */
	/* ~Class(): the destructor body, then the destroy of the base class.
	   It does not free the struct. */
	void (*destroy)(TPinballComponent *self);
	int (*Message)(TPinballComponent *self, int code, float value);
	void (*port_draw)(TPinballComponent *self);
	vector2 (*get_coordinates)(TPinballComponent *self);
	/* TCollisionComponent */
	void (*Collision)(TCollisionComponent *self, TBall *ball, vector2 *nextPosition, vector2 *direction,
	                  float distance, TEdgeSegment *edge);
	int (*FieldEffect)(TCollisionComponent *self, TBall *ball, vector2 *vecDst);
	/* TLightGroup */
	void (*Reset)(TLightGroup *self);
};

/* Virtual calls. comp is evaluated twice: give a variable or an expression
   without side effects. comp can point to any component class. */
#define COMP_MESSAGE(comp, code, value) \
	((comp)->vt->Message((TPinballComponent *)(comp), (code), (value)))
#define COMP_PORT_DRAW(comp) \
	((comp)->vt->port_draw((TPinballComponent *)(comp)))
#define COMP_GET_COORDINATES(comp) \
	((comp)->vt->get_coordinates((TPinballComponent *)(comp)))
#define COMP_COLLISION(comp, ball, nextPosition, direction, distance, edge) \
	((comp)->vt->Collision((TCollisionComponent *)(comp), (ball), (nextPosition), (direction), (distance), (edge)))
#define COMP_FIELD_EFFECT(comp, ball, vecDst) \
	((comp)->vt->FieldEffect((TCollisionComponent *)(comp), (ball), (vecDst)))
#define COMP_RESET(comp) \
	((comp)->vt->Reset((TLightGroup *)(comp)))

/* 1 when kind is baseKind or a class derived from it
   (kind_derives(KIND_TLightBargraph, KIND_TLightGroup) is 1). */
int kind_derives(int kind, int baseKind);
/* dynamic_cast test: comp is not NULL and its class is kind or derives from
   it. kind KIND_TCollisionComponent tests vt->is_collision. */
int comp_is_kind(const TPinballComponent *comp, int kind);
/* dynamic_cast<Type *>(comp): NULL when comp is NULL or of another class.
   comp is evaluated twice. */
#define COMP_AS(comp, KIND, Type) \
	(comp_is_kind((const TPinballComponent *)(comp), (KIND)) ? (Type *)(comp) : (Type *)NULL)

/* delete comp: vt->destroy, then free. NULL does nothing. */
void comp_free(TPinballComponent *comp);
#define comp_delete(comp) comp_free((TPinballComponent *)(comp))

/* The fields of TPinballComponent. Every component class starts with them,
   so a pointer to any component casts to TPinballComponent *.
   VisualPosNormX and VisualPosNormY are private in C++. */
#define TPINBALLCOMPONENT_FIELDS \
	const component_vtbl *vt; \
	char UnusedBaseFlag; \
	char ActiveFlag; \
	int MessageField; \
	char *GroupName; \
	component_control *Control; \
	int GroupIndex; \
	render_sprite *RenderSprite; \
	TPinballTable *PinballTable; \
	SpriteDataList *ListBitmap; /* std::vector<SpriteData> *; NULL: none */ \
	float VisualPosNormX; \
	float VisualPosNormY;

struct TPinballComponent
{
	TPINBALLCOMPONENT_FIELDS
};

/* TPinballComponent(table, groupIndex, loadVisuals). There is no _new: the
   class is only a base. Its vtbl is for the time its init runs (as in
   C++, where a virtual call in a base constructor goes to the base). */
extern const component_vtbl TPinballComponent_vtbl;
void TPinballComponent_init(TPinballComponent *self, TPinballTable *table, int groupIndex, int loadVisuals);
/* The slot functions of the base class. */
void TPinballComponent_destroy(TPinballComponent *self);
int TPinballComponent_Message(TPinballComponent *self, int code, float value);
void TPinballComponent_port_draw(TPinballComponent *self);
vector2 TPinballComponent_get_coords(TPinballComponent *self); /* get_coordinates */
/* Non-virtual methods. */
int TPinballComponent_get_scoring(const TPinballComponent *self, unsigned int index);
void TPinballComponent_SpriteSet(const TPinballComponent *self, int index);
void TPinballComponent_SpriteSetBall(const TPinballComponent *self, int index, vector2i pos, float depth);

#endif
