/* =============================================================================
 * game/land_draw.c: the landscape, tile by tile (see land_draw.h)
 *
 * Each tile is projected corner by corner (game/view3d.h) and drawn as two
 * filled triangles with a glowing outline. The ORDER makes it look solid:
 * the farthest row first, and in each row from the outside in towards the
 * camera's column. A near hill is then drawn over the tiles it hides.
 *
 * The look (art direction, so the colours stay in code): dark fills lit by
 * their slope, outlines that run from the world's lowland colour to its
 * peaks' (game/realms.c: teal to magenta in VERDANT), a sea that shimmers,
 * amber landing pads, and the blight's throbbing crimson. Far
 * tiles fade into the dark (fog), so the window's far edge never shows as
 * a hard line.
 * ============================================================================= */

#include "game/land_draw.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"
#include "game/art_atlas.h"
#include "game/realms.h"

static const Color PAD_LINE  = { 1.00f, 0.72f, 0.20f, 1.0f };   /* amber */
static const Color BLIGHT_LINE = { 1.00f, 0.10f, 0.25f, 1.0f };  /* crimson */
static const Color BLIGHT_FILL = { 0.16f, 0.00f, 0.04f, 1.0f };

/* Light comes from the north-west, high up: its direction, normalised by hand. */
static const float LIGHT_X = -0.45f, LIGHT_Y = 0.80f, LIGHT_Z = 0.40f;

static Color color_lerp(Color a, Color b, float t)
{
    return (Color){ lerpf(a.r, b.r, t), lerpf(a.g, b.g, t), lerpf(a.b, b.b, t), lerpf(a.a, b.a, t) };
}

/* The outline's colour for a tile whose average height is 'h'. */
static Color height_color(const Land *land, float h)
{
    const RealmLook *look = realm_look((RealmId)land->realm);
    const float t = clampf((h - land->sea_level) / SDL_max(1.0f, land->height_max - land->sea_level), 0.0f, 1.0f);
    return t < 0.5f ? color_lerp(look->low, look->mid, t * 2.0f) : color_lerp(look->mid, look->high, t * 2.0f - 1.0f);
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


float land_draw_reach(void)
{
    return (float)tune.view_tiles_ahead * tune.land_tile_size;
}

/* 1 near the camera, falling to 0 at the reach. */
float land_fog(float depth)
{
    const float reach = land_draw_reach();
    const float t = (depth - reach * tune.view_fog_start) / SDL_max(1.0f, reach * (tune.view_fog_end - tune.view_fog_start));
    return 1.0f - clampf(t, 0.0f, 1.0f);
}

/* Every world's land cell must be in the atlas (game/art_atlas.h). */
_Static_assert((int)ATLAS_LANDS == (int)REALM_COUNT, "one atlas land cell per world");

/* The texture coordinates of tile (i, j)'s corners in a picture whose top
 * left corner is 'o' and whose side is 'size' (texture coordinates), and
 * which spans 'span' x 'span' tiles, at (si, sj) within that span: [0] (i, j),
 * [1] (i+1, j), [2] (i, j+1), [3] (i+1, j+1). The world's north (+j) is the
 * picture's up (smaller v). A small inset (the same few pixels for every
 * picture) keeps neighbouring pictures out at small mip levels. */
static void tile_uv(Vec2 o, float size, int span, int si, int sj, Vec2 uv[4])
{
    const float inset = ATLAS_CELL_UV * 0.006f, s = (size - 2.0f * inset) / (float)span;
    const float u0 = o.x + inset + (float)si * s, v1 = o.y + size - inset - (float)sj * s;
    uv[0] = vec2(u0, v1);
    uv[1] = vec2(u0 + s, v1);
    uv[2] = vec2(u0, v1 - s);
    uv[3] = vec2(u0 + s, v1 - s);
}

static void draw_tile(Renderer *r, const Land *land, const Spread *blight, const Texture *atlas, const View3 *v, int i, int j, float time)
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
    const float lit = land_fog(depth);
    if (lit <= 0.0f) return;

    Color line, fill;
    /* With the atlas: the tile's picture (a whole cell, or a quarter of the
     * world's land cell: 'band'), and which part of it (see tile_uv). */
    AtlasCell cell = ATLAS_LAND_CELL[0];   /* used only when 'whole_cell' */
    AtlasBand band = ATLAS_BAND_LOW;
    bool whole_cell = false;
    int span = ATLAS_TEXTURE_TILES, si = land_wrap(i) % ATLAS_TEXTURE_TILES, sj = land_wrap(j) % ATLAS_TEXTURE_TILES;
    const int pad = land_pad_at(land, i, j);
    if (pad >= 0) {
        cell = ATLAS_PAD;
        whole_cell = true;
        span = tune.land_pad_radius * 2;
        si = land_delta(land->pads_i[pad] - tune.land_pad_radius, i);
        sj = land_delta(land->pads_j[pad] - tune.land_pad_radius, j);
    }
    if (pad >= 0) {
        line = PAD_LINE;
        fill = color_scale(PAD_LINE, tune.land_fill_brightness * (0.4f + 0.6f * slope_light(h00, h10, h01, h11)));
    } else if (blight != NULL && spread_taken(blight, land_wrap(i), land_wrap(j))) {
        /* The blight throbs: a slow beat over the land, quicker where it is fresh. */
        const int age = spread_age(blight, land_wrap(i), land_wrap(j));
        const float fresh = 1.0f - (float)SDL_min(age, 20) / 20.0f;
        const float beat = 0.6f + 0.4f * SDL_sinf(time * (2.0f + 4.0f * fresh) + (float)(i * 3 + j * 5) * 0.4f);
        line = color_scale(BLIGHT_LINE, beat * (1.0f + fresh));
        fill = color_scale(BLIGHT_FILL, 0.6f + 0.6f * slope_light(h00, h10, h01, h11));
        cell = ATLAS_BLIGHT;
        whole_cell = true;
    } else if (land_tile_is_sea(land, i, j)) {
        /* Waves of light roll across the sea: a slow sine over the tiles. */
        const float wave = 0.55f + 0.45f * SDL_sinf(time * tune.sea_shimmer_speed + (float)i * 0.7f + (float)j * 0.45f);
        line = color_scale(realm_look((RealmId)land->realm)->sea_line, wave * tune.sea_line_brightness);
        fill = realm_look((RealmId)land->realm)->sea_fill;
        band = ATLAS_BAND_SEA;
    } else {
        const float h = (h00 + h10 + h01 + h11) * 0.25f;
        line = height_color(land, h);
        fill = color_scale(line, tune.land_fill_brightness * (0.25f + 0.75f * slope_light(h00, h10, h01, h11)));
        const float t = (h - land->sea_level) / SDL_max(1.0f, land->height_max - land->sea_level);
        band = t < 0.3f ? ATLAS_BAND_LOW : t < 0.62f ? ATLAS_BAND_MID : ATLAS_BAND_HIGH;
    }
    fill = color_scale(fill, lit);
    fill.a = 1.0f;   /* fills are opaque: they hide what is behind them */
    line = color_scale(line, lit * tune.land_line_brightness);

    if (atlas != NULL) {
        /* The picture, lit by the slope and faded by the fog; the blight throbs with its outline. */
        Vec2 uv[4];
        if (whole_cell) tile_uv(atlas_cell_origin(cell), ATLAS_CELL_UV, span, si, sj, uv);
        else tile_uv(atlas_land_origin(land->realm, band), ATLAS_QUARTER_UV, span, si, sj, uv);
        float k = tune.land_texture_brightness * lit * (0.35f + 0.65f * slope_light(h00, h10, h01, h11));
        if (cell == ATLAS_BLIGHT) k *= 0.8f + 0.25f * SDL_sinf(time * 3.0f + (float)(i * 3 + j * 5) * 0.4f);
        const Color tint = { k, k, k, 1.0f };
        renderer_textured_triangle(r, atlas, a, b, d, uv[0], uv[1], uv[3], tint);
        renderer_textured_triangle(r, atlas, a, d, c, uv[0], uv[3], uv[2], tint);
        line = color_scale(line, tune.land_line_textured);
        if (tune.land_line_textured <= 0.0f) return;   /* pictures without the grid */
    } else {
        renderer_triangle(r, a, b, d, fill);
        renderer_triangle(r, a, d, c, fill);
    }
    const float wl = tune.land_line_width * (0.5f + 0.5f * lit);   /* thinner far away */
    renderer_line(r, a, b, wl, line);
    renderer_line(r, b, d, wl, line);
    renderer_line(r, d, c, wl, line);
    renderer_line(r, c, a, wl, line);
}

