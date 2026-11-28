/* =============================================================================
 * game/land_draw.c: the landscape, tile by tile (see land_draw.h)
 *
 * Each tile is projected corner by corner (game/view3d.h) and drawn as two
 * filled triangles with a glowing outline. The ORDER makes it look solid:
 * the farthest row first, and in each row from the outside in towards the
 * camera's column. A near hill is then drawn over the tiles it hides.
 *
 * The look (art direction, so the colours stay in code): dark fills lit by
 * their slope, outlines that run from teal in the lowlands to magenta on
 * the peaks, a deep blue sea that shimmers, and an amber home pad. Far
 * tiles fade into the dark (fog), so the window's far edge never shows as
 * a hard line.
 * ============================================================================= */

#include "game/land_draw.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"

static const Color LOW_LINE  = { 0.10f, 0.85f, 0.90f, 1.0f };   /* teal */
static const Color MID_LINE  = { 0.55f, 0.35f, 1.00f, 1.0f };   /* violet */
static const Color HIGH_LINE = { 1.00f, 0.30f, 0.85f, 1.0f };   /* magenta */
static const Color SEA_LINE  = { 0.12f, 0.30f, 1.00f, 1.0f };
static const Color SEA_FILL  = { 0.01f, 0.02f, 0.09f, 1.0f };
static const Color PAD_LINE  = { 1.00f, 0.72f, 0.20f, 1.0f };   /* amber */

/* Light comes from the north-west, high up: its direction, normalised by hand. */
static const float LIGHT_X = -0.45f, LIGHT_Y = 0.80f, LIGHT_Z = 0.40f;

static Color color_lerp(Color a, Color b, float t)
{
    return (Color){ lerpf(a.r, b.r, t), lerpf(a.g, b.g, t), lerpf(a.b, b.b, t), lerpf(a.a, b.a, t) };
}

/* The outline's colour for a tile whose average height is 'h'. */
static Color height_color(const Land *land, float h)
{
    const float t = clampf((h - land->sea_level) / SDL_max(1.0f, tune.land_height_max - land->sea_level), 0.0f, 1.0f);
    return t < 0.5f ? color_lerp(LOW_LINE, MID_LINE, t * 2.0f) : color_lerp(MID_LINE, HIGH_LINE, t * 2.0f - 1.0f);
}

/* How brightly the light falls on a tile with these corner heights:
 * 0 (facing away) .. 1 (facing the light). The tile's slope gives its
 * normal: the height change across it east-west and south-north. */
static float slope_light(float h00, float h10, float h01, float h11)
{
    const float tile = tune.land_tile_size;
    const float sx = ((h10 - h00) + (h11 - h01)) * 0.5f / tile;   /* rise per unit, eastwards */
    const float sz = ((h01 - h00) + (h11 - h10)) * 0.5f / tile;   /* rise per unit, northwards */
    /* The normal of a slope (sx, sz) is (-sx, 1, -sz), then normalised. */
    const float len = SDL_sqrtf(sx * sx + 1.0f + sz * sz);
    const float d = (-sx * LIGHT_X + LIGHT_Y - sz * LIGHT_Z) / len;
    return clampf(d, 0.0f, 1.0f);
}

/* The signed distance from 'a' to 'b' round the wrapping grid (-64 .. 63). */
static int wrapped_delta(int a, int b)
{
    return land_wrap(b - a + LAND_CELLS / 2) - LAND_CELLS / 2;
}

static bool tile_on_pad(const Land *land, int i, int j)
{
    const int di = wrapped_delta(land->pad_i, i), dj = wrapped_delta(land->pad_j, j);
    const int r = tune.land_pad_radius;
    return di >= -r && di < r && dj >= -r && dj < r;
}

float land_draw_reach(void)
{
    return (float)tune.view_tiles_ahead * tune.land_tile_size;
}

/* 1 near the camera, falling to 0 at the window's far edge. */
static float fog(float depth)
{
    const float reach = land_draw_reach();
    const float t = (depth - reach * tune.view_fog_start) / SDL_max(1.0f, reach * (tune.view_fog_end - tune.view_fog_start));
    return 1.0f - clampf(t, 0.0f, 1.0f);
}

static void draw_tile(Renderer *r, const Land *land, const View3 *v, int i, int j, float time)
{
    const float tile = tune.land_tile_size;
    const float x0 = (float)i * tile, x1 = x0 + tile, z0 = (float)j * tile, z1 = z0 + tile;
    const float h00 = land_corner(land, i, j), h10 = land_corner(land, i + 1, j);
    const float h01 = land_corner(land, i, j + 1), h11 = land_corner(land, i + 1, j + 1);
    Vec2 a, b, c, d;   /* the corners on the screen: a (i, j), b (i+1, j), c (i, j+1), d (i+1, j+1) */
    float depth = 0.0f;
    if (!view3_project(v, vec3(x0, h00, z0), &a, &depth)) return;   /* too near or behind: not drawn */
    if (!view3_project(v, vec3(x1, h10, z0), &b, NULL)) return;
    if (!view3_project(v, vec3(x0, h01, z1), &c, NULL)) return;
    if (!view3_project(v, vec3(x1, h11, z1), &d, NULL)) return;
    const float lit = fog(depth);
    if (lit <= 0.0f) return;

    Color line, fill;
    if (tile_on_pad(land, i, j)) {
        line = PAD_LINE;
        fill = color_scale(PAD_LINE, tune.land_fill_brightness * (0.4f + 0.6f * slope_light(h00, h10, h01, h11)));
    } else if (land_tile_is_sea(land, i, j)) {
        /* Waves of light roll across the sea: a slow sine over the tiles. */
        const float wave = 0.55f + 0.45f * SDL_sinf(time * tune.sea_shimmer_speed + (float)i * 0.7f + (float)j * 0.45f);
        line = color_scale(SEA_LINE, wave * tune.sea_line_brightness);
        fill = SEA_FILL;
    } else {
        line = height_color(land, (h00 + h10 + h01 + h11) * 0.25f);
        fill = color_scale(line, tune.land_fill_brightness * (0.25f + 0.75f * slope_light(h00, h10, h01, h11)));
    }
    fill = color_scale(fill, lit);
    fill.a = 1.0f;   /* fills are opaque: they hide what is behind them */
    line = color_scale(line, lit * tune.land_line_brightness);

    renderer_triangle(r, a, b, d, fill);
    renderer_triangle(r, a, d, c, fill);
    const float wl = tune.land_line_width * (0.5f + 0.5f * lit);   /* thinner far away */
    renderer_line(r, a, b, wl, line);
    renderer_line(r, b, d, wl, line);
    renderer_line(r, d, c, wl, line);
    renderer_line(r, c, a, wl, line);
}

void land_draw(Renderer *r, const Land *land, const View3 *v, float time)
{
    const float tile = tune.land_tile_size;
    const int ci = (int)SDL_floorf(v->eye.x / tile), cj = (int)SDL_floorf(v->eye.z / tile);
    const int side = tune.view_tiles_side;
    for (int j = cj + tune.view_tiles_ahead; j >= cj; j--) {          /* far rows first */
        for (int k = side; k >= 0; k--) {                              /* then from the outside in */
            draw_tile(r, land, v, ci - k, j, time);
            if (k > 0) draw_tile(r, land, v, ci + k, j, time);
        }
    }
}
