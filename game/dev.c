/* =============================================================================
 * game/dev.c: the game's own Debug-build scene variables (the engine's
 * GAME_DEV_SCENE hook, named in game/game_info.h; declared in world.h)
 *
 *   NEON_BLIGHT_STEPS=N   after the NEON_WAVE jump, the blight spreads N
 *                         steps at once, into the trees too: footage and
 *                         checks with a land already taken
 *                         (tools/capture_media.sh). The run then never counts.
 *   NEON_ARSENAL=1        every weapon at its top level with a full load of
 *                         ammo: footage of all five (tools/capture_media.sh).
 *                         The run then never counts.
 *   NEON_MISSION=N        (with NEON_MODE=campaign) mission N is flown at
 *                         once, past its briefing; NEON_MISSIONS_WON=K: the
 *                         briefing shows the first K missions won. Pictures
 *                         of the campaign. The run then never counts.
 *   NEON_CRASH=1          the craft starts high over its pad, falling fast:
 *                         it crashes as the sector begins, for looking at the
 *                         wreck (the explosion). The run then never counts.
 * ============================================================================= */

#include "game/world.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"

/* NEON_MISSIONS_WON and NEON_MISSION (above). */
static void dev_campaign(World *w)
{
    const char *won = SDL_getenv("NEON_MISSIONS_WON"), *mission = SDL_getenv("NEON_MISSION");   /* borrowed */
    if (w->mode != MODE_CAMPAIGN || (won == NULL && mission == NULL)) return;
    if (won != NULL) {
        CampaignProgress p;
        SDL_memset(&p, 0, sizeof p);
        for (int m = 0; m < SDL_clamp(SDL_atoi(won), 0, MISSION_COUNT); m++) {
            p.done[m] = true;
            p.best[m] = 4000 + 1500 * m;   /* a made-up best, to be seen */
        }
        campaign_set_progress(w, &p);
    }
    if (mission != NULL) campaign_launch(w, SDL_clamp(SDL_atoi(mission), 1, MISSION_COUNT) - 1);
    w->cheated = true;
}

void skimmer_dev_scene(World *w, int stage)
{
    if (stage == 1) dev_campaign(w);
    if (stage == 1 && SDL_getenv("NEON_ARSENAL") != NULL) {
        for (int k = 0; k < WEAPON_COUNT; k++) {
            w->arsenal.level[k] = WEAPON_LEVEL_MAX;
            w->arsenal.ammo[k] = arsenal_capacity(&w->arsenal, (WeaponId)k);
        }
        w->cheated = true;
    }
    if (stage == 1 && SDL_getenv("NEON_CRASH") != NULL) {
        w->craft.landed = false;
        w->craft.pos.y = w->craft.prev_pos.y = w->craft.pos.y + 300.0f;
        w->craft.vel = vec3(0.0f, -900.0f, 0.0f);   /* far past any landing speed */
        w->cheated = true;
    }
    const char *steps = SDL_getenv("NEON_BLIGHT_STEPS");   /* borrowed: owned by the environment */
    if (stage != 1 || steps == NULL) return;
    const int n = SDL_clamp(SDL_atoi(steps), 0, 1000);
    for (int k = 0; k < n; k++) {
        /* One step of the wave's spreading, as blight_update would make it (a whole step's time at once). */
        blight_update(&w->blight, &w->trees, &w->rng, tune.blight_spread_chance * 4.0f, tune.blight_step_time);
    }
    if (n > 0) w->cheated = true;
}
