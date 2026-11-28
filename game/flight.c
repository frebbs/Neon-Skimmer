/* =============================================================================
 * game/flight.c: the flight model (see flight.h)
 *
 * One tick, in order:
 *   1. the attitude moves towards what the pilot asks (at once in Classic);
 *   2. fuel is burnt for the thrust asked; an empty tank gives none;
 *   3. a landed craft stays put unless the thrust can lift it;
 *   4. otherwise gravity, thrust and drag change the velocity, and the
 *      velocity moves the craft (and wraps it round the world);
 *   5. if it reached the ground, the touch-down is judged: speed down,
 *      speed across, lean, and what is below (the sea is never a landing).
 * ============================================================================= */

#include "game/flight.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"

static const float DEG = SDL_PI_F / 180.0f;

/* The tune.pilot_* rows must have one column per piloting option. */
_Static_assert(sizeof tune.pilot_drag / sizeof tune.pilot_drag[0] == PILOTING_COUNT, "one pilot_* column per Piloting");

float flight_tilt_degrees(Vec2 attitude)
{
    return SDL_min(vec2_length(attitude), 1.0f) * tune.flight_max_tilt_degrees;
}

Vec3 flight_axis(Vec2 attitude)
{
    const float len = vec2_length(attitude);
    if (len < 0.0001f) return vec3(0.0f, 1.0f, 0.0f);   /* level: straight up */
    const float tilt = flight_tilt_degrees(attitude) * DEG;
    const float s = SDL_sinf(tilt) / len;                 /* sideways part, spread along the lean's direction */
    return vec3(attitude.x * s, SDL_cosf(tilt), attitude.y * s);
}

Vec3 flight_nose(Vec2 attitude, float yaw)
{
    const Vec3 up = flight_axis(attitude);
    const Vec3 facing = vec3(SDL_sinf(yaw), 0.0f, SDL_cosf(yaw));
    /* The facing, less its part along the axis: what is left is at right angles to it. */
    return vec3_normalise(vec3_sub(facing, vec3_scale(up, vec3_dot(facing, up))), facing);
}

float flight_rest_height(float ground)
{
    return ground + tune.flight_clearance;
}

void flight_place(Craft *c, const Land *land, float x, float z)
{
    SDL_memset(c, 0, sizeof *c);
    c->pos = vec3(x, flight_rest_height(land_height_at(land, x, z)), z);
    c->prev_pos = c->pos;
    c->landed = true;
    flight_set_handling(c, (CraftHandling){ 1.0f, 1.0f, 1.0f, 1.0f, 1.0f });
}

void flight_set_handling(Craft *c, CraftHandling h)
{
    c->thrust_k = h.thrust;
    c->fuel_max = tune.flight_fuel_max * h.fuel;
    c->drag_k = h.drag;
    c->lean_k = h.lean;
    c->landing_k = h.landing;
    c->fuel = c->fuel_max;
}

/* Keeps one coordinate inside 0 .. size by whole widths of the world,
 * moving the previous place by the same amount. */
static void wrap_axis(float *pos, float *prev, float size)
{
    if (*pos >= size) {
        *pos -= size;
        *prev -= size;
    } else if (*pos < 0.0f) {
        *pos += size;
        *prev += size;
    }
}

/* True if a landing pad is under (x, z). */
static bool over_pad(const Land *land, float x, float z)
{
    const float tile = tune.land_tile_size;
    return land_pad_at(land, (int)SDL_floorf(x / tile), (int)SDL_floorf(z / tile)) >= 0;
}

/* Judges a touch-down: a landing, or a crash. */
static bool gentle_enough(const Craft *c, Piloting p, bool sea)
{
    const float across = SDL_sqrtf(c->vel.x * c->vel.x + c->vel.z * c->vel.z);
    return !sea
        && -c->vel.y <= tune.pilot_land_max_sink[p] * c->landing_k
        && across <= tune.pilot_land_max_slide[p] * c->landing_k
        && flight_tilt_degrees(c->attitude) <= tune.pilot_land_max_tilt[p] * c->landing_k;
}

