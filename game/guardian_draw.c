/* =============================================================================
 * game/guardian_draw.c: drawing the world's guardian and its HUD (see
 * guardian_draw.h)
 *
 * Only READS the World. The guardian is one item of the scene's far-to-near
 * list (it is an Enemy in the pool); the serpent's body is drawn with its
 * head, its beads sorted far to near among themselves.
 * ============================================================================= */

#include "game/guardian_draw.h"

#include <stdio.h>   /* snprintf */
#include <SDL3/SDL.h>
#include "core/config.h"
#include "core/tuning.h"
#include "game/guardian_shapes.h"
#include "game/land_draw.h"
#include "render/font.h"
#include "render/neon.h"
#include "render3d/mesh3d_oriented.h"

static const Color HUD_DIM  = { 0.3f, 0.6f, 0.8f, 0.8f };
static const Color WHITE    = { 1.0f, 1.0f, 1.0f, 1.0f };
static const Vec3  LIGHT    = { -0.45f, 0.80f, 0.40f };   /* as the trees' and the enemies' */

/* How bright it is drawn: fogged with distance, white-hot for a moment when struck, throbbing as the ram rears. */
static float brightness(const Guardian *g, float depth, float time)
{
    float k = land_fog(depth) * tune.tree_line_brightness;
    if (g->flash > 0.0f) k *= 1.0f + 2.0f * g->flash / SDL_max(tune.guardian_flash_time, 0.01f);
    if (g->mode == GMODE_REAR) k *= 1.2f + 0.6f * SDL_sinf(time * 30.0f);
    return k;
}

static Mesh3Style style_at(const Guardian *g, float depth, float time)
{
    return (Mesh3Style){
        .palette = guardian_palette(g->realm),
        .line_width = tune.land_line_width * 1.5f,
        .line_ref_depth = tune.view_eye_back,
        .brightness = brightness(g, depth, time),
        .light = &LIGHT,
        .ambient = 0.4f,
    };
}

/* A soft halo round 'at', so it reads against the land from far off. */
static void halo(Renderer *r, const View3 *v, Vec3 at, float size, Color c, float k)
{
    Vec2 s;
    float depth = 1.0f;
    if (!view3_project(v, at, &s, &depth)) return;
    renderer_glow(r, s, SDL_max(8.0f, size * 1.4f * v->focal / SDL_max(depth, 1.0f)), color_scale(c, k * land_fog(depth)));
}

/* The serpent: its beads and its head, far to near; under the waves only a stir over where it swims. */
static void draw_serpent(const World *w, const Guardian *g, const Enemy *n, Renderer *r, const View3 *v, Vec3 head)
{
    const Land *land = &w->land;
    enum { PARTS = GUARDIAN_TRAIL + 1 };
    Vec3 at[PARTS];
    float depth[PARTS];
    int order[PARTS], count = 0;
    for (int k = 0; k < PARTS; k++) {
        at[k] = k == 0 ? head : enemies_near_copy(g->trail[k - 1], v->eye);
        if (at[k].y < land_height_at(land, at[k].x, at[k].z)) continue;   /* under the waves: not drawn */
        depth[k] = view3_depth(v, at[k]);
        int j = count++;
        while (j > 0 && depth[order[j - 1]] < depth[k]) {   /* insertion sort, farthest first */
            order[j] = order[j - 1];
            j--;
        }
        order[j] = k;
    }
    if (n->hidden) {   /* the water stirs over its head */
        const Vec3 top = vec3(head.x, land_height_at(land, head.x, head.z) + 4.0f, head.z);
        halo(r, v, top, tune.guardian_size[g->realm] * (0.8f + 0.2f * SDL_sinf(w->time * 6.0f)), guardian_palette(g->realm)[3], 0.35f);
    }
    for (int m = 0; m < count; m++) {
        const int k = order[m];
        const Mesh3Style style = style_at(g, depth[k], w->time);
        if (k == 0) {
            /* The head faces the way it moves, nose up or down with its leap. */
            const Basis3 b = basis3_orthonormalise(&(Basis3){ .right = vec3(1.0f, 0.0f, 0.0f), .up = vec3(0.0f, 1.0f, 0.0f),
                                                              .forward = vec3_normalise(n->vel, vec3(0.0f, 0.0f, 1.0f)) });
            const Mesh3OrientedStyle os = { .base = style };
            halo(r, v, head, tune.guardian_size[g->realm], guardian_palette(g->realm)[1], 0.3f);
            mesh3_draw_oriented(r, v, guardian_mesh(g->realm), head, tune.guardian_size[g->realm], &b, &os);
        } else {
            const float s = tune.serpent_body_radius * (1.0f - 0.5f * (float)(k - 1) / (float)GUARDIAN_TRAIL);
            const Vec3 next = k == 1 ? head : at[k - 1];
            mesh3_draw(r, v, guardian_segment_mesh(), at[k], s, SDL_atan2f(next.x - at[k].x, next.z - at[k].z), &style);
        }
    }
}

