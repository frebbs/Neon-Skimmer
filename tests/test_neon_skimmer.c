/* =============================================================================
 * tests/test_neon_skimmer.c: the game's rules, run headless
 *
 * The World needs only an Input struct (filled in by hand) and a fixed dt,
 * so these tests play whole games in milliseconds: no window, no GPU.
 * 'static World' everywhere: a World is big (the particle pool, the event
 * queue), so it lives in the program's static memory, not on the stack.
 * ============================================================================= */

#include "test_common.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"
#include "game/demo_bot.h"
#include "states/state.h"   /* howto_*: the HOW TO PLAY pages */
#include "systems/achievements.h"
#include "systems/stats.h"
#include "core/paths.h"
#include "systems/save.h"   /* the game settings list: GAME_SETTING_* */

#include "game/land.h"
#include "game/realms.h"
#include "render3d/view3d.h"
#include "game/trees.h"

/* Runs the intro out, so the game is in PHASE_PLAYING. */
static void to_playing(World *w, Input *in)
{
    run_ticks(w, in, (int)(world_intro_time(w) * (float)GAME_TICK_RATE) + 2);
}

/* ---- game/land.h: the landscape ----------------------------------------- */

static void test_land(void)
{
    static Land a, b, c;   /* 64 KB each: static, not on the stack */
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
            const float h = a.height[j][i];
            in_range = in_range && h >= a.sea_level && h <= a.height_max;
            sea  += land_tile_is_sea(&a, i, j);
            high += h > a.sea_level + (a.height_max - a.sea_level) * 0.5f;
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
    const float pad = land_corner(&a, a.pad_i, a.pad_j);
    bool flat = pad >= a.sea_level + tune.land_pad_height;
    for (int d = -tune.land_pad_radius; d <= tune.land_pad_radius; d++) {
        flat = flat && land_corner(&a, a.pad_i + d, a.pad_j) == pad && land_corner(&a, a.pad_i, a.pad_j - d) == pad;
    }
    CHECK(flat);
}

/* ---- game/land.h: the pads ---------------------------------------------- */

static void test_pads(void)
{
    static Land land;
    land_generate(&land, 51, 0);
    CHECK(land.pad_count >= 2 && land.pad_count <= tune.land_outposts[0] + 1);
    CHECK(land.pads_i[0] == land.pad_i && land.pads_j[0] == land.pad_j);
    for (int p = 0; p < land.pad_count; p++) {
        /* Each pad is flat, above the sea, its own tiles report it, and it is far from the others. */
        const float h = land_corner(&land, land.pads_i[p], land.pads_j[p]);
        bool flat = h > land.sea_level;
        for (int d = -tune.land_pad_radius; d <= tune.land_pad_radius; d++) {
            flat = flat && land_corner(&land, land.pads_i[p] + d, land.pads_j[p] - d) == h;
        }
        CHECK(flat && land_pad_at(&land, land.pads_i[p], land.pads_j[p]) == p);
        for (int q = 0; q < p; q++) {
            const int d = SDL_max(SDL_abs(land_delta(land.pads_i[p], land.pads_i[q])), SDL_abs(land_delta(land.pads_j[p], land.pads_j[q])));
            CHECK(d >= tune.land_outpost_spacing);
        }
    }
    CHECK(land_pad_at(&land, land.pad_i + tune.land_pad_radius + 2, land.pad_j) < 0);
}

/* ---- game/trees.h: the forests -------------------------------------------- */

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
        const int di = (int)SDL_floorf(t->base.x / tile) - land.pad_i, dj = (int)SDL_floorf(t->base.z / tile) - land.pad_j;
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

/* ---- game/world.h: the game ---------------------------------------------- */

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
    CHECK(c->pos.x == (float)w.land.pad_i * tune.land_tile_size && c->pos.z == (float)w.land.pad_j * tune.land_tile_size);
    CHECK(c->pos.y == flight_rest_height(land_height_at(&w.land, c->pos.x, c->pos.z)));
    Input in;
    memset(&in, 0, sizeof in);
    to_playing(&w, &in);
    CHECK(w.phase == PHASE_PLAYING && c->landed && c->pos.x == (float)w.land.pad_i * tune.land_tile_size);   /* no input: it stays */
}

/* ---- game/flight.h: the flight model, on its own ------------------------ */

static const FlightInput NOTHING = { { 0.0f, 0.0f }, 0.0f };

/* Steps the craft 'ticks' times with the same input; the last outcome. */
static FlightOutcome fly(Craft *c, const Land *land, FlightInput in, Piloting p, int ticks)
{
    FlightOutcome o = FLIGHT_FLYING;
    for (int t = 0; t < ticks; t++) o = flight_step(c, land, &in, p, false, GAME_TICK_DT);
    return o;
}

/* A craft in the air above the pad, still, level and fuelled. */
static void in_the_air(Craft *c, const Land *land, float height)
{
    flight_place(c, land, (float)land->pad_i * tune.land_tile_size, (float)land->pad_j * tune.land_tile_size);
    c->landed = false;
    c->pos.y = c->prev_pos.y = c->pos.y + height;
}

