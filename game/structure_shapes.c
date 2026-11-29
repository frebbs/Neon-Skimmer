/* =============================================================================
 * game/structure_shapes.c: what the things on the ground look like (art
 * direction)
 *
 * Render3d Mesh3 shapes standing on their origin, 1 unit tall, dark fills
 * outlined in neon like the trees and the enemies:
 *   GROWTH  a twisted thorn spire of the blight: a five-sided root, a
 *           waist turned a fifth of a turn, a spike, and thorns standing
 *           out from the waist; crimson and magenta.
 *   SITE    a settlement: a low block under a pointed roof, with a mast
 *           and its aerials on top; cool teal (dead greys once lost).
 *   FLAK    a squat six-sided turret with a dome and twin barrels tipped
 *           up; the blight's dark red, outlined in hot orange.
 * The points were laid out by hand (the rings at even angles).
 * ============================================================================= */

#include "game/structure_shapes.h"

static const Vec3 GROWTH_POINTS[] = {
    { 0.0f, 0.0f, 0.22f }, { 0.209f, 0.0f, 0.068f }, { 0.129f, 0.0f, -0.178f }, { -0.129f, 0.0f, -0.178f }, { -0.209f, 0.0f, 0.068f },   /* 0-4 the root */
    { 0.065f, 0.45f, 0.089f }, { 0.105f, 0.45f, -0.034f }, { 0.0f, 0.45f, -0.11f }, { -0.105f, 0.45f, -0.034f }, { -0.065f, 0.45f, 0.089f },   /* 5-9 the waist */
    { 0.0f, 1.0f, 0.0f },   /* 10 the tip */
    { 0.176f, 0.62f, 0.243f }, { 0.285f, 0.62f, -0.093f }, { 0.0f, 0.62f, -0.3f }, { -0.285f, 0.62f, -0.093f }, { -0.176f, 0.62f, 0.243f },   /* 11-15 the thorns' points */
};
static const Mesh3Line GROWTH_LINES[] = {
    { 5, 11, 0 }, { 6, 12, 0 }, { 7, 13, 0 }, { 8, 14, 0 }, { 9, 15, 0 },
};
static const Mesh3Face GROWTH_FACES[] = {
    { 0, 1, 5, 2, 1, MESH3_EDGES_ALL }, { 0, 5, 9, 2, 1, MESH3_EDGES_ALL },
    { 1, 2, 6, 2, 1, MESH3_EDGES_ALL }, { 1, 6, 5, 2, 1, MESH3_EDGES_ALL },
    { 2, 3, 7, 2, 1, MESH3_EDGES_ALL }, { 2, 7, 6, 2, 1, MESH3_EDGES_ALL },
    { 3, 4, 8, 2, 1, MESH3_EDGES_ALL }, { 3, 8, 7, 2, 1, MESH3_EDGES_ALL },
    { 4, 0, 9, 2, 1, MESH3_EDGES_ALL }, { 4, 9, 8, 2, 1, MESH3_EDGES_ALL },
    { 5, 6, 10, 2, 1, MESH3_EDGES_ALL }, { 6, 7, 10, 2, 1, MESH3_EDGES_ALL },
    { 7, 8, 10, 2, 1, MESH3_EDGES_ALL }, { 8, 9, 10, 2, 1, MESH3_EDGES_ALL },
    { 9, 5, 10, 2, 1, MESH3_EDGES_ALL },
};

static const Vec3 SITE_POINTS[] = {
    { -0.55f, 0.0f, -0.55f }, { 0.55f, 0.0f, -0.55f }, { 0.55f, 0.0f, 0.55f }, { -0.55f, 0.0f, 0.55f },   /* 0-3 the block's foot */
    { -0.55f, 0.35f, -0.55f }, { 0.55f, 0.35f, -0.55f }, { 0.55f, 0.35f, 0.55f }, { -0.55f, 0.35f, 0.55f },   /* 4-7 its top */
    { 0.0f, 0.62f, 0.0f }, { 0.0f, 1.0f, 0.0f },   /* 8 the roof's point, 9 the mast's top */
    { -0.2f, 0.88f, 0.1f }, { 0.2f, 0.92f, -0.1f },   /* 10-11 the aerials' ends */
};
static const Mesh3Line SITE_LINES[] = { { 8, 9, 0 }, { 9, 10, 0 }, { 9, 11, 0 } };
static const Mesh3Face SITE_FACES[] = {
    { 0, 1, 5, 2, 1, MESH3_EDGES_ALL }, { 0, 5, 4, 2, 1, MESH3_EDGES_ALL }, { 4, 5, 8, 2, 1, MESH3_EDGES_ALL },
    { 1, 2, 6, 2, 1, MESH3_EDGES_ALL }, { 1, 6, 5, 2, 1, MESH3_EDGES_ALL }, { 5, 6, 8, 2, 1, MESH3_EDGES_ALL },
    { 2, 3, 7, 2, 1, MESH3_EDGES_ALL }, { 2, 7, 6, 2, 1, MESH3_EDGES_ALL }, { 6, 7, 8, 2, 1, MESH3_EDGES_ALL },
    { 3, 0, 4, 2, 1, MESH3_EDGES_ALL }, { 3, 4, 7, 2, 1, MESH3_EDGES_ALL }, { 7, 4, 8, 2, 1, MESH3_EDGES_ALL },
};

