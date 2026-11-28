/* =============================================================================
 * game/world_draw.c: drawing the land, the craft and the HUD
 *
 * Drawing only READS the World ('const World *'): nothing here can change
 * the game, so a frame may be drawn any number of times between two ticks.
 * 'alpha' (0..1) says how far we are between the last tick and the next:
 * the craft is drawn at prev_pos + (pos - prev_pos) * alpha, and the
 * camera follows that place, so motion is smooth at any frame rate.
 * ============================================================================= */

#include "game/world.h"

#include <stdio.h>   /* snprintf */
#include <SDL3/SDL.h>
#include "core/config.h"
#include "core/tuning.h"
#include "game/backdrop.h"
#include "game/land_draw.h"
#include "game/realms.h"
#include "game/art_atlas.h"
#include "game/minimap.h"
#include "render3d/billboard.h"
#include "render3d/painter3d.h"
#include "game/tree_shapes.h"
#include "game/enemy_shapes.h"
#include "render/font.h"
#include "render/neon.h"

static const Color CRAFT_COLOR  = { 0.3f, 1.0f, 0.6f, 1.0f };
static const Color CRAFT_FILL   = { 0.02f, 0.08f, 0.05f, 1.0f };
static const Color FLAME_COLOR  = { 1.0f, 0.55f, 0.15f, 1.0f };
static const Color SHADOW_COLOR = { 0.0f, 0.0f, 0.0f, 0.85f };
static const Color HUD_COLOR    = { 0.3f, 0.9f, 1.0f, 1.0f };
static const Color HUD_DIM      = { 0.3f, 0.6f, 0.8f, 0.8f };
static const Color HUD_WARN     = { 1.0f, 0.3f, 0.25f, 1.0f };
static const Color TITLE_COLOR  = { 1.0f, 0.3f, 0.85f, 1.0f };
static const Color PAD_COLOR    = { 1.0f, 0.72f, 0.2f, 1.0f };
static const Color SHOT_COLOR   = { 1.0f, 0.95f, 0.45f, 1.0f };
static const Color BLIGHT_COLOR = { 1.0f, 0.2f, 0.35f, 1.0f };
static const Color LOCK_COLOR   = { 1.0f, 0.25f, 0.2f, 1.0f };

/* What each item of the far-to-near list is (render3d/painter3d.h, in the engine). */
enum { DRAW_TILE, DRAW_TREE, DRAW_SHADOW, DRAW_CRAFT, DRAW_SHOT, DRAW_AIM, DRAW_FX, DRAW_ENEMY, DRAW_BOLT };

/* The list of this frame's things to draw: big, so in static memory. Only
 * drawing touches it, and only inside world_draw. */
static Painter3 painter;

/* Light falls from the north-west, high up (length 1, for the trees' faces). */
static const Vec3 TREE_LIGHT = { -0.45f, 0.80f, 0.40f };

/* The shadow: a dark square on the ground under the craft, following the
 * land's slope. It is how a pilot judges height, so it is always drawn. */
static void draw_shadow(const World *w, Renderer *r, const View3 *v, Vec3 craft)
{
    const float s = tune.craft_draw_size * 0.7f;
    const float dx[4] = { -s, s, s, -s }, dz[4] = { -s, -s, s, s };
    Vec2 q[4];
    for (int k = 0; k < 4; k++) {
        const float x = craft.x + dx[k], z = craft.z + dz[k];
        if (!view3_project(v, vec3(x, land_height_at(&w->land, x, z) + 1.0f, z), &q[k], NULL)) return;
    }
    renderer_triangle(r, q[0], q[1], q[2], SHADOW_COLOR);
    renderer_triangle(r, q[0], q[2], q[3], SHADOW_COLOR);
    /* A faint rim in the craft's colour, so the shadow shows on dark ground too. */
    neon_poly(r, q, 4, vec2(0.0f, 0.0f), tune.land_line_width, color_scale(CRAFT_COLOR, 0.45f));
}

/* The craft: a low arrowhead with a raised spine, turned to its lean, and
 * its engine's flame along its "down" while it thrusts. Its corners are
 * placed in 3D on the craft's own axes, then projected like the land. */
