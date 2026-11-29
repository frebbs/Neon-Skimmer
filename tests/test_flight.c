/* =============================================================================
 * tests/test_flight.c: the flight model, on its own
 *
 * game/flight.h steps one Craft over a Land: no World, no events. These
 * tests fly it by hand and check the forces, the fuel, landing and the wrap.
 * 'static World': a World is big (the particle pool, the event queue), so it
 * lives in the program's static memory, not on the stack.
 * ============================================================================= */

#include "skimmer_test.h"
#include "game/land.h"

/* ---- game/flight.h: the flight model ------------------------------------ */

static const FlightInput NOTHING = { { 0.0f, 0.0f }, 0.0f, false };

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
    flight_place(c, land, (float)land->map.pads_i[0] * tune.land_tile_size, (float)land->map.pads_j[0] * tune.land_tile_size);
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
    flight_place(&c, &land, (float)land.map.pads_i[0] * tune.land_tile_size, (float)land.map.pads_j[0] * tune.land_tile_size);
    const float rest = c.pos.y;
    CHECK(fly(&c, &land, NOTHING, PILOTING_CLASSIC, 30) == FLIGHT_FLYING && c.landed && c.pos.y == rest);
    const FlightInput full = { { 0.0f, 0.0f }, 1.0f, false };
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
    const FlightInput hover = { { 0.0f, 0.0f }, tune.flight_gravity / tune.flight_thrust, false };
    fly(&c, &land, hover, PILOTING_CLASSIC, GAME_TICK_RATE * 2);
    CHECK(SDL_fabsf(c.pos.y - y0) < 1.0f && SDL_fabsf(c.vel.y) < 0.5f);

    /* Leaning north and thrusting gives speed northwards, not east. */
    in_the_air(&c, &land, 1500.0f);
    const FlightInput north = { { 0.0f, 1.0f }, 1.0f, false };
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
    const FlightInput lean = { { 0.5f, 0.0f }, 0.0f, false };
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
    const FlightInput full = { { 0.0f, 0.0f }, 1.0f, false };
    fly(&c, &land, full, PILOTING_CLASSIC, GAME_TICK_RATE);
    CHECK(SDL_fabsf(c.fuel - (tune.flight_fuel_max - tune.flight_fuel_burn)) < 0.01f);
    /* The last drop: FUEL_OUT once, then no thrust at all. */
    c.fuel = tune.flight_fuel_burn * GAME_TICK_DT * 0.5f;
    CHECK(flight_step(&c, &land, &full, PILOTING_CLASSIC, false, GAME_TICK_DT) == FLIGHT_FUEL_OUT && c.fuel == 0.0f);
    CHECK(flight_step(&c, &land, &full, PILOTING_CLASSIC, false, GAME_TICK_DT) == FLIGHT_FLYING && c.throttle == 0.0f);
    /* Resting on the pad refills the tank; resting elsewhere does not. */
    flight_place(&c, &land, (float)land.map.pads_i[0] * tune.land_tile_size, (float)land.map.pads_j[0] * tune.land_tile_size);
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
    const FlightInput hold = { lean, tune.flight_gravity / tune.flight_thrust, false };   /* no extra fall in the tick */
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

int main(void)
{
    printf("test_flight\n");
    test_flight_forces();
    test_flight_fuel();
    test_flight_landing();
    test_flight_wrap();
    return test_finish();
}
