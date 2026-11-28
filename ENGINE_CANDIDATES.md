# Engine candidates

Neon Skimmer is a test of the Neon Kit engine: it finds what the engine is missing. What the game builds that another
game could use is meant to move into Neon Kit. This file lists that code, and the gaps found in the engine. Moving
anything still follows the engine's own rules: a branch in `../neon-kit`, tests, docs, a CHANGELOG entry, and the
example games still passing.

## Ready to move: `game/render3d/`
These are written to engine standards: no game includes, state owned by the caller with fixed sizes (no malloc),
learner-level comments and their own tests (`tests/test_neon_skimmer.c`: `test_projection`, `test_painter`,
`test_mesh`). Moving them means changing the include prefix `game/render3d/` to the engine's (`render3d/` or
`render/`) and moving the tests to the engine's test programs.

| File | What it gives a game |
|---|---|
| `math3d.h` | `Vec3` and its helpers (add, sub, scale, dot, cross, length, normalise, lerp), and `angle_delta` (the short way between two angles). |
| `view3d.h/.c` | A perspective camera with a yaw and a pitch and no roll: project a point to the screen, find its depth, describe it from the camera, and a cheap "can this ball show" test for culling. |
| `painter3d.h/.c` | Drawing far to near without a depth buffer: a fixed list of (depth, kind, index) items, sorted stably, that the game draws in order. |
| `mesh3d.h/.c` | 3D vector shapes as data (points, lines, triangle faces with chosen outlined edges, palette slots), drawn turned, scaled and lit through a view. The 3D cousin of `render/shape.h`. |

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
| A renderer that only collects vertices, for headless drawing tests | testing `mesh3_draw` | the test fills a `Renderer` by hand (`collecting_renderer`), which depends on the struct's insides |
| 3D projection and depth-sorted drawing | the whole game | `game/render3d/` (above) |
| A campaign: missions, story between them, progress across sessions | DESIGN.md, later | not started |