static void draw_craft(const World *w, Renderer *r, const View3 *v, Vec3 at, Vec2 attitude)
{
    const float s = tune.craft_draw_size;
    const Vec3 up = flight_axis(attitude);
    /* Its nose points the way the camera faces, kept at right angles to its up axis. */
    const Vec3 facing = view3_forward_flat(v);
    const Vec3 fwd = vec3_normalise(vec3_sub(facing, vec3_scale(up, vec3_dot(facing, up))), facing);
    const Vec3 right = vec3_cross(up, fwd);
    const Vec3 pts3[5] = {
        vec3_add(at, vec3_scale(fwd, 1.2f * s)),                                         /* 0 nose */
        vec3_add(at, vec3_add(vec3_scale(fwd, -0.6f * s), vec3_scale(right, -s))),     /* 1 left wing */
        vec3_add(at, vec3_scale(fwd, -0.3f * s)),                                        /* 2 tail */
        vec3_add(at, vec3_add(vec3_scale(fwd, -0.6f * s), vec3_scale(right, s))),      /* 3 right wing */
        vec3_add(at, vec3_scale(up, 0.35f * s)),                                         /* 4 spine */
    };
    Vec2 p[5];
    for (int k = 0; k < 5; k++) {
        if (!view3_project(v, pts3[k], &p[k], NULL)) return;
    }
    if (w->craft.throttle > 0.0f && w->alive) {
        /* The flame flickers: its length wobbles on two fast sines. */
        const float flicker = 0.85f + 0.15f * SDL_sinf(w->time * 47.0f) * SDL_sinf(w->time * 31.0f);
        const Vec3 tip = vec3_add(at, vec3_scale(up, -(0.3f + 1.6f * w->craft.throttle * flicker) * s));
        Vec2 base, end;
        if (view3_project(v, vec3_add(at, vec3_scale(up, -0.2f * s)), &base, NULL) && view3_project(v, tip, &end, NULL)) {
            renderer_glow(r, end, vec2_length(vec2_sub(end, base)) * 0.6f, color_with_alpha(FLAME_COLOR, 0.35f));
            neon_line(r, base, end, tune.vector_line_width * 2.0f, FLAME_COLOR);
        }
    }
    renderer_triangle(r, p[0], p[1], p[4], CRAFT_FILL);
    renderer_triangle(r, p[0], p[4], p[3], CRAFT_FILL);
    renderer_triangle(r, p[1], p[2], p[4], CRAFT_FILL);
    renderer_triangle(r, p[2], p[3], p[4], CRAFT_FILL);
    const Vec2 outline[4] = { p[0], p[1], p[2], p[3] };
    neon_poly(r, outline, 4, vec2(0.0f, 0.0f), tune.vector_line_width, CRAFT_COLOR);
    neon_line(r, p[0], p[4], tune.vector_line_width * 0.7f, CRAFT_COLOR);
    neon_line(r, p[1], p[4], tune.vector_line_width * 0.5f, color_scale(CRAFT_COLOR, 0.6f));
    neon_line(r, p[3], p[4], tune.vector_line_width * 0.5f, color_scale(CRAFT_COLOR, 0.6f));
}

/* The copy of a world point nearest to 'eye': the world wraps, so a tree
 * near the far side of the map may also be just behind the camera. */
static Vec3 nearest_copy(Vec3 p, Vec3 eye)
{
    const float size = land_world_size();
    p.x += SDL_roundf((eye.x - p.x) / size) * size;
    p.z += SDL_roundf((eye.z - p.z) / size) * size;
    return p;
}

/* The trees the view can see go into the list, a little nearer than the
 * ground they stand on, so their tile is drawn under them. */
static void queue_trees(const World *w, const View3 *v)
{
    const float reach = land_draw_reach(), bias = tune.land_tile_size * 0.5f;
    for (int n = 0; n < w->trees.count; n++) {
        const Tree *tree = &w->trees.items[n];
        if (!tree->active) continue;
        const float h = tune.tree_height * tree->scale;
        const Vec3 base = nearest_copy(tree->base, v->eye);
        if (!view3_sphere_visible(v, vec3_add(base, vec3(0.0f, h * 0.5f, 0.0f)), h * 0.6f, reach)) continue;
        painter3_add(&painter, view3_depth(v, base) - bias, DRAW_TREE, (Uint32)n);
    }
}

/* A tree's picture from the atlas, standing on its base and facing the
 * camera (render3d/billboard.h). Its height is the tree's, times
 * tune.tree_picture_scale (a picture has its trunk and roots too). */
