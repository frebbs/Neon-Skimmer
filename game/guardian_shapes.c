/* =============================================================================
 * game/guardian_shapes.c: what the five guardians look like (art direction)
 *
 * Render3d Mesh3 shapes in their own units (about 1 round the middle, the
 * origin in the middle, facing +z), dark fills outlined in neon like the
 * other enemies, with a second outline colour (slot 3) for their marks:
 *   THE BROODHIVE    a hanging lantern of cells, crimson and gold, with
 *                    tendrils under it;
 *   THE DUNE RAM     a low armoured wedge with a prow, two blade horns and
 *                    skids, hot orange;
 *   THE TIDE SERPENT a long head with a crest and whiskers (its body is
 *                    beads with fins, drawn behind it), violet and cyan;
 *   THE CRAG BASTION a six-sided turret on three legs with twin barrels;
 *   THE SHARD MOTHER a tall crystal ringed with six shards, magenta and ice.
 * Each is the game's own design. The tables are 'static const': data built
 * into the program; a Mesh3 only points at them.
 * ============================================================================= */

#include "game/guardian_shapes.h"

static const Vec3 HIVE_POINTS[] = {
    { 0.0f, 1.15f, 0.0f }, { 0.0f, 0.55f, 0.62f }, { 0.537f, 0.55f, 0.31f },
    { 0.537f, 0.55f, -0.31f }, { 0.0f, 0.55f, -0.62f }, { -0.537f, 0.55f, -0.31f },
    { -0.537f, 0.55f, 0.31f }, { 0.5f, -0.05f, 0.866f }, { 1.0f, -0.05f, 0.0f },
    { 0.5f, -0.05f, -0.866f }, { -0.5f, -0.05f, -0.866f }, { -1.0f, -0.05f, 0.0f },
    { -0.5f, -0.05f, 0.866f }, { 0.0f, -0.6f, 0.62f }, { 0.537f, -0.6f, 0.31f },
    { 0.537f, -0.6f, -0.31f }, { 0.0f, -0.6f, -0.62f }, { -0.537f, -0.6f, -0.31f },
    { -0.537f, -0.6f, 0.31f }, { 0.0f, -1.05f, 0.0f }, { 0.3f, -1.65f, 0.1f },
    { -0.3f, -1.55f, -0.15f }, { 0.05f, -1.75f, 0.35f }, { -0.1f, -1.6f, -0.4f },
};
static const Mesh3Line HIVE_LINES[] = {
    { 19, 20, 0 }, { 19, 21, 0 }, { 14, 22, 0 }, { 17, 23, 0 },
};
static const Mesh3Face HIVE_FACES[] = {
    { 0, 1, 2, 2, 1, MESH3_EDGES_ALL }, { 0, 2, 3, 2, 1, MESH3_EDGES_ALL }, { 0, 3, 4, 2, 1, MESH3_EDGES_ALL },
    { 0, 4, 5, 2, 1, MESH3_EDGES_ALL }, { 0, 5, 6, 2, 1, MESH3_EDGES_ALL }, { 0, 6, 1, 2, 1, MESH3_EDGES_ALL },
    { 1, 7, 2, 2, 1, MESH3_EDGES_ALL }, { 2, 7, 8, 2, 3, MESH3_EDGES_ALL }, { 2, 8, 3, 2, 3, MESH3_EDGES_ALL },
    { 3, 8, 9, 2, 1, MESH3_EDGES_ALL }, { 3, 9, 4, 2, 1, MESH3_EDGES_ALL }, { 4, 9, 10, 2, 3, MESH3_EDGES_ALL },
    { 4, 10, 5, 2, 3, MESH3_EDGES_ALL }, { 5, 10, 11, 2, 1, MESH3_EDGES_ALL }, { 5, 11, 6, 2, 1, MESH3_EDGES_ALL },
    { 6, 11, 12, 2, 3, MESH3_EDGES_ALL }, { 6, 12, 1, 2, 3, MESH3_EDGES_ALL }, { 1, 12, 7, 2, 1, MESH3_EDGES_ALL },
    { 13, 14, 7, 2, 3, MESH3_EDGES_ALL }, { 14, 8, 7, 2, 1, MESH3_EDGES_ALL }, { 14, 15, 8, 2, 1, MESH3_EDGES_ALL },
    { 15, 9, 8, 2, 3, MESH3_EDGES_ALL }, { 15, 16, 9, 2, 3, MESH3_EDGES_ALL }, { 16, 10, 9, 2, 1, MESH3_EDGES_ALL },
    { 16, 17, 10, 2, 1, MESH3_EDGES_ALL }, { 17, 11, 10, 2, 3, MESH3_EDGES_ALL }, { 17, 18, 11, 2, 3, MESH3_EDGES_ALL },
    { 18, 12, 11, 2, 1, MESH3_EDGES_ALL }, { 18, 13, 12, 2, 1, MESH3_EDGES_ALL }, { 13, 7, 12, 2, 3, MESH3_EDGES_ALL },
    { 19, 14, 13, 2, 1, MESH3_EDGES_ALL }, { 19, 15, 14, 2, 1, MESH3_EDGES_ALL }, { 19, 16, 15, 2, 1, MESH3_EDGES_ALL },
    { 19, 17, 16, 2, 1, MESH3_EDGES_ALL }, { 19, 18, 17, 2, 1, MESH3_EDGES_ALL }, { 19, 13, 18, 2, 1, MESH3_EDGES_ALL },
};

