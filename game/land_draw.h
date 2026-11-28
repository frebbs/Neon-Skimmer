/* =============================================================================
 * game/land_draw.h: drawing the landscape through a 3D view
 *
 * Only a window of tiles round the camera is drawn: tune.view_tiles_ahead
 * rows in front, tune.view_tiles_side columns to each side. Because the land
 * wraps, that window can sit anywhere: it reads the heights with wrapped
 * indices but places the tiles at their unwrapped places near the camera.
 * ============================================================================= */
#pragma once

#include "game/land.h"
#include "game/view3d.h"
#include "render/renderer.h"

/* Draws the land seen through 'view', from the far row to the near one.
 * 'time' (seconds) moves the sea's shimmer. Reads the land only. */
void land_draw(Renderer *r, const Land *land, const View3 *view, float time);

/* How far ahead the window of tiles reaches, in game units (for fog). */
float land_draw_reach(void);
