/* =============================================================================
 * game/campaign.c: the campaign's rules (see campaign.h)
 *
 * The missions come from game/missions.def. A mission is started like any
 * sector (world_start_sector: its land, trees, blight and seeders), from
 * its own seed and with its own random numbers, so it is the same every
 * time; then its own start is laid over that (the sources, the seeders, the
 * extra blight near the target, the fuel). Its goal is judged after every
 * tick of the World (campaign_update). The drawing is game/campaign_draw.c.
 * ============================================================================= */

#include "game/world.h"
#include "game/campaign.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"
#include "systems/stats.h"   /* the mission records: STAT_MISSION_BEST_0 .. */

/* The list, as a table: one MissionDef a line of game/missions.def.
 * 'GOAL_##goal' glues GOAL_ and the column's word into the enum's name. */
static const MissionDef MISSIONS[MISSION_COUNT] = {
#define GAME_MISSION(id, sector_, seed_, goal_, amount_, pad_, radius_, time_, fuel_, sources_, seeders_, near_, title_, goal_text_, b1, b2, b3) \
    [MISSION_##id] = { (sector_), (seed_), GOAL_##goal_, (amount_), (pad_), (radius_), (float)(time_), (fuel_), (sources_), (seeders_), (near_), \
                       (title_), (goal_text_), { (b1), (b2), (b3) } },
#include "game/missions.def"
#undef GAME_MISSION
};

/* Each mission's own random numbers start from this and its number. */
enum { CAMPAIGN_RNG_BASE = 9000 };

const MissionDef *mission_def(int mission)
{
    return (mission >= 0 && mission < MISSION_COUNT) ? &MISSIONS[mission] : NULL;
}

const char *mission_goal_name(MissionGoal goal)
{
    static const char *const NAMES[GOAL_COUNT] = { "CLEAN", "CLEAN THE RING", "BURN", "HOLD", "REACH", "HUNT" };
    return (goal >= 0 && goal < GOAL_COUNT) ? NAMES[goal] : "";
}

bool campaign_open(const CampaignProgress *p, int mission)
{
    if (mission < 0 || mission >= MISSION_COUNT) return false;
    return mission == 0 || p->done[mission] || p->done[mission - 1];
}

int campaign_done_count(const CampaignProgress *p)
{
    int n = 0;
    for (int m = 0; m < MISSION_COUNT; m++) n += p->done[m] ? 1 : 0;
    return n;
}

void campaign_read_progress(CampaignProgress *p, const struct Stats *stats)
{
    SDL_memset(p, 0, sizeof *p);
    for (int m = 0; m < MISSION_COUNT; m++) {
        /* The records are in mission order (game/stats.def). A won mission
         * always scored something: its bonus is never 0. */
        const long long best = stats->value[STAT_MISSION_BEST_0 + m];
        p->best[m] = (int)SDL_clamp(best, 0, (long long)SDL_MAX_SINT32);
        p->done[m] = best > 0;
    }
}

static void set_phase(World *w, WorldPhase phase)
{
    w->phase = phase;
    w->phase_time = 0.0f;
}

/* ---- a mission's land and start ------------------------------------------ */

/* The target pad: the one listed, or the outpost farthest from home within
 * tune.campaign_target_reach tiles (the nearest one if none is that near). */
static int target_pad(const Land *land, int wanted)
{
    if (wanted >= 0 && wanted < land->map.pad_count) return wanted;
    int best = 0, best_d = -1, nearest = 0, nearest_d = 1 << 30;
    for (int p = 1; p < land->map.pad_count; p++) {
        const int d = SDL_max(SDL_abs(land_delta(land->map.pads_i[0], land->map.pads_i[p])), SDL_abs(land_delta(land->map.pads_j[0], land->map.pads_j[p])));
        if (d <= tune.campaign_target_reach && d > best_d) { best = p; best_d = d; }
        if (d < nearest_d) { nearest = p; nearest_d = d; }
    }
    return best_d >= 0 ? best : nearest;
}

/* The square distance (in tiles, round the wrapping world) from the target to tile (i, j). */
static int target_distance(const Campaign *c, int i, int j)
{
    return SDL_max(SDL_abs(land_delta(c->target_i, i)), SDL_abs(land_delta(c->target_j, j)));
}

/* The tile under a world point. */
static void tile_of(float x, float z, int *i, int *j)
{
    *i = land_wrap((int)SDL_floorf(x / tune.land_tile_size));
    *j = land_wrap((int)SDL_floorf(z / tune.land_tile_size));
}

