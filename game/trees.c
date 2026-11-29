/* =============================================================================
 * game/trees.c: planting the trees, and hitting them (see trees.h)
 * ============================================================================= */

#include "game/trees.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"
#include "core/hash.h"    /* hash_lattice01 */
#include "core/noise.h"   /* noise_wrap: the forests */
#include "physics/wrap.h" /* wrap_delta_fmod */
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

/* True if tile (i, j) may hold a tree: land, off the pad (and its ramp),
 * and not too steep (the height change across the tile, per unit). */
static bool fertile(const Land *land, int i, int j)
{
    if (land_tile_is_sea(land, i, j)) return false;
    if (land_near_pad(land, i, j, tune.land_pad_ramp + 1)) return false;
    const float h[4] = { land_corner(land, i, j), land_corner(land, i + 1, j), land_corner(land, i, j + 1), land_corner(land, i + 1, j + 1) };
    float lo = h[0], hi = h[0];
    for (int k = 1; k < 4; k++) {
        lo = SDL_min(lo, h[k]);
        hi = SDL_max(hi, h[k]);
    }
    return (hi - lo) / tune.land_tile_size <= tune.tree_max_slope;
}

void trees_plant(Trees *t, const Land *land, Uint64 seed)
{
    SDL_memset(t, 0, sizeof *t);
    const float tile = tune.land_tile_size;
    /* The world's tuning columns (a world out of range counts as VERDANT). */
    const int realm = (land->realm >= 0 && land->realm < REALM_COUNT) ? land->realm : REALM_VERDANT;
    const float density = tune.tree_density[realm], other = tune.tree_other_share[realm];
    for (int j = 0; j < LAND_CELLS; j++) {
        for (int i = 0; i < LAND_CELLS; i++) {
            if (t->count >= TREE_MAX) return;
            /* How wooded this place is: 0 outside the woods, rising to 1 in their hearts. */
            const float forest = noise_wrap(seed, SALT_FOREST, tune.tree_forest_period, LAND_CELLS, i, j);
            const float woods = clampf((forest - tune.tree_forest_edge) / SDL_max(0.01f, 1.0f - tune.tree_forest_edge), 0.0f, 1.0f);
            if (hash_lattice01(seed, SALT_CHANCE, i, j) >= woods * density) continue;
            if (!fertile(land, i, j)) continue;
            const float x = ((float)i + 0.5f + (hash_lattice01(seed, SALT_JITTER_X, i, j) - 0.5f) * 0.6f) * tile;
            const float z = ((float)j + 0.5f + (hash_lattice01(seed, SALT_JITTER_Z, i, j) - 0.5f) * 0.6f) * tile;
            Tree *tree = &t->items[t->count++];
            *tree = (Tree){
                .base   = vec3(x, land_height_at(land, x, z), z),
                .scale  = 0.75f + 0.5f * hash_lattice01(seed, SALT_SIZE, i, j),
                .yaw    = hash_lattice01(seed, SALT_TURN, i, j) * 2.0f * SDL_PI_F,
                .kind   = trees_realm_kind(realm, hash_lattice01(seed, SALT_KIND, i, j) < other),
                .active = true,
            };
        }
    }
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

int trees_hit(const Trees *t, Vec3 p)
{
    const float size = land_world_size();
    for (int n = 0; n < t->count; n++) {
        const Tree *tree = &t->items[n];
        if (!tree->active || p.y < tree->base.y || p.y > tree_top(tree)) continue;
        /* The shortest way round the wrapping world (the fmod form: right
         * while p is inside the world or less than half a width outside it,
         * as every caller's point is: physics/wrap.h). */
        const float dx = wrap_delta_fmod(tree->base.x, p.x, size);
        const float dz = wrap_delta_fmod(tree->base.z, p.z, size);
        const float reach = tune.tree_hit_radius[kind_column(tree->kind)] * tree->scale;
        if (dx * dx + dz * dz <= reach * reach) return n;
    }
    return -1;
}
