/* =============================================================================
 * game/trees.h: the trees on the land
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
#include "render3d/math3d.h"

enum { TREE_MAX = 1536 };

typedef enum TreeKind {
    TREE_SPIRE,    /* tall and pointed: two stacked tiers */
    TREE_ORB,      /* a round crown on a short trunk */
    TREE_KIND_COUNT
} TreeKind;

typedef struct Tree {
    Vec3     base;     /* where its trunk meets the ground */
    float    scale;    /* times tune.tree_height */
    float    yaw;      /* how it is turned (radians): trees are not all alike */
    TreeKind kind;
    bool     blighted;   /* the blight got into it: it spreads the blight to its tile until it is shot */
    bool     active;     /* false once burnt */
} Tree;

typedef struct Trees {
    Tree items[TREE_MAX];
    int  count;        /* items[0 .. count-1] were planted */
} Trees;

/* Plants the trees of the land made from 'seed' (tune.tree_*). */
void trees_plant(Trees *t, const Land *land, Uint64 seed);

/* The tree whose trunk or crown the point 'p' is inside, or -1. A tree is
 * solid as an upright cylinder: tune.tree_hit_radius wide (times its
 * scale), from the ground to its top. The world wraps, so the nearest copy
 * of each tree counts. */
int trees_hit(const Trees *t, Vec3 p);

/* How many living trees are blighted. */
int trees_blighted(const Trees *t);

/* The height of a tree's top above the sea's 0. */
float tree_top(const Tree *tree);
