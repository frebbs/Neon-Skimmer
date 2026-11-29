/* =============================================================================
 * game/demo_bot.c: the scripted player (see demo_bot.h)
 *
 * The bot flies the way a player does: the HEIGHT HOLD (game/world.h)
 * keeps it over the ground, mouse motion turns it and tips the aim, the
 * move axes lean it, CLIMB and DESCEND change the held height and FIRE
 * fires. Each tick it picks a target: a hunter that has come close, a crate
 * close by, the GOAL worth most (below) or, when the tank wants filling, the
 * nearest landing pad:
 *   - a hunter it faces and aims at straight, allowing for the shots'
 *     fall, sliding sideways all the while to slip its bolts;
 *   - towards a goal it turns to face it, closes in (fast on a long way,
 *     unless the ground ahead climbs steeply), and tips the aim until the
 *     shot in hand would land on the target, then fires;
 *   - a pad it heads for as late as is safe (when what is left in the tank
 *     is little more than the way there takes), or on the way when one is
 *     close and the tank is getting low; it comes in low, lands nearly
 *     level, waits for a nearly full tank, and climbs away.
 * Goals are seeders (worth most: they make the blight), blighted trees
 * (they blight their tile again until burnt) and blighted tiles (worth more
 * in a cluster, and more on the spreading EDGE, where the blight grows).
 * Each is worth its value over its distance; one ahead of the craft is worth
 * more again, so the bot keeps the goal it is turned to until it is gone or
 * a much better one appears (it does not zig-zag between two alike, and
 * needs no memory of its own to do so). Blight a shot already in the air
 * will clean counts for nothing, so it never sends a second shot after the
 * first. The pulse does most of the cleaning, and fires at any blight under
 * the aim on the way; the mortar's wide burst waits for a thick patch.
 * Growths and flak turrets on the ground are goals too, shot at their foot.
 * Whatever it does, a hunter's bolt that would pass close within the next
 * second, or a flak shell that would burst near it, makes it slide out of
 * the way first.
 * It reads the World only.
 * ============================================================================= */

#include "game/demo_bot.h"

#include <SDL3/SDL.h>
#include "core/config.h"
#include "core/tuning.h"

/* The bot's own way of flying (not tuning: it is a script, not a rule). */
static const float BOT_HEIGHT     = 320.0f;  /* the height it holds over the ground */
static const float BOT_SPEED      = 420.0f;  /* its speed over the ground near its work, units per second */
static const float BOT_CRUISE     = 700.0f;  /* ...and on a long way (further than BOT_FAR), leaning harder */
static const float BOT_FAR        = 1600.0f; /* a way longer than this, units, is a long one */
static const float BOT_STEEP      = 0.25f;   /* ground rising more than this (height over distance) ahead keeps it to BOT_SPEED */
static const float BOT_WEAVE      = 300.0f;  /* with no blight, it tours north weaving east-west this fast */
static const float BOT_HIT        = 1.2f;    /* fires when its aim is this many tiles from the target */
static const float BOT_STAND_OFF  = 650.0f;  /* how far from the blight it holds while shooting it */
static const float BOT_TURN       = 0.06f;   /* the most it turns in a tick, radians */
static const float BOT_RESERVE    = 0.2f;    /* share of a full tank it keeps in hand over what the way to a pad takes */
static const float BOT_THROTTLE   = 0.4f;    /* the share of full thrust it reckons the hold burns (a little under the truth) */
static const float BOT_LAND_TIME  = 5.0f;    /* seconds it reckons a landing takes, on top of the way there */
static const float BOT_TOP_UP     = 0.4f;    /* below this share of a tank, a pad close by is worth a stop */
static const float BOT_PAD_NEAR   = 1800.0f; /* ...this close, units */
static const float BOT_FULL       = 0.95f;   /* on a pad, it waits for this share of a tank */
static const float BOT_APPROACH   = 600.0f;  /* this near the pad it drops to BOT_LOW, to land sooner */
static const float BOT_LOW        = 110.0f;  /* the height it holds over the ground on the last of the way in */
static const float BOT_LOW_DODGE  = 0.5f;    /* the most it leans to slip a bolt that near the ground */
static const float BOT_LAND_LEAN  = 0.15f;  /* the most it leans while it comes down (the landing limits allow little) */
static const float BOT_TOUCH      = 60.0f;   /* this near the ground, a dodge leans no more than a landing may */
static const float BOT_SETTLE     = 220.0f;  /* this near the pad's middle (well inside it) and slow, it lands */
static const float BOT_DOGFIGHT   = 1400.0f; /* a hunter this near is the target */
static const float BOT_LEAD       = 0.8f;    /* seconds ahead of a seeder it aims */
static const float BOT_CRATE_REACH = 900.0f; /* a crate this near is worth a detour */
static const float BOT_DODGE_TIME = 1.5f;    /* seconds ahead it watches the bolts */
static const float BOT_DODGE_SETTLED = 20.0f; /* sliding slower than this, it picks the way afresh */
static const float BOT_DODGE_MISS = 4.0f;    /* a bolt passing nearer than this many hit radii is dodged */
static const float BOT_DODGE_BODY = 1.6f;    /* a guardian passing nearer than this many times its touch is dodged */
static const float BOT_GUARDIAN   = 2600.0f; /* a guardian this near is fought (before any goal) */
static const float BOT_GUARDIAN_HOLD = 1100.0f; /* how far from a guardian it holds while fighting it */
static const float BOT_SEEDER_WORTH = 30.0f; /* a seeder's worth, in blighted tiles */
static const float BOT_TREE_WORTH = 4.0f;    /* a blighted tree's worth over its tile's */
static const int   BOT_CLUSTER    = 1;       /* a tile's worth counts the blight this many tiles round it (what a shot cleans) */
static const float BOT_NEAR       = 0.5f;    /* tiles added to every goal's distance (worth / (near + distance)) */
static const float BOT_KEEP       = 1.0f;    /* a goal straight ahead is worth up to this much more again */
static const float BOT_GROWTH_WORTH = 24.0f; /* a growth's worth, in blighted tiles (it launches seeders) */
static const float BOT_FLAK_WORTH = 16.0f;   /* a flak turret's worth, in blighted tiles */
static const float BOT_FLAK_MISS  = 1.8f;    /* a shell bursting nearer than this many burst radii is dodged */
static const int   BOT_THICK      = 10;      /* blighted tiles under the mortar's burst that make a patch worth a round */
static const float BOT_EDGE       = 1.0f;    /* a blighted tile with clean ground all round is worth this much more (it spreads) */

