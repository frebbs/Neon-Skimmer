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

#include "game/land.h"
#include "game/render3d/mesh3d.h"
#include "game/render3d/painter3d.h"
#include "game/render3d/view3d.h"
#include "game/trees.h"

/* Runs the intro out, so the game is in PHASE_PLAYING. */
static void to_playing(World *w, Input *in)
{
    run_ticks(w, in, (int)(tune.wave_intro_time * (float)GAME_TICK_RATE) + 2);
}

/* ---- render3d: the engine candidates ------------------------------------ */

static const Vec2 SCREEN = { 1920.0f, 1080.0f };
static const Vec2 MIDDLE = { 960.0f, 540.0f };

static void test_projection(void)
{
    View3 v;
    const Vec2 mid = MIDDLE;
    view3_init(&v, vec3(0.0f, 0.0f, 0.0f), 0.0f, 0.0f, SDL_PI_F * 0.5f, SCREEN, mid, 1.0f);   /* north, level, 90 degrees across */
    Vec2 s;
    float depth = 0.0f;
    /* Straight ahead: the middle of the screen, at its distance. */
    CHECK(view3_project(&v, vec3(0.0f, 0.0f, 100.0f), &s, &depth) && s.x == mid.x && s.y == mid.y && depth == 100.0f);
    /* 90 degrees across: a point 45 degrees to the right lands on the screen's right edge. */
    CHECK(view3_project(&v, vec3(100.0f, 0.0f, 100.0f), &s, NULL) && SDL_fabsf(s.x - 1920.0f) < 0.01f);
    /* Up in the world is up the screen (smaller y); twice as far is half as far from the middle. */
    CHECK(view3_project(&v, vec3(0.0f, 50.0f, 100.0f), &s, NULL) && s.y < mid.y);
    Vec2 far;
    CHECK(view3_project(&v, vec3(0.0f, 50.0f, 200.0f), &far, NULL) && SDL_fabsf((mid.y - far.y) * 2.0f - (mid.y - s.y)) < 0.01f);
    /* Behind the camera, or nearer than the near plane: not drawn. */
    CHECK(!view3_project(&v, vec3(0.0f, 0.0f, -10.0f), &s, NULL) && !view3_project(&v, vec3(0.0f, 0.0f, 0.5f), &s, NULL));
    /* Pitched down: a point below and ahead comes up towards the middle. */
    view3_init(&v, vec3(0.0f, 0.0f, 0.0f), 0.0f, SDL_PI_F / 4.0f, SDL_PI_F * 0.5f, SCREEN, mid, 1.0f);
    CHECK(view3_project(&v, vec3(0.0f, -100.0f, 100.0f), &s, NULL) && SDL_fabsf(s.y - mid.y) < 0.01f);
    /* Turned a quarter to face east: east is ahead, north is to the LEFT. */
    view3_init(&v, vec3(0.0f, 0.0f, 0.0f), SDL_PI_F * 0.5f, 0.0f, SDL_PI_F * 0.5f, SCREEN, mid, 1.0f);
    CHECK(view3_project(&v, vec3(100.0f, 0.0f, 0.0f), &s, &depth) && SDL_fabsf(s.x - mid.x) < 0.01f && SDL_fabsf(depth - 100.0f) < 0.01f);
    CHECK(view3_project(&v, vec3(100.0f, 0.0f, 50.0f), &s, NULL) && s.x < mid.x);
    CHECK(view3_depth(&v, vec3(0.0f, 0.0f, 100.0f)) < 0.01f);   /* due north is beside it, not ahead */
    const Vec3 f = view3_forward_flat(&v), r = view3_right(&v);
    CHECK(SDL_fabsf(f.x - 1.0f) < 0.001f && SDL_fabsf(r.z + 1.0f) < 0.001f);   /* facing east, its right is south */
    /* The cheap visibility test: in front and inside the view, yes; behind, beyond the reach or far off to a side, no. */
    CHECK(view3_sphere_visible(&v, vec3(500.0f, 0.0f, 0.0f), 10.0f, 1000.0f));
    CHECK(!view3_sphere_visible(&v, vec3(-500.0f, 0.0f, 0.0f), 10.0f, 1000.0f));
    CHECK(!view3_sphere_visible(&v, vec3(2000.0f, 0.0f, 0.0f), 10.0f, 1000.0f));
    CHECK(!view3_sphere_visible(&v, vec3(100.0f, 0.0f, 900.0f), 10.0f, 1000.0f));
    CHECK(view3_sphere_visible(&v, vec3(100.0f, 0.0f, 120.0f), 30.0f, 1000.0f));   /* reaching in from just off the edge */
    /* angle_delta takes the short way round. */
    CHECK(SDL_fabsf(angle_delta(3.0f, -3.0f) - (2.0f * SDL_PI_F - 6.0f)) < 0.001f);
}

