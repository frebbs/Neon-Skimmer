/* =============================================================================
 * game/world.h: one play session of Neon Skimmer (all the state of a game
 * in progress)
 *
 * THE GAME SO FAR. This World holds the land (game/land.h) with its trees
 * and safe landing pads, one craft flown over it by the flight model
 * (game/flight.h), its shots (game/shots.h) and the BLIGHT (game/blight.h),
 * which spreads over the land each wave. Shoot it clean to end the wave;
 * land only where it is not (a pad is always safe); if it covers too much
 * of the land, or the last craft is lost, the game is over.
 *
 * The World is plain data plus the rules that change it. It never draws
 * during an update and never touches the window, so the tests can run whole
 * games headless, fast and repeatably (same seed + same inputs = same game).
 *
 * THE CONTRACT WITH THE ENGINE. The engine's screens (src/states) and the App
 * (src/core/app.c) use only what is marked "kit" below: the functions
 * world_start / world_update / world_draw / world_hiscore_counts /
 * world_set_speed / world_music_intensity / world_apply_autofire and the
 * cheats, and the fields setup, mode, difficulty, phase, phase_time,
 * wave, score, lives, hi_score, cheated, demo, speed_percent,
 * shake_strength, ship, events and cheat_immortal. Everything else is the
 * game's own business.
 *
 * Ownership: the World holds no pointers it owns. Everything is embedded
 * (fixed-size arrays instead of malloc), so a World can be copied, reset
 * with world_start, or thrown away without any clean-up. It is big (the
 * land alone is 256 KB, the whole World over 700 KB), so it lives in static
 * memory, never on the stack.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "core/events.h"
#include "core/math.h"
#include "core/rng.h"
#include "input/input.h"
#include "render/particle.h"
#include "render/renderer.h"
#include "render/art.h"
#include "core/difficulty.h"
#include "core/game_mode.h"
#include "game/blight.h"
#include "game/enemies.h"
#include "game/guardians.h"
#include "game/lock.h"
#include "game/sound_cues.h"
#include "audio/music_stream.h"   /* MusicId: the music hook below */
#include "game/arsenal.h"
#include "game/pickups.h"
#include "game/flight.h"
#include "game/land.h"
#include "render3d/view3d.h"
#include "render3d/particle3d.h"
#include "game/ship.h"
#include "game/shots.h"
#include "game/structures.h"
#include "game/trees.h"
#include "game/campaign.h"

/* kit: the screens ask for PHASE_PLAYING (play time counts) and
 * PHASE_GAME_OVER (the score tables, "play again"). */
typedef enum WorldPhase {
    PHASE_WAVE_INTRO,   /* "WAVE n / GET READY": the craft can already move */
    PHASE_PLAYING,
    PHASE_WAVE_CLEAR,   /* a short breath before the next wave */
    PHASE_GAME_OVER,
} WorldPhase;

/* kit: everything needed to start a game. Filled in by the App (or a test). */
typedef struct GameSetup {
    GameMode   mode;
    Difficulty difficulty;
    Uint64     seed;            /* the same seed always plays the same game */
    bool       infinite_lives;  /* dev cheat: the run is marked cheated */
    bool       demo;            /* attract mode: nothing counts */
    int        speed_percent;   /* the game speed setting (100 / 85 / 70); 0 = 100 */
    ShipType   ship;            /* the craft flown (game/ship.h); 0 = the balanced one */
    bool       cheat_ship;      /* that craft is only open thanks to the dev cheat: the run is marked cheated */
    Piloting   piloting;        /* the game's own: how the craft answers its pilot (0 = Classic), from the
                                   PILOTING setting (game/settings.def, skimmer_apply_settings) */
} GameSetup;

