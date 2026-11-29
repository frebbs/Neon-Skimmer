/* =============================================================================
 * tests/test_blight.c: the blight and the shots that clean it
 *
 * game/blight.h (how it spreads) and game/shots.h (where a shot lands and
 * what it cleans or burns), in a World run headless.
 * 'static World': a World is big (the particle pool, the event queue), so it
 * lives in the program's static memory, not on the stack.
 * ============================================================================= */

#include "skimmer_test.h"

/* ---- game/blight.h and game/shots.h ------------------------------------- */

/* The blight: its sources, its spreading, the safe places, the trees. */
static void test_blight(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 21, DIFFICULTY_NORMAL);
    const Blight *b = &w.blight;
    CHECK(b->grid.count == world_blight_sources(1) && world_blight_sources(2) > world_blight_sources(1));
    CHECK(world_blight_sources(9999) == tune.blight_sources_max);
    /* The sources are far from home, on land, never on a pad. */
    bool ok = true;
    for (int j = 0; j < LAND_CELLS; j++) {
        for (int i = 0; i < LAND_CELLS; i++) {
            if (!spread_taken(&b->grid, i, j)) continue;
            ok = ok && !land_tile_is_sea(&w.land, i, j) && !land_near_pad(&w.land, i, j, tune.blight_pad_margin);
            ok = ok && SDL_max(SDL_abs(land_delta(w.land.map.pads_i[0], i)), SDL_abs(land_delta(w.land.map.pads_j[0], j))) >= tune.blight_source_distance;
        }
    }
    CHECK(ok);
    /* It waits through the intro, then spreads. */
    const int start = b->grid.count;
    run_ticks(&w, &in, (int)(world_intro_time(&w) * (float)GAME_TICK_RATE) - 2);
    CHECK(b->grid.count == start);
    run_ticks(&w, &in, GAME_TICK_RATE * 20);
    CHECK(b->grid.count > start && blight_share(b) > 0.0f);
    /* It never takes the sea or the pads. */
    ok = true;
    for (int j = 0; j < LAND_CELLS; j++) {
        for (int i = 0; i < LAND_CELLS; i++) {
            if (spread_taken(&b->grid, i, j)) ok = ok && !land_tile_is_sea(&w.land, i, j) && land_pad_at(&w.land, i, j) < 0;
        }
    }
    CHECK(ok);
    /* A tree on blighted ground is blighted at the next step, and keeps its tile blighted. */
    Tree *t = &w.trees.items[0];
    const int ti = land_wrap((int)SDL_floorf(t->base.x / tune.land_tile_size)), tj = land_wrap((int)SDL_floorf(t->base.z / tune.land_tile_size));
    spread_take(&w.blight.grid, ti, tj);
    run_ticks(&w, &in, (int)(tune.blight_step_time * (float)GAME_TICK_RATE) + 2);
    CHECK(t->blighted && trees_blighted(&w.trees) >= 1);
    spread_clear(&w.blight.grid, ti, tj);
    run_ticks(&w, &in, (int)(tune.blight_step_time * (float)GAME_TICK_RATE) + 2);
    CHECK(spread_taken(&w.blight.grid, ti, tj));

    /* Too much of the land: the game is lost. */
    for (int j = 0; j < LAND_CELLS; j++) {
        for (int i = 0; i < LAND_CELLS; i++) spread_take(&w.blight.grid, i, j);
    }
    bool lost = false;
    for (int k = 0; k < GAME_TICK_RATE && !lost; k++) {
        run_ticks(&w, &in, 1);
        lost = saw_event(&w, EVT_GAME_OVER, 1);
    }
    CHECK(lost && w.phase == PHASE_GAME_OVER);
}

/* Shots: from the nose, falling, cleaning where they land, burning blighted trees. */
static void test_shots(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 22, DIFFICULTY_NORMAL);
    to_playing(&w, &in);
    /* The nose: level, it points the camera's way; leaning forward points it down. */
    const Vec3 level = flight_nose(vec2(0.0f, 0.0f), 0.0f);
    const Vec3 dipped = flight_nose(vec2(0.0f, 1.0f), 0.0f);
    CHECK(level.z > 0.999f && dipped.y < -0.5f && dipped.z > 0.0f);
    /* FIRE: a shot leaves, then waits for the cooldown. (In the air: from the pad, the guns' angle puts it straight into the pad.) */
    w.craft.landed = false;
    w.craft.pos.y = w.craft.prev_pos.y = w.craft.pos.y + 400.0f;
    in.down[ACTION_FIRE] = true;
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(shots_flying(w.shots) == 1 && saw_event(&w, EVT_SHOT_FIRED, -1));
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(shots_flying(w.shots) == 1);
    in.down[ACTION_FIRE] = false;
    /* A shot on blighted ground cleans it and scores. */
    for (int i = 0; i < SHOT_MAX; i++) w.shots[i].active = false;
    const float tile = tune.land_tile_size;
    int bi = -1, bj = -1;
    for (int j = 0; j < LAND_CELLS && bi < 0; j++) {
        for (int i = 0; i < LAND_CELLS && bi < 0; i++) {
            if (spread_taken(&w.blight.grid, i, j)) { bi = i; bj = j; }
        }
    }
    CHECK(bi >= 0);
    const float x = ((float)bi + 0.5f) * tile, z = ((float)bj + 0.5f) * tile;
    shots_fire(w.shots, vec3(x, land_height_at(&w.land, x, z) + 30.0f, z), vec3(0.0f, -600.0f, 0.0f));
    bool cleaned = false;
    for (int k = 0; k < 10 && !cleaned; k++) {
        world_update(&w, &in, GAME_TICK_DT);
        cleaned = saw_event(&w, EVT_BLIGHT_CLEARED, -1);
    }
    CHECK(cleaned && !spread_taken(&w.blight.grid, bi, bj) && w.score > 0);
    /* A shot into a blighted tree burns it; into a healthy one, nothing happens to the tree. */
    Tree *t = &w.trees.items[1];
    t->blighted = true;
    shots_fire(w.shots, vec3_add(t->base, vec3(0.0f, tune.tree_height * 0.4f, -60.0f)), vec3(0.0f, 0.0f, 900.0f));
    bool burned = false;
    for (int k = 0; k < 20 && !burned; k++) {
        world_update(&w, &in, GAME_TICK_DT);
        burned = saw_event(&w, EVT_TREE_BURNED, -1);
    }
    CHECK(burned && !t->active);
    Tree *h = &w.trees.items[2];
    h->blighted = false;
    shots_fire(w.shots, vec3_add(h->base, vec3(0.0f, tune.tree_height * 0.4f, -60.0f)), vec3(0.0f, 0.0f, 900.0f));
    run_ticks(&w, &in, 20);
    CHECK(h->active && shots_flying(w.shots) == 0);
}

int main(void)
{
    printf("test_blight\n");
    test_blight();
    test_shots();
    return test_finish();
}