/* 'count' blighted tiles at random between 'from' and 'to' tiles from the target. */
static void blight_near_target(World *w, int count, int from, int to)
{
    const Campaign *c = &w->campaign;
    enum { TRIES = 40 };   /* a tile may be sea or a pad: try others */
    for (int n = 0, t = 0; n < count && t < count * TRIES; t++) {
        const int di = rng_range(&w->rng, -to, to + 1), dj = rng_range(&w->rng, -to, to + 1);   /* (hi is left out) */
        if (SDL_max(SDL_abs(di), SDL_abs(dj)) < from) continue;
        if (spread_take(&w->blight.grid, land_wrap(c->target_i + di), land_wrap(c->target_j + dj))) n++;
    }
}

/* BURN: every tree in the ring starts blighted, its tile too. */
static void blight_ring_trees(World *w, int radius)
{
    for (int n = 0; n < w->trees.count; n++) {
        Tree *t = &w->trees.items[n];
        int i, j;
        tile_of(t->base.x, t->base.z, &i, &j);
        if (!t->active || target_distance(&w->campaign, i, j) > radius) continue;
        t->blighted = true;
        spread_take(&w->blight.grid, i, j);
    }
}

/* Mission 'm' as a sector (its land, the blight, the seeders), then its own
 * start laid over that. Emits the sector's events (the caller may drop them). */
static void set_up(World *w, int mission)
{
    const int m = SDL_clamp(mission, 0, MISSION_COUNT - 1);
    const MissionDef *d = &MISSIONS[m];
    Campaign *c = &w->campaign;
    w->land_seed = d->seed;
    rng_seed(&w->rng, (Uint64)CAMPAIGN_RNG_BASE + (Uint64)m, 1u);
    world_start_sector(w, d->sector);
    c->mission = m;
    c->target_pad = target_pad(&w->land, d->pad);
    c->target_i = w->land.map.pads_i[c->target_pad];
    c->target_j = w->land.map.pads_j[c->target_pad];
    if (d->sources >= 0) {   /* its own sources in place of the sector's */
        blight_init(&w->blight, &w->land);
        blight_seed(&w->blight, &w->land, &w->rng, d->sources);
    }
    if (d->seeders >= 0) {
        enemies_clear(&w->enemies);
        enemies_spawn_seeders(&w->enemies, &w->land, &w->rng, d->seeders);
    }
    if (d->goal == GOAL_AREA) blight_near_target(w, d->near, 0, d->radius);
    if (d->goal == GOAL_HOLD) spread_clear_area(&w->blight.grid, c->target_i, c->target_j, d->radius);   /* the ring starts clean */
    if (d->goal == GOAL_HOLD) blight_near_target(w, d->near, d->radius + tune.campaign_hold_gap, d->radius + tune.campaign_hold_gap + tune.campaign_hold_spread);
    if (d->goal == GOAL_BURN) blight_ring_trees(w, d->radius);
    w->craft.fuel = clampf(d->fuel, 0.0f, 1.0f) * w->craft.fuel_max;
    c->fuel_cap = d->goal == GOAL_REACH ? w->craft.fuel : -1.0f;
}

/* The briefing's backdrop: mission 'm''s land as it will be at the start.
 * Its "sector started" events are dropped: nothing has started yet (a
 * world reached must not count while the player is only choosing). */
static void show(World *w, int m)
{
    const int kept = w->events.count;
    set_up(w, m);
    w->events.count = kept;
    w->alive = false;   /* no craft on the pad yet (nor drawn): launching puts one there */
}

/* The mission to choose first: the first open one not yet won (all won: the first). */
static int first_choice(const CampaignProgress *p)
{
    for (int m = 0; m < MISSION_COUNT; m++) {
        if (campaign_open(p, m) && !p->done[m]) return m;
    }
    return 0;
}

static void open_briefing(World *w, int m)
{
    Campaign *c = &w->campaign;
    c->briefing = true;
    c->brief_time = 0.0f;
    c->result = CAMPAIGN_FLYING;
    show(w, m);
    set_phase(w, PHASE_WAVE_INTRO);
}

void campaign_begin(World *w)
{
    SDL_memset(&w->campaign, 0, sizeof w->campaign);
    open_briefing(w, first_choice(&w->campaign.progress));
}

