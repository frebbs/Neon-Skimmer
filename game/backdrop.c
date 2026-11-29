/* =============================================================================
 * game/backdrop.c: lights drifting in the dark, and the sky (see backdrop.h)
 *
 * The lights are the engine's (render/backdrop_lights.h): rising motes,
 * wandering and blinking fireflies, and streams of falling spores, all pure
 * functions of the clock. This file gives them the game's look: the
 * engine's default counts and colours (cyan, magenta and pale violet motes,
 * lime and amber fireflies, pale pink spores), with the numbers from the
 * game's tuning file (tune.backdrop_*, firefly_*, spore_*), read every
 * frame so a Debug build's F7 retunes them.
 * And, behind the play field only, the SKY: a world's tint glowing at the
 * horizon and fading up into the dark.
 * ============================================================================= */

#include "game/backdrop.h"

#include <SDL3/SDL.h>
#include "core/config.h"
#include "core/tuning.h"
#include "render/backdrop_lights.h"

/* The lights' style for this frame: a small struct returned BY VALUE (a
 * copy), so there is nothing to keep or free. */
static BackdropLights lights_style(void)
{
    BackdropLights s = backdrop_lights_defaults();
    s.mote_speed           = tune.backdrop_mote_speed;
    s.mote_sway            = tune.backdrop_mote_sway;
    s.mote_size            = tune.backdrop_mote_size;
    s.mote_alpha           = tune.backdrop_mote_alpha;
    s.margin               = tune.backdrop_mote_margin;
    s.firefly_size         = tune.firefly_size;
    s.firefly_alpha        = tune.firefly_alpha;
    s.firefly_wander       = tune.firefly_wander;
    s.firefly_wander_speed = tune.firefly_wander_speed;
    s.firefly_blink_rate   = tune.firefly_blink_rate;
    s.spore_fall_speed     = tune.spore_fall_speed;
    s.spore_stream_width   = tune.spore_stream_width;
    s.spore_size           = tune.spore_size;
    s.spore_alpha          = tune.spore_alpha;
    return s;
}

void backdrop_draw_sky(Renderer *r, float horizon_y, Color tint)
{
    const float k = tune.sky_brightness;
    if (k <= 0.0f) return;
    const Color glow = { tint.r * k, tint.g * k, tint.b * k, 1.0f };
    const Color top  = color_scale(glow, tune.sky_top);
    const Color none = { 0.0f, 0.0f, 0.0f, 0.0f };
    const float w = (float)GAME_WIDTH;
    /* Above the horizon: from the top's faint tint down to the full glow.
     * (A horizon above the screen, when looking steeply down: only the glow
     * under it shows, from the top.) The corners run top-left, top-right,
     * bottom-right, bottom-left. */
    const float h = SDL_min(horizon_y, (float)GAME_HEIGHT);
    if (h > 0.0f) {
        const Color sky[4] = { top, top, glow, glow };
        renderer_rect_gradient(r, vec2(0.0f, 0.0f), vec2(w, h), sky);
    }
    /* Under it: the glow fading out, so the gap behind the farthest land is lit too. */
    const float below = horizon_y + tune.sky_below;
    if (below > 0.0f && tune.sky_below > 0.0f) {
        const Color fade[4] = { glow, glow, none, none };
        renderer_rect_gradient(r, vec2(0.0f, horizon_y), vec2(w, below), fade);
    }
}

void backdrop_draw_title(Renderer *r, const Art *art, Uint64 tick, float alpha)
{
    /* The game has no title painting or loop: nothing to draw under the lights.
     * (A game with one draws it here, for example a video loop over a painting.) */
    (void)r; (void)art; (void)tick; (void)alpha;
}

void backdrop_draw(Renderer *r, const Art *art, Uint64 tick, float alpha, float strength, const Color *lights)
{
    const BackdropLights style = lights_style();
    backdrop_lights_draw(r, art, tick, alpha, strength, lights, &style);
}