/* What the bot is about this tick, for the weapon it takes in hand. */
typedef enum Job {
    JOB_TRAVEL,   /* on its way (to a pad, a crate, or touring): the pulse, fired at blight it passes */
    JOB_HUNTER,
    JOB_SEEDER,
    JOB_BLIGHT,   /* a blighted tile or tree */
    JOB_THICK,    /* a patch of blight thick enough for the mortar's burst */
    JOB_STRUCTURE, /* a growth or a flak turret: shot at its foot until it is down */
} Job;

/* A goal: where it is (the copy nearest the craft), and what it is worth. */
typedef enum GoalKind { GOAL_TILE, GOAL_TREE, GOAL_SEEDER, GOAL_STRUCTURE } GoalKind;
typedef struct Goal {
    Vec2     at;
    float    score;
    GoalKind kind;
} Goal;

/* This tick's plan: where to (and how fast), and what to do there. */
typedef struct Plan {
    Vec2  want;      /* the speed over the ground it wants, units per second */
    Vec2  target;    /* what it aims at (with 'aim') or flies to */
    float d;         /* its distance from the craft, in 2D */
    Job   job;
    bool  fire, land, aim;
    bool  tree;      /* the target is a blighted tree (a shot strikes it before the ground) */
} Plan;

/* Where the shots already in the air will come down, and how far round
 * each will clean (in tiles): blight they will clean is not shot at again
 * (a pulse leaves every 0.18 s and flies about a second, so without this
 * five more would follow the first onto ground it has already cleaned). */
typedef struct Pending {
    int i[SHOT_MAX], j[SHOT_MAX], r[SHOT_MAX];
    int n;
} Pending;

/* The nearest enemy of 'kind' (the short way round), its index, or -1. */
static int nearest_enemy(const World *w, EnemyKind kind, Vec3 *at)
{
    int best = -1;
    float best_d = 0.0f;
    for (int i = 0; i < ENEMY_MAX; i++) {
        const Enemy *n = &w->enemies.items[i];
        if (!n->active || n->kind != kind || n->hidden) continue;   /* (a guardian under the waves cannot be fought) */
        const Vec3 p = enemies_near_copy(n->pos, w->craft.pos);
        const float d = vec3_length(vec3_sub(p, w->craft.pos));
        if (best >= 0 && d >= best_d) continue;
        best = i;
        best_d = d;
        *at = p;
    }
    return best;
}

/* Against a hunter: turn the guns onto the lock's solution (or straight at
 * it until there is one), slide sideways to slip its bolts, and fire once
 * locked, as a player with TARGET LOCK on AUTO would. */
