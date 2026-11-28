/* =============================================================================
 * game/demo_bot.c: the scripted player (see demo_bot.h)
 *
 * The bot flies the way a player does: the HEIGHT HOLD (game/world.h)
 * keeps it over the ground, mouse motion turns it and tips the aim, the
 * move axes lean it, CLIMB and DESCEND change the held height and FIRE
 * fires. Each tick it picks a target: a hunter that has come close, the
 * nearest seeder (the ground under it, a little ahead), the nearest blight
 * or, with the tank low, the nearest landing pad:
 *   - a hunter it faces and aims at straight, allowing for the shots'
 *     fall, sliding sideways all the while to slip its bolts;
 *   - towards the blight it turns to face it, closes in, and tips the aim
 *     until the aim marker (world_aim) is on the target, then fires;
 *   - over a pad it slows, lowers the hold to 0 (the craft lands), waits
 *     for a full tank, and climbs away.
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

/* The world point of the nearest blighted tile or blighted tree (the
 * shortest way round the wrapping world), or false if the land is clean. */
static bool nearest_blight(const World *w, Vec2 *target)
{
    const float tile = tune.land_tile_size;
    const int ci = (int)SDL_floorf(w->craft.pos.x / tile), cj = (int)SDL_floorf(w->craft.pos.z / tile);
    int best = 1 << 30;
    for (int j = 0; j < LAND_CELLS; j++) {
        for (int i = 0; i < LAND_CELLS; i++) {
            if (!w->blight.grid.age[j][i]) continue;
            const int di = land_delta(ci, i), dj = land_delta(cj, j), d = di * di + dj * dj;
            if (d >= best) continue;
            best = d;
            *target = vec2(((float)(ci + di) + 0.5f) * tile, ((float)(cj + dj) + 0.5f) * tile);
        }
    }
    /* A blighted tree passes it back to its tile: burn it (in tiles, as above). */
    for (int n = 0; n < w->trees.count; n++) {
        const Tree *t = &w->trees.items[n];
        if (!t->active || !t->blighted) continue;
        const int di = land_delta(ci, (int)SDL_floorf(t->base.x / tile)), dj = land_delta(cj, (int)SDL_floorf(t->base.z / tile));
        const int d = di * di + dj * dj;
        if (d >= best) continue;
        best = d;
        *target = vec2(w->craft.pos.x + (float)di * tile, w->craft.pos.z + (float)dj * tile);
    }
    return best < (1 << 30);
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
static void lean_towards(const World *w, Input *in, Vec2 want)
{
    const Craft *c = &w->craft;
    /* Lean towards the speed it wants (a lean of 1 per 600 units per second
     * missing, at most half the furthest), as move keys: relative to the
     * camera, so turned back by its yaw (right and ahead). */
    Vec2 lean = vec2_scale(vec2_sub(want, vec2(c->vel.x, c->vel.z)), 1.0f / 600.0f);
    const float len = vec2_length(lean);
    if (len > 0.5f) lean = vec2_scale(lean, 0.5f / len);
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
    if (w->arsenal.selected != want && arsenal_ready(&w->arsenal, want)) hold_action(in, KEYS[want], !in->was_down[KEYS[want]]);
}

/* The weapon for the job: the lance against a hunter; the mortar (else a
 * seeker) against a seeder; the mortar (else the scatter) against blight;
 * the pulse otherwise. */
static WeaponId weapon_for(const World *w, bool fighting, bool blight)
{
    if (fighting) return arsenal_ready(&w->arsenal, WEAPON_LANCE) ? WEAPON_LANCE : WEAPON_PULSE;
    if (!blight) {   /* a seeder: the mortar's burst catches it, a seeker finds it */
        if (arsenal_ready(&w->arsenal, WEAPON_MORTAR)) return WEAPON_MORTAR;
        return arsenal_ready(&w->arsenal, WEAPON_SEEKER) && w->lock.target >= 0 ? WEAPON_SEEKER : WEAPON_PULSE;
    }
    if (arsenal_ready(&w->arsenal, WEAPON_MORTAR)) return WEAPON_MORTAR;
    return arsenal_ready(&w->arsenal, WEAPON_SCATTER) ? WEAPON_SCATTER : WEAPON_PULSE;
}

void demo_bot_input(const World *w, Input *in, Uint64 tick)
{
    for (int a = 0; a < ACTION_COUNT; a++) in->was_down[a] = in->down[a];
    for (int a = 0; a < ACTION_COUNT; a++) hold_action(in, (Action)a, false);
    in->move_x = in->move_y = 0.0f;
    in->mouse_dx = in->mouse_dy = 0.0f;
    for (int x = 0; x < AXIS_COUNT; x++) in->axis[x] = 0.0f;
    for (int b = 0; b < INPUT_MOUSE_BUTTONS; b++) in->mouse_down[b] = false;
    if (w->phase == PHASE_GAME_OVER) {   /* it taps FIRE now and then, to play again */
        hold_action(in, ACTION_FIRE, (tick % 30) == 0);
        return;
    }
    const Craft *c = &w->craft;
    const float t = (float)tick / (float)GAME_TICK_RATE;
    const Vec2 here = vec2(c->pos.x, c->pos.z);

    /* The height hold must be on (HOLD switches it). */
    hold_action(in, ACTION_HOLD, !w->hold_on && !in->was_down[ACTION_HOLD]);

    /* Where to, and how fast. */
    const bool refuel = c->fuel < tune.flight_fuel_max * BOT_REFUEL_AT || (c->landed && c->on_pad && c->fuel < tune.flight_fuel_max);
    Vec2 want = vec2(BOT_WEAVE * SDL_sinf(t * 0.3f), BOT_SPEED);
    Vec2 target = vec2(0.0f, 0.0f);
    bool fire = false, land = false, aim = false, fighting = false, blight = false;
    float d = 0.0f;
    Vec3 enemy;
    const int hunter = nearest_enemy(w, ENEMY_HUNTER, &enemy);
    if (!refuel && hunter >= 0 && w->enemies.items[hunter].rest <= 0.0f && vec3_length(vec3_sub(enemy, c->pos)) < BOT_DOGFIGHT) {
        fighting = true;
        fire = dogfight(w, in, enemy, t, &want);
    } else if (refuel) {
        target = nearest_pad(w);
        const Vec2 to = vec2_sub(target, here);
        d = vec2_length(to);
        want = d > 1.0f ? vec2_scale(to, SDL_min(BOT_SPEED, d * 0.6f) / d) : vec2(0.0f, 0.0f);
        land = d < BOT_SETTLE && vec2_length(vec2(c->vel.x, c->vel.z)) < 80.0f;
    } else if (nearest_crate(w, BOT_CRATE_REACH, &target)) {   /* a crate close by: fly through it */
        const Vec2 to = vec2_sub(target, here);
        d = vec2_length(to);
        want = d > 1.0f ? vec2_scale(to, SDL_min(BOT_SPEED, d * 1.2f) / d) : vec2(0.0f, 0.0f);
    } else if (nearest_enemy(w, ENEMY_SEEDER, &enemy) >= 0) {
        const int i = nearest_enemy(w, ENEMY_SEEDER, &enemy);
        const Vec3 v = w->enemies.items[i].vel;
        target = vec2(enemy.x + v.x * BOT_LEAD, enemy.z + v.z * BOT_LEAD);
        const Vec2 to = vec2_sub(target, here);
        d = SDL_max(vec2_length(to), 1.0f);
        want = vec2_scale(to, clampf((d - BOT_STAND_OFF) * 0.8f, -BOT_SPEED * 0.5f, BOT_SPEED) / d);
        aim = true;
    } else if (nearest_blight(w, &target)) {
        const Vec2 to = vec2_sub(target, here);
        d = SDL_max(vec2_length(to), 1.0f);
        want = vec2_scale(to, clampf((d - BOT_STAND_OFF) * 0.8f, -BOT_SPEED * 0.5f, BOT_SPEED) / d);
        aim = blight = true;
    }
    choose_weapon(w, in, weapon_for(w, fighting, blight));

    /* Turn to face where it goes (or what it shoots): mouse motion sideways. */
    const Vec2 face = aim ? vec2_sub(target, here) : want;
    if (!fighting && vec2_length(face) > 1.0f) {
        const float turn = clampf(angle_delta(w->cam_yaw, SDL_atan2f(face.x, face.y)), -BOT_TURN, BOT_TURN);
        in->mouse_dx = turn / SDL_max(tune.look_mouse_turn, 1.0e-6f);
    }
    /* Aim: tip the aim until the marker reaches the target, then fire. */
    Vec3 impact;
    if (aim && world_aim(w, &impact)) {
        const float reach = vec2_length(vec2_sub(vec2(impact.x, impact.z), here));
        const float tip = clampf((reach - d) * 0.0004f, -0.03f, 0.03f);   /* short: tip up (smaller pitch); long: down */
        in->mouse_dy = tip / SDL_max(tune.look_mouse_aim, 1.0e-6f);
        fire = vec2_length(vec2_sub(vec2(impact.x, impact.z), target)) < BOT_HIT * tune.land_tile_size && w->phase == PHASE_PLAYING;
    }

    lean_towards(w, in, want);

    /* The held height: down to 0 to land (and while refuelling), else its own. */
    const bool waiting = c->landed && refuel;
    const float wanted = (land || waiting) ? 0.0f : BOT_HEIGHT;
    hold_action(in, ACTION_CLIMB, w->hold_on && w->hold_height < wanted - 10.0f);
    hold_action(in, ACTION_DESCEND, w->hold_on && w->hold_height > wanted + (wanted > 0.0f ? 10.0f : 0.0f));
    hold_action(in, ACTION_FIRE, fire);
}
