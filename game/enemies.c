/* =============================================================================
 * game/enemies.c: the blight's craft (see enemies.h)
 *
 * Every number is tuning (tune.seeder_*, hunter_*, bolt_*). Distances are
 * measured the short way round the wrapping world (physics/wrap.h).
 * ============================================================================= */

#include "game/enemies.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"
#include "physics/wrap.h"   /* wrap_floor, wrap_delta_round, wrap_near_round_xz */

/* The way from 'from' to 'to', the short way round on x and z. */
static Vec3 wrapped_to(Vec3 from, Vec3 to)
{
    const float size = land_world_size();
    return vec3(wrap_delta_round(from.x, to.x, size), to.y - from.y, wrap_delta_round(from.z, to.z, size));
}

Vec3 enemies_near_copy(Vec3 p, Vec3 ref)
{
    return wrap_near_round_xz(p, ref, land_world_size());
}

void enemies_clear(Enemies *e)
{
    SDL_memset(e, 0, sizeof *e);
    e->hunter_timer = tune.hunter_spawn_time;
}

bool enemies_spawn(Enemies *e, EnemyKind kind, Vec3 pos, float heading)
{
    for (int i = 0; i < ENEMY_MAX; i++) {
        Enemy *n = &e->items[i];
        if (n->active) continue;
        *n = (Enemy){ .pos = pos, .prev_pos = pos, .heading = heading, .kind = kind, .active = true,
                      .timer = kind == ENEMY_SEEDER ? tune.seeder_seed_time : tune.hunter_fire_time, .burst = tune.hunter_burst };
        return true;
    }
    return false;
}

int enemies_spawn_seeders(Enemies *e, const Land *land, Rng *rng, int count)
{
    enum { TRIES = 64 };
    const float tile = tune.land_tile_size;
    int placed = 0;
    for (int t = 0; t < TRIES * count && placed < count; t++) {
        /* Tried in the square of tune.seeder_spawn_reach round home (a ring once the
         * nearest are left out): on a big land they start where they are found early. */
        const int reach = SDL_min(tune.seeder_spawn_reach, (int)LAND_CELLS / 2 - 1);
        const int i = land_wrap(land->map.pads_i[0] + rng_range(rng, -reach, reach + 1));
        const int j = land_wrap(land->map.pads_j[0] + rng_range(rng, -reach, reach + 1));
        const int d = SDL_max(SDL_abs(land_delta(land->map.pads_i[0], i)), SDL_abs(land_delta(land->map.pads_j[0], j)));
        if (d < tune.blight_source_distance || land_tile_is_sea(land, i, j) || land_pad_at(land, i, j) >= 0) continue;
        const float x = ((float)i + 0.5f) * tile, z = ((float)j + 0.5f) * tile;
        const Vec3 at = vec3(x, land_height_at(land, x, z) + tune.seeder_height, z);
        if (!enemies_spawn(e, ENEMY_SEEDER, at, rng_float01(rng) * 2.0f * SDL_PI_F)) break;
        placed++;
    }
    return placed;
}

bool enemies_spawn_hunter(Enemies *e, const Land *land, Rng *rng, Vec3 craft)
{
    const float a = rng_float01(rng) * 2.0f * SDL_PI_F;
    const float x = wrap_floor(craft.x + SDL_sinf(a) * tune.hunter_spawn_distance, land_world_size());
    const float z = wrap_floor(craft.z + SDL_cosf(a) * tune.hunter_spawn_distance, land_world_size());
    const float y = SDL_max(craft.y, land_height_at(land, x, z)) + tune.hunter_spawn_height;
    return enemies_spawn(e, ENEMY_HUNTER, vec3(x, y, z), a + SDL_PI_F);   /* facing back towards the craft */
}

int enemies_alive(const Enemies *e, EnemyKind kind)
{
    int n = 0;
    for (int i = 0; i < ENEMY_MAX; i++) n += e->items[i].active && e->items[i].kind == kind;
    return n;
}

/* A seeder: a slow random walk of its heading, held tune.seeder_height over
 * the ground; now and then a new blighted tile under it. */
