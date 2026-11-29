/* =============================================================================
 * tests/test_campaign.c: the campaign (game/campaign.h, game/missions.def)
 *
 * Every mission's list line (its words, its numbers, its land has the pad
 * it is about), the briefing (choosing, FIRE flies), each kind of goal won
 * and lost, the chain from one mission to the next and to CAMPAIGN COMPLETE,
 * and the progress kept: a won mission's event, counted by the engine's
 * stats, written out as stats.cfg text, read back and handed to a new game.
 * 'static World': a World is big, so it lives in static memory.
 * ============================================================================= */

#include "skimmer_test.h"
#include "systems/stats.h"
#include "game/realms.h"

static const float DT = GAME_TICK_DT;

/* A campaign game, at its briefing. */
static void start_campaign(World *w, Difficulty d)
{
    GameSetup setup = { .mode = MODE_CAMPAIGN, .difficulty = d, .seed = 5 };
    world_start(w, &setup);
}

/* One tick with 'in', every event of it counted by 'stats' (as the engine's listener does). */
static void tick(World *w, Input *in, Stats *stats)
{
    world_update(w, in, DT);
    in->pressed[ACTION_FIRE] = in->pressed[ACTION_DOWN] = in->pressed[ACTION_UP] = false;
    for (int k = 0; stats != NULL && k < w->events.count; k++) stats_on_event(stats, &w->events.items[k]);
}

static bool saw(const World *w, EventType type)
{
    for (int k = 0; k < w->events.count; k++) {
        if (w->events.items[k].type == type) return true;
    }
    return false;
}

/* Mission 'm' launched and through its intro, the craft resting at home. */
static void fly(World *w, Input *in, int m)
{
    campaign_launch(w, m);
    to_playing(w, in);
}

/* Every blighted tile and tree within 'radius' of the target gone ('radius' < 0: everywhere, seeders too). */
static void clean(World *w, int radius)
{
    if (radius < 0) {
        blight_clean(&w->blight, 0.0f, 0.0f, LAND_CELLS);
        enemies_clear(&w->enemies);
    } else {
        spread_clear_area(&w->blight.grid, w->campaign.target_i, w->campaign.target_j, radius);
    }
    for (int n = 0; n < w->trees.count; n++) {
        Tree *t = &w->trees.items[n];
        const int i = land_wrap((int)SDL_floorf(t->base.x / tune.land_tile_size)), j = land_wrap((int)SDL_floorf(t->base.z / tune.land_tile_size));
        const int d = SDL_max(SDL_abs(land_delta(w->campaign.target_i, i)), SDL_abs(land_delta(w->campaign.target_j, j)));
        if (t->blighted && (radius < 0 || d <= radius)) t->active = false;
    }
}

/* ---- the list ------------------------------------------------------------- */