static bool dogfight(const World *w, Input *in, Vec3 hunter, float t, Vec2 *want)
{
    const Craft *c = &w->craft;
    const Vec3 to = vec3_sub(hunter, c->pos);
    const float flat = SDL_max(1.0f, SDL_sqrtf(to.x * to.x + to.z * to.z));
    /* The lock's solution if the lock is on this one (it may be on another enemy), else straight at it. */
    const bool on_it = w->lock.solved && vec3_length(vec3_sub(enemies_near_copy(w->lock.at, c->pos), hunter)) < 1.0f;
    const Vec3 aim = on_it ? w->lock.aim : vec3_scale(to, 1.0f / SDL_max(vec3_length(to), 1.0f));
    const float yaw_err = angle_delta(w->cam_yaw, SDL_atan2f(aim.x, aim.z));
    const float pitch_err = SDL_asinf(clampf(-aim.y, -1.0f, 1.0f)) - w->aim_pitch;
    in->mouse_dx = clampf(yaw_err, -BOT_TURN, BOT_TURN) / SDL_max(tune.look_mouse_turn, 1.0e-6f);
    in->mouse_dy = clampf(pitch_err, -0.03f, 0.03f) / SDL_max(tune.look_mouse_aim, 1.0e-6f);
    const float side = SDL_sinf(t * 0.7f) > 0.0f ? 1.0f : -1.0f;   /* slide one way, then the other */
    *want = vec2_scale(vec2(to.z / flat * side, -to.x / flat * side), BOT_SPEED * 0.8f);
    return w->lock.locked && SDL_fabsf(yaw_err) < 0.1f && SDL_fabsf(pitch_err) < 0.1f && w->phase == PHASE_PLAYING;
}

/* What goal 'at' (worth 'worth' blighted tiles) scores from where the
 * craft is: its worth over its distance, more again if the craft faces it. */
static float goal_score(const World *w, Vec2 at, float worth)
{
    const Vec2 to = vec2_sub(at, vec2(w->craft.pos.x, w->craft.pos.z));
    const float d = vec2_length(to) / tune.land_tile_size;
    float score = worth / (BOT_NEAR + d);
    if (d > 0.5f) {
        const float ahead = SDL_cosf(angle_delta(w->cam_yaw, SDL_atan2f(to.x, to.y)));
        if (ahead > 0.0f) score *= 1.0f + BOT_KEEP * ahead * ahead * ahead * ahead;
    }
    return score;
}

/* How many tiles round where it lands a shot of 'weapon' cleans (each way). */
static int clean_radius(const World *w, WeaponId weapon)
{
    const int level = w->arsenal.level[weapon];
    switch (weapon) {
    case WEAPON_MORTAR:  return tune.mortar_radius + level - 1;
    case WEAPON_LANCE:   return level - 1;
    case WEAPON_SCATTER: return 0;
    case WEAPON_PULSE:   return tune.shot_clean_radius;
    case WEAPON_SEEKER:
    case WEAPON_COUNT:   break;
    }
    return -1;   /* a seeker cleans nothing */
}

/* Fills 'pend' with the shots in the air (a seeker cleans nothing). */
static void pending_shots(const World *w, Pending *pend)
{
    const float tile = tune.land_tile_size;
    pend->n = 0;
    for (int s = 0; s < SHOT_MAX; s++) {
        const Shot *shot = &w->shots[s];
        Vec3 at;
        if (!shot->active || shot->weapon == WEAPON_SEEKER || !shots_predict(shot->pos, shot->vel, &w->land, &at)) continue;
        pend->i[pend->n] = land_wrap((int)SDL_floorf(at.x / tile));
        pend->j[pend->n] = land_wrap((int)SDL_floorf(at.z / tile));
        pend->r[pend->n] = clean_radius(w, shot->weapon);
        pend->n++;
    }
}

/* True if a shot in the air will clean tile (i, j). */
static bool covered(const Pending *pend, int i, int j)
{
    for (int k = 0; k < pend->n; k++) {
        const int r = pend->r[k];
        if (SDL_abs(land_delta(pend->i[k], i)) <= r && SDL_abs(land_delta(pend->j[k], j)) <= r) return true;
    }
    return false;
}

/* How many of tile (i, j)'s four sides it could spread to (clean, not sea or pad). */
static int open_sides(const Spread *s, int i, int j)
{
    static const int DI[4] = { 1, -1, 0, 0 }, DJ[4] = { 0, 0, 1, -1 };
    int n = 0;
    for (int k = 0; k < 4; k++) {
        const int ni = land_wrap(i + DI[k]), nj = land_wrap(j + DJ[k]);
        n += s->age[nj][ni] == 0 && !s->blocked[nj][ni];
    }
    return n;
}

/* What a shot on tile (i, j) is worth: the blighted tiles within
 * BOT_CLUSTER tiles of it (what it cleans), each worth more on the
 * spreading EDGE (by its open sides): the blight grows only there, so a
 * tile cleaned at the edge slows it, one inside a patch only leaves a
 * hole the patch fills again. */
static float blight_cluster(const World *w, const Pending *pend, int i, int j)
{
    const Spread *s = &w->blight.grid;
    float worth = 0.0f;
    for (int dj = -BOT_CLUSTER; dj <= BOT_CLUSTER; dj++) {
        for (int di = -BOT_CLUSTER; di <= BOT_CLUSTER; di++) {
            const int ci = land_wrap(i + di), cj = land_wrap(j + dj);
            if (s->age[cj][ci] != 0 && !covered(pend, ci, cj)) worth += 1.0f + BOT_EDGE * (float)open_sides(s, ci, cj) * 0.25f;
        }
    }
    return worth;
}

