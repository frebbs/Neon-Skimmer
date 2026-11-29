/* =============================================================================
 * tests/test_props.c: each world's props (game/trees.h, game/tree_shapes.h)
 *
 * The props (trees, cacti, palms, rock needles, ice crystals) are planted
 * from the seed alone, so these tests plant every world's land headless
 * and check what grows where: only the world's own kinds, none in the sea
 * or on a landing pad, each as tall and as solid as its kind's tuning says.
 * 'static Land' and 'static Trees': both are big, so they live in static
 * memory, not on the stack.
 * ============================================================================= */

#include "test_common.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"
#include "game/land.h"
#include "game/realms.h"
#include "game/trees.h"
#include "game/tree_shapes.h"

enum { SEEDS = 4 };   /* lands planted per world */

/* The tile a world point is on. */
static int tile_of(float x)
{
    return (int)SDL_floorf(x / tune.land_tile_size);
}

/* Every world grows its own kinds, and both of them where it has a share of the other. */
static void test_kinds_per_realm(void)
{
    static Land land;
    static Trees trees;
    for (int r = 0; r < REALM_COUNT; r++) {
        const TreeKind main_kind = trees_realm_kind(r, 0), other_kind = trees_realm_kind(r, 1);
        int mains = 0, others = 0, strangers = 0;
        for (Uint64 seed = 1; seed <= SEEDS; seed++) {
            land_generate(&land, seed * 101, r);
            trees_plant(&trees, &land, seed * 101);
            for (int n = 0; n < trees.count; n++) {
                const TreeKind k = trees.items[n].kind;
                mains += k == main_kind;
                others += k == other_kind && k != main_kind;
                strangers += k != main_kind && k != other_kind;
            }
        }
        CHECK(strangers == 0);
        CHECK(mains > 0);
        CHECK(others > 0 || tune.tree_other_share[r] <= 0.0f);
        CHECK(mains > others);   /* the main kind is the main one */
    }
    /* The worlds do not all look alike: VERDANT's main kind is nobody else's. */
    for (int r = 1; r < REALM_COUNT; r++) CHECK(trees_realm_kind(r, 0) != trees_realm_kind(REALM_VERDANT, 0));
    /* A world out of range is VERDANT, never a read past the table. */
    CHECK(trees_realm_kind(-1, 0) == trees_realm_kind(REALM_VERDANT, 0));
    CHECK(trees_realm_kind(REALM_COUNT, 1) == trees_realm_kind(REALM_VERDANT, 1));
}

/* In every world: on the ground, never in the sea, never on or beside a pad. */
static void test_placement(void)
{
    static Land land;
    static Trees trees;
    for (int r = 0; r < REALM_COUNT; r++) {
        land_generate(&land, 9001, r);
        trees_plant(&trees, &land, 9001);
        bool on_ground = true, dry = true, off_pads = true;
        for (int n = 0; n < trees.count; n++) {
            const Tree *t = &trees.items[n];
            const int i = tile_of(t->base.x), j = tile_of(t->base.z);
            on_ground = on_ground && SDL_fabsf(t->base.y - land_height_at(&land, t->base.x, t->base.z)) < 0.01f;
            dry = dry && !land_tile_is_sea(&land, i, j);
            for (int p = 0; p < land.map.pad_count; p++) {
                const int d = SDL_max(SDL_abs(land_delta(i, land.map.pads_i[p])), SDL_abs(land_delta(j, land.map.pads_j[p])));
                off_pads = off_pads && d > tune.land_pad_radius;
            }
        }
        CHECK(on_ground && dry && off_pads);
    }
}

/* Each kind as tall and as wide as its tuning column; its shape fits a Mesh3, and blight changes its colours. */
static void test_sizes_and_shapes(void)
{
    static Land land;
    static Trees trees;
    bool seen[TREE_KIND_COUNT] = { false };
    for (int r = 0; r < REALM_COUNT; r++) {
        land_generate(&land, 77, r);
        trees_plant(&trees, &land, 77);
        for (int n = 0; n < trees.count; n++) {
            const Tree *t = &trees.items[n];
            if (seen[t->kind]) continue;
            seen[t->kind] = true;
            const float tall = tune.tree_height * tune.tree_kind_height[t->kind] * t->scale;
            CHECK(SDL_fabsf(tree_size(t) - tall) < 0.01f && SDL_fabsf(tree_top(t) - (t->base.y + tall)) < 0.01f);
            /* Solid inside its kind's reach (low down), not beside it or above it. */
            const float reach = tune.tree_hit_radius[t->kind] * t->scale;
            CHECK(trees_hit(&trees, vec3(t->base.x + reach * 0.9f, t->base.y + 10.0f, t->base.z)) >= 0);
            CHECK(trees_hit(&trees, vec3(t->base.x + reach * 1.1f, t->base.y + 10.0f, t->base.z)) != n);
            CHECK(trees_hit(&trees, vec3(t->base.x, tree_top(t) + 5.0f, t->base.z)) != n);
        }
    }
    for (int k = 0; k < TREE_KIND_COUNT; k++) {
        CHECK(seen[k]);   /* every kind grows in some world */
        const Mesh3 *m = tree_mesh((TreeKind)k);
        CHECK(m->face_count > 0 && m->point_count <= MESH3_MAX_POINTS && m->face_count <= MESH3_MAX_FACES);
        for (int f = 0; f < m->face_count; f++) {
            CHECK(m->faces[f].a < m->point_count && m->faces[f].b < m->point_count && m->faces[f].c < m->point_count);
        }
        const Color healthy = tree_palette((TreeKind)k, false)[1], sick = tree_palette((TreeKind)k, true)[1];
        CHECK(healthy.r != sick.r || healthy.g != sick.g || healthy.b != sick.b);
        CHECK(sick.r > sick.g);   /* a blighted prop reads red or magenta */
    }
}

/* The sky: warm over the DUNES, cold over FROST. */
static void test_sky(void)
{
    const Color dunes = realm_look(REALM_DUNES)->sky, frost = realm_look(REALM_FROST)->sky;
    CHECK(dunes.r > dunes.b && frost.b > frost.r);
}

int main(void)
{
    printf("test_props\n");
    test_kinds_per_realm();
    test_placement();
    test_sizes_and_shapes();
    test_sky();
    return test_finish();
}