static void test_list(void)
{
    static World w;
    CHECK(MISSION_COUNT == 10);
    CHECK(mission_def(-1) == NULL && mission_def(MISSION_COUNT) == NULL);
    /* The records: one a mission, in order, kept off the stats screen. */
    CHECK(STAT_MISSION_BEST_9 - STAT_MISSION_BEST_0 == MISSION_COUNT - 1);
    for (int m = 0; m < MISSION_COUNT; m++) CHECK(!stats_shown((StatId)(STAT_MISSION_BEST_0 + m)));
    CHECK(stats_shown(STAT_MISSIONS));
    bool worlds[REALM_COUNT] = { false };
    start_campaign(&w, DIFFICULTY_NORMAL);
    for (int m = 0; m < MISSION_COUNT; m++) {
        const MissionDef *d = mission_def(m);
        CHECK(drawable(d->title) && drawable(d->goal_text) && d->title[0] != '\0' && d->goal_text[0] != '\0');
        for (int k = 0; k < 3; k++) CHECK(drawable(d->brief[k]) && SDL_strlen(d->brief[k]) <= 60);
        CHECK(d->sector >= 1 && d->sector <= REALM_COUNT * realm_sector_count());
        CHECK(d->goal >= 0 && d->goal < GOAL_COUNT && d->fuel > 0.0f && d->fuel <= 1.0f && d->time_limit >= 0.0f);
        if (d->goal == GOAL_HOLD || d->goal == GOAL_HUNT) CHECK(d->amount > 0);
        if (d->goal == GOAL_AREA || d->goal == GOAL_BURN || d->goal == GOAL_HOLD) CHECK(d->radius > tune.land_pad_radius + tune.blight_pad_margin);
        if (d->goal == GOAL_HUNT) CHECK(d->sector >= tune.hunter_first_sector && tune.realm_hunters[realm_of_sector(d->sector)] > 0);
        worlds[realm_of_sector(d->sector)] = true;
        /* Its land, launched: the world it says, an outpost to be about, a clean start where it must be. */
        campaign_launch(&w, m);
        CHECK(w.wave == d->sector && w.land.realm == (int)realm_of_sector(d->sector) && w.phase == PHASE_WAVE_INTRO);
        CHECK(w.campaign.target_pad >= 1 && w.campaign.target_pad < w.land.map.pad_count);
        CHECK(w.lives == NORMAL_LIVES && SDL_fabsf(w.craft.fuel - d->fuel * w.craft.fuel_max) < 0.01f);
        if (d->goal == GOAL_HOLD) CHECK(campaign_blight_near(&w, d->radius) == 0 && campaign_blight_near(&w, d->radius + tune.campaign_hold_gap + tune.campaign_hold_spread) > 0);
        if (d->goal == GOAL_AREA) CHECK(campaign_blight_near(&w, d->radius) > 0);
        if (d->goal == GOAL_BURN) CHECK(campaign_trees_near(&w, d->radius) > 0);
        if (d->sources >= 0 && d->goal == GOAL_CLEAN) CHECK(w.blight.grid.count == d->sources);
        if (d->seeders >= 0) CHECK(enemies_alive(&w.enemies, ENEMY_SEEDER) == d->seeders);
    }
    for (int r = 0; r < REALM_COUNT; r++) CHECK(worlds[r]);   /* every world has a mission */
    /* The same mission is the same every time. */
    campaign_launch(&w, 4);
    const int count = w.blight.grid.count;
    const float h = w.land.map.height[10][20];
    campaign_launch(&w, 4);
    CHECK(w.blight.grid.count == count && w.land.map.height[10][20] == h);
}

/* ---- the briefing ----------------------------------------------------------- */

static void test_briefing(void)
{
    static World w;
    Input in;
    SDL_memset(&in, 0, sizeof in);
    start_campaign(&w, DIFFICULTY_NORMAL);
    CHECK(w.campaign.briefing && w.campaign.mission == 0 && w.phase == PHASE_WAVE_INTRO && saw(&w, EVT_GAME_STARTED) && !saw(&w, EVT_WAVE_STARTED));
    const Vec3 at = w.craft.pos;
    for (int k = 0; k < GAME_TICK_RATE * 10; k++) tick(&w, &in, NULL);
    CHECK(w.campaign.briefing && w.craft.pos.x == at.x && w.craft.pos.y == at.y);   /* nothing flies, nothing ends */
    /* Only open missions can be chosen: with none won, only the first. */
    in.pressed[ACTION_DOWN] = true;
    tick(&w, &in, NULL);
    CHECK(w.campaign.mission == 0);
    CampaignProgress p = { .done = { true, true } };
    campaign_set_progress(&w, &p);
    CHECK(w.campaign.mission == 2);   /* the first open one not yet won */
    in.pressed[ACTION_DOWN] = true;
    tick(&w, &in, NULL);
    CHECK(w.campaign.mission == 2);
    in.pressed[ACTION_UP] = true;
    tick(&w, &in, NULL);
    CHECK(w.campaign.mission == 1 && saw(&w, EVT_MISSION_CHOSEN) && !saw(&w, EVT_WAVE_STARTED));
    CHECK(campaign_open(&p, 2) && !campaign_open(&p, 3) && campaign_done_count(&p) == 2);
    /* FIRE flies the chosen one (not in the first moment: a key still held from the menu). */
    start_campaign(&w, DIFFICULTY_NORMAL);
    in.pressed[ACTION_FIRE] = true;
    tick(&w, &in, NULL);
    CHECK(w.campaign.briefing);
    for (int k = 0; k < (int)(tune.campaign_brief_delay * (float)GAME_TICK_RATE) + 1; k++) tick(&w, &in, NULL);
    in.pressed[ACTION_FIRE] = true;
    tick(&w, &in, NULL);
    CHECK(!w.campaign.briefing && saw(&w, EVT_WAVE_STARTED) && w.wave == mission_def(0)->sector);
}

