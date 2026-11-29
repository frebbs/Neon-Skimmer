/* =============================================================================
 * game/land.h: the landscape, a height map that wraps at its edges
 *
 * The land is a square grid of LAND_CELLS x LAND_CELLS corner heights. Tile
 * (i, j) is the square between corners (i, j) and (i + 1, j + 1). The grid
 * WRAPS: corner LAND_CELLS is corner 0 again, so the world has no edge.
 * Flying off one side brings the craft back on the opposite side.
 *
 * Axes: x runs east, z runs north, y is height (up). A corner's place in the
 * world is (i * tile, height, j * tile), where 'tile' is tune.land_tile_size.
 *
 * The heights are made once, at the start of a game, from the seed alone
 * (land_generate), so the same seed always makes the same land. They are
 * plain data embedded in the World: no pointers, nothing to free.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>

/* The grid's size: a power of two, so that wrapping is a cheap bit mask
 * and every power-of-two noise period divides it evenly. 256 x 256 floats
 * is 256 KB, which is why a World is never put on the stack. (Decided
 * 2026-11-28: 256, up from 128, for more to explore; the hills keep their
 * size, so there are four times as many.) The blight's grid is the
 * engine's physics/spread.h, which holds up to 256 x 256 since 0.14.1. */
enum { LAND_CELLS = 256 };

/* The most landing pads a land has: the home pad and its outposts. */
enum { LAND_PADS_MAX = 16 };

typedef struct Land {
    float height[LAND_CELLS][LAND_CELLS];   /* [j][i]: row j (north), column i (east), in game units */
    int   realm;                            /* the world it is part of (a RealmId, game/realms.h): its kind of land */
    float height_max;                       /* the highest a corner can be (that world's tune.land_height_max) */
    float sea_level;                        /* the height of the sea: no corner is lower */
    int   pad_i, pad_j;                     /* the home pad's middle corner (also pads 0) */
    int   pad_count;                        /* pads in use: the home pad, then the outposts */
    int   pads_i[LAND_PADS_MAX], pads_j[LAND_PADS_MAX];   /* each pad's middle corner */
} Land;

/* Wraps any whole number into 0 .. LAND_CELLS - 1 (negative ones too). */
static inline int land_wrap(int i)
{
    return i & (LAND_CELLS - 1);   /* two's complement: -1 & 255 == 255 */
}

/* Fills the land from 'seed' and the tuning values of world 'realm' (its
 * column of the tune.land_* rows): rolling noise, flattened into sea below
 * the sea level, a flat home pad in the middle of the world and up to
 * tune.land_outposts flat outpost pads, on dry land and well apart. Every
 * pad is a SAFE landing spot. */
void land_generate(Land *land, Uint64 seed, int realm);

/* The height of corner (i, j); any i and j, wrapped. */
float land_corner(const Land *land, int i, int j);

/* The height under the world point (x, z), between the four corners round
 * it (bilinear). Any x and z, wrapped. */
float land_height_at(const Land *land, float x, float z);

/* True if tile (i, j) is sea: all four of its corners at the sea level. */
bool land_tile_is_sea(const Land *land, int i, int j);

/* The pad that tile (i, j) is part of (0 = the home pad), or -1. A pad's
 * tiles are the square of tune.land_pad_radius tiles each way round its
 * middle corner. */
int land_pad_at(const Land *land, int i, int j);

/* True if tile (i, j) is within 'margin' tiles of any pad's tiles. */
bool land_near_pad(const Land *land, int i, int j, int margin);

/* The signed distance from 'a' to 'b' round the wrapping grid (-128 .. 127). */
static inline int land_delta(int a, int b)
{
    return land_wrap(b - a + LAND_CELLS / 2) - LAND_CELLS / 2;
}

/* The width (and depth) of the whole world in game units. */
float land_world_size(void);

/* Smooth value noise, 0..1, at corner (i, j): random values every 'period'
 * corners (rounded down to a power of two) blended between, wrapping with
 * the world. 'salt' gives other layers from the same seed (the land uses
 * 0..7). For things scattered over the land: forests, the blight's sources. */
float land_noise(Uint64 seed, int salt, int period, int i, int j);

/* A repeatable "random" number in 0..1 for (seed, salt, i, j). */
float land_hash01(Uint64 seed, int salt, int i, int j);
