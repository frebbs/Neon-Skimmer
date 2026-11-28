/* =============================================================================
 * game/arsenal.c: the craft's five weapons (see arsenal.h)
 * ============================================================================= */

#include "game/arsenal.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"

_Static_assert(sizeof tune.weapon_cooldown / sizeof tune.weapon_cooldown[0] == WEAPON_COUNT, "one weapon_* column per weapon");

static const char *const NAMES[WEAPON_COUNT] = { "PULSE", "SCATTER", "LANCE", "MORTAR", "SEEKER" };

static bool valid(WeaponId w)
{
    return w >= 0 && w < WEAPON_COUNT;
}

int arsenal_capacity(const Arsenal *a, WeaponId w)
{
    return valid(w) ? (int)((float)tune.weapon_ammo_max[w] * a->rack + 0.5f) : 0;
}

void arsenal_init(Arsenal *a, ShipType ship)
{
    SDL_memset(a, 0, sizeof *a);
    const ShipDef *def = ship_def(ship);
    a->rack = def->rack;
    for (int w = 0; w < WEAPON_COUNT; w++) {
        a->level[w] = 1;
        a->ammo[w] = w == WEAPON_PULSE ? 0 : SDL_clamp(def->loadout[w], 0, arsenal_capacity(a, (WeaponId)w));
    }
    a->selected = WEAPON_PULSE;
}

bool arsenal_ready(const Arsenal *a, WeaponId w)
{
    return valid(w) && (w == WEAPON_PULSE || a->ammo[w] > 0);
}

bool arsenal_select(Arsenal *a, WeaponId w)
{
    if (!arsenal_ready(a, w)) return false;
    a->selected = w;
    return true;
}

void arsenal_cycle(Arsenal *a, int step)
{
    for (int k = 1; k < WEAPON_COUNT; k++) {
        const WeaponId w = (WeaponId)(((int)a->selected + step * k + WEAPON_COUNT * 4) % WEAPON_COUNT);
        if (arsenal_select(a, w)) return;
    }
}

int arsenal_add_ammo(Arsenal *a, WeaponId w, int rounds)
{
    if (!valid(w) || w == WEAPON_PULSE || rounds <= 0) return 0;
    const int before = a->ammo[w];
    a->ammo[w] = SDL_min(before + rounds, arsenal_capacity(a, w));
    return a->ammo[w] - before;
}

bool arsenal_upgrade(Arsenal *a, WeaponId w)
{
    if (!valid(w) || a->level[w] >= WEAPON_LEVEL_MAX) return false;
    a->level[w]++;
    return true;
}

bool arsenal_spend(Arsenal *a)
{
    if (a->selected == WEAPON_PULSE) return false;
    if (a->ammo[a->selected] > 0) a->ammo[a->selected]--;
    if (a->ammo[a->selected] > 0) return false;
    a->selected = WEAPON_PULSE;
    return true;
}

float arsenal_cooldown(const Arsenal *a, WeaponId w)
{
    if (!valid(w)) return 1.0f;
    /* Each level above the first: a little quicker. */
    return tune.weapon_cooldown[w] * SDL_powf(tune.weapon_level_rate, (float)(a->level[w] - 1));
}

const char *weapon_name(WeaponId w)
{
    return valid(w) ? NAMES[w] : "";
}
