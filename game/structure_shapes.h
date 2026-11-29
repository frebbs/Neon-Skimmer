/* =============================================================================
 * game/structure_shapes.h: what the things on the ground look like
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "game/structures.h"
#include "render3d/mesh3d.h"

/* The kind's 3D vector shape: it stands on its origin and is 1 unit tall
 * (scaled by its height: tune.growth_height, site_height, flak_height). */
const Mesh3 *structure_mesh(StructureKind kind);

/* The kind's colours, by mesh slot: 0 its lines, 1 its outline, 2 its fill.
 * 'ruined': a lost site's dead greys. */
const Color *structure_palette(StructureKind kind, bool ruined);

/* The kind's colour on the map and in the HUD. */
Color structure_map_color(StructureKind kind);

/* A flak shell's colour. */
Color structure_shell_color(void);
