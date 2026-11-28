/* =============================================================================
 * game/craft_shape.c: what the three craft look like (art direction)
 *
 * Each craft is a render3d Mesh3 in its own units (x right, y up, z
 * forward; about 2.4 long), the game's own designs:
 *   THE SKIMMER  a delta wing: pointed fuselage, raised glass canopy, swept
 *                wings with turned-down tips, an engine pod under each wing,
 *                a fin, twin guns under the nose;
 *   THE KESTREL  a needle: long thin fuselage, forward-swept wings, canards,
 *                a V tail and one big engine at the back;
 *   THE HAULER   a broad lifting body with four engine pods at its corners,
 *                a raised cockpit and a chin turret with two barrels.
 * The craft LEANS: it is drawn with the engine's mesh3_draw_oriented (Neon
 * Kit 0.13), turned by the craft's own axes (a Basis3). Around the mesh: a glow and flame at each engine's
 * exhaust ring, blinking lights at the wingtips, the guns' flash.
 *
 * Palette slots: 0 the guns, 1 the hull's outline, 2 the hull's fill,
 * 3 the canopy's glass, 4 the canopy's outline, 5 the engines' outline.
 * ============================================================================= */

#include "game/craft_shape.h"

#include <SDL3/SDL.h>
#include "core/config.h"
#include "core/tuning.h"
#include "game/weapons.h"
#include "render/neon.h"
#include "render3d/mesh3d.h"
#include "render3d/mesh3d_oriented.h"

#define HULL(a, b, c)   { a, b, c, 2, 1, MESH3_EDGES_ALL }
#define GLASS(a, b, c)  { a, b, c, 3, 4, MESH3_EDGES_ALL }
#define POD(a, b, c)    { a, b, c, 2, 5, MESH3_EDGES_ALL }
#define COUNT(a) ((int)(sizeof (a) / sizeof (a)[0]))

/* ---- THE SKIMMER ---------------------------------------------------------- */

