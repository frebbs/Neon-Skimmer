/* =============================================================================
 * game/pickups.h: crates of ammo and upgrades, floating over the land
 *
 * A downed seeder may leave an AMMO crate (tune.drop_seeder_chance), a
 * downed hunter leaves an UPGRADE crate, and each sector starts with a
 * supply crate over every outpost pad. A crate sinks to float
 * tune.pickup_height over the ground, turns slowly, and lasts
 * tune.pickup_life seconds (supply crates for the whole sector). The craft
 * collects it by flying within tune.pickup_radius of it across the ground,
 * anywhere from level with it to tune.pickup_reach_above over it (it is
 * drawn up: the craft need not skim the trees). A fixed pool in the
 * World; the World applies what a crate holds (game/world.c).
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "game/arsenal.h"
#include "game/land.h"
#include "render3d/math3d.h"

typedef enum PickupKind {
    PICKUP_AMMO,
    PICKUP_UPGRADE,
} PickupKind;

enum { PICKUP_MAX = 32 };   /* a supply crate over each of up to 15 outposts, and the drops */

typedef struct Pickup {
    Vec3       pos, prev_pos;
    PickupKind kind;
    WeaponId   weapon;
    float      age;        /* seconds since it appeared (its turn and bob) */
    float      life;       /* seconds left; below 0: lasts the sector */
    bool       active;
} Pickup;

typedef struct Pickups {
    Pickup items[PICKUP_MAX];
} Pickups;

void pickups_clear(Pickups *p);

/* A crate at 'pos' (it sinks to its floating height); false if the pool is full. 'lasting': for the whole sector. */
bool pickups_drop(Pickups *p, PickupKind kind, WeaponId weapon, Vec3 pos, bool lasting);

/* One tick: the crates sink, turn, age and expire. */
void pickups_step(Pickups *p, const Land *land, float dt);

/* The crate the craft at 'craft' is close enough to collect (the nearest), or -1. */
int pickups_touching(const Pickups *p, Vec3 craft);
