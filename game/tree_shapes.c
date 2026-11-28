/* =============================================================================
 * game/tree_shapes.c: what the trees (and the other props) look like (art direction)
 *
 * Each kind is a render3d Mesh3: points in the prop's own units (its full
 * height is about 1, its origin where it meets the ground), trunk lines if
 * it has a trunk, and triangle faces filled dark and outlined in neon. The
 * palette slots:
 *   0 the trunk, 1 the outline, 2 the fill.
 * A world's props are its own (game/trees.c says which world has which):
 * spires and orbs, cacti, palms, rock needles, ice crystals.
 *
 * A face is three point numbers, its fill slot, its outline slot and which
 * of its edges are outlined (MESH3_EDGE_*). A four-sided face is two
 * triangles; their shared diagonal is left without an outline.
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

/* A CACTUS: a square column with a blunt top and two arms, each arm a flat
 * L (a bend out, then up) on opposite sides. Seen edge-on, an arm is a
 * line of light, which is all a cactus arm needs to be. */
static const Vec3 CACTUS_POINTS[] = {
    { -0.09f, 0.0f, -0.09f }, { 0.09f, 0.0f, -0.09f }, { 0.09f, 0.0f, 0.09f }, { -0.09f, 0.0f, 0.09f },      /* 0-3 the column's foot */
    { -0.09f, 0.86f, -0.09f }, { 0.09f, 0.86f, -0.09f }, { 0.09f, 0.86f, 0.09f }, { -0.09f, 0.86f, 0.09f },  /* 4-7 its shoulders */
    { 0.0f, 1.0f, 0.0f },                                                                                     /* 8 its top */
    { -0.09f, 0.34f, 0.0f }, { -0.30f, 0.34f, 0.0f }, { -0.30f, 0.68f, 0.0f }, { -0.20f, 0.68f, 0.0f },      /* 9-15 the left arm */
    { -0.20f, 0.44f, 0.0f }, { -0.09f, 0.44f, 0.0f }, { -0.25f, 0.76f, 0.0f },
    { 0.09f, 0.26f, 0.0f }, { 0.28f, 0.26f, 0.0f }, { 0.28f, 0.56f, 0.0f }, { 0.19f, 0.56f, 0.0f },          /* 16-22 the right arm, lower */
    { 0.19f, 0.35f, 0.0f }, { 0.09f, 0.35f, 0.0f }, { 0.235f, 0.63f, 0.0f },
};
/* Each side of the column (two triangles), then its top (outlined up its slopes). */
#define CACTUS_SIDE(k, k1) { k, k1, 4 + (k1), 2, 1, MESH3_EDGE_AB | MESH3_EDGE_BC }, \
                           { k, 4 + (k1), 4 + (k), 2, 1, MESH3_EDGE_BC | MESH3_EDGE_CA }, \
                           { 4 + (k), 4 + (k1), 8, 2, 1, MESH3_EDGE_BC | MESH3_EDGE_CA }
/* An arm from its seven points (a: where it leaves the column ... g: its tip). */
#define CACTUS_ARM(a) { a, (a) + 1, (a) + 4, 2, 1, MESH3_EDGE_AB }, { a, (a) + 4, (a) + 5, 2, 1, MESH3_EDGE_BC }, \
                      { (a) + 1, (a) + 2, (a) + 4, 2, 1, MESH3_EDGE_AB }, { (a) + 2, (a) + 3, (a) + 4, 2, 1, MESH3_EDGE_BC }, \
                      { (a) + 2, (a) + 3, (a) + 6, 2, 1, MESH3_EDGE_BC | MESH3_EDGE_CA }
static const Mesh3Face CACTUS_FACES[] = {
    CACTUS_SIDE(0, 1), CACTUS_SIDE(1, 2), CACTUS_SIDE(2, 3), CACTUS_SIDE(3, 0),
    CACTUS_ARM(9), CACTUS_ARM(16),
};

/* A PALM: a leaning trunk (three lines) and five fronds drooping from its
 * crown, each a raised middle and a tip hanging lower. */
static const Vec3 PALM_POINTS[] = {
    { 0.0f, 0.0f, 0.0f }, { 0.04f, 0.30f, 0.0f }, { 0.10f, 0.60f, 0.0f }, { 0.16f, 0.86f, 0.0f },   /* 0-3 trunk; 3 the crown */
    { 0.33f, 0.94f, 0.13f }, { 0.60f, 0.64f, 0.14f }, { 0.37f, 0.94f, -0.01f },                       /* 4-18 the fronds: */
    { 0.09f, 0.94f, 0.20f }, { 0.17f, 0.64f, 0.46f }, { 0.23f, 0.94f, 0.20f },                        /* one side of the middle, */
    { -0.05f, 0.94f, 0.00f }, { -0.28f, 0.64f, 0.15f }, { -0.01f, 0.94f, 0.13f },                     /* the tip, the other side */
    { 0.10f, 0.94f, -0.20f }, { -0.12f, 0.64f, -0.37f }, { -0.02f, 0.94f, -0.12f },
    { 0.33f, 0.94f, -0.12f }, { 0.43f, 0.64f, -0.38f }, { 0.22f, 0.94f, -0.20f },
};
static const Mesh3Line PALM_LINES[] = { { 0, 1, 0 }, { 1, 2, 0 }, { 2, 3, 0 } };
/* A frond from its first point: crown to middle, then middle to tip (outlined all round but across). */
#define PALM_FROND(a) { 3, a, (a) + 2, 2, 1, MESH3_EDGE_AB | MESH3_EDGE_CA }, \
                      { a, (a) + 1, (a) + 2, 2, 1, MESH3_EDGE_AB | MESH3_EDGE_BC }
