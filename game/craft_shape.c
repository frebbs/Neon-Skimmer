/* =============================================================================
 * game/craft_shape.c: what the player's craft looks like (art direction)
 *
 * A delta-winged skimmer of the game's own design: a pointed fuselage with a
 * raised glass canopy, swept wings with turned-down tips, an engine pod
 * under each wing whose exhaust glows with the thrust, a tail fin, and twin
 * gun barrels under the nose. It is a render3d Mesh3 in its own units (x
 * right, y up, z forward; about 2.4 long), but the craft LEANS, which
 * mesh3_draw's yaw alone cannot show: so each frame its points are turned
 * into the world by the craft's own axes, and the turned copy is drawn
 * (at the origin, unscaled, unturned). The faces still sort far to near.
 *
 * Palette slots: 0 the guns, 1 the hull's outline, 2 the hull's fill,
 * 3 the canopy's glass, 4 the canopy's outline, 5 the pods' outline.
 * ============================================================================= */

#include "game/craft_shape.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"
#include "game/weapons.h"
#include "render/neon.h"
#include "render3d/mesh3d.h"

static const Vec3 POINTS[] = {
    { 0.0f, 0.0f, 1.4f },                                                              /* 0 nose */
    { 0.0f, 0.16f, 0.55f }, { 0.0f, 0.28f, 0.12f }, { 0.0f, 0.17f, -0.25f },           /* 1-3 canopy: front, top, back */
    { -0.22f, 0.07f, 0.45f }, { 0.22f, 0.07f, 0.45f },                                 /* 4-5 shoulders */
    { -0.28f, 0.05f, -0.3f }, { 0.28f, 0.05f, -0.3f },                                 /* 6-7 waist */
    { -0.16f, 0.02f, -0.9f }, { 0.16f, 0.02f, -0.9f },                                 /* 8-9 tail */
    { 0.0f, -0.12f, 0.6f }, { 0.0f, -0.15f, -0.3f },                                   /* 10-11 belly */
    { 0.0f, 0.03f, -1.0f },                                                            /* 12 tail's end */
    { -0.25f, 0.0f, 0.2f }, { -1.15f, -0.06f, -0.45f }, { -1.2f, -0.1f, -0.75f },      /* 13-16 left wing: root front, tip front, tip back, root back */
    { -0.25f, 0.0f, -0.75f }, { -1.25f, -0.3f, -0.62f },                               /*        and its turned-down tip (17) */
    { 0.25f, 0.0f, 0.2f }, { 1.15f, -0.06f, -0.45f }, { 1.2f, -0.1f, -0.75f },         /* 18-22 the right wing */
    { 0.25f, 0.0f, -0.75f }, { 1.25f, -0.3f, -0.62f },
    { -0.55f, -0.12f, 0.0f }, { -0.55f, -0.01f, -0.85f }, { -0.55f, -0.25f, -0.85f },  /* 23-27 left pod: front, back top, bottom, */
    { -0.69f, -0.13f, -0.85f }, { -0.41f, -0.13f, -0.85f },                            /*        outer, inner */
    { 0.55f, -0.12f, 0.0f }, { 0.55f, -0.01f, -0.85f }, { 0.55f, -0.25f, -0.85f },     /* 28-32 right pod */
    { 0.69f, -0.13f, -0.85f }, { 0.41f, -0.13f, -0.85f },
    { 0.0f, 0.05f, -0.45f }, { 0.0f, 0.03f, -0.95f }, { 0.0f, 0.42f, -0.98f },         /* 33-35 fin: base front, base back, top */
    { -0.12f, -0.08f, 0.2f }, { -0.12f, -0.08f, 1.05f },                               /* 36-39 the gun barrels */
    { 0.12f, -0.08f, 0.2f }, { 0.12f, -0.08f, 1.05f },
};
enum { POINT_COUNT = (int)(sizeof POINTS / sizeof POINTS[0]) };

