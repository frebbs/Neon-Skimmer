# Technical debt

Shortcuts taken knowingly, with the reason and what paying each one back needs.

## TD-001: (paid) the mouse steered by the pointer's place
Replaced by mouse-look on engine 0.9's relative mouse input (2026-11-28).

## TD-002: (paid) thrust was on or off
Engine 0.11's `input_amount`: the left trigger gives thrust as far as it is pulled (2026-11-28).

## TD-003: (paid) the piloting option could not be chosen
Engine 0.11's game settings: PILOTING, MOUSE SPEED and INVERT AIM on the settings screen (2026-11-28).

## TD-004: (paid) the World's particles were 2D
Engine 0.11's `render3d/particle3d.h`: exhaust, explosions and spores in the world (2026-11-28). The old line sparks of
the wreck are gone: a crash is the 3D explosion, with embers and smoke that lingers until the next craft (2026-11-28).

## TD-005: (paid) the three craft shared one shape
Each craft has its own shape, handling and loadout: the SKIMMER, the KESTREL and the HAULER (`game/craft_shape.c`,
`game/ship.c`, 2026-11-28); the Hauler opens with the achievement HUNTER ACE.

## TD-006: the scene is sorted by each thing's middle
The painter's list sorts tiles, trees and the craft by the depth of one point each, with a small bias for things that
stand on a tile. Large or long things can sort wrongly against their neighbours. This is the period's trade-off and
is invisible at the present sizes. The fix, if it shows, is to split large things or sort by their nearest point.
Checked 2026-11-28 in CRAGS (steep slopes): the craft against slopes, trees on ridges, crates, bolts and the lance show
no wrong order. One error was fixed: near the ground the craft's shadow was drawn over it; the craft now sorts after
its shadow. The lance beam is drawn over the scene; a beam aimed steeper than the camera's view could in theory show
through a hump it never crosses (not seen); the fix would be its pieces in the painter.

## TD-007: the demo bot keeps up with sector 2 but not the spread
It slides out of the bolts' line (a 4-minute probe from sector 2 on three seeds lost no craft), fires seekers at
hunters when it has no lance ammo, and picks goals by worth over distance, keeping the one it is turned to. It still
clears only one sector or none in 4 minutes: the blight outgrows its cleaning, and refuelling takes about a fifth of
its time. Better: cut the refuelling time, aim at the spreading edge of the blight.

## TD-008: the generated art, second pass
The atlas's land textures are seamless (made by `tools/build_atlas.py` without mirroring, by cutting along the path
where the two sides differ least), and each world has its own four land pictures (2026-11-28). Left: each tile still
takes one texture by its height, so the bands meet at hard edges (blending between bands is an engine feature); a few
textures show their repeat (VERDANT's highland, DUNES' sandstone, REEF's sea, the blight); the world textures are 512 px
for 4 x 4 tiles (softer at 4K); the craft is still its vector shape. Better: textured faces for the craft's mesh, band
blending in the engine.

## TD-009: a world's look is partly its own
In the vector look each world has its own props (VERDANT spires and orbs, DUNES cacti and dry spires, REEF palms,
CRAGS rock needles, FROST ice crystals) and a sky tint (RealmLook.sky). Still shared: the music and sounds; in sprite
mode each world has its own land pictures, but the trees, the pad and the blight are VERDANT's in every world.

## TD-010: (paid) the game's test file was near its size limit
Split into `tests/test_neon_skimmer.c`, `test_land.c`, `test_flight.c`, `test_controls.c`, `test_blight.c`,
`test_enemies.c`, `test_props.c`, `test_demo_bot.c` and `test_arsenal.c`, with shared helpers in
`tests/skimmer_test.h` (2026-11-28).

## TD-011: (paid) the mouse wheel went round the engine
Engine 0.14's wheel bindings (`INPUT_MOUSE_WHEEL_UP / DOWN`) replaced the game's SDL event watch (2026-11-28).

## TD-012: the shapes' sizes and the rack are not yet tuned by eye
The craft's size, the crates', the rack's slots and the weapons' numbers are first guesses, checked by screenshots
and a 4-minute bot probe (it lives, collects crates and upgrades, and uses the scatter, lance and mortar; it seldom
uses seekers).
