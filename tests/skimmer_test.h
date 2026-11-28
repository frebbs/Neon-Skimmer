/* =============================================================================
 * tests/skimmer_test.h: what the game's test files share
 *
 * Each tests/test_<name>.c is its own program (game.cmake, NEON_GAME_TESTS)
 * built with the engine's tests/test_common.h (CHECK, run_ticks, start_game,
 * saw_event, test_finish...). This header adds the few helpers more than one
 * of the game's test files needs. They are 'static inline': each program
 * gets its own copy, and a program that never calls one gets no warning.
 * ============================================================================= */
#pragma once

#include "test_common.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"

/* Runs the intro out, so the game is in PHASE_PLAYING. */
static inline void to_playing(World *w, Input *in)
{
    run_ticks(w, in, (int)(world_intro_time(w) * (float)GAME_TICK_RATE) + 2);
}

/* The vector font only has A-Z 0-9 - + . : ! < > / % and space: every word
 * the game puts on the kit's screens must stay inside it. */
static inline bool drawable(const char *s)
{
    for (; s != NULL && *s != '\0'; s++) {
        if (SDL_strchr("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-+.:!<>/% ", *s) == NULL) return false;
    }
    return true;
}