static void test_flight_forces(void)
{
    static Land land;
    land_generate(&land, 31, 0);
    Craft c;

    /* The attitude: level is straight up; the furthest lean is the tuned tilt. */
    const Vec3 up = flight_axis(vec2(0.0f, 0.0f));
    CHECK(up.x == 0.0f && up.y == 1.0f && up.z == 0.0f);
    const Vec3 east = flight_axis(vec2(1.0f, 0.0f));
    CHECK(east.x > 0.0f && east.z == 0.0f && SDL_fabsf(flight_tilt_degrees(vec2(1.0f, 0.0f)) - tune.flight_max_tilt_degrees) < 0.01f);
    CHECK(SDL_fabsf(east.x * east.x + east.y * east.y - 1.0f) < 0.001f);

    /* Resting with no thrust: nothing moves. Full thrust: it takes off and climbs. */
    flight_place(&c, &land, (float)land.pad_i * tune.land_tile_size, (float)land.pad_j * tune.land_tile_size);
    const float rest = c.pos.y;
    CHECK(fly(&c, &land, NOTHING, PILOTING_CLASSIC, 30) == FLIGHT_FLYING && c.landed && c.pos.y == rest);
    const FlightInput full = { { 0.0f, 0.0f }, 1.0f };
    CHECK(flight_step(&c, &land, &full, PILOTING_CLASSIC, false, GAME_TICK_DT) == FLIGHT_TOOK_OFF && !c.landed);
    fly(&c, &land, full, PILOTING_CLASSIC, 30);
    CHECK(c.pos.y > rest && c.vel.y > 0.0f);

    /* No thrust: it falls, faster and faster (drag only trims it a little). */
    in_the_air(&c, &land, 2000.0f);
    fly(&c, &land, NOTHING, PILOTING_CLASSIC, GAME_TICK_RATE);
    CHECK(c.vel.y < -tune.flight_gravity * 0.8f && c.vel.y > -tune.flight_gravity * 1.01f);

    /* Thrust that just balances gravity holds the height. */
    in_the_air(&c, &land, 1500.0f);
    const float y0 = c.pos.y;
    const FlightInput hover = { { 0.0f, 0.0f }, tune.flight_gravity / tune.flight_thrust };
    fly(&c, &land, hover, PILOTING_CLASSIC, GAME_TICK_RATE * 2);
    CHECK(SDL_fabsf(c.pos.y - y0) < 1.0f && SDL_fabsf(c.vel.y) < 0.5f);

    /* Leaning north and thrusting gives speed northwards, not east. */
    in_the_air(&c, &land, 1500.0f);
    const FlightInput north = { { 0.0f, 1.0f }, 1.0f };
    fly(&c, &land, north, PILOTING_CLASSIC, GAME_TICK_RATE);
    CHECK(c.vel.z > 100.0f && SDL_fabsf(c.vel.x) < 0.01f);
    /* Momentum: with the engine off it carries on (and drag slows it a little). */
    const float vz = c.vel.z;
    fly(&c, &land, NOTHING, PILOTING_CLASSIC, GAME_TICK_RATE);
    CHECK(c.vel.z > vz * 0.5f && c.vel.z < vz);
    /* Assisted has more drag: the same push leaves it slower. */
    Craft a;
    in_the_air(&a, &land, 1500.0f);
    fly(&a, &land, north, PILOTING_ASSISTED, GAME_TICK_RATE);
    CHECK(a.vel.z < vz);

    /* The lean: at once in Classic, easing in with Assisted. */
    in_the_air(&c, &land, 1500.0f);
    in_the_air(&a, &land, 1500.0f);
    const FlightInput lean = { { 0.5f, 0.0f }, 0.0f };
    flight_step(&c, &land, &lean, PILOTING_CLASSIC, false, GAME_TICK_DT);
    flight_step(&a, &land, &lean, PILOTING_ASSISTED, false, GAME_TICK_DT);
    CHECK(c.attitude.x == 0.5f && a.attitude.x > 0.0f && a.attitude.x < 0.5f);
    fly(&a, &land, lean, PILOTING_ASSISTED, GAME_TICK_RATE * 2);
    CHECK(SDL_fabsf(a.attitude.x - 0.5f) < 0.01f);
}

static void test_flight_fuel(void)
{
    static Land land;
    land_generate(&land, 32, 0);
    Craft c;
    in_the_air(&c, &land, 2500.0f);
    const FlightInput full = { { 0.0f, 0.0f }, 1.0f };
    fly(&c, &land, full, PILOTING_CLASSIC, GAME_TICK_RATE);
    CHECK(SDL_fabsf(c.fuel - (tune.flight_fuel_max - tune.flight_fuel_burn)) < 0.01f);
    /* The last drop: FUEL_OUT once, then no thrust at all. */
    c.fuel = tune.flight_fuel_burn * GAME_TICK_DT * 0.5f;
    CHECK(flight_step(&c, &land, &full, PILOTING_CLASSIC, false, GAME_TICK_DT) == FLIGHT_FUEL_OUT && c.fuel == 0.0f);
    CHECK(flight_step(&c, &land, &full, PILOTING_CLASSIC, false, GAME_TICK_DT) == FLIGHT_FLYING && c.throttle == 0.0f);
    /* Resting on the pad refills the tank; resting elsewhere does not. */
    flight_place(&c, &land, (float)land.pad_i * tune.land_tile_size, (float)land.pad_j * tune.land_tile_size);
    c.on_pad = true;
    c.fuel = 0.0f;
    fly(&c, &land, NOTHING, PILOTING_CLASSIC, GAME_TICK_RATE);
    CHECK(SDL_fabsf(c.fuel - SDL_min(tune.flight_fuel_max, tune.flight_refuel_rate)) < 0.01f);
    c.on_pad = false;
    const float before = c.fuel;
    fly(&c, &land, NOTHING, PILOTING_CLASSIC, GAME_TICK_RATE);
    CHECK(c.fuel == before);
}

