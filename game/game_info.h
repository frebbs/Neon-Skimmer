/* =============================================================================
 * game/game_info.h: the game's name and where its files live
 *
 * The one place the kit asks the game "what are you called". The title screen,
 * the window title and the folder the saves go in all read it. Part of the
 * game manifest (the headers a game supplies to the kit).
 *
 * EVERY GAME NEEDS ITS OWN SAVE NAMES: two games with the same GAME_SAVE_ORG
 * and GAME_SAVE_APP would read and overwrite each other's settings, scores
 * and progress. Changing them after a game is out hides the players' old
 * files (they stay on disk, under the old folder).
 * ============================================================================= */
#pragma once

#define GAME_NAME         "NEON SKIMMER"         /* the logo on the title screen (the vector font: A-Z 0-9 and a few signs) */
#define GAME_TAGLINE      "SKIM LOW. STOP THE BLIGHT."  /* the line under it */
#define GAME_WINDOW_NAME  "Neon Skimmer"         /* the window's title */
#define GAME_SAVE_ORG     "neonkit"              /* SDL pref path: the folder of the maker ...  */
#define GAME_DEV_SCENE    skimmer_dev_scene     /* Debug builds: NEON_BLIGHT_STEPS (game/dev.c) */
#define GAME_WORD_WAVE    "SECTOR"               /* the engine's screens: one stage of the game (game/realms.h) */
#define GAME_WORD_WAVES   "SECTORS"
#define GAME_SHIP_STATS   skimmer_ship_stats     /* the launch screen's short line about a craft (game/ship.c) */
#define GAME_APPLY_SETTINGS skimmer_apply_settings  /* the game's own settings (game/settings.def) reach the World (game/world.c) */
#define GAME_MOUSE_LOOK   1                      /* the engine captures the pointer while playing: the mouse turns and aims (Input.mouse_dx/dy) */
#define GAME_SAVE_APP     "neon_skimmer"         /* ... and the game: ~/.local/share/neonkit/neon_skimmer/ */
