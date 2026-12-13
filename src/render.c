/* render.c - the sprites, the vscreen and its dirty rectangles. Converted from render.cpp of SpaceCadetPinball. */

#include "render.h"

#include <assert.h>

#include "fullscrn.h"
#include "grpdata.h"
#include "options.h"
#include "pb.h"
#include "score.h"
#include "tpbtable.h"
#include "proj.h"

/* The GDI output of the C++ render (SetDestination, PresentVScreen,
   PaintWindow, PrepareBackBuffer, ReleaseBackBuffer, ScaleArea,
   ScaleShifted and their data) is gone: the front end reads render_vscreen
   and the dirty rectangles (render.h). */

static ptrvec render_sprite_list, render_ball_list;
zmap_header_type *render_background_zmap;
int render_zmap_offsetX, render_zmap_offsetY, render_offset_x, render_offset_y;
static rectangle_type render_vscreen_rect;
gdrv_bitmap8 *render_vscreen, *render_background_bitmap;
static gdrv_bitmap8 *render_ball_bitmap[20];
static zmap_header_type *render_zscreen;
render_rect render_DirtyRects[RENDER_MAX_DIRTY];
int render_DirtyCount = 0;
int render_FullDirty = 1;

static void render_repaint(const render_sprite *sprite);
static void render_paint_balls(void);
static void render_unpaint_balls(void);

render_sprite *render_sprite_new(int visualType, gdrv_bitmap8 *bmp, zmap_header_type *zMap, int xPosition,
                                 int yPosition, rectangle_type *boundingRect)
{
	render_sprite *self = (render_sprite *)xcalloc(sizeof(render_sprite));
	render_sprite_init(self, visualType, bmp, zMap, xPosition, yPosition, boundingRect);
	return self;
}

void render_sprite_init(render_sprite *self, int visualType, gdrv_bitmap8 *bmp, zmap_header_type *zMap,
                        int xPosition, int yPosition, rectangle_type *boundingRect)
{
	static const rectangle_type zeroRect = {0, 0, 0, 0};

	/* Member initializers: BmpRect{}, DirtyRectPrev{}, DirtyRect{},
	   BoundingRect{}, DirtyFlag{} */
	self->BmpRect = zeroRect;
	self->DirtyRectPrev = zeroRect;
	self->DirtyRect = zeroRect;
	self->BoundingRect = zeroRect;
	self->DirtyFlag = 0;

	self->Bmp = bmp;
	self->ZMap = zMap;
	self->VisualType = visualType;
	self->DeleteFlag = 0;
	self->OccludedSprites = NULL;
	self->DirtyRect = zeroRect;
	self->DirtyFlag = visualType != VisualTypes_Ball;
	self->ZMapOffestX = 0;
	self->ZMapOffestY = 0;
	self->Depth = 0xffFF;

	if (boundingRect)
	{
		self->BoundingRect = *boundingRect;
	}
	else
	{
		self->BoundingRect.Width = -1;
		self->BoundingRect.Height = -1;
		self->BoundingRect.XPosition = 0;
		self->BoundingRect.YPosition = 0;
	}

	self->BmpRect.XPosition = xPosition;
	self->BmpRect.YPosition = yPosition;
	if (bmp)
	{
		self->BmpRect.Width = bmp->Width;
		self->BmpRect.Height = bmp->Height;
	}
	else
	{
		self->BmpRect.Width = 0;
		self->BmpRect.Height = 0;
	}
	self->DirtyRectPrev = self->BmpRect;

	if (!self->ZMap && self->VisualType != VisualTypes_Ball)
	{
		assert(self->ZMap != NULL); /* "Background zMap should not be used" */
		self->ZMap = render_background_zmap;
		self->ZMapOffestY = xPosition - render_zmap_offsetX;
		self->ZMapOffestX = yPosition - render_zmap_offsetY;
	}

	render_AddSprite(self);
}

void render_sprite_destroy(render_sprite *self)
{
	render_RemoveSprite(self);
	if (self->OccludedSprites)
	{
		ptrvec_free(self->OccludedSprites);
		free(self->OccludedSprites);
	}
}

void render_sprite_delete(render_sprite *self)
{
	if (!self)
		return;
	render_sprite_destroy(self);
	free(self);
}

