/* =============================================================================
 * game/demo_bot.c: the scripted player (see demo_bot.h)
 *
 * The bot flies the way a player does: the HEIGHT HOLD (game/world.h)
 * keeps it over the ground, mouse motion turns it and tips the aim, the
 * move axes lean it, CLIMB and DESCEND change the held height and FIRE
 * fires. Each tick it picks a target: a hunter that has come close, a crate
 * close by, the GOAL worth most (below) or, with the tank low, the nearest
 * landing pad:
 *   - a hunter it faces and aims at straight, allowing for the shots'
 *     fall, sliding sideways all the while to slip its bolts;
 *   - towards a goal it turns to face it, closes in, and tips the aim
 *     until the aim marker (world_aim) is on the target, then fires;
 *   - over a pad it slows, lowers the hold to 0 (the craft lands), waits
 *     for a full tank, and climbs away.
 * Goals are seeders (worth most: they make the blight), blighted trees
 * (they blight their tile again until burnt) and blighted tiles (worth more
 * in a cluster). Each is worth its value over its distance; one ahead of
 * the craft is worth more again, so the bot keeps the goal it is turned to
 * until it is gone or a much better one appears (it does not zig-zag
 * between two alike, and needs no memory of its own to do so).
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
static const float BOT_SPEED      = 420.0f;  /* its cruising speed over the ground, units per second */
static const float BOT_WEAVE      = 300.0f;  /* with no blight, it tours north weaving east-west this fast */
static const float BOT_HIT        = 1.2f;    /* fires when its aim is this many tiles from the target */
static const float BOT_STAND_OFF  = 650.0f;  /* how far from the blight it holds while shooting it */
static const float BOT_TURN       = 0.06f;   /* the most it turns in a tick, radians */
static const float BOT_REFUEL_AT  = 0.4f;    /* share of a full tank at which it heads for a pad */
static const float BOT_SETTLE     = 220.0f;  /* this near the pad's middle (well inside it) and slow, it lands */
static const float BOT_DOGFIGHT   = 1400.0f; /* a hunter this near is the target */
static const float BOT_LEAD       = 0.8f;    /* seconds ahead of a seeder it aims */
static const float BOT_CRATE_REACH = 1400.0f; /* a crate this near is worth a detour */
static const float BOT_DODGE_TIME = 1.5f;    /* seconds ahead it watches the bolts */
static const float BOT_DODGE_SETTLED = 20.0f; /* sliding slower than this, it picks the way afresh */
static const float BOT_DODGE_MISS = 4.0f;    /* a bolt passing nearer than this many hit radii is dodged */
static const float BOT_SEEDER_WORTH = 30.0f; /* a seeder's worth, in blighted tiles */
static const float BOT_TREE_WORTH = 4.0f;    /* a blighted tree's worth over its tile's */
static const int   BOT_CLUSTER    = 1;       /* a tile's worth counts the blight this many tiles round it (what a shot cleans) */
static const float BOT_NEAR       = 0.5f;    /* tiles added to every goal's distance (worth / (near + distance)) */
static const float BOT_KEEP       = 1.0f;    /* a goal straight ahead is worth up to this much more again */
static const float BOT_GROWTH_WORTH = 24.0f; /* a growth's worth, in blighted tiles (it launches seeders) */
static const float BOT_FLAK_WORTH = 16.0f;   /* a flak turret's worth, in blighted tiles */
static const float BOT_FLAK_MISS  = 1.8f;    /* a shell bursting nearer than this many burst radii is dodged */

/* A goal: where it is (the copy nearest the craft), and what it is worth. */
typedef struct Goal {
    Vec2  at;
    float score;
    bool  seeder;
} Goal;

/* This tick's plan: where to (and how fast), and what to do there. */
typedef struct Plan {
    Vec2  want;      /* the speed over the ground it wants, units per second */
    Vec2  target;    /* what it aims at (with 'aim') or flies to */
    float d;         /* its distance from the craft, in 2D */
    bool  fire, land, aim, fighting, blight;
} Plan;

