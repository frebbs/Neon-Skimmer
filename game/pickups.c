/* =============================================================================
 * game/pickups.c: crates of ammo and upgrades (see pickups.h)
 * ============================================================================= */

#include "game/pickups.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"
#include "game/enemies.h"   /* enemies_near_copy: the short way round the wrapping world */

void pickups_clear(Pickups *p)
{
    SDL_memset(p, 0, sizeof *p);
}

bool pickups_drop(Pickups *p, PickupKind kind, WeaponId weapon, Vec3 pos, bool lasting)
{
    for (int i = 0; i < PICKUP_MAX; i++) {
        Pickup *c = &p->items[i];
        if (c->active) continue;
        *c = (Pickup){ .pos = pos, .prev_pos = pos, .kind = kind, .weapon = weapon, .active = true,
                       .life = lasting ? -1.0f : tune.pickup_life };
        return true;
    }
    return false;
}

void pickups_step(Pickups *p, const Land *land, float dt)
{
    for (int i = 0; i < PICKUP_MAX; i++) {
        Pickup *c = &p->items[i];
        if (!c->active) continue;
        c->prev_pos = c->pos;
        c->age += dt;
        if (c->life >= 0.0f) {
            c->life -= dt;
            if (c->life < 0.0f) {
                c->active = false;
                continue;
            }
        }
        const float rest = land_height_at(land, c->pos.x, c->pos.z) + tune.pickup_height;
        c->pos.y += (rest - c->pos.y) * SDL_min(1.0f, 2.0f * dt);   /* sinks (or rises) to its height */
    }
}

int pickups_touching(const Pickups *p, Vec3 craft)
{
    int best = -1;
    float best_d = tune.pickup_radius;
    for (int i = 0; i < PICKUP_MAX; i++) {
        const Pickup *c = &p->items[i];
        if (!c->active) continue;
        /* Close across the ground, and anywhere from level with it to tune.pickup_reach_above over it:
         * the craft draws a crate up from above, so it need not skim the trees. */
        const Vec3 to = vec3_sub(craft, enemies_near_copy(c->pos, craft));
        const float d = SDL_sqrtf(to.x * to.x + to.z * to.z);
        if (d >= best_d || to.y < -tune.pickup_radius || to.y > tune.pickup_reach_above) continue;
        best = i;
        best_d = d;
    }
    return best;
}