static void step_seeder(Enemy *n, const Land *land, Blight *blight, Rng *rng, float dt, EnemyReport *report)
{
    n->heading += rng_float_range(rng, -1.0f, 1.0f) * tune.seeder_wander * dt;
    n->vel = vec3(SDL_sinf(n->heading) * tune.seeder_speed, 0.0f, SDL_cosf(n->heading) * tune.seeder_speed);
    n->pos.x = wrap_floor(n->pos.x + n->vel.x * dt, land_world_size());
    n->pos.z = wrap_floor(n->pos.z + n->vel.z * dt, land_world_size());
    const float ground = land_height_at(land, n->pos.x, n->pos.z) + tune.seeder_height;
    n->pos.y += (ground - n->pos.y) * SDL_min(1.0f, 4.0f * dt);   /* eases over hills */
    n->timer -= dt;
    if (n->timer > 0.0f) return;
    n->timer = tune.seeder_seed_time;
    const int i = land_wrap((int)SDL_floorf(n->pos.x / tune.land_tile_size));
    const int j = land_wrap((int)SDL_floorf(n->pos.z / tune.land_tile_size));
    if (spread_take(&blight->grid, i, j)) {
        report->seeded++;
        report->seeded_at = vec3(n->pos.x, land_height_at(land, n->pos.x, n->pos.z), n->pos.z);
    }
}

static void fire_bolt(Enemies *e, Vec3 from, Vec3 to, EnemyReport *report)
{
    for (int b = 0; b < BOLT_MAX; b++) {
        Bolt *bolt = &e->bolts[b];
        if (bolt->active) continue;
        const Vec3 dir = vec3_normalise(wrapped_to(from, to), vec3(0.0f, -1.0f, 0.0f));
        *bolt = (Bolt){ .pos = from, .prev_pos = from, .vel = vec3_scale(dir, tune.bolt_speed), .life = tune.bolt_life, .active = true };
        report->fired++;
        return;
    }
}

/* A hunter: an attack run (in to tune.hunter_range from the craft, a burst
 * of bolts), then a rest pulling away, then again. */
static void step_hunter(Enemies *e, Enemy *n, const Land *land, Vec3 craft, bool craft_alive, float dt, EnemyReport *report)
{
    const Vec3 to = wrapped_to(n->pos, craft);
    const float flat = SDL_max(1.0f, SDL_sqrtf(to.x * to.x + to.z * to.z));
    Vec3 want;
    if (n->rest > 0.0f) {   /* pulling away: straight off, climbing */
        n->rest -= dt;
        want = vec3(-to.x / flat * tune.hunter_speed, tune.hunter_speed * 0.15f, -to.z / flat * tune.hunter_speed);
        if (n->rest <= 0.0f) n->burst = tune.hunter_burst;
    } else {
        /* Where it wants to be: on the line to the craft, tune.hunter_range short of it, a little off its height. */
        const Vec3 hold = vec3(to.x - to.x / flat * tune.hunter_range, to.y + tune.hunter_above, to.z - to.z / flat * tune.hunter_range);
        want = vec3_scale(hold, 1.5f);
    }
    const float len = vec3_length(want);
    if (len > tune.hunter_speed) want = vec3_scale(want, tune.hunter_speed / len);
    n->vel = vec3_add(n->vel, vec3_scale(vec3_sub(want, n->vel), SDL_min(1.0f, tune.hunter_agility * dt)));
    n->pos = vec3_add(n->pos, vec3_scale(n->vel, dt));
    n->pos.x = wrap_floor(n->pos.x, land_world_size());
    n->pos.z = wrap_floor(n->pos.z, land_world_size());
    n->pos.y = SDL_max(n->pos.y, land_height_at(land, n->pos.x, n->pos.z) + tune.seeder_height);   /* never into the ground */
    n->heading = SDL_atan2f(to.x, to.z);
    n->timer -= dt;
    if (n->rest > 0.0f || n->timer > 0.0f || !craft_alive || vec3_length(to) > tune.hunter_fire_range) return;
    n->timer = tune.hunter_fire_time;
    fire_bolt(e, n->pos, craft, report);
    if (--n->burst <= 0) n->rest = tune.hunter_rest;   /* the run is over: away for a while */
}

/* The nearest point of segment a-b to point p, as a distance. Not the
 * engine's segment3_point_distance (physics/collide3d.h): that one returns
 * the ends exactly and treats a segment shorter than TINY as a point, so
 * its answers differ from this one's in the last bit; this keeps the
 * game's hits as they were. */