typedef struct World {
    GameSetup  setup;           /* kit: how this game was started ("play again" reuses it) */
    GameMode   mode;            /* kit */
    Difficulty difficulty;      /* kit */
    ShipType   ship;            /* kit: the craft flown */
    Uint64     seed;
    Uint64     land_seed;       /* the seed the lands are made from (fixed in CLASSIC): each sector's is made from it */
    Vec2       wind;            /* this sector's wind (x east, y north), units per second per second (game/realms.h) */
    Rng        rng;             /* the rules' randomness (seeded from 'seed') */

    WorldPhase phase;           /* kit */
    float      phase_time;      /* kit: seconds in the current phase */
    float      time;            /* seconds since the game started (for animation) */

    int        wave;            /* kit */
    int        score;           /* kit */
    int        lives;           /* kit */
    int        hi_score;        /* kit: the table's best, shown in the HUD (set by the App) */

    bool       cheated;              /* kit: a dev cheat was used: nothing counts */
    bool       cheat_infinite_lives;
    bool       cheat_immortal;       /* kit: nothing can destroy the craft (dev cheat) */
    bool       demo;                 /* kit */
    int        speed_percent;        /* kit: < 100: a slowed game, no hi-score (accessibility) */
    float      shake_strength;       /* kit: 0..1 from the settings (accessibility) */

    Piloting   piloting;        /* how the craft answers (game/flight.h) */
    Piloting   piloting_flown;  /* the most helpful option flown this run (Classic < Assisted < Steady): its score's mark */
    Craft      craft;
    bool       alive;           /* false from a crash until the next craft waits on the pad */
    float      dead_time;       /* seconds since the crash (while !alive) */
    float      look_speed;      /* the MOUSE SPEED setting: times the tuned mouse-look rates (1 = as tuned) */
    bool       look_invert;     /* the INVERT AIM setting: the mouse moved up aims nearer */
    float      aim_pitch;       /* radians below level that the guns point (the mouse's up and down) */
    bool       hold_on;         /* the HEIGHT HOLD: an autopilot keeps the craft hold_height over the ground */
    float      hold_height;     /* units over the ground it holds (0: it settles and lands) */
    float      cam_yaw, cam_prev_yaw;   /* the camera's facing (radians, 0 = north): it swings round
                                           behind the craft's travel; the controls are relative to it */
    float      fire_cooldown;   /* seconds until the next shot may leave */
    bool       wave_life_lost;  /* a craft was lost this wave (the "flawless" flag) */
    Shot       shots[SHOT_MAX];
    Land       land;
    Trees      trees;
    Blight     blight;
    Enemies    enemies;
    Structures structures;      /* growths, sites and flak on the ground (game/structures.h, game/ground.h) */
    Guardian   guardian;        /* the last sector of a world: its guardian (game/guardians.h) */
    Lock       lock;            /* the target, its lock and the lead sight (game/lock.h) */
    LockMode   lock_mode;       /* the TARGET LOCK setting (the demo: AUTO) */
    Arsenal    arsenal;         /* the five weapons, their ammo and levels (game/arsenal.h) */
    Pickups    pickups;         /* the crates of ammo and upgrades (game/pickups.h) */
    Campaign   campaign;        /* MODE_CAMPAIGN: the missions, the one flown, what is won (game/campaign.h) */
    Vec3       beam_from, beam_to;   /* the LANCE's last beam, shown for beam_time seconds */
    float      beam_time;
    float      muzzle_flash;    /* seconds left of the guns' flash after a shot */
    SoundCues  cues;            /* what the sound-only events last saw (game/sound_cues.h): never read by the rules */

    ParticleSystem particles;   /* effects only: never read by the rules */
    Particles3     effects3;    /* 3D effects (exhaust, explosions, spores): never read by the rules */
    EventQueue     events;      /* kit: this tick's events; the App dispatches them */
} World;

/* ---- kit: the functions the engine calls --------------------------------- */

/* Starts a fresh game at wave 1's intro: makes the land and puts the craft
 * over the home pad. Emits EVT_GAME_STARTED and EVT_WAVE_STARTED. 'setup'
 * is only read (and copied): it may even point at w->setup itself. */
void world_start(World *w, const GameSetup *setup);

/* One fixed tick (dt is always GAME_TICK_DT). The events queue is cleared
 * at the start of every update, so it holds only this tick's events. */
