/* =============================================================================
 * game/enemy_shapes.c: what the enemies look like (art direction)
 *
 * Render3d Mesh3 shapes in their own units (size 1, origin in the middle),
 * dark fills outlined in neon, like the trees. A SEEDER is a pod like a
 * cut gem with spore threads hanging under it, in the blight's crimson and
 * magenta; a HUNTER is a flat arrowhead with a fin, in hot red.
 * ============================================================================= */

#include "game/enemy_shapes.h"

static const Vec3 SEEDER_POINTS[] = {
    { 0.0f, 0.75f, 0.0f },                                                       /* 0 top */
    { -0.6f, 0.1f, 0.0f }, { 0.0f, 0.1f, -0.6f }, { 0.6f, 0.1f, 0.0f }, { 0.0f, 0.1f, 0.6f },   /* 1-4 its waist */
    { 0.0f, -0.5f, 0.0f },                                                       /* 5 bottom */
    { -0.3f, -0.9f, 0.1f }, { 0.25f, -1.0f, -0.2f }, { 0.1f, -0.85f, 0.3f },     /* 6-8 the threads' ends */
};
static const Mesh3Line SEEDER_LINES[] = { { 5, 6, 0 }, { 5, 7, 0 }, { 5, 8, 0 } };
static const Mesh3Face SEEDER_FACES[] = {
    { 1, 2, 0, 2, 1, MESH3_EDGES_ALL }, { 2, 3, 0, 2, 1, MESH3_EDGES_ALL },
    { 3, 4, 0, 2, 1, MESH3_EDGES_ALL }, { 4, 1, 0, 2, 1, MESH3_EDGES_ALL },
    { 2, 1, 5, 2, 1, MESH3_EDGES_ALL }, { 3, 2, 5, 2, 1, MESH3_EDGES_ALL },
    { 4, 3, 5, 2, 1, MESH3_EDGES_ALL }, { 1, 4, 5, 2, 1, MESH3_EDGES_ALL },
};

static const Vec3 HUNTER_POINTS[] = {
    { 0.0f, 0.0f, 1.2f },                                                        /* 0 nose (it faces +z) */
    { -0.9f, 0.0f, -0.6f }, { 0.9f, 0.0f, -0.6f },                               /* 1-2 wing tips */
    { 0.0f, 0.0f, -0.3f },                                                       /* 3 the tail's notch */
    { 0.0f, 0.4f, -0.5f },                                                       /* 4 the fin's top */
};
static const Mesh3Line HUNTER_LINES[] = { { 3, 4, 0 }, { 0, 4, 0 } };
static const Mesh3Face HUNTER_FACES[] = {
    { 0, 1, 3, 2, 1, MESH3_EDGES_ALL }, { 0, 3, 2, 2, 1, MESH3_EDGES_ALL },
};

#define COUNT(a) ((int)(sizeof (a) / sizeof (a)[0]))

static const Mesh3 MESHES[ENEMY_KIND_COUNT] = {
    [ENEMY_SEEDER] = { SEEDER_POINTS, COUNT(SEEDER_POINTS), SEEDER_LINES, COUNT(SEEDER_LINES), SEEDER_FACES, COUNT(SEEDER_FACES) },
    [ENEMY_HUNTER] = { HUNTER_POINTS, COUNT(HUNTER_POINTS), HUNTER_LINES, COUNT(HUNTER_LINES), HUNTER_FACES, COUNT(HUNTER_FACES) },
};

static const Color PALETTES[ENEMY_KIND_COUNT][3] = {
    [ENEMY_SEEDER] = { { 1.0f, 0.3f, 0.8f, 1.0f }, { 1.0f, 0.15f, 0.4f, 1.0f }, { 0.2f, 0.0f, 0.06f, 1.0f } },
    [ENEMY_HUNTER] = { { 1.0f, 0.6f, 0.2f, 1.0f }, { 1.0f, 0.25f, 0.1f, 1.0f }, { 0.18f, 0.03f, 0.0f, 1.0f } },
    /* A guardian draws its own shape (game/guardian_shapes.c): this is its dot on the map. */
    [ENEMY_GUARDIAN] = { { 1.0f, 0.6f, 1.0f, 1.0f }, { 1.0f, 0.45f, 1.0f, 1.0f }, { 0.15f, 0.0f, 0.15f, 1.0f } },
};

static EnemyKind valid(EnemyKind k)
{
    return (k >= 0 && k < ENEMY_KIND_COUNT) ? k : ENEMY_SEEDER;
}

const Mesh3 *enemy_mesh(EnemyKind kind)    { return &MESHES[valid(kind)]; }
const Color *enemy_palette(EnemyKind kind) { return PALETTES[valid(kind)]; }

Color enemy_bolt_color(void)
{
    return (Color){ 1.0f, 0.45f, 0.15f, 1.0f };
}

Color enemy_map_color(EnemyKind kind)
{
    return PALETTES[valid(kind)][1];
}
