/* =============================================================================
 * game/minimap.h: the map in the top right corner
 *
 * The whole world at a glance, north up: the blight in crimson, the
 * landing pads in amber, and the craft as a bright dot with a tick for the
 * way the camera faces. Drawing only: it reads the World.
 * ============================================================================= */
#pragma once

#include "game/world.h"

/* Draws the map with its top right corner at (right, top), in screen units. */
void minimap_draw(const World *w, Renderer *r, float right, float top);
