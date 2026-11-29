/* =============================================================================
 * tests/test_big_world.c: the land's size, 256 x 256 tiles, and what has to
 * fit it
 *
 * Decided 2026-11-28: the lands are 256 x 256 tiles (they were 128 x 128).
 * Everything sized by the land is checked here: the wrapping arithmetic, the
 * blight's grid (the engine's physics/spread.h, which must hold the whole
 * land), the pads and trees each world asks for (none dropped for want of
 * room in a fixed pool), the supply crates, where the seeders start and
 * where the blight's sources fall.
 * 'static World', 'static Land': they are big (a Land is 256 KB, a World
 * over 700 KB), so they live in the program's static memory, not on the
 * stack.
 * ============================================================================= */

#include "skimmer_test.h"
#include "game/land.h"
#include "game/realms.h"
#include "game/trees.h"

/* The farther of the two distances (east-west, north-south) from the home
 * pad to tile (i, j), the short way round: the "each way" of the tuning. */
static int tiles_from_home(const Land *land, int i, int j)
{
    return SDL_max(SDL_abs(land_delta(land->map.pads_i[0], i)), SDL_abs(land_delta(land->map.pads_j[0], j)));
}

/* The grid's arithmetic: wrapping and the short way round, at 256. */
static void test_wrapping(void)
{
    CHECK(LAND_CELLS == 256 && (LAND_CELLS & (LAND_CELLS - 1)) == 0);   /* a power of two: wrapping is a mask */
    CHECK(land_wrap(-1) == 255 && land_wrap(256) == 0 && land_wrap(300) == 44);
    CHECK(land_delta(0, 255) == -1 && land_delta(255, 0) == 1);   /* across the seam: one step */
    CHECK(land_delta(0, 127) == 127 && land_delta(0, 128) == -128);   /* halfway round: -128 .. 127 */
    CHECK(land_world_size() == 256.0f * tune.land_tile_size);
    /* Every world's hills are a whole number of times round the land. */
    for (int r = 0; r < REALM_COUNT; r++) CHECK(tune.land_base_period[r] <= LAND_CELLS);
    CHECK(tune.tree_forest_period <= LAND_CELLS);
}

/* The blight's grid is the whole land, and it spreads across the seam. */
static void test_blight_grid(void)
{
    static World w;
    start_game(&w, 3, DIFFICULTY_NORMAL);
    const Spread *g = &w.blight.grid;
    CHECK(g->w == LAND_CELLS && g->h == LAND_CELLS && g->wrap);
    CHECK(w.blight.land_tiles > 128 * 128);   /* more land than the old world had in all */
    /* A tile on the east edge passes it to the west edge (tile 0), the land wraps. */
    blight_clean(&w.blight, 0.0f, 0.0f, LAND_CELLS);
    int j = 0;
    while (j < LAND_CELLS && (g->blocked[j][LAND_CELLS - 1] || g->blocked[j][0])) j++;
    CHECK(j < LAND_CELLS);
    spread_take(&w.blight.grid, LAND_CELLS - 1, j);
    Rng rng;
    rng_seed(&rng, 5, 1);
    for (int k = 0; k < 200 && !spread_taken(g, 0, j); k++) spread_step(&w.blight.grid, &rng, 1.0f);
    CHECK(spread_taken(g, 0, j));
}

/* Each world gets every outpost it asks for, and every tree: the pools are big enough. */
static void test_pools(void)
{
    static Land land;
    static Trees trees;
    for (int r = 0; r < REALM_COUNT; r++) {
        for (Uint64 seed = 1; seed <= 8; seed++) {
            land_generate(&land, seed * 7919u, r);
            trees_plant(&trees, &land, seed * 7919u);
            const int wanted = SDL_min(tune.land_outposts[r], (int)LAND_PADS_MAX - 1);
            CHECK(land.map.pad_count == wanted + 1);
            CHECK(trees.count > 0 && trees.count < TREE_MAX);   /* below the cap: none were left out */
            CHECK((land.map.pad_count - 1) * tune.supply_per_outpost < PICKUP_MAX);   /* room for the drops too */
        }
    }
}

/* The seeders start in a ring round home; the sources fall over the whole
 * land. ENDLESS: each seed its own land (CLASSIC always has the same); seed
 * n starts in world n % 5 (three sectors a world), REEF's islands too. */
static void test_starts(void)
{
    static World w;
    int far_source = 0;
    for (Uint64 seed = 1; seed <= 6; seed++) {
        const GameSetup setup = { .mode = MODE_ENDLESS, .difficulty = DIFFICULTY_NORMAL, .seed = seed };
        world_start(&w, &setup);
        for (int s = 0; s < (int)(seed % REALM_COUNT) * 3; s++) world_cheat_skip_wave(&w);
        int seeders = 0;
        for (int n = 0; n < ENEMY_MAX; n++) {
            const Enemy *e = &w.enemies.items[n];
            if (!e->active || e->kind != ENEMY_SEEDER) continue;
            const int i = land_wrap((int)SDL_floorf(e->pos.x / tune.land_tile_size));
            const int j = land_wrap((int)SDL_floorf(e->pos.z / tune.land_tile_size));
            const int d = tiles_from_home(&w.land, i, j);
            CHECK(d >= tune.blight_source_distance && d <= tune.seeder_spawn_reach);
            seeders++;
        }
        CHECK(seeders > 0);
        for (int j = 0; j < LAND_CELLS; j++) {
            for (int i = 0; i < LAND_CELLS; i++) {
                if (!spread_taken(&w.blight.grid, i, j)) continue;
                const int d = tiles_from_home(&w.land, i, j);
                CHECK(d >= tune.blight_source_distance);
                far_source = SDL_max(far_source, d);
            }
        }
    }
    CHECK(far_source > 64);   /* somewhere a source lies beyond where the old world ended */
}

int main(void)
{
    printf("test_big_world\n");
    test_wrapping();
    test_blight_grid();
    test_pools();
    test_starts();
    return test_finish();
}