/* Takes goal (at, worth) into 'best' if it scores higher. */
static void consider(const World *w, Vec2 at, float worth, GoalKind kind, Goal *best)
{
    const float score = goal_score(w, at, worth);
    if (score > best->score) *best = (Goal){ .at = at, .score = score, .kind = kind };
}

/* The goal worth most (a seeder, a little ahead of it; a blighted tree; a
 * blighted tile), or false if there is none. */
static bool best_goal(const World *w, const Pending *pend, Goal *best)
{
    const float tile = tune.land_tile_size;
    const Vec3 c = w->craft.pos;
    const int ci = (int)SDL_floorf(c.x / tile), cj = (int)SDL_floorf(c.z / tile);
    *best = (Goal){ .score = -1.0f };
    for (int j = 0; j < LAND_CELLS; j++) {
        for (int i = 0; i < LAND_CELLS; i++) {
            if (!w->blight.grid.age[j][i]) continue;
            const int di = land_delta(ci, i), dj = land_delta(cj, j);
            const Vec2 at = vec2(((float)(ci + di) + 0.5f) * tile, ((float)(cj + dj) + 0.5f) * tile);
            const float worth = blight_cluster(w, pend, i, j);
            if (worth > 0.0f) consider(w, at, worth, GOAL_TILE, best);
        }
    }
    for (int n = 0; n < w->trees.count; n++) {   /* a blighted tree passes it back to its tile: burn it */
        const Tree *t = &w->trees.items[n];
        if (!t->active || !t->blighted) continue;
        const Vec3 p = enemies_near_copy(t->base, c);
        const int i = land_wrap((int)SDL_floorf(t->base.x / tile)), j = land_wrap((int)SDL_floorf(t->base.z / tile));
        consider(w, vec2(p.x, p.z), BOT_TREE_WORTH + blight_cluster(w, pend, i, j), GOAL_TREE, best);
    }
    for (int i = 0; i < ENEMY_MAX; i++) {
        const Enemy *n = &w->enemies.items[i];
        if (!n->active || n->kind != ENEMY_SEEDER) continue;
        const Vec3 p = enemies_near_copy(n->pos, c);
        consider(w, vec2(p.x + n->vel.x * BOT_LEAD, p.z + n->vel.z * BOT_LEAD), BOT_SEEDER_WORTH, GOAL_SEEDER, best);
    }
    for (int n = 0; n < STRUCTURE_MAX; n++) {   /* growths and turrets: shot at their foot, like blight */
        const Structure *st = &w->structures.items[n];
        if (!st->active || st->kind == STRUCTURE_SITE) continue;
        const Vec3 p = enemies_near_copy(st->base, c);
        consider(w, vec2(p.x, p.z), st->kind == STRUCTURE_GROWTH ? BOT_GROWTH_WORTH : BOT_FLAK_WORTH, GOAL_STRUCTURE, best);
    }
    return best->score > 0.0f;
}

/* The way to slide (length 1, level) away from where a flak shell will
 * burst, if that is within BOT_FLAK_MISS burst radii of where the craft
 * will then be (both flying on as they are); false if none would. */
static bool shell_dodge(const World *w, Vec2 *slide)
{
    const Craft *c = &w->craft;
    for (int k = 0; k < FLAK_SHELL_MAX; k++) {
        const FlakShell *sh = &w->structures.shells[k];
        if (!sh->active) continue;
        const Vec3 burst = vec3_add(enemies_near_copy(sh->pos, c->pos), vec3_scale(sh->vel, sh->fuse));
        const Vec3 miss = vec3_sub(vec3_add(c->pos, vec3_scale(c->vel, sh->fuse)), burst);   /* the craft then, from the burst */
        if (vec3_length(miss) > BOT_FLAK_MISS * tune.flak_burst_radius) continue;
        const float flat = SDL_sqrtf(miss.x * miss.x + miss.z * miss.z);
        *slide = flat > 1.0f ? vec2(miss.x / flat, miss.z / flat) : vec2(sh->vel.z, -sh->vel.x);
        *slide = vec2_scale(*slide, 1.0f / SDL_max(vec2_length(*slide), 1.0e-3f));
        return true;
    }
    return false;
}

/* If a thing at 'pos' moving at 'vel' would pass within 'reach' of the
 * craft sooner than '*soonest' seconds, both flying on as they are: the way
 * to slide out of its line (length 1, level) into 'slide', and its moment
 * into '*soonest'. It slides away from the side the thing would pass on. */