/* A craft just above the pad, coming down at 'sink' with a drift and lean. */
static FlightOutcome touch_down(const Land *land, float sink, float drift, Vec2 lean, Piloting p, Craft *c)
{
    in_the_air(c, land, 0.5f);
    c->vel = vec3(drift, -sink, 0.0f);
    c->attitude = lean;
    const FlightInput hold = { lean, tune.flight_gravity / tune.flight_thrust };   /* no extra fall in the tick */
    return flight_step(c, land, &hold, p, false, GAME_TICK_DT);
}

static void test_flight_landing(void)
{
    static Land land;
    land_generate(&land, 33, 0);
    Craft c;
    const Vec2 level = { 0.0f, 0.0f };
    const float sink_ok = tune.pilot_land_max_sink[PILOTING_CLASSIC] * 0.5f;
    CHECK(touch_down(&land, sink_ok, 0.0f, level, PILOTING_CLASSIC, &c) == FLIGHT_LANDED);
    CHECK(c.landed && c.on_pad && c.vel.y == 0.0f && c.pos.y == flight_rest_height(land_height_at(&land, c.pos.x, c.pos.z)));
    /* Too fast down, too fast across or too tilted: a crash in Classic... */
    const float sink_hard = (tune.pilot_land_max_sink[PILOTING_CLASSIC] + tune.pilot_land_max_sink[PILOTING_ASSISTED]) * 0.5f;
    CHECK(touch_down(&land, sink_hard, 0.0f, level, PILOTING_CLASSIC, &c) == FLIGHT_CRASHED);
    CHECK(touch_down(&land, sink_ok, tune.pilot_land_max_slide[PILOTING_CLASSIC] * 1.2f, level, PILOTING_CLASSIC, &c) == FLIGHT_CRASHED);
    const Vec2 tilted = { (tune.pilot_land_max_tilt[PILOTING_CLASSIC] + 3.0f) / tune.flight_max_tilt_degrees, 0.0f };
    CHECK(touch_down(&land, sink_ok, 0.0f, tilted, PILOTING_CLASSIC, &c) == FLIGHT_CRASHED);
    /* ...but within Assisted's wider limits, a landing. */
    CHECK(touch_down(&land, sink_hard, 0.0f, level, PILOTING_ASSISTED, &c) == FLIGHT_LANDED);
    CHECK(touch_down(&land, sink_ok, 0.0f, tilted, PILOTING_ASSISTED, &c) == FLIGHT_LANDED);
    /* The immortal cheat turns a crash into a hard landing. */
    in_the_air(&c, &land, 0.5f);
    c.vel = vec3(0.0f, -sink_hard * 3.0f, 0.0f);
    CHECK(flight_step(&c, &land, &NOTHING, PILOTING_CLASSIC, true, GAME_TICK_DT) == FLIGHT_LANDED);

    /* The sea is never a landing, however gentle. */
    int si = -1, sj = -1;
    for (int j = 0; j < LAND_CELLS && si < 0; j++) {
        for (int i = 0; i < LAND_CELLS && si < 0; i++) {
            if (land_tile_is_sea(&land, i, j)) { si = i; sj = j; }
        }
    }
    CHECK(si >= 0);
    if (si >= 0) {
        const float tile = tune.land_tile_size;
        flight_place(&c, &land, ((float)si + 0.5f) * tile, ((float)sj + 0.5f) * tile);
        c.landed = false;
        c.pos.y += 0.5f;
        c.vel = vec3(0.0f, -sink_ok, 0.0f);
        CHECK(flight_step(&c, &land, &NOTHING, PILOTING_ASSISTED, false, GAME_TICK_DT) == FLIGHT_CRASHED);
    }
}

/* The world has no edge: off the east side, back on the west, with no jump
 * between two ticks (prev_pos moves with it). */
static void test_flight_wrap(void)
{
    static Land land;
    land_generate(&land, 34, 0);
    Craft c;
    in_the_air(&c, &land, 2500.0f);
    const float size = land_world_size();
    c.pos.x = c.prev_pos.x = size - 1.0f;
    c.vel = vec3(300.0f, 0.0f, -300.0f);
    c.pos.z = c.prev_pos.z = 1.0f;
    fly(&c, &land, NOTHING, PILOTING_CLASSIC, 2);
    CHECK(c.pos.x >= 0.0f && c.pos.x < size * 0.01f && c.pos.z > size * 0.99f && c.pos.z < size);
    CHECK(SDL_fabsf(c.pos.x - c.prev_pos.x) < 300.0f * GAME_TICK_DT + 0.01f);
}