static const Mesh3Face PALM_FACES[] = {
    PALM_FROND(4), PALM_FROND(7), PALM_FROND(10), PALM_FROND(13), PALM_FROND(16),
};

/* A NEEDLE of rock: a tall, crooked four-sided spike with a ledge halfway
 * up, and a smaller spike leaning on it. */
static const Vec3 NEEDLE_POINTS[] = {
    { 0.16f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.16f }, { -0.16f, 0.0f, 0.0f }, { 0.0f, 0.0f, -0.16f },   /* 0-3 its foot */
    { 0.13f, 0.5f, 0.02f }, { 0.03f, 0.5f, 0.11f }, { -0.07f, 0.5f, 0.01f }, { 0.03f, 0.5f, -0.08f },   /* 4-7 the ledge */
    { 0.06f, 1.0f, 0.02f },                                                                            /* 8 its point */
    { 0.30f, 0.0f, 0.10f }, { 0.20f, 0.0f, 0.20f }, { 0.12f, 0.0f, 0.08f }, { 0.22f, 0.0f, -0.02f },   /* 9-12 the small one's foot */
    { 0.24f, 0.48f, 0.08f },                                                                           /* 13 its point */
};
#define NEEDLE_SIDE(k, k1) { k, k1, 4 + (k1), 2, 1, MESH3_EDGE_AB | MESH3_EDGE_BC }, \
                           { k, 4 + (k1), 4 + (k), 2, 1, MESH3_EDGE_BC | MESH3_EDGE_CA }, \
                           { 4 + (k), 4 + (k1), 8, 2, 1, MESH3_EDGE_BC | MESH3_EDGE_CA }
static const Mesh3Face NEEDLE_FACES[] = {
    NEEDLE_SIDE(0, 1), NEEDLE_SIDE(1, 2), NEEDLE_SIDE(2, 3), NEEDLE_SIDE(3, 0),
    { 9, 10, 13, 2, 1, MESH3_EDGES_ALL }, { 10, 11, 13, 2, 1, MESH3_EDGES_ALL },
    { 11, 12, 13, 2, 1, MESH3_EDGES_ALL }, { 12, 9, 13, 2, 1, MESH3_EDGES_ALL },
};

/* A CRYSTAL of ice: three shards from one spot, a tall one and two leaning
 * out. Each shard is a point on the ground, a ring of four a third of the
 * way up, and a point at its tip. */
static const Vec3 CRYSTAL_POINTS[] = {
    { 0.00f, 0.00f, 0.00f }, { 0.10f, 0.30f, -0.08f }, { -0.07f, 0.31f, -0.08f },                  /* 0-5 the tall shard */
    { -0.07f, 0.30f, 0.09f }, { 0.10f, 0.29f, 0.09f }, { 0.05f, 1.00f, 0.03f },
    { -0.07f, 0.00f, 0.03f }, { -0.10f, 0.20f, -0.01f }, { -0.21f, 0.14f, -0.01f },                /* 6-11 the left one */
    { -0.21f, 0.13f, 0.11f }, { -0.09f, 0.19f, 0.11f }, { -0.34f, 0.55f, 0.09f },
    { 0.06f, 0.00f, -0.04f }, { 0.17f, 0.10f, -0.14f }, { 0.06f, 0.14f, -0.14f },                  /* 12-17 the right one */
    { 0.08f, 0.17f, -0.03f }, { 0.18f, 0.13f, -0.03f }, { 0.26f, 0.45f, -0.19f },
};
/* A shard from its first point 's': four faces down to its foot, four up to its tip. */
#define CRYSTAL_FACE(s, k, k1) { (s) + 1 + (k), (s) + 1 + (k1), s, 2, 1, MESH3_EDGES_ALL }, \
                               { (s) + 1 + (k), (s) + 1 + (k1), (s) + 5, 2, 1, MESH3_EDGES_ALL }
#define CRYSTAL_SHARD(s) CRYSTAL_FACE(s, 0, 1), CRYSTAL_FACE(s, 1, 2), CRYSTAL_FACE(s, 2, 3), CRYSTAL_FACE(s, 3, 0)
static const Mesh3Face CRYSTAL_FACES[] = { CRYSTAL_SHARD(0), CRYSTAL_SHARD(6), CRYSTAL_SHARD(12) };

