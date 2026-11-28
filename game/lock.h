/* =============================================================================
 * game/lock.h: target lock and the lead sight, on the engine's physics/aim3d.h
 *
 * Hitting a flying enemy with shots that fall is hard by eye, so the guns
 * help, by as much as the difficulty and the TARGET LOCK setting allow. The
 * engine (Neon Kit 0.14, physics/aim3d.h, grown here) does the work: the
 * TARGET is the enemy nearest the guns' line within a cone and a range;
 * held, it is LOCKED; the SOLUTION is the way to point the guns so that a
 * shot (falling, carrying the craft's speed) meets it, shown as the lead
 * sight; on AUTO a shot fired while locked turns onto it by up to a few
 * degrees (the difficulty sets how many: none on Insane). This file gives
 * it the game's enemies and its shots' numbers.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "game/enemies.h"
#include "physics/aim3d.h"

typedef enum LockMode {
    LOCK_AUTO,     /* lock, sight, and locked shots turned onto the target */
    LOCK_SIGHT,    /* the lead sight only: the player aims */
    LOCK_OFF,      /* nothing: the period's way */
    LOCK_MODE_COUNT
} LockMode;

/* The engine's lock: target (an index into Enemies.items, or -1), held,
 * locked, solved, aim (the solution), at (the target's place). */
typedef Aim3Lock Lock;

/* The craft's shots, as the engine's solver needs them (tune.shot_*). */
Aim3Shot lock_shot(void);

/* The direction to fire from 'from' (shots carry 'carry') to meet a target
 * at 'target' moving at 'target_vel'; false if no shot can reach it. */
bool lock_solution(Vec3 from, Vec3 carry, Vec3 target, Vec3 target_vel, Vec3 *dir);

/* One tick: the target round 'gun' among the enemies within 'cone' radians
 * and tune.lock_range, held, locked after 'need' seconds, solved. */
void lock_update(Lock *lock, const Enemies *e, Vec3 from, Vec3 carry, Vec3 gun, float cone, float need, float dt);

/* The direction to fire: the solution if locked and within 'assist' radians of 'gun', else 'gun'. */
Vec3 lock_fire_direction(const Lock *lock, Vec3 gun, float assist);
