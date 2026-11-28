/* =============================================================================
 * tests/test_demo_bot.c: the scripted player's choices (game/demo_bot.h)
 *
 * The bot is a pure function of the World and its own Input, so a test sets
 * a World up by hand (a bolt on its way, a hunter in the lock, blight laid
 * out just so) and looks at what the bot does with it: what it presses, or
 * where it has turned and flown a moment later.
 * 'static World': a World is big, so it lives in static memory, never on
 * the stack.
 * ============================================================================= */

#include "test_common.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"
#include "game/demo_bot.h"

/* A demo game of sector 2 (the first with hunters), with its intro run out. */
static void start_sector_2(World *w, Input *in, Uint64 seed)
{
    GameSetup setup = { .mode = MODE_ENDLESS, .difficulty = DIFFICULTY_NORMAL, .seed = seed, .demo = true };
    world_start(w, &setup);
    world_cheat_skip_wave(w);
    SDL_memset(in, 0, sizeof *in);
    run_ticks(w, in, (int)(world_intro_time(w) * (float)GAME_TICK_RATE) + 2);
}

/* No hunters (and none to come) and no crates: only what the test sets up. */
static void calm(World *w)
{
    for (int i = 0; i < ENEMY_MAX; i++) {
        if (w->enemies.items[i].kind == ENEMY_HUNTER) w->enemies.items[i].active = false;
    }
    w->enemies.hunter_timer = 1.0e6f;
    for (int i = 0; i < PICKUP_MAX; i++) w->pickups.items[i].active = false;
}

/* Clean land, no seeders, no blighted trees: the test lays the blight. */
static void clean_land(World *w)
{
    for (int i = 0; i < ENEMY_MAX; i++) w->enemies.items[i].active = false;
    for (int n = 0; n < w->trees.count; n++) w->trees.items[n].blighted = false;
    blight_clean(&w->blight, 0.0f, 0.0f, LAND_CELLS);
}

/* True if tiles (i - r .. i + r, j - r .. j + r) may all be blighted. */
static bool open_tiles(const World *w, int i, int j, int r)
{
    for (int dj = -r; dj <= r; dj++) {
        for (int di = -r; di <= r; di++) {
            if (w->blight.grid.blocked[land_wrap(j + dj)][land_wrap(i + di)]) return false;
        }
    }
    return true;
}

/* Blights tiles (i - r .. i + r, j - r .. j + r). */
static void blight_tiles(World *w, int i, int j, int r)
{
    for (int dj = -r; dj <= r; dj++) {
        for (int di = -r; di <= r; di++) spread_take(&w->blight.grid, land_wrap(i + di), land_wrap(j + dj));
    }
}

/* One tick of the bot playing 'w', holding its fire (so the blight the
 * test lays stays). With 'blind', the bot is shown a copy of the World
 * with no bolts in it, so it cannot dodge them. */
static void bot_tick(World *w, Input *in, Uint64 tick, bool blind)
{
    static World seen;   /* static: a second World is as big as the first */
    if (blind) {
        seen = *w;   /* a struct assignment copies the whole World, pools and all */
        for (int b = 0; b < BOLT_MAX; b++) seen.enemies.bolts[b].active = false;
    }
    demo_bot_input(blind ? &seen : w, in, tick);
    in->down[ACTION_FIRE] = in->pressed[ACTION_FIRE] = false;
    calm(w);
    world_update(w, in, GAME_TICK_DT);
}

/* Fires a hunter's bolts at the craft while it hangs back from blight to
 * shoot it, one after another from all round, each at where the craft is
 * (as a hunter does). How many of them hit it. */
static int bolts_that_hit(Uint64 seed, bool blind)
{
    static World w;
    Input in;
    start_sector_2(&w, &in, seed);
    clean_land(&w);
    const float tile = tune.land_tile_size;
    const Vec3 ahead = vec3_add(w.craft.pos, vec3(SDL_sinf(w.cam_yaw) * 650.0f, 0.0f, SDL_cosf(w.cam_yaw) * 650.0f));
    blight_tiles(&w, (int)SDL_floorf(ahead.x / tile), (int)SDL_floorf(ahead.z / tile), 1);
    Uint64 tick = 0;
    for (int t = 0; t < GAME_TICK_RATE * 5; t++) bot_tick(&w, &in, tick++, false);   /* settled, facing it */
    int hits = 0;
    for (int k = 0; k < 6; k++) {
        const float round = (float)k * 1.1f, range = 800.0f;
        const Vec3 from = vec3_add(w.craft.pos, vec3(SDL_sinf(round) * range, -80.0f, SDL_cosf(round) * range));
        w.enemies.bolts[0] = (Bolt){ .pos = from, .prev_pos = from, .life = tune.bolt_life, .active = true,
                                     .vel = vec3_scale(vec3_normalise(vec3_sub(w.craft.pos, from), vec3(0.0f, 0.0f, 1.0f)), tune.bolt_speed) };
        for (int t = 0; t < GAME_TICK_RATE * 3 && w.alive; t++) bot_tick(&w, &in, tick++, blind);
        if (!w.alive) {
            hits++;
            for (int t = 0; t < GAME_TICK_RATE * 6 && !w.alive; t++) bot_tick(&w, &in, tick++, false);   /* the next craft... */
            for (int t = 0; t < GAME_TICK_RATE * 8; t++) bot_tick(&w, &in, tick++, false);                 /* ...back over the blight */
        }
    }
    return hits;
}

