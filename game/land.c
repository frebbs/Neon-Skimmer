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
 * always gives the same answer.
 * ============================================================================= */

#include "game/land.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"

/* A repeatable "random" number in 0..1 for a lattice point (an integer
 * hash: the same inputs always give the same output). */
static float lattice(Uint64 seed, int octave, int i, int j)
{
    Uint64 h = seed ^ 0x9E3779B97F4A7C15ull;
    h ^= (Uint64)(Uint32)octave * 0xBF58476D1CE4E5B9ull;
    h ^= (Uint64)(Uint32)i * 0x94D049BB133111EBull;
    h ^= (Uint64)(Uint32)j * 0xD6E8FEB86659FD93ull;
    h ^= h >> 31; h *= 0x7FB5D329728EA185ull;
    h ^= h >> 27; h *= 0x81DADEF4BC2DD44Dull;
    h ^= h >> 33;
    return (float)(h >> 40) / (float)(1ull << 24);   /* the top 24 bits: exact in a float */
}

/* Smoothstep: 0 at t = 0, 1 at t = 1, with a flat start and end, so the
 * blend between lattice points has no visible creases. */
static float smooth(float t)
{
    return t * t * (3.0f - 2.0f * t);
}

/* One octave at corner (i, j): its lattice is every 'period' corners
 * (a power of two that divides LAND_CELLS, so it wraps cleanly). */
static float octave_value(Uint64 seed, int octave, int period, int i, int j)
{
    const int cells = LAND_CELLS / period;   /* lattice points across the world */
    const int li = i / period, lj = j / period;
    const float fx = smooth((float)(i % period) / (float)period);
    const float fz = smooth((float)(j % period) / (float)period);
    const float a = lattice(seed, octave, li, lj);
    const float b = lattice(seed, octave, (li + 1) % cells, lj);
    const float c = lattice(seed, octave, li, (lj + 1) % cells);
    const float d = lattice(seed, octave, (li + 1) % cells, (lj + 1) % cells);
    const float top = a + (b - a) * fx, bottom = c + (d - c) * fx;
    return top + (bottom - top) * fz;
}

/* The largest power of two not above 'n', at least 1 and at most LAND_CELLS. */
static int power_of_two_below(int n)
{
    int p = 1;
    while (p * 2 <= n && p * 2 <= LAND_CELLS) p *= 2;
    return p;
}

/* Raw noise, 0..1, at corner (i, j). */
static float noise(Uint64 seed, int realm, int i, int j)
{
    int period = power_of_two_below(tune.land_base_period[realm]);
    float sum = 0.0f, amplitude = 1.0f, total = 0.0f;
    for (int o = 0; o < tune.land_octaves && period >= 1; o++) {
        sum += octave_value(seed, o, period, i, j) * amplitude;
        total += amplitude;
        amplitude *= tune.land_roughness[realm];
        period /= 2;
    }
    return total > 0.0f ? sum / total : 0.0f;
}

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
                *h = height + (*h - height) * smooth(t);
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
        const int i = (int)(lattice(seed, SALT_OUTPOST, t, 0) * (float)LAND_CELLS);
        const int j = (int)(lattice(seed, SALT_OUTPOST, t, 1) * (float)LAND_CELLS);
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
            const float n = noise(seed, realm, i, j);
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

float land_noise(Uint64 seed, int salt, int period, int i, int j)
{
    return octave_value(seed, salt, power_of_two_below(period), land_wrap(i), land_wrap(j));
}

float land_hash01(Uint64 seed, int salt, int i, int j)
{
    return lattice(seed, salt, i, j);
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
