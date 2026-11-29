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

#include <stdbool.h>
#include "audio/sfx.h"         /* SfxId: the sound hook below */
#include "core/events.h"       /* GameEvent */

#define GAME_NAME         "NEON SKIMMER"         /* the logo on the title screen (the vector font: A-Z 0-9 and a few signs) */
#define GAME_TAGLINE      "SKIM LOW. STOP THE BLIGHT."  /* the line under it */
#define GAME_WINDOW_NAME  "Neon Skimmer"         /* the window's title */
#define GAME_SAVE_ORG     "neonkit"              /* SDL pref path: the folder of the maker ...  */
#define GAME_DEV_SCENE    skimmer_dev_scene     /* Debug builds: NEON_BLIGHT_STEPS (game/dev.c) */
#define GAME_WORD_WAVE    "SECTOR"               /* the engine's screens: one stage of the game (game/realms.h) */
#define GAME_WORD_WAVES   "SECTORS"
const char *skimmer_ship_achievement(int ship);   /* game/ship.c */
#define GAME_SHIP_ACHIEVEMENT skimmer_ship_achievement  /* the Hauler opens with the achievement HUNTER ACE */
#define GAME_SHIP_STATS   skimmer_ship_stats     /* the launch screen's short line about a craft (game/ship.c) */
#define GAME_APPLY_SETTINGS skimmer_apply_settings  /* the game's own settings (game/settings.def) reach the World (game/world.c) */
/* The campaign's records (game/stats.def) reach the World at the start of every game (game/campaign.c). */
struct World;
struct Stats;
void skimmer_read_stats(struct World *w, const struct Stats *stats);
#define GAME_READ_STATS   skimmer_read_stats
/* The sound of an event by its value (each weapon's shot, a hunter falling)
 * and of the engine's own events (game/soundtrack.c). */
bool skimmer_sound_for_event(const GameEvent *e, SfxId *id, float *volume);
#define GAME_SOUND_FOR_EVENT skimmer_sound_for_event
/* Which world's music plays and which to have ready (game/soundtrack.c;
 * declared in game/world.h, which knows the types it uses). */
#define GAME_MUSIC_WANTED skimmer_music_wanted

/* The high-score table's mark for a run flown with piloting help (engine 0.17; game/options.c). */
int skimmer_score_mark(const struct World *w);
const char *skimmer_score_mark_word(int mark);
#define GAME_SCORE_MARK      skimmer_score_mark
#define GAME_SCORE_MARK_WORD skimmer_score_mark_word
#define GAME_MOUSE_LOOK   1                      /* the engine captures the pointer while playing: the mouse turns and aims (Input.mouse_dx/dy) */
#define GAME_SAVE_APP     "neon_skimmer"         /* ... and the game: ~/.local/share/neonkit/neon_skimmer/ */