static void draw_tree_picture(const Tree *tree, Renderer *r, const View3 *v, const Texture *atlas, Vec3 base, float brightness)
{
    const int k = (tree->kind == TREE_ORB ? 1 : 0) + (tree->blighted ? 2 : 0);
    const Vec2 o = atlas_cell_origin((AtlasCell)(ATLAS_TREE_SPIRE + k));
    const float wu = ATLAS_TREE_WIDTH[k] * ATLAS_CELL_UV, hu = ATLAS_TREE_HEIGHT[k] * ATLAS_CELL_UV;
    const Vec2 uv0 = vec2(o.x + (ATLAS_CELL_UV - wu) * 0.5f, o.y + ATLAS_CELL_UV - hu);
    const Vec2 uv1 = vec2(uv0.x + wu, o.y + ATLAS_CELL_UV);
    const float height = tune.tree_height * tree->scale * tune.tree_picture_scale;
    const float width = height * ATLAS_TREE_WIDTH[k] / ATLAS_TREE_HEIGHT[k];
    const float k2 = brightness * tune.tree_picture_brightness;
    billboard3_draw(r, v, atlas, base, width, height, uv0, uv1, (Color){ k2, k2, k2, 1.0f });
}

static void draw_tree(const World *w, Renderer *r, const View3 *v, const Texture *atlas, int n)
{
    const Tree *tree = &w->trees.items[n];
    const Vec3 base = nearest_copy(tree->base, v->eye);
    if (atlas != NULL) {
        draw_tree_picture(tree, r, v, atlas, base, land_fog(view3_depth(v, base)));
        return;
    }
    /* A healthy tree in its world's colours: the outline, and a dark fill of it. */
    Color palette[3];
    SDL_memcpy(palette, tree_palette(tree->kind, tree->blighted), sizeof palette);
    if (!tree->blighted) {
        const Color plant = realm_look((RealmId)w->land.realm)->plants[tree->kind == TREE_ORB ? 1 : 0];
        palette[1] = plant;
        palette[2] = (Color){ plant.r * 0.13f, plant.g * 0.13f, plant.b * 0.13f, 1.0f };
    }
    const Mesh3Style style = {
        .palette = palette,
        .line_width = tune.land_line_width,
        .line_ref_depth = tune.view_eye_back,
        .brightness = land_fog(view3_depth(v, base)) * tune.tree_line_brightness,
        .light = &TREE_LIGHT,
        .ambient = 0.35f,
    };
    mesh3_draw(r, v, tree_mesh(tree->kind), base, tune.tree_height * tree->scale, tree->yaw, &style);
}

/* The enemies and the hunters' bolts, at their copies nearest the eye. */
static void queue_enemies(const World *w, const View3 *v, float alpha)
{
    for (int i = 0; i < ENEMY_MAX; i++) {
        const Enemy *n = &w->enemies.items[i];
        if (n->active) painter3_add(&painter, view3_depth(v, enemies_near_copy(vec3_lerp(n->prev_pos, n->pos, alpha), v->eye)), DRAW_ENEMY, (Uint32)i);
    }
    for (int b = 0; b < BOLT_MAX; b++) {
        const Bolt *bolt = &w->enemies.bolts[b];
        if (bolt->active) painter3_add(&painter, view3_depth(v, enemies_near_copy(bolt->pos, v->eye)), DRAW_BOLT, (Uint32)b);
    }
}

static void draw_enemy(const World *w, Renderer *r, const View3 *v, int i, float alpha)
{
    const Enemy *n = &w->enemies.items[i];
    const Vec3 at = enemies_near_copy(vec3_lerp(n->prev_pos, n->pos, alpha), v->eye);
    const bool seeder = n->kind == ENEMY_SEEDER;
    /* A seeder turns slowly and throbs; a hunter faces the way it looks. */
    const float pulse = seeder ? 0.8f + 0.35f * SDL_sinf(n->age * 5.0f) : 1.0f;
    const Mesh3Style style = {
        .palette = enemy_palette(n->kind),
        .line_width = tune.land_line_width,
        .line_ref_depth = tune.view_eye_back,
        .brightness = land_fog(view3_depth(v, at)) * tune.tree_line_brightness * pulse,
        .light = &TREE_LIGHT,
        .ambient = 0.4f,
    };
    const float size = seeder ? tune.seeder_size : tune.hunter_size;
    /* A halo, so it reads against the land from far off. */
    Vec2 s;
    float depth = 1.0f;
    if (view3_project(v, at, &s, &depth)) {
        const float k = v->focal / SDL_max(depth, 1.0f);
        renderer_glow(r, s, SDL_max(6.0f, size * 1.6f * k), color_scale(enemy_palette(n->kind)[1], 0.35f * pulse * land_fog(depth)));
    }
    mesh3_draw(r, v, enemy_mesh(n->kind), at, size, seeder ? n->age * 0.8f : n->heading, &style);
}

