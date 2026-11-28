/* =============================================================================
 * game/structures.c: the things on the ground (see structures.h)
 *
 * Every number is tuning (tune.structure_*, growth_*, site_*, flak_*).
 * Distances are measured the short way round the wrapping world, as in
 * game/enemies.c; tiles are compared with land_delta.
 * ============================================================================= */

#include "game/structures.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"

/* The world point 'p' moved to its copy nearest 'ref' (the world wraps). */
static Vec3 near_copy(Vec3 p, Vec3 ref)
{
    return enemies_near_copy(p, ref);
}

static float wrap(float v)
{
    const float size = land_world_size();
    return v - SDL_floorf(v / size) * size;
}

/* The larger of the two tile distances (a square's "radius") from (ai, aj) to (bi, bj), round the wrap. */
static int tile_distance(int ai, int aj, int bi, int bj)
{
    return SDL_max(SDL_abs(land_delta(ai, bi)), SDL_abs(land_delta(aj, bj)));
}

void structures_clear(Structures *s, Uint64 seed)
{
    SDL_memset(s, 0, sizeof *s);   /* sizeof *s: the whole pool, items and shells */
    rng_seed(&s->rng, seed, 7u);
    s->check_timer = tune.structure_check_time;
}

float structure_radius(StructureKind kind)
{
    switch (kind) {
    case STRUCTURE_GROWTH: return tune.growth_radius;
    case STRUCTURE_SITE:   return tune.site_radius;
    case STRUCTURE_FLAK:   return tune.flak_radius;
    case STRUCTURE_KIND_COUNT: break;
    }
    return 0.0f;
}

float structure_height(const Structure *st)
{
    switch (st->kind) {
    case STRUCTURE_GROWTH: return tune.growth_height * SDL_max(st->grown, 0.15f);
    case STRUCTURE_SITE:   return tune.site_height;
    case STRUCTURE_FLAK:   return tune.flak_height;
    case STRUCTURE_KIND_COUNT: break;
    }
    return 0.0f;
}

/* True if no structure stands within 'spacing' tiles of tile (i, j). */
static bool room_at(const Structures *s, int i, int j, int spacing)
{
    for (int n = 0; n < STRUCTURE_MAX; n++) {
        const Structure *st = &s->items[n];
        if (st->active && tile_distance(st->tile_i, st->tile_j, i, j) < spacing) return false;
    }
    return true;
}

int structures_spawn(Structures *s, const Land *land, StructureKind kind, int i, int j)
{
    i = land_wrap(i);
    j = land_wrap(j);
    for (int n = 0; n < STRUCTURE_MAX; n++) {
        Structure *st = &s->items[n];
        if (st->active) continue;
        const float tile = tune.land_tile_size;
        const float x = ((float)i + 0.5f) * tile, z = ((float)j + 0.5f) * tile;
        *st = (Structure){ .base = vec3(x, land_height_at(land, x, z), z), .tile_i = i, .tile_j = j, .kind = kind, .active = true };
        switch (kind) {
        case STRUCTURE_GROWTH: st->health = tune.growth_hits; st->timer = tune.growth_launch_time; break;
        case STRUCTURE_SITE:   st->health = 1.0f; st->grown = 1.0f; break;
        case STRUCTURE_FLAK:   st->health = tune.flak_hits; st->grown = 1.0f; st->timer = tune.flak_fire_time; break;
        case STRUCTURE_KIND_COUNT: break;
        }
        return n;
    }
    return -1;
}

/* True if a tree stands on tile (i, j). */
static bool tree_on(const Trees *trees, int i, int j)
{
    const float tile = tune.land_tile_size;
    for (int n = 0; n < trees->count; n++) {
        const Tree *t = &trees->items[n];
        if (!t->active) continue;
        if (land_wrap((int)SDL_floorf(t->base.x / tile)) == i && land_wrap((int)SDL_floorf(t->base.z / tile)) == j) return true;
    }
    return false;
}

/* True if any tile within 'r' tiles of (i, j) is blighted. */
static bool blight_near(const Blight *blight, int i, int j, int r)
{
    for (int dj = -r; dj <= r; dj++) {
        for (int di = -r; di <= r; di++) {
            if (spread_taken(&blight->grid, land_wrap(i + di), land_wrap(j + dj))) return true;
        }
    }
    return false;
}

