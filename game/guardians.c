/* =============================================================================
 * game/guardians.c: a world's guardian in the World (see guardians.h)
 *
 * When it comes, how it is struck and brought down, and what that is worth.
 * Its movement and attacks are in guardian_moves.c; this file turns what
 * they report into events, effects and the crash of a craft that touches
 * it, and keeps the sector open until it is down (guardian_allows_end,
 * asked by world.c before a sector may end).
 * ============================================================================= */

#include "game/guardians.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"
#include "physics/wrap.h"   /* the world wraps: wrap_floor */
#include "game/world.h"

/* 'static const' tables of string literals: built into the program, never
 * changed. The vector font has no apostrophe or comma (a test checks). */
static const char *const NAMES[REALM_COUNT] = {
    [REALM_VERDANT] = "THE BROODHIVE",
    [REALM_DUNES]   = "THE DUNE RAM",
    [REALM_REEF]    = "THE TIDE SERPENT",
    [REALM_CRAGS]   = "THE CRAG BASTION",
    [REALM_FROST]   = "THE SHARD MOTHER",
};
static const char *const LINES[REALM_COUNT] = {
    [REALM_VERDANT] = "IT SOWS THE BLIGHT WHERE IT FLIES",
    [REALM_DUNES]   = "WHEN IT REARS IT CHARGES. GET OUT OF ITS WAY",
    [REALM_REEF]    = "UNDER THE WAVES NO SHOT CAN REACH IT",
    [REALM_CRAGS]   = "IT LEADS ITS SHOTS. NEVER FLY STRAIGHT",
    [REALM_FROST]   = "HER SHARDS HUNT YOU. BRING HER DOWN",
};

static const Color FX_BLAST = { 1.0f, 0.55f, 0.95f, 1.0f };
static const Color FX_FIRE  = { 1.0f, 0.55f, 0.15f, 1.0f };
static const Color FX_SPORE = { 1.0f, 0.2f, 0.35f, 1.0f };

static RealmId valid(RealmId r)
{
    return (r >= 0 && r < REALM_COUNT) ? r : REALM_VERDANT;
}

const char *guardian_name(RealmId realm) { return NAMES[valid(realm)]; }
const char *guardian_line(RealmId realm) { return LINES[valid(realm)]; }

/* How many times round the five worlds sector 'sector' is (0 the first time). */
static int round_of(int sector)
{
    return (SDL_max(sector, 1) - 1) / (realm_sector_count() * REALM_COUNT);
}

int guardian_hit_points(RealmId realm, int difficulty, int sector)
{
    const int d = SDL_clamp(difficulty, 0, DIFFICULTY_COUNT - 1);
    const float hp = (float)tune.guardian_hp[valid(realm)] * tune.guardian_hp_scale[d] * (1.0f + tune.guardian_round_gain * (float)round_of(sector));
    return SDL_max(1, (int)(hp + 0.5f));
}

void guardian_sector_start(Guardian *g, int sector)
{
    SDL_memset(g, 0, sizeof *g);
    g->realm = realm_of_sector(sector);
    g->slot = -1;
    g->state = realm_last_sector(sector) ? GUARDIAN_WAITING : GUARDIAN_NONE;
}

bool guardian_spawn(Guardian *g, Enemies *e, int sector, int difficulty, Vec3 pos)
{
    /* enemies_spawn takes the first free place in the pool: find it first, to know the guardian's index. */
    int slot = -1;
    for (int i = 0; i < ENEMY_MAX && slot < 0; i++) {
        if (!e->items[i].active) slot = i;
    }
    if (slot < 0 || !enemies_spawn(e, ENEMY_GUARDIAN, pos, 0.0f)) return false;
    const RealmId realm = realm_of_sector(sector);
    e->items[slot].radius = tune.guardian_hit_radius[realm];
    SDL_memset(g, 0, sizeof *g);
    g->state = GUARDIAN_FIGHTING;
    g->realm = realm;
    g->slot = slot;
    g->hp = g->hp_max = guardian_hit_points(realm, difficulty, sector);
    g->fire_timer = tune.guardian_fire_time[realm];
    g->brood_timer = realm == REALM_FROST ? tune.mother_brood_time * 0.5f : tune.hive_brood_time;
    return true;
}

/* It comes in ahead of the camera, some way off and above, so the pilot
 * sees it come (the serpent: under the waves there). */
static void arrive(World *w)
{
    const float a = w->cam_yaw + rng_float_range(&w->rng, -0.4f, 0.4f);
    Vec3 at = vec3_add(w->craft.pos, vec3(SDL_sinf(a) * tune.guardian_spawn_distance, 0.0f, SDL_cosf(a) * tune.guardian_spawn_distance));
    const float size = land_world_size();
    at.x = wrap_floor(at.x, size);
    at.z = wrap_floor(at.z, size);
    const float ground = land_height_at(&w->land, at.x, at.z);
    at.y = w->guardian.realm == REALM_REEF ? ground - tune.serpent_depth : SDL_max(w->craft.pos.y, ground) + tune.guardian_spawn_height;
    if (guardian_spawn(&w->guardian, &w->enemies, w->wave, (int)w->difficulty, at)) world_emit(w, EVT_GUARDIAN_IN, (int)w->guardian.realm);
}

