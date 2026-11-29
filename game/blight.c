/* =============================================================================
 * game/blight.c: the blight's rules (see blight.h)
 * ============================================================================= */

#include "game/blight.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"

/* One spreading cell per land tile: the engine's grid must hold the whole
 * land (256 x 256 needs engine 0.14.1). Checked when compiling, so an older
 * engine stops the build here rather than clamping the grid. */
_Static_assert((int)LAND_CELLS <= (int)SPREAD_MAX_W && (int)LAND_CELLS <= (int)SPREAD_MAX_H, "the blight's grid is smaller than the land");

/* The tile under a world point, wrapped into the grid. */
static int tile_of(float v)
{
    return land_wrap((int)SDL_floorf(v / tune.land_tile_size));
}

void blight_init(Blight *b, const Land *land)
{
    spread_init(&b->grid, LAND_CELLS, LAND_CELLS, true);
    b->step_timer = tune.blight_step_time;
    b->land_tiles = 0;
    for (int j = 0; j < LAND_CELLS; j++) {
        for (int i = 0; i < LAND_CELLS; i++) {
            const bool safe = land_tile_is_sea(land, i, j) || land_near_pad(land, i, j, tune.blight_pad_margin);
            spread_block(&b->grid, i, j, safe);
            b->land_tiles += !safe;
        }
    }
}

int blight_seed(Blight *b, const Land *land, Rng *rng, int count)
{
    enum { TRIES = 200 };
    int placed = 0;
    for (int t = 0; t < TRIES * count && placed < count; t++) {
        const int i = rng_range(rng, 0, LAND_CELLS), j = rng_range(rng, 0, LAND_CELLS);
        const int d = SDL_max(SDL_abs(land_delta(land->map.pads_i[0], i)), SDL_abs(land_delta(land->map.pads_j[0], j)));
        if (d < tune.blight_source_distance || b->grid.blocked[j][i] || spread_taken(&b->grid, i, j)) continue;
        placed += spread_take(&b->grid, i, j);
    }
    return placed;
}

int blight_update(Blight *b, Trees *trees, Rng *rng, float chance, float dt)
{
    b->step_timer -= dt;
    if (b->step_timer > 0.0f) return 0;
    b->step_timer += tune.blight_step_time;
    spread_step(&b->grid, rng, clampf(chance, 0.0f, 1.0f));
    int taken = 0;
    for (int n = 0; n < trees->count; n++) {
        Tree *t = &trees->items[n];
        if (!t->active) continue;
        const int i = tile_of(t->base.x), j = tile_of(t->base.z);
        if (t->blighted) {
            spread_take(&b->grid, i, j);   /* a blighted tree keeps its ground blighted */
        } else if (spread_taken(&b->grid, i, j)) {
            t->blighted = true;
            taken++;
        }
    }
    return taken;
}

bool blight_at(const Blight *b, float x, float z)
{
    return spread_taken(&b->grid, tile_of(x), tile_of(z));
}

int blight_clean(Blight *b, float x, float z, int radius)
{
    return spread_clear_area(&b->grid, tile_of(x), tile_of(z), radius);
}

float blight_share(const Blight *b)
{
    return b->land_tiles > 0 ? (float)b->grid.count / (float)b->land_tiles : 0.0f;
}