/* ---- game/world.h: controls, crashes and lives ------------------------- */

static void test_controls(void)
{
    static World w;
    start_game(&w, 4, DIFFICULTY_NORMAL);
    w.hold_on = false;   /* the keys work the engine directly */
    Input in;
    memset(&in, 0, sizeof in);
    /* W (move up): lean ahead, the way the camera faces (north at the start). */
    in.move_y = -1.0f;
    FlightInput f = world_controls(&w, &in);
    CHECK(SDL_fabsf(f.attitude.y - tune.flight_stick_lean) < 0.001f && SDL_fabsf(f.attitude.x) < 0.001f);
    /* Facing east, W leans east and D leans south. */
    w.cam_yaw = SDL_PI_F * 0.5f;
    f = world_controls(&w, &in);
    CHECK(SDL_fabsf(f.attitude.x - tune.flight_stick_lean) < 0.001f && SDL_fabsf(f.attitude.y) < 0.001f);
    in.move_y = 0.0f;
    in.move_x = 1.0f;
    f = world_controls(&w, &in);
    CHECK(SDL_fabsf(f.attitude.y + tune.flight_stick_lean) < 0.001f && SDL_fabsf(f.attitude.x) < 0.001f);
    /* Hold off: CLIMB (Space) full thrust, DESCEND (Shift) gentle. */
    memset(&in, 0, sizeof in);
    in.down[ACTION_CLIMB] = true;
    CHECK(world_controls(&w, &in).throttle == 1.0f);
    in.down[ACTION_CLIMB] = false;
    in.down[ACTION_DESCEND] = true;
    CHECK(world_controls(&w, &in).throttle == tune.flight_half_thrust);
    /* Mouse-look: sideways motion turns, up and down motion tips the aim, within its limits. */
    memset(&in, 0, sizeof in);
    w.cam_yaw = 0.0f;
    const float pitch = w.aim_pitch;
    in.mouse_dx = 100.0f;
    in.mouse_dy = -50.0f;
    world_look(&w, &in, GAME_TICK_DT);
    CHECK(SDL_fabsf(w.cam_yaw - 100.0f * tune.look_mouse_turn) < 0.0001f);
    CHECK(SDL_fabsf(w.aim_pitch - (pitch - 50.0f * tune.look_mouse_aim)) < 0.0001f);
    in.mouse_dy = 100000.0f;
    world_look(&w, &in, GAME_TICK_DT);
    CHECK(SDL_fabsf(w.aim_pitch - tune.aim_max_degrees * SDL_PI_F / 180.0f) < 0.0001f);
    /* The LOOK_X axis (the arrows, the right stick) turns too, at its own rate. */
    memset(&in, 0, sizeof in);
    const float yaw = w.cam_yaw;
    in.axis[AXIS_LOOK_X] = 1.0f;
    world_look(&w, &in, 1.0f);
    CHECK(SDL_fabsf(w.cam_yaw - (yaw + tune.look_stick_turn)) < 0.0001f);
}

/* The camera turns only when the player turns it (the follow rate is 0),
 * and it sits behind the craft, whichever way it faces. */
static void test_camera(void)
{
    static World w;
    start_game(&w, 6, DIFFICULTY_NORMAL);
    CHECK(w.cam_yaw == 0.0f);
    w.craft.landed = false;
    Input in;
    memset(&in, 0, sizeof in);
    for (int t = 0; t < GAME_TICK_RATE * 2; t++) {
        w.craft.vel = vec3(600.0f, 0.0f, 0.0f);
        w.craft.pos.y = w.craft.prev_pos.y = 3000.0f;
        run_ticks(&w, &in, 1);
    }
    CHECK(w.cam_yaw == 0.0f || tune.view_follow_rate > 0.0f);
    View3 v;
    world_view(&w, w.craft.pos, SDL_PI_F * 0.5f, &v);
    CHECK(v.eye.x < w.craft.pos.x && SDL_fabsf(v.eye.z - w.craft.pos.z) < 0.01f && v.eye.y > w.craft.pos.y);
}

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
            ok = ok && SDL_max(SDL_abs(land_delta(w.land.pad_i, i)), SDL_abs(land_delta(w.land.pad_j, j))) >= tune.blight_source_distance;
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

/* Holds the given actions down for 'ticks' ticks (no pointer, no stick). */
static void hold_keys(World *w, Input *in, bool up, bool down, int ticks)
{
    for (int k = 0; k < ticks; k++) {
        for (int a = 0; a < ACTION_COUNT; a++) in->was_down[a] = in->down[a];
        in->down[ACTION_CLIMB] = up;
        in->down[ACTION_DESCEND] = down;
        for (int a = 0; a < ACTION_COUNT; a++) in->pressed[a] = in->down[a] && !in->was_down[a];
        world_update(w, in, GAME_TICK_DT);
    }
}