static void draw_bolt(const World *w, Renderer *r, const View3 *v, int b, float alpha)
{
    const Bolt *bolt = &w->enemies.bolts[b];
    const Vec3 at = enemies_near_copy(vec3_lerp(bolt->prev_pos, bolt->pos, alpha), v->eye);
    Vec2 s, tail;
    float depth = 1.0f;
    if (!view3_project(v, at, &s, &depth) || !view3_project(v, vec3_sub(at, vec3_scale(bolt->vel, 0.05f)), &tail, NULL)) return;
    const float k = v->focal / SDL_max(depth, 1.0f), fog = land_fog(depth);
    renderer_glow(r, s, SDL_max(4.0f, tune.bolt_hit_radius * 1.4f * k), color_scale(enemy_bolt_color(), 1.2f * fog));
    neon_line(r, tail, s, SDL_max(1.5f, tune.bolt_hit_radius * 0.4f * k), color_scale(enemy_bolt_color(), 2.0f * fog));
}

static float hud_size(const Renderer *r, float size);   /* below */

/* A ring of 'r' units round 's' on the screen. */
static void ring(Renderer *r, Vec2 s, float radius, float width, Color c)
{
    enum { SIDES = 16 };
    for (int k = 0; k < SIDES; k++) {
        const float a0 = (float)k * 2.0f * SDL_PI_F / (float)SIDES, a1 = (float)(k + 1) * 2.0f * SDL_PI_F / (float)SIDES;
        neon_line(r, vec2(s.x + SDL_cosf(a0) * radius, s.y + SDL_sinf(a0) * radius),
                  vec2(s.x + SDL_cosf(a1) * radius, s.y + SDL_sinf(a1) * radius), width, c);
    }
}

/* The target lock (game/lock.h): corner brackets closing in on the target
 * as the lock builds, red and LOCK once locked; the lead sight (a ring
 * where to point the guns) and a small cross where they point now. */
static void draw_lock(const World *w, Renderer *r, const View3 *v)
{
    const Lock *lock = &w->lock;
    if (w->lock_mode == LOCK_OFF || lock->target < 0 || !w->alive) return;
    const Vec3 at = enemies_near_copy(lock->at, v->eye);
    Vec2 s;
    float depth = 1.0f;
    if (!view3_project(v, at, &s, &depth)) return;
    const float need = SDL_max(tune.lock_time[w->difficulty], 0.01f);
    const float p = clampf(lock->held / need, 0.0f, 1.0f);
    const Color c = lock->locked ? LOCK_COLOR : PAD_COLOR;
    const float half = SDL_max(22.0f, tune.hunter_size * 1.2f * v->focal / SDL_max(depth, 1.0f)) * (2.2f - 1.2f * p);
    const float arm = half * 0.4f, wl = tune.vector_line_width;
    for (int k = 0; k < 4; k++) {
        const float sx = (k & 1) ? 1.0f : -1.0f, sy = (k & 2) ? 1.0f : -1.0f;
        const Vec2 corner = vec2(s.x + sx * half, s.y + sy * half);
        neon_line(r, corner, vec2(corner.x - sx * arm, corner.y), wl, c);
        neon_line(r, corner, vec2(corner.x, corner.y - sy * arm), wl, c);
    }
    if (lock->locked) font_draw_text(r, "LOCK", vec2(s.x, s.y + half + 8.0f), hud_size(r, tune.hud_text_size) * 0.6f, FONT_ALIGN_CENTER, c);
    if (!lock->solved) return;
    /* The lead sight and the guns' cross, both at the target's distance. */
    const Vec3 from = w->craft.pos;
    const float dist = vec3_length(vec3_sub(at, from));
    Vec2 lead, now;
    const Vec3 gun = world_gun_direction(w->cam_yaw, w->aim_pitch);
    if (view3_project(v, vec3_add(from, vec3_scale(lock->aim, dist)), &lead, NULL)) ring(r, lead, 14.0f, wl, color_scale(HUD_COLOR, 1.2f));
    if (view3_project(v, vec3_add(from, vec3_scale(gun, dist)), &now, NULL)) {
        neon_line(r, vec2(now.x - 9.0f, now.y), vec2(now.x + 9.0f, now.y), wl, HUD_COLOR);
        neon_line(r, vec2(now.x, now.y - 9.0f), vec2(now.x, now.y + 9.0f), wl, HUD_COLOR);
    }
}

/* The shots: a short hot streak from where each was a moment ago. */
static void queue_shots(const World *w, const View3 *v)
{
    for (int i = 0; i < SHOT_MAX; i++) {
        if (w->shots[i].active) painter3_add(&painter, view3_depth(v, w->shots[i].pos), DRAW_SHOT, (Uint32)i);
    }
}

