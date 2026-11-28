/* =============================================================================
 * game/demo_bot.h: a player made of code
 *
 * Flies the way a player does (the height hold, the mouse, the move keys):
 * takes on the hunters, goes for the seeders, the blighted trees and the
 * thickest blight near it, picks up crates, refuels at the pads and slides
 * out of the way of the hunters' bolts (game/demo_bot.c says how). Good
 * enough to show the game playing itself (the title's attract mode; Debug:
 * NEON_SCENE=bot) and to give the tests a player that exercises the rules.
 * It only reads what a player could see, and has no randomness or memory
 * of its own: the same World and Input always get the same inputs.
 * ============================================================================= */
#pragma once

#include "game/world.h"

/* Fills 'in' with this tick's presses for World 'w'. 'in' must be the same
 * struct every tick (it remembers what was held, to tell new presses). */
void demo_bot_input(const World *w, Input *in, Uint64 tick);