/* The height hold: on by default, climbs and sinks with the thrust keys,
 * follows the land, lands by itself at 0, and is switched by USE. */
static void test_hold(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 31, DIFFICULTY_NORMAL);
    CHECK(w.hold_on == (tune.hold_default != 0) && w.hold_height == 0.0f);
    w.hold_on = true;
    /* Resting at height 0: it stays. Thrust raises the held height and the craft climbs to it. */
    hold_keys(&w, &in, false, false, GAME_TICK_RATE);
    CHECK(w.craft.landed);
    hold_keys(&w, &in, true, false, GAME_TICK_RATE);
    CHECK(SDL_fabsf(w.hold_height - tune.hold_change_rate) < 5.0f && !w.craft.landed);
    hold_keys(&w, &in, false, false, GAME_TICK_RATE * 4);
    const float above = w.craft.pos.y - flight_rest_height(land_height_at(&w.land, w.craft.pos.x, w.craft.pos.z));
    CHECK(SDL_fabsf(above - w.hold_height) < 15.0f && SDL_fabsf(w.craft.vel.y) < 10.0f);
    /* Flying over the land with the stick held: no crash, still at about its height. */
    for (int k = 0; k < GAME_TICK_RATE * 20; k++) {
        fake_input(&in, false, 0.6f);
        in.move_y = -0.6f;
        world_update(&w, &in, GAME_TICK_DT);
    }
    CHECK(w.alive && !w.craft.landed);
    /* Let go, and lower the hold to 0: it comes down slowly and lands (here, or on whatever is below). */
    memset(&in, 0, sizeof in);
    hold_keys(&w, &in, false, false, GAME_TICK_RATE * 6);   /* drift dies away */
    hold_keys(&w, &in, false, true, GAME_TICK_RATE * 3);
    CHECK(w.hold_height == 0.0f);
    bool landed = false;
    for (int k = 0; k < GAME_TICK_RATE * 20 && !landed && w.alive; k++) {
        hold_keys(&w, &in, false, false, 1);
        landed = w.craft.landed;
    }
    CHECK(landed || !w.alive);   /* a gentle landing (or the blight below: never a hard one) */
    CHECK(w.craft.vel.y == 0.0f);

    /* USE switches it off (held, it does not switch back), and on again at the height the craft is at. */
    start_game(&w, 33, DIFFICULTY_NORMAL);
    w.hold_on = true;
    memset(&in, 0, sizeof in);
    in.down[ACTION_HOLD] = true;
    in.pressed[ACTION_HOLD] = true;
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(!w.hold_on);
    in.was_down[ACTION_HOLD] = true;
    in.pressed[ACTION_HOLD] = false;
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(!w.hold_on);
    w.craft.landed = false;
    w.craft.pos.y = w.craft.prev_pos.y = w.craft.pos.y + 200.0f;
    in.down[ACTION_HOLD] = in.pressed[ACTION_HOLD] = true;
    in.was_down[ACTION_HOLD] = false;
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(w.hold_on && SDL_fabsf(w.hold_height - 200.0f) < 5.0f);
}

/* The guns point below the nose: a level craft's shots land on the ground
 * ahead, where world_aim says. */
static void test_aim(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 32, DIFFICULTY_NORMAL);
    to_playing(&w, &in);
    const float p = tune.shot_pitch_degrees * SDL_PI_F / 180.0f;
    CHECK(SDL_fabsf(w.aim_pitch - p) < 0.0001f);
    const Vec3 gun = world_gun_direction(0.0f, p);
    CHECK(SDL_fabsf(gun.y + SDL_sinf(p)) < 0.001f && SDL_fabsf(gun.z - SDL_cosf(p)) < 0.001f && SDL_fabsf(gun.x) < 0.001f);
    const Vec3 east = world_gun_direction(SDL_PI_F * 0.5f, p);
    CHECK(east.x > 0.5f && SDL_fabsf(east.z) < 0.001f);
    /* Hovering level 300 over the pad: the aim is ahead (north), on the ground. */
    w.craft.landed = false;
    w.craft.pos.y += 300.0f;
    w.craft.vel = vec3(0.0f, 0.0f, 0.0f);
    Vec3 impact;
    CHECK(world_aim(&w, &impact));
    CHECK(impact.z > w.craft.pos.z && SDL_fabsf(impact.x - w.craft.pos.x) < 1.0f);
    CHECK(SDL_fabsf(impact.y - land_height_at(&w.land, impact.x, impact.z)) < 0.01f);
    /* A shot fired now lands where it said (within a tick's travel). */
    for (int i = 0; i < SHOT_MAX; i++) w.shots[i].active = false;
    const Vec3 g2 = world_gun_direction(w.cam_yaw, w.aim_pitch);
    shots_fire(w.shots, vec3_add(w.craft.pos, vec3_scale(g2, tune.shot_muzzle)), vec3_add(w.craft.vel, vec3_scale(g2, tune.shot_speed)));
    ShotHit hits[SHOT_HITS_MAX];
    int n = 0;
    for (int k = 0; k < GAME_TICK_RATE * 4 && n == 0; k++) n = shots_step(w.shots, &w.land, &w.trees, GAME_TICK_DT, hits);
    CHECK(n == 1);
    if (n == 1) CHECK(vec3_length(vec3_sub(hits[0].at, impact)) < tune.shot_speed * GAME_TICK_DT * 2.0f || hits[0].kind == SHOT_HIT_TREE);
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
    const int bx = land_wrap(w.land.pad_i + 30), bz = w.land.pad_j;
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

