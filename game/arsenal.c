/* =============================================================================
 * game/arsenal.c: the craft's five weapons on the engine's rack (see arsenal.h)
 * ============================================================================= */

#include "game/arsenal.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"

_Static_assert(sizeof tune.weapon_cooldown / sizeof tune.weapon_cooldown[0] == WEAPON_COUNT, "one weapon_* column per weapon");
_Static_assert((int)WEAPON_COUNT <= (int)RACK_MAX, "the five weapons fit the engine's rack");

static const char *const NAMES[WEAPON_COUNT] = { "PULSE", "SCATTER", "LANCE", "MORTAR", "SEEKER" };

static bool valid(WeaponId w)
{
    return w >= 0 && w < WEAPON_COUNT;
}

void arsenal_init(Arsenal *a, ShipType ship)
{
    rack_init(a, WEAPON_COUNT, WEAPON_LEVEL_MAX, WEAPON_PULSE);
    a->unlimited[WEAPON_PULSE] = true;
    const ShipDef *def = ship_def(ship);
    for (int w = 1; w < WEAPON_COUNT; w++) {
        a->capacity[w] = (int)((float)tune.weapon_ammo_max[w] * def->rack + 0.5f);   /* the craft's rack: more or less room */
        rack_add(a, w, def->loadout[w]);
    }
}

int arsenal_capacity(const Arsenal *a, WeaponId w)
{
    return valid(w) ? a->capacity[w] : 0;
}

bool arsenal_ready(const Arsenal *a, WeaponId w)    { return rack_ready(a, (int)w); }
bool arsenal_select(Arsenal *a, WeaponId w)         { return rack_select(a, (int)w); }
void arsenal_cycle(Arsenal *a, int step)            { rack_cycle(a, step); }
int  arsenal_add_ammo(Arsenal *a, WeaponId w, int rounds) { return rack_add(a, (int)w, rounds); }
bool arsenal_upgrade(Arsenal *a, WeaponId w)        { return rack_upgrade(a, (int)w); }
bool arsenal_spend(Arsenal *a)                      { return rack_spend(a); }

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
