/* =============================================================================
 * game/structures_draw.h: drawing the things on the ground
 *
 * The growths, sites and turrets and the flak shells in the scene's
 * far-to-near list, the sites' health over them, their marks on the map
 * and their lines in the HUD. Drawing only: it reads the World.
 * ============================================================================= */
#pragma once

#include <SDL3/SDL_stdinc.h>
#include "game/world.h"
#include "render3d/painter3d.h"

/* Puts the structures the view can see in 'p' as 'kind_structure' items,
 * and the shells as 'kind_shell' items (the index: the pool's). */
void structures_queue(const World *w, Painter3 *p, const View3 *v, Uint16 kind_structure, Uint16 kind_shell);

/* Draws structure 'n' / shell 'k' (items queued above). */
void structures_draw_one(const World *w, Renderer *r, const View3 *v, int n);
void structures_draw_shell(const World *w, Renderer *r, const View3 *v, int k, float alpha);

/* Over the scene: a health bar over every site in view (and over a growth
 * or turret that has been hit). */
void structures_draw_bars(const World *w, Renderer *r, const View3 *v);

/* The map's marks: sites (squares, dimmed as they wear, crossed once
 * lost), growths and turrets, on the map whose top left is (left, top). */
void structures_draw_map(const World *w, Renderer *r, float left, float top, float size);

/* The HUD lines under the map, right-aligned at 'right' from 'y' down:
 * SITES n/m, GROWTHS n. Returns the y under the last line drawn. */
float structures_draw_hud(const World *w, Renderer *r, float right, float y, float size);