void render_sprite_set(render_sprite *self, gdrv_bitmap8 *bmp, zmap_header_type *zMap, int xPos, int yPos)
{
	if (self->Bmp == bmp && self->ZMap == zMap && self->BmpRect.XPosition == xPos && self->BmpRect.YPosition == yPos)
		return;

	self->Bmp = bmp;
	self->ZMap = zMap;
	self->DirtyFlag = self->VisualType != VisualTypes_Ball;
	self->BmpRect.XPosition = xPos;
	self->BmpRect.YPosition = yPos;
	if (bmp)
	{
		self->BmpRect.Width = bmp->Width;
		self->BmpRect.Height = bmp->Height;
	}
}

void render_sprite_ball_set(render_sprite *self, gdrv_bitmap8 *bmp, float depth, int xPos, int yPos)
{
	render_sprite_set(self, bmp, self->ZMap, xPos, yPos);
	self->Depth = proj_NormalizeDepth(depth);
}

void render_init(gdrv_bitmap8 *bmp, int width, int height)
{
	int i;

	render_vscreen = gdrv_bitmap8_new(width, height, 0, 1);
	render_zscreen = zmap_header_type_new(width, height, width);
	zdrv_fill(render_zscreen, render_zscreen->Width, render_zscreen->Height, 0, 0, 0xFFFF);
	render_vscreen_rect.YPosition = 0;
	render_vscreen_rect.XPosition = 0;
	render_vscreen_rect.Width = width;
	render_vscreen_rect.Height = height;
	render_vscreen->YPosition = 0;
	render_vscreen->XPosition = 0;
	for (i = 0; i < 20; i++)
		render_ball_bitmap[i] = gdrv_bitmap8_new(64, 64, 0, 1);

	render_background_bitmap = bmp;
	if (bmp)
		gdrv_copy_bitmap(render_vscreen, width, height, 0, 0, bmp, 0, 0);
	else
		gdrv_fill_bitmap(render_vscreen, render_vscreen->Width, render_vscreen->Height, 0, 0, 0);

	render_DirtyCount = 0;
	render_FullDirty = 1;
}

void render_uninit(void)
{
	int i;

	gdrv_bitmap8_delete(render_vscreen);
	zmap_header_type_delete(render_zscreen);

	/* Sprite destructor removes it from the list. */
	while (render_sprite_list.count > 0)
		render_sprite_delete((render_sprite *)render_sprite_list.items[0]);
	while (render_ball_list.count > 0)
		render_sprite_delete((render_sprite *)render_ball_list.items[0]);
	for (i = 0; i < 20; i++)
		gdrv_bitmap8_delete(render_ball_bitmap[i]);

	render_vscreen = NULL;
	render_zscreen = NULL;
	render_DirtyCount = 0;
	render_FullDirty = 1;
	render_offset_x = render_offset_y = 0;
}

void render_update(void)
{
	int i;

	render_unpaint_balls();

	/* Clip dirty sprites with vScreen, clear clipping (dirty) rectangles */
	for (i = 0; i < render_sprite_list.count; i++)
	{
		render_sprite *sprite = (render_sprite *)render_sprite_list.items[i];
		int clearSprite;
		if (!sprite->DirtyFlag)
			continue;

		clearSprite = 0;
		switch (sprite->VisualType)
		{
		case VisualTypes_Sprite:
			if (sprite->DirtyRectPrev.Width > 0)
				maths_enclosing_box(&sprite->DirtyRectPrev, &sprite->BmpRect, &sprite->DirtyRect);

			if (maths_rectangle_clip(&sprite->DirtyRect, &render_vscreen_rect, &sprite->DirtyRect))
				clearSprite = 1;
			else
				sprite->DirtyRect.Width = -1;
			break;
		case VisualTypes_Background:
			if (maths_rectangle_clip(&sprite->BmpRect, &render_vscreen_rect, &sprite->DirtyRect))
				clearSprite = !sprite->Bmp;
			else
				sprite->DirtyRect.Width = -1;
			break;
		default: break;
		}

		if (clearSprite)
		{
			int yPos = sprite->DirtyRect.YPosition;
			int width = sprite->DirtyRect.Width;
			int xPos = sprite->DirtyRect.XPosition;
			int height = sprite->DirtyRect.Height;
			zdrv_fill(render_zscreen, width, height, xPos, yPos, 0xFFFF);
			if (render_background_bitmap)
				gdrv_copy_bitmap(render_vscreen, width, height, xPos, yPos, render_background_bitmap, xPos, yPos);
			else
				gdrv_fill_bitmap(render_vscreen, width, height, xPos, yPos, 0);
		}
	}

	/* Paint dirty rectangles of dirty sprites */
	for (i = 0; i < render_sprite_list.count; i++)
	{
		render_sprite *sprite = (render_sprite *)render_sprite_list.items[i];
		if (!sprite->DirtyFlag)
			continue;

		render_repaint(sprite);
		sprite->DirtyFlag = 0;
		sprite->DirtyRectPrev = sprite->DirtyRect;
		/* DeleteFlag is never set in the game. C++ deleted the sprite
		   inside a range-for over sprite_list (the destructor erases it
		   from the list). */
		if (sprite->DeleteFlag)
			render_sprite_delete(sprite);
	}

	render_paint_balls();
}

