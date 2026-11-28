/* =============================================================================
 * game/weapons.c: firing the five weapons, what their shots do, and crates
 *
 * The World's part of game/arsenal.h and game/pickups.h, in its own file
 * (world.c holds the flight, the blight and the sectors):
 *   - choosing a weapon (NEXT / PREVIOUS, the number keys, the wheel);
 *   - firing the one in hand: PULSE, SCATTER and MORTAR shots fall, a
 *     LANCE is a beam that strikes at once along a straight line, SEEKERs
 *     turn after the locked target;
 *   - what lands: blight cleaned (a MORTAR's burst wide), trees burnt,
 *     enemies brought down (and the crates they leave);
 *   - the crates: supply at a sector's start, collected by flying through.
 * Like world.c, a pure function of the World and the input.
 * ============================================================================= */

#include "game/weapons.h"
#include "game/guardians.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"
#include "game/ground.h"

/* The effects' colours (as in world.c). */
static const Color FX_FLAME = { 1.0f, 0.55f, 0.15f, 1.0f };
static const Color FX_SPORE = { 1.0f, 0.2f, 0.35f, 1.0f };
static const Color FX_LANCE = { 0.6f, 0.95f, 1.0f, 1.0f };
static const Color FX_SMOKE = { 0.3f, 0.3f, 0.35f, 0.45f };

/* ---- what lands --------------------------------------------------------- */

static void clean_at(World *w, Vec3 at, int radius)
{
    const int cleaned = blight_clean(&w->blight, at.x, at.z, radius);
    if (cleaned <= 0) return;
    particles3_motes(&w->effects3, at, FX_SPORE, tune.fx_mote_size, SDL_min(cleaned, tune.fx_motes_max));
    world_emit(w, EVT_BLIGHT_CLEARED, cleaned);
    world_add_score(w, tune.score_blight_tile * cleaned);
}

static void burn_tree(World *w, int n)
{
    Tree *t = &w->trees.items[n];
    if (!t->active || !t->blighted) return;
    t->active = false;
    particles3_explosion(&w->effects3, vec3_add(t->base, vec3(0.0f, tune.fx_explosion_size, 0.0f)), FX_FLAME, tune.fx_explosion_size * 0.6f, tune.fx_explosion_sparks / 2);
    blight_clean(&w->blight, t->base.x, t->base.z, 0);
    world_emit(w, EVT_TREE_BURNED, 0);
    world_add_score(w, tune.score_tree_burned);
}

/* A weapon that ran short: an ammo crate for any but the pulse. */
static WeaponId random_ammo_weapon(World *w)
{
    return (WeaponId)rng_range(&w->rng, WEAPON_SCATTER, WEAPON_COUNT);
}

/* An upgrade: one of the weapons not yet at the top, or any. */
static WeaponId random_upgrade_weapon(World *w)
{
    const int start = rng_range(&w->rng, 0, WEAPON_COUNT);
    for (int k = 0; k < WEAPON_COUNT; k++) {
        const int weapon = (start + k) % WEAPON_COUNT;
        if (w->arsenal.level[weapon] < WEAPON_LEVEL_MAX) return (WeaponId)weapon;
    }
    return (WeaponId)start;
}

void weapons_enemy_down(World *w, int i)
{
    Enemy *n = &w->enemies.items[i];
    if (!n->active) return;
    n->active = false;
    particles3_explosion(&w->effects3, n->pos, n->kind == ENEMY_SEEDER ? FX_SPORE : FX_FLAME, tune.fx_explosion_size, tune.fx_explosion_sparks);
    world_add_score(w, n->kind == ENEMY_SEEDER ? tune.score_seeder : tune.score_hunter);
    world_emit(w, EVT_ENEMY_DOWN, (int)n->kind);
    /* What it leaves: a hunter an upgrade, a seeder (often) ammo. */
    if (n->kind == ENEMY_HUNTER) pickups_drop(&w->pickups, PICKUP_UPGRADE, random_upgrade_weapon(w), n->pos, false);
    else if (rng_float01(&w->rng) < tune.drop_seeder_chance) pickups_drop(&w->pickups, PICKUP_AMMO, random_ammo_weapon(w), n->pos, false);
}