/* 'sizeof array / sizeof array[0]': how many entries a table has. */
#define COUNT(a) ((int)(sizeof (a) / sizeof (a)[0]))

static const Mesh3 MESHES[TREE_KIND_COUNT] = {
    [TREE_SPIRE]   = { SPIRE_POINTS, COUNT(SPIRE_POINTS), SPIRE_LINES, COUNT(SPIRE_LINES), SPIRE_FACES, COUNT(SPIRE_FACES) },
    [TREE_ORB]     = { ORB_POINTS, COUNT(ORB_POINTS), ORB_LINES, COUNT(ORB_LINES), ORB_FACES, COUNT(ORB_FACES) },
    /* No trunk: NULL lines, none of them (a pointer to nothing, never read). */
    [TREE_CACTUS]  = { CACTUS_POINTS, COUNT(CACTUS_POINTS), NULL, 0, CACTUS_FACES, COUNT(CACTUS_FACES) },
    [TREE_PALM]    = { PALM_POINTS, COUNT(PALM_POINTS), PALM_LINES, COUNT(PALM_LINES), PALM_FACES, COUNT(PALM_FACES) },
    [TREE_NEEDLE]  = { NEEDLE_POINTS, COUNT(NEEDLE_POINTS), NULL, 0, NEEDLE_FACES, COUNT(NEEDLE_FACES) },
    [TREE_CRYSTAL] = { CRYSTAL_POINTS, COUNT(CRYSTAL_POINTS), NULL, 0, CRYSTAL_FACES, COUNT(CRYSTAL_FACES) },
};

/* The render3d limits: a shape with more points or faces than these would not be drawn whole. */
_Static_assert(sizeof CACTUS_POINTS / sizeof CACTUS_POINTS[0] <= MESH3_MAX_POINTS
               && sizeof CRYSTAL_FACES / sizeof CRYSTAL_FACES[0] <= MESH3_MAX_FACES, "a prop fits a Mesh3");

/* The healthy colours: an amber trunk, and an outline and fill that
 * game/world_draw.c replaces by the world's own (RealmLook.plants). Once
 * blighted, each kind turns its own shade of crimson or magenta, on a dead
 * grey trunk. */
static const Color TRUNK = { 0.9f, 0.55f, 0.2f, 1.0f };
static const Color DEAD  = { 0.5f, 0.45f, 0.5f, 1.0f };
static const Color PALETTES[TREE_KIND_COUNT][3] = {
    [TREE_SPIRE]   = { TRUNK, { 0.45f, 1.0f, 0.3f, 1.0f }, { 0.03f, 0.14f, 0.03f, 1.0f } },
    [TREE_ORB]     = { TRUNK, { 0.2f, 1.0f, 0.7f, 1.0f }, { 0.02f, 0.13f, 0.09f, 1.0f } },
    [TREE_CACTUS]  = { TRUNK, { 0.65f, 0.9f, 0.25f, 1.0f }, { 0.08f, 0.12f, 0.03f, 1.0f } },
    [TREE_PALM]    = { { 0.85f, 0.5f, 0.2f, 1.0f }, { 0.3f, 1.0f, 0.45f, 1.0f }, { 0.04f, 0.13f, 0.06f, 1.0f } },
    [TREE_NEEDLE]  = { TRUNK, { 0.7f, 0.72f, 1.0f, 1.0f }, { 0.09f, 0.09f, 0.13f, 1.0f } },
    [TREE_CRYSTAL] = { TRUNK, { 0.85f, 0.95f, 1.0f, 1.0f }, { 0.11f, 0.12f, 0.13f, 1.0f } },
};
static const Color BLIGHTED[TREE_KIND_COUNT][3] = {
    [TREE_SPIRE]   = { DEAD, { 1.0f, 0.12f, 0.3f, 1.0f }, { 0.18f, 0.0f, 0.05f, 1.0f } },
    [TREE_ORB]     = { DEAD, { 1.0f, 0.25f, 0.8f, 1.0f }, { 0.16f, 0.0f, 0.12f, 1.0f } },
    [TREE_CACTUS]  = { DEAD, { 1.0f, 0.18f, 0.2f, 1.0f }, { 0.18f, 0.0f, 0.03f, 1.0f } },
    [TREE_PALM]    = { DEAD, { 1.0f, 0.2f, 0.55f, 1.0f }, { 0.17f, 0.0f, 0.08f, 1.0f } },
    [TREE_NEEDLE]  = { DEAD, { 0.9f, 0.15f, 0.5f, 1.0f }, { 0.14f, 0.0f, 0.08f, 1.0f } },
    [TREE_CRYSTAL] = { DEAD, { 1.0f, 0.35f, 0.7f, 1.0f }, { 0.2f, 0.02f, 0.12f, 1.0f } },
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
