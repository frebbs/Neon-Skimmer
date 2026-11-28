/* =============================================================================
 * game/world.c: the rules of the game (see world.h)
 *
 * The land, its trees and pads are made from the seed at the start. Each
 * wave the blight starts from its sources and, once the wave is under way,
 * spreads (game/blight.c). Every tick the controls become a FlightInput,
 * the flight model moves the craft (game/flight.c) and FIRE sends shots
 * from its nose (game/shots.c): a shot on the ground cleans the blight
 * there, a shot on a blighted tree burns it. A crash (hard ground, a tree,
 * the sea, or touching down on the blight) costs a life; the next craft
 * waits on the home pad. The wave ends when the land is clean; the game
 * ends with the last life, or when the blight covers too much of it. Every tick runs the same steps in the same order, so
 * a seed and the inputs always replay the same game.
 * The rules never play a sound or draw: they EMIT events (core/events.h);
 * the engine's listeners and world_draw.c do the rest.
 * ============================================================================= */

#include "game/world.h"
#include "game/realms.h"
#include "systems/save.h"   /* the game settings list: GAME_SETTING_*, save_game_setting_count */

#include <SDL3/SDL.h>
#include "core/config.h"
#include "core/tuning.h"

/* CLASSIC always flies over the same land: the land made from this seed. */
enum { CLASSIC_LAND_SEED = 1987 };

/* Adds an event to this tick's queue, with the snapshot every event carries
 * (wave, lives, score...), so a listener never has to look back into the World. */
static void emit(World *w, EventType type, int value)
{
    GameEvent e = {
        .type = type, .value = value, .x = w->craft.pos.x,
        .wave = w->wave, .lives = w->lives, .score = w->score,
        .difficulty = (int)w->difficulty, .mode = (int)w->mode,
        .flawless = !w->wave_life_lost, .perfect = true,
        .cheated = w->cheated || w->demo,
    };
    events_push(&w->events, &e);
}

static void set_phase(World *w, WorldPhase phase)
{
    w->phase = phase;
    w->phase_time = 0.0f;
}

int world_seeders(int wave)
{
    const int n = tune.seeders_base + (int)((float)(SDL_max(wave, 1) - 1) * tune.seeders_per_sector);
    return SDL_clamp(n, 0, tune.seeders_max) + tune.realm_seeders[realm_of_sector(wave)];
}

int world_blight_sources(int wave)
{
    const int n = tune.blight_sources_base + (SDL_max(wave, 1) - 1) * tune.blight_sources_per_wave;
    return SDL_clamp(n, 1, tune.blight_sources_max);
}

/* Points, times the difficulty's multiplier. */
static void add_score(World *w, int points)
{
    const int gained = (int)((float)points * difficulty_profile(w->difficulty)->score_multiplier + 0.5f);
    if (gained <= 0) return;
    w->score += gained;
    emit(w, EVT_SCORE_CHANGED, gained);
}

static void spawn_craft(World *w);   /* below */

/* A sector's land seed: each sector a new land, the same one every time
 * from the same game seed (CLASSIC: from its fixed seed). */
static Uint64 sector_land_seed(const World *w, int sector)
{
    return w->land_seed + (Uint64)(SDL_max(sector, 1) - 1) * 7919u;
}

/* A new sector: a new land of its world, its trees, the blight's grid, the
 * wind, and the craft resting on the home pad with a full tank. */
static void enter_sector(World *w, int sector)
{
    const RealmId realm = realm_of_sector(sector);
    const Uint64 seed = sector_land_seed(w, sector);
    land_generate(&w->land, seed, (int)realm);
    trees_plant(&w->trees, &w->land, seed);
    blight_init(&w->blight, &w->land);
    enemies_clear(&w->enemies);
    SDL_memset(w->shots, 0, sizeof w->shots);
    particles3_clear(&w->effects3);
    enum { SALT_WIND = 77 };
    const float a = land_hash01(seed, SALT_WIND, sector, 0) * 2.0f * SDL_PI_F;
    w->wind = vec2_scale(vec2(SDL_cosf(a), SDL_sinf(a)), tune.realm_wind[realm]);
    spawn_craft(w);
}

