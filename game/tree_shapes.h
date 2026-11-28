/* =============================================================================
 * game/tree_shapes.h: the trees' 3D shapes and colours (game/tree_shapes.c)
 * ============================================================================= */
#pragma once

#include "render3d/mesh3d.h"
#include "game/trees.h"

/* The shape of a kind of tree: its full height is 1 (scale it by the tree's height). */
const Mesh3 *tree_mesh(TreeKind kind);

/* Its colours, by the slots of tree_shapes.c: healthy, or blighted. */
const Color *tree_palette(TreeKind kind, bool blighted);