static float segment_distance(Vec3 a, Vec3 b, Vec3 p)
{
    const Vec3 ab = vec3_sub(b, a);
    const float len2 = vec3_dot(ab, ab);
    const float t = len2 > 0.0f ? SDL_clamp(vec3_dot(vec3_sub(p, a), ab) / len2, 0.0f, 1.0f) : 0.0f;
    return vec3_length(vec3_sub(p, vec3_add(a, vec3_scale(ab, t))));
}

static void step_bolts(Enemies *e, const Land *land, Vec3 craft, bool craft_alive, float dt, EnemyReport *report)
{
    for (int b = 0; b < BOLT_MAX; b++) {
        Bolt *bolt = &e->bolts[b];
        if (!bolt->active) continue;
        bolt->prev_pos = bolt->pos;
        const Vec3 next = vec3_add(bolt->pos, vec3_scale(bolt->vel, dt));
        if (craft_alive) {
            const Vec3 near = enemies_near_copy(craft, bolt->pos);
            if (segment_distance(bolt->pos, next, near) < tune.bolt_hit_radius) {
                report->craft_hit = true;
                bolt->active = false;
                continue;
            }
        }
        bolt->pos = vec3(wrap_floor(next.x, land_world_size()), next.y, wrap_floor(next.z, land_world_size()));
        bolt->prev_pos = vec3_sub(bolt->pos, vec3_scale(bolt->vel, dt));   /* (kept beside it across the wrap) */
        bolt->life -= dt;
        if (bolt->life <= 0.0f || bolt->pos.y < land_height_at(land, bolt->pos.x, bolt->pos.z)) bolt->active = false;
    }
}

void enemies_step(Enemies *e, const Land *land, Blight *blight, Rng *rng, Vec3 craft, bool craft_alive, float dt,
                  EnemyReport *report)
{
    *report = (EnemyReport){ 0 };
    for (int i = 0; i < ENEMY_MAX; i++) {
        Enemy *n = &e->items[i];
        if (!n->active || n->kind == ENEMY_GUARDIAN) continue;   /* a guardian moves itself (game/guardians.c) */
        n->prev_pos = n->pos;
        n->age += dt;
        if (n->kind == ENEMY_SEEDER) step_seeder(n, land, blight, rng, dt, report);
        else step_hunter(e, n, land, craft, craft_alive, dt, report);
        /* Across the wrap, last tick's place is kept beside the new one. */
        n->prev_pos = vec3_sub(n->pos, wrapped_to(n->prev_pos, n->pos));
    }
    step_bolts(e, land, craft, craft_alive, dt, report);
}

int enemies_hit_by(const Enemies *e, Vec3 from, Vec3 to)
{
    int best = -1;
    float best_d = 0.0f;
    for (int i = 0; i < ENEMY_MAX; i++) {
        const Enemy *n = &e->items[i];
        if (!n->active || n->hidden) continue;
        const float kind_reach = n->kind == ENEMY_SEEDER ? tune.seeder_hit_radius : tune.hunter_hit_radius;
        const float reach = n->radius > 0.0f ? n->radius : kind_reach;
        const float d = segment_distance(from, to, enemies_near_copy(n->pos, from));
        if (d < reach && (best < 0 || d < best_d)) {
            best = i;
            best_d = d;
        }
    }
    return best;
}

bool enemies_fire(Enemies *e, Vec3 from, Vec3 dir, float speed)
{
    for (int b = 0; b < BOLT_MAX; b++) {
        Bolt *bolt = &e->bolts[b];
        if (bolt->active) continue;
        const Vec3 v = vec3_scale(vec3_normalise(dir, vec3(0.0f, -1.0f, 0.0f)), speed);
        *bolt = (Bolt){ .pos = from, .prev_pos = from, .vel = v, .life = tune.bolt_life, .active = true };
        return true;
    }
    return false;
}

void enemies_end_attack(Enemies *e)
{
    for (int i = 0; i < ENEMY_MAX; i++) {
        if (e->items[i].kind == ENEMY_HUNTER) e->items[i].active = false;
    }
    for (int b = 0; b < BOLT_MAX; b++) e->bolts[b].active = false;
    e->hunter_timer = tune.hunter_spawn_time;
}
