/* =============================================================================
 * game/view3d.h: a perspective camera, and points of the world on the screen
 *
 * The engine's renderer draws flat 2D triangles and lines. To show a 3D
 * world the game works out, for each point, where it lands on the screen
 * (a PERSPECTIVE PROJECTION): far things come closer to the middle of the
 * screen, near things spread out. Whatever covers what is settled by the
 * ORDER of drawing: far things first, near things over them (the
 * "painter's algorithm", which is how home computers of the 1980s did it).
 *
 * The camera here always faces north (+z), pitched down by an angle: the
 * landscape scrolls under it and never turns. That keeps the far-to-near
 * order of the land's tiles simple (row by row, from the far row).
 *
 * Axes: x east (right on the screen), y up, z north (into the screen).
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "core/math.h"

/* A 3D point or direction (the engine's maths is 2D; this is the game's own). */
typedef struct Vec3 {
    float x, y, z;
} Vec3;

static inline Vec3 vec3(float x, float y, float z)
{
    return (Vec3){ x, y, z };
}

static inline Vec3 vec3_lerp(Vec3 a, Vec3 b, float t)
{
    return (Vec3){ lerpf(a.x, b.x, t), lerpf(a.y, b.y, t), lerpf(a.z, b.z, t) };
}

typedef struct View3 {
    Vec3  eye;          /* where the camera is */
    float sin_pitch;    /* the pitch (radians down from level), kept as its sine and cosine */
    float cos_pitch;
    float focal;        /* screen units from the eye to the picture: from the field of view */
    float near;         /* points nearer than this (along the view) are not drawn */
    Vec2  centre;       /* where the view's middle is on the screen */
} View3;

/* A camera at 'eye', looking north and 'pitch' radians down, seeing
 * 'fov' radians across a screen 'width' units wide centred on 'centre'. */
void view3_init(View3 *v, Vec3 eye, float pitch, float fov, float width, Vec2 centre, float near);

/* Where 'p' lands on the screen, and how far it is along the view
 * ('depth', for fog). False if it is nearer than the near plane (behind
 * the camera, or too close): then 'screen' is not set. */
bool view3_project(const View3 *v, Vec3 p, Vec2 *screen, float *depth);
