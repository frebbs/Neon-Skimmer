/* =============================================================================
 * game/guardians.h: each world's GUARDIAN, the boss of its last sector
 *
 * The last sector of every world (sector 3, 6, 9, 12, 15, then round again:
 * realm_last_sector) has a guardian (DESIGN.md, "Guardians"). It comes in
 * when the land is first clean, or tune.guardian_arrive_time seconds into
 * the sector, whichever is sooner, and the sector cannot end until it is
 * down. Each world has its own, with its own shape, movement and attack:
 *   VERDANT  THE BROODHIVE    a hive that drifts round the craft, plants
 *                             groves of blight under itself, drops seeders
 *                             and sprays fans of bolts.
 *   DUNES    THE DUNE RAM     skims the sand circling the craft, rears,
 *                             then CHARGES straight at where it was;
 *                             touching it is a crash. A fan of bolts after.
 *   REEF     THE TIDE SERPENT leaps out of the sea past the craft in an
 *                             arc, spitting bolts at the top, and dives
 *                             again: under the waves no shot reaches it.
 *   CRAGS    THE CRAG BASTION a gun platform that hops from peak to peak
 *                             and, perched, fires aimed bursts that lead
 *                             the craft.
 *   FROST    THE SHARD MOTHER a crystal hovering high round the craft that
 *                             sheds SHARDS (hunters) and rings of bolts.
 * Every guardian takes several hits (tune.guardian_hp, times the
 * difficulty's tune.guardian_hp_scale), each weapon striking for its
 * tune.guardian_damage.
 *
 * HOW IT FITS. While it fights, the guardian is an Enemy of kind
 * ENEMY_GUARDIAN in the World's enemy pool (game/enemies.h), so the shots,
 * the lance, the mortar's burst, the seekers and the target lock all find
 * it like any enemy; this Guardian is the rest of its state (its health,
 * its pattern, the serpent's body). A strike on it goes through
 * guardian_struck instead of bringing it down at once. Plain data embedded
 * in the World, no pointers kept, no malloc.
 *
 * The rules (guardians.c, guardian_moves.c) never draw; the drawing is in
 * guardian_draw.c, the shapes in guardian_shapes.c.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "core/rng.h"
#include "game/arsenal.h"
#include "game/blight.h"
#include "game/enemies.h"
#include "game/land.h"
#include "game/realms.h"

struct World;   /* game/world.h (which includes this file): only pointers to it here */

typedef enum GuardianState {
    GUARDIAN_NONE,       /* not this sector (not the last of its world) */
    GUARDIAN_WAITING,    /* this sector has one: it has not come in yet */
    GUARDIAN_FIGHTING,   /* in the enemy pool, at Guardian.slot */
    GUARDIAN_BEATEN,     /* brought down: the sector may end */
} GuardianState;

/* The steps of the patterns (Guardian.mode); which ones a guardian uses is
 * its own (guardian_moves.c). */
typedef enum GuardianMode {
    GMODE_CIRCLE,   /* the ram wheels round the craft; the others' plain movement */
    GMODE_REAR,     /* the ram slows and turns to the craft: it is about to charge */
    GMODE_CHARGE,   /* the ram's charge, straight along Guardian.dir */
    GMODE_UNDER,    /* the serpent under the waves (hidden) */
    GMODE_LEAP,     /* the serpent's arc from Guardian.from to Guardian.goal */
    GMODE_HOP,      /* the bastion flying to its next perch, Guardian.goal */
    GMODE_PERCH,    /* the bastion on its peak, firing */
} GuardianMode;

enum { GUARDIAN_TRAIL = 14 };   /* the serpent's body: this many segments behind its head */

typedef struct Guardian {
    GuardianState state;
    RealmId       realm;         /* whose guardian it is (its world) */
    int           slot;          /* its index in Enemies.items while it fights */
    int           hp, hp_max;    /* hits left, and the most (for the health bar) */
    float         wait;          /* seconds of the sector it has waited (it comes at tune.guardian_arrive_time) */
    float         time;          /* seconds since it came in */
    float         fire_timer;    /* seconds to its next attack */
    float         brood_timer;   /* seconds to its next brood (seeder, shard) or grove */
    float         mode_time;     /* seconds in this step of its pattern */
    GuardianMode  mode;
    float         orbit;         /* radians round the craft it holds (hive, ram, mother) */
    Vec3          from, goal;    /* the serpent's leap from and to; the bastion's perch */
    Vec3          dir;           /* the ram's charge: the way it goes (length 1) */
    bool          fired;         /* the serpent: it has spat at the top of this leap */
    float         flash;         /* seconds of the white flash of a strike (drawing only reads it) */
    Vec3          trail[GUARDIAN_TRAIL];   /* the serpent's body, [0] nearest the head */
    float         trail_timer;   /* seconds to the next step of the body */
} Guardian;

/* What one step of a guardian's pattern did, for guardians.c to act on. */
typedef struct GuardianReport {
    int  fired;          /* bolts fired */
    int  seeded;         /* blighted tiles planted */
    int  seeders, shards;   /* seeders and hunters it sent out */
    Vec3 seeded_at;
    bool rammed;         /* its body touched the craft */
} GuardianReport;

/* What the pattern may read and change (guardian_moves.c is given this, not the World). */
typedef struct GuardianWorld {
    Enemies    *enemies;
    Blight     *blight;
    const Land *land;
    Rng        *rng;
    Vec3        craft, craft_vel;   /* the craft (its copy nearest the guardian) and its speed */
    bool        craft_alive;
} GuardianWorld;

/* ---- the World's part (guardians.c) ---------------------------------------- */

/* A new sector: a guardian waits if it is the last of its world. */
void guardian_sector_start(Guardian *g, int sector);

/* One tick of PHASE_PLAYING: it comes in when due, moves, attacks, is
 * checked against the craft. True if it touched the craft (a crash: the
 * World decides, game/world.c). */
bool guardian_update(struct World *w, float dt);

/* A shot, beam or burst struck enemy 'index' with 'weapon': if that is the
 * guardian, it takes the damage (and may go down) and this says true; the
 * caller then does nothing more. False: not the guardian. */
bool guardian_struck(struct World *w, int index, WeaponId weapon);

/* True unless a guardian is still to be beaten this sector. */
bool guardian_allows_end(const Guardian *g);

/* The dev cheat that clears a sector: the guardian counts as beaten. */
void guardian_cheat_beat(Guardian *g);

/* Its name (THE BROODHIVE...) and the line under it when it comes in. */
const char *guardian_name(RealmId realm);
const char *guardian_line(RealmId realm);

/* Its hit points for 'difficulty' in 'sector' (more each time round the worlds). */
int guardian_hit_points(RealmId realm, int difficulty, int sector);

/* Brings a guardian in now at 'pos' (the arrival and the tests); false if the pool is full. */
bool guardian_spawn(Guardian *g, Enemies *e, int sector, int difficulty, Vec3 pos);

/* ---- the patterns (guardian_moves.c) ---------------------------------------- */

/* One tick of the guardian's own movement and attack. 'n' is its Enemy. */
void guardian_move(Guardian *g, Enemy *n, const GuardianWorld *gw, float dt, GuardianReport *report);
