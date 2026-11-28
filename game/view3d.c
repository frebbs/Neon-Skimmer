/* =============================================================================
 * game/view3d.c: the perspective projection (see view3d.h)
 *
 * A point is first described from the camera: how far it is to the right,
 * up and ahead along the view (the camera's own axes, turned down by the
 * pitch). Then dividing by "ahead" gives perspective: twice as far away
 * is half as far from the middle of the screen.
 * ============================================================================= */

#include "game/view3d.h"

#include <SDL3/SDL.h>

void view3_init(View3 *v, Vec3 eye, float pitch, float fov, float width, Vec2 centre, float near)
{
    v->eye = eye;
    v->sin_pitch = SDL_sinf(pitch);
    v->cos_pitch = SDL_cosf(pitch);
    /* Half the width is seen at half the field of view's angle. */
    v->focal = (width * 0.5f) / SDL_tanf(fov * 0.5f);
    v->centre = centre;
    v->near = near;
}

bool view3_project(const View3 *v, Vec3 p, Vec2 *screen, float *depth)
{
    const float dx = p.x - v->eye.x, dy = p.y - v->eye.y, dz = p.z - v->eye.z;
    /* The camera's axes: right = (1, 0, 0); ahead = (0, -sin, cos), tipped
     * down by the pitch; up = (0, cos, sin), at right angles to both. */
    const float ahead = dz * v->cos_pitch - dy * v->sin_pitch;
    if (ahead < v->near) return false;
    const float up = dy * v->cos_pitch + dz * v->sin_pitch;
    const float k = v->focal / ahead;
    /* The screen's y grows DOWNWARDS, so "up" is subtracted. */
    screen->x = v->centre.x + dx * k;
    screen->y = v->centre.y - up * k;
    if (depth != NULL) *depth = ahead;
    return true;
}
