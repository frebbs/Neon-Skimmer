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

/* The weapon it takes in hand for blight 'r' tiles round a tile 6 tiles ahead. */
static int weapon_for_patch(int r)
{
    static World w;
    Input in;
    start_sector_2(&w, &in, 977);
    clean_land(&w);
    calm(&w);
    const float tile = tune.land_tile_size;
    const int i = (int)SDL_floorf(w.craft.pos.x / tile), j = (int)SDL_floorf(w.craft.pos.z / tile) + 6;
    blight_tiles(&w, i, j, r);
    w.arsenal.ammo[WEAPON_MORTAR] = 5;
    for (int t = 0; t < 10; t++) bot_tick(&w, &in, (Uint64)t, false);
    return w.arsenal.selected;
}

/* The mortar's few rounds go on a thick patch; the pulse does the rest. */
static void test_mortar_on_thick_blight(void)
{
    CHECK(weapon_for_patch(2) == WEAPON_MORTAR);   /* five tiles by five */
    CHECK(weapon_for_patch(0) == WEAPON_PULSE);    /* a lone tile */
}

/* How far the craft is from the nearest pad's middle, the short way round. */
static float pad_distance(const World *w)
{
    const float tile = tune.land_tile_size, size = (float)LAND_CELLS * tile;
    float best = 1.0e9f;
    for (int p = 0; p < w->land.map.pad_count; p++) {
        const float dx = SDL_fabsf((float)w->land.map.pads_i[p] * tile - w->craft.pos.x);
        const float dz = SDL_fabsf((float)w->land.map.pads_j[p] * tile - w->craft.pos.z);
        const float wx = SDL_min(dx, size - dx), wz = SDL_min(dz, size - dz);   /* the world wraps */
        best = SDL_min(best, SDL_sqrtf(wx * wx + wz * wz));
    }
    return best;
}

/* The craft flying with 'fuel' (a share of the tank) over clean land, about
 * 'away' units from the nearest pad, with a patch of blight ahead to work
 * on. How much nearer the nearest pad it is 3 s later. */
static float pad_gain(float fuel, float away)
{
    static World w;
    Input in;
    start_sector_2(&w, &in, 1954);
    clean_land(&w);
    calm(&w);
    const float tile = tune.land_tile_size;
    float miss = 1.0e9f;
    Vec3 at = w.craft.pos;
    for (int j = 0; j < LAND_CELLS; j += 2) {   /* the open ground nearest that far from a pad */
        for (int i = 0; i < LAND_CELLS; i += 2) {
            w.craft.pos = vec3(((float)i + 0.5f) * tile, 0.0f, ((float)j + 0.5f) * tile);
            const float off = SDL_fabsf(pad_distance(&w) - away);
            if (off >= miss || !open_tiles(&w, i, j + 6, 1)) continue;
            miss = off;
            at = w.craft.pos;
        }
    }
    CHECK(miss < tile * 2.0f);
    at.y = land_height_at(&w.land, at.x, at.z) + 320.0f;
    w.craft.pos = w.craft.prev_pos = at;
    w.craft.vel = vec3(0.0f, 0.0f, 0.0f);
    w.craft.landed = w.craft.on_pad = false;
    w.hold_on = true;
    w.hold_height = 320.0f;
    w.cam_yaw = 0.0f;
    w.craft.fuel = w.craft.fuel_max * fuel;
    blight_tiles(&w, (int)SDL_floorf(at.x / tile), (int)SDL_floorf(at.z / tile) + 6, 1);
    const float before = pad_distance(&w);
    for (int t = 0; t < GAME_TICK_RATE * 3; t++) bot_tick(&w, &in, (Uint64)t, false);
    return before - pad_distance(&w);
}

/* Fuel: 3000 units from a pad with 38 % of a tank it keeps working (it
 * used to turn for a pad below 40 %); with 15 % it heads for one. */
static void test_refuels_late(void)
{
    const float enough = pad_gain(0.38f, 3000.0f), little = pad_gain(0.15f, 3000.0f);
    printf("  towards a pad in 3 s: %.0f units with 38%% of a tank, %.0f with 15%%\n", enough, little);
    CHECK(enough < 300.0f);
    CHECK(little > 600.0f);
}

/* Up to eight minutes from the first sector on three seeds, each run ending
 * when a world's guardian comes in (its fight is test_guardians'): no craft
 * lost, and the blight cleared from at least three sectors between them.
 * (Four minutes from sector 2 on the lands of 128 x 128 tiles, where the
 * earlier bot cleared two, refuelling a fifth of the time; the lands of
 * 256 x 256 take about twice as long.) */
static void test_clears_sectors(void)
{
    static World w;
    static const Uint64 SEEDS[] = { 977, 1954, 2931 };
    int cleared = 0, lost = 0;
    for (int s = 0; s < (int)SDL_arraysize(SEEDS); s++) {
        Input in;
        SDL_memset(&in, 0, sizeof in);
        GameSetup setup = { .mode = MODE_ENDLESS, .difficulty = DIFFICULTY_NORMAL, .seed = SEEDS[s], .demo = true };
        world_start(&w, &setup);
        const int lives = w.lives;
        bool guardian = false;
        for (int t = 0; t < GAME_TICK_RATE * 480 && w.phase != PHASE_GAME_OVER && !guardian; t++) {
            demo_bot_input(&w, &in, (Uint64)t);
            world_update(&w, &in, GAME_TICK_DT);
            for (int e = 0; e < w.events.count; e++) {
                cleared += w.events.items[e].type == EVT_WAVE_CLEARED;
                guardian |= w.events.items[e].type == EVT_GUARDIAN_IN;
            }
        }
        lost += lives - w.lives;
    }
    printf("  up to 8 minutes from sector 1 (to the guardian), 3 seeds: %d sectors cleared, %d craft lost\n", cleared, lost);
    CHECK(lost == 0);
    CHECK(cleared >= 3);
}

int main(void)
{
    printf("test_demo_bot\n");
    test_dodges_bolts();
    test_weapons_for_hunters();
    test_route();
    test_mortar_on_thick_blight();
    test_refuels_late();
    test_clears_sectors();
    return test_finish();
}
