/* =============================================================================
 * game/art_atlas.h: where each picture is in the atlas (assets/sprites/atlas.png)
 *
 * One image holds every picture the 3D scene uses, so the whole scene can be
 * drawn with one texture (the engine's atlas mode, render/renderer.h). It is a
 * 4 x 4 grid of square CELLS; tools/build_atlas.py makes it, and its tables
 * must agree with these. Texture coordinates run 0..1 across the whole atlas:
 * cell (col, row) spans col/4 .. (col+1)/4 across and row/4 .. (row+1)/4 down.
 *
 * Each world (game/realms.def) has one LAND cell, split in four QUARTERS:
 * its lowland (top left), midland (top right), highland (bottom left) and
 * sea (bottom right), so every world's land has pictures of its own kind. The
 * ground textures tile without a seam and each spans ATLAS_TEXTURE_TILES x
 * ATLAS_TEXTURE_TILES land tiles, so their repeat is not obvious; the blight
 * has a whole cell, the same in every world; the pad picture spans a whole
 * pad. The trees stand on the bottom edge of their cells, centred; their
 * width and height as shares of the cell were measured when the atlas was
 * built.
 * ============================================================================= */
#pragma once

#include "core/math.h"

enum { ATLAS_GRID = 4, ATLAS_TEXTURE_TILES = 4, ATLAS_LANDS = 5 };

typedef enum AtlasCell {
    ATLAS_LAND_0, ATLAS_LAND_1, ATLAS_LAND_2, ATLAS_LAND_3,
    ATLAS_BLIGHT, ATLAS_PAD, ATLAS_WHITE, ATLAS_LAND_4,
    ATLAS_TREE_SPIRE, ATLAS_TREE_ORB, ATLAS_TREE_SPIRE_BLIGHT, ATLAS_TREE_ORB_BLIGHT,
} AtlasCell;

/* The quarters of a land cell, in reading order. */
typedef enum AtlasBand { ATLAS_BAND_LOW, ATLAS_BAND_MID, ATLAS_BAND_HIGH, ATLAS_BAND_SEA } AtlasBand;

/* Each world's land cell, in the order of game/realms.def (VERDANT first). */
static const AtlasCell ATLAS_LAND_CELL[ATLAS_LANDS] = {
    ATLAS_LAND_0, ATLAS_LAND_1, ATLAS_LAND_2, ATLAS_LAND_3, ATLAS_LAND_4,
};

/* The top left corner of a cell, in texture coordinates. */
static inline Vec2 atlas_cell_origin(AtlasCell cell)
{
    const int col = (int)cell % ATLAS_GRID, row = (int)cell / ATLAS_GRID;   /* whole-number division on purpose: the row */
    return vec2((float)col / (float)ATLAS_GRID, (float)row / (float)ATLAS_GRID);
}

/* The size of a cell in texture coordinates, and of a land quarter. */
#define ATLAS_CELL_UV (1.0f / (float)ATLAS_GRID)
#define ATLAS_QUARTER_UV (ATLAS_CELL_UV * 0.5f)

/* The top left corner of world 'land''s picture of 'band' (a quarter of its
 * land cell). A world out of range takes the first world's. */
static inline Vec2 atlas_land_origin(int land, AtlasBand band)
{
    const AtlasCell cell = ATLAS_LAND_CELL[(land >= 0 && land < ATLAS_LANDS) ? land : 0];
    const Vec2 o = atlas_cell_origin(cell);
    const int col = (int)band % 2, row = (int)band / 2;
    return vec2(o.x + (float)col * ATLAS_QUARTER_UV, o.y + (float)row * ATLAS_QUARTER_UV);
}

/* The middle of the white cell: where the atlas mode takes its white. */
static inline Vec2 atlas_white(void)
{
    const Vec2 o = atlas_cell_origin(ATLAS_WHITE);
    return vec2(o.x + ATLAS_CELL_UV * 0.5f, o.y + ATLAS_CELL_UV * 0.5f);
}

/* Each tree picture's width and height as shares of its cell (measured by
 * tools/build_atlas.py; the order of the AtlasCell trees). */
static const float ATLAS_TREE_WIDTH[4]  = { 0.3301f, 0.7148f, 0.4395f, 0.7139f };
static const float ATLAS_TREE_HEIGHT[4] = { 0.9766f, 0.9766f, 0.9766f, 0.9766f };