/* ---- the goals -------------------------------------------------------------- */

/* Each kind of goal is won when its condition is met, and not before. */
static void test_goals_won(void)
{
    static World w;
    Input in;
    SDL_memset(&in, 0, sizeof in);
    start_campaign(&w, DIFFICULTY_NORMAL);
    for (int m = 0; m < MISSION_COUNT; m++) {
        const MissionDef *d = mission_def(m);
        fly(&w, &in, m);
        CHECK(w.phase == PHASE_PLAYING && !w.campaign.briefing);
        tick(&w, &in, NULL);
        CHECK(w.phase == PHASE_PLAYING);   /* not won at once */
        world_cheat_set_immortal(&w, true);   /* (the goals here, not the flying) */
        switch (d->goal) {
        case GOAL_CLEAN: clean(&w, -1); break;
        case GOAL_AREA:  clean(&w, d->radius); break;
        case GOAL_BURN:  clean(&w, d->radius); break;
        case GOAL_HOLD:
            for (int k = 0; k < (d->amount - 1) * GAME_TICK_RATE; k++) {
                clean(&w, d->radius);
                tick(&w, &in, NULL);
            }
            CHECK(w.phase == PHASE_PLAYING && campaign_time_left(&w) > 0.0f);
            for (int k = 0; k < 2 * GAME_TICK_RATE && w.phase == PHASE_PLAYING; k++) {
                clean(&w, d->radius);
                tick(&w, &in, NULL);
            }
            break;
        case GOAL_REACH: {
            const float tile = tune.land_tile_size;
            flight_place(&w.craft, &w.land, (float)w.campaign.target_i * tile, (float)w.campaign.target_j * tile);
            break;
        }
        case GOAL_HUNT:
            for (int k = 0; k < d->amount - 1; k++) world_emit(&w, EVT_ENEMY_DOWN, ENEMY_HUNTER);
            world_emit(&w, EVT_ENEMY_DOWN, ENEMY_SEEDER);   /* a seeder is not a hunter */
            campaign_update(&w, DT);
            CHECK(w.phase == PHASE_PLAYING && w.campaign.hunters == d->amount - 1);
            world_emit(&w, EVT_ENEMY_DOWN, ENEMY_HUNTER);
            campaign_update(&w, DT);
            break;
        case GOAL_COUNT: break;
        }
        if (w.phase == PHASE_PLAYING) tick(&w, &in, NULL);
        CHECK(w.phase == PHASE_WAVE_CLEAR && w.campaign.progress.done[m] && w.campaign.last_score >= tune.campaign_bonus);
        CHECK(w.campaign.result == (m == MISSION_COUNT - 1 ? CAMPAIGN_ALL_DONE : CAMPAIGN_WON));
        world_cheat_set_immortal(&w, false);
    }
}

/* And lost: the time, the ring, the fuel, the land. */
static void test_goals_lost(void)
{
    static World w;
    Input in;
    SDL_memset(&in, 0, sizeof in);
    start_campaign(&w, DIFFICULTY_NORMAL);
    /* A timed mission: the clock runs out. */
    fly(&w, &in, MISSION_SANDSTORM);
    CHECK(campaign_time_left(&w) > 0.0f && campaign_time_left(&w) <= mission_def(MISSION_SANDSTORM)->time_limit);
    w.campaign.time = mission_def(MISSION_SANDSTORM)->time_limit;
    tick(&w, &in, NULL);
    CHECK(w.phase == PHASE_GAME_OVER && w.campaign.result == CAMPAIGN_FAIL_TIME && saw(&w, EVT_MISSION_FAILED) && saw(&w, EVT_GAME_OVER));
    /* HOLD: more blight in the ring than it may hold. */
    fly(&w, &in, MISSION_LIGHTHOUSE);
    for (int k = 0; k <= tune.campaign_hold_tolerance + 4; k++) spread_take(&w.blight.grid, land_wrap(w.campaign.target_i + 5), land_wrap(w.campaign.target_j - 4 + k));
    tick(&w, &in, NULL);
    CHECK(w.phase == PHASE_GAME_OVER && w.campaign.result == CAMPAIGN_FAIL_SITE);
    /* REACH: no pad refuels, and down dry elsewhere is the end. */
    fly(&w, &in, MISSION_LONG_HAUL);
    const float fuel = w.craft.fuel;
    CHECK(w.craft.on_pad && fuel < w.craft.fuel_max);
    for (int k = 0; k < GAME_TICK_RATE * 3; k++) tick(&w, &in, NULL);
    CHECK(w.craft.on_pad && w.craft.fuel <= fuel && w.phase == PHASE_PLAYING);
    w.craft.fuel = w.campaign.fuel_cap = 0.0f;   /* (dry: the cap follows the fuel down) */
    tick(&w, &in, NULL);
    CHECK(w.phase == PHASE_GAME_OVER && w.campaign.result == CAMPAIGN_FAIL_FUEL);
    /* Any mission: too much of the land taken. */
    fly(&w, &in, MISSION_HUNTER_PASS);
    for (int j = 0; j < LAND_CELLS; j++) {
        for (int i = 0; i < LAND_CELLS; i++) spread_take(&w.blight.grid, i, j);
    }
    tick(&w, &in, NULL);
    CHECK(w.phase == PHASE_GAME_OVER && w.campaign.result == CAMPAIGN_FAIL_LAND);
}