/* CLASSIC always makes the same land; ENDLESS and DAILY follow the seed. */
static void test_modes(void)
{
    static World a, b;
    for (int mode = MODE_CLASSIC; mode < MODE_COUNT; mode++) {
        GameSetup sa = { .mode = (GameMode)mode, .difficulty = DIFFICULTY_NORMAL, .seed = 1 };
        GameSetup sb = sa;
        sb.seed = 2;
        world_start(&a, &sa);
        world_start(&b, &sb);
        CHECK((SDL_memcmp(&a.land, &b.land, sizeof a.land) == 0) == (mode == MODE_CLASSIC));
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

/* The camera sits behind and above the craft, and the craft is on the screen. */
static void test_view(void)
{
    static World w;
    start_game(&w, 8, DIFFICULTY_NORMAL);
    View3 v;
    world_view(&w, w.craft.pos, 0.0f, &v);
    CHECK(v.eye.z < w.craft.pos.z && v.eye.y > w.craft.pos.y);
    Vec2 s;
    CHECK(view3_project(&v, w.craft.pos, &s, NULL));
    CHECK(s.x > 0.0f && s.x < (float)GAME_WIDTH && s.y > 0.0f && s.y < (float)GAME_HEIGHT);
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
 * losing more than one craft, and cleans some blight in each. */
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
        CHECK(lives - w.lives <= 1);
        CHECK(cleaned + downed > 0);
    }
}

/* The vector font only has A-Z 0-9 - + . : ! < > / % and space: every word
 * the game puts on the kit's screens must stay inside it. */
static bool drawable(const char *s)
{
    for (; s != NULL && *s != '\0'; s++) {
        if (SDL_strchr("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-+.:!<>/% ", *s) == NULL) return false;
    }
    return true;
}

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

/* The enemies (game/enemies.h): seeders plant blight, hunters fire bolts
 * that destroy a craft that stays put, and one shot brings either down. */
static void test_enemies(void)
{
    static Land land;
    static Blight blight;
    land_generate(&land, 61, 0);
    blight_init(&blight, &land);
    Rng rng;
    rng_seed(&rng, 5, 1);
    static Enemies e;
    enemies_clear(&e);
    CHECK(enemies_spawn_seeders(&e, &land, &rng, 3) == 3 && enemies_alive(&e, ENEMY_SEEDER) == 3);
    /* The seeders plant new blight now and then. */
    EnemyReport report;
    int seeded = 0;
    for (int t = 0; t < (int)(tune.seeder_seed_time * 3.0f * (float)GAME_TICK_RATE); t++) {
        enemies_step(&e, &land, &blight, &rng, vec3(0.0f, 5000.0f, 0.0f), false, GAME_TICK_DT, &report);
        seeded += report.seeded;
    }
    CHECK(seeded > 0 && blight.grid.count == seeded);
    /* Each stays over the ground, inside the world. */
    for (int i = 0; i < ENEMY_MAX; i++) {
        const Enemy *n = &e.items[i];
        if (!n->active) continue;
        CHECK(n->pos.x >= 0.0f && n->pos.x < land_world_size() && n->pos.z >= 0.0f && n->pos.z < land_world_size());
        CHECK(n->pos.y > land_height_at(&land, n->pos.x, n->pos.z));
    }
    /* A shot passing a seeder brings it down; one far off does not. */
    const Vec3 s = e.items[0].pos;
    CHECK(enemies_hit_by(&e, vec3(s.x - 50.0f, s.y + 10.0f, s.z), vec3(s.x + 50.0f, s.y + 10.0f, s.z)) == 0);
    CHECK(enemies_hit_by(&e, vec3(s.x - 50.0f, s.y + 2000.0f, s.z), vec3(s.x + 50.0f, s.y + 2000.0f, s.z)) != 0);
    /* A hunter comes in, closes, and its bolts reach a craft that stays put. */
    enemies_clear(&e);
    const float mid = land_world_size() * 0.5f;
    const Vec3 craft = vec3(mid, land_height_at(&land, mid, mid) + 600.0f, mid);
    CHECK(enemies_spawn_hunter(&e, &land, &rng, craft) && enemies_alive(&e, ENEMY_HUNTER) == 1);
    bool hit = false;
    int fired = 0;
    for (int t = 0; t < GAME_TICK_RATE * 30 && !hit; t++) {
        enemies_step(&e, &land, &blight, &rng, craft, true, GAME_TICK_DT, &report);
        fired += report.fired;
        hit = report.craft_hit;
    }
    CHECK(fired > 0 && hit);
    /* The sector's end takes the hunters and bolts away. */
    enemies_end_attack(&e);
    CHECK(enemies_alive(&e, ENEMY_HUNTER) == 0);
    /* In a game: a shot at a seeder scores and says so. */
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 31, DIFFICULTY_NORMAL);
    to_playing(&w, &in);
    CHECK(enemies_alive(&w.enemies, ENEMY_SEEDER) == world_seeders(1));
    const Enemy *n = &w.enemies.items[0];
    shots_fire(w.shots, vec3_add(n->pos, vec3(-30.0f, 0.0f, 0.0f)), vec3(600.0f, 0.0f, 0.0f));
    const int score = w.score;
    run_ticks(&w, &in, 1);
    CHECK(saw_event(&w, EVT_ENEMY_DOWN, ENEMY_SEEDER) && w.score > score);
    CHECK(enemies_alive(&w.enemies, ENEMY_SEEDER) == world_seeders(1) - 1);
}