float world_intro_time(const World *w)
{
    /* A new world's first sector: longer, to read its name and line. */
    return realm_sector_in(w->wave) == 1 ? tune.realm_intro_time : tune.wave_intro_time;
}

/* A wave, in the engine's word: here a SECTOR (game/realms.h). */
static void start_wave(World *w, int wave)
{
    enter_sector(w, wave);
    w->wave = wave;
    w->wave_life_lost = false;
    /* CLASSIC brings the same waves every game: its randomness restarts
     * from the wave's number. The other modes carry on from the seed. */
    if (w->mode == MODE_CLASSIC) rng_seed(&w->rng, 1000u + (Uint64)wave, 1u);
    blight_seed(&w->blight, &w->land, &w->rng, world_blight_sources(wave) + tune.realm_extra_sources[realm_of_sector(wave)]);
    enemies_spawn_seeders(&w->enemies, &w->land, &w->rng, world_seeders(wave));
    set_phase(w, PHASE_WAVE_INTRO);
    emit(w, EVT_WAVE_STARTED, 0);
}

Vec3 world_start_position(const World *w)
{
    const float tile = tune.land_tile_size;
    const float x = (float)w->land.pad_i * tile, z = (float)w->land.pad_j * tile;
    return vec3(x, flight_rest_height(land_height_at(&w->land, x, z)), z);
}

/* A new craft resting on the pad, with a full tank. */
static void spawn_craft(World *w)
{
    const Vec3 at = world_start_position(w);
    flight_place(&w->craft, &w->land, at.x, at.z);
    w->craft.on_pad = true;
    w->alive = true;
    w->dead_time = 0.0f;
    w->cam_yaw = w->cam_prev_yaw = 0.0f;   /* every flight starts facing north */
    w->aim_pitch = tune.shot_pitch_degrees * SDL_PI_F / 180.0f;
    w->hold_on = tune.hold_default != 0;
    w->hold_height = 0.0f;                  /* resting on the pad: climb to take off */
}

void world_start(World *w, const GameSetup *setup)
{
    /* Copy the setup FIRST: 'setup' may point at w->setup itself ("play
     * again"), which the memset below would wipe. */
    GameSetup s = *setup;
    SDL_memset(w, 0, sizeof *w);
    w->setup      = s;
    w->mode       = s.mode;
    w->difficulty = s.difficulty;
    w->seed       = s.seed;
    w->demo       = s.demo;
    w->speed_percent = s.speed_percent > 0 ? s.speed_percent : 100;
    w->cheat_infinite_lives = s.infinite_lives;
    w->cheated    = s.infinite_lives || s.cheat_ship;
    w->ship       = (s.ship >= 0 && s.ship < SHIP_COUNT) ? s.ship : SHIP_BALANCED;
    w->lives      = difficulty_profile(w->difficulty)->lives;
    w->shake_strength = 1.0f;
    rng_seed(&w->rng, s.seed, 1u);
    particles_init(&w->particles, s.seed ^ 0x5EEDull);   /* effects have their own randomness (render/particle.h) */
    particles3_init(&w->effects3, s.seed ^ 0x3DFull);

    /* ENDLESS and DAILY make their land from the game's seed (the Daily
     * seed is the day's), CLASSIC always from the same one. */
    w->land_seed = (w->mode == MODE_CLASSIC) ? (Uint64)CLASSIC_LAND_SEED : s.seed;
    w->piloting = (s.piloting >= 0 && s.piloting < PILOTING_COUNT) ? s.piloting : PILOTING_CLASSIC;
    w->look_speed = 1.0f;   /* until the settings say otherwise (skimmer_apply_settings) */
    w->lock.target = -1;
    w->lock_mode = LOCK_AUTO;

    emit(w, EVT_GAME_STARTED, 0);
    start_wave(w, 1);
}

