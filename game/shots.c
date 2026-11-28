/* =============================================================================
 * game/shots.c: moving the shots (see shots.h)
 * ============================================================================= */

#include "game/shots.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"

bool shots_fire_weapon(Shot shots[SHOT_MAX], Vec3 pos, Vec3 vel, WeaponId weapon, float life, int target)
{
    for (int i = 0; i < SHOT_MAX; i++) {
        if (shots[i].active) continue;
        shots[i] = (Shot){ .pos = pos, .prev_pos = pos, .vel = vel, .life = life, .weapon = weapon, .target = target, .active = true };
        return true;
    }
    return false;
}

bool shots_fire(Shot shots[SHOT_MAX], Vec3 pos, Vec3 vel)
{
    return shots_fire_weapon(shots, pos, vel, WEAPON_PULSE, tune.shot_life, -1);
}

bool shots_predict(Vec3 pos, Vec3 vel, const Land *land, Vec3 *impact)
{
    const float dt = 1.0f / 60.0f;   /* the game's tick (core/config.h's GAME_TICK_DT) */
    const int ticks = (int)(tune.shot_life / dt);
    for (int k = 0; k < ticks; k++) {
        vel.y -= tune.shot_gravity * dt;
        pos = vec3_add(pos, vec3_scale(vel, dt));
        const float ground = land_height_at(land, pos.x, pos.z);
        if (pos.y <= ground) {
            *impact = vec3(pos.x, ground, pos.z);
            return true;
        }
    }
    return false;
}

int shots_flying(const Shot shots[SHOT_MAX])
{
    int n = 0;
    for (int i = 0; i < SHOT_MAX; i++) n += shots[i].active;
    return n;
}

/* Keeps one coordinate inside the world by whole widths, moving the
 * previous place with it. */
static void wrap(float *pos, float *prev, float size)
{
    if (*pos >= size) { *pos -= size; *prev -= size; }
    else if (*pos < 0.0f) { *pos += size; *prev += size; }
}

int shots_step(Shot shots[SHOT_MAX], const Land *land, const Trees *trees, float dt, ShotHit hits[SHOT_HITS_MAX])
{
    int count = 0;
    const float size = land_world_size();
    for (int i = 0; i < SHOT_MAX; i++) {
        Shot *s = &shots[i];
        if (!s->active) continue;
        s->prev_pos = s->pos;
        if (s->weapon != WEAPON_SEEKER) s->vel.y -= tune.shot_gravity * dt;   /* a seeker flies under power */
        s->pos = vec3_add(s->pos, vec3_scale(s->vel, dt));
        wrap(&s->pos.x, &s->prev_pos.x, size);
        wrap(&s->pos.z, &s->prev_pos.z, size);
        s->life -= dt;
        const int tree = trees_hit(trees, s->pos);
        const float ground = land_height_at(land, s->pos.x, s->pos.z);
        if (tree >= 0) {
            hits[count++] = (ShotHit){ .kind = SHOT_HIT_TREE, .at = s->pos, .tree = tree, .weapon = s->weapon };
            s->active = false;
        } else if (s->pos.y <= ground) {
            hits[count++] = (ShotHit){ .kind = SHOT_HIT_GROUND, .at = vec3(s->pos.x, ground, s->pos.z), .tree = -1, .weapon = s->weapon };
            s->active = false;
        } else if (s->life <= 0.0f) {
            s->active = false;
        }
    }
    return count;
}
