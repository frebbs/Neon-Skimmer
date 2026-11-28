/* =============================================================================
 * game/ship.h: the three craft the player can fly
 *
 * Every craft plays by the same rules; they differ in handling and loadout:
 *
 *   THE SKIMMER   balanced: the delta-winged craft; always open
 *   THE KESTREL   light: more thrust, a quick lean, less drag, a small tank
 *                 and tighter landings; lance-heavy (unlocked in the DUNES)
 *   THE HAULER    heavy: four engines, sluggish, a big tank, forgiving
 *                 landings and a bigger rack; mortar-heavy (unlocked by the
 *                 achievement HUNTER ACE: 8 hunters brought down over any games)
 *
 * Each has its own 3D shape (game/craft_shape.c).
 *
 * The table is data in code (a ShipDef per craft); its NUMBERS come from
 * data/tuning.cfg (one row per number, a column per craft: ship_speed...).
 *
 * UNLOCKS are decided by events (ship_unlocked_by): the App listens on the
 * event bus and remembers what was earned in the save file, so the game
 * rules never know which craft are open.
 *
 * The kit uses ShipType, SHIP_COUNT, ship_def (name, about, unlock_text,
 * color and the three numbers the launch screen prints), ship_unlocked_by
 * and ship_draw. The save file has room for three craft.
 * ============================================================================= */
#pragma once

#include <stddef.h>   /* size_t */

#include <stdbool.h>
#include "core/events.h"
#include "core/math.h"
#include "render/renderer.h"
#include "render/art.h"

typedef enum ShipType {
    SHIP_BALANCED,   /* "THE SKIMMER" */
    SHIP_FAST,       /* "THE KESTREL" */
    SHIP_HEAVY,      /* "THE HAULER" */
    SHIP_COUNT
} ShipType;

typedef struct ShipDef {
    const char *name;         /* "THE KESTREL" */
    const char *about;        /* one line for the launch screen */
    const char *unlock_text;  /* how to earn it ("" for the one that is always open) */
    ArtId       art;          /* its sprite */
    Color       color;        /* its neon colour (the vector hull, its name) */
    /* Filled in from the tuning file every time the row is read: */
    float thrust, fuel, drag, lean, landing, rack;   /* x the shared flight and rack numbers (the craft_* rows) */
    float draw_scale;         /* x its drawn size */
    int   loadout[5];         /* rounds of each weapon a new craft carries, by WeaponId (the pulse's unused) */
    /* The engine's own launch-screen line (used only without GAME_SHIP_STATS): kept for it. */
    float speed, shot_speed, hit_radius;
    int   extra_shots;
} ShipDef;

/* The craft's row (an out-of-range type gives the balanced one's). The
 * pointer is into a static table: never free it, and read it at once (the
 * next call may refresh the numbers). */
const ShipDef *ship_def(ShipType type);

/* The launch screen's line of numbers about a craft (the engine's hook
 * GAME_SHIP_STATS, game/game_info.h): into 'text', 'size' bytes. */
void skimmer_ship_stats(const ShipDef *def, char *text, size_t size);

/* The achievement that opens craft 'ship' (the engine's GAME_SHIP_ACHIEVEMENT,
 * a ShipType as an int), or NULL: the Hauler's is "hunter_ace". */
const char *skimmer_ship_achievement(int ship);

/* True if event 'e' earns craft 'type': the Dart on reaching wave
 * tune.ship_unlock_wave, the Wedge on reaching the top combo. Never from a
 * cheated game or the demo; never for the balanced craft (it needs no earning). */
bool ship_unlocked_by(ShipType type, const GameEvent *e);

/* Draws craft 'type' centred on 'pos', 'height' units tall at scale 1 (its
 * own draw_scale is applied here), leaning by 'tilt' (-1..1) and lit by
 * 'lit' (1 = normal). The sprite if 'art' has it, else the vector hull.
 * 'art' may be NULL. */
void ship_draw(Renderer *r, const Art *art, ShipType type, Vec2 pos, float height, float tilt, float lit);