void render_AddSprite(render_sprite *sprite)
{
	ptrvec *list = sprite->VisualType == VisualTypes_Ball ? &render_ball_list : &render_sprite_list;
	ptrvec_push(list, sprite);
}

void render_RemoveSprite(render_sprite *sprite)
{
	ptrvec *list = sprite->VisualType == VisualTypes_Ball ? &render_ball_list : &render_sprite_list;
	int it = ptrvec_find(list, sprite);
	if (it >= 0)
		ptrvec_erase(list, it);
}

void render_set_background_zmap(zmap_header_type *zMap, int offsetX, int offsetY)
{
	render_background_zmap = zMap;
	render_zmap_offsetX = offsetX;
	render_zmap_offsetY = offsetY;
}

static void render_repaint(const render_sprite *sprite)
{
	rectangle_type clipRect = {0, 0, 0, 0};
	int i;
	if (!sprite->OccludedSprites || sprite->VisualType == VisualTypes_Ball || sprite->DirtyRect.Width <= 0)
		return;

	for (i = 0; i < sprite->OccludedSprites->count; i++)
	{
		render_sprite *refSprite = (render_sprite *)sprite->OccludedSprites->items[i];
		if (!refSprite->DeleteFlag && refSprite->Bmp)
		{
			if (maths_rectangle_clip(&refSprite->BmpRect, &sprite->DirtyRect, &clipRect))
				zdrv_paint(
					clipRect.Width,
					clipRect.Height,
					render_vscreen,
					clipRect.XPosition,
					clipRect.YPosition,
					render_zscreen,
					clipRect.XPosition,
					clipRect.YPosition,
					refSprite->Bmp,
					clipRect.XPosition - refSprite->BmpRect.XPosition,
					clipRect.YPosition - refSprite->BmpRect.YPosition,
					refSprite->ZMap,
					clipRect.XPosition + refSprite->ZMapOffestY - refSprite->BmpRect.XPosition,
					clipRect.YPosition + refSprite->ZMapOffestX - refSprite->BmpRect.YPosition);
		}
	}
}


/* The std::sort comparison: ascending depth. */
static int render_ball_depth_less(const void *lhs, const void *rhs)
{
	return ((const render_sprite *)lhs)->Depth < ((const render_sprite *)rhs)->Depth;
}

static void render_paint_balls(void)
{
	unsigned int index;

	/* Sort ball sprites by ascending depth */
	sort_ptrs(render_ball_list.items, render_ball_list.count, render_ball_depth_less);

	/* For balls that clip vScreen: save original vScreen contents and paint ball bitmap. */
	for (index = 0u; index < (unsigned int)render_ball_list.count; ++index)
	{
		render_sprite *ball = (render_sprite *)render_ball_list.items[index];
		rectangle_type *dirty = &ball->DirtyRect;
		if (ball->Bmp && maths_rectangle_clip(&ball->BmpRect, &render_vscreen_rect, &ball->DirtyRect))
		{
			int xPos = dirty->XPosition;
			int yPos = dirty->YPosition;
			gdrv_copy_bitmap(render_ball_bitmap[index], dirty->Width, dirty->Height, 0, 0, render_vscreen, xPos,
			                 yPos);
			zdrv_paint_flat(
				dirty->Width,
				dirty->Height,
				render_vscreen,
				xPos,
				yPos,
				render_zscreen,
				xPos,
				yPos,
				ball->Bmp,
				xPos - ball->BmpRect.XPosition,
				yPos - ball->BmpRect.YPosition,
				ball->Depth);
		}
		else
		{
			dirty->Width = -1;
		}
	}
}

