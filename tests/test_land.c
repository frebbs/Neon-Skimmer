/* =============================================================================
 * tests/test_land.c: the land, its pads, its trees and the five worlds
 *
 * game/land.h (the height map and the pads), game/trees.h (the forests) and
 * game/realms.h (the worlds), run headless: no window, no GPU.
 * 'static World': a World is big (the particle pool, the event queue), so it
 * lives in the program's static memory, not on the stack.
 * ============================================================================= */

#include "skimmer_test.h"
#include "game/land.h"
#include "game/realms.h"
#include "game/trees.h"

/* ---- game/land.h: the landscape ----------------------------------------- */

static void test_land(void)
{
    static Land a, b, c;   /* 256 KB each: static, not on the stack */
    land_generate(&a, 77, 0);
    land_generate(&b, 77, 0);
    land_generate(&c, 78, 0);
    CHECK(SDL_memcmp(&a, &b, sizeof a) == 0);   /* the same seed makes the same land */
    CHECK(SDL_memcmp(&a, &c, sizeof a) != 0);   /* another seed, another land */

    /* Every height between the sea and the highest peak; some sea and some high land. */
    int sea = 0, high = 0;
    bool in_range = true;
    for (int j = 0; j < LAND_CELLS; j++) {
        for (int i = 0; i < LAND_CELLS; i++) {
            const float h = a.map.height[j][i];
            in_range = in_range && h >= a.map.sea_level && h <= a.map.height_max;
            sea  += land_tile_is_sea(&a, i, j);
            high += h > a.map.sea_level + (a.map.height_max - a.map.sea_level) * 0.5f;
        }
    }
    CHECK(in_range && sea > 0 && high > 0);

    /* It wraps: corner LAND_CELLS is corner 0, and so is -LAND_CELLS. */
    CHECK(land_corner(&a, LAND_CELLS + 3, 5) == land_corner(&a, 3, 5));
    CHECK(land_corner(&a, -1, -1) == land_corner(&a, LAND_CELLS - 1, LAND_CELLS - 1));
    const float size = land_world_size(), tile = tune.land_tile_size;
    CHECK(land_height_at(&a, 3.5f * tile + size, 7.25f * tile) == land_height_at(&a, 3.5f * tile, 7.25f * tile));

    /* Between corners the height is blended: exact on a corner, halfway at a midpoint. */
    CHECK(land_height_at(&a, 10.0f * tile, 20.0f * tile) == land_corner(&a, 10, 20));
    const float mid = land_height_at(&a, 10.5f * tile, 20.0f * tile);
    CHECK(SDL_fabsf(mid - (land_corner(&a, 10, 20) + land_corner(&a, 11, 20)) * 0.5f) < 0.01f);
    /* And no step at the world's seam. */
    const float seam_in = land_height_at(&a, size - 0.01f, 9.0f * tile), seam_out = land_height_at(&a, 0.0f, 9.0f * tile);
    CHECK(SDL_fabsf(seam_in - seam_out) < 1.0f);

    /* The home pad is flat, at least its height above the sea (higher where the ground is). */
    const float pad = land_corner(&a, a.map.pads_i[0], a.map.pads_j[0]);
    bool flat = pad >= a.map.sea_level + tune.land_pad_height;
    for (int d = -tune.land_pad_radius; d <= tune.land_pad_radius; d++) {
        flat = flat && land_corner(&a, a.map.pads_i[0] + d, a.map.pads_j[0]) == pad && land_corner(&a, a.map.pads_i[0], a.map.pads_j[0] - d) == pad;
    }
    CHECK(flat);
}

/* ---- game/land.h: the pads ---------------------------------------------- */

static void test_pads(void)
{
    static Land land;
    land_generate(&land, 51, 0);
    CHECK(land.map.pad_count >= 2 && land.map.pad_count <= tune.land_outposts[0] + 1);
    CHECK(land.map.pads_i[0] == land.map.pads_i[0] && land.map.pads_j[0] == land.map.pads_j[0]);
    for (int p = 0; p < land.map.pad_count; p++) {
        /* Each pad is flat, above the sea, its own tiles report it, and it is far from the others. */
        const float h = land_corner(&land, land.map.pads_i[p], land.map.pads_j[p]);
        bool flat = h > land.map.sea_level;
        for (int d = -tune.land_pad_radius; d <= tune.land_pad_radius; d++) {
            flat = flat && land_corner(&land, land.map.pads_i[p] + d, land.map.pads_j[p] - d) == h;
        }
        CHECK(flat && land_pad_at(&land, land.map.pads_i[p], land.map.pads_j[p]) == p);
        for (int q = 0; q < p; q++) {
            const int d = SDL_max(SDL_abs(land_delta(land.map.pads_i[p], land.map.pads_i[q])), SDL_abs(land_delta(land.map.pads_j[p], land.map.pads_j[q])));
            CHECK(d >= tune.land_outpost_spacing);
        }
    }
    CHECK(land_pad_at(&land, land.map.pads_i[0] + tune.land_pad_radius + 2, land.map.pads_j[0]) < 0);
}

/* ---- game/trees.h: the forests ------------------------------------------ */