/* The highest ground under the craft now and where it will be in the next
 * second and a half, so the hold climbs before a hill, not into it. */
static float ground_ahead(const World *w)
{
    const Craft *c = &w->craft;
    float g = land_height_at(&w->land, c->pos.x, c->pos.z);
    for (int s = 1; s <= 3; s++) {
        const float t = 0.5f * (float)s;
        g = SDL_max(g, land_height_at(&w->land, c->pos.x + c->vel.x * t, c->pos.z + c->vel.z * t));
    }
    return g;
}

/* The height hold's thrust: the climb or sink it wants towards its height
 * over the ground ahead, then the push that gives it, as a share of the
 * engine's full thrust (along the craft's lean). At a height of 0 it comes
 * down at a steady, gentle rate until it lands, and then rests. */
static float hold_throttle(const World *w)
{
    const Craft *c = &w->craft;
    if (c->landed && w->hold_height <= 0.0f) return 0.0f;
    float want_vy;
    if (w->hold_height <= 0.0f) {
        want_vy = -tune.hold_land_sink;
    } else {
        const float target = flight_rest_height(ground_ahead(w)) + w->hold_height;
        want_vy = clampf((target - c->pos.y) * tune.hold_gain, -tune.hold_max_sink, tune.hold_max_climb);
    }
    const float need = (want_vy - c->vel.y) * tune.hold_response + tune.flight_gravity;
    const float up = SDL_max(flight_axis(c->attitude).y, 0.2f);
    return clampf(need / (tune.flight_thrust * up), 0.0f, 1.0f);
}

/* HOLD (E, pad Y) switches the hold on and off; switched on, it holds the
 * height the craft is at. While on, CLIMB (Space, pad A) raises the held
 * height and DESCEND (Shift, left shoulder) lowers it; lowered to 0, the
 * craft lands. */
static void update_hold(World *w, const Input *in, float dt)
{
    const Craft *c = &w->craft;
    if (input_pressed(in, ACTION_HOLD)) {
        w->hold_on = !w->hold_on;
        const float above = c->pos.y - flight_rest_height(land_height_at(&w->land, c->pos.x, c->pos.z));
        w->hold_height = c->landed ? 0.0f : clampf(above, 0.0f, tune.hold_max_height);
    }
    if (!w->hold_on) return;
    const bool up = input_down(in, ACTION_CLIMB);
    const bool down = input_down(in, ACTION_DESCEND);
    w->hold_height = clampf(w->hold_height + ((float)up - (float)down) * tune.hold_change_rate * dt, 0.0f, tune.hold_max_height);
}

void world_look(World *w, const Input *in, float dt)
{
    /* The mouse's motion, and the LOOK axes (the arrow keys, the right stick: game/actions.def). */
    w->cam_yaw += in->mouse_dx * tune.look_mouse_turn * w->look_speed + in->axis[AXIS_LOOK_X] * tune.look_stick_turn * dt;
    const float deg = SDL_PI_F / 180.0f;
    /* Up the screen (negative) aims farther, at a shallower angle; INVERT AIM swaps that. */
    const float mouse_dy = w->look_invert ? -in->mouse_dy : in->mouse_dy;
    w->aim_pitch = clampf(w->aim_pitch + mouse_dy * tune.look_mouse_aim * w->look_speed + in->axis[AXIS_LOOK_Y] * tune.look_stick_aim * dt,
                          tune.aim_min_degrees * deg, tune.aim_max_degrees * deg);
    /* The target round where the guns now point (none with the lock off, or once the craft is gone). */
    const Vec3 gun = world_gun_direction(w->cam_yaw, w->aim_pitch);
    const float cone = (w->lock_mode == LOCK_OFF || !w->alive) ? 0.0f : tune.lock_cone_degrees[w->difficulty] * deg;
    lock_update(&w->lock, &w->enemies, vec3_add(w->craft.pos, vec3_scale(gun, tune.shot_muzzle)), w->craft.vel, gun, cone,
                tune.lock_time[w->difficulty], dt);
}