static void render_unpaint_balls(void)
{
	int index;

	/* Restore portions of vScreen saved during previous paint_balls call. */
	for (index = render_ball_list.count - 1; index >= 0; index--)
	{
		render_sprite *curBall = (render_sprite *)render_ball_list.items[index];
		if (curBall->DirtyRect.Width > 0)
			gdrv_copy_bitmap(
				render_vscreen,
				curBall->DirtyRect.Width,
				curBall->DirtyRect.Height,
				curBall->DirtyRect.XPosition,
				curBall->DirtyRect.YPosition,
				render_ball_bitmap[index],
				0,
				0);

		curBall->DirtyRectPrev = curBall->DirtyRect;
	}
}

void render_shift(int offsetX, int offsetY)
{
	render_offset_x += offsetX;
	render_offset_y += offsetY;
}

void render_build_occlude_list(void)
{
	ptrvec *spriteArr = NULL;
	int i, j;
	for (i = 0; i < render_sprite_list.count; i++)
	{
		render_sprite *mainSprite = (render_sprite *)render_sprite_list.items[i];
		if (mainSprite->OccludedSprites)
		{
			ptrvec_free(mainSprite->OccludedSprites);
			free(mainSprite->OccludedSprites);
			mainSprite->OccludedSprites = NULL;
		}

		if (!mainSprite->DeleteFlag && mainSprite->BoundingRect.Width != -1)
		{
			if (!spriteArr)
				spriteArr = (ptrvec *)xcalloc(sizeof(ptrvec));

			for (j = 0; j < render_sprite_list.count; j++)
			{
				render_sprite *refSprite = (render_sprite *)render_sprite_list.items[j];
				if (!refSprite->DeleteFlag
					&& refSprite->BoundingRect.Width != -1
					&& maths_rectangle_clip(&mainSprite->BoundingRect, &refSprite->BoundingRect, NULL))
				{
					ptrvec_push(spriteArr, refSprite);
				}
			}

			if (mainSprite->Bmp && spriteArr->count < 2)
				ptrvec_clear(spriteArr);
			if (spriteArr->count > 0)
			{
				mainSprite->OccludedSprites = spriteArr;
				spriteArr = NULL;
			}
		}
	}

	if (spriteArr)
	{
		ptrvec_free(spriteArr);
		free(spriteArr);
	}
}

void render_MarkDirty(int x, int y, int width, int height)
{
	render_rect rect;
	int i;

	if (render_FullDirty || !render_vscreen)
		return;

	rect.left = x;
	rect.top = y;
	rect.right = x + width;
	rect.bottom = y + height;
	if (rect.left < 0)
		rect.left = 0;
	if (rect.top < 0)
		rect.top = 0;
	if (rect.right > render_vscreen->Width)
		rect.right = render_vscreen->Width;
	if (rect.bottom > render_vscreen->Height)
		rect.bottom = render_vscreen->Height;
	if (rect.left >= rect.right || rect.top >= rect.bottom)
		return;

	/* Merge with a rectangle that overlaps or touches this one. */
	for (i = 0; i < render_DirtyCount; i++)
	{
		render_rect *dirty = &render_DirtyRects[i];
		if (rect.left <= dirty->right && dirty->left <= rect.right &&
			rect.top <= dirty->bottom && dirty->top <= rect.bottom)
		{
			dirty->left = min_i(dirty->left, rect.left);
			dirty->top = min_i(dirty->top, rect.top);
			dirty->right = max_i(dirty->right, rect.right);
			dirty->bottom = max_i(dirty->bottom, rect.bottom);
			return;
		}
	}

	if (render_DirtyCount < RENDER_MAX_DIRTY)
	{
		render_DirtyRects[render_DirtyCount++] = rect;
	}
	else
	{
		render_rect *last = &render_DirtyRects[RENDER_MAX_DIRTY - 1];
		last->left = min_i(last->left, rect.left);
		last->top = min_i(last->top, rect.top);
		last->right = max_i(last->right, rect.right);
		last->bottom = max_i(last->bottom, rect.bottom);
	}
}

/* New: the end of C++ PresentVScreen, after the front end drew the dirty
   parts. */
void render_ClearDirty(void)
{
	render_DirtyCount = 0;
	render_FullDirty = 0;
}

/* New: C++ set FullDirty in SetDestination and when the back buffer was
   made again. */
void render_SetFullDirty(void)
{
	render_FullDirty = 1;
}
