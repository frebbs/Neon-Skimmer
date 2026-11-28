/* =============================================================================
 * game/art_atlas.h: where each picture is in the atlas (assets/sprites/atlas.png)
 *
 * One image holds every picture the 3D scene uses, so the whole scene can be
 * drawn with one texture (the engine's atlas mode, render/renderer.h). It is a
 * 4 x 4 grid of square CELLS; tools/build_atlas.py makes it, and its CELLS
 * table must agree with this one. Texture coordinates run 0..1 across the
 * whole atlas: cell (col, row) spans col/4 .. (col+1)/4 across and row/4 ..
 * (row+1)/4 down.
 *
 * The ground textures each span ATLAS_TEXTURE_TILES x ATLAS_TEXTURE_TILES land
 * tiles, so their repeat is not obvious; the pad picture spans a whole pad.
 * The trees stand on the bottom edge of their cells, centred; their width and
 * height as shares of the cell were measured when the atlas was built.
 * ============================================================================= */
#pragma once

#include "core/math.h"

enum { ATLAS_GRID = 4, ATLAS_TEXTURE_TILES = 4 };

typedef enum AtlasCell {
    ATLAS_LAND_LOW, ATLAS_LAND_MID, ATLAS_LAND_HIGH, ATLAS_SEA,
    ATLAS_BLIGHT, ATLAS_PAD, ATLAS_WHITE, ATLAS_SPARE,
    ATLAS_TREE_SPIRE, ATLAS_TREE_ORB, ATLAS_TREE_SPIRE_BLIGHT, ATLAS_TREE_ORB_BLIGHT,
} AtlasCell;

/* The top left corner of a cell, in texture coordinates. */
static inline Vec2 atlas_cell_origin(AtlasCell cell)
{
    const int col = (int)cell % ATLAS_GRID, row = (int)cell / ATLAS_GRID;   /* whole-number division on purpose: the row */
    return vec2((float)col / (float)ATLAS_GRID, (float)row / (float)ATLAS_GRID);
}

/* The size of a cell in texture coordinates. */
#define ATLAS_CELL_UV (1.0f / (float)ATLAS_GRID)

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
