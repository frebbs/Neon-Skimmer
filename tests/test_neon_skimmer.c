/* =============================================================================
 * tests/test_neon_skimmer.c: the game as a whole, run headless
 *
 * A World needs only an Input struct (filled in by hand) and a fixed dt, so
 * these tests play whole games in milliseconds: no window, no GPU. The parts
 * have their own files (test_land.c, test_flight.c, test_controls.c,
 * test_blight.c, test_enemies.c, test_arsenal.c); here are a game's start,
 * its sectors, crashes and lives, the modes, the cheats, the unlocks, the bot
 * and the words on the screens.
 * 'static World': a World is big (the particle pool, the event queue), so it
 * lives in the program's static memory, not on the stack.
 * ============================================================================= */

#include "skimmer_test.h"
#include "game/demo_bot.h"
#include "states/state.h"   /* howto_*: the HOW TO PLAY pages */
#include "systems/achievements.h"
#include "systems/stats.h"
#include "core/paths.h"
#include "game/realms.h"

/* ---- game/world.h: the game --------------------------------------------- */

static void test_start(void)
{
    static World w;
    start_game(&w, 1, DIFFICULTY_NORMAL);
    CHECK(w.phase == PHASE_WAVE_INTRO && w.wave == 1 && w.score == 0 && w.lives == NORMAL_LIVES);
    CHECK(saw_event(&w, EVT_GAME_STARTED, -1) && saw_event(&w, EVT_WAVE_STARTED, -1));
    CHECK(world_hiscore_counts(&w) && w.piloting == PILOTING_CLASSIC);
    /* The craft starts resting on the pad, level, with a full tank. */
    const Craft *c = &w.craft;
    CHECK(w.alive && c->landed && c->on_pad && c->fuel == tune.flight_fuel_max);
    CHECK(c->pos.x == (float)w.land.map.pads_i[0] * tune.land_tile_size && c->pos.z == (float)w.land.map.pads_j[0] * tune.land_tile_size);
    CHECK(c->pos.y == flight_rest_height(land_height_at(&w.land, c->pos.x, c->pos.z)));
    Input in;
    memset(&in, 0, sizeof in);
    to_playing(&w, &in);
    CHECK(w.phase == PHASE_PLAYING && c->landed && c->pos.x == (float)w.land.map.pads_i[0] * tune.land_tile_size);   /* no input: it stays */
}

/* Waves end when the land is clean; the next one brings more sources. */
static void test_waves(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 23, DIFFICULTY_NORMAL);
    to_playing(&w, &in);
    blight_clean(&w.blight, 0.0f, 0.0f, LAND_CELLS);   /* every tile cleaned by hand (no cheat) */
    for (int n = 0; n < w.trees.count; n++) w.trees.items[n].blighted = false;
    CHECK(enemies_alive(&w.enemies, ENEMY_SEEDER) == world_seeders(1));
    run_ticks(&w, &in, 2);
    CHECK(!saw_event(&w, EVT_WAVE_CLEARED, -1));            /* not while a seeder is left */
    blight_clean(&w.blight, 0.0f, 0.0f, LAND_CELLS);
    for (int i = 0; i < ENEMY_MAX; i++) w.enemies.items[i].active = false;   /* and every seeder down */
    bool cleared = false;
    for (int k = 0; k < GAME_TICK_RATE && !cleared; k++) {
        run_ticks(&w, &in, 1);
        cleared = saw_event(&w, EVT_WAVE_CLEARED, -1);
    }
    CHECK(cleared && w.phase == PHASE_WAVE_CLEAR && !w.cheated && w.score >= tune.wave_clear_bonus);
    run_ticks(&w, &in, (int)(tune.wave_clear_time * (float)GAME_TICK_RATE) + 2);
    CHECK(w.wave == 2 && w.blight.grid.count == world_blight_sources(2));
}

