/* =============================================================================
 * game/structures_draw.c: drawing the things on the ground (see
 * structures_draw.h)
 *
 * Like world_draw.c, it only READS the World ('const World *'). Every
 * structure is drawn at its copy nearest the eye (the world wraps), its
 * colours fading with the fog, and flashing white for a moment when hit.
 * ============================================================================= */

#include "game/structures_draw.h"

#include <stdio.h>   /* snprintf */
#include <SDL3/SDL.h>
#include "core/tuning.h"
#include "game/land_draw.h"
#include "game/structure_shapes.h"
#include "render/font.h"
#include "render/neon.h"
#include "physics/wrap.h"   /* wrap_share: where on the map */
#include "ui/hud.h"         /* hud_bar */

/* Light from the north-west, high up (length 1), as for the trees. */
static const Vec3 LIGHT = { -0.45f, 0.80f, 0.40f };
static const Color BAR_BACK = { 0.0f, 0.0f, 0.0f, 0.6f };
static const Color HEALTHY  = { 0.3f, 1.0f, 0.6f, 1.0f };
static const Color HURT     = { 1.0f, 0.75f, 0.2f, 1.0f };
static const Color DYING    = { 1.0f, 0.25f, 0.2f, 1.0f };

/* The copy of a world point nearest to 'eye' (the world wraps). */
static Vec3 nearest(Vec3 p, Vec3 eye)
{
    return enemies_near_copy(p, eye);
}

void structures_queue(const World *w, Painter3 *p, const View3 *v, Uint16 kind_structure, Uint16 kind_shell)
{
    const float reach = land_draw_reach(), bias = tune.land_tile_size * 0.5f;
    for (int n = 0; n < STRUCTURE_MAX; n++) {
        const Structure *st = &w->structures.items[n];
        if (!st->active) continue;
        const float h = structure_height(st);
        const Vec3 base = nearest(st->base, v->eye);
        if (!view3_sphere_visible(v, vec3_add(base, vec3(0.0f, h * 0.5f, 0.0f)), SDL_max(h, structure_radius(st->kind)), reach)) continue;
        painter3_add(p, view3_depth(v, base) - bias, kind_structure, (Uint32)n);   /* nearer than its tile, as a tree is */
    }
    for (int k = 0; k < FLAK_SHELL_MAX; k++) {
        const FlakShell *sh = &w->structures.shells[k];
        if (sh->active) painter3_add(p, view3_depth(v, nearest(sh->pos, v->eye)), kind_shell, (Uint32)k);
    }
}

/* What a structure's health is, 0..1 of its whole. */
static float health_share(const Structure *st)
{
    switch (st->kind) {
    case STRUCTURE_GROWTH: return st->health / SDL_max(tune.growth_hits, 0.01f);
    case STRUCTURE_SITE:   return st->health;
    case STRUCTURE_FLAK:   return st->health / SDL_max(tune.flak_hits, 0.01f);
    case STRUCTURE_KIND_COUNT: break;
    }
    return 1.0f;
}

void structures_draw_one(const World *w, Renderer *r, const View3 *v, int n)
{
    const Structure *st = &w->structures.items[n];
    const Vec3 base = nearest(st->base, v->eye);
    const bool ruined = st->kind == STRUCTURE_SITE && st->health <= 0.0f;
    const float fog = land_fog(view3_depth(v, base));
    /* A growth throbs; a hit flashes; a site's lights dim as it wears. */
    float pulse = st->kind == STRUCTURE_GROWTH ? 0.85f + 0.3f * SDL_sinf(st->age * 3.0f) : 1.0f;
    if (st->kind == STRUCTURE_SITE && !ruined) pulse = 0.6f + 0.4f * st->health;
    if (st->flash > 0.0f) pulse += 1.2f;
    const Mesh3Style style = {
        .palette = structure_palette(st->kind, ruined),
        .line_width = tune.land_line_width,
        .line_ref_depth = tune.view_eye_back,
        .brightness = fog * tune.tree_line_brightness * pulse,
        .light = &LIGHT,
        .ambient = 0.4f,
    };
    const float h = structure_height(st);
    const float yaw = st->kind == STRUCTURE_GROWTH ? st->age * 0.15f : (float)(st->tile_i * 7 + st->tile_j * 3) * 0.4f;
    mesh3_draw(r, v, structure_mesh(st->kind), base, h, yaw, &style);
    /* The glow at the top: the growth's spore pod, the site's beacon, the turret's eye. */
    Vec2 s;
    float depth = 1.0f;
    if (ruined || !view3_project(v, vec3_add(base, vec3(0.0f, h, 0.0f)), &s, &depth)) return;
    const float k = v->focal / SDL_max(depth, 1.0f);
    const float blink = st->kind == STRUCTURE_SITE ? (SDL_fmodf(st->age, 1.6f) < 0.8f ? 1.0f : 0.4f) : pulse;
    renderer_glow(r, s, SDL_max(5.0f, h * 0.18f * k), color_scale(structure_palette(st->kind, false)[0], 0.5f * blink * fog));
}

