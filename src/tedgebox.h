/* tedgebox.h - TEdgeBox: one box of the collision grid of TEdgeManager.
   ANSI C89. From TEdgeBox.h (no .cpp).

   A plain struct without functions. TEdgeManager allocates its BoxArray
   with xcalloc (a zeroed ptrvec is an empty list) and frees the two lists
   of each box (ptrvec_free) in its destroy. */

#ifndef TEDGEBOX_H
#define TEDGEBOX_H

#include "types.h"

struct TEdgeBox
{
	ptrvec EdgeList;  /* std::vector<TEdgeSegment *> */
	ptrvec FieldList; /* std::vector<field_effect_type *> */
};

#endif