static void test_crash_and_lives(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 9, DIFFICULTY_NORMAL);
    to_playing(&w, &in);
    w.hold_on = false;   /* no autopilot to catch the falls below */
    const int respawn = (int)(tune.craft_respawn_time * (float)GAME_TICK_RATE) + 2;
    /* Dropped from high with the engine off: it hits the ground hard. */
    w.craft.landed = false;
    w.craft.pos.y += 1500.0f;
    bool hit = false;
    for (int t = 0; t < GAME_TICK_RATE * 10 && !hit; t++) {
        run_ticks(&w, &in, 1);
        hit = saw_event(&w, EVT_PLAYER_HIT, -1);
    }
    CHECK(hit && !w.alive && w.lives == NORMAL_LIVES - 1);
    run_ticks(&w, &in, respawn);
    CHECK(w.alive && w.craft.landed && w.craft.on_pad && w.phase == PHASE_PLAYING);
    w.hold_on = false;

    /* A gentle landing is an event: value 1 on the pad. */
    w.craft.landed = false;
    w.craft.pos.y += 0.5f;
    w.craft.vel = vec3(0.0f, -10.0f, 0.0f);
    bool landed = false;
    for (int t = 0; t < 10 && !landed; t++) {
        run_ticks(&w, &in, 1);
        landed = saw_event(&w, EVT_LANDED, 1);
    }
    CHECK(landed && w.craft.landed);

    /* Flying into a tree is a crash. */
    const Tree *tree = &w.trees.items[0];
    w.craft = (Craft){ .pos = vec3(tree->base.x, tree->base.y + 40.0f, tree->base.z), .fuel = 50.0f };
    w.craft.prev_pos = w.craft.pos;
    run_ticks(&w, &in, 1);
    CHECK(!w.alive && saw_event(&w, EVT_PLAYER_HIT, -1));
    run_ticks(&w, &in, respawn);
    CHECK(w.alive && w.craft.on_pad);
    w.hold_on = false;

    /* Touching down gently on the blight is a crash too; a pad is always safe. */
    w.lives = NORMAL_LIVES;   /* (two crafts were lost above) */
    const float tile = tune.land_tile_size;
    const int bx = land_wrap(w.land.map.pads_i[0] + 30), bz = w.land.map.pads_j[0];
    w.blight.grid.blocked[bz][bx] = false;
    spread_take(&w.blight.grid, bx, bz);
    const float gx = ((float)bx + 0.5f) * tile, gz = ((float)bz + 0.5f) * tile;
    w.craft = (Craft){ .pos = vec3(gx, flight_rest_height(land_height_at(&w.land, gx, gz)) + 0.5f, gz), .vel = vec3(0.0f, -10.0f, 0.0f), .fuel = 50.0f };
    w.craft.prev_pos = w.craft.pos;
    bool hit_blight = false;
    for (int t2 = 0; t2 < 10 && !hit_blight; t2++) {
        run_ticks(&w, &in, 1);
        hit_blight = saw_event(&w, EVT_PLAYER_HIT, -1);
    }
    CHECK(hit_blight && !w.alive);
    run_ticks(&w, &in, respawn);
    CHECK(w.alive && w.craft.on_pad);
    w.hold_on = false;

    /* The immortal cheat: no crash. */
    world_cheat_set_immortal(&w, true);
    w.craft.landed = false;
    w.craft.pos.y += 1500.0f;
    run_ticks(&w, &in, GAME_TICK_RATE * 5);
    CHECK(w.alive && w.craft.landed && w.cheated);
    world_cheat_set_immortal(&w, false);

    /* The last life: game over after the wreck. */
    w.lives = 1;
    w.craft.landed = false;
    w.craft.pos.y += 1500.0f;
    run_ticks(&w, &in, GAME_TICK_RATE * 5 + respawn);
    CHECK(w.phase == PHASE_GAME_OVER && w.lives == 0);
}

/* CLASSIC always makes the same land; ENDLESS and DAILY follow the seed
 * (the CAMPAIGN: each mission has its own, whatever the seed). */
static void test_modes(void)
{
    static World a, b;
    for (int mode = MODE_CLASSIC; mode < MODE_COUNT; mode++) {
        GameSetup sa = { .mode = (GameMode)mode, .difficulty = DIFFICULTY_NORMAL, .seed = 1 };
        GameSetup sb = sa;
        sb.seed = 2;
        world_start(&a, &sa);
        world_start(&b, &sb);
        CHECK((SDL_memcmp(&a.land, &b.land, sizeof a.land) == 0) == (mode == MODE_CLASSIC || mode == MODE_CAMPAIGN));
    }
    CHECK(game_mode_daily_seed(20261128) != game_mode_daily_seed(20261129));
    CHECK(game_mode_daily_seed(20261128) == game_mode_daily_seed(20261128));
}