int structures_place_sites(Structures *s, const Land *land, const Trees *trees, const Blight *blight, int count)
{
    enum { TRIES = 400 };
    int placed = 0;
    for (int t = 0; t < TRIES * count && placed < count; t++) {
        const int i = rng_range(&s->rng, 0, LAND_CELLS), j = rng_range(&s->rng, 0, LAND_CELLS);
        if (land_tile_is_sea(land, i, j) || land_near_pad(land, i, j, tune.blight_pad_margin + 1)) continue;
        if (!room_at(s, i, j, tune.site_spacing) || tree_on(trees, i, j) || blight_near(blight, i, j, tune.site_clear_radius)) continue;
        if (structures_spawn(s, land, STRUCTURE_SITE, i, j) < 0) break;
        placed++;
    }
    s->sites_placed += placed;
    return placed;
}

int structures_patch(const Blight *blight, int i, int j)
{
    const int r = tune.structure_patch_radius;
    int n = 0;
    for (int dj = -r; dj <= r; dj++) {
        for (int di = -r; di <= r; di++) n += spread_taken(&blight->grid, land_wrap(i + di), land_wrap(j + dj));
    }
    return n;
}

bool structures_find_thick(Structures *s, const Land *land, const Blight *blight, int need, int tries, int *i, int *j)
{
    if (blight->grid.count <= 0) return false;
    for (int t = 0; t < tries; t++) {
        const int ti = rng_range(&s->rng, 0, LAND_CELLS), tj = rng_range(&s->rng, 0, LAND_CELLS);
        if (!spread_taken(&blight->grid, ti, tj) || land_near_pad(land, ti, tj, tune.blight_pad_margin)) continue;
        if (!room_at(s, ti, tj, tune.structure_spacing) || structures_patch(blight, ti, tj) < need) continue;
        *i = ti;
        *j = tj;
        return true;
    }
    return false;
}

int structures_alive(const Structures *s, StructureKind kind)
{
    int n = 0;
    for (int k = 0; k < STRUCTURE_MAX; k++) {
        const Structure *st = &s->items[k];
        n += st->active && st->kind == kind && st->health > 0.0f;
    }
    return n;
}

/* Every tune.structure_check_time seconds: a new growth, then (in later
 * sectors) a new turret, each where the blight is thick enough, while
 * there are fewer than the most allowed. */
static void rise(Structures *s, const StructureContext *ctx, float dt, StructureReport *report)
{
    s->check_timer -= dt;
    if (s->check_timer > 0.0f) return;
    s->check_timer += tune.structure_check_time;
    int i, j;
    if (ctx->wave >= tune.growth_first_sector && structures_alive(s, STRUCTURE_GROWTH) < ctx->growth_max
        && structures_find_thick(s, ctx->land, ctx->blight, tune.growth_patch_tiles, tune.structure_check_tries, &i, &j)
        && structures_spawn(s, ctx->land, STRUCTURE_GROWTH, i, j) >= 0) {
        report->risen[STRUCTURE_GROWTH]++;
    }
    if (ctx->wave >= tune.flak_first_sector && structures_alive(s, STRUCTURE_FLAK) < ctx->flak_max
        && structures_find_thick(s, ctx->land, ctx->blight, tune.flak_patch_tiles, tune.structure_check_tries, &i, &j)
        && structures_spawn(s, ctx->land, STRUCTURE_FLAK, i, j) >= 0) {
        report->risen[STRUCTURE_FLAK]++;
    }
}

/* A growth: rises, keeps its tile blighted, and once grown launches seeders. */
static void step_growth(Structure *st, const StructureContext *ctx, float dt, StructureReport *report)
{
    st->grown = SDL_min(1.0f, st->grown + dt / SDL_max(tune.growth_grow_time, 0.01f));
    spread_take(&ctx->blight->grid, st->tile_i, st->tile_j);
    if (st->grown < 1.0f) return;
    st->timer -= dt;
    if (st->timer > 0.0f || !ctx->may_launch) return;
    st->timer = tune.growth_launch_time;
    const int k = report->launched;
    if (k >= (int)SDL_arraysize(report->launch_at)) return;
    report->launch_at[k] = vec3_add(st->base, vec3(0.0f, structure_height(st), 0.0f));
    report->launched++;
}