static const Vec3 RAM_POINTS[] = {
    { 0.0f, -0.05f, 1.45f }, { 0.0f, 0.3f, 1.0f }, { -0.75f, 0.0f, 0.55f },
    { 0.75f, 0.0f, 0.55f }, { -0.85f, 0.0f, -0.95f }, { 0.85f, 0.0f, -0.95f },
    { 0.0f, 0.5f, -0.55f }, { 0.0f, 0.55f, 0.25f }, { 0.0f, -0.4f, -0.1f },
    { 0.0f, 0.15f, -1.35f }, { -1.05f, 0.35f, 1.25f }, { 1.05f, 0.35f, 1.25f },
    { -0.6f, -0.45f, 0.6f }, { -0.6f, -0.45f, -0.8f }, { 0.6f, -0.45f, 0.6f },
    { 0.6f, -0.45f, -0.8f },
};
static const Mesh3Line RAM_LINES[] = {
    { 12, 13, 0 }, { 14, 15, 0 }, { 2, 12, 0 }, { 4, 13, 0 },
    { 3, 14, 0 }, { 5, 15, 0 },
};
static const Mesh3Face RAM_FACES[] = {
    { 0, 2, 1, 2, 1, MESH3_EDGES_ALL }, { 0, 1, 3, 2, 1, MESH3_EDGES_ALL }, { 1, 2, 7, 2, 3, MESH3_EDGES_ALL },
    { 1, 7, 3, 2, 3, MESH3_EDGES_ALL }, { 2, 4, 6, 2, 1, MESH3_EDGES_ALL }, { 2, 6, 7, 2, 1, MESH3_EDGES_ALL },
    { 3, 7, 6, 2, 1, MESH3_EDGES_ALL }, { 3, 6, 5, 2, 1, MESH3_EDGES_ALL }, { 4, 9, 6, 2, 1, MESH3_EDGES_ALL },
    { 5, 6, 9, 2, 1, MESH3_EDGES_ALL }, { 0, 8, 2, 2, 1, MESH3_EDGES_ALL }, { 0, 3, 8, 2, 1, MESH3_EDGES_ALL },
    { 2, 8, 4, 2, 1, MESH3_EDGES_ALL }, { 3, 5, 8, 2, 1, MESH3_EDGES_ALL }, { 4, 8, 9, 2, 1, MESH3_EDGES_ALL },
    { 5, 9, 8, 2, 1, MESH3_EDGES_ALL }, { 2, 10, 0, 2, 3, MESH3_EDGES_ALL }, { 3, 0, 11, 2, 3, MESH3_EDGES_ALL },
};

