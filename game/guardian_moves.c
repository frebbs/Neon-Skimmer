/* =============================================================================
 * game/guardian_moves.c: how each world's guardian moves and attacks (see
 * guardians.h)
 *
 * One function per guardian, called every tick of the fight with its Enemy
 * (its place, speed, heading) and a GuardianWorld (what it may read and
 * change: the enemy pool for bolts and broods, the blight for groves, the
 * land, the rules' random numbers, the craft). Like enemies.c it only MOVES
 * things and reports what happened; guardians.c turns the report into
 * events and crashes. Every number is tuning (tune.guardian_*, hive_*,
 * ram_*, serpent_*, bastion_*, mother_*), most of them one column per world.
 *
 * Positions wrap round the world like everything else: the craft in the
 * GuardianWorld is already its copy nearest the guardian, and a point the
 * guardian heads for may lie past the edge until the guardian is moved
 * back inside (wrap_xz).
 * ============================================================================= */

#include "game/guardians.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"
#include "physics/wrap.h"   /* the world wraps: wrap_floor */

static const float DEG = SDL_PI_F / 180.0f;

/* ---- small helpers ------------------------------------------------------- */

static void wrap_xz(Vec3 *p)
{
    const float size = land_world_size();
    p->x = wrap_floor(p->x, size);
    p->z = wrap_floor(p->z, size);
}

/* From 'a' to 'b', the short way round the world. */
static Vec3 wrapped_to(Vec3 a, Vec3 b)
{
    return vec3_sub(enemies_near_copy(b, a), a);
}

static float ground(const GuardianWorld *gw, Vec3 p)
{
    return land_height_at(gw->land, p.x, p.z);
}

/* The velocity eases towards 'want' (no faster than 'top') at 'agility'
 * per second, and the guardian moves by it. */
static void fly(Enemy *n, Vec3 want, float top, float agility, float dt)
{
    const float len = vec3_length(want);
    if (len > top) want = vec3_scale(want, top / len);
    n->vel = vec3_add(n->vel, vec3_scale(vec3_sub(want, n->vel), SDL_min(1.0f, agility * dt)));
    n->pos = vec3_add(n->pos, vec3_scale(n->vel, dt));
}

/* Never lower than 'clear' over the ground under it. */
static void keep_above(Enemy *n, const GuardianWorld *gw, float clear)
{
    const float floor = ground(gw, n->pos) + clear;
    if (n->pos.y < floor) {
        n->pos.y = floor;
        n->vel.y = SDL_max(n->vel.y, 0.0f);
    }
}

/* A point 'range' from the craft at 'angle' round it (0 = north of it),
 * 'height' over the ground there. */
static Vec3 orbit_point(const GuardianWorld *gw, float angle, float range, float height)
{
    Vec3 p = vec3_add(gw->craft, vec3(SDL_sinf(angle) * range, 0.0f, SDL_cosf(angle) * range));
    p.y = ground(gw, p) + height;
    return p;
}

/* The angle round the craft that the guardian is at now. */
static float angle_from_craft(const Enemy *n, const GuardianWorld *gw)
{
    const Vec3 d = vec3_sub(n->pos, gw->craft);
    return SDL_atan2f(d.x, d.z);
}

/* Where the craft will be when a straight bolt from 'from' at 'speed' gets there. */
static Vec3 lead(const GuardianWorld *gw, Vec3 from, float speed)
{
    const float t = vec3_length(vec3_sub(gw->craft, from)) / SDL_max(speed, 1.0f);
    return vec3_add(gw->craft, vec3_scale(gw->craft_vel, t));
}

/* 'count' bolts from 'from' in a fan round the way to 'at', tune.guardian_fan_degrees
 * apart; with 'ring', spread evenly all the way round instead. How many left. */
static int fan(const GuardianWorld *gw, Vec3 from, Vec3 at, int count, float speed, bool ring)
{
    const Vec3 to = vec3_sub(at, from);
    const float yaw = SDL_atan2f(to.x, to.z);
    const float pitch = SDL_atan2f(to.y, SDL_max(SDL_sqrtf(to.x * to.x + to.z * to.z), 1.0f));
    const float step = ring ? 2.0f * SDL_PI_F / (float)SDL_max(count, 1) : tune.guardian_fan_degrees * DEG;
    int fired = 0;
    for (int k = 0; k < count; k++) {
        const float a = yaw + (ring ? (float)k : (float)k - (float)(count - 1) * 0.5f) * step;
        const Vec3 dir = vec3(SDL_sinf(a) * SDL_cosf(pitch), SDL_sinf(pitch), SDL_cosf(a) * SDL_cosf(pitch));
        fired += enemies_fire(gw->enemies, from, dir, speed);
    }
    return fired;
}

