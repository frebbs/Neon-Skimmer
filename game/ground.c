/* =============================================================================
 * game/ground.c: the World's part of the things on the ground (see ground.h)
 * ============================================================================= */

#include "game/ground.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"
#include "systems/run.h"   /* run_points */

/* The effects' colours (as in world.c). */
static const Color FX_FLAME = { 1.0f, 0.55f, 0.15f, 1.0f };
static const Color FX_SPORE = { 1.0f, 0.2f, 0.35f, 1.0f };
static const Color FX_FLAK  = { 1.0f, 0.4f, 0.6f, 1.0f };

void ground_sector_start(World *w)
{
    /* Its own randomness, from the land's seed and the sector (CLASSIC's land seed is fixed, so are its sites). */
    structures_clear(&w->structures, w->land_seed * 2654435761u + (Uint64)w->wave);
    /* A campaign mission has its own goal (game/campaign.h): no sites to defend, so none can end it. */
    structures_place_sites(&w->structures, &w->land, &w->trees, &w->blight, w->mode == MODE_CAMPAIGN ? 0 : tune.site_count);
}

/* A site lost: its points, an event, and with every site gone (if the
 * tuning says so) the game. */
static void site_lost(World *w, int n)
{
    const Structure *st = &w->structures.items[n];
    particles3_explosion(&w->effects3, vec3_add(st->base, vec3(0.0f, tune.site_height * 0.5f, 0.0f)), FX_SPORE, tune.fx_explosion_size, tune.fx_explosion_sparks);
    const int cost = run_points(tune.score_site_lost, difficulty_profile(w->difficulty)->score_multiplier);
    w->score = SDL_max(0, w->score - cost);
    const int left = structures_alive(&w->structures, STRUCTURE_SITE);
    world_emit(w, EVT_SITE_LOST, left);
    if (left == 0 && w->structures.sites_placed > 0 && tune.site_all_lost_ends != 0) {
        w->phase = PHASE_GAME_OVER;
        w->phase_time = 0.0f;
        world_emit(w, EVT_GAME_OVER, 2);   /* value 2: the sites were lost (1: the land, 0: the last craft) */
    }
}

/* What the step reported: new structures, new seeders, shells and bursts, sites. */
static void act_on(World *w, const StructureReport *rep)
{
    if (rep->risen[STRUCTURE_GROWTH] > 0) world_emit(w, EVT_GROWTH_UP, rep->risen[STRUCTURE_GROWTH]);
    if (rep->risen[STRUCTURE_FLAK] > 0) world_emit(w, EVT_FLAK_UP, rep->risen[STRUCTURE_FLAK]);
    for (int k = 0; k < rep->launched; k++) {
        const float heading = rng_float01(&w->structures.rng) * 2.0f * SDL_PI_F;
        if (!enemies_spawn(&w->enemies, ENEMY_SEEDER, rep->launch_at[k], heading)) break;
        particles3_motes(&w->effects3, rep->launch_at[k], FX_SPORE, tune.fx_mote_size, 8);
        world_emit(w, EVT_GROWTH_LAUNCH, 0);
    }
    if (rep->fired > 0) world_emit(w, EVT_FLAK_FIRED, rep->fired);
    if (rep->bursts > 0) {
        particles3_explosion(&w->effects3, rep->burst_at, FX_FLAK, tune.flak_burst_radius * 0.5f, 14);
        world_emit(w, EVT_FLAK_BURST, rep->bursts);
    }
    if (rep->sites_hit > 0) world_emit(w, EVT_SITE_HIT, rep->sites_hit);
    if (rep->site_lost >= 0) site_lost(w, rep->site_lost);
}

bool ground_update(World *w, float dt)
{
    const StructureContext ctx = {
        .land = &w->land, .blight = &w->blight,
        .craft = w->craft.pos, .craft_vel = w->craft.vel, .craft_alive = w->alive,
        .craft_safe = w->craft.landed && w->craft.on_pad,
        .wave = w->wave,
        .growth_max = tune.growth_max[w->difficulty], .flak_max = tune.flak_max[w->difficulty],
        .may_launch = enemies_alive(&w->enemies, ENEMY_SEEDER) < tune.growth_seeders_cap,
        .bolts = w->enemies.bolts,
    };
    StructureReport rep;
    structures_step(&w->structures, &ctx, dt, &rep);
    act_on(w, &rep);
    if (!w->alive || w->cheat_immortal) return false;
    /* Solid, as the trees are: the craft's underside inside one is a crash. */
    const Vec3 underside = vec3(w->craft.pos.x, w->craft.pos.y - tune.flight_clearance, w->craft.pos.z);
    return rep.craft_hit || structures_solid_at(&w->structures, underside) >= 0;
}