void skimmer_apply_settings(World *w, const int *values)
{
    /* MOUSE SPEED: its steps spread evenly from the slowest to the fastest. */
    const int steps = save_game_setting_count(GAME_SETTING_MOUSE_SPEED) - 1;
    const float t = steps > 0 ? (float)values[GAME_SETTING_MOUSE_SPEED] / (float)steps : 0.5f;
    w->look_speed  = tune.look_speed_slowest + (tune.look_speed_fastest - tune.look_speed_slowest) * t;
    w->look_invert = values[GAME_SETTING_MOUSE_INVERT] != 0;
    const int lock = values[GAME_SETTING_LOCK];
    if (!w->demo) w->lock_mode = (lock >= 0 && lock < LOCK_MODE_COUNT) ? (LockMode)lock : LOCK_AUTO;
    if (w->demo) return;   /* the demo flies as the bot was tuned (Classic) */
    const int p = values[GAME_SETTING_PILOTING];
    w->piloting = w->setup.piloting = (p >= 0 && p < PILOTING_COUNT) ? (Piloting)p : PILOTING_CLASSIC;
}

FlightInput world_controls(World *w, const Input *in)
{
    FlightInput f = { .attitude = { 0.0f, 0.0f }, .throttle = 0.0f };
    /* The move keys or the left stick lean the craft: up (W) away from the
     * camera, right (D) to its right. Turned by the camera's yaw to get the
     * lean over the ground (x east, y north). */
    const Vec2 screen = vec2_scale(vec2(in->move_x, -in->move_y), tune.flight_stick_lean);
    const float s = SDL_sinf(w->cam_yaw), c = SDL_cosf(w->cam_yaw);
    f.attitude = vec2(screen.x * c + screen.y * s, -screen.x * s + screen.y * c);
    /* With the height hold on, the autopilot works the engine. */
    if (w->hold_on) {
        f.throttle = hold_throttle(w);
        return f;
    }
    /* Hold off: CLIMB (Space, pad A: full thrust; the left trigger: as far as
     * it is pulled), DESCEND (Shift, left shoulder) the gentle thrust. */
    const float climb = input_amount(in, ACTION_CLIMB);
    f.throttle = SDL_max(climb, input_down(in, ACTION_DESCEND) ? tune.flight_half_thrust : 0.0f);
    return f;
}

/* The effects' colours (vector look): flame, blight spores. */
static const Color FX_FLAME  = { 1.0f, 0.55f, 0.15f, 1.0f };
static const Color FX_SPORE  = { 1.0f, 0.2f, 0.35f, 1.0f };
static const Color FX_ENGINE = { 0.3f, 0.8f, 1.0f, 1.0f };

/* The land as the effects' ground (render3d/particle3d.h). */
static float fx_ground(const void *ctx, float x, float z)
{
    return land_height_at((const Land *)ctx, x, z);
}

/* The engine's exhaust, while it burns: down along the craft's "up" axis, tilted by its lean. */
static void exhaust(World *w)
{
    const Craft *c = &w->craft;
    if (c->throttle <= 0.0f) return;
    const Vec3 down = vec3_normalise(vec3(-c->attitude.x, -1.0f, -c->attitude.y), vec3(0.0f, -1.0f, 0.0f));
    const Vec3 nozzle = vec3_add(c->pos, vec3_scale(down, tune.craft_draw_size * 0.5f));
    particles3_exhaust(&w->effects3, nozzle, down, tune.fx_exhaust_speed, FX_ENGINE, tune.fx_exhaust_size, c->throttle);
}