static bool dodge_one(const Craft *c, Vec3 pos, Vec3 vel, float reach, float *soonest, Vec2 *slide)
{
    const Vec3 p = vec3_sub(enemies_near_copy(pos, c->pos), c->pos);   /* the thing, from the craft */
    const Vec3 v = vec3_sub(vel, c->vel);                              /* and its speed relative to it */
    const float vv = vec3_dot(v, v);
    if (vv < 1.0f) return false;
    const float when = -vec3_dot(p, v) / vv;   /* the moment it passes closest */
    if (when < 0.0f || when > *soonest) return false;
    const Vec3 miss = vec3_add(p, vec3_scale(v, when));
    if (vec3_length(miss) > reach) return false;
    const float flat = SDL_max(SDL_sqrtf(v.x * v.x + v.z * v.z), 1.0f);
    Vec2 side = vec2(v.z / flat, -v.x / flat);   /* level, square to its line */
    /* Keep sliding the way it already goes (turning back would waste
     * the slide); standing still, away from the side it passes. */
    float way = c->vel.x * side.x + c->vel.z * side.y;
    if (SDL_fabsf(way) < BOT_DODGE_SETTLED) way = -(miss.x * side.x + miss.z * side.y);
    if (way < 0.0f) side = vec2_scale(side, -1.0f);
    *slide = side;
    *soonest = when;
    return true;
}

/* The way to slide out of the line of the soonest bolt that would pass
 * within BOT_DODGE_MISS hit radii of the craft in the next BOT_DODGE_TIME
 * seconds, or of a guardian's body coming at it (the ram's charge); false
 * if none would. */
static bool bolt_dodge(const World *w, Vec2 *slide)
{
    const Craft *c = &w->craft;
    float soonest = BOT_DODGE_TIME;
    bool found = false;
    for (int b = 0; b < BOLT_MAX; b++) {
        const Bolt *bolt = &w->enemies.bolts[b];
        if (bolt->active) found |= dodge_one(c, bolt->pos, bolt->vel, BOT_DODGE_MISS * tune.bolt_hit_radius, &soonest, slide);
    }
    const Guardian *g = &w->guardian;
    if (g->state == GUARDIAN_FIGHTING) {
        const Enemy *n = &w->enemies.items[g->slot];
        const float reach = tune.guardian_hit_radius[g->realm] * tune.guardian_contact * BOT_DODGE_BODY;
        if (!n->hidden) found |= dodge_one(c, n->pos, n->vel, reach, &soonest, slide);
    }
    return found || shell_dodge(w, slide);
}

/* The world point of the middle of the nearest landing pad. */
static Vec2 nearest_pad(const World *w)
{
    const float tile = tune.land_tile_size;
    const int ci = (int)SDL_floorf(w->craft.pos.x / tile), cj = (int)SDL_floorf(w->craft.pos.z / tile);
    int best = 1 << 30;
    Vec2 at = vec2(0.0f, 0.0f);
    for (int p = 0; p < w->land.map.pad_count; p++) {
        const int di = land_delta(ci, w->land.map.pads_i[p]), dj = land_delta(cj, w->land.map.pads_j[p]), d = di * di + dj * dj;
        if (d >= best) continue;
        best = d;
        at = vec2((float)(ci + di) * tile, (float)(cj + dj) * tile);   /* a pad's middle is a corner */
    }
    return at;
}

/* True if the tank wants filling: on a pad, until it is nearly full; in
 * the air, when what is left is little more than the way to the nearest
 * pad takes (so it goes as late as is safe, not at a fixed share), or
 * when a pad is close by and the tank under BOT_TOP_UP (a stop on the
 * way costs less than a long trip later). The burn it reckons with is a
 * little under the truth, so that once it has turned for a pad the sum
 * keeps it going there as the pad comes nearer. */
static bool wants_fuel(const World *w)
{
    const Craft *c = &w->craft;
    if (c->landed && c->on_pad) return c->fuel < c->fuel_max * BOT_FULL;
    const Vec2 to = vec2_sub(nearest_pad(w), vec2(c->pos.x, c->pos.z));
    const float d = vec2_length(to);
    const float burn = tune.flight_fuel_burn * BOT_THROTTLE;   /* fuel a second */
    const float need = c->fuel_max * BOT_RESERVE + (d / BOT_CRUISE + BOT_LAND_TIME) * burn;
    return c->fuel < need || (c->fuel < c->fuel_max * BOT_TOP_UP && d < BOT_PAD_NEAR);
}

/* The nearest crate within 'reach' of the craft (in 2D), or false. */
static bool nearest_crate(const World *w, float reach, Vec2 *at)
{
    bool found = false;
    float best = reach;
    for (int i = 0; i < PICKUP_MAX; i++) {
        const Pickup *c = &w->pickups.items[i];
        if (!c->active) continue;
        const Vec3 p = enemies_near_copy(c->pos, w->craft.pos);
        const float d = vec2_length(vec2(p.x - w->craft.pos.x, p.z - w->craft.pos.z));
        if (d >= best) continue;
        best = d;
        *at = vec2(p.x, p.z);
        found = true;
    }
    return found;
}