static void test_painter(void)
{
    static Painter3 p;   /* big: static */
    painter3_clear(&p);
    painter3_add(&p, 10.0f, 1, 100);
    painter3_add(&p, 50.0f, 2, 200);
    painter3_add(&p, 10.0f, 3, 300);
    painter3_add(&p, 30.0f, 4, 400);
    painter3_sort(&p);
    /* Far first; equal depths in the order they were added. */
    CHECK(p.count == 4 && p.items[0].index == 200 && p.items[1].index == 400 && p.items[2].index == 100 && p.items[3].index == 300);
    painter3_clear(&p);
    for (int i = 0; i < PAINTER3_MAX + 5; i++) painter3_add(&p, (float)i, 0, (Uint32)i);
    CHECK(p.count == PAINTER3_MAX && p.dropped == 5);
}

/* A renderer that only collects vertices (no window, no GPU): enough to
 * count what a drawing call produced. */
static Renderer *collecting_renderer(void)
{
    static Renderer r;
    static Vertex vertices[RENDERER_MAX_VERTICES];
    SDL_memset(&r, 0, sizeof r);
    r.vertices = vertices;
    r.scale = 1.0f;
    return &r;
}

static void test_mesh(void)
{
    static const Vec3 POINTS[] = { { 0, 0, 0 }, { 0, 1, 0 }, { -1, 1, 0 }, { 1, 1, 0 }, { 0, 2, 0 } };
    static const Mesh3Line LINES[] = { { 0, 1, 0 } };
    static const Mesh3Face FACES[] = { { 2, 3, 4, 1, 0, MESH3_EDGES_ALL } };
    const Mesh3 mesh = { POINTS, 5, LINES, 1, FACES, 1 };
    const Color palette[2] = { { 1, 1, 1, 1 }, { 0.1f, 0.1f, 0.1f, 1 } };
    const Mesh3Style style = { .palette = palette, .line_width = 2.0f, .brightness = 1.0f };
    View3 v;
    view3_init(&v, vec3(0.0f, 1.0f, -10.0f), 0.0f, 0.0f, SDL_PI_F * 0.5f, SCREEN, MIDDLE, 1.0f);
    Renderer *r = collecting_renderer();
    mesh3_draw(r, &v, &mesh, vec3(0.0f, 0.0f, 0.0f), 1.0f, 0.0f, &style);
    /* One line (6 vertices) and one face: its fill (3) and three outlines (18). */
    CHECK(r->vertex_count == 6 + 3 + 18);
    /* Behind the camera: nothing at all. */
    r = collecting_renderer();
    mesh3_draw(r, &v, &mesh, vec3(0.0f, 0.0f, -20.0f), 1.0f, 0.0f, &style);
    CHECK(r->vertex_count == 0);
}

/* ---- game/land.h: the landscape ----------------------------------------- */

