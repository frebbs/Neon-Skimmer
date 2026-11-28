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
 *
 * EVERY WEAPON has its own solution (decided 2026-11-28): the PULSE and the
 * SCATTER's centre at tune.shot_speed, the MORTAR's slower shell at
 * tune.mortar_speed, each falling for its own life; the LANCE (a beam that
 * strikes at once) and the SEEKER (a missile that turns by itself) are
 * pointed straight at the target. The lead sight shows the solution for the
 * weapon in hand, and the turn a locked shot is given is the difficulty's
 * (lock_assist_degrees) times the weapon's own share (lock_weapon_assist).
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "core/difficulty.h"
#include "game/arsenal.h"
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

/* ---- one solution per weapon ---------------------------------------------- */

/* How a weapon's shots fly, as the solver needs them: PULSE and SCATTER at
 * tune.shot_speed (a pellet lives tune.scatter_life), the MORTAR at
 * tune.mortar_speed for tune.mortar_life, all falling at tune.shot_gravity.
 * The LANCE and the SEEKER are not falling shots: lock_weapon_solution
 * points them straight at the target (this gives the pulse's numbers). */
Aim3Shot lock_shot_for(WeaponId weapon);

/* The direction for 'weapon' from 'from' (its shots carry 'carry') to meet
 * a target at 'target' moving at 'target_vel'; false if it cannot reach. */
bool lock_weapon_solution(WeaponId weapon, Vec3 from, Vec3 carry, Vec3 target, Vec3 target_vel, Vec3 *dir);

/* Solves the lock again for 'weapon' (after lock_update, which solves for
 * the pulse): lock->aim and lock->solved then serve the lead sight. */
void lock_solve_for(Lock *lock, const Enemies *e, WeaponId weapon, Vec3 from, Vec3 carry);

/* How far a locked shot of 'weapon' may be turned onto its solution on
 * difficulty 'd', radians: tune.lock_assist_degrees x tune.lock_weapon_assist. */
float lock_assist_radians(Difficulty d, WeaponId weapon);

/* The way to fire 'weapon' from 'from': its solution, solved now for the
 * locked target, if that is within 'assist' radians of 'gun'; else 'gun'. */
Vec3 lock_weapon_direction(const Lock *lock, const Enemies *e, WeaponId weapon, Vec3 from, Vec3 carry, Vec3 gun, float assist);