static void crash(World *w)
{
    particles3_explosion(&w->effects3, w->craft.pos, FX_FLAME, tune.fx_explosion_size, tune.fx_explosion_sparks);
    w->wave_life_lost = true;
    w->alive = false;
    w->dead_time = 0.0f;
    w->craft.vel = vec3(0.0f, 0.0f, 0.0f);
    w->craft.throttle = 0.0f;
    if (!w->cheat_infinite_lives) w->lives--;
    emit(w, EVT_PLAYER_HIT, 0);
}

Vec3 world_gun_direction(float yaw, float pitch)
{
    const float cp = SDL_cosf(pitch);
    return vec3(SDL_sinf(yaw) * cp, -SDL_sinf(pitch), SDL_cosf(yaw) * cp);
}

bool world_aim(const World *w, Vec3 *impact)
{
    const Craft *c = &w->craft;
    const Vec3 gun = world_gun_direction(w->cam_yaw, w->aim_pitch);
    return shots_predict(vec3_add(c->pos, vec3_scale(gun, tune.shot_muzzle)), vec3_add(c->vel, vec3_scale(gun, tune.shot_speed)), &w->land, impact);
}

/* FIRE (the left button, Ctrl, pad RT or X: game/actions.def): a shot from
 * the guns, along the aim, whenever the cooldown allows. */
static void fire(World *w, const Input *in, float dt)
{
    if (w->fire_cooldown > 0.0f) w->fire_cooldown -= dt;
    const bool held = input_down(in, ACTION_FIRE);
    if (!held || w->fire_cooldown > 0.0f || !w->alive) return;
    const Craft *c = &w->craft;
    Vec3 gun = world_gun_direction(w->cam_yaw, w->aim_pitch);
    const Vec3 from = vec3_add(c->pos, vec3_scale(gun, tune.shot_muzzle));
    /* TARGET LOCK on AUTO: a locked shot turns onto the target, as far as the difficulty allows. */
    if (w->lock_mode == LOCK_AUTO) gun = lock_fire_direction(&w->lock, gun, tune.lock_assist_degrees[w->difficulty] * SDL_PI_F / 180.0f);
    if (!shots_fire(w->shots, from, vec3_add(c->vel, vec3_scale(gun, tune.shot_speed)))) return;
    w->fire_cooldown = tune.shot_cooldown;
    emit(w, EVT_SHOT_FIRED, 0);
}

/* What this tick's shots hit: the ground (cleaning the blight there) or a
 * tree (burning it, if it is blighted; a healthy tree just stops it). */
/* Shots that pass an enemy this tick bring it down (before they move on). */
static void shoot_enemies(World *w, float dt)
{
    for (int s = 0; s < SHOT_MAX; s++) {
        Shot *shot = &w->shots[s];
        if (!shot->active) continue;
        const int hit = enemies_hit_by(&w->enemies, shot->pos, vec3_add(shot->pos, vec3_scale(shot->vel, dt)));
        if (hit < 0) continue;
        Enemy *n = &w->enemies.items[hit];
        shot->active = false;
        n->active = false;
        particles3_explosion(&w->effects3, n->pos, n->kind == ENEMY_SEEDER ? FX_SPORE : FX_FLAME, tune.fx_explosion_size, tune.fx_explosion_sparks);
        add_score(w, n->kind == ENEMY_SEEDER ? tune.score_seeder : tune.score_hunter);
        emit(w, EVT_ENEMY_DOWN, (int)n->kind);
    }
}