static void test_trees(void)
{
    static Land land;
    static Trees a, b;
    land_generate(&land, 41, 0);
    trees_plant(&a, &land, 41);
    trees_plant(&b, &land, 41);
    CHECK(a.count > 50 && a.count <= TREE_MAX && SDL_memcmp(&a, &b, sizeof a) == 0);   /* woods, the same every time */
    const float tile = tune.land_tile_size;
    bool on_ground = true, dry = true, off_pad = true;
    for (int n = 0; n < a.count; n++) {
        const Tree *t = &a.items[n];
        on_ground = on_ground && SDL_fabsf(t->base.y - land_height_at(&land, t->base.x, t->base.z)) < 0.01f;
        dry = dry && !land_tile_is_sea(&land, (int)SDL_floorf(t->base.x / tile), (int)SDL_floorf(t->base.z / tile));
        const int di = (int)SDL_floorf(t->base.x / tile) - land.map.pads_i[0], dj = (int)SDL_floorf(t->base.z / tile) - land.map.pads_j[0];
        off_pad = off_pad && !(SDL_abs(di) <= tune.land_pad_radius && SDL_abs(dj) <= tune.land_pad_radius);
    }
    CHECK(on_ground && dry && off_pad);
    /* Solid: inside the trunk's reach and below the top is a hit; above it or beside it, not. */
    const Tree *t = &a.items[0];
    CHECK(trees_hit(&a, vec3(t->base.x, t->base.y + 10.0f, t->base.z)) == 0);
    CHECK(trees_hit(&a, vec3(t->base.x, tree_top(t) + 5.0f, t->base.z)) != 0);
    /* The world wraps: the same tree, a whole world away, is still hit. */
    CHECK(trees_hit(&a, vec3(t->base.x + land_world_size(), t->base.y + 10.0f, t->base.z)) == 0);
}

/* ---- game/realms.h: the worlds ------------------------------------------ */

/* The worlds (game/realms.h): which sector is where, each world's land
 * different, a new land every sector, the wind, words that can be drawn. */
static void test_realms(void)
{
    const int n = realm_sector_count();
    CHECK(realm_of_sector(1) == REALM_VERDANT && realm_sector_in(1) == 1);
    CHECK(realm_of_sector(n) == REALM_VERDANT && realm_last_sector(n));
    CHECK(realm_of_sector(n + 1) == REALM_DUNES && realm_sector_in(n + 1) == 1 && !realm_last_sector(n + 1));
    CHECK(realm_of_sector(n * REALM_COUNT + 1) == REALM_VERDANT);   /* round again */
    CHECK(realm_of_sector(0) == REALM_VERDANT);                      /* out of range: the first */
    /* Each world's land is its own: its sea, its highest peaks. */
    static Land lands[REALM_COUNT];
    for (int r = 0; r < REALM_COUNT; r++) {
        land_generate(&lands[r], 99, r);
        CHECK(lands[r].realm == r && lands[r].map.height_max == tune.land_height_max[r]);
        CHECK(SDL_fabsf(lands[r].map.sea_level - tune.land_sea_level[r] * tune.land_height_max[r]) < 0.01f);
        CHECK(lands[r].map.pad_count >= 1 && lands[r].map.pad_count <= tune.land_outposts[r] + 1);
        CHECK(drawable(realm_name((RealmId)r)) && drawable(realm_line((RealmId)r)));
    }
    int sea[REALM_COUNT] = { 0 };
    for (int r = 0; r < REALM_COUNT; r++) {
        for (int j = 0; j < LAND_CELLS; j++) {
            for (int i = 0; i < LAND_CELLS; i++) sea[r] += land_tile_is_sea(&lands[r], i, j);
        }
    }
    CHECK(sea[REALM_REEF] > sea[REALM_VERDANT] && sea[REALM_VERDANT] > sea[REALM_DUNES]);
    /* A game: each sector a new land of its world; the wind blows in the windy worlds only. */
    static World w;
    GameSetup s = { .mode = MODE_ENDLESS, .seed = 12 };
    world_start(&w, &s);
    CHECK(w.land.realm == REALM_VERDANT && w.wind.x == 0.0f && w.wind.y == 0.0f && w.alive && w.craft.on_pad);
    const float first = w.land.map.height[10][10];
    for (int k = 1; k < n; k++) world_cheat_skip_wave(&w);
    CHECK(w.wave == n && w.land.realm == REALM_VERDANT && w.land.map.height[10][10] != first);
    world_cheat_skip_wave(&w);
    CHECK(w.wave == n + 1 && w.land.realm == REALM_DUNES && w.alive && w.craft.on_pad);
    CHECK(vec2_length(w.wind) > 0.0f);
    /* The same game seed makes the same sector. */
    static World again;
    world_start(&again, &s);
    for (int k = 0; k < n; k++) world_cheat_skip_wave(&again);
    CHECK(SDL_memcmp(again.land.map.height, w.land.map.height, sizeof w.land.map.height) == 0);
}

int main(void)
{
    printf("test_land\n");
    test_land();
    test_pads();
    test_trees();
    test_realms();
    return test_finish();
}