static void draw_shot(const World *w, Renderer *r, const View3 *v, int i, float alpha)
{
    const Shot *s = &w->shots[i];
    const Vec3 at = vec3_lerp(s->prev_pos, s->pos, alpha);
    const Vec3 tail = vec3_sub(at, vec3_scale(s->vel, 0.03f));   /* where it was 30 ms ago */
    Vec2 a, b;
    float depth = 1.0f;
    if (!view3_project(v, at, &a, &depth) || !view3_project(v, tail, &b, NULL)) return;
    const float width = SDL_max(1.5f, tune.vector_line_width * 2.0f * tune.view_eye_back / SDL_max(depth, 1.0f));
    neon_line(r, b, a, width, color_scale(SHOT_COLOR, land_fog(depth) * 1.5f));
}

/* The aim marker: where the shots would land, drawn on the ground as the
 * square of tiles a shot there cleans, with a cross at its middle. It
 * hugs the land (each corner at the ground's height) and pulses gently. */
static void draw_aim(const World *w, Renderer *r, const View3 *v, Vec3 at)
{
    const float half = ((float)tune.shot_clean_radius + 0.5f) * tune.land_tile_size;
    const float lift = 4.0f;   /* just above the ground, so it is drawn on it */
    const float pulse = 0.75f + 0.25f * SDL_sinf(w->time * 6.0f);
    const float dx[5] = { -half, half, half, -half, -half }, dz[5] = { -half, -half, half, half, -half };
    Vec2 q[5];
    for (int k = 0; k < 5; k++) {
        const float x = at.x + dx[k], z = at.z + dz[k];
        if (!view3_project(v, vec3(x, land_height_at(&w->land, x, z) + lift, z), &q[k], NULL)) return;
    }
    const Color c = color_scale(SHOT_COLOR, pulse);
    for (int k = 0; k < 4; k++) neon_line(r, q[k], q[k + 1], tune.vector_line_width, c);
    /* The cross: two arms, each from one side of the middle to the other. */
    const float arm = half * 0.4f;
    const float ax[2][2] = { { -arm, arm }, { 0.0f, 0.0f } }, az[2][2] = { { 0.0f, 0.0f }, { -arm, arm } };
    for (int k = 0; k < 2; k++) {
        Vec2 a, b;
        const float x0 = at.x + ax[k][0], z0 = at.z + az[k][0], x1 = at.x + ax[k][1], z1 = at.z + az[k][1];
        if (view3_project(v, vec3(x0, land_height_at(&w->land, x0, z0) + lift, z0), &a, NULL)
            && view3_project(v, vec3(x1, land_height_at(&w->land, x1, z1) + lift, z1), &b, NULL)) {
            neon_line(r, a, b, tune.vector_line_width, c);
        }
    }
}

/* After a crash: sparks flying out from the wreck, in 3D, fading. */
static void draw_wreck(const World *w, Renderer *r, const View3 *v)
{
    const float t = w->dead_time, fade = clampf(1.0f - t / SDL_max(0.1f, tune.craft_respawn_time), 0.0f, 1.0f);
    if (fade <= 0.0f) return;
    Vec2 from, to;
    if (!view3_project(v, w->craft.pos, &from, NULL)) return;
    enum { SPARKS = 14 };
    for (int k = 0; k < SPARKS; k++) {
        const float a = (float)k * (2.0f * SDL_PI_F / (float)SPARKS);
        const float rise = 0.4f + 0.6f * (float)((k * 7) % 5) / 4.0f;   /* a fixed spread of heights */
        const float reach = t * tune.craft_draw_size * 9.0f;
        const Vec3 end = vec3(w->craft.pos.x + SDL_cosf(a) * reach, w->craft.pos.y + rise * reach - 200.0f * t * t, w->craft.pos.z + SDL_sinf(a) * reach);
        if (view3_project(v, end, &to, NULL)) neon_line(r, from, to, tune.vector_line_width, color_scale(FLAME_COLOR, fade));
    }
}

/* The text size, bigger with Settings > Accessibility > HUD SIZE. */
static float hud_size(const Renderer *r, float size)
{
    return r->style.hud_large ? size * tune.hud_large_scale : size;
}

