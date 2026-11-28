/* =============================================================================
 * game/demo_bot.c: the scripted player (see demo_bot.h)
 *
 * The bot flies the way a player does, through the mouse: it moves the
 * pointer to lean the craft and holds a button to thrust. Each tick it
 * picks a height to hold (a safe height over the highest ground or tree
 * just ahead) and a speed over the ground (north, weaving), and works out the
 * lean and thrust that steer towards them. It reads the World only.
 * ============================================================================= */

#include "game/demo_bot.h"

#include <SDL3/SDL.h>
#include "core/config.h"
#include "core/tuning.h"

/* The bot's own way of flying (not tuning: it is a script, not a rule). */
static const float BOT_HEIGHT = 220.0f;     /* units over the tallest tree that could be ahead */
static const float BOT_SPEED  = 420.0f;     /* units per second, northwards */
static const float BOT_WEAVE  = 300.0f;     /* units per second east-west, on a slow sine */

/* The highest ground under the craft now and where it will be soon. */
static float ground_ahead(const World *w)
{
    const Craft *c = &w->craft;
    float g = land_height_at(&w->land, c->pos.x, c->pos.z);
    for (int s = 1; s <= 4; s++) {
        const float t = 0.5f * (float)s;
        g = SDL_max(g, land_height_at(&w->land, c->pos.x + c->vel.x * t, c->pos.z + c->vel.z * t));
    }
    return g + tune.tree_height * 1.25f;   /* as if the tallest tree stood everywhere */
}

void demo_bot_input(const World *w, Input *in, Uint64 tick)
{
    for (int a = 0; a < ACTION_COUNT; a++) in->was_down[a] = in->down[a];
    /* On the game-over screen it taps FIRE now and then (to play again). */
    in->down[ACTION_FIRE] = w->phase == PHASE_GAME_OVER && (tick % 30) == 0;
    for (int a = 0; a < ACTION_COUNT; a++) in->pressed[a] = in->down[a] && !in->was_down[a];
    in->move_x = 0.0f;
    in->move_y = 0.0f;

    const Craft *c = &w->craft;
    const float t = (float)tick / (float)GAME_TICK_RATE;

    /* Speed over the ground: lean towards the speed it wants (a lean of
     * 1 per 600 units per second missing, at most half the furthest). */
    const Vec2 want = vec2(BOT_WEAVE * SDL_sinf(t * 0.3f), BOT_SPEED);
    Vec2 lean = vec2_scale(vec2_sub(want, vec2(c->vel.x, c->vel.z)), 1.0f / 600.0f);
    const float len = vec2_length(lean);
    if (len > 0.5f) lean = vec2_scale(lean, 0.5f / len);

    /* Height: the climb it wants, then the push that gives it. */
    const float error = ground_ahead(w) + BOT_HEIGHT - c->pos.y;
    const float want_vy = clampf(error * 1.5f, -250.0f, 350.0f);
    const float need = (want_vy - c->vel.y) * 3.0f + tune.flight_gravity;   /* units per second per second, upwards */
    const float share = need / SDL_max(1.0f, tune.flight_thrust * flight_axis(lean).y);

    /* The pointer works relative to the camera: turn the lean (over the
     * ground) back by the camera's yaw into the screen's right and away. */
    const float s = SDL_sinf(w->cam_yaw), co = SDL_cosf(w->cam_yaw);
    const Vec2 screen = vec2(lean.x * co - lean.y * s, lean.x * s + lean.y * co);
    in->mouse_seen = true;
    in->mouse_moved = true;
    in->mouse_x = (float)GAME_WIDTH * 0.5f + screen.x * tune.flight_mouse_range;
    in->mouse_y = (float)GAME_HEIGHT * 0.5f - screen.y * tune.flight_mouse_range;
    in->mouse_down[INPUT_MOUSE_LEFT] = c->landed || share > tune.flight_half_thrust + 0.1f;
    in->mouse_down[INPUT_MOUSE_MIDDLE] = !in->mouse_down[INPUT_MOUSE_LEFT] && share > tune.flight_half_thrust * 0.5f;
}
