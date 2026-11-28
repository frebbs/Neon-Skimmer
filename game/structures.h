/* =============================================================================
 * game/structures.h: the things on the ground (growths, sites, flak)
 *
 * Three kinds (DESIGN.md, "On the ground"):
 *   GROWTH  a spire of the blight. It rises out of THICK blight (a patch of
 *           tiles dense enough: tune.growth_patch_tiles of the square
 *           tune.structure_patch_radius tiles round a tile), grows to its
 *           full height in tune.growth_grow_time seconds, keeps its tile
 *           blighted, and every tune.growth_launch_time seconds launches a
 *           new SEEDER (game/enemies.h). A few hits burn it down. A sector
 *           cannot end while one stands.
 *   SITE    a settlement to defend: a few on dry land each sector, never on
 *           or beside a pad. The blight round it and the hunters' bolts wear
 *           its HEALTH (1 = whole) down; at 0 it is LOST.
 *   FLAK    a blighted turret on thick blight, from sector
 *           tune.flak_first_sector on. While the craft is within
 *           tune.flak_range and lower than tune.flak_ceiling over it, it
 *           fires slow SHELLS at where the craft is going; a shell bursts
 *           when its fuse runs out, and a burst within tune.flak_burst_radius
 *           destroys the craft. A few hits destroy the turret.
 * All three are solid: flying into one is a crash.
 *
 * Like game/enemies.h, structures_step only MOVES things and reports what
 * happened; the World turns that into score, events and crashes
 * (game/ground.c). The pool has its own random numbers (Structures.rng,
 * seeded for each sector), so the rest of the rules draw the same numbers
 * whatever happens on the ground. A fixed pool, no malloc; the World owns it.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "core/rng.h"
#include "game/blight.h"
#include "game/enemies.h"
#include "game/land.h"
#include "game/trees.h"
#include "render3d/math3d.h"

typedef enum StructureKind {
    STRUCTURE_GROWTH,
    STRUCTURE_SITE,
    STRUCTURE_FLAK,
    STRUCTURE_KIND_COUNT
} StructureKind;

enum { STRUCTURE_MAX = 32, FLAK_SHELL_MAX = 24 };

typedef struct Structure {
    Vec3          base;     /* where it stands on the ground (the middle of its tile) */
    int           tile_i, tile_j;
    StructureKind kind;
    float         health;   /* GROWTH and FLAK: hits left; SITE: 0..1 (1 = whole) */
    float         grown;    /* 0..1: how far it has risen (a GROWTH grows; the others stand at 1) */
    float         timer;    /* GROWTH: seconds to the next seeder; FLAK: to the next shell */
    float         age;      /* seconds standing (for the drawing's pulse) */
    float         flash;    /* seconds left of the flash a hit gives (drawing only) */
    bool          active;   /* false once burnt, destroyed or lost */
} Structure;

typedef struct FlakShell {
    Vec3  pos, prev_pos;
    Vec3  vel;
    float fuse;             /* seconds until it bursts */
    bool  active;
} FlakShell;

typedef struct Structures {
    Structure items[STRUCTURE_MAX];
    FlakShell shells[FLAK_SHELL_MAX];
    Rng       rng;          /* the ground's own randomness (seeded each sector) */
    float     check_timer;  /* seconds to the next look for thick blight */
    int       sites_placed; /* sites this sector began with */
    int       sites_lost;   /* of them, lost so far */
} Structures;

/* What one step did, for the World to act on. */
typedef struct StructureReport {
    int  risen[STRUCTURE_KIND_COUNT];   /* new growths and turrets this step (by kind) */
    int  launched;                      /* seeders launched by growths: their places in 'launch_at' */
    Vec3 launch_at[4];
    int  fired;                         /* shells fired */
    int  bursts;                        /* shells that burst: the last one's place in 'burst_at' */
    Vec3 burst_at;
    bool craft_hit;                     /* a burst caught the craft */
    int  sites_hit;                     /* sites a bolt struck */
    int  site_lost;                     /* a site lost this step: its index, or -1 */
} StructureReport;

/* Empties the pool and seeds its randomness from 'seed'. */
void structures_clear(Structures *s, Uint64 seed);

/* Places up to 'count' SITES on dry land: off the pads (and
 * tune.blight_pad_margin + 1 tiles round them), off the trees, off the
 * blight (and tune.site_clear_radius tiles round it), tune.site_spacing
 * tiles apart. How many it placed (also in sites_placed). */
int structures_place_sites(Structures *s, const Land *land, const Trees *trees, const Blight *blight, int count);

/* Adds one structure on tile (i, j); its index, or -1 if the pool is full. */
int structures_spawn(Structures *s, const Land *land, StructureKind kind, int i, int j);

/* How many blighted tiles there are in the square tune.structure_patch_radius
 * tiles round tile (i, j), its own included. */
int structures_patch(const Blight *blight, int i, int j);

/* Looks for thick blight: up to 'tries' random blighted tiles whose patch
 * holds at least 'need' blighted tiles, tune.structure_spacing tiles from
 * every other structure and off the pads. True with the tile in (i, j). */
bool structures_find_thick(Structures *s, const Land *land, const Blight *blight, int need, int tries, int *i, int *j);

/* How many of 'kind' stand (a lost site does not). */
int structures_alive(const Structures *s, StructureKind kind);

/* Everything the ground can see about the craft and its enemies this tick. */
typedef struct StructureContext {
    const Land *land;
    Blight     *blight;          /* growths keep their tiles blighted */
    Vec3        craft, craft_vel;
    bool        craft_alive;
    bool        craft_safe;      /* resting on a pad: the turrets hold their fire */
    int         wave;            /* the sector: flak and growths rise from their first sectors */
    int         growth_max, flak_max;   /* the most of each at once (by difficulty) */
    bool        may_launch;      /* growths may launch seeders (the World has room for them) */
    Bolt       *bolts;           /* the hunters' bolts (BOLT_MAX of them), or NULL: one that strikes a site ends there */
} StructureContext;

/* One tick: growths rise out of thick blight and grow, keep their tiles
 * blighted and launch seeders; turrets rise in later sectors and fire;
 * shells fly and burst; sites wear down where the blight is round them
 * and where bolts strike them. */
void structures_step(Structures *s, const StructureContext *ctx, float dt, StructureReport *report);

/* The structure a shot travelling from 'from' to 'to' this tick passes
 * through (the nearest to 'from'), or -1. Sites are never shot: the
 * craft's own shots pass over them. */
int structures_hit_by(const Structures *s, Vec3 from, Vec3 to);

/* The structure the point 'p' is inside (they are solid), or -1. */
int structures_solid_at(const Structures *s, Vec3 p);

/* Takes 'damage' hits off structure 'n' (a growth or a turret); true if
 * that destroyed it (it is then inactive). */
bool structures_damage(Structures *s, int n, float damage);

/* A structure's height and solid radius, units (tune.*_height, *_radius). */
float structure_height(const Structure *st);
float structure_radius(StructureKind kind);

/* Removes every shell (a sector is over); the structures stay. */
void structures_end_attack(Structures *s);
