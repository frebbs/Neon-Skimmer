/* =============================================================================
 * game/sound_cues.h: the events that are only there to be HEARD
 *
 * Most of the game's sounds follow an event the rules have anyway (a shot,
 * a crash, a crate). A few things that should be heard have no moment of
 * their own: the engines running, the tank getting low, the lock closing on
 * a target, the blight creeping on. Once a tick sound_cues_step watches the
 * World for them and emits an event when one happens:
 *
 *   EVT_THRUST_HUM    every tune.cue_hum_period seconds while the engines
 *                     give thrust in the air; value = the thrust, 0..100
 *   EVT_FUEL_LOW      the tank fell under tune.cue_fuel_low of itself, and
 *                     again every tune.cue_fuel_low_repeat seconds in flight
 *   EVT_LOCK_ON       the lock closed on a target
 *   EVT_BLIGHT_SPREAD the blight grew, at most once in tune.cue_spread_gap s
 *   EVT_CRAFT_LOST    the craft is gone (the wreck's rumble, under the
 *                     engine's explosion for EVT_PLAYER_HIT)
 *
 * It also says how intense the music should be (sound_cues_intensity). The
 * rules never read what is here, so these cues change no game: a replay of
 * a seed and its inputs plays the same, with or without them.
 *
 * Ownership: the World embeds one SoundCues (a few numbers, no pointers).
 * ============================================================================= */
#pragma once

#include <stdbool.h>

struct World;

typedef struct SoundCues {
    float hum_timer;       /* seconds to the next EVT_THRUST_HUM */
    float fuel_timer;      /* seconds to the next EVT_FUEL_LOW while the tank is low */
    bool  fuel_low;        /* the tank is under the mark (re-armed once refuelled past it) */
    bool  was_locked;      /* last tick's lock: EVT_LOCK_ON fires on the change */
    bool  was_alive;       /* last tick's craft: EVT_CRAFT_LOST fires on the change */
    int   blight_count;    /* blighted tiles last tick */
    float spread_quiet;    /* seconds until EVT_BLIGHT_SPREAD may sound again */
} SoundCues;

/* Back to the start: called when a game starts (nothing is pending; the
 * first craft is waiting on the pad). */
void sound_cues_reset(SoundCues *c);

/* One tick: watches 'w' and emits the cue events (world_emit). */
void sound_cues_step(struct World *w, float dt);

/* How intense the music should be, 0 (calm) .. 1 (full): rising with the
 * blight's share of the land, more with every hunter in the air and every
 * bolt in flight, and on the last craft (the tuning rows music_*). */
float sound_cues_intensity(const struct World *w);
