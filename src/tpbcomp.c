/* tpbcomp.c - TPinballComponent, the base of all table components, and the
   class kind helpers. Converted from TPinballComponent.cpp of
   SpaceCadetPinball. */

#include "tpbcomp.h"
#include <assert.h>
#include "control.h"
#include "loader.h"
#include "proj.h"
#include "render.h"
#include "tpbtable.h"
#include "ttbllay.h"

const component_vtbl TPinballComponent_vtbl =
{
	KIND_TPinballComponent,
	0,
	TPinballComponent_destroy,
	TPinballComponent_Message,
	TPinballComponent_port_draw,
	TPinballComponent_get_coords,
	NULL,
	NULL,
	NULL
};

/* The direct base class of a kind, -1 for a root (TPinballComponent,
   TEdgeSegment). TBall also derives from TEdgeSegment: see kind_derives. */
static int kind_parent(int kind)
{
	switch (kind)
	{
	case KIND_TCollisionComponent:
	case KIND_TPinballTable:
	case KIND_TComponentGroup:
	case KIND_TLight:
	case KIND_TLightGroup:
	case KIND_TSound:
	case KIND_TTextBox:
	case KIND_TTimer:
		return KIND_TPinballComponent;
	case KIND_TTableLayer:
	case KIND_TBall:
	case KIND_TBlocker:
	case KIND_TBumper:
	case KIND_TDemo:
	case KIND_TDrain:
	case KIND_TFlagSpinner:
	case KIND_TFlipper:
	case KIND_TGate:
	case KIND_THole:
	case KIND_TKickback:
	case KIND_TKickout:
	case KIND_TOneway:
	case KIND_TPlunger:
	case KIND_TPopupTarget:
	case KIND_TRamp:
	case KIND_TRollover:
	case KIND_TSink:
	case KIND_TSoloTarget:
	case KIND_TWall:
		return KIND_TCollisionComponent;
	case KIND_TLightBargraph:
		return KIND_TLightGroup;
	case KIND_TLightRollover:
	case KIND_TTripwire:
		return KIND_TRollover;
	case KIND_TCircle:
	case KIND_TLine:
	case KIND_TFlipperEdge:
		return KIND_TEdgeSegment;
	default:
		return -1;
	}
}

int kind_derives(int kind, int baseKind)
{
	if (kind == KIND_TBall && baseKind == KIND_TEdgeSegment)
		return 1;
	while (kind >= 0 && kind < KIND_COUNT)
	{
		if (kind == baseKind)
			return 1;
		kind = kind_parent(kind);
	}
	return 0;
}

int comp_is_kind(const TPinballComponent *comp, int kind)
{
	if (!comp)
		return 0;
	if (kind == KIND_TCollisionComponent)
		return comp->vt->is_collision != 0;
	return kind_derives(comp->vt->kind, kind);
}

void comp_free(TPinballComponent *comp)
{
	if (comp)
	{
		comp->vt->destroy(comp);
		free(comp);
	}
}

