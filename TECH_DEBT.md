# Technical debt

Shortcuts taken knowingly, with the reason and what paying each one back needs.

## TD-001: (paid) the mouse steered by the pointer's place
Replaced by mouse-look on engine 0.9's relative mouse input (2026-11-28).

## TD-002: thrust is on or off (full, gentle, none)
The engine gives the gamepad's triggers as buttons, so thrust has three steps instead of an analog throttle. The fix is
analog triggers and both stick axes in the engine.

## TD-003: the piloting option cannot be chosen yet
`GameSetup.piloting` exists and the rules honour it (and the tests fly both options), but the engine's settings
screens cannot show a game's own setting, so every game is flown on Classic. The fix is game-defined settings in the
engine.

## TD-004: the World's particles are 2D
The engine's particle pool simulates in screen space, so it is no use for effects in a projected world. The crash
burst is drawn from the crash time instead (`draw_wreck` in `game/world_draw.c`). Exhaust, explosions and the
blight's effects will need particles in 3D (projected when drawn), in the game first and later in the engine.

## TD-005: craft, achievements and words left over from the starter
`game/ship.c` still describes the starter's three ships, and the Heavy ship is unlocked by a combo event that this game no
longer emits. The three craft will be redone as heavier, balanced and lighter handling (DESIGN.md). Some achievements
(waves cleared, score) cannot be earned until waves and scoring exist.

## TD-006: the scene is sorted by each thing's middle
The painter's list sorts tiles, trees and the craft by the depth of one point each, with a small bias for things that
stand on a tile. Large or long things can sort wrongly against their neighbours. This is the period's trade-off and
is invisible at the present sizes. The fix, if it shows, is to split large things or sort by their nearest point.

## TD-007: the demo bot is a modest shot
The attract-mode bot flies with the height hold, hunts the nearest blight, fires when the aim marker is on it, and
refuels at the nearest pad (no crash in a 4-minute probe; it clears wave 1). It only fires at blight ahead of the camera
and ignores blighted trees, so later waves outgrow it. Better: turn towards the target first, and burn trees.

## TD-008: first-pass generated art
The atlas (`assets/sprites/atlas.png`, `tools/build_atlas.py`) is a first pass: the textures are made tileable by
mirroring, so their repeat shows as a kaleidoscope pattern (most on the rock); each tile takes one texture by its height,
so the bands meet at hard edges; the craft is still its vector shape (a flat picture cannot show it leaning). Better:
textures generated or edited to tile without mirroring, blending between bands (an engine feature), and textured faces
for the craft's mesh.