/* A mortar's burst: a wide circle cleaned, blighted trees in it burnt, enemies near it caught. */
static void burst(World *w, Vec3 at)
{
    const int radius = tune.mortar_radius + w->arsenal.level[WEAPON_MORTAR] - 1;
    clean_at(w, at, radius);
    const float reach = ((float)radius + 0.5f) * tune.land_tile_size;
    for (int n = 0; n < w->trees.count; n++) {
        const Vec3 d = vec3_sub(enemies_near_copy(w->trees.items[n].base, at), at);
        if (SDL_fabsf(d.x) <= reach && SDL_fabsf(d.z) <= reach) burn_tree(w, n);
    }
    for (int i = 0; i < ENEMY_MAX; i++) {
        const Enemy *e = &w->enemies.items[i];
        if (!e->active || vec3_length(vec3_sub(enemies_near_copy(e->pos, at), at)) >= tune.mortar_blast) continue;
        if (!guardian_struck(w, i, WEAPON_MORTAR)) weapons_enemy_down(w, i);   /* (a guardian takes a strike instead) */
    }
    ground_burst(w, at);   /* growths and turrets in it (game/ground.h) */
    particles3_explosion(&w->effects3, vec3_add(at, vec3(0.0f, 30.0f, 0.0f)), FX_FLAME, tune.fx_explosion_size * 1.6f, tune.fx_explosion_sparks);
    world_emit(w, EVT_MORTAR_BURST, 0);
}

/* ---- the shots in flight ------------------------------------------------- */

/* Shots that pass an enemy this tick bring it down (before they move on). */
static void shoot_enemies(World *w, float dt)
{
    for (int s = 0; s < SHOT_MAX; s++) {
        Shot *shot = &w->shots[s];
        if (!shot->active) continue;
        const int hit = enemies_hit_by(&w->enemies, shot->pos, vec3_add(shot->pos, vec3_scale(shot->vel, dt)));
        if (hit < 0) continue;
        shot->active = false;
        if (shot->weapon == WEAPON_MORTAR) burst(w, shot->pos);
        else if (!guardian_struck(w, hit, shot->weapon)) weapons_enemy_down(w, hit);
    }
}

/* Seekers turn towards their target (at most tune.seeker_turn a second) and trail smoke. */
static void steer_seekers(World *w, float dt)
{
    for (int s = 0; s < SHOT_MAX; s++) {
        Shot *shot = &w->shots[s];
        if (!shot->active || shot->weapon != WEAPON_SEEKER) continue;
        particles3_exhaust(&w->effects3, shot->pos, vec3_scale(shot->vel, -1.0f / tune.seeker_speed), 60.0f, FX_SMOKE, 9.0f, 1.0f);
        if (shot->target < 0 || !w->enemies.items[shot->target].active) continue;
        const Vec3 want = vec3_normalise(vec3_sub(enemies_near_copy(w->enemies.items[shot->target].pos, shot->pos), shot->pos), vec3(0.0f, 0.0f, 1.0f));
        const Vec3 now = vec3_normalise(shot->vel, want);
        const float turn = SDL_min(1.0f, tune.seeker_turn * dt);
        shot->vel = vec3_scale(vec3_normalise(vec3_add(now, vec3_scale(vec3_sub(want, now), turn)), want), tune.seeker_speed);
    }
}

void weapons_update_shots(World *w, float dt)
{
    steer_seekers(w, dt);
    shoot_enemies(w, dt);
    ground_shoot(w, dt);   /* growths and turrets (game/ground.h) */
    if (w->beam_time > 0.0f) w->beam_time -= dt;
    if (w->muzzle_flash > 0.0f) w->muzzle_flash -= dt;
    ShotHit hits[SHOT_HITS_MAX];
    const int n = shots_step(w->shots, &w->land, &w->trees, dt, hits);
    for (int k = 0; k < n; k++) {
        const ShotHit *h = &hits[k];
        if (h->weapon == WEAPON_MORTAR) burst(w, h->at);
        else if (h->kind == SHOT_HIT_GROUND) clean_at(w, h->at, h->weapon == WEAPON_SCATTER ? 0 : tune.shot_clean_radius);
        else if (h->tree >= 0) burn_tree(w, h->tree);
    }
}

/* ---- firing --------------------------------------------------------------- */

/* The LANCE: a straight beam from the guns. It strikes the first enemy on
 * its line, or the ground (cleaning there), or reaches its range. */