static void test_land(void)
{
    static Land a, b, c;   /* 64 KB each: static, not on the stack */
    land_generate(&a, 77);
    land_generate(&b, 77);
    land_generate(&c, 78);
    CHECK(SDL_memcmp(&a, &b, sizeof a) == 0);   /* the same seed makes the same land */
    CHECK(SDL_memcmp(&a, &c, sizeof a) != 0);   /* another seed, another land */

    /* Every height between the sea and the highest peak; some sea and some high land. */
    int sea = 0, high = 0;
    bool in_range = true;
    for (int j = 0; j < LAND_CELLS; j++) {
        for (int i = 0; i < LAND_CELLS; i++) {
            const float h = a.height[j][i];
            in_range = in_range && h >= a.sea_level && h <= tune.land_height_max;
            sea  += land_tile_is_sea(&a, i, j);
            high += h > a.sea_level + (tune.land_height_max - a.sea_level) * 0.5f;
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

    /* The home pad is flat, at its height above the sea. */
    const float pad = a.sea_level + tune.land_pad_height;
    bool flat = true;
    for (int d = -tune.land_pad_radius; d <= tune.land_pad_radius; d++) {
        flat = flat && land_corner(&a, a.pad_i + d, a.pad_j) == pad && land_corner(&a, a.pad_i, a.pad_j - d) == pad;
    }
    CHECK(flat);
}

/* ---- game/trees.h: the forests -------------------------------------------- */

static void test_trees(void)
{
    static Land land;
    static Trees a, b;
    land_generate(&land, 41);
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
    land_generate(&land, 31);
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
    land_generate(&land, 32);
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
    land_generate(&land, 33);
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
    land_generate(&land, 34);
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
    Input in;
    memset(&in, 0, sizeof in);
    /* The pointer: its distance from the middle is the lean; up the screen is north. */
    in.mouse_seen = in.mouse_moved = true;
    in.mouse_x = (float)GAME_WIDTH * 0.5f + tune.flight_mouse_range * 0.5f;
    in.mouse_y = (float)GAME_HEIGHT * 0.5f - tune.flight_mouse_range * 0.25f;
    in.mouse_down[INPUT_MOUSE_LEFT] = true;
    FlightInput f = world_controls(&w, &in);
    CHECK(SDL_fabsf(f.attitude.x - 0.5f) < 0.001f && SDL_fabsf(f.attitude.y - 0.25f) < 0.001f && f.throttle == 1.0f);
    in.mouse_down[INPUT_MOUSE_LEFT] = false;
    in.mouse_down[INPUT_MOUSE_MIDDLE] = true;
    in.mouse_moved = false;   /* still steering with the pointer, though it rests */
    f = world_controls(&w, &in);
    CHECK(f.throttle == tune.flight_half_thrust && f.attitude.x > 0.0f);
    /* The stick (or keys) takes over when pushed: up = north. */
    memset(&in, 0, sizeof in);
    in.mouse_seen = true;
    in.move_y = -1.0f;
    in.down[ACTION_JUMP] = true;
    f = world_controls(&w, &in);
    CHECK(f.attitude.x == 0.0f && SDL_fabsf(f.attitude.y - tune.flight_stick_lean) < 0.001f && f.throttle == 1.0f);
    in.move_y = 0.0f;
    f = world_controls(&w, &in);
    CHECK(f.attitude.x == 0.0f && f.attitude.y == 0.0f);   /* let go: level (the pointer does not steer until it moves) */
}

/* The chase camera swings round behind the craft's travel, and the
 * controls follow it: "away from the camera" is the way it faces. */
static void test_camera(void)
{
    static World w;
    start_game(&w, 6, DIFFICULTY_NORMAL);
    CHECK(w.cam_yaw == 0.0f);
    /* Flying east, fast: after a while the camera faces east. */
    w.craft.landed = false;
    w.craft.pos.y += 2000.0f;
    Input in;
    memset(&in, 0, sizeof in);
    for (int t = 0; t < GAME_TICK_RATE * 4; t++) {
        w.craft.vel = vec3(600.0f, 0.0f, 0.0f);
        w.craft.pos.y = w.craft.prev_pos.y = 3000.0f;   /* held up high, out of the way */
        run_ticks(&w, &in, 1);
    }
    CHECK(SDL_fabsf(angle_delta(w.cam_yaw, SDL_PI_F * 0.5f)) < 0.05f);
    /* Now the pointer pushed "up the screen" leans the craft east. */
    in.mouse_seen = in.mouse_moved = true;
    in.mouse_x = (float)GAME_WIDTH * 0.5f;
    in.mouse_y = (float)GAME_HEIGHT * 0.5f - tune.flight_mouse_range;
    const FlightInput f = world_controls(&w, &in);
    CHECK(f.attitude.x > 0.95f && SDL_fabsf(f.attitude.y) < 0.05f);
    /* Nearly still: the camera stays where it is. */
    const float yaw = w.cam_yaw;
    memset(&in, 0, sizeof in);
    w.craft.vel = vec3(0.0f, 0.0f, 10.0f);
    run_ticks(&w, &in, 1);
    CHECK(w.cam_yaw == yaw);
    /* A follow rate of 0: always north. */
    tune.view_follow_rate = 0.0f;
    w.craft.vel = vec3(600.0f, 0.0f, 0.0f);
    run_ticks(&w, &in, 1);
    CHECK(w.cam_yaw == 0.0f);
    tuning_reset(&tune);
    /* The view: behind the craft (opposite to the facing) and above it. */
    View3 v;
    world_view(&w, w.craft.pos, SDL_PI_F * 0.5f, &v);
    CHECK(v.eye.x < w.craft.pos.x && SDL_fabsf(v.eye.z - w.craft.pos.z) < 0.01f && v.eye.y > w.craft.pos.y);
}

static void test_crash_and_lives(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 9, DIFFICULTY_NORMAL);
    to_playing(&w, &in);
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
    CHECK(w.cheated && !world_hiscore_counts(&w));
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
    for (int s = 0; s < SHIP_COUNT; s++) {
        const ShipDef *d = ship_def((ShipType)s);
        CHECK(drawable(d->name) && drawable(d->about) && drawable(d->unlock_text));
    }
}

int main(void)
{
    printf("test_neon_skimmer\n");
    test_projection();
    test_painter();
    test_mesh();
    test_land();
    test_trees();
    test_start();
    test_flight_forces();
    test_flight_fuel();
    test_flight_landing();
    test_flight_wrap();
    test_controls();
    test_camera();
    test_crash_and_lives();
    test_modes();
    test_deterministic();
    test_view();
    test_waves_and_cheats();
    test_ship_unlocks();
    test_bot_session();
    test_words();
    return test_finish();
}