/* The same seed and the same inputs play the same game. */
static void test_deterministic(void)
{
    static World a, b;
    GameSetup setup = { .mode = MODE_ENDLESS, .difficulty = DIFFICULTY_HARD, .seed = 4242 };
    world_start(&a, &setup);
    world_start(&b, &setup);
    Input ia, ib;
    memset(&ia, 0, sizeof ia);
    memset(&ib, 0, sizeof ib);
    for (int t = 0; t < GAME_TICK_RATE * 40; t++) {
        demo_bot_input(&a, &ia, (Uint64)t);
        demo_bot_input(&b, &ib, (Uint64)t);
        world_update(&a, &ia, GAME_TICK_DT);
        world_update(&b, &ib, GAME_TICK_DT);
    }
    CHECK(a.craft.pos.x == b.craft.pos.x && a.craft.pos.y == b.craft.pos.y && a.craft.pos.z == b.craft.pos.z);
    CHECK(a.craft.pos.z != world_start_position(&a).z);   /* the bot does fly */
    CHECK(a.alive && a.lives == difficulty_profile(DIFFICULTY_HARD)->lives);   /* ...and flies well enough not to crash */
}

static void test_waves_and_cheats(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 11, DIFFICULTY_NORMAL);
    to_playing(&w, &in);
    world_cheat_clear_wave(&w);
    CHECK(w.cheated && !world_hiscore_counts(&w) && w.blight.grid.count == 0);
    run_ticks(&w, &in, 1);   /* the next tick finds the land clean */
    CHECK(w.phase == PHASE_WAVE_CLEAR && saw_event(&w, EVT_WAVE_CLEARED, -1));
    CHECK(w.events.items[0].cheated);             /* a cheated run's events say so: nothing counts them */
    run_ticks(&w, &in, (int)(tune.wave_clear_time * (float)GAME_TICK_RATE) + 2);
    CHECK(w.wave == 2 && w.phase == PHASE_WAVE_INTRO);
    world_cheat_skip_wave(&w);
    CHECK(w.wave == 3 && saw_event(&w, EVT_WAVE_STARTED, -1));
    world_cheat_set_immortal(&w, true);
    world_cheat_set_immortal(&w, false);
    CHECK(w.cheated);                             /* once cheated, always cheated */

    /* Game over (no rule ends a game yet, so it is set by hand): FIRE, after a moment, plays again. */
    start_game(&w, 12, DIFFICULTY_NORMAL);
    w.phase = PHASE_GAME_OVER;
    w.phase_time = 0.0f;
    fake_input(&in, true, 0.0f);
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(w.phase == PHASE_GAME_OVER);            /* too soon: a held FIRE can't skip the screen */
    memset(&in, 0, sizeof in);
    run_ticks(&w, &in, (int)(tune.game_over_input_delay * (float)GAME_TICK_RATE) + 2);
    w.hi_score = 1234;
    fake_input(&in, true, 0.0f);
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(w.phase == PHASE_WAVE_INTRO && w.wave == 1 && w.hi_score == 1234);

    /* The speed setting marks a run for good; auto-fire never presses FIRE on game over. */
    start_game(&w, 13, DIFFICULTY_NORMAL);
    world_set_speed(&w, 85);
    world_set_speed(&w, 100);
    CHECK(w.speed_percent == 85 && !world_hiscore_counts(&w));
    memset(&in, 0, sizeof in);
    world_apply_autofire(&w, &in);
    CHECK(in.down[ACTION_FIRE] && in.pressed[ACTION_FIRE]);
    w.phase = PHASE_GAME_OVER;
    memset(&in, 0, sizeof in);
    world_apply_autofire(&w, &in);
    CHECK(!in.down[ACTION_FIRE]);
    CHECK(world_music_intensity(&w) >= 0.0f && world_music_intensity(&w) <= 1.0f);
}

/* The craft are earned by events, never by a cheated game. */
static void test_ship_unlocks(void)
{
    GameEvent e = { .type = EVT_WAVE_STARTED, .wave = tune.ship_unlock_wave };
    CHECK(ship_unlocked_by(SHIP_FAST, &e) && !ship_unlocked_by(SHIP_HEAVY, &e) && !ship_unlocked_by(SHIP_BALANCED, &e));
    e.wave--;
    CHECK(!ship_unlocked_by(SHIP_FAST, &e));
    e = (GameEvent){ .type = EVT_WAVE_STARTED, .wave = tune.ship_unlock_wave, .cheated = true };
    CHECK(!ship_unlocked_by(SHIP_FAST, &e));
}

/* ---- the demo bot ------------------------------------------------------- */

