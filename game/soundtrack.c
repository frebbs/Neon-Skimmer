/* =============================================================================
 * game/soundtrack.c: what the game sounds like, the engine's two sound hooks
 *
 * The rules only emit events (game/world.c, game/sound_cues.c). The engine
 * asks the game two things about sound, through hooks named in
 * game/game_info.h:
 *
 *   GAME_MUSIC_WANTED     which loop plays (the world's own, game/music.def)
 *                         and which to have decoded and ready (the next
 *                         world's, before its first sector);
 *   GAME_SOUND_FOR_EVENT  the sound of an event that depends on its VALUE
 *                         (which weapon fired, which enemy fell), and a
 *                         darker one for a sector cleared than the engine's.
 * A crash keeps the engine's explosion (EVT_PLAYER_HIT); the game's own
 * wreck rumbles under it (EVT_CRAFT_LOST, game/sound_cues.h).
 *
 * Most events need neither: game/sounds.def says which sound each plays.
 * The sounds themselves are designed in game/sfx.def. Nothing here keeps
 * any state: both hooks are pure functions of what they are given.
 * ============================================================================= */

#include "game/world.h"

#include <SDL3/SDL.h>
#include "game/arsenal.h"
#include "game/realms.h"

/* The worlds' loops really are one per world, in world order (the build stops if not). */
#define MUSIC_REALM_FIRST MUSIC_VERDANT
_Static_assert((int)MUSIC_COUNT - (int)MUSIC_REALM_FIRST == (int)REALM_COUNT, "music.def: one loop per world, in world order");

static MusicId realm_music(RealmId realm)
{
    return (MusicId)((int)MUSIC_REALM_FIRST + SDL_clamp((int)realm, 0, REALM_COUNT - 1));
}

int skimmer_music_wanted(const World *w, MusicId want[5])
{
    const RealmId here = realm_of_sector(w->wave);
    int n = 0;
    want[n++] = realm_music(here);                          /* what plays: this world's loop */
    const RealmId next = realm_of_sector(w->wave + 1);      /* ready before the next sector, if it is another world's */
    if (next != here) want[n++] = realm_music(next);
    if (w->phase == PHASE_GAME_OVER && here != realm_of_sector(1)) want[n++] = realm_music(realm_of_sector(1));   /* "play again" */
    return n;
}

/* Each weapon's own sound as it fires (EVT_SHOT_FIRED's value is the WeaponId). */
static void weapon_sound(WeaponId weapon, SfxId *id, float *volume)
{
    switch (weapon) {
    case WEAPON_PULSE:   *id = SFX_PULSE;         *volume = 0.55f; break;
    case WEAPON_SCATTER: *id = SFX_SCATTER;       *volume = 0.6f;  break;
    case WEAPON_LANCE:   *id = SFX_LANCE;         *volume = 0.7f;  break;
    case WEAPON_MORTAR:  *id = SFX_MORTAR_FIRE;   *volume = 0.8f;  break;
    case WEAPON_SEEKER:  *id = SFX_SEEKER_LAUNCH; *volume = 0.7f;  break;
    default: break;
    }
}

bool skimmer_sound_for_event(const GameEvent *e, SfxId *id, float *volume)
{
    switch (e->type) {
    case EVT_SHOT_FIRED:   weapon_sound((WeaponId)e->value, id, volume); break;
    case EVT_WAVE_CLEARED: *id = SFX_SECTOR_CLEAR; *volume = 0.8f; break;   /* the engine's row: its fanfare; ours instead */
    case EVT_ENEMY_DOWN:
        if (e->value == (int)ENEMY_HUNTER) *id = SFX_HUNTER_DOWN;   /* (a seeder's is the row in sounds.def) */
        break;
    case EVT_THRUST_HUM:   *volume *= 0.3f + 0.7f * (float)SDL_clamp(e->value, 0, 100) / 100.0f; break;   /* louder with more thrust */
    default: break;
    }
    return true;
}