/* A bolt on its way to the craft: the bot slides out of its line. The
 * same bolts hit it when it cannot see them. */
static void test_dodges_bolts(void)
{
    const int seen = bolts_that_hit(977, false), unseen = bolts_that_hit(977, true);
    printf("  bolts that hit: %d seen, %d unseen (of 6)\n", seen, unseen);
    CHECK(seen == 0);
    CHECK(unseen >= 3);
}

/* What it presses for a hunter in the lock, with this ammo. */
static bool presses_for_hunter(World *w, int lance, int seeker, bool locked, Action key)
{
    w->arsenal.ammo[WEAPON_LANCE] = lance;
    w->arsenal.ammo[WEAPON_SEEKER] = seeker;
    w->arsenal.selected = WEAPON_PULSE;
    w->lock.locked = locked;
    Input in;
    SDL_memset(&in, 0, sizeof in);
    demo_bot_input(w, &in, 0);
    return in.pressed[key];
}

/* Against a hunter: the lance; with none, seekers once locked on; else the pulse. */
static void test_weapons_for_hunters(void)
{
    static World w;
    Input in;
    start_sector_2(&w, &in, 1954);
    calm(&w);
    const Vec3 at = vec3_add(w.craft.pos, vec3(SDL_sinf(w.cam_yaw) * 700.0f, 0.0f, SDL_cosf(w.cam_yaw) * 700.0f));
    CHECK(enemies_spawn(&w.enemies, ENEMY_HUNTER, at, 0.0f));
    int hunter = -1;
    for (int i = 0; i < ENEMY_MAX; i++) {
        if (w.enemies.items[i].active && w.enemies.items[i].kind == ENEMY_HUNTER) hunter = i;
    }
    CHECK(hunter >= 0);
    w.enemies.items[hunter].rest = 0.0f;
    w.lock = (Lock){ .target = hunter, .held = 1.0f, .at = at };
    CHECK(presses_for_hunter(&w, 5, 4, true, ACTION_WEAPON_3));    /* the lance first */
    CHECK(presses_for_hunter(&w, 0, 4, true, ACTION_WEAPON_5));    /* no lance: seekers */
    CHECK(!presses_for_hunter(&w, 0, 4, false, ACTION_WEAPON_5));  /* ...but only locked on */
    CHECK(!presses_for_hunter(&w, 0, 0, true, ACTION_WEAPON_5));   /* ...and with seekers left */
}

/* Route: a cluster of nine blighted tiles 12 tiles west beats a single tile
 * 8 tiles east (the nearest), and once turned to it, the bot keeps it. */
static void test_route(void)
{
    static World w;
    Input in;
    start_sector_2(&w, &in, 2931);
    clean_land(&w);
    calm(&w);
    const float tile = tune.land_tile_size;
    const int ci = (int)SDL_floorf(w.craft.pos.x / tile);
    int cj = (int)SDL_floorf(w.craft.pos.z / tile), row = 0;
    while (row < LAND_CELLS && !(open_tiles(&w, ci + 8, cj + row, 0) && open_tiles(&w, ci - 12, cj + row, 1))) row++;
    CHECK(row < LAND_CELLS);
    cj += row;
    w.craft.pos.z += (float)row * tile;   /* moved level with them, still facing north */
    w.craft.prev_pos = w.craft.pos;
    blight_tiles(&w, ci + 8, cj, 0);
    blight_tiles(&w, ci - 12, cj, 1);
    float worst = 0.0f;
    for (int t = 0; t < GAME_TICK_RATE * 3; t++) {
        bot_tick(&w, &in, (Uint64)t, false);
        if (t > GAME_TICK_RATE) worst = SDL_max(worst, SDL_fabsf(angle_delta(w.cam_yaw, -SDL_PI_F * 0.5f)));
    }
    CHECK(worst < 0.5f);   /* turned west within a second, and stayed so */
}

int main(void)
{
    printf("test_demo_bot\n");
    test_dodges_bolts();
    test_weapons_for_hunters();
    test_route();
    return test_finish();
}