/* A thin translucent strip along the top: score, hi-score, wave and lives. */
static void draw_top_strip(const World *w, Renderer *r)
{
    const float y = tune.hud_text_y, m = tune.hud_margin;
    const float size = hud_size(r, tune.hud_text_size);
    renderer_rect(r, vec2((float)GAME_WIDTH * 0.5f, tune.hud_strip_height * 0.5f), (float)GAME_WIDTH,
                  tune.hud_strip_height, (Color){ 0.0f, 0.0f, 0.0f, tune.hud_strip_alpha });

    /* 'text' is a local array: snprintf never writes past 'sizeof text' bytes. */
    char text[64];
    snprintf(text, sizeof text, "%07d", w->score);
    font_draw_text(r, text, vec2(m, y), size, FONT_ALIGN_LEFT, HUD_COLOR);
    snprintf(text, sizeof text, "HI %07d", SDL_max(w->hi_score, w->score));
    font_draw_text(r, text, vec2((float)GAME_WIDTH * 0.5f, y), size, FONT_ALIGN_CENTER, HUD_DIM);
    const RealmId realm = realm_of_sector(w->wave);
    snprintf(text, sizeof text, "%s %d/%d   LIVES %d", realm_name(realm), realm_sector_in(w->wave), realm_sector_count(), w->lives);
    font_draw_text(r, text, vec2((float)GAME_WIDTH - m, y), size, FONT_ALIGN_RIGHT, HUD_COLOR);

    if (w->mode != MODE_CLASSIC && !w->demo) {   /* under the sector and lives: the mode, where it isn't the plain one */
        font_draw_text(r, game_mode_name(w->mode), vec2((float)GAME_WIDTH - m, y + size * 1.6f), size * 0.7f, FONT_ALIGN_RIGHT, HUD_DIM);
    }
    if (w->cheated && !w->demo) {   /* a cheated run says so */
        font_draw_text(r, "DEV", vec2(m, y + size * 1.6f), size * 0.7f, FONT_ALIGN_LEFT, (Color){ 1.0f, 0.55f, 0.1f, 1.0f });
    }
}

/* Along the bottom: the craft's height and speeds on the left (a speed too
 * fast to land at turns red), the fuel gauge in the middle, the piloting
 * option on the right, and what the craft is doing above the gauge. */
static void draw_flight_hud(const World *w, Renderer *r)
{
    const float size = hud_size(r, tune.hud_text_size) * 0.7f;
    const float y = (float)GAME_HEIGHT - tune.hud_margin, m = tune.hud_margin;
    const Craft *c = &w->craft;
    const Piloting p = w->piloting;
    const float above = c->pos.y - flight_rest_height(land_height_at(&w->land, c->pos.x, c->pos.z));
    const float across = SDL_sqrtf(c->vel.x * c->vel.x + c->vel.z * c->vel.z);
    char text[64];
    const float gap = size * 2.0f;
    float x = m;
    snprintf(text, sizeof text, "ALT %04d", (int)SDL_max(0.0f, above));
    font_draw_text(r, text, vec2(x, y), size, FONT_ALIGN_LEFT, HUD_DIM);
    x += font_text_width(text, size) + gap;
    snprintf(text, sizeof text, "SINK %03d", (int)SDL_max(0.0f, -c->vel.y));
    font_draw_text(r, text, vec2(x, y), size, FONT_ALIGN_LEFT, -c->vel.y > tune.pilot_land_max_sink[p] ? HUD_WARN : HUD_DIM);
    x += font_text_width(text, size) + gap;
    snprintf(text, sizeof text, "DRIFT %03d", (int)across);
    font_draw_text(r, text, vec2(x, y), size, FONT_ALIGN_LEFT, across > tune.pilot_land_max_slide[p] ? HUD_WARN : HUD_DIM);
    /* The height hold, on the line above: the height it keeps, or OFF. */
    if (w->hold_on) snprintf(text, sizeof text, "HOLD %04d", (int)w->hold_height);
    else snprintf(text, sizeof text, "HOLD OFF   E: ON");
    font_draw_text(r, text, vec2(m, y - size * 1.8f), size, FONT_ALIGN_LEFT, w->hold_on ? HUD_COLOR : HUD_DIM);
    font_draw_text(r, p == PILOTING_ASSISTED ? "ASSISTED" : "CLASSIC", vec2((float)GAME_WIDTH - m, y), size, FONT_ALIGN_RIGHT, HUD_DIM);

    /* The fuel gauge: a frame, and a bar that turns red when nearly empty. */
    const float share = clampf(c->fuel / tune.flight_fuel_max, 0.0f, 1.0f);
    const float gw = 360.0f, gh = size * 0.8f, cx = (float)GAME_WIDTH * 0.5f, gy = y - gh * 0.5f;
    const bool low = share < 0.2f;
    const bool blink = low && !r->style.reduce_flashing && SDL_fmodf(w->time, 0.5f) < 0.25f;
    const Color bar = low ? (blink ? color_scale(HUD_WARN, 0.4f) : HUD_WARN) : HUD_COLOR;
    renderer_rect(r, vec2(cx - gw * 0.5f + gw * share * 0.5f, gy), gw * share, gh, color_with_alpha(bar, 0.8f));
    const Vec2 frame[4] = { { -gw * 0.5f, -gh * 0.5f }, { gw * 0.5f, -gh * 0.5f }, { gw * 0.5f, gh * 0.5f }, { -gw * 0.5f, gh * 0.5f } };
    neon_poly(r, frame, 4, vec2(cx, gy), 1.5f, HUD_DIM);
    font_draw_text(r, "FUEL", vec2(cx - gw * 0.5f - size * 0.8f, y), size, FONT_ALIGN_RIGHT, low ? HUD_WARN : HUD_DIM);

    const char *status = NULL;
    Color status_color = HUD_COLOR;
    if (!w->alive) { status = "CRASHED"; status_color = HUD_WARN; }
    else if (c->landed && c->on_pad) { status = share < 1.0f ? "ON A PAD: REFUELLING" : "ON A PAD"; status_color = PAD_COLOR; }
    else if (c->landed) status = "LANDED";
    else if (c->fuel <= 0.0f) { status = "OUT OF FUEL"; status_color = HUD_WARN; }
    if (status != NULL) font_draw_text(r, status, vec2(cx, y - size * 2.8f), size, FONT_ALIGN_CENTER, status_color);
}