/* Sets an action held or not, and its fresh press, as a device would. */
static void hold_action(Input *in, Action a, bool down)
{
    in->down[a] = down;
    in->pressed[a] = down && !in->was_down[a];
}

/* Leans the craft (the move axes) towards the speed it wants. */
static void lean_towards(const World *w, Input *in, Vec2 want, float most)
{
    const Craft *c = &w->craft;
    /* Lean towards the speed it wants (a lean of 1 per 600 units per second
     * missing, at most 'most' of the furthest), as move keys: relative to the
     * camera, so turned back by its yaw (right and ahead). */
    Vec2 lean = vec2_scale(vec2_sub(want, vec2(c->vel.x, c->vel.z)), 1.0f / 600.0f);
    const float len = vec2_length(lean);
    if (len > most) lean = vec2_scale(lean, most / len);
    const float s = SDL_sinf(w->cam_yaw), co = SDL_cosf(w->cam_yaw);
    const Vec2 screen = vec2(lean.x * co - lean.y * s, lean.x * s + lean.y * co);
    const float k = 1.0f / SDL_max(tune.flight_stick_lean, 0.01f);
    in->move_x = clampf(screen.x * k, -1.0f, 1.0f);
    in->move_y = clampf(-screen.y * k, -1.0f, 1.0f);
}

/* Takes 'want' in hand (its number key) if it is ready and not already held. */
static void choose_weapon(const World *w, Input *in, WeaponId want)
{
    static const Action KEYS[WEAPON_COUNT] = { ACTION_WEAPON_1, ACTION_WEAPON_2, ACTION_WEAPON_3, ACTION_WEAPON_4, ACTION_WEAPON_5 };
    if (w->arsenal.selected != (int)want && arsenal_ready(&w->arsenal, want)) hold_action(in, KEYS[want], !in->was_down[KEYS[want]]);
}

/* The weapon for the job: the lance (else, locked on, a seeker) against a
 * hunter; the mortar (else a seeker, else the scatter's wide spray)
 * against a seeder; the mortar's wide burst on a thick patch of blight;
 * the pulse otherwise (its shot cleans three tiles by three, more than the
 * scatter's five pellets together, and it never runs out). */
static WeaponId weapon_for(const World *w, Job job)
{
    const Arsenal *a = &w->arsenal;
    switch (job) {
    case JOB_HUNTER:
        if (arsenal_ready(a, WEAPON_LANCE)) return WEAPON_LANCE;
        return arsenal_ready(a, WEAPON_SEEKER) && w->lock.target >= 0 && w->lock.locked ? WEAPON_SEEKER : WEAPON_PULSE;
    case JOB_SEEDER:
        if (arsenal_ready(a, WEAPON_MORTAR)) return WEAPON_MORTAR;
        if (arsenal_ready(a, WEAPON_SEEKER) && w->lock.target >= 0) return WEAPON_SEEKER;
        return arsenal_ready(a, WEAPON_SCATTER) ? WEAPON_SCATTER : WEAPON_PULSE;
    case JOB_THICK:
    case JOB_STRUCTURE:   /* a burst takes mortar_structure_damage hits off it */
        return arsenal_ready(a, WEAPON_MORTAR) ? WEAPON_MORTAR : WEAPON_PULSE;
    case JOB_TRAVEL:
    case JOB_BLIGHT:
        break;
    }
    return WEAPON_PULSE;
}

/* How many blighted tiles there are within 'r' tiles of the world point
 * (x, z) that no shot in the air ('pend') will clean. */
static int blight_near(const World *w, const Pending *pend, float x, float z, int r)
{
    const float tile = tune.land_tile_size;
    const int i = (int)SDL_floorf(x / tile), j = (int)SDL_floorf(z / tile);
    int n = 0;
    for (int dj = -r; dj <= r; dj++) {
        for (int di = -r; di <= r; di++) {
            const int ci = land_wrap(i + di), cj = land_wrap(j + dj);
            n += w->blight.grid.age[cj][ci] != 0 && !covered(pend, ci, cj);
        }
    }
    return n;
}

/* Where a shot of the weapon in hand fired now would land: the pulse's
 * path (world_aim, the aim marker), or the mortar's slower shell's. */
static bool impact_in_hand(const World *w, Vec3 *impact)
{
    if (w->arsenal.selected != WEAPON_MORTAR) return world_aim(w, impact);
    const Craft *c = &w->craft;
    const Vec3 gun = world_gun_direction(w->cam_yaw, w->aim_pitch);
    return shots_predict(vec3_add(c->pos, vec3_scale(gun, tune.shot_muzzle)), vec3_add(c->vel, vec3_scale(gun, tune.mortar_speed)), &w->land, impact);
}