void guardian_draw(const World *w, Renderer *r, const View3 *v, float alpha)
{
    const Guardian *g = &w->guardian;
    if (g->state != GUARDIAN_FIGHTING) return;
    const Enemy *n = &w->enemies.items[g->slot];
    if (!n->active) return;
    Vec3 at = enemies_near_copy(vec3_lerp(n->prev_pos, n->pos, alpha), v->eye);
    if (g->realm == REALM_REEF) {
        draw_serpent(w, g, n, r, v, at);
        return;
    }
    const float size = tune.guardian_size[g->realm];
    if (g->realm == REALM_VERDANT) at.y += SDL_sinf(n->age * 1.5f) * size * 0.08f;   /* the hive bobs */
    const Color *palette = guardian_palette(g->realm);
    halo(r, v, at, size, g->mode == GMODE_REAR ? palette[3] : palette[1], g->mode == GMODE_REAR ? 0.6f : 0.3f);
    const Mesh3Style style = style_at(g, view3_depth(v, at), w->time);
    mesh3_draw(r, v, guardian_mesh(g->realm), at, size, n->heading, &style);
}

/* ---- the HUD ---------------------------------------------------------------- */

/* Under the top strip: its name and its health, a bar in its colour. */
static void draw_health(const World *w, const Guardian *g, Renderer *r, float text_size)
{
    /* (below the line the kit may write under the strip: DEMO, PAUSED) */
    const float cx = (float)GAME_WIDTH * 0.5f, y = tune.hud_strip_height + text_size * 1.9f;
    const float size = text_size * 0.7f, bw = 560.0f, bh = size * 0.7f;
    const Color c = g->flash > 0.0f ? WHITE : guardian_palette(g->realm)[1];
    font_draw_text(r, guardian_name(g->realm), vec2(cx, y), size, FONT_ALIGN_CENTER, c);
    const float share = clampf((float)g->hp / (float)SDL_max(g->hp_max, 1), 0.0f, 1.0f);
    const float by = y + size * 1.4f;
    const bool hidden = w->enemies.items[g->slot].hidden;
    renderer_rect(r, vec2(cx - bw * 0.5f + bw * share * 0.5f, by), bw * share, bh, color_with_alpha(c, hidden ? 0.35f : 0.85f));
    const Vec2 frame[4] = { { -bw * 0.5f, -bh * 0.5f }, { bw * 0.5f, -bh * 0.5f }, { bw * 0.5f, bh * 0.5f }, { -bw * 0.5f, bh * 0.5f } };
    neon_poly(r, frame, 4, vec2(cx, by), 1.5f, HUD_DIM);
    if (hidden) font_draw_text(r, "UNDER THE WAVES", vec2(cx, by + size * 1.3f), size * 0.8f, FONT_ALIGN_CENTER, HUD_DIM);
}

void guardian_draw_hud(const World *w, Renderer *r, float text_size)
{
    const Guardian *g = &w->guardian;
    const float cx = (float)GAME_WIDTH * 0.5f, cy = (float)GAME_HEIGHT * 0.3f, big = tune.hud_message_size;
    char text[64];
    if (w->phase == PHASE_WAVE_INTRO && g->state == GUARDIAN_WAITING) {   /* under the world's name and line */
        snprintf(text, sizeof text, "%s GUARDS THIS SECTOR", guardian_name(g->realm));
        font_draw_text(r, text, vec2(cx, cy + big * 1.6f), big * 0.3f, FONT_ALIGN_CENTER, guardian_palette(g->realm)[1]);
        return;
    }
    if (g->state != GUARDIAN_FIGHTING || w->phase == PHASE_GAME_OVER) return;
    draw_health(w, g, r, text_size);
    if (g->time < tune.guardian_intro_time) {   /* it comes in: its name, big, and what to know */
        const float k = clampf((tune.guardian_intro_time - g->time) / 0.5f, 0.0f, 1.0f);   /* fading out at the end */
        font_draw_text(r, guardian_name(g->realm), vec2(cx, cy - big * 0.5f), big * 0.8f, FONT_ALIGN_CENTER, color_scale(guardian_palette(g->realm)[1], k));
        font_draw_text(r, guardian_line(g->realm), vec2(cx, cy + big * 0.4f), big * 0.32f, FONT_ALIGN_CENTER, color_scale(HUD_DIM, k));
    }
}