/* Its attack when its timer comes round, with the craft near enough: a fan
 * at where the craft will be (or a ring round it). */
static void attack(Guardian *g, const Enemy *n, const GuardianWorld *gw, float dt, bool ring, GuardianReport *report)
{
    g->fire_timer -= dt;
    if (g->fire_timer > 0.0f) return;
    g->fire_timer = tune.guardian_fire_time[g->realm];
    if (!gw->craft_alive || vec3_length(vec3_sub(gw->craft, n->pos)) > tune.guardian_fire_range) return;
    const float speed = tune.guardian_bolt_speed[g->realm];
    report->fired += fan(gw, n->pos, lead(gw, n->pos, speed), tune.guardian_bolts[g->realm], speed, ring);
}

/* ---- VERDANT: THE BROODHIVE ------------------------------------------------- */

/* Blight on every tile within tune.hive_grove_radius of the hive's ground. */
static void plant_grove(const Enemy *n, const GuardianWorld *gw, GuardianReport *report)
{
    const int ci = (int)SDL_floorf(n->pos.x / tune.land_tile_size), cj = (int)SDL_floorf(n->pos.z / tune.land_tile_size);
    const int r = tune.hive_grove_radius;
    for (int dj = -r; dj <= r; dj++) {
        for (int di = -r; di <= r; di++) {
            if (di * di + dj * dj > r * r + r) continue;   /* a round patch, not a square */
            if (spread_take(&gw->blight->grid, land_wrap(ci + di), land_wrap(cj + dj))) report->seeded++;
        }
    }
    if (report->seeded > 0) report->seeded_at = vec3(n->pos.x, ground(gw, n->pos), n->pos.z);
}

static void hive(Guardian *g, Enemy *n, const GuardianWorld *gw, float dt, GuardianReport *report)
{
    const RealmId r = g->realm;
    g->orbit += tune.guardian_orbit_rate * dt;
    const Vec3 p = orbit_point(gw, g->orbit, tune.guardian_range[r], tune.guardian_height[r]);
    fly(n, vec3_scale(vec3_sub(p, n->pos), 0.8f), tune.guardian_speed[r], 1.5f, dt);
    keep_above(n, gw, tune.guardian_height[r] * 0.5f);
    n->heading += 0.4f * dt;   /* it turns slowly as it drifts */
    g->mode_time += dt;
    if (g->mode_time >= tune.hive_grove_time) {
        g->mode_time = 0.0f;
        plant_grove(n, gw, report);
    }
    g->brood_timer -= dt;
    if (g->brood_timer <= 0.0f) {
        g->brood_timer = tune.hive_brood_time;
        const Vec3 at = vec3(n->pos.x, ground(gw, n->pos) + tune.seeder_height, n->pos.z);
        if (enemies_alive(gw->enemies, ENEMY_SEEDER) < tune.hive_brood_max && enemies_spawn(gw->enemies, ENEMY_SEEDER, at, n->heading)) {
            report->seeders++;
        }
    }
    attack(g, n, gw, dt, false, report);
}

/* ---- DUNES: THE DUNE RAM ----------------------------------------------------- */