/* REACH: the fuel given is enough to get there, flying straight at the
 * height the bot holds (the Skimmer, Classic piloting, Normal), with some
 * left to come down on the pad. */
static void test_reach_fuel(void)
{
    static World w;
    Input in;
    SDL_memset(&in, 0, sizeof in);
    start_campaign(&w, DIFFICULTY_NORMAL);
    for (int m = 0; m < MISSION_COUNT; m++) {
        if (mission_def(m)->goal != GOAL_REACH) continue;
        fly(&w, &in, m);
        world_cheat_set_immortal(&w, true);   /* (the fuel here, not the flying) */
        w.hold_height = 320.0f;
        const float tile = tune.land_tile_size, start = w.craft.fuel;
        bool there = false;
        for (int k = 0; k < GAME_TICK_RATE * 120 && !there; k++) {
            const float dx = (float)land_delta((int)SDL_floorf(w.craft.pos.x / tile), w.campaign.target_i) * tile;
            const float dz = (float)land_delta((int)SDL_floorf(w.craft.pos.z / tile), w.campaign.target_j) * tile;
            there = SDL_sqrtf(dx * dx + dz * dz) < tile * 4.0f;
            w.cam_yaw = SDL_atan2f(dx, dz);
            in.move_y = -1.0f;   /* forward, the way the camera faces */
            tick(&w, &in, NULL);
        }
        in.move_y = 0.0f;
        SDL_Log("mission %d (%s): there %d after %.0f s, fuel %.0f of %.0f left", m + 1, mission_def(m)->title, there,
                (double)w.campaign.time, (double)w.craft.fuel, (double)start);
        CHECK(there && w.craft.fuel > start * 0.1f);
        world_cheat_set_immortal(&w, false);
    }
}

/* ---- the chain and the progress kept ---------------------------------------- */

/* Won: MISSION COMPLETE, then the next briefing, the score carried on; the
 * last won: CAMPAIGN COMPLETE. Play again keeps what was won. */
static void test_chain(void)
{
    static World w;
    Input in;
    SDL_memset(&in, 0, sizeof in);
    start_campaign(&w, DIFFICULTY_NORMAL);
    fly(&w, &in, 0);
    clean(&w, -1);
    tick(&w, &in, NULL);
    CHECK(w.phase == PHASE_WAVE_CLEAR && saw(&w, EVT_MISSION_DONE) && saw(&w, EVT_WAVE_CLEARED));
    const int score = w.score;
    for (int k = 0; k < (int)(tune.campaign_clear_time * (float)GAME_TICK_RATE) + 2; k++) tick(&w, &in, NULL);
    CHECK(w.campaign.briefing && w.campaign.mission == 1 && w.score == score && w.campaign.progress.done[0]);
    /* The last mission: then the campaign is complete, and the game over says so. */
    fly(&w, &in, MISSION_COUNT - 1);
    clean(&w, -1);
    tick(&w, &in, NULL);
    CHECK(w.campaign.result == CAMPAIGN_ALL_DONE);
    bool complete = false;
    for (int k = 0; k < (int)(tune.campaign_clear_time * (float)GAME_TICK_RATE) + 2; k++) {
        tick(&w, &in, NULL);
        for (int e = 0; e < w.events.count; e++) complete = complete || (w.events.items[e].type == EVT_GAME_OVER && w.events.items[e].value == 3);
    }
    CHECK(w.phase == PHASE_GAME_OVER && complete);
    /* FIRE at the game over: the briefing again, what was won still won. */
    for (int k = 0; k < (int)(tune.game_over_input_delay * (float)GAME_TICK_RATE) + 2; k++) tick(&w, &in, NULL);
    in.pressed[ACTION_FIRE] = true;
    tick(&w, &in, NULL);
    CHECK(w.campaign.briefing && w.score == 0 && w.campaign.progress.done[0] && w.campaign.progress.done[MISSION_COUNT - 1]);
}