/* Top right, under the strip: the map, and the share of the land the blight holds. */
static void draw_map(const World *w, Renderer *r)
{
    const float right = (float)GAME_WIDTH - tune.hud_margin, top = tune.hud_strip_height + tune.hud_margin;
    minimap_draw(w, r, right, top);
    const float size = hud_size(r, tune.hud_text_size) * 0.7f;
    const float share = blight_share(&w->blight);
    char text[32];
    snprintf(text, sizeof text, "BLIGHT %d%%", (int)(share * 100.0f + 0.5f));
    const bool danger = share >= tune.blight_lose_share * 0.75f;
    font_draw_text(r, text, vec2(right, top + tune.hud_map_size + size * 1.6f), size, FONT_ALIGN_RIGHT, danger ? BLIGHT_COLOR : HUD_DIM);
    const int seeders = enemies_alive(&w->enemies, ENEMY_SEEDER);
    if (seeders > 0) {   /* the sector cannot end while one is left */
        snprintf(text, sizeof text, "SEEDERS %d", seeders);
        font_draw_text(r, text, vec2(right, top + tune.hud_map_size + size * 3.4f), size, FONT_ALIGN_RIGHT, enemy_map_color(ENEMY_SEEDER));
    }
}

/* The big words in the middle: the world and sector, SECTOR CLEAR, GAME OVER. */
static void draw_messages(const World *w, Renderer *r)
{
    const float cx = (float)GAME_WIDTH * 0.5f, cy = (float)GAME_HEIGHT * 0.3f, big = tune.hud_message_size;
    char text[64];
    if (w->phase == PHASE_WAVE_INTRO) {
        const RealmId realm = realm_of_sector(w->wave);
        font_draw_text(r, realm_name(realm), vec2(cx, cy - big), big, FONT_ALIGN_CENTER, realm_look(realm)->high);
        snprintf(text, sizeof text, "SECTOR %d OF %d", realm_sector_in(w->wave), realm_sector_count());
        font_draw_text(r, text, vec2(cx, cy + big * 0.4f), big * 0.4f, FONT_ALIGN_CENTER, HUD_COLOR);
        if (realm_sector_in(w->wave) == 1) {   /* a new world: what it is like */
            font_draw_text(r, realm_line(realm), vec2(cx, cy + big * 1.0f), big * 0.3f, FONT_ALIGN_CENTER, HUD_DIM);
        }
    } else if (w->phase == PHASE_WAVE_CLEAR) {
        if (realm_last_sector(w->wave)) {   /* the world's last sector: the next one is a new world */
            snprintf(text, sizeof text, "%s IS CLEAN", realm_name(realm_of_sector(w->wave)));
            font_draw_text(r, text, vec2(cx, cy - big * 0.5f), big * 0.8f, FONT_ALIGN_CENTER, HUD_COLOR);
            snprintf(text, sizeof text, "NEXT: %s", realm_name(realm_of_sector(w->wave + 1)));
            font_draw_text(r, text, vec2(cx, cy + big * 0.5f), big * 0.35f, FONT_ALIGN_CENTER, HUD_DIM);
        } else {
            font_draw_text(r, "SECTOR CLEAR", vec2(cx, cy - big * 0.5f), big * 0.8f, FONT_ALIGN_CENTER, HUD_COLOR);
        }
    } else if (w->phase == PHASE_GAME_OVER) {
        font_draw_text(r, "GAME OVER", vec2(cx, cy - big * 0.5f), big, FONT_ALIGN_CENTER, TITLE_COLOR);
        if (blight_share(&w->blight) >= tune.blight_lose_share) {
            font_draw_text(r, "THE BLIGHT HAS TAKEN THE LAND", vec2(cx, cy + big * 0.35f), big * 0.35f, FONT_ALIGN_CENTER, BLIGHT_COLOR);
        }
        if (w->phase_time >= tune.game_over_input_delay) {
            font_draw_text(r, "FIRE: PLAY AGAIN   ESC: TITLE", vec2(cx, cy + big * 0.9f), big * 0.35f, FONT_ALIGN_CENTER, HUD_DIM);
        }
    }
}