/* The nearest enemy of 'kind' (the short way round), its index, or -1. */
static int nearest_enemy(const World *w, EnemyKind kind, Vec3 *at)
{
    int best = -1;
    float best_d = 0.0f;
    for (int i = 0; i < ENEMY_MAX; i++) {
        const Enemy *n = &w->enemies.items[i];
        if (!n->active || n->kind != kind) continue;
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
    const Vec3 aim = w->lock.solved ? w->lock.aim : vec3_scale(to, 1.0f / SDL_max(vec3_length(to), 1.0f));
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

/* How many blighted tiles there are within BOT_CLUSTER tiles of tile (i, j), its own included. */
static int blight_cluster(const World *w, int i, int j)
{
    int n = 0;
    for (int dj = -BOT_CLUSTER; dj <= BOT_CLUSTER; dj++) {
        for (int di = -BOT_CLUSTER; di <= BOT_CLUSTER; di++) n += w->blight.grid.age[land_wrap(j + dj)][land_wrap(i + di)] != 0;
    }
    return n;
}

/* Takes goal (at, worth) into 'best' if it scores higher. */
static void consider(const World *w, Vec2 at, float worth, bool seeder, Goal *best)
{
    const float score = goal_score(w, at, worth);
    if (score > best->score) *best = (Goal){ .at = at, .score = score, .seeder = seeder };
}

/* The goal worth most (a seeder, a little ahead of it; a blighted tree; a
 * blighted tile), or false if there is none. */
static bool best_goal(const World *w, Goal *best)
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
            consider(w, at, (float)blight_cluster(w, i, j), false, best);
        }
    }
    for (int n = 0; n < w->trees.count; n++) {   /* a blighted tree passes it back to its tile: burn it */
        const Tree *t = &w->trees.items[n];
        if (!t->active || !t->blighted) continue;
        const Vec3 p = enemies_near_copy(t->base, c);
        const int i = land_wrap((int)SDL_floorf(t->base.x / tile)), j = land_wrap((int)SDL_floorf(t->base.z / tile));
        consider(w, vec2(p.x, p.z), BOT_TREE_WORTH + (float)blight_cluster(w, i, j), false, best);
    }
    for (int i = 0; i < ENEMY_MAX; i++) {
        const Enemy *n = &w->enemies.items[i];
        if (!n->active || n->kind != ENEMY_SEEDER) continue;
        const Vec3 p = enemies_near_copy(n->pos, c);
        consider(w, vec2(p.x + n->vel.x * BOT_LEAD, p.z + n->vel.z * BOT_LEAD), BOT_SEEDER_WORTH, true, best);
    }
    for (int n = 0; n < STRUCTURE_MAX; n++) {   /* growths and turrets: shot at their foot, like blight */
        const Structure *st = &w->structures.items[n];
        if (!st->active || st->kind == STRUCTURE_SITE) continue;
        const Vec3 p = enemies_near_copy(st->base, c);
        consider(w, vec2(p.x, p.z), st->kind == STRUCTURE_GROWTH ? BOT_GROWTH_WORTH : BOT_FLAK_WORTH, false, best);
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

/* The way to slide (length 1, level) out of the line of the soonest bolt
 * that would pass within BOT_DODGE_MISS hit radii of the craft in the next
 * BOT_DODGE_TIME seconds, both flying on as they are; false if none would.
 * It slides away from the side the bolt would pass on. */
static bool bolt_dodge(const World *w, Vec2 *slide)
{
    const Craft *c = &w->craft;
    float soonest = BOT_DODGE_TIME;
    bool found = false;
    for (int b = 0; b < BOLT_MAX; b++) {
        const Bolt *bolt = &w->enemies.bolts[b];
        if (!bolt->active) continue;
        const Vec3 p = vec3_sub(enemies_near_copy(bolt->pos, c->pos), c->pos);   /* the bolt, from the craft */
        const Vec3 v = vec3_sub(bolt->vel, c->vel);                              /* and its speed relative to it */
        const float vv = vec3_dot(v, v);
        if (vv < 1.0f) continue;
        const float when = -vec3_dot(p, v) / vv;   /* the moment it passes closest */
        if (when < 0.0f || when > soonest) continue;
        const Vec3 miss = vec3_add(p, vec3_scale(v, when));
        if (vec3_length(miss) > BOT_DODGE_MISS * tune.bolt_hit_radius) continue;
        const float flat = SDL_max(SDL_sqrtf(v.x * v.x + v.z * v.z), 1.0f);
        Vec2 side = vec2(v.z / flat, -v.x / flat);   /* level, square to the bolt's line */
        /* Keep sliding the way it already goes (turning back would waste
         * the slide); standing still, away from the side the bolt passes. */
        float way = c->vel.x * side.x + c->vel.z * side.y;
        if (SDL_fabsf(way) < BOT_DODGE_SETTLED) way = -(miss.x * side.x + miss.z * side.y);
        if (way < 0.0f) side = vec2_scale(side, -1.0f);
        *slide = side;
        soonest = when;
        found = true;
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
    for (int p = 0; p < w->land.pad_count; p++) {
        const int di = land_delta(ci, w->land.pads_i[p]), dj = land_delta(cj, w->land.pads_j[p]), d = di * di + dj * dj;
        if (d >= best) continue;
        best = d;
        at = vec2((float)(ci + di) * tile, (float)(cj + dj) * tile);   /* a pad's middle is a corner */
    }
    return at;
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
 * hunter; the mortar (else a seeker) against a seeder; the mortar (else the
 * scatter) against blight; the pulse otherwise. */
static WeaponId weapon_for(const World *w, bool fighting, bool blight)
{
    if (fighting) {
        if (arsenal_ready(&w->arsenal, WEAPON_LANCE)) return WEAPON_LANCE;
        return arsenal_ready(&w->arsenal, WEAPON_SEEKER) && w->lock.target >= 0 && w->lock.locked ? WEAPON_SEEKER : WEAPON_PULSE;
    }
    if (!blight) {   /* a seeder: the mortar's burst catches it, a seeker finds it */
        if (arsenal_ready(&w->arsenal, WEAPON_MORTAR)) return WEAPON_MORTAR;
        return arsenal_ready(&w->arsenal, WEAPON_SEEKER) && w->lock.target >= 0 ? WEAPON_SEEKER : WEAPON_PULSE;
    }
    if (arsenal_ready(&w->arsenal, WEAPON_MORTAR)) return WEAPON_MORTAR;
    return arsenal_ready(&w->arsenal, WEAPON_SCATTER) ? WEAPON_SCATTER : WEAPON_PULSE;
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

/* The speed that takes the craft to BOT_STAND_OFF from 'target' (it backs off if nearer). */
static Vec2 stand_off(Vec2 here, Vec2 target, float *d)
{
    const Vec2 to = vec2_sub(target, here);
    *d = SDL_max(vec2_length(to), 1.0f);
    return vec2_scale(to, clampf((*d - BOT_STAND_OFF) * 0.8f, -BOT_SPEED * 0.5f, BOT_SPEED) / *d);
}

/* Where to and what for, this tick ('refuel': the tank wants filling). */
static Plan plan_for(const World *w, Input *in, float t, bool refuel)
{
    const Craft *c = &w->craft;
    const Vec2 here = vec2(c->pos.x, c->pos.z);
    Plan p = { .want = vec2(BOT_WEAVE * SDL_sinf(t * 0.3f), BOT_SPEED) };
    Vec3 enemy;
    Goal goal;
    const int hunter = nearest_enemy(w, ENEMY_HUNTER, &enemy);
    if (!refuel && hunter >= 0 && w->enemies.items[hunter].rest <= 0.0f && vec3_length(vec3_sub(enemy, c->pos)) < BOT_DOGFIGHT) {
        p.fighting = true;
        p.fire = dogfight(w, in, enemy, t, &p.want);
    } else if (refuel) {
        p.target = nearest_pad(w);
        const Vec2 to = vec2_sub(p.target, here);
        p.d = vec2_length(to);
        p.want = p.d > 1.0f ? vec2_scale(to, SDL_min(BOT_SPEED, p.d * 0.6f) / p.d) : vec2(0.0f, 0.0f);
        p.land = p.d < BOT_SETTLE && vec2_length(vec2(c->vel.x, c->vel.z)) < 80.0f;
    } else if (nearest_crate(w, BOT_CRATE_REACH, &p.target)) {   /* a crate close by: fly through it */
        const Vec2 to = vec2_sub(p.target, here);
        p.d = vec2_length(to);
        p.want = p.d > 1.0f ? vec2_scale(to, SDL_min(BOT_SPEED, p.d * 1.2f) / p.d) : vec2(0.0f, 0.0f);
    } else if (best_goal(w, &goal)) {
        p.target = goal.at;
        p.want = stand_off(here, goal.at, &p.d);
        p.aim = true;
        p.blight = !goal.seeder;
    }
    return p;
}

/* Turns to face where it goes (or what it shoots), and with a target to
 * aim at, tips the aim until the marker reaches it, then fires. */
static void face_and_aim(const World *w, Input *in, Plan *p)
{
    const Vec2 here = vec2(w->craft.pos.x, w->craft.pos.z);
    const Vec2 face = p->aim ? vec2_sub(p->target, here) : p->want;
    if (!p->fighting && vec2_length(face) > 1.0f) {
        const float turn = clampf(angle_delta(w->cam_yaw, SDL_atan2f(face.x, face.y)), -BOT_TURN, BOT_TURN);
        in->mouse_dx = turn / SDL_max(tune.look_mouse_turn, 1.0e-6f);
    }
    Vec3 impact;
    if (p->aim && world_aim(w, &impact)) {
        const float reach = vec2_length(vec2_sub(vec2(impact.x, impact.z), here));
        const float tip = clampf((reach - p->d) * 0.0004f, -0.03f, 0.03f);   /* short: tip up (smaller pitch); long: down */
        in->mouse_dy = tip / SDL_max(tune.look_mouse_aim, 1.0e-6f);
        p->fire = vec2_length(vec2_sub(vec2(impact.x, impact.z), p->target)) < BOT_HIT * tune.land_tile_size && w->phase == PHASE_PLAYING;
    }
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
    const bool refuel = c->fuel < c->fuel_max * BOT_REFUEL_AT || (c->landed && c->on_pad && c->fuel < c->fuel_max);
    Plan p = plan_for(w, in, t, refuel);
    choose_weapon(w, in, weapon_for(w, p.fighting, p.blight));
    face_and_aim(w, in, &p);

    /* A bolt coming at it comes first: slide out of its line, leaning hard. */
    Vec2 slide;
    const bool dodge = bolt_dodge(w, &slide);
    if (dodge) p.want = vec2_scale(slide, BOT_SPEED);
    lean_towards(w, in, p.want, dodge ? 1.0f : 0.5f);

    /* The held height: down to 0 to land (and while refuelling), else its own. */
    const bool waiting = c->landed && refuel && !dodge;   /* a bolt coming: lift off */
    const float wanted = ((p.land && !dodge) || waiting) ? 0.0f : BOT_HEIGHT;
    hold_action(in, ACTION_CLIMB, w->hold_on && w->hold_height < wanted - 10.0f);
    hold_action(in, ACTION_DESCEND, w->hold_on && w->hold_height > wanted + (wanted > 0.0f ? 10.0f : 0.0f));
    hold_action(in, ACTION_FIRE, p.fire);
}