/* What is kept: the engine's stats count the won mission's event, write it
 * as text, read it back; the next game gets it through the hook. A cheated
 * run opens nothing. */
static void test_progress_saved(void)
{
    static World w;
    static Stats stats, back;
    Input in;
    SDL_memset(&in, 0, sizeof in);
    stats_init(&stats);
    CHECK(SKIMMER_MISSION_BEST(&(GameEvent){ .value = 1234 * CAMPAIGN_EVENT_STRIDE + 3 }, 3) == 1234);   /* stats.def undoes the value */
    CHECK(SKIMMER_MISSION_BEST(&(GameEvent){ .value = 1234 * CAMPAIGN_EVENT_STRIDE + 3 }, 2) == 0);
    start_campaign(&w, DIFFICULTY_NORMAL);
    for (int m = 0; m < 2; m++) {
        campaign_launch(&w, m);
        for (int k = 0; k < (int)(world_intro_time(&w) * (float)GAME_TICK_RATE) + 2; k++) tick(&w, &in, &stats);
        if (mission_def(m)->goal == GOAL_CLEAN) clean(&w, -1);
        else clean(&w, mission_def(m)->radius);
        tick(&w, &in, &stats);
        CHECK(w.phase == PHASE_WAVE_CLEAR);
    }
    const CampaignProgress won = w.campaign.progress;
    CHECK(stats.value[STAT_MISSIONS] == 2 && stats.value[STAT_MISSION_BEST_0] == won.best[0] && stats.value[STAT_MISSION_BEST_1] == won.best[1]);
    char text[4096];
    CHECK(stats_format(&stats, text, sizeof text) > 0 && SDL_strstr(text, "mission_2_best") != NULL);
    stats_init(&back);
    stats_parse(&back, text);
    CampaignProgress p;
    campaign_read_progress(&p, &back);
    CHECK(p.done[0] && p.done[1] && !p.done[2] && p.best[0] == won.best[0] && p.best[1] == won.best[1] && campaign_done_count(&p) == 2);
    /* A new campaign game, handed the stats as the engine does: mission 3 is chosen. */
    start_campaign(&w, DIFFICULTY_NORMAL);
    skimmer_read_stats(&w, &back);
    CHECK(w.campaign.briefing && w.campaign.mission == 2 && w.campaign.progress.best[1] == won.best[1]);
    /* Another mode never reads them. */
    start_game(&w, 7, DIFFICULTY_NORMAL);
    skimmer_read_stats(&w, &back);
    CHECK(!w.campaign.progress.done[0]);
    /* A cheated run's win is not kept. */
    stats_init(&stats);
    start_campaign(&w, DIFFICULTY_NORMAL);
    world_cheat_set_infinite_lives(&w, true);
    campaign_launch(&w, 0);
    for (int k = 0; k < (int)(world_intro_time(&w) * (float)GAME_TICK_RATE) + 2; k++) tick(&w, &in, &stats);
    clean(&w, -1);
    tick(&w, &in, &stats);
    CHECK(w.phase == PHASE_WAVE_CLEAR && stats.value[STAT_MISSION_BEST_0] == 0 && stats.value[STAT_MISSIONS] == 0);
}

int main(void)
{
    test_list();
    test_briefing();
    test_goals_won();
    test_goals_lost();
    test_reach_fuel();
    test_chain();
    test_progress_saved();
    return test_finish();
}
