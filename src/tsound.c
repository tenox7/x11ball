/* tsound.c - TSound: a sound of the table. Converted from TSound.cpp of SpaceCadetPinball. */

#include "tsound.h"
#include "loader.h"

const component_vtbl TSound_vtbl =
{
	KIND_TSound,
	0,
	TPinballComponent_destroy,
	TPinballComponent_Message,
	TPinballComponent_port_draw,
	TPinballComponent_get_coords,
	NULL,
	NULL,
	NULL
};

TSound *TSound_new(TPinballTable *table, int groupIndex)
{
	TSound *self = (TSound *)xcalloc(sizeof(TSound));
	TSound_init(self, table, groupIndex);
	return self;
}

void TSound_init(TSound *self, TPinballTable *table, int groupIndex)
{
	visualStruct visual;

	TPinballComponent_init((TPinballComponent *)self, table, groupIndex, 1);
	self->vt = &TSound_vtbl;

	memset(&visual, 0, sizeof(visual));
	loader_query_visual(groupIndex, 0, &visual);
	self->SoundIndex = visual.SoundIndex4;
}

float TSound_Play(TSound *self, TPinballComponent *soundSource, const char *info)
{
	return loader_play_sound(self->SoundIndex, soundSource, info);
}