static void ram(Guardian *g, Enemy *n, const GuardianWorld *gw, float dt, GuardianReport *report)
{
    const RealmId r = g->realm;
    g->mode_time += dt;
    const Vec3 to = vec3_sub(gw->craft, n->pos);
    switch (g->mode) {
    case GMODE_REAR:   /* it slows and turns to face the craft: the warning */
        fly(n, vec3(0.0f, 0.0f, 0.0f), tune.guardian_speed[r], 3.0f, dt);
        n->heading = SDL_atan2f(to.x, to.z);
        if (g->mode_time >= tune.ram_rear_time) {
            g->mode = GMODE_CHARGE;
            g->mode_time = 0.0f;
            g->dir = vec3_normalise(to, vec3(0.0f, 0.0f, 1.0f));   /* at where the craft is now: a craft that moves slips it */
            g->goal = gw->craft;
        }
        break;
    case GMODE_CHARGE: {
        n->vel = vec3_scale(g->dir, tune.ram_charge_speed);
        n->pos = vec3_add(n->pos, vec3_scale(n->vel, dt));
        n->heading = SDL_atan2f(g->dir.x, g->dir.z);
        /* Over: its time is up, or it is well past where the craft was. */
        const float past = -vec3_dot(vec3_sub(g->goal, n->pos), g->dir);
        if (g->mode_time >= tune.ram_charge_time || past > tune.guardian_range[r] * 0.5f) {
            g->mode = GMODE_CIRCLE;
            g->mode_time = 0.0f;
            g->orbit = angle_from_craft(n, gw);
            if (gw->craft_alive && vec3_length(to) < tune.guardian_fire_range) {   /* a parting fan of bolts */
                const float speed = tune.guardian_bolt_speed[r];
                report->fired += fan(gw, n->pos, lead(gw, n->pos, speed), tune.guardian_bolts[r], speed, false);
            }
        }
        break;
    }
    default: {   /* wheeling round the craft, low over the sand */
        g->orbit += tune.guardian_orbit_rate * 2.0f * dt;
        const Vec3 p = orbit_point(gw, g->orbit, tune.guardian_range[r], tune.guardian_height[r]);
        fly(n, vec3_scale(vec3_sub(p, n->pos), 1.2f), tune.guardian_speed[r], 2.0f, dt);
        if (vec3_length(n->vel) > 1.0f) n->heading = SDL_atan2f(n->vel.x, n->vel.z);
        if (g->mode_time >= tune.ram_circle_time) {
            g->mode = GMODE_REAR;
            g->mode_time = 0.0f;
        }
        break;
    }
    }
    keep_above(n, gw, tune.guardian_height[r] * 0.5f);
}

/* ---- REEF: THE TIDE SERPENT -------------------------------------------------- */

/* The next leap: from 'range' off one side of the craft to as far off the
 * other, passing tune.serpent_offset to its side, both ends under the waves. */
static void plan_leap(Guardian *g, const GuardianWorld *gw)
{
    const float a = rng_float01(gw->rng) * 2.0f * SDL_PI_F;
    const float side = rng_float01(gw->rng) < 0.5f ? -1.0f : 1.0f;
    const Vec3 d = vec3(SDL_sinf(a), 0.0f, SDL_cosf(a)), across = vec3(d.z * side, 0.0f, -d.x * side);
    const float range = tune.guardian_range[g->realm];
    g->from = vec3_add(gw->craft, vec3_add(vec3_scale(d, range), vec3_scale(across, tune.serpent_offset)));
    g->goal = vec3_add(gw->craft, vec3_add(vec3_scale(d, -range), vec3_scale(across, tune.serpent_offset)));
    g->from.y = ground(gw, g->from) - tune.serpent_depth;
    g->goal.y = ground(gw, g->goal) - tune.serpent_depth;
}

/* The body follows where the head has been, a segment every tune.serpent_segment_time seconds. */
static void step_body(Guardian *g, const Enemy *n, float dt)
{
    g->trail_timer -= dt;
    if (g->trail_timer > 0.0f) return;
    g->trail_timer = tune.serpent_segment_time;
    for (int k = GUARDIAN_TRAIL - 1; k > 0; k--) g->trail[k] = g->trail[k - 1];
    g->trail[0] = n->pos;
}

/* True if a segment of the body out of the waves touches the craft. */
static bool body_touches(const Guardian *g, const GuardianWorld *gw)
{
    for (int k = 0; k < GUARDIAN_TRAIL; k++) {
        const Vec3 s = enemies_near_copy(g->trail[k], gw->craft);
        if (s.y > ground(gw, s) && vec3_length(vec3_sub(s, gw->craft)) < tune.serpent_body_radius) return true;
    }
    return false;
}

