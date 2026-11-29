/* =============================================================================
 * game/trees.c: planting the trees, and hitting them (see trees.h)
 * ============================================================================= */

#include "game/trees.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"
#include "core/hash.h"    /* hash_lattice01 */
#include "physics/scatter.h"   /* scatter_plant, ScatterGrid: where trees grow, and hitting them */
#include "game/realms.h"

/* Each world's two kinds: [0] its main one, [1] the other (art direction,
 * like its colours; how many of each is tuned: tune.tree_other_share). */
static const TreeKind REALM_KINDS[REALM_COUNT][2] = {
    [REALM_VERDANT] = { TREE_SPIRE, TREE_ORB },
    [REALM_DUNES]   = { TREE_CACTUS, TREE_SPIRE },    /* a few dry spires among the cacti */
    [REALM_REEF]    = { TREE_PALM, TREE_ORB },
    [REALM_CRAGS]   = { TREE_NEEDLE, TREE_SPIRE },    /* hardy spires in the valleys */
    [REALM_FROST]   = { TREE_CRYSTAL, TREE_SPIRE },   /* frosted spires */
};

/* A kind's tuning column: tune.tree_kind_height and tree_hit_radius have one per kind. */
_Static_assert(sizeof tune.tree_hit_radius / sizeof tune.tree_hit_radius[0] == TREE_KIND_COUNT, "one tree_* column per kind");
_Static_assert(sizeof tune.tree_kind_height / sizeof tune.tree_kind_height[0] == TREE_KIND_COUNT, "one tree_* column per kind");

TreeKind trees_realm_kind(int realm, int which)
{
    const int r = (realm >= 0 && realm < REALM_COUNT) ? realm : REALM_VERDANT;
    return REALM_KINDS[r][which != 0];
}

/* Noise layers of their own, so trees never line up with the land's hills. */
enum { SALT_FOREST = 20, SALT_CHANCE = 21, SALT_JITTER_X = 22, SALT_JITTER_Z = 23, SALT_SIZE = 24, SALT_KIND = 25, SALT_TURN = 26 };

/* The engine's rules for where trees grow (physics/scatter.h): in the
 * woods of a slow noise, thinned by a hash, a little off each tile's middle,
 * never in the sea, on steep ground (the height change across a tile, per
 * unit) or on a pad and its ramp. */
static ScatterRules plant_rules(int realm)
{
    return (ScatterRules){
        .salt_density = SALT_FOREST, .salt_chance = SALT_CHANCE, .salt_jitter_x = SALT_JITTER_X, .salt_jitter_z = SALT_JITTER_Z,
        .period = tune.tree_forest_period, .edge = tune.tree_forest_edge, .density = tune.tree_density[realm],
        .jitter = 0.6f, .max_slope = tune.tree_max_slope, .pad_margin = tune.land_pad_ramp + 1,
    };
}

void trees_plant(Trees *t, const Land *land, Uint64 seed)
{
    SDL_memset(t, 0, sizeof *t);
    /* The world's tuning columns (a world out of range counts as VERDANT). */
    const int realm = (land->realm >= 0 && land->realm < REALM_COUNT) ? land->realm : REALM_VERDANT;
    const ScatterRules rules = plant_rules(realm);
    t->count = scatter_plant(t->spots, TREE_MAX, &land->map, seed, &rules);
    /* Each spot's tile, hashed, gives its tree's size, turn and kind. */
    const float other = tune.tree_other_share[realm];
    for (int n = 0; n < t->count; n++) {
        const ScatterSpot *s = &t->spots[n];
        t->items[n] = (Tree){
            .base   = s->pos,
            .scale  = 0.75f + 0.5f * hash_lattice01(seed, SALT_SIZE, s->i, s->j),
            .yaw    = hash_lattice01(seed, SALT_TURN, s->i, s->j) * 2.0f * SDL_PI_F,
            .kind   = trees_realm_kind(realm, hash_lattice01(seed, SALT_KIND, s->i, s->j) < other),
            .active = true,
        };
    }
    /* The hit test's buckets: wide enough round a point for the widest tree
     * (its kind's radius at the largest scale, 1.25). */
    float reach = 0.0f;
    for (int k = 0; k < TREE_KIND_COUNT; k++) reach = SDL_max(reach, tune.tree_hit_radius[k] * 1.25f);
    scatter_grid_build(&t->grid, t->spots, t->count, &land->map, TREES_BUCKET_TILES, reach);
}

int trees_blighted(const Trees *t)
{
    int n = 0;
    for (int k = 0; k < t->count; k++) n += t->items[k].active && t->items[k].blighted;
    return n;
}

/* A kind out of range counts as a spire, so a bad value never reads past a table. */
static int kind_column(TreeKind kind)
{
    return (kind >= 0 && kind < TREE_KIND_COUNT) ? (int)kind : (int)TREE_SPIRE;
}

float tree_size(const Tree *tree)
{
    return tune.tree_height * tune.tree_kind_height[kind_column(tree->kind)] * tree->scale;
}

float tree_top(const Tree *tree)
{
    return tree->base.y + tree_size(tree);
}

/* What the hit test asks of tree 'n': it counts while it stands, as an
 * upright cylinder of its kind's radius times its scale, up to its top.
 * 'ctx' is the Trees, handed back by scatter_grid_hit. */
static bool tree_solid(const void *ctx, int n, float *radius, float *top)
{
    const Tree *tree = &((const Trees *)ctx)->items[n];
    if (!tree->active) return false;
    *radius = tune.tree_hit_radius[kind_column(tree->kind)] * tree->scale;
    *top = tree_top(tree);
    return true;
}

int trees_hit(const Trees *t, Vec3 p)
{
    /* The nearest copy of each tree round the wrapping world (the fmod
     * form: right while p is inside the world or less than half a width
     * outside it, as every caller's point is: physics/wrap.h). */
    return scatter_grid_hit(&t->grid, t->spots, p, tree_solid, t);
}