/* A game played by the bot, with the shipped achievements and the stats
 * listening on a real bus: the first one unlocks, every unlock is
 * reported once, and nothing is dropped. */
static void test_bot_session(void)
{
    char path[1024];
    static Achievements a;   /* static: keep it off the stack */
    if (!asset_path(path, sizeof path, "data/achievements.txt") || !achievements_load_defs(&a, path)) {
        CHECK(false);
        return;
    }
    Stats stats;
    stats_init(&stats);
    EventBus bus;
    event_bus_init(&bus);
    event_bus_subscribe(&bus, achievements_listener, &a);
    event_bus_subscribe(&bus, stats_listener, &stats);

    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    GameSetup setup = { .mode = MODE_ENDLESS, .difficulty = DIFFICULTY_NORMAL, .seed = 2027 };
    world_start(&w, &setup);
    event_bus_dispatch(&bus, &w.events);
    int popped = 0;
    for (int t = 0; t < GAME_TICK_RATE * 30; t++) {
        demo_bot_input(&w, &in, (Uint64)t);
        world_update(&w, &in, GAME_TICK_DT);
        event_bus_dispatch(&bus, &w.events);
        while (achievements_pop_unlocked(&a) >= 0) popped++;
    }
    CHECK(achievements_find(&a, "first_flight") == 0 && a.unlocked[0]);
    const int hard = achievements_find(&a, "the_hard_way");
    CHECK(hard >= 0 && !a.unlocked[hard]);
    CHECK(popped == achievements_unlocked_count(&a));
    CHECK(stats.value[STAT_GAMES] >= 1 && w.events.dropped == 0);
}

/* The demo bot flies a minute in every world (wind, peaks, sea) without
 * losing a craft, and cleans some blight in each. */
static void test_bot_worlds(void)
{
    static World w;
    for (int r = 0; r < REALM_COUNT; r++) {
        Input in;
        memset(&in, 0, sizeof in);
        GameSetup setup = { .mode = MODE_ENDLESS, .difficulty = DIFFICULTY_NORMAL, .seed = 2027, .demo = true };
        world_start(&w, &setup);
        for (int k = 0; k < r * realm_sector_count(); k++) world_cheat_skip_wave(&w);
        const int lives = w.lives;
        int cleaned = 0, downed = 0;
        for (int t = 0; t < GAME_TICK_RATE * 60 && w.phase != PHASE_GAME_OVER; t++) {
            demo_bot_input(&w, &in, (Uint64)t);
            world_update(&w, &in, GAME_TICK_DT);
            for (int e = 0; e < w.events.count; e++) {
                cleaned += w.events.items[e].type == EVT_BLIGHT_CLEARED ? w.events.items[e].value : 0;
                downed += w.events.items[e].type == EVT_ENEMY_DOWN;
            }
        }
        printf("  %s: %d craft lost, %d enemies down, %d tiles cleaned, %d%% blight, sector %d\n", realm_name((RealmId)r),
               lives - w.lives, downed, cleaned, (int)(blight_share(&w.blight) * 100.0f), w.wave);
        CHECK(lives - w.lives == 0);
        CHECK(cleaned + downed > 0);
    }
}

/* ---- the words on the screens ------------------------------------------- */

static void test_words(void)
{
    CHECK(howto_page_count() >= 1);
    for (int p = 0; p < howto_page_count(); p++) {
        CHECK(drawable(howto_title(p)) && howto_line_count(p) >= 1);
        for (int l = 0; l < howto_line_count(p); l++) CHECK(drawable(howto_name(p, l)) && drawable(howto_line(p, l)));
    }
    for (int m = 0; m < MODE_COUNT; m++) CHECK(drawable(game_mode_name((GameMode)m)) && drawable(game_mode_about((GameMode)m)));
    for (int a = 0; a < ACTION_GAME_COUNT; a++) CHECK(drawable(input_action_label((Action)a)));   /* the controls screen's words */
    for (int s = 0; s < SHIP_COUNT; s++) {
        const ShipDef *d = ship_def((ShipType)s);
        CHECK(drawable(d->name) && drawable(d->about) && drawable(d->unlock_text));
    }
}

int main(void)
{
    printf("test_neon_skimmer\n");
    test_start();
    test_waves();
    test_crash_and_lives();
    test_modes();
    test_deterministic();
    test_waves_and_cheats();
    test_ship_unlocks();
    test_bot_session();
    test_bot_worlds();
    test_words();
    return test_finish();
}