FlightOutcome flight_step(Craft *c, const Land *land, const FlightInput *in, Piloting piloting, bool immortal, float dt)
{
    const Piloting p = (piloting >= 0 && piloting < PILOTING_COUNT) ? piloting : PILOTING_CLASSIC;
    FlightOutcome outcome = FLIGHT_FLYING;
    c->prev_pos = c->pos;
    c->prev_attitude = c->attitude;

    /* 1. The lean. An ease of 0 means "at once". */
    Vec2 want = in->attitude;
    const float len = vec2_length(want);
    if (len > 1.0f) want = vec2_scale(want, 1.0f / len);
    const float ease = tune.pilot_attitude_ease[p] * c->lean_k;
    c->attitude = ease <= 0.0f ? want : vec2_add(c->attitude, vec2_scale(vec2_sub(want, c->attitude), SDL_min(1.0f, ease * dt)));

    /* 2. Fuel. */
    const bool had_fuel = c->fuel > 0.0f;
    c->throttle = had_fuel ? clampf(in->throttle, 0.0f, 1.0f) : 0.0f;
    c->fuel = SDL_max(0.0f, c->fuel - c->throttle * tune.flight_fuel_burn * dt);
    if (had_fuel && c->fuel <= 0.0f) outcome = FLIGHT_FUEL_OUT;

    const Vec3 axis = flight_axis(c->attitude);
    const float push = c->throttle * tune.flight_thrust * c->thrust_k;

    /* 3. On the ground: refuel on the pad; lift off only if the thrust beats gravity. */
    if (c->landed) {
        if (c->on_pad) c->fuel = SDL_min(c->fuel_max, c->fuel + tune.flight_refuel_rate * dt);
        if (push * axis.y <= tune.flight_gravity) {
            c->vel = vec3(0.0f, 0.0f, 0.0f);
            return outcome;
        }
        c->landed = false;
        c->on_pad = false;
        outcome = FLIGHT_TOOK_OFF;
    }

    /* 4. Forces, then motion. Drag takes a share of the speed each second. */
    c->vel.x += axis.x * push * dt;
    c->vel.y += (axis.y * push - tune.flight_gravity) * dt;
    c->vel.z += axis.z * push * dt;
    const float keep = SDL_max(0.0f, 1.0f - tune.pilot_drag[p] * c->drag_k * dt);
    c->vel = vec3(c->vel.x * keep, c->vel.y * keep, c->vel.z * keep);
    c->pos.x += c->vel.x * dt;
    c->pos.y += c->vel.y * dt;
    c->pos.z += c->vel.z * dt;
    if (c->pos.y > tune.flight_ceiling) {   /* the thin air at the top: no higher */
        c->pos.y = tune.flight_ceiling;
        c->vel.y = SDL_min(c->vel.y, 0.0f);
    }
    const float size = land_world_size();
    wrap_axis(&c->pos.x, &c->prev_pos.x, size);
    wrap_axis(&c->pos.z, &c->prev_pos.z, size);

    /* 5. The ground. */
    const float ground = land_height_at(land, c->pos.x, c->pos.z);
    if (c->pos.y > flight_rest_height(ground)) return outcome;
    const int ti = (int)SDL_floorf(c->pos.x / tune.land_tile_size), tj = (int)SDL_floorf(c->pos.z / tune.land_tile_size);
    const bool sea = land_tile_is_sea(land, ti, tj);
    if (!gentle_enough(c, p, sea) && !immortal) return FLIGHT_CRASHED;
    c->pos.y = flight_rest_height(ground);
    c->vel = vec3(0.0f, 0.0f, 0.0f);
    c->landed = true;
    c->on_pad = over_pad(land, c->pos.x, c->pos.z);
    return FLIGHT_LANDED;
}
