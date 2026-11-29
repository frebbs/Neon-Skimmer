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
its shadow. Fixed: the lance beam's 16 pieces go into the scene's painter, each at its middle's depth (half a tile
nearer, as for things on a tile), so land between the camera and a piece covers it. Checked in CRAGS with every
weapon.

## TD-007: the demo bot clears the first worlds, not CRAGS and FROST
It slides out of the bolts' line, fires seekers at hunters when it has no lance ammo, and picks goals by worth over
distance, keeping the one it is turned to. Improved (2026-11-28): it refuels late, from the time the way to the nearest
pad takes plus 20 % of a tank; it stops at a pad within 1800 units below 40 %, and leaves at 95 %. It values the
blight's spreading edge, does not shoot twice at what a shot in the air will clean, and keeps the mortar for thick
patches. Four minutes from sector 2 on 24 seeds (lands of 128 x 128): 41 sectors cleared (was 10), 1 craft lost.
Still open: it clears nothing in CRAGS and FROST, where the blight reaches 40 % on most seeds, and it loses a few
craft landing at low fuel in the DUNES (5 on 24 seeds).
On the 256 x 256 lands (2026-11-28) the bot cleared VERDANT's first sector in 2 of 4 seeds within 15 minutes (355 s,
612 s), against 3 of 4 at 128 (98-157 s): it finds seeders slowly and neglects small far patches while big ones grow.
Better: weigh far small patches by how fast they will grow, and use the map's view of seeders.
Together with the other features (2026-11-29): the bot shoots growths and turrets at their foot (its own kind of goal,
fired at without waiting for fresh blight under the aim), dodges flak shells and a guardian's body, and fights a
guardian as a hunter. All but on the ground (60 units) a dodge leans no more than a landing may: it had touched down
while slipping a bolt on the low way in to a pad. Its sector test flies up to eight minutes from sector 1 and stops
at a guardian (three seeds: 5 sectors cleared, no craft lost). Seen there: dodging the BROODHIVE's bolts on the way
to a pad, it can run its tank dry.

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
mode each world has its own land pictures, but the trees, the pad and the blight are VERDANT's in every world. The
music and sounds are each world's own since 2026-11-28 (a loop for each world, the game's own effects).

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

## TD-013: ground structures are not lock candidates
Growths and turrets are fixed, and the aim box gives their solution, but seekers cannot be sent at a turret. Now that
the lock covers every weapon, they could be added as candidates, with targets numbered beyond the enemies.

## TD-014: hunters hit sites only by chance
A site is struck only by bolts fired at the craft. A hunter that attacks sites when the craft is far off would make
defending them matter more. Every number of the things on the ground is a first guess from 5-minute bot runs (a site
was lost in about half the games; growths launched 5 to 10 seeders in 5 minutes), and they have no stats or
achievements yet.

## TD-015: the music was picked by measurement
Each loop was chosen from two ACE-Step seeds by level, quiet stretches and the loop's seam, not by ear; the calm layer
is a low-pass at 380 Hz, so calm-to-full is a change of brightness more than loudness. Better: more seeds and a pick
by ear, and true stems if a separation model is added. The effects for the ground, the guardians and the campaign
(2026-11-29) were designed by numbers in the same way.

## TD-016: the lead ring is not clamped to the screen
For a far target the mortar's solution can lie above the top edge, so the ring is not seen (the bigger turn on AUTO
makes up for it). Better: a marker at the screen's edge.

## TD-017: the guardians' framing and tuning
The chase camera often shows a guardian near the top of the screen, where it overlaps the HUD strip. Its test takes a
shortcut: it cleans the land so the guardian comes in at once, and runs with infinite lives. `guardian_damage` per
weapon and `guardian_hp` were tuned only against the bot.

## TD-018: the campaign's progress is kept as hidden stats
A won mission's event value packs score x 16 + the mission's number, so there can be at most 16 missions (a static
assert checks), and a new mission needs a line in `stats.def` too. Missions are identified by their place in
`missions.def`, so new ones go at the end. The missions were made on the lands of 128 x 128 tiles; on 256 x 256 the
far pad is the farthest outpost within `campaign_target_reach`, and two missions have new seeds, but none of the ten
has been re-tuned for the bigger land (most of all LONG HAUL on half a tank and the 3:00 and 5:00 limits).