/* The target lock (game/lock.h): a solved shot meets a moving target; the
 * lock takes its time; the turn is limited; the setting turns it off. */
static void test_lock(void)
{
    /* A shot along the solution, falling as shots do, passes the target where it has moved to. */
    const Vec3 from = vec3(1000.0f, 800.0f, 1000.0f), carry = vec3(120.0f, 0.0f, 0.0f);
    const Vec3 target = vec3(1500.0f, 700.0f, 1900.0f), tv = vec3(-150.0f, 0.0f, 60.0f);
    Vec3 dir;
    CHECK(lock_solution(from, carry, target, tv, &dir));
    Vec3 p = from, v = vec3_add(carry, vec3_scale(dir, tune.shot_speed)), q = target;
    float closest = 1.0e9f;
    for (int t = 0; t < (int)(tune.shot_life * (float)GAME_TICK_RATE); t++) {
        v.y -= tune.shot_gravity * GAME_TICK_DT;
        p = vec3_add(p, vec3_scale(v, GAME_TICK_DT));
        q = vec3_add(q, vec3_scale(tv, GAME_TICK_DT));
        closest = SDL_min(closest, vec3_length(vec3_sub(p, q)));
    }
    CHECK(closest < tune.hunter_hit_radius * 0.5f);
    CHECK(!lock_solution(from, carry, vec3(1000.0f + tune.shot_speed * tune.shot_life * 2.0f, 800.0f, 1000.0f), tv, &dir));   /* out of reach */
    /* The lock: a hunter straight ahead becomes the target, locks after the time, and the shot turns onto it. */
    static Enemies e;
    enemies_clear(&e);
    enemies_spawn(&e, ENEMY_HUNTER, vec3(1000.0f, 800.0f, 2000.0f), 0.0f);
    Lock lock = { .target = -1 };
    const Vec3 gun = vec3_normalise(vec3(0.05f, 0.0f, 1.0f), vec3(0.0f, 0.0f, 1.0f));
    const float cone = 10.0f * SDL_PI_F / 180.0f, need = 0.5f;
    lock_update(&lock, &e, from, vec3(0.0f, 0.0f, 0.0f), gun, cone, need, GAME_TICK_DT);
    CHECK(lock.target == 0 && !lock.locked && lock.solved);
    CHECK(vec3_dot(lock_fire_direction(&lock, gun, 1.0f), gun) > 0.9999f);   /* not locked yet: the guns' own way */
    for (int t = 0; t < GAME_TICK_RATE; t++) lock_update(&lock, &e, from, vec3(0.0f, 0.0f, 0.0f), gun, cone, need, GAME_TICK_DT);
    CHECK(lock.locked);
    CHECK(vec3_dot(lock_fire_direction(&lock, gun, 0.3f), lock.aim) > 0.9999f);   /* locked: onto the target */
    CHECK(vec3_dot(lock_fire_direction(&lock, gun, 0.0f), gun) > 0.9999f);        /* no turn allowed (Insane) */
    /* Pointing away: no target, and the lock starts again. */
    lock_update(&lock, &e, from, vec3(0.0f, 0.0f, 0.0f), vec3(0.0f, 0.0f, -1.0f), cone, need, GAME_TICK_DT);
    CHECK(lock.target < 0 && !lock.locked);
    /* The setting: TARGET LOCK off leaves no target in a game. */
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 31, DIFFICULTY_NORMAL);
    int v2[GAME_SETTING_COUNT] = { 0 };
    v2[GAME_SETTING_MOUSE_SPEED] = save_game_setting_default(GAME_SETTING_MOUSE_SPEED);
    v2[GAME_SETTING_LOCK] = LOCK_OFF;
    skimmer_apply_settings(&w, v2);
    to_playing(&w, &in);
    for (int t = 0; t < GAME_TICK_RATE; t++) {
        w.cam_yaw = SDL_atan2f(w.enemies.items[0].pos.x - w.craft.pos.x, w.enemies.items[0].pos.z - w.craft.pos.z);
        run_ticks(&w, &in, 1);
    }
    CHECK(w.lock_mode == LOCK_OFF && w.lock.target < 0);
}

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
        CHECK(lands[r].realm == r && lands[r].height_max == tune.land_height_max[r]);
        CHECK(SDL_fabsf(lands[r].sea_level - tune.land_sea_level[r] * tune.land_height_max[r]) < 0.01f);
        CHECK(lands[r].pad_count >= 1 && lands[r].pad_count <= tune.land_outposts[r] + 1);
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
    const float first = w.land.height[10][10];
    for (int k = 1; k < n; k++) world_cheat_skip_wave(&w);
    CHECK(w.wave == n && w.land.realm == REALM_VERDANT && w.land.height[10][10] != first);
    world_cheat_skip_wave(&w);
    CHECK(w.wave == n + 1 && w.land.realm == REALM_DUNES && w.alive && w.craft.on_pad);
    CHECK(vec2_length(w.wind) > 0.0f);
    /* The same game seed makes the same sector. */
    static World again;
    world_start(&again, &s);
    for (int k = 0; k < n; k++) world_cheat_skip_wave(&again);
    CHECK(SDL_memcmp(again.land.height, w.land.height, sizeof w.land.height) == 0);
}

