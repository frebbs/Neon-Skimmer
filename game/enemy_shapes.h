/* =============================================================================
 * game/enemy_shapes.h: what the enemies and their bolts look like
 * ============================================================================= */
#pragma once

#include "game/enemies.h"
#include "render3d/mesh3d.h"

/* The kind's 3D vector shape (its size is 1; scaled by tune.*_size). */
const Mesh3 *enemy_mesh(EnemyKind kind);

/* The kind's colours, by mesh slot: 0 its lines, 1 its outline, 2 its fill. */
const Color *enemy_palette(EnemyKind kind);

/* A bolt's colour. */
Color enemy_bolt_color(void);

/* The kind's colour on the map. */
Color enemy_map_color(EnemyKind kind);
