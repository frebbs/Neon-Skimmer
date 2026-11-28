/* =============================================================================
 * game/ship.c: the craft table, how each is earned, and how each is drawn
 * (see ship.h)
 * ============================================================================= */

#include "game/ship.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"
#include "game/craft_shape.h"

/* Names, texts, sprites and colours: design, so they stay in code. Not
 * 'const': SHIPS_row() writes the tuned numbers into the row it hands out. */
static ShipDef SHIPS[SHIP_COUNT] = {
    [SHIP_BALANCED] = {
        .name = "THE SKIMMER", .about = "BALANCED. A BIT OF EVERYTHING", .unlock_text = "",
        .art = ART_SHIP_A, .color = { 0.3f, 0.95f, 1.0f, 1.0f },
    },
    [SHIP_FAST] = {
        .name = "THE KESTREL", .about = "LIGHT AND QUICK. SMALL TANK. LANCES", .unlock_text = "REACH THE DUNES TO UNLOCK",   /* the sector is tune.ship_unlock_wave (DUNES 1 = sector realm_sectors + 1): keep the two in step */
        .art = ART_SHIP_B, .color = { 0.55f, 1.0f, 0.45f, 1.0f },
    },
    [SHIP_HEAVY] = {
        .name = "THE HAULER", .about = "HEAVY. BIG TANK. MORTARS", .unlock_text = "DOWN 8 HUNTERS OVER ANY GAMES",   /* the achievement hunter_ace (data/achievements.txt): keep the two in step */
        .art = ART_SHIP_C, .color = { 1.0f, 0.65f, 0.25f, 1.0f },
    },
};

/* A row of SHIPS with its numbers filled in from the tuning file, so the
 * code never reads a stale copy (F7 reloads the file while playing). Every
 * use of the table goes through here. */
static const ShipDef *SHIPS_row(int i)
{
    ShipDef *p = &SHIPS[i];
    p->thrust     = tune.craft_thrust[i];
    p->fuel       = tune.craft_fuel[i];
    p->drag       = tune.craft_drag[i];
    p->lean       = tune.craft_lean[i];
    p->landing    = tune.craft_landing[i];
    p->rack       = tune.craft_rack[i];
    p->draw_scale = tune.craft_draw_scale[i];
    p->loadout[0] = 0;
    p->loadout[1] = tune.loadout_scatter[i];
    p->loadout[2] = tune.loadout_lance[i];
    p->loadout[3] = tune.loadout_mortar[i];
    p->loadout[4] = tune.loadout_seeker[i];
    p->speed = p->thrust;
    p->shot_speed = p->hit_radius = 1.0f;
    p->extra_shots = 0;
    return p;
}

const ShipDef *ship_def(ShipType type)
{
    return SHIPS_row((type >= 0 && type < SHIP_COUNT) ? (int)type : (int)SHIP_BALANCED);
}

bool ship_unlocked_by(ShipType type, const GameEvent *e)
{
    if (e->cheated) return false;
    switch (type) {
    case SHIP_FAST:  return e->type == EVT_WAVE_STARTED && e->wave >= tune.ship_unlock_wave;
    case SHIP_HEAVY: return false;   /* an achievement opens it: skimmer_ship_achievement */
    case SHIP_BALANCED:
    case SHIP_COUNT:
    default:         return false;
    }
}

const char *skimmer_ship_achievement(int ship)
{
    return ship == SHIP_HEAVY ? "hunter_ace" : NULL;   /* the Hauler: hunters brought down over every game */
}

void ship_draw(Renderer *r, const Art *art, ShipType type, Vec2 pos, float height, float tilt, float lit)
{
    const ShipDef *def = ship_def(type);
    const float h = height * def->draw_scale;
    const Texture *tex = art_get(art, def->art);
    if (tex != NULL) {
        const Color white = { 1.0f, 1.0f, 1.0f, 1.0f };
        renderer_sprite(r, tex, pos, h * (float)tex->width / (float)tex->height, h, tilt * tune.player_tilt_angle, color_scale(white, lit));
        return;
    }
    craft_draw_model(r, type, pos, h, tilt, lit);   /* the 3D shape, turning (game/craft_shape.c) */
}

void skimmer_ship_stats(const ShipDef *def, char *text, size_t size)
{
    /* Short: the launch screen centres it under the craft, near the right edge. */
    SDL_snprintf(text, size, "THRUST %d%%   FUEL %d%%", (int)(def->thrust * 100.0f + 0.5f), (int)(def->fuel * 100.0f + 0.5f));
}
