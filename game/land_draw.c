/* =============================================================================
 * game/land_draw.c: the landscape, tile by tile (see land_draw.h)
 *
 * The engine queues the visible tiles and projects and draws each one
 * (render3d/landdraw.h): two filled (or textured) triangles with a glowing
 * outline, in the far-to-near list, so a near hill is drawn over the tiles
 * it hides. This file is the tiles' LOOK: tile_style fills a LandTileLook.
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
#include "render/color.h"   /* color_lerp */
#include "render3d/fog3d.h"  /* fog3_linear_reach */
#include "render3d/landdraw.h"   /* the tiles queued, projected and drawn */

static const Color PAD_LINE  = { 1.00f, 0.72f, 0.20f, 1.0f };   /* amber */
static const Color BLIGHT_LINE = { 1.00f, 0.10f, 0.25f, 1.0f };  /* crimson */
static const Color BLIGHT_FILL = { 0.16f, 0.00f, 0.04f, 1.0f };

/* Light comes from the north-west, high up: its direction, normalised by hand. */
static const Vec3 LIGHT = { -0.45f, 0.80f, 0.40f };

/* The outline's colour for a tile whose average height is 'h'. */
static Color height_color(const Land *land, float h)
{
    const RealmLook *look = realm_look((RealmId)land->realm);
    const float t = clampf((h - land->map.sea_level) / SDL_max(1.0f, land->map.height_max - land->map.sea_level), 0.0f, 1.0f);
    return t < 0.5f ? color_lerp(look->low, look->mid, t * 2.0f) : color_lerp(look->mid, look->high, t * 2.0f - 1.0f);
}

float land_draw_reach(void)
{
    return landdraw_reach(tune.view_tiles_ahead, tune.land_tile_size);
}

/* 1 near the camera, falling to 0 at the reach. */
float land_fog(float depth)
{
    return fog3_linear_reach(depth, land_draw_reach(), tune.view_fog_start, tune.view_fog_end);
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

/* What tile_style needs besides the tile: read only, for one frame. */
typedef struct TileContext {
    const Land    *land;
    const Spread  *blight;   /* may be NULL: no blight drawn */
    const Texture *atlas;    /* NULL: the vector look */
    float          time;
} TileContext;

/* How brightly the light falls on tile 't', 0..1, from its slope. */
static float slope_light(const LandTile *t)
{
    return landdraw_slope_light(t, tune.land_tile_size, LIGHT);
}

/* The look of tile 't' (a LandTileStyle): a pad, the blight, the sea or
 * the land by its height; a picture from the atlas or a flat fill; the
 * outline. False when the fog hides it. 'ctx' is a TileContext. */
static bool tile_style(const void *ctx, const LandTile *t, LandTileLook *look)
{
    const TileContext *tc = ctx;   /* void * converts to any object pointer in C */
    const Land *land = tc->land;
    const int i = t->i, j = t->j;
    const float lit = land_fog(t->depth);
    if (lit <= 0.0f) return false;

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
        si = land_delta(land->map.pads_i[pad] - tune.land_pad_radius, i);
        sj = land_delta(land->map.pads_j[pad] - tune.land_pad_radius, j);
        line = PAD_LINE;
        fill = color_scale(PAD_LINE, tune.land_fill_brightness * (0.4f + 0.6f * slope_light(t)));
    } else if (tc->blight != NULL && spread_taken(tc->blight, land_wrap(i), land_wrap(j))) {
        /* The blight throbs: a slow beat over the land, quicker where it is fresh. */
        const int age = spread_age(tc->blight, land_wrap(i), land_wrap(j));
        const float fresh = 1.0f - (float)SDL_min(age, 20) / 20.0f;
        const float beat = 0.6f + 0.4f * SDL_sinf(tc->time * (2.0f + 4.0f * fresh) + (float)(i * 3 + j * 5) * 0.4f);
        line = color_scale(BLIGHT_LINE, beat * (1.0f + fresh));
        fill = color_scale(BLIGHT_FILL, 0.6f + 0.6f * slope_light(t));
        cell = ATLAS_BLIGHT;
        whole_cell = true;
    } else if (land_tile_is_sea(land, i, j)) {
        /* Waves of light roll across the sea: a slow sine over the tiles. */
        const float wave = 0.55f + 0.45f * SDL_sinf(tc->time * tune.sea_shimmer_speed + (float)i * 0.7f + (float)j * 0.45f);
        line = color_scale(realm_look((RealmId)land->realm)->sea_line, wave * tune.sea_line_brightness);
        fill = realm_look((RealmId)land->realm)->sea_fill;
        band = ATLAS_BAND_SEA;
    } else {
        const float h = (t->h00 + t->h10 + t->h01 + t->h11) * 0.25f;
        line = height_color(land, h);
        fill = color_scale(line, tune.land_fill_brightness * (0.25f + 0.75f * slope_light(t)));
        const float share = (h - land->map.sea_level) / SDL_max(1.0f, land->map.height_max - land->map.sea_level);
        band = share < 0.3f ? ATLAS_BAND_LOW : share < 0.62f ? ATLAS_BAND_MID : ATLAS_BAND_HIGH;
    }
    fill = color_scale(fill, lit);
    fill.a = 1.0f;   /* fills are opaque: they hide what is behind them */
    line = color_scale(line, lit * tune.land_line_brightness);
    look->fill = fill;
    look->outline = true;
    if (tc->atlas != NULL) {
        /* The picture, lit by the slope and faded by the fog; the blight throbs with its outline. */
        if (whole_cell) tile_uv(atlas_cell_origin(cell), ATLAS_CELL_UV, span, si, sj, look->uv);
        else tile_uv(atlas_land_origin(land->realm, band), ATLAS_QUARTER_UV, span, si, sj, look->uv);
        float k = tune.land_texture_brightness * lit * (0.35f + 0.65f * slope_light(t));
        if (cell == ATLAS_BLIGHT) k *= 0.8f + 0.25f * SDL_sinf(tc->time * 3.0f + (float)(i * 3 + j * 5) * 0.4f);
        look->texture = tc->atlas;
        look->tint = (Color){ k, k, k, 1.0f };
        line = color_scale(line, tune.land_line_textured);
        look->outline = tune.land_line_textured > 0.0f;   /* none: pictures without the grid */
    }
    look->line = line;
    look->line_width = tune.land_line_width * (0.5f + 0.5f * lit);   /* thinner far away */
    return true;
}

void land_queue(Painter3 *p, const Land *land, const View3 *v, Uint16 kind)
{
    landdraw_queue(p, &land->map, v, tune.view_tiles_ahead, kind);
}

void land_draw_tile(Renderer *r, const Land *land, const Spread *blight, const Texture *atlas, const View3 *v, Uint32 index, float time)
{
    const TileContext ctx = { .land = land, .blight = blight, .atlas = atlas, .time = time };
    landdraw_tile(r, &land->map, v, index, tile_style, &ctx);
}
