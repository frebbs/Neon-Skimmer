/* =============================================================================
 * game/minimap.c: the map (see minimap.h)
 *
 * The 256 x 256 tiles are shown in blocks of MAP_BLOCK x MAP_BLOCK: a block
 * is drawn crimson if any tile in it is blighted (brighter the more). That
 * keeps the map to at most 64 x 64 little squares, whatever the blight
 * does: fine enough to show a source's first patch. The square, its blocks,
 * the enemies' dots and the frame are the engine's (ui/minimap.h).
 * ============================================================================= */

#include "game/minimap.h"
#include "game/enemy_shapes.h"
#include "game/structures_draw.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"
#include "render/neon.h"
#include "ui/minimap.h"     /* the square, its blocks, blips and frame */

enum { MAP_BLOCK = 4, MAP_CELLS = LAND_CELLS / MAP_BLOCK };

static const Color FRAME  = { 0.3f, 0.6f, 0.8f, 0.8f };
static const Color BLIGHT = { 1.0f, 0.12f, 0.3f, 1.0f };
static const Color PAD    = { 1.0f, 0.72f, 0.2f, 1.0f };
static const Color CRAFT  = { 0.5f, 1.0f, 0.7f, 1.0f };

/* What block (x, y) of the map shows (a MinimapCell): crimson if any of
 * its MAP_BLOCK x MAP_BLOCK tiles is blighted, brighter the more. 'ctx' is
 * the blight's grid. */
static bool blight_block(const void *ctx, int x, int y, Color *color)
{
    const Spread *g = ctx;   /* void * converts to any object pointer in C */
    int taken = 0;
    for (int j = 0; j < MAP_BLOCK; j++) {
        for (int i = 0; i < MAP_BLOCK; i++) taken += g->age[y * MAP_BLOCK + j][x * MAP_BLOCK + i] != 0;
    }
    if (taken == 0) return false;
    *color = color_scale(BLIGHT, 0.45f + 0.55f * (float)taken / (float)(MAP_BLOCK * MAP_BLOCK));
    return true;
}

void minimap_draw(const World *w, Renderer *r, float right, float top)
{
    const Minimap m = minimap_place(right, top, tune.hud_map_size, LAND_CELLS, land_world_size());
    minimap_back(&m, r, (Color){ 0.0f, 0.0f, 0.0f, tune.hud_map_alpha });
    minimap_cells(&m, r, MAP_CELLS, blight_block, &w->blight.grid);
    /* The pads: a square each over its tiles, the home pad a little bigger. */
    const float tile = m.size / (float)LAND_CELLS;
    for (int p = 0; p < w->land.map.pad_count; p++) {
        const float s = (float)(tune.land_pad_radius * 2) * tile + (p == 0 ? 3.0f : 1.0f);
        renderer_rect(r, minimap_corner(&m, w->land.map.pads_i[p], w->land.map.pads_j[p]), s, s, PAD);
    }
    /* The enemies: a dot each, hunters bigger, a guardian biggest. */
    HudBlip blips[ENEMY_MAX];
    int count = 0;
    for (int i = 0; i < ENEMY_MAX; i++) {
        const Enemy *n = &w->enemies.items[i];
        if (!n->active) continue;
        blips[count++] = (HudBlip){ .pos = n->pos, .color = color_scale(enemy_map_color(n->kind), 1.6f),
                                    .size = n->kind == ENEMY_GUARDIAN ? 10.0f : n->kind == ENEMY_HUNTER ? 6.0f : 4.0f };
    }
    minimap_blips(&m, r, blips, count);
    structures_draw_map(w, r, m.left, m.top, m.size);   /* sites, growths, turrets */
    /* The craft, and a tick the way the camera faces. */
    const Vec2 c = minimap_world(&m, w->craft.pos.x, w->craft.pos.z);
    const Vec2 tick = vec2(c.x + SDL_sinf(w->cam_yaw) * 12.0f, c.y - SDL_cosf(w->cam_yaw) * 12.0f);
    if (w->alive) {
        neon_line(r, c, tick, 2.0f, CRAFT);
        renderer_rect(r, c, 5.0f, 5.0f, color_scale(CRAFT, 1.5f));
    }
    minimap_frame(&m, r, 1.5f, FRAME);
}
