/* =============================================================================
 * game/wheel.c: the mouse wheel, until the engine has one
 *
 * Neon Kit's Input has no mouse wheel yet (ENGINE_CANDIDATES.md). The game
 * adds it from outside the rules: an SDL EVENT WATCH (a function SDL calls
 * for every event as it arrives) turns each notch of the wheel into a
 * press and release of a spare key, F13 for a notch up and F14 for a notch
 * down. Those keys are the hidden actions WHEEL_PREV and WHEEL_NEXT
 * (game/actions.def), so the engine latches them like any key, and the
 * World sees only its Input, as ever: the rules stay a pure function of
 * the input, and the tests and the demo never touch the wheel.
 *
 * The watch is installed once, the first time the engine hands the game
 * its settings (GAME_APPLY_SETTINGS, at start-up: SDL is running by then).
 * ============================================================================= */

#include "game/world.h"

#include <SDL3/SDL.h>

/* SDL calls this for every event (on the thread that queued it). It only
 * reads 'event' and pushes new ones; returning true keeps the event. */
static bool wheel_watch(void *userdata, SDL_Event *event)
{
    (void)userdata;
    if (event->type != SDL_EVENT_MOUSE_WHEEL || event->wheel.y == 0.0f) return true;
    float y = event->wheel.y;
    if (event->wheel.direction == SDL_MOUSEWHEEL_FLIPPED) y = -y;   /* "natural" scrolling: undo the flip */
    const SDL_Scancode key = y > 0.0f ? SDL_SCANCODE_F13 : SDL_SCANCODE_F14;
    SDL_Event press = { 0 };
    press.type = SDL_EVENT_KEY_DOWN;
    press.key.scancode = key;
    press.key.down = true;
    press.key.windowID = event->wheel.windowID;
    SDL_Event release = press;
    release.type = SDL_EVENT_KEY_UP;
    release.key.down = false;
    SDL_PushEvent(&press);
    SDL_PushEvent(&release);
    return true;
}

void skimmer_settings_hook(World *w, const int *values)
{
    static bool installed = false;   /* static: kept between calls, so the watch is added once */
    if (!installed) {
        installed = SDL_AddEventWatch(wheel_watch, NULL);
    }
    skimmer_apply_settings(w, values);
}