/* Lets go of everything (this tick's presses start from nothing). */
static void release_all(Input *in)
{
    for (int a = 0; a < ACTION_COUNT; a++) in->was_down[a] = in->down[a];
    for (int a = 0; a < ACTION_COUNT; a++) hold_action(in, (Action)a, false);
    in->move_x = in->move_y = 0.0f;
    in->mouse_dx = in->mouse_dy = 0.0f;
    for (int x = 0; x < AXIS_COUNT; x++) in->axis[x] = 0.0f;
    for (int b = 0; b < INPUT_MOUSE_BUTTONS; b++) in->mouse_down[b] = false;
}

/* True if the ground rises steeply on the way 'to' (within BOT_FAR):
 * faster than the hold could climb over at cruising speed. */
static bool steep_ahead(const World *w, Vec2 to)
{
    const float len = vec2_length(to);
    if (len < 1.0f) return false;
    const Vec2 dir = vec2_scale(to, 1.0f / len);
    const Vec3 c = w->craft.pos;
    const float here = land_height_at(&w->land, c.x, c.z);
    for (int k = 1; k <= 4; k++) {   /* four looks ahead, a quarter of BOT_FAR apart */
        const float s = BOT_FAR * (float)k / 4.0f;
        if ((land_height_at(&w->land, c.x + dir.x * s, c.z + dir.y * s) - here) / s > BOT_STEEP) return true;
    }
    return false;
}

/* The top speed on the way 'to' a place: faster on a long way, unless
 * the ground ahead climbs steeply. */
static float cruise(const World *w, Vec2 to)
{
    return vec2_length(to) > BOT_FAR && !steep_ahead(w, to) ? BOT_CRUISE : BOT_SPEED;
}

/* The speed that takes the craft to BOT_STAND_OFF from 'target' (it backs off if nearer). */
static Vec2 stand_off(const World *w, Vec2 here, Vec2 target, float *d)
{
    const Vec2 to = vec2_sub(target, here);
    *d = SDL_max(vec2_length(to), 1.0f);
    return vec2_scale(to, clampf((*d - BOT_STAND_OFF) * 0.8f, -BOT_SPEED * 0.5f, cruise(w, to)) / *d);
}

/* Where to and what for, this tick ('refuel': the tank wants filling). */
static Plan plan_for(const World *w, const Pending *pend, Input *in, float t, bool refuel)
{
    const Craft *c = &w->craft;
    const Vec2 here = vec2(c->pos.x, c->pos.z);
    Plan p = { .want = vec2(BOT_WEAVE * SDL_sinf(t * 0.3f), BOT_SPEED) };
    Vec3 enemy;
    Goal goal;
    const int hunter = nearest_enemy(w, ENEMY_HUNTER, &enemy);
    Vec3 boss;
    const int guardian = nearest_enemy(w, ENEMY_GUARDIAN, &boss);
    if (!refuel && hunter >= 0 && w->enemies.items[hunter].rest <= 0.0f && vec3_length(vec3_sub(enemy, c->pos)) < BOT_DOGFIGHT) {
        p.job = JOB_HUNTER;
        p.fire = dogfight(w, in, enemy, t, &p.want);
    } else if (!refuel && guardian >= 0 && vec3_length(vec3_sub(boss, c->pos)) < BOT_GUARDIAN) {
        /* A guardian: fought like a hunter, holding BOT_GUARDIAN_HOLD off it while sliding. */
        p.job = JOB_HUNTER;
        p.fire = dogfight(w, in, boss, t, &p.want);
        const Vec2 to = vec2(boss.x - c->pos.x, boss.z - c->pos.z);
        const float d = SDL_max(vec2_length(to), 1.0f);
        p.want = vec2_add(p.want, vec2_scale(to, clampf((d - BOT_GUARDIAN_HOLD) * 0.8f, -BOT_SPEED * 0.6f, BOT_SPEED * 0.6f) / d));
    } else if (refuel) {
        p.target = nearest_pad(w);
        const Vec2 to = vec2_sub(p.target, here);
        p.d = vec2_length(to);
        p.want = p.d > 1.0f ? vec2_scale(to, SDL_min(cruise(w, to), p.d * 0.6f) / p.d) : vec2(0.0f, 0.0f);
        p.land = p.d < BOT_SETTLE && vec2_length(vec2(c->vel.x, c->vel.z)) < 80.0f;
    } else if (nearest_crate(w, BOT_CRATE_REACH, &p.target)) {   /* a crate close by: fly through it */
        const Vec2 to = vec2_sub(p.target, here);
        p.d = vec2_length(to);
        p.want = p.d > 1.0f ? vec2_scale(to, SDL_min(BOT_SPEED, p.d * 1.2f) / p.d) : vec2(0.0f, 0.0f);
    } else if (best_goal(w, pend, &goal)) {
        p.target = goal.at;
        p.want = stand_off(w, here, goal.at, &p.d);
        p.aim = true;
        p.tree = goal.kind == GOAL_TREE;
        p.job = goal.kind == GOAL_SEEDER ? JOB_SEEDER
              : goal.kind == GOAL_STRUCTURE ? JOB_STRUCTURE
              : blight_near(w, pend, goal.at.x, goal.at.y, clean_radius(w, WEAPON_MORTAR)) >= BOT_THICK ? JOB_THICK : JOB_BLIGHT;
    }
    return p;
}