static const Vec3 SERPENT_POINTS[] = {
    { 0.0f, 0.0f, 1.4f }, { -0.35f, 0.15f, 0.7f }, { 0.35f, 0.15f, 0.7f },
    { 0.0f, -0.3f, 1.1f }, { -0.55f, 0.0f, 0.0f }, { 0.55f, 0.0f, 0.0f },
    { 0.0f, 0.55f, 0.1f }, { 0.0f, 0.35f, -0.9f }, { -0.4f, -0.05f, -0.8f },
    { 0.4f, -0.05f, -0.8f }, { 0.0f, -0.45f, -0.1f }, { 0.0f, 1.1f, -0.25f },
    { -0.75f, 0.1f, 1.25f }, { 0.75f, 0.1f, 1.25f },
};
static const Mesh3Line SERPENT_LINES[] = {
    { 1, 12, 0 }, { 2, 13, 0 },
};
static const Mesh3Face SERPENT_FACES[] = {
    { 0, 1, 2, 2, 1, MESH3_EDGES_ALL }, { 1, 6, 2, 2, 1, MESH3_EDGES_ALL }, { 1, 4, 6, 2, 1, MESH3_EDGES_ALL },
    { 2, 6, 5, 2, 1, MESH3_EDGES_ALL }, { 4, 8, 7, 2, 1, MESH3_EDGES_ALL }, { 4, 7, 6, 2, 1, MESH3_EDGES_ALL },
    { 5, 6, 7, 2, 1, MESH3_EDGES_ALL }, { 5, 7, 9, 2, 1, MESH3_EDGES_ALL }, { 0, 3, 1, 2, 1, MESH3_EDGES_ALL },
    { 0, 2, 3, 2, 1, MESH3_EDGES_ALL }, { 1, 3, 4, 2, 1, MESH3_EDGES_ALL }, { 2, 5, 3, 2, 1, MESH3_EDGES_ALL },
    { 3, 10, 4, 2, 1, MESH3_EDGES_ALL }, { 3, 5, 10, 2, 1, MESH3_EDGES_ALL }, { 4, 10, 8, 2, 1, MESH3_EDGES_ALL },
    { 5, 9, 10, 2, 1, MESH3_EDGES_ALL }, { 8, 10, 9, 2, 1, MESH3_EDGES_ALL }, { 6, 11, 7, 2, 3, MESH3_EDGES_ALL },
};

static const Vec3 SEGMENT_POINTS[] = {
    { 0.0f, 1.0f, 0.0f }, { 0.0f, -1.0f, 0.0f }, { 1.0f, 0.0f, 0.0f },
    { -1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, -1.0f },
    { 0.0f, 1.7f, -0.6f },
};
static const Mesh3Face SEGMENT_FACES[] = {
    { 0, 2, 4, 2, 1, MESH3_EDGES_ALL }, { 0, 4, 3, 2, 1, MESH3_EDGES_ALL }, { 0, 3, 5, 2, 1, MESH3_EDGES_ALL },
    { 0, 5, 2, 2, 1, MESH3_EDGES_ALL }, { 1, 4, 2, 2, 1, MESH3_EDGES_ALL }, { 1, 3, 4, 2, 1, MESH3_EDGES_ALL },
    { 1, 5, 3, 2, 1, MESH3_EDGES_ALL }, { 1, 2, 5, 2, 1, MESH3_EDGES_ALL }, { 0, 6, 5, 2, 3, MESH3_EDGES_ALL },
};

