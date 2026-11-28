/* =============================================================================
 * game/shots.h: the craft's shots
 *
 * A shot leaves the craft's nose with the craft's own speed added, and
 * falls under gravity like everything else: leaning forward points the
 * nose down at the ground ahead. It ends on the ground (where it cleans
 * the blight), on a tree, or when its time runs out.
 *
 * shots_step only MOVES the shots and reports what they hit; the World
 * decides what a hit does (game/world.c). A fixed pool, no malloc.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "game/land.h"
#include "game/trees.h"
#include "game/arsenal.h"
#include "render3d/math3d.h"

enum { SHOT_MAX = 24, SHOT_HITS_MAX = SHOT_MAX };

typedef struct Shot {
    Vec3  pos, prev_pos;   /* prev_pos: last tick's, for drawing a streak */
    Vec3  vel;
    float life;            /* seconds left */
    WeaponId weapon;       /* what fired it: the PULSE, a SCATTER pellet, a MORTAR shell, a SEEKER (game/arsenal.h) */
    int   target;          /* a SEEKER's target (an enemy's index), or -1 */
    bool  active;
} Shot;

typedef enum ShotHitKind {
    SHOT_HIT_GROUND,   /* landed on the ground (or the sea) at 'at' */
    SHOT_HIT_TREE,     /* struck tree 'tree' */
} ShotHitKind;

typedef struct ShotHit {
    ShotHitKind kind;
    Vec3        at;
    int         tree;
    WeaponId    weapon;   /* what the shot was */
} ShotHit;

/* Fires one shot from 'pos' at 'vel' if the pool has room; true if it did.
 * A PULSE shot (shots_fire), or any weapon's (shots_fire_weapon, lasting
 * 'life' seconds). A SEEKER does not fall. */
bool shots_fire(Shot shots[SHOT_MAX], Vec3 pos, Vec3 vel);
bool shots_fire_weapon(Shot shots[SHOT_MAX], Vec3 pos, Vec3 vel, WeaponId weapon, float life, int target);

/* Moves every shot one tick (gravity, the world's wrap) and ends those that
 * hit something or ran out of time. The hits are written to 'hits' (room
 * for SHOT_HITS_MAX); returns how many. */
int shots_step(Shot shots[SHOT_MAX], const Land *land, const Trees *trees, float dt, ShotHit hits[SHOT_HITS_MAX]);

/* Where a shot fired from 'pos' at 'vel' would come down on the land
 * (the same steps as shots_step, trees ignored), in 'impact'. False if it
 * would not land before its time runs out. For the aim marker and the bot. */
bool shots_predict(Vec3 pos, Vec3 vel, const Land *land, Vec3 *impact);

/* How many shots are flying. */
int shots_flying(const Shot shots[SHOT_MAX]);