/* Fires one shell from 'from' at where the craft will be (led by
 * tune.flak_lead of its travel in the shell's flight time). */
static void fire_shell(Structures *s, Vec3 from, const StructureContext *ctx, StructureReport *report)
{
    for (int k = 0; k < FLAK_SHELL_MAX; k++) {
        FlakShell *sh = &s->shells[k];
        if (sh->active) continue;
        const float speed = SDL_max(tune.flak_shell_speed, 1.0f);
        const Vec3 craft = near_copy(ctx->craft, from);
        const float t = vec3_length(vec3_sub(craft, from)) / speed;
        const Vec3 aim = vec3_add(craft, vec3_scale(ctx->craft_vel, t * tune.flak_lead));
        const Vec3 to = vec3_sub(aim, from);
        const float fuse = SDL_min(vec3_length(to) / speed, tune.flak_shell_life);
        *sh = (FlakShell){ .pos = from, .prev_pos = from, .vel = vec3_scale(vec3_normalise(to, vec3(0.0f, 1.0f, 0.0f)), speed),
                           .fuse = fuse, .active = true };
        report->fired++;
        return;
    }
}

/* A turret: fires while the craft is near enough and low enough. */
static void step_flak(Structures *s, Structure *st, const StructureContext *ctx, float dt, StructureReport *report)
{
    st->timer -= dt;
    if (st->timer > 0.0f) return;
    const Vec3 to = vec3_sub(near_copy(ctx->craft, st->base), st->base);
    const float flat = SDL_sqrtf(to.x * to.x + to.z * to.z);
    if (!ctx->craft_alive || ctx->craft_safe || flat > tune.flak_range || to.y > tune.flak_ceiling) return;   /* ready: it waits for the craft */
    st->timer = tune.flak_fire_time;
    fire_shell(s, vec3_add(st->base, vec3(0.0f, tune.flak_height, 0.0f)), ctx, report);
}

/* A site: worn by the blight round it; a quarter of its health gone is a hit. */
static void step_site(Structure *st, const StructureContext *ctx, float dt, StructureReport *report)
{
    if (st->health <= 0.0f) return;
    const int r = tune.site_wear_radius, side = 2 * r + 1;
    int taken = 0;
    for (int dj = -r; dj <= r; dj++) {
        for (int di = -r; di <= r; di++) taken += spread_taken(&ctx->blight->grid, land_wrap(st->tile_i + di), land_wrap(st->tile_j + dj));
    }
    const float before = st->health;
    st->health -= tune.site_blight_damage * (float)taken / (float)(side * side) * dt;
    if (SDL_floorf(before * 4.0f) != SDL_floorf(st->health * 4.0f)) report->sites_hit++;
}

/* The hunters' bolts that reach a standing site strike it, and end there. */
static void bolts_on_sites(Structures *s, const StructureContext *ctx, StructureReport *report)
{
    if (ctx->bolts == NULL) return;
    for (int b = 0; b < BOLT_MAX; b++) {
        Bolt *bolt = &ctx->bolts[b];
        if (!bolt->active) continue;
        for (int n = 0; n < STRUCTURE_MAX; n++) {
            Structure *st = &s->items[n];
            if (!st->active || st->kind != STRUCTURE_SITE || st->health <= 0.0f) continue;
            const Vec3 d = vec3_sub(near_copy(bolt->pos, st->base), st->base);
            if (d.y > tune.site_height || d.x * d.x + d.z * d.z > tune.site_radius * tune.site_radius) continue;
            st->health -= tune.site_bolt_damage;
            st->flash = 0.3f;
            bolt->active = false;
            report->sites_hit++;
            break;
        }
    }
}