static const Vec3 BASTION_POINTS[] = {
    { 0.0f, 0.0f, 1.0f }, { 0.866f, 0.0f, 0.5f }, { 0.866f, 0.0f, -0.5f },
    { 0.0f, 0.0f, -1.0f }, { -0.866f, 0.0f, -0.5f }, { -0.866f, 0.0f, 0.5f },
    { 0.0f, 0.3f, 0.8f }, { 0.693f, 0.3f, 0.4f }, { 0.693f, 0.3f, -0.4f },
    { 0.0f, 0.3f, -0.8f }, { -0.693f, 0.3f, -0.4f }, { -0.693f, 0.3f, 0.4f },
    { 0.0f, 0.85f, -0.1f }, { 0.0f, -0.25f, 0.0f }, { -0.18f, 0.55f, 0.3f },
    { -0.18f, 0.6f, 1.7f }, { 0.18f, 0.55f, 0.3f }, { 0.18f, 0.6f, 1.7f },
    { 0.0f, -0.8f, 1.45f }, { 1.256f, -0.8f, -0.725f }, { -1.256f, -0.8f, -0.725f },
};
static const Mesh3Line BASTION_LINES[] = {
    { 14, 15, 0 }, { 16, 17, 0 }, { 0, 18, 0 }, { 2, 19, 0 },
    { 4, 20, 0 },
};
static const Mesh3Face BASTION_FACES[] = {
    { 0, 1, 6, 2, 1, MESH3_EDGES_ALL }, { 1, 7, 6, 2, 1, MESH3_EDGES_ALL }, { 1, 2, 7, 2, 1, MESH3_EDGES_ALL },
    { 2, 8, 7, 2, 1, MESH3_EDGES_ALL }, { 2, 3, 8, 2, 1, MESH3_EDGES_ALL }, { 3, 9, 8, 2, 1, MESH3_EDGES_ALL },
    { 3, 4, 9, 2, 1, MESH3_EDGES_ALL }, { 4, 10, 9, 2, 1, MESH3_EDGES_ALL }, { 4, 5, 10, 2, 1, MESH3_EDGES_ALL },
    { 5, 11, 10, 2, 1, MESH3_EDGES_ALL }, { 5, 0, 11, 2, 1, MESH3_EDGES_ALL }, { 0, 6, 11, 2, 1, MESH3_EDGES_ALL },
    { 12, 6, 7, 2, 1, MESH3_EDGES_ALL }, { 12, 7, 8, 2, 3, MESH3_EDGES_ALL }, { 12, 8, 9, 2, 1, MESH3_EDGES_ALL },
    { 12, 9, 10, 2, 3, MESH3_EDGES_ALL }, { 12, 10, 11, 2, 1, MESH3_EDGES_ALL }, { 12, 11, 6, 2, 3, MESH3_EDGES_ALL },
    { 13, 1, 0, 2, 1, MESH3_EDGES_ALL }, { 13, 2, 1, 2, 1, MESH3_EDGES_ALL }, { 13, 3, 2, 2, 1, MESH3_EDGES_ALL },
    { 13, 4, 3, 2, 1, MESH3_EDGES_ALL }, { 13, 5, 4, 2, 1, MESH3_EDGES_ALL }, { 13, 0, 5, 2, 1, MESH3_EDGES_ALL },
    { 14, 16, 17, 2, 3, MESH3_EDGES_ALL }, { 14, 17, 15, 2, 3, MESH3_EDGES_ALL },
};

