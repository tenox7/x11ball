/* tedgeseg.h - TEdgeSegment, the base of the collision edges (TCircle,
   TLine, TFlipperEdge, and the edge part of TBall), and its virtual
   function table. ANSI C89. From TEdgeSegment.h / TEdgeSegment.cpp. */

#ifndef TEDGESEG_H
#define TEDGESEG_H

#include "tpbcomp.h"

enum wall_type
{
	wall_type_Circle = 0,
	wall_type_Line = 1
};

/* The virtual functions of the TEdgeSegment hierarchy. Each class has
   "const edge_vtbl Class_vtbl = { ... };" (TBall: TBall_edge_vtbl). A slot
   function takes TEdgeSegment *self and casts it to its own class (TBall:
   BALL_FROM_EDGE(self)). EdgeCollision, place_in_grid and
   FindCollisionDistance are pure virtual in C++: TEdgeSegment has no vtbl. */
struct edge_vtbl
{
	int kind; /* KIND_TCircle, KIND_TLine, KIND_TFlipperEdge, KIND_TBall */
	/* ~Class(): the destructor body, then the destroy of the base class.
	   It does not free the struct. */
	void (*destroy)(TEdgeSegment *self);
	void (*EdgeCollision)(TEdgeSegment *self, TBall *ball, float distance);
	void (*port_draw)(TEdgeSegment *self);
	void (*place_in_grid)(TEdgeSegment *self, RectF *aabb);
	float (*FindCollisionDistance)(TEdgeSegment *self, const ray_type *ray);
};

/* Virtual calls. edge is evaluated twice. For a TBall, give &ball->EdgeSeg. */
#define EDGE_COLLISION(edge, ball, distance) \
	((edge)->vt->EdgeCollision((TEdgeSegment *)(edge), (ball), (distance)))
#define EDGE_PORT_DRAW(edge) \
	((edge)->vt->port_draw((TEdgeSegment *)(edge)))
#define EDGE_PLACE_IN_GRID(edge, aabb) \
	((edge)->vt->place_in_grid((TEdgeSegment *)(edge), (aabb)))
#define EDGE_FIND_COLLISION_DISTANCE(edge, ray) \
	((edge)->vt->FindCollisionDistance((TEdgeSegment *)(edge), (ray)))

/* delete edge: vt->destroy, then free. NULL does nothing. Never for the
   EdgeSeg of a TBall (it is not a block of its own). */
void edge_free(TEdgeSegment *edge);
#define edge_delete(edge) edge_free((TEdgeSegment *)(edge))

/* The fields of TEdgeSegment; TCircle, TLine and TFlipperEdge start with
   them. WallValue is void * as in C++ (install_wall stores a size_t in it). */
#define TEDGESEGMENT_FIELDS \
	const edge_vtbl *vt; \
	TCollisionComponent *CollisionComponent; \
	char *ActiveFlagPtr; \
	char ProcessedFlag; \
	void *WallValue; \
	unsigned int CollisionGroup;

struct TEdgeSegment
{
	TEDGESEGMENT_FIELDS
};

/* TEdgeSegment(collComp, activeFlag, collisionGroup). It sets vt to NULL;
   the init of the derived class sets it. WallValue starts as NULL. */
void TEdgeSegment_init(TEdgeSegment *self, TCollisionComponent *collComp, char *activeFlag,
                       unsigned int collisionGroup);
/* The slot functions of the base class: ~TEdgeSegment() = default, and
   port_draw. */
void TEdgeSegment_destroy(TEdgeSegment *self);
void TEdgeSegment_port_draw(TEdgeSegment *self);
/* static TEdgeSegment::install_wall */
TEdgeSegment *TEdgeSegment_install_wall(float *floatArr, TCollisionComponent *collComp, char *activeFlagPtr,
                                        unsigned int collisionGroup, float offset, size_t wallValue);

#endif