void campaign_set_progress(World *w, const CampaignProgress *p)
{
    w->campaign.progress = *p;
    if (w->campaign.briefing) open_briefing(w, first_choice(p));
}

void skimmer_read_stats(World *w, const struct Stats *stats)
{
    if (w->mode != MODE_CAMPAIGN || w->demo) return;
    CampaignProgress p;
    campaign_read_progress(&p, stats);
    campaign_set_progress(w, &p);
}

/* ---- the briefing --------------------------------------------------------- */

/* The open mission 'step' places from 'm' (+1 down the list, -1 up), or 'm'. */
static int step_choice(const CampaignProgress *p, int m, int step)
{
    const int next = m + step;
    return campaign_open(p, next) ? next : m;
}

bool campaign_update_briefing(World *w, const Input *in, float dt)
{
    Campaign *c = &w->campaign;
    if (!c->briefing) return false;
    c->brief_time += dt;
    w->cam_yaw += tune.campaign_brief_turn * dt;   /* the land turns slowly behind the words */
    const int step = (input_pressed(in, ACTION_DOWN) || input_pressed(in, ACTION_NEXT_WEAPON) ? 1 : 0)
                   - (input_pressed(in, ACTION_UP) || input_pressed(in, ACTION_PREV_WEAPON) ? 1 : 0);
    const int m = step_choice(&c->progress, c->mission, step);
    if (m != c->mission) {
        show(w, m);
        world_emit(w, EVT_MISSION_CHOSEN, m);
    }
    const bool go = input_pressed(in, ACTION_FIRE) || input_pressed(in, ACTION_CONFIRM);
    if (go && c->brief_time >= tune.campaign_brief_delay) campaign_launch(w, c->mission);
    return true;
}

void campaign_launch(World *w, int mission)
{
    Campaign *c = &w->campaign;
    const int m = SDL_clamp(mission, 0, MISSION_COUNT - 1);
    c->briefing = false;
    c->time = 0.0f;
    c->hunters = 0;
    c->result = CAMPAIGN_FLYING;
    c->start_score = w->score;
    w->lives = difficulty_profile(w->difficulty)->lives;   /* each mission with every craft */
    set_up(w, m);
}

/* ---- judging a mission ----------------------------------------------------- */

int campaign_blight_near(const World *w, int radius)
{
    const Campaign *c = &w->campaign;
    int n = 0;
    for (int dj = -radius; dj <= radius; dj++) {
        for (int di = -radius; di <= radius; di++) {
            n += spread_taken(&w->blight.grid, land_wrap(c->target_i + di), land_wrap(c->target_j + dj)) ? 1 : 0;
        }
    }
    return n;
}

int campaign_trees_near(const World *w, int radius)
{
    int n = 0;
    for (int k = 0; k < w->trees.count; k++) {
        const Tree *t = &w->trees.items[k];
        if (!t->active || !t->blighted) continue;
        int i, j;
        tile_of(t->base.x, t->base.z, &i, &j);
        n += target_distance(&w->campaign, i, j) <= radius ? 1 : 0;
    }
    return n;
}

float campaign_time_left(const World *w)
{
    const MissionDef *d = &MISSIONS[w->campaign.mission];
    const float limit = d->goal == GOAL_HOLD ? (float)d->amount : d->time_limit;
    return limit > 0.0f ? SDL_max(0.0f, limit - w->campaign.time) : -1.0f;
}

/* True once the craft rests on the target pad. */
static bool on_target(const World *w)
{
    if (!w->alive || !w->craft.landed) return false;
    int i, j;
    tile_of(w->craft.pos.x, w->craft.pos.z, &i, &j);
    return land_pad_at(&w->land, i, j) == w->campaign.target_pad;
}

static bool goal_met(const World *w)
{
    const MissionDef *d = &MISSIONS[w->campaign.mission];
    switch (d->goal) {
    case GOAL_CLEAN: return w->blight.grid.count == 0 && trees_blighted(&w->trees) == 0 && enemies_alive(&w->enemies, ENEMY_SEEDER) == 0;
    case GOAL_AREA:  return campaign_blight_near(w, d->radius) == 0 && campaign_trees_near(w, d->radius) == 0;
    case GOAL_BURN:  return campaign_trees_near(w, d->radius) == 0;
    case GOAL_HOLD:  return w->campaign.time >= (float)d->amount;
    case GOAL_REACH: return on_target(w);
    case GOAL_HUNT:  return w->campaign.hunters >= d->amount;
    case GOAL_COUNT: break;
    }
    return false;
}