static const Vec3 MOTHER_POINTS[] = {
    { 0.0f, 1.5f, 0.0f }, { 0.0f, -1.3f, 0.0f }, { 0.0f, 0.1f, 0.65f },
    { 0.563f, 0.1f, 0.325f }, { 0.563f, 0.1f, -0.325f }, { 0.0f, 0.1f, -0.65f },
    { -0.563f, 0.1f, -0.325f }, { -0.563f, 0.1f, 0.325f }, { 0.775f, 0.55f, 1.342f },
    { 1.55f, -0.35f, 0.0f }, { 0.775f, 0.55f, -1.342f }, { -0.775f, -0.35f, -1.342f },
    { -1.55f, 0.55f, 0.0f }, { -0.775f, -0.35f, 1.342f },
};
static const Mesh3Line MOTHER_LINES[] = {
    { 0, 8, 0 }, { 0, 10, 0 }, { 0, 12, 0 },
};
static const Mesh3Face MOTHER_FACES[] = {
    { 0, 2, 3, 2, 1, MESH3_EDGES_ALL }, { 1, 3, 2, 2, 1, MESH3_EDGES_ALL }, { 0, 3, 4, 2, 1, MESH3_EDGES_ALL },
    { 1, 4, 3, 2, 1, MESH3_EDGES_ALL }, { 0, 4, 5, 2, 1, MESH3_EDGES_ALL }, { 1, 5, 4, 2, 1, MESH3_EDGES_ALL },
    { 0, 5, 6, 2, 1, MESH3_EDGES_ALL }, { 1, 6, 5, 2, 1, MESH3_EDGES_ALL }, { 0, 6, 7, 2, 1, MESH3_EDGES_ALL },
    { 1, 7, 6, 2, 1, MESH3_EDGES_ALL }, { 0, 7, 2, 2, 1, MESH3_EDGES_ALL }, { 1, 2, 7, 2, 1, MESH3_EDGES_ALL },
    { 2, 8, 3, 2, 3, MESH3_EDGES_ALL }, { 3, 9, 4, 2, 3, MESH3_EDGES_ALL }, { 4, 10, 5, 2, 3, MESH3_EDGES_ALL },
    { 5, 11, 6, 2, 3, MESH3_EDGES_ALL }, { 6, 12, 7, 2, 3, MESH3_EDGES_ALL }, { 7, 13, 2, 2, 3, MESH3_EDGES_ALL },
};

#define COUNT(a) ((int)(sizeof (a) / sizeof (a)[0]))
#define MESH(n) { n##_POINTS, COUNT(n##_POINTS), n##_LINES, COUNT(n##_LINES), n##_FACES, COUNT(n##_FACES) }

static const Mesh3 MESHES[REALM_COUNT] = {
    [REALM_VERDANT] = MESH(HIVE),
    [REALM_DUNES]   = MESH(RAM),
    [REALM_REEF]    = MESH(SERPENT),
    [REALM_CRAGS]   = MESH(BASTION),
    [REALM_FROST]   = MESH(MOTHER),
};
static const Mesh3 SEGMENT = { SEGMENT_POINTS, COUNT(SEGMENT_POINTS), NULL, 0, SEGMENT_FACES, COUNT(SEGMENT_FACES) };

static const Color PALETTES[REALM_COUNT][4] = {
    [REALM_VERDANT] = { { 1.0f, 0.3f, 0.8f, 1.0f }, { 1.0f, 0.15f, 0.35f, 1.0f }, { 0.18f, 0.0f, 0.05f, 1.0f }, { 1.0f, 0.75f, 0.2f, 1.0f } },
    [REALM_DUNES]   = { { 1.0f, 0.75f, 0.3f, 1.0f }, { 1.0f, 0.45f, 0.1f, 1.0f }, { 0.16f, 0.06f, 0.0f, 1.0f }, { 1.0f, 0.2f, 0.3f, 1.0f } },
    [REALM_REEF]    = { { 0.3f, 0.9f, 1.0f, 1.0f }, { 0.85f, 0.25f, 1.0f, 1.0f }, { 0.1f, 0.0f, 0.12f, 1.0f }, { 0.3f, 1.0f, 0.9f, 1.0f } },
    [REALM_CRAGS]   = { { 1.0f, 0.6f, 0.3f, 1.0f }, { 1.0f, 0.3f, 0.2f, 1.0f }, { 0.12f, 0.03f, 0.08f, 1.0f }, { 0.95f, 0.8f, 1.0f, 1.0f } },
    [REALM_FROST]   = { { 1.0f, 0.6f, 0.95f, 1.0f }, { 1.0f, 0.3f, 0.9f, 1.0f }, { 0.1f, 0.02f, 0.12f, 1.0f }, { 0.6f, 0.95f, 1.0f, 1.0f } },
};

static RealmId valid(RealmId r)
{
    return (r >= 0 && r < REALM_COUNT) ? r : REALM_VERDANT;
}

const Mesh3 *guardian_mesh(RealmId realm)    { return &MESHES[valid(realm)]; }
const Mesh3 *guardian_segment_mesh(void)     { return &SEGMENT; }
const Color *guardian_palette(RealmId realm) { return PALETTES[valid(realm)]; }