/* The shells fly straight and burst when their fuse runs out (or on the ground). */
static void step_shells(Structures *s, const StructureContext *ctx, float dt, StructureReport *report)
{
    for (int k = 0; k < FLAK_SHELL_MAX; k++) {
        FlakShell *sh = &s->shells[k];
        if (!sh->active) continue;
        sh->pos = vec3_add(sh->pos, vec3_scale(sh->vel, dt));
        sh->fuse -= dt;
        const Vec3 at = vec3(wrap(sh->pos.x), sh->pos.y, wrap(sh->pos.z));
        sh->prev_pos = vec3_sub(at, vec3_scale(sh->vel, dt));   /* (kept beside it across the wrap) */
        sh->pos = at;
        if (sh->fuse > 0.0f && sh->pos.y > land_height_at(ctx->land, sh->pos.x, sh->pos.z)) continue;
        sh->active = false;
        report->bursts++;
        report->burst_at = sh->pos;
        if (ctx->craft_alive && vec3_length(vec3_sub(near_copy(ctx->craft, sh->pos), sh->pos)) < tune.flak_burst_radius) report->craft_hit = true;
    }
}

void structures_step(Structures *s, const StructureContext *ctx, float dt, StructureReport *report)
{
    *report = (StructureReport){ .site_lost = -1 };
    rise(s, ctx, dt, report);
    bolts_on_sites(s, ctx, report);
    for (int n = 0; n < STRUCTURE_MAX; n++) {
        Structure *st = &s->items[n];
        if (!st->active) continue;
        st->age += dt;
        if (st->flash > 0.0f) st->flash -= dt;
        switch (st->kind) {
        case STRUCTURE_GROWTH: step_growth(st, ctx, dt, report); break;
        case STRUCTURE_SITE:   step_site(st, ctx, dt, report); break;
        case STRUCTURE_FLAK:   step_flak(s, st, ctx, dt, report); break;
        case STRUCTURE_KIND_COUNT: break;
        }
        if (st->kind == STRUCTURE_SITE && st->grown > 0.0f && st->health <= 0.0f) {   /* lost: it stays, a ruin */
            st->health = 0.0f;
            st->grown = 0.0f;   /* (a site's 'grown' is 1 while it stands) */
            s->sites_lost++;
            report->site_lost = n;
        }
    }
    step_shells(s, ctx, dt, report);
}

/* How near the segment a-b passes the upright line through 'base' (in
 * the level plane), and the height above the base where it does. */
static float pass_by(Vec3 a, Vec3 b, Vec3 base, float *height)
{
    const float abx = b.x - a.x, abz = b.z - a.z, len2 = abx * abx + abz * abz;
    const float t = len2 > 0.0f ? SDL_clamp(((base.x - a.x) * abx + (base.z - a.z) * abz) / len2, 0.0f, 1.0f) : 0.0f;
    const float px = a.x + abx * t - base.x, pz = a.z + abz * t - base.z;
    *height = a.y + (b.y - a.y) * t - base.y;
    return SDL_sqrtf(px * px + pz * pz);
}

int structures_hit_by(const Structures *s, Vec3 from, Vec3 to)
{
    int best = -1;
    float best_d = 0.0f;
    for (int n = 0; n < STRUCTURE_MAX; n++) {
        const Structure *st = &s->items[n];
        if (!st->active || st->kind == STRUCTURE_SITE) continue;
        const Vec3 base = near_copy(st->base, from);
        float h;
        if (pass_by(from, to, base, &h) > structure_radius(st->kind) || h < -tune.land_tile_size * 0.25f || h > structure_height(st)) continue;
        const float d = vec3_length(vec3_sub(base, from));
        if (best < 0 || d < best_d) {
            best = n;
            best_d = d;
        }
    }
    return best;
}

int structures_solid_at(const Structures *s, Vec3 p)
{
    for (int n = 0; n < STRUCTURE_MAX; n++) {
        const Structure *st = &s->items[n];
        if (!st->active) continue;
        const Vec3 d = vec3_sub(p, near_copy(st->base, p));
        const float r = structure_radius(st->kind);
        if (d.y < structure_height(st) && d.x * d.x + d.z * d.z < r * r) return n;
    }
    return -1;
}

bool structures_damage(Structures *s, int n, float damage)
{
    if (n < 0 || n >= STRUCTURE_MAX) return false;
    Structure *st = &s->items[n];
    if (!st->active || st->kind == STRUCTURE_SITE) return false;
    st->health -= damage;
    st->flash = 0.2f;
    if (st->health > 0.0f) return false;
    st->active = false;
    return true;
}

void structures_end_attack(Structures *s)
{
    for (int k = 0; k < FLAK_SHELL_MAX; k++) s->shells[k].active = false;
}
