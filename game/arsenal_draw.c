/* =============================================================================
 * game/arsenal_draw.c: the weapon rack on the HUD, the crates, the beam
 *
 * The rack: five slots in a row at the bottom right (placed by the
 * engine's ui/inventory.h, the slot frames drawn by it too), each with its
 * weapon's sign, its number key, its rounds and its level as pips; the one
 * in hand bright, an empty one dim. The crates are small turning cubes in
 * their weapon's colour (an upgrade's outline gold). The LANCE's beam is a
 * bright line that fades in tune.lance_show_time, drawn in pieces sorted
 * with the rest of the scene.
 * ============================================================================= */

#include "game/arsenal_draw.h"

#include <stdio.h>
#include <SDL3/SDL.h>
#include "core/tuning.h"
#include "game/enemies.h"
#include "game/weapons.h"
#include "render/font.h"
#include "render/neon.h"
#include "render3d/mesh3d.h"
#include "ui/inventory.h"

static const Color GOLD = { 1.0f, 0.85f, 0.3f, 1.0f };
static const Color DIM  = { 0.3f, 0.45f, 0.55f, 0.7f };

/* The weapon's sign, 'h' tall, round 'c'. */
static void draw_sign(Renderer *r, WeaponId w, Vec2 c, float h, Color col)
{
    const float lw = 2.0f;
    switch (w) {
    case WEAPON_PULSE:     /* two short bolts */
        neon_line(r, vec2(c.x - h * 0.35f, c.y - h * 0.15f), vec2(c.x + h * 0.35f, c.y - h * 0.15f), lw, col);
        neon_line(r, vec2(c.x - h * 0.2f, c.y + h * 0.15f), vec2(c.x + h * 0.5f, c.y + h * 0.15f), lw, col);
        break;
    case WEAPON_SCATTER:   /* a fan of five dots */
        for (int k = -2; k <= 2; k++) renderer_rect(r, vec2(c.x + (float)k * h * 0.18f, c.y - SDL_fabsf((float)k) * h * 0.08f), 4.0f, 4.0f, col);
        break;
    case WEAPON_LANCE:     /* a long beam */
        neon_line(r, vec2(c.x - h * 0.45f, c.y), vec2(c.x + h * 0.45f, c.y), lw * 1.5f, col);
        break;
    case WEAPON_MORTAR: {  /* a shell: a ring */
        enum { SIDES = 10 };
        for (int k = 0; k < SIDES; k++) {
            const float a0 = (float)k * 2.0f * SDL_PI_F / (float)SIDES, a1 = (float)(k + 1) * 2.0f * SDL_PI_F / (float)SIDES;
            neon_line(r, vec2(c.x + SDL_cosf(a0) * h * 0.22f, c.y + SDL_sinf(a0) * h * 0.22f),
                      vec2(c.x + SDL_cosf(a1) * h * 0.22f, c.y + SDL_sinf(a1) * h * 0.22f), lw, col);
        }
        break;
    }
    case WEAPON_SEEKER:    /* a chevron */
        neon_line(r, vec2(c.x - h * 0.3f, c.y - h * 0.25f), vec2(c.x + h * 0.3f, c.y), lw, col);
        neon_line(r, vec2(c.x - h * 0.3f, c.y + h * 0.25f), vec2(c.x + h * 0.3f, c.y), lw, col);
        break;
    case WEAPON_COUNT:
        break;
    }
}

void arsenal_draw_rack(const World *w, Renderer *r, float text_size)
{
    const InventoryBar bar = { .anchor = HUD_BOTTOM_RIGHT, .margin_x = tune.hud_margin, .margin_y = tune.rack_margin_y,
                               .slot = tune.rack_slot, .gap = tune.rack_slot * 0.12f, .slots = WEAPON_COUNT };
    Inventory shown;
    inventory_clear(&shown);
    for (int k = 0; k < WEAPON_COUNT; k++) inventory_add(&shown, k);
    shown.selected = (int)w->arsenal.selected;
    inventory_draw_slots(&shown, &bar, r, DIM, 1.5f);
    for (int k = 0; k < WEAPON_COUNT; k++) {
        const WeaponId weapon = (WeaponId)k;
        const Vec2 c = inventory_slot_center(&bar, k);
        const bool ready = arsenal_ready(&w->arsenal, weapon), held = (int)weapon == w->arsenal.selected;
        const Color col = held ? color_scale(weapon_color(weapon), 1.4f) : ready ? weapon_color(weapon) : DIM;
        draw_sign(r, weapon, vec2(c.x, c.y - bar.slot * 0.22f), bar.slot, col);
        char text[16];
        snprintf(text, sizeof text, "%d", k + 1);   /* its key */
        font_draw_text(r, text, vec2(c.x - bar.slot * 0.42f, c.y - bar.slot * 0.46f), text_size * 0.5f, FONT_ALIGN_LEFT, DIM);
        if (weapon != WEAPON_PULSE) {
            snprintf(text, sizeof text, "%d", w->arsenal.ammo[k]);
            font_draw_text(r, text, vec2(c.x, c.y - bar.slot * 0.04f), text_size * 0.55f, FONT_ALIGN_CENTER, col);
        }
        for (int l = 0; l < w->arsenal.level[k]; l++) {   /* its level, as pips */
            renderer_rect(r, vec2(c.x + ((float)l - 1.0f) * bar.slot * 0.2f, c.y + bar.slot * 0.4f), 5.0f, 5.0f, held ? GOLD : col);
        }
    }
    font_draw_text(r, weapon_name(w->arsenal.selected), vec2(inventory_slot_center(&bar, WEAPON_COUNT - 1).x + bar.slot * 0.5f,
                   inventory_slot_center(&bar, 0).y - bar.slot * 0.95f), text_size * 0.7f, FONT_ALIGN_RIGHT, color_scale(weapon_color(w->arsenal.selected), 1.3f));
}

