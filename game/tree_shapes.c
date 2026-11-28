/* =============================================================================
 * game/tree_shapes.c: what the trees look like (art direction)
 *
 * Each kind is a render3d Mesh3: points in the tree's own units (its full
 * height is 1, its origin where the trunk meets the ground), a trunk line,
 * and triangle faces filled dark and outlined in neon. The palette slots:
 *   0 the trunk, 1 the crown's outline, 2 the crown's fill.
 * The colours are here, in code, like every colour of the game.
 * ============================================================================= */

#include "game/tree_shapes.h"

/* A SPIRE: two four-sided tiers, the upper one smaller. */
static const Vec3 SPIRE_POINTS[] = {
    { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.22f, 0.0f },                              /* 0-1 trunk */
    { -0.30f, 0.20f, -0.30f }, { 0.30f, 0.20f, -0.30f },                         /* 2-5 lower tier's base */
    { 0.30f, 0.20f, 0.30f }, { -0.30f, 0.20f, 0.30f },
    { 0.0f, 0.72f, 0.0f },                                                       /* 6 lower tier's tip */
    { -0.20f, 0.50f, -0.20f }, { 0.20f, 0.50f, -0.20f },                         /* 7-10 upper tier's base */
    { 0.20f, 0.50f, 0.20f }, { -0.20f, 0.50f, 0.20f },
    { 0.0f, 1.0f, 0.0f },                                                        /* 11 the top */
};
static const Mesh3Line SPIRE_LINES[] = { { 0, 1, 0 } };
static const Mesh3Face SPIRE_FACES[] = {
    /* Each slanted face outlines its two sloping edges and its base edge. */
    { 2, 3, 6, 2, 1, MESH3_EDGES_ALL }, { 3, 4, 6, 2, 1, MESH3_EDGES_ALL },
    { 4, 5, 6, 2, 1, MESH3_EDGES_ALL }, { 5, 2, 6, 2, 1, MESH3_EDGES_ALL },
    { 7, 8, 11, 2, 1, MESH3_EDGES_ALL }, { 8, 9, 11, 2, 1, MESH3_EDGES_ALL },
    { 9, 10, 11, 2, 1, MESH3_EDGES_ALL }, { 10, 7, 11, 2, 1, MESH3_EDGES_ALL },
};

/* An ORB: a crown like a cut gem (eight faces round its middle) on a trunk. */
static const Vec3 ORB_POINTS[] = {
    { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.40f, 0.0f },                               /* 0-1 trunk */
    { 0.0f, 0.32f, 0.0f },                                                       /* 2 the crown's bottom */
    { -0.30f, 0.64f, 0.0f }, { 0.0f, 0.64f, -0.30f },                            /* 3-6 its widest ring */
    { 0.30f, 0.64f, 0.0f }, { 0.0f, 0.64f, 0.30f },
    { 0.0f, 1.0f, 0.0f },                                                        /* 7 the top */
};
static const Mesh3Line ORB_LINES[] = { { 0, 1, 0 } };
static const Mesh3Face ORB_FACES[] = {
    { 3, 4, 2, 2, 1, MESH3_EDGES_ALL }, { 4, 5, 2, 2, 1, MESH3_EDGES_ALL },
    { 5, 6, 2, 2, 1, MESH3_EDGES_ALL }, { 6, 3, 2, 2, 1, MESH3_EDGES_ALL },
    { 3, 4, 7, 2, 1, MESH3_EDGES_ALL }, { 4, 5, 7, 2, 1, MESH3_EDGES_ALL },
    { 5, 6, 7, 2, 1, MESH3_EDGES_ALL }, { 6, 3, 7, 2, 1, MESH3_EDGES_ALL },
};

/* 'sizeof array / sizeof array[0]': how many entries a table has. */
#define COUNT(a) ((int)(sizeof (a) / sizeof (a)[0]))

static const Mesh3 MESHES[TREE_KIND_COUNT] = {
    [TREE_SPIRE] = { SPIRE_POINTS, COUNT(SPIRE_POINTS), SPIRE_LINES, COUNT(SPIRE_LINES), SPIRE_FACES, COUNT(SPIRE_FACES) },
    [TREE_ORB]   = { ORB_POINTS, COUNT(ORB_POINTS), ORB_LINES, COUNT(ORB_LINES), ORB_FACES, COUNT(ORB_FACES) },
};

/* Lime spires and sea-green orbs, on amber trunks; once blighted, crimson
 * and magenta on a dead grey trunk. */
static const Color PALETTES[TREE_KIND_COUNT][3] = {
    [TREE_SPIRE] = { { 0.9f, 0.55f, 0.2f, 1.0f }, { 0.45f, 1.0f, 0.3f, 1.0f }, { 0.03f, 0.14f, 0.03f, 1.0f } },
    [TREE_ORB]   = { { 0.9f, 0.55f, 0.2f, 1.0f }, { 0.2f, 1.0f, 0.7f, 1.0f }, { 0.02f, 0.13f, 0.09f, 1.0f } },
};
static const Color BLIGHTED[TREE_KIND_COUNT][3] = {
    [TREE_SPIRE] = { { 0.5f, 0.45f, 0.5f, 1.0f }, { 1.0f, 0.12f, 0.3f, 1.0f }, { 0.18f, 0.0f, 0.05f, 1.0f } },
    [TREE_ORB]   = { { 0.5f, 0.45f, 0.5f, 1.0f }, { 1.0f, 0.25f, 0.8f, 1.0f }, { 0.16f, 0.0f, 0.12f, 1.0f } },
};

const Mesh3 *tree_mesh(TreeKind kind)
{
    return &MESHES[(kind >= 0 && kind < TREE_KIND_COUNT) ? kind : TREE_SPIRE];
}

const Color *tree_palette(TreeKind kind, bool blighted)
{
    const TreeKind k = (kind >= 0 && kind < TREE_KIND_COUNT) ? kind : TREE_SPIRE;
    return blighted ? BLIGHTED[k] : PALETTES[k];
}