void world_update(World *w, const Input *in, float dt);

/* Draws the land, the craft and the HUD (world_draw.c). 'alpha' (0..1)
 * interpolates between the last two ticks. 'art' may be NULL. */
void world_draw(const World *w, Renderer *r, const Art *art, Uint64 ui_tick, float alpha);

/* True if this run may enter the high-score tables: no cheat, full speed,
 * not the demo. */
bool world_hiscore_counts(const World *w);

/* The accessibility game speed (100 / 85 / 70 %): below 100 marks the run. */
void world_set_speed(World *w, int percent);

/* How intense the adaptive music should be, 0 (calm) .. 1 (full). */
float world_music_intensity(const World *w);

/* The engine's GAME_MUSIC_WANTED hook (game/soundtrack.c): this world's
 * loop first, then the ones to have ready; returns how many (up to 5). */
int skimmer_music_wanted(const World *w, MusicId want[5]);

/* Auto-fire (accessibility): holds FIRE in the given input copy. */
void world_apply_autofire(const World *w, Input *in);

/* Dev cheats (Debug builds bind keys to them; the tests call them directly).
 * Each marks the run cheated: it never enters the tables or counts for
 * achievements. */
void world_cheat_set_infinite_lives(World *w, bool on);
void world_cheat_set_immortal(World *w, bool on);   /* nothing can destroy the craft */
void world_cheat_skip_wave(World *w);               /* straight to the next wave's intro */
void world_cheat_clear_wave(World *w);              /* the wave ends now */

/* ---- the game's own (the drawing, the demo bot and the tests use these) -- */

/* Debug builds: the engine's GAME_DEV_SCENE hook (game/dev.c): at stage 0
 * before a scene's NEON_WAVE jump, at stage 1 after it (NEON_BLIGHT_STEPS). */
void skimmer_dev_scene(World *w, int stage);

/* The game's own settings (game/settings.def), by GameSettingId: the engine
 * calls this (GAME_APPLY_SETTINGS) after every change and every start of a
 * game. The piloting option is kept for "play again"; the demo keeps its own. */
void skimmer_apply_settings(World *w, const int *values);


/* For the game's own files (game/weapons.c): an event out (to sounds,
 * stats and achievements), and points (times the difficulty's multiplier). */
void world_emit(World *w, EventType type, int value);
void world_add_score(World *w, int points);

/* Starts sector 'sector' now: its land, trees, blight, seeders and a craft
 * on the home pad, at its intro (the campaign starts its missions so). */
void world_start_sector(World *w, int sector);

/* Seconds the current sector's intro lasts (a new world's is longer). */
float world_intro_time(const World *w);

/* How many blight sources wave 'wave' starts with. */
int world_blight_sources(int wave);

/* How many seeders sector 'wave' starts with (its world's extra included). */
int world_seeders(int wave);

/* Where every craft starts: resting on the middle of the home pad. */
Vec3 world_start_position(const World *w);

/* What the pilot asks for this tick: the lean from the MOVE axes (W A S D
 * or the left stick), relative to the way the camera faces (W = ahead); the
 * thrust from the height hold, or (hold off) from CLIMB and DESCEND. */
FlightInput world_controls(World *w, const Input *in);

/* Looking round (MOUSE-LOOK): the mouse's sideways motion, or the LOOK_X
 * axis (the arrows, the right stick), turns the camera (the facing, the way
 * to fly and fire); its up and down motion, or LOOK_Y, tips the aim. */
void world_look(World *w, const Input *in, float dt);

/* The way the guns point for a camera facing 'yaw' with the aim 'pitch'
 * radians below level. A unit vector. */
Vec3 world_gun_direction(float yaw, float pitch);

/* Where a shot fired now would land ('impact'); false if nowhere. */
bool world_aim(const World *w, Vec3 *impact);

/* The camera for drawing the world with the craft at 'craft' and the
 * camera facing 'yaw' (both between two ticks): behind the craft and
 * above, pitched down. */
void world_view(const World *w, Vec3 craft, float yaw, View3 *view);
