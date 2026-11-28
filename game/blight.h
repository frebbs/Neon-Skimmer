/* =============================================================================
 * game/blight.h: the blight, the threat of the game
 *
 * The blight lives on the land's TILES. Each wave it starts from a few
 * SOURCES, far from the home pad, and spreads from tile to tile
 * (game/physics/spread.h) at a pace that rises with the wave and the
 * difficulty. It never takes the sea, nor the landing pads and the ground
 * just round them: those are the SAFE places to land.
 *
 * It gets into the TREES: a tree on a blighted tile is blighted for good,
 * and takes its tile back every step until it is shot down. Shots that hit
 * the ground clean the tiles where they land.
 *
 * Plain data, embedded in the World; the randomness is the World's.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "core/rng.h"
#include "game/land.h"
#include "game/physics/spread.h"
#include "game/trees.h"

typedef struct Blight {
    Spread grid;          /* one cell per land tile: taken = blighted */
    float  step_timer;    /* seconds until the next spreading step */
    int    land_tiles;    /* tiles it could ever take (for the share it covers) */
} Blight;

/* A clean land: the sea and the pads (with tune.blight_pad_margin tiles
 * round them) blocked for good. */
void blight_init(Blight *b, const Land *land);

/* Starts 'count' sources at random tiles it may take, at least
 * tune.blight_source_distance tiles from the home pad. How many it placed. */
int blight_seed(Blight *b, const Land *land, Rng *rng, int count);

/* Spreads it when its step comes ('chance': the chance a blighted tile
 * passes it on at a step), into the trees on blighted tiles, and from the
 * blighted trees back to their tiles. Returns how many trees it took. */
int blight_update(Blight *b, Trees *trees, Rng *rng, float chance, float dt);

/* True if the tile under the world point (x, z) is blighted. */
bool blight_at(const Blight *b, float x, float z);

/* Cleans the tiles within 'radius' tiles of the world point (x, z); how many were blighted. */
int blight_clean(Blight *b, float x, float z, int radius);

/* The share of the land it covers now, 0..1. */
float blight_share(const Blight *b);