static void serpent(Guardian *g, Enemy *n, const GuardianWorld *gw, float dt, GuardianReport *report)
{
    const RealmId r = g->realm;
    const Vec3 before = n->pos;
    g->mode_time += dt;
    if (g->mode == GMODE_LEAP) {
        const float t = SDL_min(g->mode_time / tune.serpent_leap_time, 1.0f);
        const Vec3 base = vec3_lerp(g->from, g->goal, t);
        const float peak = gw->craft.y + tune.serpent_peak;
        n->pos = vec3(base.x, base.y + (peak - (g->from.y + g->goal.y) * 0.5f) * 4.0f * t * (1.0f - t), base.z);
        if (t >= 0.5f && !g->fired) {   /* at the top of the leap it spits at the craft */
            g->fired = true;
            if (gw->craft_alive && vec3_length(vec3_sub(gw->craft, n->pos)) < tune.guardian_fire_range) {
                const float speed = tune.guardian_bolt_speed[r];
                report->fired += fan(gw, n->pos, lead(gw, n->pos, speed), tune.guardian_bolts[r], speed, false);
            }
        }
        if (t >= 1.0f) {   /* back under: it swims on to the next leap */
            g->mode = GMODE_UNDER;
            g->mode_time = 0.0f;
            g->dir = n->pos;   /* (where it dived) */
            plan_leap(g, gw);
        }
    } else {
        const float t = SDL_min(g->mode_time / tune.serpent_under_time, 1.0f);
        n->pos = vec3_lerp(g->dir, enemies_near_copy(g->from, g->dir), t);
        n->pos.y = ground(gw, n->pos) - tune.serpent_depth;
        if (t >= 1.0f) {
            g->mode = GMODE_LEAP;
            g->mode_time = 0.0f;
            g->fired = false;
            g->from = n->pos;
            g->goal = enemies_near_copy(g->goal, n->pos);
        }
    }
    n->vel = vec3_scale(wrapped_to(before, n->pos), 1.0f / SDL_max(dt, 1.0e-6f));   /* (for the lock's lead) */
    if (n->vel.x * n->vel.x + n->vel.z * n->vel.z > 1.0f) n->heading = SDL_atan2f(n->vel.x, n->vel.z);
    n->hidden = n->pos.y < ground(gw, n->pos) + 10.0f;
    step_body(g, n, dt);
    if (gw->craft_alive && body_touches(g, gw)) report->rammed = true;
}

/* ---- CRAGS: THE CRAG BASTION ------------------------------------------------- */

/* Its next perch: the highest dry ground of a few places between
 * tune.guardian_range and tune.bastion_far from the craft. */
static void pick_perch(Guardian *g, const Enemy *n, const GuardianWorld *gw)
{
    enum { TRIES = 24 };
    float best = -1.0e9f;
    g->goal = n->pos;
    for (int k = 0; k < TRIES; k++) {
        const float a = rng_float01(gw->rng) * 2.0f * SDL_PI_F;
        const float d = rng_float_range(gw->rng, tune.guardian_range[g->realm], SDL_max(tune.bastion_far, tune.guardian_range[g->realm]));
        Vec3 p = vec3_add(gw->craft, vec3(SDL_sinf(a) * d, 0.0f, SDL_cosf(a) * d));
        const int i = land_wrap((int)SDL_floorf(p.x / tune.land_tile_size)), j = land_wrap((int)SDL_floorf(p.z / tune.land_tile_size));
        if (land_tile_is_sea(gw->land, i, j)) continue;
        p.y = ground(gw, p);
        if (p.y <= best) continue;
        best = p.y;
        g->goal = vec3(p.x, p.y + tune.guardian_height[g->realm], p.z);
    }
    wrap_xz(&g->goal);
}

