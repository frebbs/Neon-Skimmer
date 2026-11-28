/* =============================================================================
 * game/trees.c: planting the trees, and hitting them (see trees.h)
 * ============================================================================= */

#include "game/trees.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"

/* Noise layers of their own, so trees never line up with the land's hills. */
enum { SALT_FOREST = 20, SALT_CHANCE = 21, SALT_JITTER_X = 22, SALT_JITTER_Z = 23, SALT_SIZE = 24, SALT_KIND = 25, SALT_TURN = 26 };

/* The signed distance from 'a' to 'b' round the wrapping grid. */
static int wrapped_delta(int a, int b)
{
    return land_wrap(b - a + LAND_CELLS / 2) - LAND_CELLS / 2;
}

/* True if tile (i, j) may hold a tree: land, off the pad (and its ramp),
 * and not too steep (the height change across the tile, per unit). */
static bool fertile(const Land *land, int i, int j)
{
    if (land_tile_is_sea(land, i, j)) return false;
    const int keep_clear = tune.land_pad_radius + tune.land_pad_ramp + 1;
    if (SDL_abs(wrapped_delta(land->pad_i, i)) <= keep_clear && SDL_abs(wrapped_delta(land->pad_j, j)) <= keep_clear) return false;
    const float h[4] = { land_corner(land, i, j), land_corner(land, i + 1, j), land_corner(land, i, j + 1), land_corner(land, i + 1, j + 1) };
    float lo = h[0], hi = h[0];
    for (int k = 1; k < 4; k++) {
        lo = SDL_min(lo, h[k]);
        hi = SDL_max(hi, h[k]);
    }
    return (hi - lo) / tune.land_tile_size <= tune.tree_max_slope;
}

void trees_plant(Trees *t, const Land *land, Uint64 seed)
{
    SDL_memset(t, 0, sizeof *t);
    const float tile = tune.land_tile_size;
    for (int j = 0; j < LAND_CELLS; j++) {
        for (int i = 0; i < LAND_CELLS; i++) {
            if (t->count >= TREE_MAX) return;
            /* How wooded this place is: 0 outside the woods, rising to 1 in their hearts. */
            const float forest = land_noise(seed, SALT_FOREST, tune.tree_forest_period, i, j);
            const float woods = clampf((forest - tune.tree_forest_edge) / SDL_max(0.01f, 1.0f - tune.tree_forest_edge), 0.0f, 1.0f);
            if (land_hash01(seed, SALT_CHANCE, i, j) >= woods * tune.tree_density) continue;
            if (!fertile(land, i, j)) continue;
            const float x = ((float)i + 0.5f + (land_hash01(seed, SALT_JITTER_X, i, j) - 0.5f) * 0.6f) * tile;
            const float z = ((float)j + 0.5f + (land_hash01(seed, SALT_JITTER_Z, i, j) - 0.5f) * 0.6f) * tile;
            Tree *tree = &t->items[t->count++];
            *tree = (Tree){
                .base   = vec3(x, land_height_at(land, x, z), z),
                .scale  = 0.75f + 0.5f * land_hash01(seed, SALT_SIZE, i, j),
                .yaw    = land_hash01(seed, SALT_TURN, i, j) * 2.0f * SDL_PI_F,
                .kind   = land_hash01(seed, SALT_KIND, i, j) < tune.tree_orb_share ? TREE_ORB : TREE_SPIRE,
                .active = true,
            };
        }
    }
}

float tree_top(const Tree *tree)
{
    return tree->base.y + tune.tree_height * tree->scale;
}

int trees_hit(const Trees *t, Vec3 p)
{
    const float size = land_world_size();
    for (int n = 0; n < t->count; n++) {
        const Tree *tree = &t->items[n];
        if (!tree->active || p.y < tree->base.y || p.y > tree_top(tree)) continue;
        /* The shortest way round the wrapping world. */
        const float dx = SDL_fmodf(p.x - tree->base.x + size * 1.5f, size) - size * 0.5f;
        const float dz = SDL_fmodf(p.z - tree->base.z + size * 1.5f, size) - size * 0.5f;
        const float reach = tune.tree_hit_radius * tree->scale;
        if (dx * dx + dz * dz <= reach * reach) return n;
    }
    return -1;
}