/* Turns to face where it goes (or what it shoots), and with a target to
 * aim at, tips the aim until the marker reaches it, then fires. */
static void face_and_aim(const World *w, const Pending *pend, Input *in, Plan *p)
{
    const Vec2 here = vec2(w->craft.pos.x, w->craft.pos.z);
    const Vec2 face = p->aim ? vec2_sub(p->target, here) : p->want;
    if (p->job != JOB_HUNTER && vec2_length(face) > 1.0f) {
        const float turn = clampf(angle_delta(w->cam_yaw, SDL_atan2f(face.x, face.y)), -BOT_TURN, BOT_TURN);
        in->mouse_dx = turn / SDL_max(tune.look_mouse_turn, 1.0e-6f);
    }
    Vec3 impact;
    if (!impact_in_hand(w, &impact)) return;
    if (p->aim) {
        const float reach = vec2_length(vec2_sub(vec2(impact.x, impact.z), here));
        const float tip = clampf((reach - p->d) * 0.0004f, -0.03f, 0.03f);   /* short: tip up (smaller pitch); long: down */
        in->mouse_dy = tip / SDL_max(tune.look_mouse_aim, 1.0e-6f);
        p->fire = vec2_length(vec2_sub(vec2(impact.x, impact.z), p->target)) < BOT_HIT * tune.land_tile_size;
    }
    /* Blight is only shot where this shot would clean some no shot in the
     * air will (a tree is struck before the ground: always worth it); and
     * whatever it is about, a pulse shot that would land on such blight
     * is worth firing (the mortar's few rounds wait for their patch). */
    const WeaponId hand = (WeaponId)w->arsenal.selected;
    const int fresh = blight_near(w, pend, impact.x, impact.z, clean_radius(w, hand));
    if (p->job == JOB_BLIGHT || p->job == JOB_THICK) p->fire = p->fire && (fresh > 0 || p->tree);
    if ((p->job == JOB_TRAVEL || p->job == JOB_BLIGHT) && hand != WEAPON_MORTAR && fresh > 0) p->fire = true;
    p->fire = p->fire && w->phase == PHASE_PLAYING;
}

void demo_bot_input(const World *w, Input *in, Uint64 tick)
{
    release_all(in);
    if (w->phase == PHASE_GAME_OVER) {   /* it taps FIRE now and then, to play again */
        hold_action(in, ACTION_FIRE, (tick % 30) == 0);
        return;
    }
    const Craft *c = &w->craft;
    const float t = (float)tick / (float)GAME_TICK_RATE;

    /* The height hold must be on (HOLD switches it). */
    hold_action(in, ACTION_HOLD, !w->hold_on && !in->was_down[ACTION_HOLD]);

    /* Where to, and how fast; the weapon for it; facing and aiming. */
    const bool refuel = wants_fuel(w);
    Pending pend;
    pending_shots(w, &pend);
    Plan p = plan_for(w, &pend, in, t, refuel);
    choose_weapon(w, in, weapon_for(w, p.job));
    face_and_aim(w, &pend, in, &p);

    /* A bolt coming at it comes first: slide out of its line, leaning hard. */
    Vec2 slide;
    const bool dodge = bolt_dodge(w, &slide);
    if (dodge) p.want = vec2_scale(slide, BOT_SPEED);
    float most = vec2_length(p.want) > BOT_SPEED ? 0.9f : 0.5f;   /* how hard it may lean */
    if (p.land) most = BOT_LAND_LEAN;   /* coming down: nearly level, or the touch-down is a crash */
    const float above = c->pos.y - land_height_at(&w->land, c->pos.x, c->pos.z);
    /* Near the ground a hard lean would touch a wing down; all but on it, a lean past the landing's is a crash. */
    if (dodge) most = above < BOT_TOUCH ? BOT_LAND_LEAN : above < BOT_LOW ? BOT_LOW_DODGE : 1.0f;
    lean_towards(w, in, p.want, most);

    /* The held height: down to 0 to land (and while refuelling), else its own. */
    const bool waiting = c->landed && refuel && !dodge;   /* a bolt coming: lift off */
    float wanted = refuel && p.d < BOT_APPROACH ? BOT_LOW : BOT_HEIGHT;   /* on the way in, low */
    if ((p.land && !dodge) || waiting) wanted = 0.0f;
    hold_action(in, ACTION_CLIMB, w->hold_on && w->hold_height < wanted - 10.0f);
    hold_action(in, ACTION_DESCEND, w->hold_on && w->hold_height > wanted + (wanted > 0.0f ? 10.0f : 0.0f));
    hold_action(in, ACTION_FIRE, p.fire);
}
