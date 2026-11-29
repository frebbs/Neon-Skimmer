/* =============================================================================
 * game/minimap.c: the map (see minimap.h)
 *
 * The 256 x 256 tiles are shown in blocks of MAP_BLOCK x MAP_BLOCK: a block
 * is drawn crimson if any tile in it is blighted (brighter the more). That
 * keeps the map to at most 64 x 64 little squares, whatever the blight
 * does: fine enough to show a source's first patch.
 * ============================================================================= */

#include "game/minimap.h"
#include "game/enemy_shapes.h"
#include "game/structures_draw.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"
#include "render/neon.h"
#include "physics/wrap.h"   /* wrap_share: where on the map */

enum { MAP_BLOCK = 4, MAP_CELLS = LAND_CELLS / MAP_BLOCK };

static const Color FRAME  = { 0.3f, 0.6f, 0.8f, 0.8f };
static const Color BLIGHT = { 1.0f, 0.12f, 0.3f, 1.0f };
static const Color PAD    = { 1.0f, 0.72f, 0.2f, 1.0f };
static const Color CRAFT  = { 0.5f, 1.0f, 0.7f, 1.0f };

void minimap_draw(const World *w, Renderer *r, float right, float top)
{
    const float size = tune.hud_map_size, cell = size / (float)MAP_CELLS;
    const float left = right - size;
    /* The map's y grows down the screen; the world's north (+z) is up: row j is drawn at bottom - j. */
    renderer_rect(r, vec2(left + size * 0.5f, top + size * 0.5f), size, size, (Color){ 0.0f, 0.0f, 0.0f, tune.hud_map_alpha });
    const Spread *g = &w->blight.grid;
    for (int bj = 0; bj < MAP_CELLS; bj++) {
        for (int bi = 0; bi < MAP_CELLS; bi++) {
            int taken = 0;
            for (int j = 0; j < MAP_BLOCK; j++) {
                for (int i = 0; i < MAP_BLOCK; i++) taken += g->age[bj * MAP_BLOCK + j][bi * MAP_BLOCK + i] != 0;
            }
            if (taken == 0) continue;
            const float k = 0.45f + 0.55f * (float)taken / (float)(MAP_BLOCK * MAP_BLOCK);
            renderer_rect(r, vec2(left + ((float)bi + 0.5f) * cell, top + size - ((float)bj + 0.5f) * cell), cell, cell, color_scale(BLIGHT, k));
        }
    }
    const float tile = size / (float)LAND_CELLS;
    for (int p = 0; p < w->land.pad_count; p++) {
        const Vec2 at = vec2(left + ((float)w->land.pads_i[p]) * tile, top + size - ((float)w->land.pads_j[p]) * tile);
        const float s = (float)(tune.land_pad_radius * 2) * tile + (p == 0 ? 3.0f : 1.0f);
        renderer_rect(r, at, s, s, PAD);
    }
    const float size_w = land_world_size();
    /* The enemies: a dot each, hunters bigger, a guardian biggest. */
    for (int i = 0; i < ENEMY_MAX; i++) {
        const Enemy *n = &w->enemies.items[i];
        if (!n->active) continue;
        const Vec2 at = vec2(left + wrap_share(n->pos.x, size_w) * size, top + size - wrap_share(n->pos.z, size_w) * size);
        const float s = n->kind == ENEMY_GUARDIAN ? 10.0f : n->kind == ENEMY_HUNTER ? 6.0f : 4.0f;
        renderer_rect(r, at, s, s, color_scale(enemy_map_color(n->kind), 1.6f));
    }
    structures_draw_map(w, r, left, top, size);   /* sites, growths, turrets */
    /* The craft, and a tick the way the camera faces. */
    const float cx = left + wrap_share(w->craft.pos.x, size_w) * size;
    const float cy = top + size - wrap_share(w->craft.pos.z, size_w) * size;
    const Vec2 c = vec2(cx, cy);
    const Vec2 tick = vec2(cx + SDL_sinf(w->cam_yaw) * 12.0f, cy - SDL_cosf(w->cam_yaw) * 12.0f);
    if (w->alive) {
        neon_line(r, c, tick, 2.0f, CRAFT);
        renderer_rect(r, c, 5.0f, 5.0f, color_scale(CRAFT, 1.5f));
    }
    const Vec2 frame[4] = { { left, top }, { right, top }, { right, top + size }, { left, top + size } };
    neon_poly(r, frame, 4, vec2(0.0f, 0.0f), 1.5f, FRAME);
}
