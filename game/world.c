/* =============================================================================
 * game/world.c: the rules of the game (see world.h)
 *
 * The flight prototype's rules: the land is made from the seed at the
 * start; every tick the controls become a FlightInput and the flight model
 * moves the craft (game/flight.c). A crash costs a life; the next craft
 * waits on the home pad, and the last life lost ends the game. Every tick runs the same steps in the same order, so
 * a seed and the inputs always replay the same game.
 * The rules never play a sound or draw: they EMIT events (core/events.h);
 * the engine's listeners and world_draw.c do the rest.
 * ============================================================================= */

#include "game/world.h"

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
        .flawless = true, .perfect = true,
        .cheated = w->cheated || w->demo,
    };
    events_push(&w->events, &e);
}

static void set_phase(World *w, WorldPhase phase)
{
    w->phase = phase;
    w->phase_time = 0.0f;
}

static void start_wave(World *w, int wave)
{
    w->wave = wave;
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

    /* ENDLESS and DAILY make their land from the game's seed (the Daily
     * seed is the day's), CLASSIC always from the same one. */
    w->land_seed = (w->mode == MODE_CLASSIC) ? (Uint64)CLASSIC_LAND_SEED : s.seed;
    land_generate(&w->land, w->land_seed);
    trees_plant(&w->trees, &w->land, w->land_seed);
    w->piloting = (s.piloting >= 0 && s.piloting < PILOTING_COUNT) ? s.piloting : PILOTING_CLASSIC;
    spawn_craft(w);

    emit(w, EVT_GAME_STARTED, 0);
    start_wave(w, 1);
}

FlightInput world_controls(World *w, const Input *in)
{
    FlightInput f = { .attitude = { 0.0f, 0.0f }, .throttle = 0.0f };
    /* The device that moved last steers. The stick and the keys give a
     * lean towards where they push (up = north); the pointer's distance
     * from the middle of the screen gives the lean (up the screen = north). */
    const Vec2 stick = vec2(in->move_x, -in->move_y);
    if (vec2_length(stick) > 0.05f) w->use_mouse = false;
    else if (in->mouse_seen && in->mouse_moved) w->use_mouse = true;
    Vec2 screen;   /* the lean as seen on the screen: x right, y away from the camera */
    if (w->use_mouse && in->mouse_seen) {
        screen = vec2((in->mouse_x - (float)GAME_WIDTH * 0.5f) / tune.flight_mouse_range,
                      -(in->mouse_y - (float)GAME_HEIGHT * 0.5f) / tune.flight_mouse_range);
    } else {
        screen = vec2_scale(stick, tune.flight_stick_lean);
    }
    /* The screen's "away" is the camera's facing: turn the lean by the
     * camera's yaw to get it over the ground (x east, y north). */
    const float s = SDL_sinf(w->cam_yaw), c = SDL_cosf(w->cam_yaw);
    f.attitude = vec2(screen.x * c + screen.y * s, -screen.x * s + screen.y * c);
    /* Left button or JUMP (Space, pad A): full thrust. Middle button or
     * DASH (Shift, left shoulder): the gentle thrust, for hovering. */
    if (in->mouse_down[INPUT_MOUSE_LEFT] || input_down(in, ACTION_JUMP)) {
        f.throttle = 1.0f;
    } else if (in->mouse_down[INPUT_MOUSE_MIDDLE] || input_down(in, ACTION_DASH)) {
        f.throttle = tune.flight_half_thrust;
    }
    return f;
}

static void crash(World *w)
{
    w->alive = false;
    w->dead_time = 0.0f;
    w->craft.vel = vec3(0.0f, 0.0f, 0.0f);
    w->craft.throttle = 0.0f;
    if (!w->cheat_infinite_lives) w->lives--;
    emit(w, EVT_PLAYER_HIT, 0);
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
    const FlightInput f = world_controls(w, in);
    const FlightOutcome outcome = flight_step(&w->craft, &w->land, &f, w->piloting, w->cheat_immortal, dt);
    /* The trees are solid: the craft's underside inside one is a crash. */
    const Vec3 underside = vec3(w->craft.pos.x, w->craft.pos.y - tune.flight_clearance, w->craft.pos.z);
    if (outcome != FLIGHT_CRASHED && !w->cheat_immortal && trees_hit(&w->trees, underside) >= 0) {
        crash(w);
        return;
    }
    switch (outcome) {
    case FLIGHT_CRASHED:  crash(w); break;
    case FLIGHT_LANDED:   emit(w, EVT_LANDED, w->craft.on_pad ? 1 : 0); break;
    case FLIGHT_FUEL_OUT: emit(w, EVT_FUEL_OUT, 0); break;
    case FLIGHT_TOOK_OFF:
    case FLIGHT_FLYING:   break;
    }
}

/* The chase camera: it swings round to face the way the craft travels over
 * the ground, faster the faster the craft goes; nearly still, it stays as
 * it is. A follow rate of 0 keeps it facing north. */
static void update_camera(World *w, float dt)
{
    w->cam_prev_yaw = w->cam_yaw;
    if (tune.view_follow_rate <= 0.0f) {
        w->cam_yaw = w->cam_prev_yaw = 0.0f;
        return;
    }
    const Vec3 v = w->craft.vel;
    const float speed = SDL_sqrtf(v.x * v.x + v.z * v.z);
    const float min_speed = SDL_max(1.0f, tune.view_follow_min_speed);
    if (!w->alive || speed < min_speed) return;
    const float eagerness = clampf((speed - min_speed) / min_speed, 0.0f, 1.0f);
    const float target = SDL_atan2f(v.x, v.z);   /* 0 = north, a quarter turn = east */
    w->cam_yaw += angle_delta(w->cam_yaw, target) * SDL_min(1.0f, tune.view_follow_rate * eagerness * dt);
}

void world_update(World *w, const Input *in, float dt)
{
    events_clear(&w->events);
    w->time       += dt;
    w->phase_time += dt;
    particles_update(&w->particles, dt);

    switch (w->phase) {
    case PHASE_WAVE_INTRO:
        update_craft(w, in, dt);
        update_camera(w, dt);
        if (w->phase_time >= tune.wave_intro_time) set_phase(w, PHASE_PLAYING);
        break;
    case PHASE_PLAYING:
        update_craft(w, in, dt);
        update_camera(w, dt);
        break;
    case PHASE_WAVE_CLEAR:
        update_craft(w, in, dt);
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
    (void)w;   /* the camera depends on nothing else yet */
    const Vec3 back = vec3(-SDL_sinf(yaw) * tune.view_eye_back, tune.view_eye_height, -SDL_cosf(yaw) * tune.view_eye_back);
    const float deg = SDL_PI_F / 180.0f;
    view3_init(view, vec3_add(craft, back), yaw, tune.view_pitch_degrees * deg, tune.view_fov_degrees * deg,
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
    return w->phase == PHASE_PLAYING ? 0.5f : 0.3f;   /* nothing to fight yet: calm */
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
    emit(w, EVT_WAVE_CLEARED, 0);
    set_phase(w, PHASE_WAVE_CLEAR);
}

void world_cheat_skip_wave(World *w)
{
    if (w->phase == PHASE_GAME_OVER) return;
    w->cheated = true;
    start_wave(w, w->wave + 1);
}
