/* =============================================================================
 * game/guardian_shapes.h: what the five guardians look like
 * ============================================================================= */
#pragma once

#include "game/realms.h"
#include "render3d/mesh3d.h"

/* The world's guardian as a 3D vector shape (size about 1 round its middle,
 * facing +z; scaled by tune.guardian_size). */
const Mesh3 *guardian_mesh(RealmId realm);

/* One segment of the TIDE SERPENT's body (an eight-faced bead with a fin). */
const Mesh3 *guardian_segment_mesh(void);

/* Its colours, by mesh slot: 0 its lines, 1 its outline, 2 its fill, 3 its
 * second outline (cells, horns, crests). Four colours. */
const Color *guardian_palette(RealmId realm);