static void bastion(Guardian *g, Enemy *n, const GuardianWorld *gw, float dt, GuardianReport *report)
{
    const RealmId r = g->realm;
    g->mode_time += dt;
    const Vec3 to_craft = vec3_sub(gw->craft, n->pos);
    if (g->mode == GMODE_PERCH) {   /* on its peak: still, turning its guns, firing */
        n->vel = vec3(0.0f, 0.0f, 0.0f);
        n->heading = SDL_atan2f(to_craft.x, to_craft.z);
        attack(g, n, gw, dt, false, report);
        if (g->mode_time >= tune.bastion_perch_time) {
            g->mode = GMODE_HOP;
            g->mode_time = 0.0f;
            pick_perch(g, n, gw);
        }
        return;
    }
    /* Hopping: over the ground (clear of the ridges on the way) to the perch, then down onto it. */
    const Vec3 to = wrapped_to(n->pos, g->goal);
    const float flat = SDL_sqrtf(to.x * to.x + to.z * to.z);
    Vec3 aim = to;
    if (flat > 300.0f) aim.y = SDL_max(g->goal.y, ground(gw, n->pos) + 300.0f) - n->pos.y;
    fly(n, vec3_scale(aim, 2.0f), tune.guardian_speed[r], 2.5f, dt);
    keep_above(n, gw, tune.guardian_height[r]);
    if (flat > 1.0f) n->heading = SDL_atan2f(to.x, to.z);
    if (vec3_length(to) < 40.0f || g->mode_time > 8.0f) {   /* landed (or long enough: it settles where it is) */
        n->pos = g->mode_time > 8.0f ? n->pos : enemies_near_copy(g->goal, n->pos);
        g->mode = GMODE_PERCH;
        g->mode_time = 0.0f;
        g->fire_timer = tune.guardian_fire_time[r] * 0.5f;
    }
}

/* ---- FROST: THE SHARD MOTHER ------------------------------------------------- */

static void mother(Guardian *g, Enemy *n, const GuardianWorld *gw, float dt, GuardianReport *report)
{
    const RealmId r = g->realm;
    g->orbit += tune.guardian_orbit_rate * dt;
    Vec3 p = orbit_point(gw, g->orbit, tune.guardian_range[r], tune.guardian_height[r]);
    p.y = SDL_max(p.y, gw->craft.y + tune.guardian_height[r] * 0.3f);   /* over the craft, always */
    fly(n, vec3_scale(vec3_sub(p, n->pos), 0.8f), tune.guardian_speed[r], 1.2f, dt);
    keep_above(n, gw, tune.guardian_height[r] * 0.5f);
    n->heading += 0.6f * dt;
    g->brood_timer -= dt;
    if (g->brood_timer <= 0.0f) {   /* a shard breaks off: a hunter */
        g->brood_timer = tune.mother_brood_time;
        const Vec3 at = vec3_sub(n->pos, vec3(0.0f, tune.guardian_size[r] * 0.6f, 0.0f));
        if (enemies_alive(gw->enemies, ENEMY_HUNTER) < tune.mother_brood_max && enemies_spawn(gw->enemies, ENEMY_HUNTER, at, n->heading)) {
            report->shards++;
        }
    }
    attack(g, n, gw, dt, true, report);
}

/* ---- the dispatch ------------------------------------------------------------- */

/* Its first tick: where its pattern starts. */
static void start(Guardian *g, const Enemy *n, const GuardianWorld *gw)
{
    g->orbit = angle_from_craft(n, gw);
    for (int k = 0; k < GUARDIAN_TRAIL; k++) g->trail[k] = n->pos;
    switch (g->realm) {
    case REALM_REEF:  g->mode = GMODE_UNDER; g->dir = n->pos; plan_leap(g, gw); break;
    case REALM_CRAGS: g->mode = GMODE_HOP; pick_perch(g, n, gw); break;
    default:          g->mode = GMODE_CIRCLE; break;
    }
}

void guardian_move(Guardian *g, Enemy *n, const GuardianWorld *gw, float dt, GuardianReport *report)
{
    *report = (GuardianReport){ 0 };
    if (g->time <= 0.0f) start(g, n, gw);
    switch (g->realm) {
    case REALM_VERDANT: hive(g, n, gw, dt, report); break;
    case REALM_DUNES:   ram(g, n, gw, dt, report); break;
    case REALM_REEF:    serpent(g, n, gw, dt, report); break;
    case REALM_CRAGS:   bastion(g, n, gw, dt, report); break;
    case REALM_FROST:   mother(g, n, gw, dt, report); break;
    case REALM_COUNT:   return;   /* (not a world: nothing to move) */
    }
    wrap_xz(&n->pos);
    /* Its own body: touching it is a crash (out of the waves). */
    const float reach = tune.guardian_hit_radius[g->realm] * tune.guardian_contact;
    if (gw->craft_alive && !n->hidden && vec3_length(vec3_sub(enemies_near_copy(n->pos, gw->craft), gw->craft)) < reach) report->rammed = true;
}
