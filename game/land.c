/* =============================================================================
 * game/land.c: making the landscape (see land.h)
 *
 * The land is the engine's height map (physics/heightmap.h): fractal value
 * noise stretched and shaped, flat sea below the sea level, a flat home pad
 * in the middle of the world and outposts on dry land, far apart. This file
 * hands it one world's numbers (its column of the tune.land_* rows) and
 * answers the game's questions about the land through it.
 * ============================================================================= */

#include "game/land.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"

void land_generate(Land *land, Uint64 seed, int realm)
{
    const int sz = (int)(sizeof tune.land_shape / sizeof tune.land_shape[0]);
    realm = (realm >= 0 && realm < sz) ? realm : 0;
    land->realm = realm;
    /* The numbers are copied into the shape: nothing keeps a pointer to the tuning. */
    const HeightMapShape shape = {
        .size = LAND_CELLS, .tile = tune.land_tile_size,
        .octaves = tune.land_octaves, .base_period = tune.land_base_period[realm],
        .roughness = tune.land_roughness[realm], .shape = tune.land_shape[realm],
        .height_max = tune.land_height_max[realm], .sea_share = tune.land_sea_level[realm],
        .pad_radius = tune.land_pad_radius, .pad_ramp = tune.land_pad_ramp, .pad_height = tune.land_pad_height,
        .outposts = tune.land_outposts[realm], .outpost_spacing = tune.land_outpost_spacing,
    };
    heightmap_generate(&land->map, seed, &shape);
}

float land_corner(const Land *land, int i, int j)
{
    return heightmap_corner(&land->map, i, j);
}

float land_height_at(const Land *land, float x, float z)
{
    return heightmap_height_at(&land->map, x, z);
}

bool land_tile_is_sea(const Land *land, int i, int j)
{
    return heightmap_tile_is_sea(&land->map, i, j);
}

int land_pad_at(const Land *land, int i, int j)
{
    return heightmap_pad_at(&land->map, i, j);
}

bool land_near_pad(const Land *land, int i, int j, int margin)
{
    return heightmap_near_pad(&land->map, i, j, margin);
}

float land_world_size(void)
{
    return (float)LAND_CELLS * tune.land_tile_size;
}
