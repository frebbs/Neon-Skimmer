/* =============================================================================
 * game/arsenal.h: the craft's five weapons, their ammo and their levels
 *
 *   PULSE    the standard shot; never runs out. Level 2 fires faster,
 *            level 3 fires two at once.
 *   SCATTER  a spread of pellets: a patch of blight at a time. More
 *            pellets each level.
 *   LANCE    a straight energy beam (no fall): the answer to a hunter.
 *            Each level cleans a wider spot where it strikes.
 *   MORTAR   a heavy shell that bursts where it lands: a wide circle of
 *            blight cleaned, and enemies near it caught. Bigger each level.
 *   SEEKER   missiles that turn after the locked target (game/lock.h).
 *            One more in each salvo each level.
 * Every weapon but the PULSE uses one round per trigger pull; ammo and
 * upgrades come in crates (game/pickups.h). An empty weapon gives way to
 * the PULSE. Pure data and rules: the World owns the Arsenal; every number
 * is a column of the weapon_* tuning rows.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "game/ship.h"   /* ShipType: each craft its own loadout */

typedef enum WeaponId {
    WEAPON_PULSE,
    WEAPON_SCATTER,
    WEAPON_LANCE,
    WEAPON_MORTAR,
    WEAPON_SEEKER,
    WEAPON_COUNT
} WeaponId;

enum { WEAPON_LEVEL_MAX = 3 };

typedef struct Arsenal {
    float    rack;                  /* x weapon_ammo_max: the craft's rack (game/ship.h) */
    int      ammo[WEAPON_COUNT];    /* rounds left (the PULSE's is not used) */
    int      level[WEAPON_COUNT];   /* 1 .. WEAPON_LEVEL_MAX */
    WeaponId selected;
} Arsenal;

/* A new craft's rack: every weapon at level 1, the craft's own loadout
 * (game/ship.h), the PULSE in hand. Its rack holds what the craft allows. */
void arsenal_init(Arsenal *a, ShipType ship);

/* The most rounds of 'w' the rack holds. */
int arsenal_capacity(const Arsenal *a, WeaponId w);

/* True if 'w' can fire now (the PULSE always; the rest with ammo). */
bool arsenal_ready(const Arsenal *a, WeaponId w);

/* Takes 'w' in hand if it is ready; false if not. */
bool arsenal_select(Arsenal *a, WeaponId w);

/* The next ready weapon after the one in hand ('step' +1) or before it (-1). */
void arsenal_cycle(Arsenal *a, int step);

/* Adds rounds to 'w', up to its most; how many were taken. */
int arsenal_add_ammo(Arsenal *a, WeaponId w, int rounds);

/* Raises 'w' one level; false (nothing changed) at the top. */
bool arsenal_upgrade(Arsenal *a, WeaponId w);

/* Spends a round of the weapon in hand (the PULSE spends nothing). True if
 * that emptied it, and the PULSE is now in hand. */
bool arsenal_spend(Arsenal *a);

/* Seconds between trigger pulls of 'w' at its level. */
float arsenal_cooldown(const Arsenal *a, WeaponId w);

/* The weapon's name for the HUD ("PULSE"...). */
const char *weapon_name(WeaponId w);
