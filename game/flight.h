/* =============================================================================
 * game/flight.h: the craft's flight model
 *
 * The craft is a heavy thrust craft. Its ATTITUDE (which way it leans) is
 * set by the pilot; its one engine pushes along the craft's own "up" axis.
 * Leaning turns some of the push sideways, so speed over the ground comes
 * from leaning and thrusting, never from steering. Gravity pulls it down all
 * the time, a little air drag slows it, and momentum carries it on after
 * the engine stops.
 *
 * ATTITUDE is kept as a 2D vector: its direction is the way the craft leans
 * (x east, y north) and its length (0..1) is how far, as a share of
 * tune.flight_max_tilt_degrees. (0, 0) is level.
 *
 * PILOTING OPTIONS change how the craft answers its pilot, never the world:
 * each is a column of the tune.pilot_* rows (data/tuning.cfg), so Classic,
 * Assisted and Steady run the same code with different numbers. A row at
 * 0 switches its help off: Steady's levelling (pilot_level_brake) and its
 * hover (pilot_hover) are 0 in the other two columns.
 *
 * Everything here is pure: the same craft, land and input always give the
 * same result, so the tests fly it headless.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "core/math.h"
#include "game/land.h"
#include "render3d/math3d.h"

/* The piloting options (DESIGN.md, "Piloting options"). The order is the
 * order of the columns of the tune.pilot_* rows. */
typedef enum Piloting {
    PILOTING_CLASSIC,    /* the faithful feel: the craft leans exactly where it is told, strict landings */
    PILOTING_ASSISTED,   /* the lean eases in, more drag, wider landing limits */
    PILOTING_STEADY,     /* as Assisted, and it levels itself: let go, it leans against its drift to stop;
                            the gentle thrust holds its height */
    PILOTING_COUNT
} Piloting;

/* What the pilot asks for this tick, whatever the device. */
typedef struct FlightInput {
    Vec2  attitude;   /* the wanted lean: direction and share of the most (length 0..1) */
    float throttle;   /* 0 (engine off) .. 1 (full thrust) */
    bool  gentle;     /* the gentle thrust is held (DESCEND with the hold off): with tune.pilot_hover
                         above 0 the engine then holds the height instead of giving 'throttle' */
} FlightInput;

typedef struct Craft {
    Vec3  pos, prev_pos;    /* the middle of the craft; prev_pos: last tick's, for smooth drawing */
    Vec3  vel;              /* units per second */
    Vec2  attitude, prev_attitude;
    float throttle;         /* the thrust actually given this tick (0 when out of fuel) */
    float fuel;             /* 0 .. tune.flight_fuel_max */
    bool  landed;           /* resting on the ground: no gravity, no drift */
    bool  on_pad;           /* landed on a pad, home or outpost (it refuels there) */
    /* Its HANDLING: which craft it is (game/ship.h), as multipliers of the shared flight numbers. */
    float thrust_k;         /* x tune.flight_thrust */
    float fuel_max;         /* its tank: tune.flight_fuel_max x its own share */
    float drag_k;           /* x the piloting's drag */
    float lean_k;           /* x the piloting's lean ease */
    float landing_k;        /* x the piloting's landing limits */
} Craft;

/* A craft's handling, as multipliers (1: the shared numbers as tuned). */
typedef struct CraftHandling {
    float thrust, fuel, drag, lean, landing;
} CraftHandling;

/* What a tick of flight ended in, for the World to act on. */
typedef enum FlightOutcome {
    FLIGHT_FLYING,      /* nothing new */
    FLIGHT_TOOK_OFF,
    FLIGHT_LANDED,      /* touched down gently enough (craft.on_pad says where) */
    FLIGHT_CRASHED,     /* hit the ground too hard, too fast, too tilted, or into the sea */
    FLIGHT_FUEL_OUT,    /* the tank just ran dry */
} FlightOutcome;

/* A craft resting on the ground at (x, z), level, with a full tank, its
 * handling the shared numbers as tuned (flight_set_handling changes it). */
void flight_place(Craft *c, const Land *land, float x, float z);

/* Gives the craft its own handling, and fills its (resized) tank. */
void flight_set_handling(Craft *c, CraftHandling h);

/* One tick of flight. 'immortal' (a dev cheat): a crash becomes a hard
 * landing. Wraps x and z round the world (prev_pos moves with them). */
FlightOutcome flight_step(Craft *c, const Land *land, const FlightInput *in, Piloting piloting, bool immortal, float dt);

/* The craft's thrust axis (its "up") for an attitude: a unit vector. */
Vec3 flight_axis(Vec2 attitude);

/* The way the craft's nose points: towards 'yaw' (the camera's facing,
 * 0 = north), tipped with the craft's lean, at right angles to its axis.
 * Leaning forward points it down ahead. A unit vector. */
Vec3 flight_nose(Vec2 attitude, float yaw);

/* The option's word for the screens ("CLASSIC", "ASSISTED", "STEADY"):
 * a string in the program's static memory, never freed. */
const char *flight_piloting_name(Piloting piloting);

/* How far the craft leans for an attitude, in degrees. */
float flight_tilt_degrees(Vec2 attitude);

/* The height of the craft's middle when it rests on ground at height 'ground'. */
float flight_rest_height(float ground);