/* True if the land is clean and every seeder down: what would end any other sector. */
static bool land_clean(const World *w)
{
    return w->blight.grid.count == 0 && trees_blighted(&w->trees) == 0 && enemies_alive(&w->enemies, ENEMY_SEEDER) == 0;
}

bool guardian_update(World *w, float dt)
{
    Guardian *g = &w->guardian;
    if (g->state == GUARDIAN_WAITING) {
        g->wait += dt;
        if (land_clean(w) || g->wait >= tune.guardian_arrive_time) arrive(w);
        return false;
    }
    if (g->state != GUARDIAN_FIGHTING) return false;
    Enemy *n = &w->enemies.items[g->slot];
    if (!n->active || n->kind != ENEMY_GUARDIAN) {   /* taken away (the dev cheat): it counts as beaten */
        g->state = GUARDIAN_BEATEN;
        return false;
    }
    const GuardianWorld gw = {
        .enemies = &w->enemies, .blight = &w->blight, .land = &w->land, .rng = &w->rng,
        .craft = enemies_near_copy(w->craft.pos, n->pos), .craft_vel = w->craft.vel, .craft_alive = w->alive,
    };
    n->prev_pos = n->pos;
    n->age += dt;
    GuardianReport report;
    guardian_move(g, n, &gw, dt, &report);
    n->prev_pos = enemies_near_copy(n->prev_pos, n->pos);   /* across the wrap, last tick's place beside the new one */
    g->time += dt;
    g->flash = SDL_max(0.0f, g->flash - dt);
    if (report.fired > 0) world_emit(w, EVT_BOLT_FIRED, report.fired);
    if (report.seeded > 0) {
        particles3_motes(&w->effects3, report.seeded_at, FX_SPORE, tune.fx_mote_size, tune.fx_motes_max);
        world_emit(w, EVT_BLIGHT_SEEDED, report.seeded);
    }
    if (report.shards > 0) world_emit(w, EVT_HUNTER_IN, report.shards);
    return report.rammed && w->alive;
}

/* Down: a great explosion, its points, its event, and upgrades for the pilot. */
static void bring_down(World *w, Guardian *g, Enemy *n)
{
    const Vec3 at = n->pos;
    const float size = tune.fx_explosion_size * tune.guardian_blast_size;
    const float spread = tune.guardian_size[g->realm] * 0.5f;
    for (int k = 0; k < 5; k++) {   /* one in the middle, four round it (2.4 radians apart: no two in line) */
        const float a = (float)k * 2.4f, r = k == 0 ? 0.0f : spread;
        particles3_explosion(&w->effects3, vec3_add(at, vec3(SDL_cosf(a) * r, (float)(k % 2) * spread * 0.5f, SDL_sinf(a) * r)),
                             k % 2 ? FX_FIRE : FX_BLAST, size * (k == 0 ? 1.0f : 0.6f), tune.fx_explosion_sparks);
    }
    particles3_motes(&w->effects3, at, FX_BLAST, tune.fx_crash_ember_size, tune.fx_crash_embers * 2);
    n->active = false;
    n->hidden = false;
    g->state = GUARDIAN_BEATEN;
    world_add_score(w, tune.guardian_score[g->realm] * (1 + round_of(w->wave)));
    world_emit(w, EVT_GUARDIAN_DOWN, (int)g->realm);
    for (int k = 0; k < tune.guardian_drops; k++) {
        const float a = (float)k * 2.0f * SDL_PI_F / (float)SDL_max(tune.guardian_drops, 1);
        const Vec3 p = vec3_add(at, vec3(SDL_sinf(a) * spread, 0.0f, SDL_cosf(a) * spread));
        pickups_drop(&w->pickups, PICKUP_UPGRADE, (WeaponId)rng_range(&w->rng, 0, WEAPON_COUNT), p, false);
    }
}

bool guardian_struck(World *w, int index, WeaponId weapon)
{
    Guardian *g = &w->guardian;
    if (g->state != GUARDIAN_FIGHTING || index != g->slot) return false;
    Enemy *n = &w->enemies.items[index];
    if (!n->active || n->kind != ENEMY_GUARDIAN) return false;
    if (n->hidden) return true;   /* under the waves: nothing reaches it */
    const int w_id = (weapon >= 0 && weapon < WEAPON_COUNT) ? (int)weapon : 0;
    g->hp -= tune.guardian_damage[w_id];
    g->flash = tune.guardian_flash_time;
    particles3_motes(&w->effects3, n->pos, FX_FIRE, tune.fx_mote_size, 6);
    if (g->hp > 0) {
        world_emit(w, EVT_GUARDIAN_HIT, g->hp);
        return true;
    }
    g->hp = 0;
    bring_down(w, g, n);
    return true;
}

bool guardian_allows_end(const Guardian *g)
{
    return g->state == GUARDIAN_NONE || g->state == GUARDIAN_BEATEN;
}

void guardian_cheat_beat(Guardian *g)
{
    if (g->state != GUARDIAN_NONE) g->state = GUARDIAN_BEATEN;
}
