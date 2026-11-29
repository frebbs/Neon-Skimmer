/* =============================================================================
 * game/trees.h: the trees (and the other props) on the land
 *
 * Each world has its own two kinds of "tree" (trees_realm_kind): VERDANT
 * spires and orbs, DUNES cacti and a few dry spires, REEF palms, CRAGS rock
 * needles among spires, FROST ice crystals. All are trees to the rules:
 * solid, taken by the blight, burnt by a shot once blighted.
 *
 * Trees grow in FORESTS: a slow noise over the land says where the woods
 * are, and within them each tile may hold one tree, a little off its middle.
 * None grow in the sea, on or beside a landing pad, or on steep ground. They are made at
 * the start of a game from the seed alone, like the land, and are solid:
 * flying into one is a crash. (Later, the blight spreads to them.)
 *
 * A fixed pool with an 'active' flag per tree (no malloc), embedded in the
 * World.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "game/land.h"
#include "physics/scatter.h"
#include "render3d/math3d.h"

/* Enough for the most wooded world (REEF) on a 256 x 256 land: about 4500
 * trees there; 28 bytes a tree and 20 a spot, so about 300 KB with the
 * hit test's buckets (about 50 KB), in the World. */
enum { TREE_MAX = 6144 };

typedef enum TreeKind {
    TREE_SPIRE,    /* tall and pointed: two stacked tiers */
    TREE_ORB,      /* a round crown on a short trunk */
    TREE_CACTUS,   /* a column with two arms (DUNES) */
    TREE_PALM,     /* a leaning trunk and drooping fronds (REEF) */
    TREE_NEEDLE,   /* a crooked spike of rock (CRAGS) */
    TREE_CRYSTAL,  /* a cluster of ice shards (FROST) */
    TREE_KIND_COUNT
} TreeKind;

typedef struct Tree {
    Vec3     base;     /* where its trunk meets the ground */
    float    scale;    /* times tune.tree_height and its kind's tune.tree_kind_height */
    float    yaw;      /* how it is turned (radians): trees are not all alike */
    TreeKind kind;
    bool     blighted;   /* the blight got into it: it spreads the blight to its tile until it is shot */
    bool     active;     /* false once burnt */
} Tree;

/* The hit test's buckets, in tiles across (physics/scatter.h's ScatterGrid). */
enum { TREES_BUCKET_TILES = 8 };

typedef struct Trees {
    Tree        items[TREE_MAX];
    int         count;             /* items[0 .. count-1] were planted */
    ScatterSpot spots[TREE_MAX];   /* where each grew (spots[n] is items[n]'s place and tile) */
    ScatterGrid grid;              /* the spots sorted into buckets, for trees_hit */
} Trees;

/* Plants the trees of the land made from 'seed' (tune.tree_*), of the
 * kinds of its world (land->realm). */
void trees_plant(Trees *t, const Land *land, Uint64 seed);

/* The kinds world 'realm' (a RealmId) grows: 'which' 0 its main kind, 1 its
 * other kind, a tune.tree_other_share[realm] of its trees. */
TreeKind trees_realm_kind(int realm, int which);

/* The tree whose trunk or crown the point 'p' is inside, or -1. A tree is
 * solid as an upright cylinder: its kind's tune.tree_hit_radius wide
 * (times its scale), from the ground to its top. The world wraps, so the nearest copy
 * of each tree counts. */
int trees_hit(const Trees *t, Vec3 p);

/* How many living trees are blighted. */
int trees_blighted(const Trees *t);

/* How tall a tree is, units (its kind's height, times its scale). */
float tree_size(const Tree *tree);

/* The height of a tree's top above the sea's 0. */
float tree_top(const Tree *tree);