void world_draw(const World *w, Renderer *r, const Art *art, Uint64 ui_tick, float alpha)
{
    backdrop_draw(r, art, ui_tick, alpha, tune.backdrop_field_strength, NULL);   /* lights in the sky */

    const Vec3 craft = vec3_lerp(w->craft.prev_pos, w->craft.pos, alpha);
    View3 view;
    world_view(w, craft, lerpf(w->cam_prev_yaw, w->cam_yaw, alpha), &view);

    /* The scene: everything 3D into one list, sorted far to near, drawn in that order. */
    Vec3 aim = vec3(0.0f, 0.0f, 0.0f);
    painter3_clear(&painter);
    land_queue(&painter, &w->land, &view, DRAW_TILE);
    queue_trees(w, &view);
    queue_shots(w, &view);
    queue_enemies(w, &view, alpha);
    if (w->alive) {
        const Vec3 ground = vec3(craft.x, land_height_at(&w->land, craft.x, craft.z), craft.z);
        painter3_add(&painter, view3_depth(&view, ground) - tune.land_tile_size * 0.5f, DRAW_SHADOW, 0);
        painter3_add(&painter, view3_depth(&view, craft), DRAW_CRAFT, 0);
        if (world_aim(w, &aim)) painter3_add(&painter, view3_depth(&view, aim) - tune.land_tile_size * 0.5f, DRAW_AIM, 0);
    }
    particles3_add_to_painter(&w->effects3, &painter, &view, DRAW_FX, 0.0f, alpha);
    painter3_sort(&painter);
    /* The atlas, when there is one (and pictures are on): the whole scene
     * from one texture, its flat shapes from its white cell. */
    const Texture *atlas = art_get(art, ART_ATLAS);
    if (atlas != NULL) {
        const Vec2 white = atlas_white();
        renderer_set_atlas(r, atlas, white.x, white.y);
    }
    const Vec2 attitude = vec2_lerp(w->craft.prev_attitude, w->craft.attitude, alpha);
    for (int k = 0; k < painter.count; k++) {
        const Painter3Item *item = &painter.items[k];
        switch (item->kind) {
        case DRAW_TILE:   land_draw_tile(r, &w->land, &w->blight.grid, atlas, &view, item->index, w->time); break;
        case DRAW_SHOT:   draw_shot(w, r, &view, (int)item->index, alpha); break;
        case DRAW_AIM:    draw_aim(w, r, &view, aim); break;
        case DRAW_TREE:   draw_tree(w, r, &view, atlas, (int)item->index); break;
        case DRAW_SHADOW: draw_shadow(w, r, &view, craft); break;
        case DRAW_CRAFT:  draw_craft(w, r, &view, craft, attitude); break;
        case DRAW_ENEMY:  draw_enemy(w, r, &view, (int)item->index, alpha); break;
        case DRAW_BOLT:   draw_bolt(w, r, &view, (int)item->index, alpha); break;
        case DRAW_FX:     particle3_draw(&w->effects3, (int)item->index, r, &view, alpha, land_fog); break;
        default: break;
        }
    }
    if (!w->alive) draw_wreck(w, r, &view);
    draw_lock(w, r, &view);
    renderer_set_atlas(r, NULL, 0.0f, 0.0f);   /* the HUD and the effects as usual */
    particles_draw(&w->particles, r, alpha, art_dot(art));

    draw_top_strip(w, r);
    draw_flight_hud(w, r);
    draw_map(w, r);
    draw_messages(w, r);
}
