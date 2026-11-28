/* =============================================================================
 * game/lock.c: target lock and the lead sight (see lock.h)
 *
 * The solution: a shot fired at velocity V (speed S along the unit
 * direction, plus the craft's velocity C) is at from + V t - (0, g t^2/2, 0)
 * after t seconds; the target is at P + W t. Setting them equal gives
 *     V = (P + W t - from) / t + (0, g t / 2, 0)
 * and the shot's own part, V - C, must have length S. Starting from the
 * straight-line time, a few rounds of "how long, then how fast would it
 * need to go" settle t.
 * ============================================================================= */

#include "game/lock.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"

bool lock_solution(Vec3 from, Vec3 carry, Vec3 target, Vec3 target_vel, Vec3 *dir)
{
    const float speed = SDL_max(tune.shot_speed, 1.0f);
    float t = SDL_max(vec3_length(vec3_sub(target, from)) / speed, 0.01f);
    Vec3 own = vec3(0.0f, 0.0f, 0.0f);
    for (int round = 0; round < 8; round++) {
        const Vec3 meet = vec3_add(target, vec3_scale(target_vel, t));
        const Vec3 v = vec3_add(vec3_scale(vec3_sub(meet, from), 1.0f / t), vec3(0.0f, 0.5f * tune.shot_gravity * t, 0.0f));
        own = vec3_sub(v, carry);
        const float need = vec3_length(own);
        t = SDL_clamp(t * need / speed, 0.01f, tune.shot_life);   /* too fast: give it longer; too slow: less */
    }
    if (t >= tune.shot_life) return false;
    /* A last check that the speed comes out right (within a tenth). */
    if (SDL_fabsf(vec3_length(own) - speed) > speed * 0.1f) return false;
    *dir = vec3_normalise(own, vec3(0.0f, 0.0f, 1.0f));
    return true;
}

void lock_update(Lock *lock, const Enemies *e, Vec3 from, Vec3 carry, Vec3 gun, float cone, float need, float dt)
{
    /* The enemy nearest the guns' line, inside the cone and the range. */
    int best = -1;
    float best_angle = cone;
    Vec3 best_at = vec3(0.0f, 0.0f, 0.0f);
    for (int i = 0; i < ENEMY_MAX && cone > 0.0f; i++) {
        const Enemy *n = &e->items[i];
        if (!n->active) continue;
        const Vec3 at = enemies_near_copy(n->pos, from);
        const Vec3 to = vec3_sub(at, from);
        const float d = vec3_length(to);
        if (d > tune.lock_range || d < 1.0f) continue;
        const float angle = SDL_acosf(SDL_clamp(vec3_dot(vec3_scale(to, 1.0f / d), gun), -1.0f, 1.0f));
        if (angle >= best_angle) continue;
        best = i;
        best_angle = angle;
        best_at = at;
    }
    if (best != lock->target) {   /* a new target (or none): the lock starts again */
        lock->target = best;
        lock->held = 0.0f;
    } else if (best >= 0) {
        lock->held += dt;
    }
    lock->locked = best >= 0 && lock->held >= need;
    lock->at = best_at;
    lock->solved = best >= 0 && lock_solution(from, carry, best_at, e->items[best].vel, &lock->aim);
}

Vec3 lock_fire_direction(const Lock *lock, Vec3 gun, float assist)
{
    if (!lock->locked || !lock->solved || assist <= 0.0f) return gun;
    const float angle = SDL_acosf(SDL_clamp(vec3_dot(lock->aim, gun), -1.0f, 1.0f));
    return angle <= assist ? lock->aim : gun;
}