/* The left trigger: thrust as far as it is pulled (engine 0.11's input_amount). */
static void test_analog_thrust(void)
{
    World w;
    GameSetup s = { .mode = MODE_ENDLESS, .seed = 5 };
    world_start(&w, &s);
    w.hold_on = false;   /* the pilot works the engine, not the height hold */
    Input in;
    SDL_memset(&in, 0, sizeof in);
    CHECK(world_controls(&w, &in).throttle == 0.0f);
    in.amount[ACTION_CLIMB] = 0.3f;   /* pulled a little: not "down", still some thrust */
    CHECK(SDL_fabsf(world_controls(&w, &in).throttle - 0.3f) < 0.001f);
    in.down[ACTION_DESCEND] = true;   /* the gentle thrust, if more */
    CHECK(SDL_fabsf(world_controls(&w, &in).throttle - SDL_max(0.3f, tune.flight_half_thrust)) < 0.001f);
    in.amount[ACTION_CLIMB] = 0.0f;
    in.down[ACTION_CLIMB] = true;     /* a key: full */
    CHECK(world_controls(&w, &in).throttle == 1.0f);
}

/* The game's own settings (game/settings.def): piloting, mouse speed, invert. */
static void test_settings(void)
{
    World w;
    GameSetup s = { .mode = MODE_ENDLESS, .seed = 5 };
    world_start(&w, &s);
    CHECK(w.piloting == PILOTING_CLASSIC && w.look_speed == 1.0f && !w.look_invert);
    int v[GAME_SETTING_COUNT] = { 0 };
    v[GAME_SETTING_PILOTING]     = 1;
    v[GAME_SETTING_MOUSE_SPEED]  = save_game_setting_default(GAME_SETTING_MOUSE_SPEED);
    v[GAME_SETTING_MOUSE_INVERT] = 1;
    skimmer_apply_settings(&w, v);
    CHECK(w.piloting == PILOTING_ASSISTED && w.setup.piloting == PILOTING_ASSISTED);   /* kept for "play again" */
    CHECK(SDL_fabsf(w.look_speed - 1.0f) < 0.001f);   /* the default step is as tuned */
    CHECK(w.look_invert);
    /* Inverted: the mouse moved up aims nearer (steeper). */
    Input in;
    SDL_memset(&in, 0, sizeof in);
    const float before = w.aim_pitch;
    in.mouse_dy = -10.0f;
    world_look(&w, &in, GAME_TICK_DT);
    CHECK(w.aim_pitch > before);
    /* The fastest step turns faster than the slowest. */
    v[GAME_SETTING_MOUSE_SPEED] = 0;
    skimmer_apply_settings(&w, v);
    const float slow = w.look_speed;
    v[GAME_SETTING_MOUSE_SPEED] = save_game_setting_count(GAME_SETTING_MOUSE_SPEED) - 1;
    skimmer_apply_settings(&w, v);
    CHECK(w.look_speed > slow && slow > 0.0f);
    /* The demo keeps Classic whatever the player chose. */
    GameSetup d = { .mode = MODE_ENDLESS, .seed = 5, .demo = true };
    world_start(&w, &d);
    v[GAME_SETTING_PILOTING] = 1;
    skimmer_apply_settings(&w, v);
    CHECK(w.piloting == PILOTING_CLASSIC);
    /* A fresh game with the setup kept: Assisted again. */
    s.piloting = PILOTING_ASSISTED;
    world_start(&w, &s);
    CHECK(w.piloting == PILOTING_ASSISTED);
}

int main(void)
{
    printf("test_neon_skimmer\n");
    test_land();
    test_pads();
    test_trees();
    test_start();
    test_flight_forces();
    test_flight_fuel();
    test_flight_landing();
    test_flight_wrap();
    test_controls();
    test_camera();
    test_hold();
    test_aim();
    test_settings();
    test_realms();
    test_enemies();
    test_lock();
    test_analog_thrust();
    test_blight();
    test_shots();
    test_waves();
    test_crash_and_lives();
    test_modes();
    test_deterministic();
    test_view();
    test_waves_and_cheats();
    test_ship_unlocks();
    test_bot_session();
    test_bot_worlds();
    test_words();
    return test_finish();
}
