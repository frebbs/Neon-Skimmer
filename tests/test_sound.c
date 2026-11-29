/* =============================================================================
 * tests/test_sound.c: the game's own sounds, its music and the sound cues
 *
 * Nothing is played here (no sound device): the tests check the DESIGNS
 * (every sound of game/sfx.def renders, short and under full scale, so it
 * never clips), the ROUTING (which sound each event plays, through
 * game/sounds.def and the hook in game/soundtrack.c), the MUSIC hook (each
 * world its own loop, the next one ready in time) and the CUES the rules
 * emit only to be heard (game/sound_cues.h): the hum, low fuel, the lock,
 * the spread, and the music's intensity.
 * 'static World': a World is big, so it lives in static memory, not on the
 * stack.
 * ============================================================================= */

#include "skimmer_test.h"

#include <SDL3/SDL.h>
#include "audio/sfx.h"
#include "audio/sound_events.h"
#include "game/arsenal.h"
#include "game/realms.h"

/* How many events of 'type' this tick's queue holds. */
static int count_events(const World *w, EventType type)
{
    int n = 0;
    for (int e = 0; e < w->events.count; e++) n += w->events.items[e].type == type;
    return n;
}

/* Every sound of the game's own renders, under 2 s, and peaks under full scale. */
static void test_designs(void)
{
    for (int id = SFX_PULSE; id < SFX_COUNT; id++) {
        float *samples = NULL;
        int count = 0;
        CHECK(sfx_generate((SfxId)id, 48000, &samples, &count));
        float peak = 0.0f;
        for (int i = 0; i < count; i++) peak = SDL_max(peak, SDL_fabsf(samples[i]));
        CHECK(count > 0 && count <= 2 * 48000);
        CHECK(peak > 0.01f && peak < 0.99f);   /* heard, and never clipped */
        CHECK(SDL_strcmp(sfx_name((SfxId)id), "unknown") != 0);
        SDL_free(samples);   /* sfx_generate's buffer is ours to free */
    }
}

/* The sound an event plays (false: silent). */
static bool sound_of(EventType type, int value, SfxId *id)
{
    const GameEvent e = { .type = type, .value = value };
    float volume = 0.0f, pan = 0.0f;
    const bool heard = sound_for_event(&e, id, &volume, &pan);
    return heard && volume > 0.0f;
}

/* Each weapon fires with its own sound; the game's own replace the engine's where it has one. */
static void test_routing(void)
{
    SfxId id;
    const SfxId shots[WEAPON_COUNT] = { SFX_PULSE, SFX_SCATTER, SFX_LANCE, SFX_MORTAR_FIRE, SFX_SEEKER_LAUNCH };
    for (int w = 0; w < WEAPON_COUNT; w++) CHECK(sound_of(EVT_SHOT_FIRED, w, &id) && id == shots[w]);
    CHECK(sound_of(EVT_ENEMY_DOWN, ENEMY_SEEDER, &id) && id == SFX_SEEDER_DOWN);
    CHECK(sound_of(EVT_ENEMY_DOWN, ENEMY_HUNTER, &id) && id == SFX_HUNTER_DOWN);
    CHECK(sound_of(EVT_CRAFT_LOST, 0, &id) && id == SFX_WRECK);
    CHECK(sound_of(EVT_WAVE_CLEARED, 0, &id) && id == SFX_SECTOR_CLEAR);
    CHECK(sound_of(EVT_MORTAR_BURST, 0, &id) && id == SFX_MORTAR_BURST);
    CHECK(sound_of(EVT_LOCK_ON, 0, &id) && id == SFX_LOCK_ON);
    CHECK(sound_of(EVT_FUEL_LOW, 20, &id) && id == SFX_FUEL_LOW);
    CHECK(sound_of(EVT_BLIGHT_SPREAD, 3, &id) && id == SFX_BLIGHT_SPREAD);
    /* The other branches' events have the game's own sounds too (the ground, the guardians, the campaign). */
    CHECK(sound_of(EVT_GROWTH_UP, 1, &id) && id == SFX_GROWTH_RISE);
    CHECK(sound_of(EVT_FLAK_BURST, 1, &id) && id == SFX_FLAK_BURST);
    CHECK(sound_of(EVT_SITE_LOST, 2, &id) && id == SFX_SITE_LOST);
    CHECK(sound_of(EVT_GUARDIAN_IN, 0, &id) && id == SFX_GUARDIAN_ALARM);
    CHECK(sound_of(EVT_GUARDIAN_DOWN, 0, &id) && id == SFX_GUARDIAN_DOWN);
    CHECK(sound_of(EVT_MISSION_DONE, 0, &id) && id == SFX_MISSION_WON);
    CHECK(sound_of(EVT_MISSION_FAILED, 0, &id) && id == SFX_MISSION_LOST);
    /* The hum is louder with more thrust. */
    const GameEvent soft = { .type = EVT_THRUST_HUM, .value = 10 }, hard = { .type = EVT_THRUST_HUM, .value = 100 };
    float v_soft = 0.0f, v_hard = 0.0f, pan = 0.0f;
    CHECK(sound_for_event(&soft, &id, &v_soft, &pan) && sound_for_event(&hard, &id, &v_hard, &pan) && v_hard > v_soft);
}

/* Each world plays its own loop; the next world's is wanted before its first sector. */
static void test_music(void)
{
    static World w;
    start_game(&w, 7, DIFFICULTY_NORMAL);
    const int sectors = realm_sector_count();
    for (int r = 0; r < REALM_COUNT; r++) {
        MusicId want[5];
        w.wave = r * sectors + 1;
        int n = skimmer_music_wanted(&w, want);
        CHECK(n >= 1 && n <= 5 && want[0] == (MusicId)(MUSIC_VERDANT + r));
        w.wave = (r + 1) * sectors;   /* this world's last sector: the next is wanted too */
        n = skimmer_music_wanted(&w, want);
        CHECK(n >= 2 && want[0] == (MusicId)(MUSIC_VERDANT + r) && want[1] == (MusicId)(MUSIC_VERDANT + (r + 1) % REALM_COUNT));
    }
}

