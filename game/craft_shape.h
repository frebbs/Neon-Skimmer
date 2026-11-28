/* =============================================================================
 * game/craft_shape.h: the player's craft, drawn
 * ============================================================================= */
#pragma once

#include "game/world.h"
#include "render3d/view3d.h"

/* Draws the craft at 'at', leaning by 'attitude', its nose the way the
 * camera faces: the hull, the glowing engine pods (brighter with thrust),
 * the wingtip lights and the guns' flash. */
void craft_draw(const World *w, Renderer *r, const View3 *v, Vec3 at, Vec2 attitude);