static const Mesh3Line LINES[] = { { 36, 37, 0 }, { 38, 39, 0 }, { 24, 16, 5 }, { 29, 21, 5 } };

#define HULL(a, b, c)   { a, b, c, 2, 1, MESH3_EDGES_ALL }
#define GLASS(a, b, c)  { a, b, c, 3, 4, MESH3_EDGES_ALL }
#define POD(a, b, c)    { a, b, c, 2, 5, MESH3_EDGES_ALL }
static const Mesh3Face FACES[] = {
    HULL(0, 4, 1), HULL(0, 1, 5),                                  /* the nose's top */
    GLASS(1, 4, 2), GLASS(1, 2, 5), GLASS(4, 6, 2), GLASS(5, 2, 7), GLASS(2, 6, 3), GLASS(2, 3, 7),   /* the canopy */
    HULL(3, 6, 8), HULL(3, 8, 12), HULL(3, 9, 7), HULL(3, 12, 9),  /* the back */
    HULL(0, 10, 4), HULL(0, 5, 10), HULL(4, 10, 11), HULL(4, 11, 6), HULL(5, 11, 10), HULL(5, 7, 11),   /* the belly */
    HULL(6, 11, 8), HULL(7, 9, 11), HULL(8, 11, 12), HULL(9, 12, 11),
    HULL(13, 14, 16), HULL(14, 15, 16), HULL(14, 17, 15),          /* the left wing */
    HULL(18, 19, 21), HULL(19, 20, 21), HULL(19, 22, 20),          /* the right wing */
    POD(23, 24, 26), POD(23, 26, 25), POD(23, 25, 27), POD(23, 27, 24),   /* the pods' noses */
    POD(28, 29, 31), POD(28, 31, 30), POD(28, 30, 32), POD(28, 32, 29),
    HULL(33, 34, 35),                                              /* the fin */
};
#undef HULL
#undef GLASS
#undef POD

#define COUNT(a) ((int)(sizeof (a) / sizeof (a)[0]))
_Static_assert((int)POINT_COUNT <= (int)MESH3_MAX_POINTS && COUNT(FACES) <= (int)MESH3_MAX_FACES, "the craft fits a Mesh3");

static const Color GLASS_FILL = { 0.05f, 0.22f, 0.28f, 1.0f };
static const Color GLASS_LINE = { 0.5f, 0.95f, 1.0f, 1.0f };
static const Color POD_LINE   = { 0.4f, 0.75f, 1.0f, 1.0f };
static const Color ENGINE_GLOW = { 0.35f, 0.7f, 1.0f, 1.0f };
static const Color LIGHT_LEFT  = { 1.0f, 0.2f, 0.2f, 1.0f };
static const Color LIGHT_RIGHT = { 0.2f, 1.0f, 0.35f, 1.0f };
static const Vec3  SUN = { -0.45f, 0.80f, 0.40f };

/* The middle of a pod's exhaust (the four back points 'first'+1 .. +4). */
static Vec3 exhaust_of(const Vec3 *world, int first)
{
    return vec3_scale(vec3_add(vec3_add(world[first + 1], world[first + 2]), vec3_add(world[first + 3], world[first + 4])), 0.25f);
}