/* ---- crates in the world ------------------------------------------------------ */

static const Vec3 CUBE_POINTS[] = {
    { -0.5f, -0.5f, -0.5f }, { 0.5f, -0.5f, -0.5f }, { 0.5f, 0.5f, -0.5f }, { -0.5f, 0.5f, -0.5f },
    { -0.5f, -0.5f, 0.5f }, { 0.5f, -0.5f, 0.5f }, { 0.5f, 0.5f, 0.5f }, { -0.5f, 0.5f, 0.5f },
};
#define SIDE(a, b, c, d) { a, b, c, 1, 0, MESH3_EDGE_AB | MESH3_EDGE_BC }, { a, c, d, 1, 0, MESH3_EDGE_BC | MESH3_EDGE_CA }
static const Mesh3Face CUBE_FACES[] = {
    SIDE(0, 1, 2, 3), SIDE(5, 4, 7, 6), SIDE(4, 0, 3, 7), SIDE(1, 5, 6, 2), SIDE(3, 2, 6, 7), SIDE(4, 5, 1, 0),
};
#undef SIDE
static const Mesh3 CUBE = { CUBE_POINTS, 8, NULL, 0, CUBE_FACES, 12 };

void arsenal_queue_pickups(const World *w, Painter3 *p, const View3 *v, Uint16 kind, float alpha)
{
    for (int i = 0; i < PICKUP_MAX; i++) {
        const Pickup *c = &w->pickups.items[i];
        if (c->active) painter3_add(p, view3_depth(v, enemies_near_copy(vec3_lerp(c->prev_pos, c->pos, alpha), v->eye)), kind, (Uint32)i);
    }
}

void arsenal_draw_pickup(const World *w, Renderer *r, const View3 *v, int i, float alpha, float (*fog)(float depth))
{
    const Pickup *c = &w->pickups.items[i];
    const Vec3 at = vec3_add(enemies_near_copy(vec3_lerp(c->prev_pos, c->pos, alpha), v->eye), vec3(0.0f, 8.0f * SDL_sinf(c->age * 2.5f), 0.0f));
    const float dim = fog(view3_depth(v, at));
    const Color line = c->kind == PICKUP_UPGRADE ? GOLD : weapon_color(c->weapon);
    Vec2 s;
    float depth = 1.0f;
    if (view3_project(v, at, &s, &depth)) {   /* a halo, so it reads from far off */
        renderer_glow(r, s, SDL_max(6.0f, tune.pickup_size * 1.5f * v->focal / SDL_max(depth, 1.0f)), color_scale(line, 0.35f * dim));
    }
    const Color palette[2] = { line, color_scale(weapon_color(c->weapon), 0.18f) };
    const Mesh3Style style = { .palette = palette, .line_width = 2.0f, .line_ref_depth = tune.view_eye_back,
                               .brightness = dim * 1.3f, .light = NULL, .ambient = 1.0f };
    mesh3_draw(r, v, &CUBE, vec3_sub(at, vec3(0.0f, tune.pickup_size * 0.5f, 0.0f)), tune.pickup_size, c->age * 1.4f, &style);
}

/* The beam in BEAM_PIECES straight pieces. Each goes into the painter on
 * its own, at its middle's depth, so a hump of land between the camera and
 * a piece is drawn over it (one line drawn after the whole scene would
 * show through it); a piece behind the camera is simply not drawn. */
enum { BEAM_PIECES = 16 };

/* The beam's ends, as the copy nearest the camera (the world wraps). */
static void beam_ends(const World *w, const View3 *v, Vec3 *from, Vec3 *to)
{
    *to = enemies_near_copy(w->beam_to, v->eye);
    *from = vec3_add(*to, vec3_sub(w->beam_from, w->beam_to));
}

void arsenal_queue_beam(const World *w, Painter3 *p, const View3 *v, Uint16 kind)
{
    if (w->beam_time <= 0.0f) return;
    Vec3 from, to;
    beam_ends(w, v, &from, &to);
    for (int k = 0; k < BEAM_PIECES; k++) {
        const Vec3 mid = vec3_lerp(from, to, ((float)k + 0.5f) / (float)BEAM_PIECES);
        /* Half a tile nearer, as for anything standing on a tile: the piece
         * that ends on the ground stays over the tile it strikes. */
        painter3_add(p, view3_depth(v, mid) - tune.land_tile_size * 0.5f, kind, (Uint32)k);
    }
}

void arsenal_draw_beam_piece(const World *w, Renderer *r, const View3 *v, int piece)
{
    if (w->beam_time <= 0.0f || piece < 0 || piece >= BEAM_PIECES) return;
    const float k = w->beam_time / SDL_max(tune.lance_show_time, 0.01f);
    Vec3 from, to;
    beam_ends(w, v, &from, &to);
    Vec2 a, b;
    if (!view3_project(v, vec3_lerp(from, to, (float)piece / (float)BEAM_PIECES), &a, NULL) ||
        !view3_project(v, vec3_lerp(from, to, (float)(piece + 1) / (float)BEAM_PIECES), &b, NULL)) return;
    neon_line(r, a, b, 3.0f + 5.0f * k, color_scale(weapon_color(WEAPON_LANCE), 2.0f * k));
}