void TPinballComponent_init(TPinballComponent *self, TPinballTable *table, int groupIndex, int loadVisuals)
{
	visualStruct visual;

	self->vt = &TPinballComponent_vtbl;

	memset(&visual, 0, sizeof(visual));

	self->MessageField = 0;
	self->UnusedBaseFlag = 0;
	self->ActiveFlag = 0;
	self->PinballTable = table;
	self->RenderSprite = NULL;
	self->ListBitmap = NULL;
	self->GroupName = NULL;
	self->Control = NULL;
	self->VisualPosNormX = -1.0f;
	self->VisualPosNormY = -1.0f;
	self->GroupIndex = groupIndex;
	if (table)
		ptrvec_push(&table->ComponentList, self);
	if (groupIndex >= 0)
		self->GroupName = loader_query_name(groupIndex);

	if (loadVisuals && groupIndex >= 0)
	{
		int visualCount = loader_query_visual_states(groupIndex);
		{
			int index;
			for (index = 0; index < visualCount; ++index)
			{
				loader_query_visual(groupIndex, index, &visual);
				if (visual.Bitmap.Bmp)
				{
					assert(visual.Bitmap.ZMap != NULL); /* "Bitmap/zMap pairing is mandatory" */
					if (!self->ListBitmap)
						self->ListBitmap = SpriteDataList_new();
					SpriteDataList_push(self->ListBitmap, visual.Bitmap);
				}
			}
		}

		if (self->ListBitmap)
		{
			rectangle_type bmp1Rect, tmpRect;
			SpriteData rootSprite;
			gdrv_bitmap8 *rootBmp;
			unsigned int index;
			rectangle_type *rect;
			vector2i pos2D;
			vector3 pos3D;
			vector2 pos3D2;
			vector2 posNorm;

			memset(&bmp1Rect, 0, sizeof(bmp1Rect));
			memset(&tmpRect, 0, sizeof(tmpRect));
			rootSprite = self->ListBitmap->Items[0];
			rootBmp = rootSprite.Bmp;

			bmp1Rect.XPosition = rootBmp->XPosition - table->XOffset;
			bmp1Rect.YPosition = rootBmp->YPosition - table->YOffset;
			bmp1Rect.Width = rootBmp->Width;
			bmp1Rect.Height = rootBmp->Height;

			for (index = 1u; index < (unsigned int)self->ListBitmap->Count; index++)
			{
				gdrv_bitmap8 *bmp = self->ListBitmap->Items[index].Bmp;
				tmpRect.XPosition = bmp->XPosition - table->XOffset;
				tmpRect.YPosition = bmp->YPosition - table->YOffset;
				tmpRect.Width = bmp->Width;
				tmpRect.Height = bmp->Height;
				maths_enclosing_box(&bmp1Rect, &tmpRect, &bmp1Rect);
			}

			self->RenderSprite = render_sprite_new(
				VisualTypes_Sprite,
				rootBmp,
				rootSprite.ZMap,
				rootBmp->XPosition - table->XOffset,
				rootBmp->YPosition - table->YOffset,
				&bmp1Rect);

			/* Sound position = center of root visual, reverse-projected, normalized. */
			rect = &self->RenderSprite->BmpRect;
			pos2D.X = rect->XPosition + rect->Width / 2;
			pos2D.Y = rect->YPosition + rect->Height / 2;
			pos3D = proj_ReverseXForm(&pos2D);
			pos3D2.X = pos3D.X;
			pos3D2.Y = pos3D.Y;
			posNorm = TEdgeManager_NormalizeBox(TTableLayer_edge_manager, pos3D2);
			self->VisualPosNormX = posNorm.X;
			self->VisualPosNormY = posNorm.Y;
		}
	}
}

void TPinballComponent_destroy(TPinballComponent *self)
{
	if (self->PinballTable)
	{
		/* ComponentList contains one reference to each component. */
		ptrvec *components = &self->PinballTable->ComponentList;
		int position = ptrvec_find(components, self);
		if (position >= 0)
			ptrvec_erase(components, position);
	}

	SpriteDataList_delete(self->ListBitmap);
}

int TPinballComponent_Message(TPinballComponent *self, int code, float value)
{
	(void)value;
	self->MessageField = code;
	if (code == MC_Reset)
		self->MessageField = 0;
	return 0;
}

void TPinballComponent_port_draw(TPinballComponent *self)
{
	(void)self;
}

int TPinballComponent_get_scoring(const TPinballComponent *self, unsigned int index)
{
	return self->Control == NULL || index >= self->Control->ScoreCount ? 0 : self->Control->Scores[index];
}

vector2 TPinballComponent_get_coords(TPinballComponent *self)
{
	vector2 coords;
	coords.X = self->VisualPosNormX;
	coords.Y = self->VisualPosNormY;
	return coords;
}

void TPinballComponent_SpriteSet(const TPinballComponent *self, int index)
{
	int xPos, yPos;
	gdrv_bitmap8 *bmp;
	zmap_header_type *zMap;

	if (!self->ListBitmap)
		return;

	if (index >= 0)
	{
		SpriteData *spriteData = &self->ListBitmap->Items[index];
		bmp = spriteData->Bmp;
		zMap = spriteData->ZMap;
		xPos = bmp->XPosition - self->PinballTable->XOffset;
		yPos = bmp->YPosition - self->PinballTable->YOffset;
	}
	else
	{
		bmp = NULL;
		zMap = NULL;
		xPos = self->RenderSprite->BmpRect.XPosition;
		yPos = self->RenderSprite->BmpRect.YPosition;
	}

	render_sprite_set(self->RenderSprite, bmp, zMap, xPos, yPos);
}

void TPinballComponent_SpriteSetBall(const TPinballComponent *self, int index, vector2i pos, float depth)
{
	if (self->ListBitmap)
	{
		gdrv_bitmap8 *bmp = NULL;
		if (index >= 0)
		{
			bmp = self->ListBitmap->Items[index].Bmp;
			pos.X -= bmp->Width / 2;
			pos.Y -= bmp->Height / 2;
		}

		render_sprite_ball_set(self->RenderSprite, bmp, depth, pos.X, pos.Y);
	}
}