static void update_shots(World *w, float dt)
{
    shoot_enemies(w, dt);
    ShotHit hits[SHOT_HITS_MAX];
    const int n = shots_step(w->shots, &w->land, &w->trees, dt, hits);
    for (int k = 0; k < n; k++) {
        const ShotHit *h = &hits[k];
        if (h->kind == SHOT_HIT_GROUND) {
            const int cleaned = blight_clean(&w->blight, h->at.x, h->at.z, tune.shot_clean_radius);
            if (cleaned > 0) {
                particles3_motes(&w->effects3, h->at, FX_SPORE, tune.fx_mote_size, SDL_min(cleaned, tune.fx_motes_max));
                emit(w, EVT_BLIGHT_CLEARED, cleaned);
                add_score(w, tune.score_blight_tile * cleaned);
            }
        } else if (h->tree >= 0 && w->trees.items[h->tree].blighted) {
            Tree *t = &w->trees.items[h->tree];
            t->active = false;
            particles3_explosion(&w->effects3, vec3_add(t->base, vec3(0.0f, tune.fx_explosion_size, 0.0f)), FX_FLAME, tune.fx_explosion_size * 0.6f, tune.fx_explosion_sparks / 2);
            blight_clean(&w->blight, t->base.x, t->base.z, 0);
            emit(w, EVT_TREE_BURNED, 0);
            add_score(w, tune.score_tree_burned);
        }
    }
}

/* One tick of the craft: flown while alive, and after a crash, the next
 * one on the pad (or game over on the last life). */
static void update_craft(World *w, const Input *in, float dt)
{
    if (!w->alive) {
        w->craft.prev_pos = w->craft.pos;
        w->craft.prev_attitude = w->craft.attitude;
        w->dead_time += dt;
        if (w->dead_time < tune.craft_respawn_time) return;
        if (w->lives <= 0) {
            set_phase(w, PHASE_GAME_OVER);
            emit(w, EVT_GAME_OVER, 0);
            return;
        }
        spawn_craft(w);
        return;
    }
    update_hold(w, in, dt);
    const FlightInput f = world_controls(w, in);
    /* The world's wind pushes a craft in the air (game/realms.h). */
    if (!w->craft.landed) {
        w->craft.vel.x += w->wind.x * dt;
        w->craft.vel.z += w->wind.y * dt;
    }
    const FlightOutcome outcome = flight_step(&w->craft, &w->land, &f, w->piloting, w->cheat_immortal, dt);
    exhaust(w);
    /* The trees are solid: the craft's underside inside one is a crash. */
    const Vec3 underside = vec3(w->craft.pos.x, w->craft.pos.y - tune.flight_clearance, w->craft.pos.z);
    if (outcome != FLIGHT_CRASHED && !w->cheat_immortal && trees_hit(&w->trees, underside) >= 0) {
        crash(w);
        return;
    }
    /* Resting on the blight is death: touching down on it, or it spreading under a landed craft. */
    if (outcome != FLIGHT_CRASHED && w->craft.landed && !w->craft.on_pad && !w->cheat_immortal
        && blight_at(&w->blight, w->craft.pos.x, w->craft.pos.z)) {
        crash(w);
        return;
    }
    switch (outcome) {
    case FLIGHT_CRASHED:  crash(w); break;
    case FLIGHT_LANDED: {
        const float tile = tune.land_tile_size;
        const int pad = land_pad_at(&w->land, (int)SDL_floorf(w->craft.pos.x / tile), (int)SDL_floorf(w->craft.pos.z / tile));
        emit(w, EVT_LANDED, pad < 0 ? 0 : pad == 0 ? 1 : 2);
        break;
    }
    case FLIGHT_FUEL_OUT: emit(w, EVT_FUEL_OUT, 0); break;
    case FLIGHT_TOOK_OFF:
    case FLIGHT_FLYING:   break;
    }
}

/* The camera's own swing (besides mouse-look): with a follow rate above 0
 * it also turns towards the way the craft travels over the ground, faster
 * the faster it goes. 0 (the default): only the player turns it. */
static void update_camera(World *w, float dt)
{
    if (tune.view_follow_rate <= 0.0f) return;
    const Vec3 v = w->craft.vel;
    const float speed = SDL_sqrtf(v.x * v.x + v.z * v.z);
    const float min_speed = SDL_max(1.0f, tune.view_follow_min_speed);
    if (!w->alive || speed < min_speed) return;
    const float eagerness = clampf((speed - min_speed) / min_speed, 0.0f, 1.0f);
    const float target = SDL_atan2f(v.x, v.z);   /* 0 = north, a quarter turn = east */
    w->cam_yaw += angle_delta(w->cam_yaw, target) * SDL_min(1.0f, tune.view_follow_rate * eagerness * dt);
}

