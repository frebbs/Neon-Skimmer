/* =============================================================================
 * game/guardian_draw.h: drawing the world's guardian and its HUD
 * ============================================================================= */
#pragma once

#include "game/world.h"
#include "render3d/view3d.h"

/* The guardian in the scene (world_draw.c calls it for its place in the
 * far-to-near list): its shape, its glow, the serpent's body or the stir of
 * the water over it. */
void guardian_draw(const World *w, Renderer *r, const View3 *v, float alpha);

/* Its health bar and name under the top strip, its name and line in the
 * middle as it comes in, and in the sector's intro the warning that it
 * waits. 'text_size' is the HUD's text size (with HUD SIZE applied). */
void guardian_draw_hud(const World *w, Renderer *r, float text_size);