void craft_draw(const World *w, Renderer *r, const View3 *v, Vec3 at, Vec2 attitude)
{
    const ShipDef *ship = ship_def(w->ship);
    const float s = tune.craft_draw_size * ship->draw_scale * 1.25f;
    const Vec3 up = flight_axis(attitude);
    /* Its nose points the way the camera faces, kept at right angles to its up axis. */
    const Vec3 facing = view3_forward_flat(v);
    const Vec3 fwd = vec3_normalise(vec3_sub(facing, vec3_scale(up, vec3_dot(facing, up))), facing);
    const Vec3 right = vec3_cross(up, fwd);
    /* The points turned into the world, 'static': kept off the stack, filled anew each frame. */
    static Vec3 world[POINT_COUNT];
    for (int k = 0; k < POINT_COUNT; k++) {
        const Vec3 p = POINTS[k];
        world[k] = vec3_add(at, vec3_add(vec3_scale(right, -p.x * s), vec3_add(vec3_scale(up, p.y * s), vec3_scale(fwd, p.z * s))));
    }
    /* The engines first (behind the hull from most views): a glow at each pod's exhaust, a flame with thrust. */
    const float thrust = w->alive ? w->craft.throttle : 0.0f;
    const float flicker = 0.85f + 0.15f * SDL_sinf(w->time * 47.0f) * SDL_sinf(w->time * 31.0f);
    for (int pod = 0; pod < 2; pod++) {
        const Vec3 back = exhaust_of(world, pod == 0 ? 23 : 28);
        Vec2 a, b;
        if (!view3_project(v, back, &a, NULL)) continue;
        const float k = v->focal / SDL_max(view3_depth(v, back), 1.0f);
        renderer_glow(r, a, SDL_max(4.0f, s * (0.25f + 0.35f * thrust) * k), color_scale(ENGINE_GLOW, 0.4f + 0.9f * thrust));
        if (thrust > 0.0f && view3_project(v, vec3_sub(back, vec3_add(vec3_scale(fwd, (0.3f + 0.8f * thrust * flicker) * s), vec3_scale(up, 0.25f * s))), &b, NULL)) {
            neon_line(r, a, b, tune.vector_line_width * 1.5f, color_scale(ENGINE_GLOW, 1.2f));
        }
    }
    const Mesh3 mesh = { world, POINT_COUNT, LINES, COUNT(LINES), FACES, COUNT(FACES) };
    const Color palette[6] = {
        weapon_color(w->arsenal.selected),               /* the guns: the weapon in hand */
        ship->color,
        color_scale(ship->color, 0.09f),
        GLASS_FILL, GLASS_LINE, POD_LINE,
    };
    const Mesh3Style style = {
        .palette = palette, .line_width = tune.vector_line_width, .line_ref_depth = tune.view_eye_back,
        .brightness = 1.0f, .light = &SUN, .ambient = 0.45f,
    };
    mesh3_draw(r, v, &mesh, vec3(0.0f, 0.0f, 0.0f), 1.0f, 0.0f, &style);
    /* The wingtip lights blink in turn; the guns flash when they fire. */
    Vec2 p;
    const bool blink = SDL_fmodf(w->time, 1.2f) < 0.15f;
    if (blink && view3_project(v, world[17], &p, NULL)) renderer_glow(r, p, 10.0f, color_scale(LIGHT_LEFT, 1.5f));
    if (!blink && SDL_fmodf(w->time + 0.6f, 1.2f) < 0.15f && view3_project(v, world[22], &p, NULL)) renderer_glow(r, p, 10.0f, color_scale(LIGHT_RIGHT, 1.5f));
    if (w->muzzle_flash > 0.0f) {
        for (int g = 37; g <= 39; g += 2) {
            if (view3_project(v, world[g], &p, NULL)) renderer_glow(r, p, 18.0f, color_scale(weapon_color(w->arsenal.selected), 2.0f));
        }
    }
}

bool skimmer_sound_for_event(const GameEvent *e, SfxId *id, float *volume)
{
    if (e->type != EVT_SHOT_FIRED) return true;   /* the rest as game/sounds.def says */
    switch ((WeaponId)e->value) {
    case WEAPON_SCATTER: *id = SFX_BLAST;        *volume = 0.5f; break;
    case WEAPON_LANCE:   *id = SFX_SHIELD_BREAK; *volume = 0.6f; break;
    case WEAPON_MORTAR:  *id = SFX_BLAST;        *volume = 0.9f; break;
    case WEAPON_SEEKER:  *id = SFX_SPECIAL_USE;  *volume = 0.6f; break;
    default: break;
    }
    return true;
}