/* The enemies' turn: hunters come in while the world allows more, then
 * everything moves; plantings, bolts and a hit on the craft follow. */
static void update_enemies(World *w, float dt)
{
    Enemies *e = &w->enemies;
    const RealmId realm = realm_of_sector(w->wave);
    if (w->wave >= tune.hunter_first_sector && enemies_alive(e, ENEMY_HUNTER) < tune.realm_hunters[realm]) {
        e->hunter_timer -= dt;
        if (e->hunter_timer <= 0.0f && w->alive) {
            e->hunter_timer = tune.hunter_spawn_time;
            if (enemies_spawn_hunter(e, &w->land, &w->rng, w->craft.pos)) emit(w, EVT_HUNTER_IN, 0);
        }
    }
    EnemyReport report;
    enemies_step(e, &w->land, &w->blight, &w->rng, w->craft.pos, w->alive, dt, &report);
    if (report.seeded > 0) {
        particles3_motes(&w->effects3, report.seeded_at, FX_SPORE, tune.fx_mote_size, 6);
        emit(w, EVT_BLIGHT_SEEDED, report.seeded);
    }
    if (report.fired > 0) emit(w, EVT_BOLT_FIRED, report.fired);
    if (report.craft_hit && w->alive && !w->cheat_immortal) crash(w);
}

/* The blight's turn: it spreads (faster in later waves and on harder
 * levels); the wave ends when it is gone, the game when it covers too much. */
static void update_blight(World *w, float dt)
{
    const float chance = tune.blight_spread_chance * tune.realm_blight_speed[realm_of_sector(w->wave)] * (1.0f + tune.blight_spread_gain * wave_pressure(w->wave, w->difficulty));
    const int trees = blight_update(&w->blight, &w->trees, &w->rng, chance, dt);
    if (trees > 0) emit(w, EVT_TREE_BLIGHTED, trees);
    if (w->blight.grid.count == 0 && trees_blighted(&w->trees) == 0 && enemies_alive(&w->enemies, ENEMY_SEEDER) == 0) {
        enemies_end_attack(&w->enemies);
        emit(w, EVT_WAVE_CLEARED, 0);
        add_score(w, tune.wave_clear_bonus * w->wave);
        set_phase(w, PHASE_WAVE_CLEAR);
    } else if (blight_share(&w->blight) >= tune.blight_lose_share) {
        set_phase(w, PHASE_GAME_OVER);
        emit(w, EVT_GAME_OVER, 1);   /* value 1: the land was lost (0: the last craft) */
    }
}

void world_update(World *w, const Input *in, float dt)
{
    events_clear(&w->events);
    w->cam_prev_yaw = w->cam_yaw;   /* (for drawing between ticks: the look and the camera's swing change it) */
    w->time       += dt;
    w->phase_time += dt;
    particles_update(&w->particles, dt);
    particles3_update(&w->effects3, dt, fx_ground, &w->land);

    switch (w->phase) {
    case PHASE_WAVE_INTRO:
        world_look(w, in, dt);
        update_craft(w, in, dt);
        fire(w, in, dt);
        update_shots(w, dt);
        update_camera(w, dt);
        if (w->phase_time >= world_intro_time(w)) set_phase(w, PHASE_PLAYING);
        break;
    case PHASE_PLAYING:
        world_look(w, in, dt);
        update_craft(w, in, dt);
        fire(w, in, dt);
        update_shots(w, dt);
        update_camera(w, dt);
        if (w->phase == PHASE_PLAYING) update_enemies(w, dt);
        if (w->phase == PHASE_PLAYING) update_blight(w, dt);
        break;
    case PHASE_WAVE_CLEAR:
        world_look(w, in, dt);
        update_craft(w, in, dt);
        fire(w, in, dt);
        update_shots(w, dt);
        update_camera(w, dt);
        if (w->phase_time >= tune.wave_clear_time) start_wave(w, w->wave + 1);
        break;
    case PHASE_GAME_OVER:
        /* FIRE plays again (after a moment, so a held FIRE can't skip the
         * screen): the same setup with the next seed. */
        if (w->phase_time >= tune.game_over_input_delay && input_pressed(in, ACTION_FIRE)) {
            GameSetup again = w->setup;
            int hi = w->hi_score;
            float shake = w->shake_strength;
            /* (The Daily run is the SAME run all day: its seed stays.) */
            if (w->mode != MODE_DAILY) again.seed = w->seed * 6364136223846793005ull + 1442695040888963407ull;
            world_start(w, &again);
            w->hi_score = hi;
            w->shake_strength = shake;
        }
        break;
    }
}

