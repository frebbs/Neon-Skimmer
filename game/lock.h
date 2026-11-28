/* =============================================================================
 * game/lock.h: target lock and the lead sight
 *
 * Hitting a flying enemy with shots that fall is hard by eye, so the guns
 * help, by as much as the difficulty and the TARGET LOCK setting allow:
 *   - the TARGET is the enemy (flying or low over the land) nearest the
 *     line the guns point along, within a cone and a range;
 *   - kept in the cone for a while, it becomes LOCKED;
 *   - the SOLUTION is the way to point the guns so that a shot, falling as
 *     shots do and carrying the craft's own speed, meets the target where
 *     it will be (lock_solution). The HUD shows it as the lead sight;
 *   - with the lock set to AUTO, a shot fired while locked is turned onto
 *     the solution, if that is within a few degrees of where the guns point
 *     (the difficulty sets how many: none on Insane).
 * Pure functions of their arguments: the World owns the Lock and calls them.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "game/enemies.h"
#include "render3d/math3d.h"

typedef enum LockMode {
    LOCK_AUTO,     /* lock, sight, and locked shots turned onto the target */
    LOCK_SIGHT,    /* the lead sight only: the player aims */
    LOCK_OFF,      /* nothing: the period's way */
    LOCK_MODE_COUNT
} LockMode;

typedef struct Lock {
    int   target;      /* the enemy in the cone (an index into Enemies.items), or -1 */
    float held;        /* seconds it has been the target */
    bool  locked;      /* held long enough */
    bool  solved;      /* 'aim' holds a solution */
    Vec3  aim;         /* the solution: the way to point the guns (length 1) */
    Vec3  at;          /* the target's place (its copy nearest the craft) */
} Lock;

/* The way to fire from 'from' (shots leave at tune.shot_speed plus
 * 'carry', the craft's velocity, and fall at tune.shot_gravity) so as to
 * meet a target at 'target' moving at 'target_vel'. False if no shot in its
 * life can reach it. */
bool lock_solution(Vec3 from, Vec3 carry, Vec3 target, Vec3 target_vel, Vec3 *dir);

/* One tick: picks the target round 'gun' (the guns' direction, length 1)
 * within 'cone' radians and tune.lock_range, holds it, locks it after
 * 'need' seconds, and solves for it. 'cone' 0: no target at all. */
void lock_update(Lock *lock, const Enemies *e, Vec3 from, Vec3 carry, Vec3 gun, float cone, float need, float dt);

/* The direction to fire: the solution if locked, solved and within
 * 'assist' radians of 'gun', else 'gun' itself. */
Vec3 lock_fire_direction(const Lock *lock, Vec3 gun, float assist);
