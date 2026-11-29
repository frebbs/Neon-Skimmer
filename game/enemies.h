/* =============================================================================
 * game/enemies.h: the blight's craft
 *
 * Two kinds (DESIGN.md, "Enemies"):
 *   SEEDER  drifts low over the land, wandering, and every
 *           tune.seeder_seed_time seconds plants a new blighted tile under
 *           itself. A sector cannot end while one is left: they are the
 *           blight's source, so they come first.
 *   HUNTER  from sector tune.hunter_first_sector on: makes ATTACK RUNS.
 *           It flies in to tune.hunter_range from the craft, a little below
 *           it, fires a burst of tune.hunter_burst slow glowing BOLTS at
 *           where the craft is, then pulls away for tune.hunter_rest
 *           seconds and comes again. A bolt that reaches the craft destroys
 *           it; a moving craft can slip them.
 * Both fall to one of the craft's shots.
 *
 * Like the shots, enemies_step only MOVES things and reports what
 * happened; the World turns that into score, events and crashes
 * (game/world.c). Positions stay inside the wrapping world. A fixed pool,
 * no malloc; the World owns it.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "core/rng.h"
#include "game/blight.h"
#include "game/land.h"
#include "render3d/math3d.h"

typedef enum EnemyKind {
    ENEMY_SEEDER,
    ENEMY_HUNTER,
    ENEMY_GUARDIAN,   /* a world's guardian (game/guardians.h): it moves itself, enemies_step leaves it be */
    ENEMY_KIND_COUNT
} EnemyKind;

enum { ENEMY_MAX = 16, BOLT_MAX = 32 };

typedef struct Enemy {
    Vec3      pos, prev_pos;   /* prev_pos: last tick's, for smooth drawing */
    Vec3      vel;             /* units per second */
    float     heading;         /* radians, 0 = north (the way it faces) */
    float     timer;           /* SEEDER: seconds to the next planting; HUNTER: to the next bolt */
    float     age;             /* seconds alive (for the drawing's spin and pulse) */
    float     rest;            /* HUNTER: seconds left pulling away (0: attacking) */
    int       burst;           /* HUNTER: bolts left in this attack run */
    EnemyKind kind;
    float     radius;          /* how near a shot must pass to strike it, units (0: its kind's tune.*_hit_radius) */
    bool      hidden;          /* under the ground or the sea: no shot strikes it and the lock cannot take it */
    bool      active;
} Enemy;

typedef struct Bolt {
    Vec3  pos, prev_pos;
    Vec3  vel;
    float life;                /* seconds left */
    bool  active;
} Bolt;

typedef struct Enemies {
    Enemy items[ENEMY_MAX];
    Bolt  bolts[BOLT_MAX];
    float hunter_timer;        /* seconds until the next hunter may come */
} Enemies;

/* What one step did, for the World to act on. */
typedef struct EnemyReport {
    int  seeded;               /* blighted tiles planted by seeders */
    int  fired;                /* bolts fired */
    bool craft_hit;            /* a bolt reached the craft */
    Vec3 seeded_at;            /* where the last planting was (for the effects) */
} EnemyReport;

void enemies_clear(Enemies *e);

/* Adds one enemy at 'pos' facing 'heading'; false if the pool is full. */
bool enemies_spawn(Enemies *e, EnemyKind kind, Vec3 pos, float heading);

/* Places 'count' seeders over random dry land tiles at least
 * tune.blight_source_distance and at most tune.seeder_spawn_reach tiles
 * (each way) from the home pad: on a big land they start near enough to be
 * found early. How many it placed. */
int enemies_spawn_seeders(Enemies *e, const Land *land, Rng *rng, int count);

/* A hunter some way off from 'craft' in a random direction; false if the pool is full. */
bool enemies_spawn_hunter(Enemies *e, const Land *land, Rng *rng, Vec3 craft);

/* How many of 'kind' are alive. */
int enemies_alive(const Enemies *e, EnemyKind kind);

/* One tick: the seeders wander and plant blight in 'blight', the hunters
 * chase 'craft' and fire (only if 'craft_alive'), the bolts fly. */
void enemies_step(Enemies *e, const Land *land, Blight *blight, Rng *rng, Vec3 craft, bool craft_alive, float dt,
                  EnemyReport *report);

/* The enemy a shot travelling from 'from' to 'to' this tick passes within
 * reach of (the nearest such), or -1. */
int enemies_hit_by(const Enemies *e, Vec3 from, Vec3 to);

/* Fires one bolt from 'from' along 'dir' (made length 1 here) at 'speed'
 * units per second, flying tune.bolt_life seconds; false if the pool is
 * full. For a guardian's own attacks (game/guardians.h). */
bool enemies_fire(Enemies *e, Vec3 from, Vec3 dir, float speed);

/* Removes every hunter and bolt (a sector is over); the seeders stay. */
void enemies_end_attack(Enemies *e);

/* The copy of world point 'p' nearest to 'ref' (the world wraps). */
Vec3 enemies_near_copy(Vec3 p, Vec3 ref);