void world_view(const World *w, Vec3 craft, float yaw, View3 *view)
{
    const Vec3 back = vec3(-SDL_sinf(yaw) * tune.view_eye_back, tune.view_eye_height, -SDL_cosf(yaw) * tune.view_eye_back);
    Vec3 eye = vec3_add(craft, back);
    /* Never inside a hill: over high ground behind the craft the camera rises above it. */
    eye.y = SDL_max(eye.y, land_height_at(&w->land, eye.x, eye.z) + tune.view_eye_clearance);
    const float deg = SDL_PI_F / 180.0f;
    view3_init(view, eye, yaw, tune.view_pitch_degrees * deg, tune.view_fov_degrees * deg,
               vec2((float)GAME_WIDTH, (float)GAME_HEIGHT),
               vec2((float)GAME_WIDTH * 0.5f, (float)GAME_HEIGHT * tune.view_centre_y), tune.view_near);
}

bool world_hiscore_counts(const World *w)
{
    return !w->cheated && !w->demo && w->speed_percent >= 100;
}

void world_set_speed(World *w, int percent)
{
    w->speed_percent = SDL_min(w->speed_percent, percent);   /* once slowed, the run stays marked */
}

float world_music_intensity(const World *w)
{
    /* Calm between waves; rising with the share of the land the blight holds. */
    if (w->phase != PHASE_PLAYING) return 0.3f;
    return SDL_min(1.0f, 0.4f + blight_share(&w->blight) / SDL_max(0.01f, tune.blight_lose_share));
}

void world_apply_autofire(const World *w, Input *in)
{
    if (w->phase == PHASE_GAME_OVER) return;   /* there FIRE means "play again": never pressed for you */
    in->down[ACTION_FIRE] = true;
    in->pressed[ACTION_FIRE] = !in->was_down[ACTION_FIRE];
}

/* ---- Dev cheats ----------------------------------------------------------- */

void world_cheat_set_infinite_lives(World *w, bool on)
{
    w->cheat_infinite_lives = on;
    if (on) w->cheated = true;   /* switching it off again doesn't un-cheat the run */
}

void world_cheat_set_immortal(World *w, bool on)
{
    w->cheat_immortal = on;
    if (on) w->cheated = true;
}

void world_cheat_clear_wave(World *w)
{
    if (w->phase != PHASE_PLAYING) return;
    w->cheated = true;
    /* Every blighted tile cleaned, every blighted tree and every enemy gone: the next tick ends the wave. */
    blight_clean(&w->blight, 0.0f, 0.0f, LAND_CELLS);
    enemies_clear(&w->enemies);
    for (int n = 0; n < w->trees.count; n++) {
        if (w->trees.items[n].blighted) w->trees.items[n].active = false;
    }
}

void world_cheat_skip_wave(World *w)
{
    if (w->phase == PHASE_GAME_OVER) return;
    w->cheated = true;
    start_wave(w, w->wave + 1);
}
