/* =============================================================================
 * game/sound_cues.c: the events that are only there to be heard (see
 * sound_cues.h)
 *
 * Each cue compares what the World is now with what it was last tick (kept
 * in the World's SoundCues), so it fires once on a change, not every tick.
 * Only the cues' own fields are written: the rules' state is only read.
 * ============================================================================= */

#include "game/sound_cues.h"

#include "game/world.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"

void sound_cues_reset(SoundCues *c)
{
    SDL_zerop(c);   /* every field 0 / false: no cue pending... */
    c->was_alive = true;   /* ...and a craft on the pad */
}

/* The engines: a soft throb now and then while they push in the air. Each
 * throb is a short sound; played one after another they overlap into a hum
 * that rises and falls with the thrust. */
static void cue_hum(World *w, float dt)
{
    SoundCues *c = &w->cues;
    const float thrust = w->craft.throttle;
    if (!w->alive || w->craft.landed || thrust < tune.cue_hum_min_thrust) {
        c->hum_timer = 0.0f;   /* the first throb comes as soon as the engines start */
        return;
    }
    c->hum_timer -= dt;
    if (c->hum_timer <= 0.0f) {
        c->hum_timer += tune.cue_hum_period;
        world_emit(w, EVT_THRUST_HUM, (int)(SDL_min(thrust, 1.0f) * 100.0f));
    }
}

/* The tank: a warning when it falls under the mark, repeated in flight. */
static void cue_fuel(World *w, float dt)
{
    SoundCues *c = &w->cues;
    const float share = w->craft.fuel / SDL_max(w->craft.fuel_max, 1.0f);
    if (!w->alive || share > tune.cue_fuel_low + tune.cue_fuel_rearm) {
        c->fuel_low = false;   /* refuelled (or a new craft): the next fall warns again */
        return;
    }
    if (share >= tune.cue_fuel_low || share <= 0.0f) return;   /* (an empty tank has its own sound: EVT_FUEL_OUT) */
    c->fuel_timer -= dt;
    if (!c->fuel_low || (c->fuel_timer <= 0.0f && !w->craft.landed)) {
        c->fuel_low = true;
        c->fuel_timer = tune.cue_fuel_low_repeat;
        world_emit(w, EVT_FUEL_LOW, (int)(share * 100.0f));
    }
}

/* The blight creeping on: heard when it grew, now and then, not every tile. */
static void cue_spread(World *w, float dt)
{
    SoundCues *c = &w->cues;
    const int count = w->blight.grid.count;
    c->spread_quiet -= dt;
    if (w->phase == PHASE_PLAYING && count > c->blight_count && c->spread_quiet <= 0.0f) {
        c->spread_quiet = tune.cue_spread_gap;
        world_emit(w, EVT_BLIGHT_SPREAD, count - c->blight_count);
    }
    c->blight_count = count;   /* (a new sector's sources arrive outside PLAYING: silent) */
}

void sound_cues_step(World *w, float dt)
{
    if (w->phase == PHASE_GAME_OVER) {
        if (w->cues.was_alive && !w->alive) world_emit(w, EVT_CRAFT_LOST, 0);   /* the last craft's wreck */
        w->cues.was_alive = w->alive;
        return;
    }
    cue_hum(w, dt);
    cue_fuel(w, dt);
    cue_spread(w, dt);
    if (w->lock.locked && !w->cues.was_locked && w->alive) world_emit(w, EVT_LOCK_ON, w->lock.target);
    if (!w->alive && w->cues.was_alive) world_emit(w, EVT_CRAFT_LOST, 0);
    w->cues.was_locked = w->lock.locked;
    w->cues.was_alive = w->alive;
}

float sound_cues_intensity(const World *w)
{
    /* Between sectors and after the end: the calm layer, the tune far off. */
    if (w->phase != PHASE_PLAYING) return tune.music_calm;
    const float share = blight_share(&w->blight) / SDL_max(0.01f, tune.blight_lose_share);
    float threat = (float)enemies_alive(&w->enemies, ENEMY_HUNTER) * tune.music_per_hunter;
    for (int b = 0; b < BOLT_MAX; b++) {
        if (w->enemies.bolts[b].active) threat += tune.music_per_bolt;
    }
    if (w->lives <= 1) threat += tune.music_last_craft;
    const float level = tune.music_base + tune.music_blight * share + SDL_min(threat, tune.music_threat_max);
    return SDL_clamp(level, 0.0f, 1.0f);
}
