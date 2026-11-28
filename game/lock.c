/* =============================================================================
 * game/lock.c: the target lock on the engine's physics/aim3d.h (see lock.h)
 * ============================================================================= */

#include "game/lock.h"

#include <SDL3/SDL.h>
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

/* ---- one solution per weapon ---------------------------------------------- */

Aim3Shot lock_shot_for(WeaponId weapon)
{
    switch (weapon) {
    case WEAPON_SCATTER: return (Aim3Shot){ tune.shot_speed, tune.shot_gravity, tune.scatter_life };
    case WEAPON_MORTAR:  return (Aim3Shot){ tune.mortar_speed, tune.shot_gravity, tune.mortar_life };
    default:             return lock_shot();
    }
}

bool lock_weapon_solution(WeaponId weapon, Vec3 from, Vec3 carry, Vec3 target, Vec3 target_vel, Vec3 *dir)
{
    if (weapon == WEAPON_LANCE || weapon == WEAPON_SEEKER) {
        /* Straight at it: the beam strikes at once; the missile turns after it by itself. */
        const Vec3 to = vec3_sub(target, from);
        const float reach = weapon == WEAPON_LANCE ? tune.lance_range : tune.seeker_speed * tune.seeker_life;
        const float d = vec3_length(to);
        if (d > reach || d < 1.0f) return false;
        *dir = vec3_scale(to, 1.0f / d);
        return true;
    }
    return aim3_solution(from, carry, target, target_vel, lock_shot_for(weapon), dir);
}

void lock_solve_for(Lock *lock, const Enemies *e, WeaponId weapon, Vec3 from, Vec3 carry)
{
    if (lock->target < 0 || lock->target >= ENEMY_MAX || !e->items[lock->target].active) {
        lock->solved = false;
        return;
    }
    const Enemy *n = &e->items[lock->target];
    lock->solved = lock_weapon_solution(weapon, from, carry, enemies_near_copy(n->pos, from), n->vel, &lock->aim);
}

float lock_assist_radians(Difficulty d, WeaponId weapon)
{
    const int di = (d >= 0 && d < DIFFICULTY_COUNT) ? (int)d : 0;
    const int wi = (weapon >= 0 && weapon < WEAPON_COUNT) ? (int)weapon : 0;
    return tune.lock_assist_degrees[di] * tune.lock_weapon_assist[wi] * SDL_PI_F / 180.0f;
}

Vec3 lock_weapon_direction(const Lock *lock, const Enemies *e, WeaponId weapon, Vec3 from, Vec3 carry, Vec3 gun, float assist)
{
    if (!lock->locked || assist <= 0.0f || lock->target < 0 || lock->target >= ENEMY_MAX) return gun;
    const Enemy *n = &e->items[lock->target];
    Vec3 dir;
    if (!n->active || !lock_weapon_solution(weapon, from, carry, enemies_near_copy(n->pos, from), n->vel, &dir)) return gun;
    const float angle = SDL_acosf(SDL_clamp(vec3_dot(dir, gun), -1.0f, 1.0f));
    return angle <= assist ? dir : gun;
}
