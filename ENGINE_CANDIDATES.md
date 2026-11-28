# Engine candidates

Neon Skimmer is a test of the Neon Kit engine: it finds what the engine is missing. What the game builds that another
game could use is meant to move into Neon Kit. This file lists that code, and the gaps found in the engine. Moving
anything still follows the engine's own rules: a branch in `../neon-kit`, tests, docs, a CHANGELOG entry, and the
example games still passing.

## Moved to the engine
- **Engine 0.8: `render3d/`** (2026-11-28): `math3d.h` (Vec3), `view3d` (a perspective camera with yaw and pitch, projection,
  depth, culling), `painter3d` (far-to-near drawing), `mesh3d` (3D vector shapes as data). Written here first, then moved,
  with their tests (the engine's `<game>.render3d`). This game includes them from the engine and needs engine 0.8.

## Next candidates (game code now, generic in idea)
- **A height map that wraps** (`game/land.c`): value noise in octaves, sea level, flattening an area. The engine has
  `physics/landgen` for side-view land; this is its 3D counterpart. It would need its colours and tuning names separated
  from the game first.
- **Drawing a height map through a view** (`game/land_draw.c`): queueing the visible tiles with culling and drawing one
  tile. The tile's look (colours by height, sea, pad) would become a callback or a style struct.
- **Props scattered on a height map** (`game/trees.c`): placement by forest noise, avoiding sea, steep ground and
  marked areas; upright-cylinder hits that respect the wrapping world.
- **A thrust-craft flight model** (`game/flight.c`): attitude, thrust, gravity, drag, fuel and touch-down judging.
  Less general than the rest; it stays in the game unless a second game wants it.

## Gaps found in the engine
| Gap | Found by | Workaround in the game |
|---|---|---|
| Relative mouse input (captured pointer, movement per tick) | mouse-flown craft | the pointer's distance from the middle of the screen (TECH_DEBT TD-001) |
| Analog gamepad input: both sticks' axes, analog triggers | analog thrust, stick lean | full / gentle / off thrust (TD-002) |
| Settings defined by a game, shown on the engine's screens and saved | the piloting option | `GameSetup.piloting` stays 0 (TD-003) |
| Particles in 3D (simulated in the world, projected when drawn) | exhaust, wreck | sparks drawn from the crash time (TD-004) |
| A renderer that only collects vertices, for headless drawing tests | testing `mesh3_draw` | the engine's `tests/test_render3d.c` fills a `Renderer` by hand, which depends on the struct's insides |
| 3D projection and depth-sorted drawing | the whole game | done: engine 0.8, `render3d/` |
| A campaign: missions, story between them, progress across sessions | DESIGN.md, later | not started |