void structures_draw_shell(const World *w, Renderer *r, const View3 *v, int k, float alpha)
{
    const FlakShell *sh = &w->structures.shells[k];
    const Vec3 at = nearest(vec3_lerp(sh->prev_pos, sh->pos, alpha), v->eye);
    Vec2 s, tail;
    float depth = 1.0f;
    if (!view3_project(v, at, &s, &depth) || !view3_project(v, vec3_sub(at, vec3_scale(sh->vel, 0.08f)), &tail, NULL)) return;
    const float kf = v->focal / SDL_max(depth, 1.0f), fog = land_fog(depth);
    /* It swells as its fuse runs down: the last half second it glows hot. */
    const float hot = sh->fuse < 0.5f ? 1.6f : 1.0f;
    const Color c = structure_shell_color();
    renderer_glow(r, s, SDL_max(5.0f, 30.0f * kf * hot), color_scale(c, 1.1f * fog));
    neon_line(r, tail, s, SDL_max(1.5f, 10.0f * kf), color_scale(c, 1.8f * fog));
}

/* One bar: 'share' of it lit, over the screen point 's', on a dark box a
 * little bigger than the bar, in a colour for how much is left. */
static void bar(Renderer *r, Vec2 s, float width, float share)
{
    const float h = SDL_max(3.0f, width * 0.12f);
    const HudBarStyle style = { .centred = true, .fill = share > 0.6f ? HEALTHY : share > 0.3f ? HURT : DYING,
                                .back = BAR_BACK, .back_grow = 4.0f };
    hud_bar(r, s, width, h, share, 0.0f, &style);
}

void structures_draw_bars(const World *w, Renderer *r, const View3 *v)
{
    const float reach = land_draw_reach();
    for (int n = 0; n < STRUCTURE_MAX; n++) {
        const Structure *st = &w->structures.items[n];
        if (!st->active) continue;
        const float share = health_share(st);
        if (st->kind != STRUCTURE_SITE && share >= 1.0f) continue;   /* growths and turrets: once hit */
        if (st->kind == STRUCTURE_SITE && share <= 0.0f) continue;   /* a ruin has none */
        const Vec3 top = vec3_add(nearest(st->base, v->eye), vec3(0.0f, structure_height(st) * 1.25f, 0.0f));
        Vec2 s;
        float depth = 1.0f;
        if (!view3_project(v, top, &s, &depth) || depth > reach) continue;
        const float width = clampf(14.0f * v->focal / SDL_max(depth, 1.0f), 40.0f, 110.0f);
        bar(r, s, width, clampf(share, 0.0f, 1.0f));
    }
}

void structures_draw_map(const World *w, Renderer *r, float left, float top, float size)
{
    const float world = land_world_size();
    for (int n = 0; n < STRUCTURE_MAX; n++) {
        const Structure *st = &w->structures.items[n];
        if (!st->active) continue;
        const Vec2 at = vec2(left + wrap_share(st->base.x, world) * size, top + size - wrap_share(st->base.z, world) * size);
        const Color c = structure_map_color(st->kind);
        if (st->kind == STRUCTURE_SITE) {   /* a square, dimmer as it wears; a cross once lost */
            if (st->health <= 0.0f) {
                neon_line(r, vec2(at.x - 4.0f, at.y - 4.0f), vec2(at.x + 4.0f, at.y + 4.0f), 1.5f, color_scale(c, 0.6f));
                neon_line(r, vec2(at.x - 4.0f, at.y + 4.0f), vec2(at.x + 4.0f, at.y - 4.0f), 1.5f, color_scale(c, 0.6f));
                continue;
            }
            const Vec2 sq[4] = { { -5.0f, -5.0f }, { 5.0f, -5.0f }, { 5.0f, 5.0f }, { -5.0f, 5.0f } };
            neon_poly(r, sq, 4, at, 2.0f, color_scale(c, 0.7f + 0.9f * st->health));
            renderer_rect(r, at, 4.0f, 4.0f, color_scale(st->health > 0.3f ? c : DYING, 1.4f));
        } else if (st->kind == STRUCTURE_GROWTH) {   /* a spike: a triangle pointing up */
            const Vec2 tri[3] = { { 0.0f, -6.0f }, { 5.0f, 4.0f }, { -5.0f, 4.0f } };
            neon_poly(r, tri, 3, at, 2.0f, color_scale(c, 1.6f));
        } else {   /* a turret: a diamond */
            const Vec2 dia[4] = { { 0.0f, -5.0f }, { 5.0f, 0.0f }, { 0.0f, 5.0f }, { -5.0f, 0.0f } };
            neon_poly(r, dia, 4, at, 2.0f, color_scale(c, 1.6f));
        }
    }
}

float structures_draw_hud(const World *w, Renderer *r, float right, float y, float size)
{
    const Structures *s = &w->structures;
    char text[32];   /* snprintf never writes past 'sizeof text' bytes */
    if (s->sites_placed > 0) {
        const int standing = structures_alive(s, STRUCTURE_SITE);
        snprintf(text, sizeof text, "SITES %d/%d", standing, s->sites_placed);
        const Color c = standing < s->sites_placed ? (standing <= 1 ? DYING : HURT) : structure_map_color(STRUCTURE_SITE);
        font_draw_text(r, text, vec2(right, y), size, FONT_ALIGN_RIGHT, c);
        y += size * 1.8f;
    }
    const int growths = structures_alive(s, STRUCTURE_GROWTH);
    if (growths > 0) {   /* the sector cannot end while one stands */
        snprintf(text, sizeof text, "GROWTHS %d", growths);
        font_draw_text(r, text, vec2(right, y), size, FONT_ALIGN_RIGHT, structure_map_color(STRUCTURE_GROWTH));
        y += size * 1.8f;
    }
    return y;
}