/* Why the mission can no longer be won, or CAMPAIGN_FLYING. */
static CampaignResult failure(const World *w)
{
    const MissionDef *d = &MISSIONS[w->campaign.mission];
    if (blight_share(&w->blight) >= tune.blight_lose_share) return CAMPAIGN_FAIL_LAND;
    if (d->goal == GOAL_HOLD && campaign_blight_near(w, d->radius) > tune.campaign_hold_tolerance) return CAMPAIGN_FAIL_SITE;
    if (d->goal != GOAL_HOLD && d->time_limit > 0.0f && w->campaign.time >= d->time_limit) return CAMPAIGN_FAIL_TIME;
    if (d->goal == GOAL_REACH && w->alive && w->craft.landed && w->craft.fuel <= 0.0f && !on_target(w)) return CAMPAIGN_FAIL_FUEL;
    return CAMPAIGN_FLYING;
}

/* Won: the bonus (more for later missions, and for time left), the record
 * kept, the event that keeps it between games. */
static void win(World *w)
{
    Campaign *c = &w->campaign;
    const int m = c->mission;
    const float left = SDL_max(0.0f, campaign_time_left(w));
    const float limit = MISSIONS[m].goal == GOAL_HOLD ? 0.0f : MISSIONS[m].time_limit;
    world_add_score(w, tune.campaign_bonus + tune.campaign_bonus_step * m + (limit > 0.0f ? (int)(left * (float)tune.campaign_time_bonus) : 0));
    c->last_score = SDL_clamp(w->score - c->start_score, 1, SDL_MAX_SINT32 / CAMPAIGN_EVENT_STRIDE - 1);
    c->progress.done[m] = true;
    c->progress.best[m] = SDL_max(c->progress.best[m], c->last_score);
    enemies_end_attack(&w->enemies);
    world_emit(w, EVT_WAVE_CLEARED, 0);
    world_emit(w, EVT_MISSION_DONE, c->last_score * CAMPAIGN_EVENT_STRIDE + m);
    c->result = m == MISSION_COUNT - 1 ? CAMPAIGN_ALL_DONE : CAMPAIGN_WON;
    set_phase(w, PHASE_WAVE_CLEAR);
}

static void fail(World *w, CampaignResult why)
{
    w->campaign.result = why;
    world_emit(w, EVT_MISSION_FAILED, (int)why);
    set_phase(w, PHASE_GAME_OVER);
    world_emit(w, EVT_GAME_OVER, why == CAMPAIGN_FAIL_LAND ? 1 : 2);   /* 1: the land lost, as in the other modes; 2: a mission failed */
}

/* After MISSION COMPLETE: the briefing for the next one, or (the last won) CAMPAIGN COMPLETE. */
static void next(World *w)
{
    Campaign *c = &w->campaign;
    if (c->result == CAMPAIGN_ALL_DONE) {
        set_phase(w, PHASE_GAME_OVER);
        world_emit(w, EVT_GAME_OVER, 3);   /* 3: the campaign is complete */
        return;
    }
    open_briefing(w, step_choice(&c->progress, c->mission, 1));
}

void campaign_update(World *w, float dt)
{
    Campaign *c = &w->campaign;
    if (c->briefing) return;
    /* REACH: no pad refuels. The cap follows the fuel down; a new craft starts with the mission's fuel again. */
    if (c->fuel_cap >= 0.0f) {
        if (!w->alive) c->fuel_cap = clampf(MISSIONS[c->mission].fuel, 0.0f, 1.0f) * w->craft.fuel_max;
        w->craft.fuel = SDL_min(w->craft.fuel, c->fuel_cap);
        c->fuel_cap = w->craft.fuel;
    }
    if (w->phase == PHASE_WAVE_CLEAR) {
        if (w->phase_time >= tune.campaign_clear_time) next(w);
        return;
    }
    if (w->phase != PHASE_PLAYING) return;
    c->time += dt;
    for (int k = 0; k < w->events.count; k++) {   /* this tick's events: the hunters brought down */
        const GameEvent *e = &w->events.items[k];
        if (e->type == EVT_ENEMY_DOWN && e->value == (int)ENEMY_HUNTER) c->hunters++;
    }
    if (goal_met(w)) {
        win(w);
        return;
    }
    const CampaignResult why = failure(w);
    if (why != CAMPAIGN_FLYING) fail(w, why);
}