static const Vec3 FLAK_POINTS[] = {
    { 0.0f, 0.0f, 0.6f }, { 0.52f, 0.0f, 0.3f }, { 0.52f, 0.0f, -0.3f },
    { 0.0f, 0.0f, -0.6f }, { -0.52f, 0.0f, -0.3f }, { -0.52f, 0.0f, 0.3f },   /* 0-5 the foot */
    { 0.0f, 0.45f, 0.42f }, { 0.364f, 0.45f, 0.21f }, { 0.364f, 0.45f, -0.21f },
    { 0.0f, 0.45f, -0.42f }, { -0.364f, 0.45f, -0.21f }, { -0.364f, 0.45f, 0.21f },   /* 6-11 the shoulder */
    { 0.0f, 0.62f, 0.0f },   /* 12 the dome's top */
    { -0.12f, 0.55f, 0.0f }, { -0.12f, 1.0f, 0.4f },   /* 13-14 the left barrel */
    { 0.12f, 0.55f, 0.0f }, { 0.12f, 1.0f, 0.4f },   /* 15-16 the right barrel */
};
static const Mesh3Line FLAK_LINES[] = { { 13, 14, 0 }, { 15, 16, 0 } };
static const Mesh3Face FLAK_FACES[] = {
    { 0, 1, 7, 2, 1, MESH3_EDGES_ALL }, { 0, 7, 6, 2, 1, MESH3_EDGES_ALL }, { 6, 7, 12, 2, 1, MESH3_EDGES_ALL },
    { 1, 2, 8, 2, 1, MESH3_EDGES_ALL }, { 1, 8, 7, 2, 1, MESH3_EDGES_ALL }, { 7, 8, 12, 2, 1, MESH3_EDGES_ALL },
    { 2, 3, 9, 2, 1, MESH3_EDGES_ALL }, { 2, 9, 8, 2, 1, MESH3_EDGES_ALL }, { 8, 9, 12, 2, 1, MESH3_EDGES_ALL },
    { 3, 4, 10, 2, 1, MESH3_EDGES_ALL }, { 3, 10, 9, 2, 1, MESH3_EDGES_ALL }, { 9, 10, 12, 2, 1, MESH3_EDGES_ALL },
    { 4, 5, 11, 2, 1, MESH3_EDGES_ALL }, { 4, 11, 10, 2, 1, MESH3_EDGES_ALL }, { 10, 11, 12, 2, 1, MESH3_EDGES_ALL },
    { 5, 0, 6, 2, 1, MESH3_EDGES_ALL }, { 5, 6, 11, 2, 1, MESH3_EDGES_ALL }, { 11, 6, 12, 2, 1, MESH3_EDGES_ALL },
};

/* The number of items in a static array: its bytes over one item's. */
#define COUNT(a) ((int)(sizeof (a) / sizeof (a)[0]))

static const Mesh3 MESHES[STRUCTURE_KIND_COUNT] = {
    [STRUCTURE_GROWTH] = { GROWTH_POINTS, COUNT(GROWTH_POINTS), GROWTH_LINES, COUNT(GROWTH_LINES), GROWTH_FACES, COUNT(GROWTH_FACES) },
    [STRUCTURE_SITE]   = { SITE_POINTS, COUNT(SITE_POINTS), SITE_LINES, COUNT(SITE_LINES), SITE_FACES, COUNT(SITE_FACES) },
    [STRUCTURE_FLAK]   = { FLAK_POINTS, COUNT(FLAK_POINTS), FLAK_LINES, COUNT(FLAK_LINES), FLAK_FACES, COUNT(FLAK_FACES) },
};

static const Color PALETTES[STRUCTURE_KIND_COUNT][3] = {
    [STRUCTURE_GROWTH] = { { 1.0f, 0.35f, 0.85f, 1.0f }, { 1.0f, 0.15f, 0.45f, 1.0f }, { 0.22f, 0.0f, 0.08f, 1.0f } },
    [STRUCTURE_SITE]   = { { 0.6f, 1.0f, 0.9f, 1.0f }, { 0.3f, 0.95f, 0.85f, 1.0f }, { 0.02f, 0.14f, 0.16f, 1.0f } },
    [STRUCTURE_FLAK]   = { { 1.0f, 0.7f, 0.3f, 1.0f }, { 1.0f, 0.42f, 0.12f, 1.0f }, { 0.2f, 0.02f, 0.03f, 1.0f } },
};
static const Color RUIN[3] = { { 0.35f, 0.35f, 0.4f, 1.0f }, { 0.4f, 0.38f, 0.42f, 1.0f }, { 0.06f, 0.05f, 0.07f, 1.0f } };

static StructureKind valid(StructureKind k)
{
    return (k >= 0 && k < STRUCTURE_KIND_COUNT) ? k : STRUCTURE_GROWTH;
}

const Mesh3 *structure_mesh(StructureKind kind) { return &MESHES[valid(kind)]; }

const Color *structure_palette(StructureKind kind, bool ruined)
{
    return ruined ? RUIN : PALETTES[valid(kind)];
}

Color structure_map_color(StructureKind kind)
{
    return PALETTES[valid(kind)][1];
}

Color structure_shell_color(void)
{
    return (Color){ 1.0f, 0.45f, 0.7f, 1.0f };
}