/* A tile's unwrapped place, packed in one number: (i, j) as two 16-bit
 * halves. The casts through Uint16 / Sint16 keep negative numbers right. */
static Uint32 pack(int i, int j)
{
    return ((Uint32)(Uint16)i << 16) | (Uint32)(Uint16)j;
}

void land_queue(Painter3 *p, const Land *land, const View3 *v, Uint16 kind)
{
    const float tile = tune.land_tile_size, reach = land_draw_reach();
    const int ci = (int)SDL_floorf(v->eye.x / tile), cj = (int)SDL_floorf(v->eye.z / tile);
    const int n = tune.view_tiles_ahead;
    for (int j = cj - n; j <= cj + n; j++) {
        for (int i = ci - n; i <= ci + n; i++) {
            const float h00 = land_corner(land, i, j), h10 = land_corner(land, i + 1, j);
            const float h01 = land_corner(land, i, j + 1), h11 = land_corner(land, i + 1, j + 1);
            const float lo = SDL_min(SDL_min(h00, h10), SDL_min(h01, h11)), hi = SDL_max(SDL_max(h00, h10), SDL_max(h01, h11));
            /* A ball round the tile: its middle, and wide enough for its corners and its slope. */
            const Vec3 mid = vec3(((float)i + 0.5f) * tile, (lo + hi) * 0.5f, ((float)j + 0.5f) * tile);
            const float radius = tile * 0.71f + (hi - lo) * 0.5f;
            if (!view3_sphere_visible(v, mid, radius, reach)) continue;
            painter3_add(p, view3_depth(v, mid), kind, pack(i, j));
        }
    }
}

void land_draw_tile(Renderer *r, const Land *land, const Spread *blight, const Texture *atlas, const View3 *v, Uint32 index, float time)
{
    draw_tile(r, land, blight, atlas, v, (Sint16)(Uint16)(index >> 16), (Sint16)(Uint16)(index & 0xFFFFu), time);
}
