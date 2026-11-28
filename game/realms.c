/* =============================================================================
 * game/realms.c: the worlds' names, colours, and which sector is where
 *
 * The colours are art direction, so they stay in code (as the land's other
 * colours do in land_draw.c); every number a designer tunes is in
 * data/tuning.cfg, one column per world.
 * ============================================================================= */

#include "game/realms.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"

/* The tune.*[REALM_COUNT] rows must have one column per world. */
_Static_assert(sizeof tune.realm_wind / sizeof tune.realm_wind[0] == REALM_COUNT, "one realm_* column per world");

static const char *const NAMES[REALM_COUNT] = {
#define GAME_REALM(id, name, line) [REALM_##id] = (name),
#include "game/realms.def"
#undef GAME_REALM
};

static const char *const LINES[REALM_COUNT] = {
#define GAME_REALM(id, name, line) [REALM_##id] = (line),
#include "game/realms.def"
#undef GAME_REALM
};

static const RealmLook LOOKS[REALM_COUNT] = {
    /* Teal lowlands, violet hills, magenta peaks; a deep blue sea; lime
     * spires and sea-green orbs; a night sky with a hint of teal. */
    [REALM_VERDANT] = { { 0.10f, 0.85f, 0.90f, 1.0f }, { 0.55f, 0.35f, 1.00f, 1.0f }, { 1.00f, 0.30f, 0.85f, 1.0f },
                        { 0.12f, 0.30f, 1.00f, 1.0f }, { 0.01f, 0.02f, 0.09f, 1.0f },
                        { { 0.45f, 1.00f, 0.30f, 1.0f }, { 0.20f, 1.00f, 0.70f, 1.0f } },
                        { 0.03f, 0.10f, 0.14f, 1.0f } },
    /* Amber sand, gold crests, white-hot ridges; the odd dry hollow; green
     * cacti and dry orange spires; a warm ember sky. */
    [REALM_DUNES]   = { { 0.95f, 0.45f, 0.10f, 1.0f }, { 1.00f, 0.70f, 0.20f, 1.0f }, { 1.00f, 0.95f, 0.70f, 1.0f },
                        { 0.60f, 0.35f, 0.15f, 1.0f }, { 0.06f, 0.03f, 0.01f, 1.0f },
                        { { 0.65f, 0.90f, 0.25f, 1.0f }, { 1.00f, 0.55f, 0.35f, 1.0f } },
                        { 0.18f, 0.07f, 0.02f, 1.0f } },
    /* Lime beaches, green islands; a bright cyan lagoon; green palms and
     * cyan orbs; a sea-green sky. */
    [REALM_REEF]    = { { 0.70f, 1.00f, 0.30f, 1.0f }, { 0.20f, 0.95f, 0.50f, 1.0f }, { 0.20f, 0.80f, 0.75f, 1.0f },
                        { 0.10f, 0.95f, 1.00f, 1.0f }, { 0.00f, 0.05f, 0.08f, 1.0f },
                        { { 0.30f, 1.00f, 0.45f, 1.0f }, { 0.10f, 0.90f, 0.95f, 1.0f } },
                        { 0.01f, 0.13f, 0.14f, 1.0f } },
    /* Deep violet valleys, blue rock, white snowy peaks; pale lavender
     * needles of rock and green spires; a violet sky. */
    [REALM_CRAGS]   = { { 0.45f, 0.20f, 0.95f, 1.0f }, { 0.35f, 0.55f, 1.00f, 1.0f }, { 0.95f, 0.95f, 1.00f, 1.0f },
                        { 0.30f, 0.20f, 0.80f, 1.0f }, { 0.02f, 0.01f, 0.06f, 1.0f },
                        { { 0.72f, 0.70f, 1.00f, 1.0f }, { 0.30f, 0.90f, 0.60f, 1.0f } },
                        { 0.10f, 0.04f, 0.18f, 1.0f } },
    /* Pale blue ice, white fields, a dark frozen sea; white ice crystals
     * and frosted spires; a cold blue sky. */
    [REALM_FROST]   = { { 0.55f, 0.80f, 1.00f, 1.0f }, { 0.80f, 0.92f, 1.00f, 1.0f }, { 1.00f, 1.00f, 1.00f, 1.0f },
                        { 0.35f, 0.60f, 0.90f, 1.0f }, { 0.02f, 0.04f, 0.08f, 1.0f },
                        { { 0.85f, 0.95f, 1.00f, 1.0f }, { 0.50f, 0.80f, 1.00f, 1.0f } },
                        { 0.05f, 0.12f, 0.24f, 1.0f } },
};

static RealmId valid(RealmId r)
{
    return (r >= 0 && r < REALM_COUNT) ? r : REALM_VERDANT;
}

int realm_sector_count(void)
{
    return SDL_max(tune.realm_sectors, 1);
}

RealmId realm_of_sector(int sector)
{
    return (RealmId)(((SDL_max(sector, 1) - 1) / realm_sector_count()) % REALM_COUNT);
}

int realm_sector_in(int sector)
{
    return (SDL_max(sector, 1) - 1) % realm_sector_count() + 1;
}

bool realm_last_sector(int sector)
{
    return realm_sector_in(sector) == realm_sector_count();
}

const char *realm_name(RealmId r)      { return NAMES[valid(r)]; }
const char *realm_line(RealmId r)      { return LINES[valid(r)]; }
const RealmLook *realm_look(RealmId r) { return &LOOKS[valid(r)]; }
