# Technical debt

Shortcuts taken knowingly, with the reason and what paying each one back needs.

## TD-001: (paid) the mouse steered by the pointer's place
Replaced by mouse-look on engine 0.9's relative mouse input (2026-11-28).

## TD-002: (paid) thrust was on or off
Engine 0.11's `input_amount`: the left trigger gives thrust as far as it is pulled (2026-11-28).

## TD-003: (paid) the piloting option could not be chosen
Engine 0.11's game settings: PILOTING, MOUSE SPEED and INVERT AIM on the settings screen (2026-11-28).

## TD-004: (paid) the World's particles were 2D
Engine 0.11's `render3d/particle3d.h`: exhaust, explosions and spores in the world (2026-11-28). The wreck's sparks
(`draw_wreck`) are still drawn from the crash time beside the new explosion.

## TD-005: craft, achievements and words left over from the starter
`game/ship.c` still describes the starter's three ships, and the Heavy ship is unlocked by a combo event that this game no
longer emits. The three craft will be redone as heavier, balanced and lighter handling (DESIGN.md). The achievements now
speak of sectors and worlds; their filters still count sectors as the engine's "waves" (min_wave), so the world ones
(GREEN AGAIN, WORLD TOUR, FULL CIRCLE) assume three sectors a world.

## TD-006: the scene is sorted by each thing's middle
The painter's list sorts tiles, trees and the craft by the depth of one point each, with a small bias for things that
stand on a tile. Large or long things can sort wrongly against their neighbours. This is the period's trade-off and
is invisible at the present sizes. The fix, if it shows, is to split large things or sort by their nearest point.

## TD-007: the demo bot is a modest pilot
The attract-mode bot flies with the height hold, takes on a hunter in an attack run (with TARGET LOCK on AUTO), then
the nearest seeder, then the nearest blight or blighted tree, and refuels at the nearest pad. A 4-minute probe from
sector 2 clears one or two sectors and loses a craft or two to hunters' bolts. Better: dodge bolts by watching them,
plan a route over several targets.

## TD-008: first-pass generated art
The atlas (`assets/sprites/atlas.png`, `tools/build_atlas.py`) is a first pass: the textures are made tileable by
mirroring, so their repeat shows as a kaleidoscope pattern (most on the rock); each tile takes one texture by its height,
so the bands meet at hard edges; the craft is still its vector shape (a flat picture cannot show it leaning). Better:
textures generated or edited to tile without mirroring, blending between bands (an engine feature), and textured faces
for the craft's mesh.

## TD-009: a world's look is colours only
The five worlds differ by land, colours, trees, wind and blight, but share the tree shapes, the sky and the music. Each
could have its own props (cacti, palms, ice spires), sky and sounds. The atlas pictures (sprite mode) are VERDANT's in
every world: the worlds were made for the vector look.

## TD-010: the game's test file is near its size limit
`tests/test_neon_skimmer.c` is about 1170 lines (the limit is 1200). The next tests go in a second file (enemies and
the lock first).
