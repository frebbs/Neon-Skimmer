/* =============================================================================
 * game/land.c: making the landscape (see land.h)
 *
 * The heights are VALUE NOISE: random values on coarse grids of several
 * sizes (the "octaves"), each smoothly blended between its grid points, and
 * added together. Coarse octaves make hills and valleys, fine ones make
 * roughness. Each octave's grid wraps, so the sum wraps too.
 *
 * The random values come from a hash of (seed, octave, i, j), not from a
 * generator with state, so any point can be worked out in any order and
 * always gives the same answer. The noise is the engine's (core/noise.h,
 * noise_wrap_fractal on a grid of LAND_CELLS; its hash is core/hash.h's
 * hash_lattice01): this file shapes it into land, sea and pads.
 * ============================================================================= */

#include "game/land.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"
#include "core/hash.h"    /* hash_lattice01 */
#include "core/math.h"    /* smoothstepf */
#include "core/noise.h"   /* noise_wrap_fractal: value noise on a grid that wraps */

/* Flattens the corners within 'radius' of (ci, cj) to 'height', and eases
 * the ring just outside it towards that height, so the pad sits on a
 * plateau instead of a cliff. */
static void flatten(Land *land, int ci, int cj, int radius, float height)
{
    const int ramp = radius + tune.land_pad_ramp;
    for (int dj = -ramp; dj <= ramp; dj++) {
        for (int di = -ramp; di <= ramp; di++) {
            const int d = SDL_max(SDL_abs(di), SDL_abs(dj));   /* square distance: the pad is square */
            float *h = &land->height[land_wrap(cj + dj)][land_wrap(ci + di)];
            if (d <= radius) {
                *h = height;
            } else {
                const float t = (float)(d - radius) / (float)(ramp - radius + 1);
                *h = height + (*h - height) * smoothstepf(t);
            }
        }
    }
}

/* True if a pad at (i, j) would be at least tune.land_outpost_spacing tiles
 * (each way, round the wrapping world) from every pad already placed. */
static bool far_from_pads(const Land *land, int i, int j)
{
    for (int p = 0; p < land->pad_count; p++) {
        const int d = SDL_max(SDL_abs(land_delta(land->pads_i[p], i)), SDL_abs(land_delta(land->pads_j[p], j)));
        if (d < tune.land_outpost_spacing) return false;
    }
    return true;
}

/* The outposts: tried at places picked by the seed's hash, kept where the
 * ground is dry and far enough from every other pad, then flattened at the
 * height of the ground there (at least the pad height above the sea). */
static void place_outposts(Land *land, Uint64 seed)
{
    enum { SALT_OUTPOST = 40, TRIES = 64 };
    const int wanted = SDL_min(tune.land_outposts[land->realm], (int)LAND_PADS_MAX - 1);
    for (int t = 0; t < TRIES * wanted && land->pad_count < wanted + 1; t++) {
        const int i = (int)(hash_lattice01(seed, SALT_OUTPOST, t, 0) * (float)LAND_CELLS);
        const int j = (int)(hash_lattice01(seed, SALT_OUTPOST, t, 1) * (float)LAND_CELLS);
        const float h = land->height[j][i];
        if (h <= land->sea_level + 1.0f || !far_from_pads(land, i, j)) continue;
        flatten(land, i, j, tune.land_pad_radius, SDL_max(h, land->sea_level + tune.land_pad_height));
        land->pads_i[land->pad_count] = i;
        land->pads_j[land->pad_count] = j;
        land->pad_count++;
    }
}

void land_generate(Land *land, Uint64 seed, int realm)
{
    SDL_memset(land, 0, sizeof *land);
    const int sz = (int)(sizeof tune.land_shape / sizeof tune.land_shape[0]);
    realm = (realm >= 0 && realm < sz) ? realm : 0;
    land->realm = realm;
    land->height_max = tune.land_height_max[realm];
    /* Stretch the noise so the lowest corner is 0 and the highest 1: the
     * average of several octaves crowds round the middle otherwise. */
    float lo = 1.0f, hi = 0.0f;
    for (int j = 0; j < LAND_CELLS; j++) {
        for (int i = 0; i < LAND_CELLS; i++) {
            const float n = noise_wrap_fractal(seed, tune.land_octaves, tune.land_base_period[realm],
                                               tune.land_roughness[realm], LAND_CELLS, i, j);
            land->height[j][i] = n;
            lo = SDL_min(lo, n);
            hi = SDL_max(hi, n);
        }
    }
    const float span = hi > lo ? hi - lo : 1.0f;
    land->sea_level = tune.land_sea_level[realm] * land->height_max;
    for (int j = 0; j < LAND_CELLS; j++) {
        for (int i = 0; i < LAND_CELLS; i++) {
            /* A power above 1 widens the valleys and sharpens the peaks. */
            const float n = SDL_powf((land->height[j][i] - lo) / span, tune.land_shape[realm]);
            land->height[j][i] = SDL_max(n * land->height_max, land->sea_level);
        }
    }
    /* The home pad: in the middle of the world, a little above the sea. */
    land->pad_i = LAND_CELLS / 2;
    land->pad_j = LAND_CELLS / 2;
    land->pad_count = 1;
    land->pads_i[0] = land->pad_i;
    land->pads_j[0] = land->pad_j;
    /* At the ground's height there, if that is higher: no pad in a pit. */
    flatten(land, land->pad_i, land->pad_j, tune.land_pad_radius,
            SDL_max(land->height[land->pad_j][land->pad_i], land->sea_level + tune.land_pad_height));
    place_outposts(land, seed);
}

float land_corner(const Land *land, int i, int j)
{
    return land->height[land_wrap(j)][land_wrap(i)];
}

float land_height_at(const Land *land, float x, float z)
{
    const float gx = x / tune.land_tile_size, gz = z / tune.land_tile_size;
    const float fi = SDL_floorf(gx), fj = SDL_floorf(gz);
    const int i = (int)fi, j = (int)fj;
    const float tx = gx - fi, tz = gz - fj;
    const float a = land_corner(land, i, j), b = land_corner(land, i + 1, j);
    const float c = land_corner(land, i, j + 1), d = land_corner(land, i + 1, j + 1);
    const float south = a + (b - a) * tx, north = c + (d - c) * tx;
    return south + (north - south) * tz;
}

bool land_tile_is_sea(const Land *land, int i, int j)
{
    const float s = land->sea_level;
    return land_corner(land, i, j) <= s && land_corner(land, i + 1, j) <= s
        && land_corner(land, i, j + 1) <= s && land_corner(land, i + 1, j + 1) <= s;
}

int land_pad_at(const Land *land, int i, int j)
{
    const int r = tune.land_pad_radius;
    for (int p = 0; p < land->pad_count; p++) {
        const int di = land_delta(land->pads_i[p], i), dj = land_delta(land->pads_j[p], j);
        if (di >= -r && di < r && dj >= -r && dj < r) return p;
    }
    return -1;
}

bool land_near_pad(const Land *land, int i, int j, int margin)
{
    const int r = tune.land_pad_radius + margin;
    for (int p = 0; p < land->pad_count; p++) {
        const int di = land_delta(land->pads_i[p], i), dj = land_delta(land->pads_j[p], j);
        if (di >= -r && di < r && dj >= -r && dj < r) return true;
    }
    return false;
}

float land_world_size(void)
{
    return (float)LAND_CELLS * tune.land_tile_size;
}
