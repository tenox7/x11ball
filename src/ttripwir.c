/* ttripwir.c - TTripwire: a rollover without a sprite. Converted from TTripwire.cpp of SpaceCadetPinball. */

#include "ttripwir.h"
#include "control.h"
#include "loader.h"
#include "tball.h"
#include "tpbtable.h"

const component_vtbl TTripwire_vtbl =
{
	KIND_TTripwire,
	1,
	TCollisionComponent_destroy,
	TRollover_Message,
	TCollisionComponent_port_draw,
	TPinballComponent_get_coords,
	TTripwire_Collision,
	TCollisionComponent_FieldEffect,
	NULL
};

TTripwire *TTripwire_new(TPinballTable *table, int groupIndex)
{
	TTripwire *self = (TTripwire *)xcalloc(sizeof(TTripwire));
	TTripwire_init(self, table, groupIndex);
	return self;
}

void TTripwire_init(TTripwire *self, TPinballTable *table, int groupIndex)
{
	TRollover_init_base((TRollover *)self, table, groupIndex, 1);
	self->vt = &TTripwire_vtbl;
}

void TTripwire_Collision(TCollisionComponent *comp, TBall *ball, vector2 *nextPosition, vector2 *direction,
                         float distance, TEdgeSegment *edge)
{
	TTripwire *self = (TTripwire *)comp;
	(void)direction;

	ball->Position.X = nextPosition->X;
	ball->Position.Y = nextPosition->Y;
	ball->RayMaxDistance -= distance;
	TBall_not_again(ball, edge);
	if (!self->PinballTable->TiltLockFlag)
	{
		loader_play_sound(self->SoftHitSoundId, (TPinballComponent *)ball, "TTripwire");
		control_handler(MC_ControlCollision, (TPinballComponent *)self);
	}
}