static const Vec3 SKIMMER_POINTS[] = {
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

static const Mesh3Line SKIMMER_LINES[] = { { 36, 37, 0 }, { 38, 39, 0 }, { 24, 16, 5 }, { 29, 21, 5 } };

static const Mesh3Face SKIMMER_FACES[] = {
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

/* ---- THE KESTREL ---------------------------------------------------------- */

static const Vec3 KESTREL_POINTS[] = {
    { 0.0f, 0.0f, 1.6f },                                                              /* 0 nose */
    { 0.0f, 0.12f, 0.75f }, { 0.0f, 0.2f, 0.45f }, { 0.0f, 0.12f, 0.15f },             /* 1-3 canopy: front, top, back */
    { -0.13f, 0.05f, 0.7f }, { 0.13f, 0.05f, 0.7f },                                   /* 4-5 shoulders */
    { -0.18f, 0.04f, -0.4f }, { 0.18f, 0.04f, -0.4f },                                 /* 6-7 waist */
    { 0.0f, -0.09f, 0.8f }, { 0.0f, -0.12f, -0.5f },                                   /* 8-9 belly */
    { 0.0f, 0.14f, -1.0f }, { 0.0f, -0.16f, -1.0f },                                   /* 10-13 the engine's ring: top, bottom, */
    { -0.16f, -0.01f, -1.0f }, { 0.16f, -0.01f, -1.0f },                               /*        left, right */
    { -0.17f, 0.0f, -0.55f }, { -0.17f, 0.0f, -0.15f },                                /* 14-17 left wing: root back, root front, */
    { -1.0f, -0.02f, 0.15f }, { -0.95f, -0.04f, -0.05f },                              /*        tip front, tip back (swept forward) */
    { 0.17f, 0.0f, -0.55f }, { 0.17f, 0.0f, -0.15f },                                  /* 18-21 the right wing */
    { 1.0f, -0.02f, 0.15f }, { 0.95f, -0.04f, -0.05f },
    { -0.1f, 0.02f, 0.95f }, { -0.38f, 0.0f, 0.75f }, { -0.1f, 0.02f, 0.7f },          /* 22-24 left canard */
    { 0.1f, 0.02f, 0.95f }, { 0.38f, 0.0f, 0.75f }, { 0.1f, 0.02f, 0.7f },             /* 25-27 right canard */
    { -0.08f, 0.08f, -0.6f }, { -0.1f, 0.08f, -0.95f }, { -0.35f, 0.45f, -1.0f },      /* 28-30 left tail fin (a V) */
    { 0.08f, 0.08f, -0.6f }, { 0.1f, 0.08f, -0.95f }, { 0.35f, 0.45f, -1.0f },         /* 31-33 right tail fin */
    { -0.07f, -0.06f, 0.4f }, { -0.07f, -0.06f, 1.2f },                                /* 34-37 the guns */
    { 0.07f, -0.06f, 0.4f }, { 0.07f, -0.06f, 1.2f },
};
static const Mesh3Line KESTREL_LINES[] = { { 34, 35, 0 }, { 36, 37, 0 } };
static const Mesh3Face KESTREL_FACES[] = {
    HULL(0, 4, 1), HULL(0, 1, 5),                                          /* the nose's top */
    GLASS(1, 4, 2), GLASS(1, 2, 5), GLASS(2, 4, 3), GLASS(2, 3, 5),        /* the canopy */
    HULL(3, 4, 6), HULL(3, 7, 5), HULL(3, 6, 10), HULL(3, 10, 7),          /* the back */
    HULL(0, 8, 4), HULL(0, 5, 8), HULL(4, 8, 9), HULL(4, 9, 6), HULL(5, 9, 8), HULL(5, 7, 9),   /* the belly */
    POD(6, 10, 12), POD(7, 13, 10), POD(6, 12, 11), POD(7, 11, 13), POD(6, 9, 11), POD(7, 11, 9),   /* round the engine */
    HULL(14, 15, 16), HULL(14, 16, 17), HULL(18, 19, 20), HULL(18, 20, 21),   /* the wings */
    HULL(22, 23, 24), HULL(25, 26, 27),                                    /* the canards */
    HULL(28, 29, 30), HULL(31, 32, 33),                                    /* the tail */
};

/* ---- THE HAULER ------------------------------------------------------------ */

/* A pod's five points at (x, z): its front, and the ring at its back
 * (top, bottom, outer, inner). 'o' is -1 on the left, +1 on the right. */
#define PODPTS(x, z, o) { x, -0.1f, (z) + 0.35f }, { x, 0.02f, (z) - 0.3f }, { x, -0.24f, (z) - 0.3f }, \
                        { (x) + (o) * 0.13f, -0.11f, (z) - 0.3f }, { (x) - (o) * 0.13f, -0.11f, (z) - 0.3f }
static const Vec3 HAULER_POINTS[] = {
    { 0.0f, 0.0f, 1.0f },                                                              /* 0 nose */
    { -0.55f, 0.0f, 0.75f }, { 0.55f, 0.0f, 0.75f },                                   /* 1-2 front corners */
    { -0.85f, 0.0f, 0.0f }, { 0.85f, 0.0f, 0.0f },                                     /* 3-4 widest */
    { -0.7f, 0.0f, -0.9f }, { 0.7f, 0.0f, -0.9f },                                     /* 5-6 back corners */
    { 0.0f, 0.0f, -1.0f },                                                             /* 7 tail */
    { 0.0f, 0.22f, 0.35f }, { 0.0f, 0.25f, -0.55f },                                   /* 8-9 the deck's ridge */
    { -0.4f, 0.18f, -0.2f }, { 0.4f, 0.18f, -0.2f },                                   /* 10-11 the deck's shoulders */
    { 0.0f, 0.36f, 0.45f }, { 0.0f, 0.2f, 0.75f },                                     /* 12-13 the cockpit: top, front */
    { 0.0f, -0.22f, -0.1f },                                                           /* 14 belly */
    PODPTS(-0.95f, 0.45f, -1.0f), PODPTS(0.95f, 0.45f, 1.0f),                          /* 15-24 front pods */
    PODPTS(-0.95f, -0.6f, -1.0f), PODPTS(0.95f, -0.6f, 1.0f),                          /* 25-34 back pods */
    { -0.08f, -0.15f, 0.55f }, { -0.08f, -0.15f, 1.25f },                              /* 35-38 the turret's barrels */
    { 0.08f, -0.15f, 0.55f }, { 0.08f, -0.15f, 1.25f },
};
#undef PODPTS
static const Mesh3Line HAULER_LINES[] = { { 35, 36, 0 }, { 37, 38, 0 }, { 15, 1, 5 }, { 20, 2, 5 }, { 25, 5, 5 }, { 30, 6, 5 } };
#define PODFACES(f) POD(f, (f) + 1, (f) + 3), POD(f, (f) + 3, (f) + 2), POD(f, (f) + 2, (f) + 4), POD(f, (f) + 4, (f) + 1)
static const Mesh3Face HAULER_FACES[] = {
    HULL(0, 1, 13), HULL(0, 13, 2), HULL(13, 1, 8), HULL(13, 8, 2),        /* the deck */
    HULL(8, 1, 10), HULL(8, 11, 2), HULL(1, 3, 10), HULL(2, 11, 4),
    HULL(3, 5, 10), HULL(4, 11, 6), HULL(10, 5, 9), HULL(11, 9, 6),
    HULL(5, 7, 9), HULL(9, 7, 6), HULL(8, 10, 9), HULL(8, 9, 11),
    GLASS(13, 12, 8), GLASS(13, 1, 12), GLASS(13, 12, 2),                  /* the cockpit */
    HULL(0, 14, 1), HULL(0, 2, 14), HULL(1, 14, 3), HULL(2, 4, 14),        /* the belly */
    HULL(3, 14, 5), HULL(4, 6, 14), HULL(5, 14, 7), HULL(6, 7, 14),
    PODFACES(15), PODFACES(20), PODFACES(25), PODFACES(30),               /* the four pods */
};
#undef PODFACES
#undef HULL
#undef GLASS
#undef POD

/* One craft's shape and where its parts are: each engine's exhaust ring
 * (four point numbers), the wingtip lights, the guns' muzzles. */
typedef struct CraftShape {
    const Vec3      *points;
    int              point_count;
    const Mesh3Line *lines;
    int              line_count;
    const Mesh3Face *faces;
    int              face_count;
    Uint8            engines[4][4];
    int              engine_count;
    Uint8            light_left, light_right;
    Uint8            guns[2];
} CraftShape;

#define SHAPE(name) name##_POINTS, COUNT(name##_POINTS), name##_LINES, COUNT(name##_LINES), name##_FACES, COUNT(name##_FACES)
static const CraftShape SHAPES[SHIP_COUNT] = {
    [SHIP_BALANCED] = { SHAPE(SKIMMER), { { 24, 25, 26, 27 }, { 29, 30, 31, 32 } }, 2, 17, 22, { 37, 39 } },
    [SHIP_FAST]     = { SHAPE(KESTREL), { { 10, 11, 12, 13 } }, 1, 16, 20, { 35, 37 } },
    [SHIP_HEAVY]    = { SHAPE(HAULER), { { 16, 17, 18, 19 }, { 21, 22, 23, 24 }, { 26, 27, 28, 29 }, { 31, 32, 33, 34 } }, 4, 3, 4, { 36, 38 } },
};
#undef SHAPE
_Static_assert(COUNT(SKIMMER_POINTS) <= (int)MESH3_MAX_POINTS && COUNT(SKIMMER_FACES) <= (int)MESH3_MAX_FACES, "the Skimmer fits a Mesh3");
_Static_assert(COUNT(KESTREL_POINTS) <= (int)MESH3_MAX_POINTS && COUNT(KESTREL_FACES) <= (int)MESH3_MAX_FACES, "the Kestrel fits a Mesh3");
_Static_assert(COUNT(HAULER_POINTS) <= (int)MESH3_MAX_POINTS && COUNT(HAULER_FACES) <= (int)MESH3_MAX_FACES, "the Hauler fits a Mesh3");

static const Color GLASS_FILL  = { 0.05f, 0.22f, 0.28f, 1.0f };
static const Color GLASS_LINE  = { 0.5f, 0.95f, 1.0f, 1.0f };
static const Color POD_LINE    = { 0.4f, 0.75f, 1.0f, 1.0f };
static const Color ENGINE_GLOW = { 0.35f, 0.7f, 1.0f, 1.0f };
static const Color LIGHT_LEFT  = { 1.0f, 0.2f, 0.2f, 1.0f };
static const Color LIGHT_RIGHT = { 0.2f, 1.0f, 0.35f, 1.0f };
static const Vec3  SUN = { -0.45f, 0.80f, 0.40f };

static const CraftShape *shape_of(ShipType ship)
{
    return &SHAPES[(ship >= 0 && ship < SHIP_COUNT) ? ship : SHIP_BALANCED];
}

/* What changes from one drawing to the next. */
typedef struct CraftLook {
    float thrust;      /* 0..1: the engines' glow and flame */
    float time;        /* seconds: the flicker and the blinking lights */
    float flash;       /* > 0: the guns flash */
    float brightness;  /* 1: as it is; less: dimmed (a locked craft on the launch screen) */
    Color guns;        /* the weapon in hand's colour */
} CraftLook;

/* Draws craft 'ship' at 'at' with its own axes (right, up, forward) and size 's'. */
static void draw_shape(Renderer *r, const View3 *v, ShipType ship, Vec3 at, Vec3 right, Vec3 up, Vec3 fwd, float s, const CraftLook *look)
{
    const CraftShape *shape = shape_of(ship);
    /* Where its parts are in the world (the engines, the lights, the guns), from the same axes the mesh is drawn with.
     * 'static': kept off the stack, filled anew each time. */
    static Vec3 world[MESH3_MAX_POINTS];
    for (int k = 0; k < shape->point_count; k++) {
        const Vec3 p = shape->points[k];
        world[k] = vec3_add(at, vec3_add(vec3_scale(right, p.x * s), vec3_add(vec3_scale(up, p.y * s), vec3_scale(fwd, p.z * s))));
    }
    /* The engines first (behind the hull from most views): a glow at each exhaust ring, a flame with thrust. */
    const float flicker = 0.85f + 0.15f * SDL_sinf(look->time * 47.0f) * SDL_sinf(look->time * 31.0f);
    for (int e = 0; e < shape->engine_count; e++) {
        const Uint8 *ring = shape->engines[e];
        const Vec3 back = vec3_scale(vec3_add(vec3_add(world[ring[0]], world[ring[1]]), vec3_add(world[ring[2]], world[ring[3]])), 0.25f);
        Vec2 a, b;
        if (!view3_project(v, back, &a, NULL)) continue;
        const float k = v->focal / SDL_max(view3_depth(v, back), 1.0f);
        renderer_glow(r, a, SDL_max(4.0f, s * (0.25f + 0.35f * look->thrust) * k), color_scale(ENGINE_GLOW, (0.4f + 0.9f * look->thrust) * look->brightness));
        if (look->thrust > 0.0f && view3_project(v, vec3_sub(back, vec3_add(vec3_scale(fwd, (0.3f + 0.8f * look->thrust * flicker) * s), vec3_scale(up, 0.25f * s))), &b, NULL)) {
            neon_line(r, a, b, tune.vector_line_width * 1.5f, color_scale(ENGINE_GLOW, 1.2f * look->brightness));
        }
    }
    const Mesh3 mesh = { shape->points, shape->point_count, shape->lines, shape->line_count, shape->faces, shape->face_count };
    const Color hull = ship_def(ship)->color;
    const Color palette[6] = { look->guns, hull, color_scale(hull, 0.09f), GLASS_FILL, GLASS_LINE, POD_LINE };
    const Mesh3OrientedStyle style = { .base = {
        .palette = palette, .line_width = tune.vector_line_width, .line_ref_depth = tune.view_eye_back,
        .brightness = look->brightness, .light = &SUN, .ambient = 0.45f,
    } };
    const Basis3 basis = { .right = right, .up = up, .forward = fwd };
    mesh3_draw_oriented(r, v, &mesh, at, s, &basis, &style);
    /* The wingtip lights blink in turn; the guns flash when they fire. */
    Vec2 p;
    const bool blink = SDL_fmodf(look->time, 1.2f) < 0.15f;
    if (blink && view3_project(v, world[shape->light_left], &p, NULL)) renderer_glow(r, p, 10.0f, color_scale(LIGHT_LEFT, 1.5f * look->brightness));
    if (!blink && SDL_fmodf(look->time + 0.6f, 1.2f) < 0.15f && view3_project(v, world[shape->light_right], &p, NULL)) {
        renderer_glow(r, p, 10.0f, color_scale(LIGHT_RIGHT, 1.5f * look->brightness));
    }
    if (look->flash > 0.0f) {
        for (int g = 0; g < 2; g++) {
            if (view3_project(v, world[shape->guns[g]], &p, NULL)) renderer_glow(r, p, 18.0f, color_scale(look->guns, 2.0f));
        }
    }
}

void craft_draw(const World *w, Renderer *r, const View3 *v, Vec3 at, Vec2 attitude)
{
    const float s = tune.craft_draw_size * ship_def(w->ship)->draw_scale * 1.25f;
    const Vec3 up = flight_axis(attitude);
    /* Its nose points the way the camera faces, kept at right angles to its up axis. */
    const Vec3 facing = view3_forward_flat(v);
    const Vec3 fwd = vec3_normalise(vec3_sub(facing, vec3_scale(up, vec3_dot(facing, up))), facing);
    const CraftLook look = { w->alive ? w->craft.throttle : 0.0f, w->time, w->muzzle_flash, 1.0f, weapon_color(w->arsenal.selected) };
    draw_shape(r, v, w->ship, at, vec3_cross(up, fwd), up, fwd, s, &look);
}

void craft_draw_model(Renderer *r, ShipType ship, Vec2 pos, float height, float tilt, float lit)
{
    /* A small camera of its own, a little above the craft, looking at it as it turns slowly. */
    const float t = (float)SDL_GetTicks() / 1000.0f;   /* drawing only: the rules never see the clock */
    const float fov = 0.6f, distance = 8.0f, rise = 4.5f;
    View3 v;
    view3_init(&v, vec3(0.0f, rise, -distance), 0.0f, SDL_atanf(rise / distance), fov,
               vec2((float)GAME_WIDTH, (float)GAME_HEIGHT), pos, 0.1f);
    const float s = height / SDL_max(v.focal, 1.0f) * distance * 0.55f;   /* about 'height' across on the screen */
    const float yaw = t * 0.6f + tilt * 0.3f;
    const Vec3 fwd = vec3(SDL_sinf(yaw), 0.0f, SDL_cosf(yaw)), up = vec3(0.0f, 1.0f, 0.0f);
    const CraftLook look = { 0.35f, t, 0.0f, lit, ship_def(ship)->color };
    draw_shape(r, &v, ship, vec3(0.0f, 0.0f, 0.0f), vec3_cross(up, fwd), up, fwd, s, &look);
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
