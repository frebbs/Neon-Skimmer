/* =============================================================================
 * game/lock.c: the target lock on the engine's physics/aim3d.h (see lock.h)
 * ============================================================================= */

#include "game/lock.h"

#include "core/tuning.h"

Aim3Shot lock_shot(void)
{
    return (Aim3Shot){ tune.shot_speed, tune.shot_gravity, tune.shot_life };
}

bool lock_solution(Vec3 from, Vec3 carry, Vec3 target, Vec3 target_vel, Vec3 *dir)
{
    return aim3_solution(from, carry, target, target_vel, lock_shot(), dir);
}

void lock_update(Lock *lock, const Enemies *e, Vec3 from, Vec3 carry, Vec3 gun, float cone, float need, float dt)
{
    /* The candidates: every enemy, at its copy nearest the craft (the world wraps). Same index as Enemies.items. */
    Aim3Candidate candidates[ENEMY_MAX];
    for (int i = 0; i < ENEMY_MAX; i++) {
        const Enemy *n = &e->items[i];
        candidates[i] = (Aim3Candidate){ enemies_near_copy(n->pos, from), n->vel, n->active && !n->hidden };   /* (none under the sea) */
    }
    aim3_lock_update(lock, candidates, ENEMY_MAX, from, carry, gun, cone, tune.lock_range, need, lock_shot(), dt);
}

Vec3 lock_fire_direction(const Lock *lock, Vec3 gun, float assist)
{
    return aim3_fire_direction(lock, gun, assist);
}
