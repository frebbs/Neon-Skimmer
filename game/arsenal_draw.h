/* =============================================================================
 * game/arsenal_draw.h: the weapon rack on the HUD, the crates, the lance's beam
 * ============================================================================= */
#pragma once

#include "game/world.h"
#include "render3d/painter3d.h"
#include "render3d/view3d.h"

/* The rack of five weapons, bottom right ('text_size': the HUD's text size). */
void arsenal_draw_rack(const World *w, Renderer *r, float text_size);

/* The crates go into the scene's painter as 'kind', each drawn in its turn. */
void arsenal_queue_pickups(const World *w, Painter3 *p, const View3 *v, Uint16 kind, float alpha);
void arsenal_draw_pickup(const World *w, Renderer *r, const View3 *v, int index, float alpha, float (*fog)(float depth));

/* The lance's last beam, while it shows: its pieces go into the scene's
 * painter as 'kind' (none when no beam shows), and each is drawn in its turn. */
void arsenal_queue_beam(const World *w, Painter3 *p, const View3 *v, Uint16 kind);
void arsenal_draw_beam_piece(const World *w, Renderer *r, const View3 *v, int piece);
