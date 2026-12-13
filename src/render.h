/* render.h - the sprites, the vscreen and its dirty rectangles. ANSI C89.
   From render.h / render.cpp: only the game part. The GDI output
   (SetDestination, PresentVScreen, PaintWindow, the back buffer and its
   scaling) is gone: the front end reads render_vscreen and the dirty
   rectangles, draws them, then calls render_ClearDirty. */

#ifndef RENDER_H
#define RENDER_H

#include "gdrv.h"
#include "maths.h"
#include "zdrv.h"

enum VisualTypes
{
	VisualTypes_Background = 0,
	VisualTypes_Sprite = 1,
	VisualTypes_Ball = 2
};

/* OccludedSprites: std::vector<render_sprite*> *, a ptrvec (xmalloc) of
   render_sprite *, or NULL. */
struct render_sprite
{
	rectangle_type BmpRect;
	gdrv_bitmap8 *Bmp;
	zmap_header_type *ZMap;
	int DeleteFlag;
	int VisualType; /* VisualTypes */
	u16 Depth;
	rectangle_type DirtyRectPrev;
	int ZMapOffestY;
	int ZMapOffestX;
	rectangle_type DirtyRect;
	ptrvec *OccludedSprites;
	rectangle_type BoundingRect;
	int DirtyFlag;
};

/* render_sprite(visualType, bmp, zMap, xPosition, yPosition, boundingRect).
   It adds itself to the sprite list (render_AddSprite). */
render_sprite *render_sprite_new(int visualType, gdrv_bitmap8 *bmp, zmap_header_type *zMap, int xPosition,
                                 int yPosition, rectangle_type *boundingRect);
void render_sprite_init(render_sprite *self, int visualType, gdrv_bitmap8 *bmp, zmap_header_type *zMap,
                        int xPosition, int yPosition, rectangle_type *boundingRect);
/* ~render_sprite(): removes it from the list, frees OccludedSprites. */
void render_sprite_destroy(render_sprite *self);
void render_sprite_delete(render_sprite *self); /* destroy, then free; NULL is ok */
void render_sprite_set(render_sprite *self, gdrv_bitmap8 *bmp, zmap_header_type *zMap, int xPos, int yPos);
void render_sprite_ball_set(render_sprite *self, gdrv_bitmap8 *bmp, float depth, int xPos, int yPos);

/* A dirty rectangle of the vscreen: RECT of Win32. right and bottom are
   not part of the rectangle. */
struct render_rect
{
	int left;
	int top;
	int right;
	int bottom;
};

#define RENDER_MAX_DIRTY 32 /* MaxDirtyRects */

/* class render. sprite_list, ball_list, vscreen_rect, ball_bitmap, zscreen
   and the private functions repaint, paint_balls and unpaint_balls are
   static in render.c. */
extern gdrv_bitmap8 *render_vscreen;
extern gdrv_bitmap8 *render_background_bitmap;
extern zmap_header_type *render_background_zmap;
extern int render_zmap_offsetX;
extern int render_zmap_offsetY;
/* The table nudge offset (render_shift). The front end draws the table
   part of the vscreen (x < pb_MainTable->Width) moved by this offset, and
   the side bar without it, as ScaleShifted did. */
extern int render_offset_x;
extern int render_offset_y;

void render_init(gdrv_bitmap8 *bmp, int width, int height);
void render_uninit(void);
void render_update(void);
void render_AddSprite(render_sprite *sprite);
void render_RemoveSprite(render_sprite *sprite);
void render_set_background_zmap(zmap_header_type *zMap, int offsetX, int offsetY);
void render_shift(int offsetX, int offsetY);
void render_build_occlude_list(void);

/* The dirty rectangles: the parts of the vscreen that changed since the
   last render_ClearDirty. gdrv and zdrv call render_MarkDirty for each
   change to the vscreen; a change merges into a rectangle that it touches,
   and when the list is full, into the last one. When render_FullDirty is
   set (after render_init or render_SetFullDirty) the whole vscreen is
   dirty and the list is not kept. */
extern render_rect render_DirtyRects[RENDER_MAX_DIRTY];
extern int render_DirtyCount;
extern int render_FullDirty;
void render_MarkDirty(int x, int y, int width, int height);
/* After the front end drew the dirty parts: DirtyCount = 0, FullDirty = 0. */
void render_ClearDirty(void);
/* The whole vscreen must be drawn again (window exposed or resized). */
void render_SetFullDirty(void);

#endif