/* In the air with thrust, the engines throb now and then; on the pad, never. */
static void test_hum(void)
{
    static World w;
    Input in;
    SDL_zero(in);
    start_game(&w, 11, DIFFICULTY_NORMAL);
    int resting = 0, flying = 0;
    for (int t = 0; t < GAME_TICK_RATE; t++) {
        world_update(&w, &in, GAME_TICK_DT);
        resting += count_events(&w, EVT_THRUST_HUM);
    }
    w.hold_on = true;
    w.hold_height = 300.0f;   /* the hold lifts the craft off and keeps it up */
    for (int t = 0; t < GAME_TICK_RATE * 4; t++) {
        world_update(&w, &in, GAME_TICK_DT);
        flying += count_events(&w, EVT_THRUST_HUM);
    }
    CHECK(resting == 0);
    CHECK(flying >= (int)(3.0f / tune.cue_hum_period) && flying <= (int)(4.0f / tune.cue_hum_period) + 1);
}

/* The tank falling under the mark warns once, then again only after the repeat time. */
static void test_fuel_low(void)
{
    static World w;
    Input in;
    SDL_zero(in);
    start_game(&w, 12, DIFFICULTY_NORMAL);
    to_playing(&w, &in);
    w.hold_on = true;
    w.hold_height = 300.0f;
    run_ticks(&w, &in, GAME_TICK_RATE * 2);
    CHECK(!w.craft.landed);
    w.craft.fuel = w.craft.fuel_max * (tune.cue_fuel_low - 0.01f);
    int warnings = 0;
    const int ticks = (int)(tune.cue_fuel_low_repeat * (float)GAME_TICK_RATE) - 2;
    for (int t = 0; t < ticks; t++) {
        world_update(&w, &in, GAME_TICK_DT);
        w.craft.fuel = SDL_max(w.craft.fuel, 1.0f);   /* (kept from running dry) */
        warnings += count_events(&w, EVT_FUEL_LOW);
    }
    CHECK(warnings == 1);
    run_ticks(&w, &in, 4);
    CHECK(w.cues.fuel_low);
}

/* The lock closing and the blight growing are heard once, on the change. */
static void test_lock_and_spread(void)
{
    static World w;
    Input in;
    SDL_zero(in);
    start_game(&w, 13, DIFFICULTY_NORMAL);
    to_playing(&w, &in);
    events_clear(&w.events);
    w.lock.locked = true;
    w.lock.target = 2;
    sound_cues_step(&w, GAME_TICK_DT);
    CHECK(saw_event(&w, EVT_LOCK_ON, 2));
    events_clear(&w.events);
    sound_cues_step(&w, GAME_TICK_DT);
    CHECK(!saw_event(&w, EVT_LOCK_ON, -1));   /* still locked: no second sound */

    w.cues.spread_quiet = 0.0f;
    w.cues.blight_count = w.blight.grid.count - 3;
    events_clear(&w.events);
    sound_cues_step(&w, GAME_TICK_DT);
    CHECK(saw_event(&w, EVT_BLIGHT_SPREAD, 3));
    w.cues.blight_count = w.blight.grid.count - 1;
    events_clear(&w.events);
    sound_cues_step(&w, GAME_TICK_DT);
    CHECK(!saw_event(&w, EVT_BLIGHT_SPREAD, -1));   /* too soon after the last */
}

/* A crash is heard once: the wreck follows the engine's EVT_PLAYER_HIT. */
static void test_craft_lost(void)
{
    static World w;
    Input in;
    SDL_zero(in);
    start_game(&w, 15, DIFFICULTY_NORMAL);
    to_playing(&w, &in);
    w.hold_on = true;
    w.hold_height = 300.0f;
    run_ticks(&w, &in, GAME_TICK_RATE * 2);
    w.craft.pos.y = land_height_at(&w.land, w.craft.pos.x, w.craft.pos.z) + 5.0f;
    w.craft.vel.y = -2000.0f;   /* into the ground, far too fast */
    int hits = 0, lost = 0;
    for (int t = 0; t < GAME_TICK_RATE; t++) {
        world_update(&w, &in, GAME_TICK_DT);
        hits += count_events(&w, EVT_PLAYER_HIT);
        lost += count_events(&w, EVT_CRAFT_LOST);
    }
    CHECK(hits == 1 && lost == 1);
}

/* The music grows tenser with hunters in the air and on the last craft; calm between sectors. */
static void test_intensity(void)
{
    static World w;
    Input in;
    SDL_zero(in);
    start_game(&w, 14, DIFFICULTY_NORMAL);
    CHECK(SDL_fabsf(world_music_intensity(&w) - tune.music_calm) < 0.001f);   /* the intro */
    to_playing(&w, &in);
    const float quiet = world_music_intensity(&w);
    CHECK(enemies_spawn_hunter(&w.enemies, &w.land, &w.rng, w.craft.pos));
    const float hunted = world_music_intensity(&w);
    w.lives = 1;
    const float last = world_music_intensity(&w);
    CHECK(quiet >= 0.0f && hunted > quiet && last > hunted && last <= 1.0f);
}

int main(void)
{
    printf("test_sound\n");
    test_designs();
    test_routing();
    test_music();
    test_hum();
    test_fuel_low();
    test_lock_and_spread();
    test_craft_lost();
    test_intensity();
    return test_finish();
}