static void fire_lance(World *w, Vec3 from, Vec3 dir)
{
    enum { STEPS = 64 };
    const float step = tune.lance_range / (float)STEPS;
    Vec3 at = from;
    bool ground = false;
    for (int k = 0; k < STEPS; k++) {
        const Vec3 next = vec3_add(at, vec3_scale(dir, step));
        const int hit = enemies_hit_by(&w->enemies, at, next);
        if (hit >= 0) {
            at = enemies_near_copy(w->enemies.items[hit].pos, at);
            if (!guardian_struck(w, hit, WEAPON_LANCE)) weapons_enemy_down(w, hit);
            break;
        }
        if (ground_beam(w, at, next, &at)) break;   /* a growth or a turret on its line */
        at = next;
        if (at.y <= land_height_at(&w->land, at.x, at.z)) {
            at.y = land_height_at(&w->land, at.x, at.z);
            ground = true;
            break;
        }
    }
    if (ground) clean_at(w, at, w->arsenal.level[WEAPON_LANCE] - 1);
    w->beam_from = from;
    w->beam_to = at;
    w->beam_time = tune.lance_show_time;
    particles3_explosion(&w->effects3, at, FX_LANCE, tune.fx_explosion_size * 0.35f, 10);
}

/* The way to fire 'weapon' from 'from': the guns' own way, turned onto the
 * weapon's own solution for the locked target when TARGET LOCK is on AUTO
 * and the turn is within the difficulty's and the weapon's share (game/lock.h). */
static Vec3 aimed(const World *w, WeaponId weapon, Vec3 from, Vec3 gun)
{
    if (w->lock_mode != LOCK_AUTO) return gun;
    return lock_weapon_direction(&w->lock, &w->enemies, weapon, from, w->craft.vel, gun, lock_assist_radians(w->difficulty, weapon));
}

/* One trigger pull of 'weapon' from 'from' along the guns 'gun'. */
static void pull_trigger(World *w, WeaponId weapon, Vec3 from, Vec3 gun)
{
    const Craft *c = &w->craft;
    const int level = w->arsenal.level[weapon];
    switch (weapon) {
    case WEAPON_PULSE: {
        const Vec3 v = vec3_add(c->vel, vec3_scale(aimed(w, WEAPON_PULSE, from, gun), tune.shot_speed));
        if (level < WEAPON_LEVEL_MAX) {
            shots_fire(w->shots, from, v);
        } else {   /* level 3: two shots side by side */
            const Vec3 side = vec3_scale(vec3_normalise(vec3_cross(vec3(0.0f, 1.0f, 0.0f), gun), vec3(1.0f, 0.0f, 0.0f)), tune.pulse_twin_gap * 0.5f);
            shots_fire(w->shots, vec3_add(from, side), v);
            shots_fire(w->shots, vec3_sub(from, side), v);
        }
        break;
    }
    case WEAPON_SCATTER: {
        const Vec3 base = aimed(w, WEAPON_SCATTER, from, gun);   /* the spread's centre on the solution */
        const float spread = tune.scatter_spread_degrees * SDL_PI_F / 180.0f;
        for (int k = 0; k < tune.scatter_pellets + 2 * (level - 1); k++) {
            const Vec3 jitter = vec3(rng_float_range(&w->rng, -1.0f, 1.0f), rng_float_range(&w->rng, -1.0f, 1.0f), rng_float_range(&w->rng, -1.0f, 1.0f));
            const Vec3 dir = vec3_normalise(vec3_add(base, vec3_scale(jitter, spread)), base);
            shots_fire_weapon(w->shots, from, vec3_add(c->vel, vec3_scale(dir, tune.shot_speed)), WEAPON_SCATTER, tune.scatter_life, -1);
        }
        particles3_explosion(&w->effects3, from, FX_FLAME, tune.fx_explosion_size * 0.2f, 6);
        break;
    }
    case WEAPON_LANCE: {
        /* Straight, so it aims at the target itself when locked (no fall to allow for). */
        fire_lance(w, from, aimed(w, WEAPON_LANCE, from, gun));
        break;
    }
    case WEAPON_MORTAR:
        /* The slower shell has its own solution: it falls further on the way. */
        shots_fire_weapon(w->shots, from, vec3_add(c->vel, vec3_scale(aimed(w, WEAPON_MORTAR, from, gun), tune.mortar_speed)), WEAPON_MORTAR,
                          tune.mortar_life, -1);
        particles3_explosion(&w->effects3, from, FX_FLAME, tune.fx_explosion_size * 0.3f, 8);
        break;
    case WEAPON_SEEKER: {
        const int target = w->lock.target;
        const Vec3 base = aimed(w, WEAPON_SEEKER, from, gun);   /* launched towards a locked target: less to turn */
        for (int k = 0; k < level; k++) {   /* a salvo, fanned a little */
            const float fan = ((float)k - (float)(level - 1) * 0.5f) * 0.25f;
            const Vec3 side = vec3_normalise(vec3_cross(vec3(0.0f, 1.0f, 0.0f), base), vec3(1.0f, 0.0f, 0.0f));
            const Vec3 dir = vec3_normalise(vec3_add(base, vec3_add(vec3_scale(side, fan), vec3(0.0f, 0.15f, 0.0f))), base);
            shots_fire_weapon(w->shots, from, vec3_scale(dir, tune.seeker_speed), WEAPON_SEEKER, tune.seeker_life, target);
        }
        break;
    }
    case WEAPON_COUNT:
        break;
    }
}