void ground_damage(World *w, int n, float damage)
{
    Structure *st = &w->structures.items[n];
    if (!st->active || st->kind == STRUCTURE_SITE) return;
    const StructureKind kind = st->kind;
    const Vec3 top = vec3_add(st->base, vec3(0.0f, structure_height(st) * 0.6f, 0.0f));
    if (!structures_damage(&w->structures, n, damage)) {
        particles3_explosion(&w->effects3, top, FX_FLAME, tune.fx_explosion_size * 0.3f, 6);
        world_emit(w, EVT_STRUCTURE_HIT, (int)kind);
        return;
    }
    /* Down: a burst, its points, and (a growth) the blight round its root burnt with it. */
    particles3_explosion(&w->effects3, top, kind == STRUCTURE_GROWTH ? FX_SPORE : FX_FLAME, tune.fx_explosion_size * 1.2f, tune.fx_explosion_sparks);
    if (kind == STRUCTURE_GROWTH) blight_clean(&w->blight, st->base.x, st->base.z, tune.growth_burn_radius);
    world_add_score(w, kind == STRUCTURE_GROWTH ? tune.score_growth : tune.score_flak);
    world_emit(w, EVT_STRUCTURE_DOWN, (int)kind);
}

/* What a shot of 'weapon' takes off a structure. */
static float shot_damage(WeaponId weapon)
{
    return weapon == WEAPON_SCATTER ? tune.scatter_structure_damage : 1.0f;
}

void ground_shoot(World *w, float dt)
{
    for (int s = 0; s < SHOT_MAX; s++) {
        Shot *shot = &w->shots[s];
        if (!shot->active || shot->weapon == WEAPON_MORTAR) continue;
        const int hit = structures_hit_by(&w->structures, shot->pos, vec3_add(shot->pos, vec3_scale(shot->vel, dt)));
        if (hit < 0) continue;
        shot->active = false;
        ground_damage(w, hit, shot_damage(shot->weapon));
    }
}

void ground_burst(World *w, Vec3 at)
{
    for (int n = 0; n < STRUCTURE_MAX; n++) {
        const Structure *st = &w->structures.items[n];
        if (!st->active || st->kind == STRUCTURE_SITE) continue;
        const Vec3 d = vec3_sub(enemies_near_copy(st->base, at), at);
        if (d.x * d.x + d.z * d.z < tune.mortar_blast * tune.mortar_blast) ground_damage(w, n, tune.mortar_structure_damage);
    }
}

bool ground_beam(World *w, Vec3 a, Vec3 b, Vec3 *hit)
{
    const int n = structures_hit_by(&w->structures, a, b);
    if (n < 0) return false;
    const Structure *st = &w->structures.items[n];
    *hit = enemies_near_copy(vec3_add(st->base, vec3(0.0f, structure_height(st) * 0.5f, 0.0f)), a);
    ground_damage(w, n, 1.0f);
    return true;
}

bool ground_holds_sector(const World *w)
{
    return structures_alive(&w->structures, STRUCTURE_GROWTH) > 0;
}

int ground_sector_bonus(const World *w, int bonus)
{
    const Structures *s = &w->structures;
    const float kept = SDL_max(0.0f, 1.0f - tune.site_bonus_share * (float)s->sites_lost);
    return (int)((float)bonus * kept) + tune.score_site_saved * structures_alive(s, STRUCTURE_SITE);
}

void ground_end_sector(World *w)
{
    structures_end_attack(&w->structures);
}

void ground_cheat_clear(World *w)
{
    for (int n = 0; n < STRUCTURE_MAX; n++) {
        Structure *st = &w->structures.items[n];
        if (st->kind != STRUCTURE_SITE) st->active = false;
    }
    structures_end_attack(&w->structures);
}
