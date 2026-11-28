/* =============================================================================
 * game/realms.h: the worlds (VERDANT, DUNES, REEF...) and their sectors
 *
 * A game is a run of SECTORS (the engine calls each one a "wave": its
 * events, its stats). Sector n belongs to a world (game/realms.def), each
 * world being tune.realm_sectors sectors; after the last world the first
 * comes round again. A world decides its land (height, sea, hills, pads),
 * its trees, its wind, how fast the blight spreads and its colours.
 * ============================================================================= */
#pragma once

#include "render/renderer.h"   /* Color */

typedef enum RealmId {
#define GAME_REALM(id, name, line) REALM_##id,
#include "game/realms.def"
#undef GAME_REALM
    REALM_COUNT
} RealmId;

/* The world of sector 'sector' (1, 2, ...), and which of its sectors it is
 * (1 .. realm_sector_count()). */
RealmId realm_of_sector(int sector);
int     realm_sector_in(int sector);
int     realm_sector_count(void);
/* True if 'sector' is the last of its world. */
bool    realm_last_sector(int sector);

const char *realm_name(RealmId r);
const char *realm_line(RealmId r);

/* A world's colours (vector look): the land's outline from its lowlands to
 * its peaks, the sea's outline and fill, its trees, its sky. */
typedef struct RealmLook {
    Color low, mid, high;
    Color sea_line, sea_fill;
    Color plants[2];   /* the outline of a healthy tree: [0] the world's main kind, [1] its other (trees_realm_kind) */
    Color sky;         /* the sky's tint at the horizon (game/backdrop.h), fading up into the dark */
} RealmLook;

const RealmLook *realm_look(RealmId r);