void weapons_fire(World *w, const Input *in, float dt)
{
    if (w->fire_cooldown > 0.0f) w->fire_cooldown -= dt;
    if (!input_down(in, ACTION_FIRE) || w->fire_cooldown > 0.0f || !w->alive) return;
    const WeaponId weapon = w->arsenal.selected;
    const Vec3 gun = world_gun_direction(w->cam_yaw, w->aim_pitch);
    const Vec3 from = vec3_add(w->craft.pos, vec3_scale(gun, tune.shot_muzzle));
    pull_trigger(w, weapon, from, gun);
    w->fire_cooldown = arsenal_cooldown(&w->arsenal, weapon);
    w->muzzle_flash = 0.08f;
    world_emit(w, EVT_SHOT_FIRED, (int)weapon);
    if (arsenal_spend(&w->arsenal)) world_emit(w, EVT_WEAPON_EMPTY, (int)weapon);
}

void weapons_choose(World *w, const Input *in)
{
    const WeaponId before = w->arsenal.selected;
    static const Action KEYS[WEAPON_COUNT] = { ACTION_WEAPON_1, ACTION_WEAPON_2, ACTION_WEAPON_3, ACTION_WEAPON_4, ACTION_WEAPON_5 };
    for (int k = 0; k < WEAPON_COUNT; k++) {
        if (input_pressed(in, KEYS[k])) arsenal_select(&w->arsenal, (WeaponId)k);
    }
    if (input_pressed(in, ACTION_NEXT_WEAPON)) arsenal_cycle(&w->arsenal, +1);   /* (the wheel, a notch down, too: game/actions.def) */
    if (input_pressed(in, ACTION_PREV_WEAPON)) arsenal_cycle(&w->arsenal, -1);
    if (w->arsenal.selected != (int)before) world_emit(w, EVT_WEAPON_SWITCH, w->arsenal.selected);
}

/* ---- crates ------------------------------------------------------------------- */

void weapons_sector_start(World *w)
{
    pickups_clear(&w->pickups);
    const float tile = tune.land_tile_size;
    for (int p = 1; p < w->land.pad_count; p++) {   /* every outpost (pad 0 is home) */
        for (int k = 0; k < tune.supply_per_outpost; k++) {
            const float x = (float)w->land.pads_i[p] * tile + (float)k * tile, z = (float)w->land.pads_j[p] * tile;
            pickups_drop(&w->pickups, PICKUP_AMMO, random_ammo_weapon(w), vec3(x, land_height_at(&w->land, x, z) + tune.pickup_height, z), true);
        }
    }
}

void weapons_update_pickups(World *w, float dt)
{
    pickups_step(&w->pickups, &w->land, dt);
    if (!w->alive) return;
    const int got = pickups_touching(&w->pickups, w->craft.pos);
    if (got < 0) return;
    Pickup *c = &w->pickups.items[got];
    c->active = false;
    particles3_motes(&w->effects3, c->pos, weapon_color(c->weapon), tune.fx_mote_size, 10);
    if (c->kind == PICKUP_UPGRADE && arsenal_upgrade(&w->arsenal, c->weapon)) {
        world_emit(w, EVT_WEAPON_UPGRADE, (int)c->weapon);
        return;
    }
    /* Ammo (or an upgrade for a weapon at the top: a full crate of ammo instead). */
    arsenal_add_ammo(&w->arsenal, c->weapon, tune.weapon_crate_ammo[c->weapon] * (c->kind == PICKUP_UPGRADE ? 2 : 1));
    world_emit(w, EVT_WEAPON_PICKUP, (int)c->weapon);
}

Color weapon_color(WeaponId weapon)
{
    static const Color COLORS[WEAPON_COUNT] = {
        { 0.3f, 1.0f, 0.6f, 1.0f },    /* PULSE: the craft's green */
        { 1.0f, 0.75f, 0.2f, 1.0f },   /* SCATTER: amber */
        { 0.5f, 0.9f, 1.0f, 1.0f },    /* LANCE: ice blue */
        { 1.0f, 0.45f, 0.15f, 1.0f },  /* MORTAR: orange */
        { 1.0f, 0.3f, 0.9f, 1.0f },    /* SEEKER: magenta */
    };
    return (weapon >= 0 && weapon < WEAPON_COUNT) ? COLORS[weapon] : COLORS[0];
}
