/* tgate.c - TGate: a gate that opens and closes. Converted from TGate.cpp of SpaceCadetPinball. */

#include "tgate.h"
#include "control.h"
#include "loader.h"
#include "render.h"

const component_vtbl TGate_vtbl =
{
	KIND_TGate,
	1,
	TCollisionComponent_destroy,
	TGate_Message,
	TCollisionComponent_port_draw,
	TPinballComponent_get_coords,
	TCollisionComponent_Collision,
	TCollisionComponent_FieldEffect,
	NULL
};

TGate *TGate_new(TPinballTable *table, int groupIndex)
{
	TGate *self = (TGate *)xcalloc(sizeof(TGate));
	TGate_init(self, table, groupIndex);
	return self;
}

void TGate_init(TGate *self, TPinballTable *table, int groupIndex)
{
	visualStruct visual;

	TCollisionComponent_init((TCollisionComponent *)self, table, groupIndex, 1);
	self->vt = &TGate_vtbl;

	memset(&visual, 0, sizeof(visual));

	loader_query_visual(groupIndex, 0, &visual);
	self->SoundIndex4 = visual.SoundIndex4;
	self->SoundIndex3 = visual.SoundIndex3;
	self->ActiveFlag = 1;
	TPinballComponent_SpriteSet((TPinballComponent *)self, 0);
	control_handler(MC_Reset, (TPinballComponent *)self);
}

int TGate_Message(TPinballComponent *comp, int code, float value)
{
	TGate *self = (TGate *)comp;
	(void)value;

	switch (code)
	{
	case MC_TGateDisable:
		self->ActiveFlag = 0;
		TPinballComponent_SpriteSet((TPinballComponent *)self, -1);
		loader_play_sound(self->SoundIndex3, (TPinballComponent *)self, "TGate1");
		break;
	case MC_Reset:
	case MC_TGateEnable:
		self->ActiveFlag = 1;
		TPinballComponent_SpriteSet((TPinballComponent *)self, 0);
		if (code == MC_TGateEnable)
			loader_play_sound(self->SoundIndex4, (TPinballComponent *)self, "TGate2");
		break;
	default: break;
	}

	control_handler(code, (TPinballComponent *)self);
	return 0;
}
