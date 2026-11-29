/* =============================================================================
 * game/land_draw.h: drawing the landscape through a 3D view
 *
 * The land is drawn tile by tile, mixed with everything else in the scene
 * in one far-to-near list (render3d/painter3d.h, in the engine): land_queue adds the
 * tiles the camera can see, and land_draw_tile draws one when the list
 * reaches it.
 *
 * The camera can face any way, so the tiles looked at are a square round it
 * (tune.view_tiles_ahead tiles each way), less those outside the view.
 * Because the land wraps, that square can sit anywhere: it reads heights
 * with wrapped indices but places tiles at their unwrapped places near the
 * camera. The queueing, projecting and drawing are the engine's
 * (render3d/landdraw.h); land_draw.c gives each tile its look.
 * ============================================================================= */
#pragma once

#include <SDL3/SDL_stdinc.h>
#include "game/land.h"
#include "physics/spread.h"
#include "render3d/painter3d.h"
#include "render3d/view3d.h"
#include "render/renderer.h"
#include "render/texture.h"

/* Adds every tile the view can see to 'p' as items of 'kind'. */
void land_queue(Painter3 *p, const Land *land, const View3 *view, Uint16 kind);

/* Draws the tile a queued item names ('index', as land_queue made it).
 * 'blight' (may be NULL): one cell per tile, a taken cell is drawn
 * blighted. 'atlas' (may be NULL): the game's atlas (game/art_atlas.h); with
 * it the tile is filled with its picture, without it with flat colour.
 * 'time' (seconds) moves the sea's shimmer and the blight's pulse. Reads
 * the land and the blight only. */
void land_draw_tile(Renderer *r, const Land *land, const Spread *blight, const Texture *atlas, const View3 *view, Uint32 index, float time);

/* How far the view reaches, in game units (for fog, and for the trees). */
float land_draw_reach(void);

/* 1 near the camera, falling to 0 at the reach (fog). */
float land_fog(float depth);
