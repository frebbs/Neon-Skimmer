/* =============================================================================
 * game/craft_shape.h: the three craft, drawn
 * ============================================================================= */
#pragma once

#include "game/world.h"
#include "render3d/view3d.h"

/* Draws the craft at 'at', leaning by 'attitude', its nose the way the
 * camera faces: the hull, the glowing engine pods (brighter with thrust),
 * the wingtip lights and the guns' flash. */
void craft_draw(const World *w, Renderer *r, const View3 *v, Vec3 at, Vec2 attitude);

/* Draws craft 'ship' on its own, turning slowly, about 'height' across at
 * the screen point 'pos' (the launch screen, ship_draw): 'lit' dims it (a
 * locked craft), 'tilt' turns it a little more. */
void craft_draw_model(Renderer *r, ShipType ship, Vec2 pos, float height, float tilt, float lit);
