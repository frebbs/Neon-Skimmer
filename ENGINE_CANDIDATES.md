# Engine candidates

Neon Skimmer is a test of the Neon Kit engine: it finds what the engine is missing. What the game builds that another
game could use is meant to move into Neon Kit. This file lists that code, and the gaps found in the engine. Moving
anything still follows the engine's own rules: a branch in `../neon-kit`, tests, docs, a CHANGELOG entry, and the
example games still passing.

## Moved to the engine
- **Engine 0.8: `render3d/`** (2026-11-28): `math3d.h` (Vec3), `view3d` (a perspective camera with yaw and pitch, projection,
  depth, culling), `painter3d` (far-to-near drawing), `mesh3d` (3D vector shapes as data). Written here first, then moved,
  with their tests (the engine's `<game>.render3d`). This game includes them from the engine and needs engine 0.8.

- **Engine 0.9: pictures in 3D** (2026-11-28): `renderer_textured_triangle`, the atlas mode (`renderer_set_atlas`)
  and `render3d/billboard.h`, written in the engine directly (they change the renderer) for this game's generated art.

- **Engine 0.10: a game's own actions** (2026-11-28): `game/actions.def`, bindable mouse buttons, the controls screen
  built from the list.

- **Engine 0.11** (2026-11-28): `physics/spread.h` (moved from here, with its test), a game's own settings
  (`game/settings.def`, `GAME_APPLY_SETTINGS`), analog triggers (`input_amount`), `render3d/particle3d.h`.

## Next candidates (game code now, generic in idea)
- **A weapon rack** (`game/arsenal.c`): weapons with ammo, levels, a cooldown each, choosing the next ready one, an
  empty weapon giving way to the default. Generic in shape; its five weapons are the game's.
- **Target lock and a ballistic firing solution** (`game/lock.c`): the target nearest an aim line within a cone and a
  range, a lock that builds over time, and the direction to fire a falling projectile that carries the shooter's
  velocity so that it meets a moving target. Any game with lobbed or falling shots could use it; it needs only its
  numbers (speed, gravity, life) passed in rather than read from the game's tuning.
- **A height map that wraps** (`game/land.c`): value noise in octaves, sea level, flattening an area. The engine has
  `physics/landgen` for side-view land; this is its 3D counterpart. It would need its colours and tuning names separated
  from the game first.
- **Drawing a height map through a view** (`game/land_draw.c`): queueing the visible tiles with culling and drawing one
  tile. The tile's look (colours by height, sea, pad) would become a callback or a style struct.
- **A small map of a grid in a HUD corner** (`game/minimap.c`): blocks of cells drawn by a rule, markers, a frame. Every
  game with a world bigger than the screen wants one.
- **Props scattered on a height map** (`game/trees.c`): placement by forest noise, avoiding sea, steep ground and
  marked areas; upright-cylinder hits that respect the wrapping world.
- **A thrust-craft flight model** (`game/flight.c`): attitude, thrust, gravity, drag, fuel and touch-down judging.
  Less general than the rest; it stays in the game unless a second game wants it.

## Gaps found in the engine
| Gap | Found by | Workaround in the game |
|---|---|---|
| Relative mouse input (captured pointer, movement per tick) | mouse-look | done: engine 0.9 (`Input.mouse_dx/dy`, `GAME_MOUSE_LOOK`) |
| The right stick | looking with a pad | done: engine 0.9, then axes in 0.10 (`GAME_AXIS`) |
| A game's own actions, words and default bindings; bindable mouse buttons | the controls screen said JUMP, DASH, USE SPECIAL for climb, descend, hold | done: engine 0.10 (`game/actions.def`) |
| The controls screen could not be left (BACK, Esc) | changing the controls | fixed: engine 0.10 |
| Analog triggers | analog thrust | done: engine 0.11 (`input_amount`) |
| A sensitivity and invert setting for mouse-look | mouse-look | done as the game's own settings (engine 0.11) |
| Settings defined by a game, shown on the engine's screens and saved | the piloting option | done: engine 0.11 (`game/settings.def`) |
| Perspective-correct texturing, and blending between textures | textured land: hard edges where one texture meets the next | affine mapping on small tiles; each tile picks one texture |
| Particles in 3D (simulated in the world, projected when drawn) | exhaust, wreck | done: engine 0.11 (`render3d/particle3d.h`) |
| A stage's own name and number in the engine's words (a world and its sector) | the worlds | the engine counts "waves" (`GAME_WORD_WAVE` "SECTOR"); the world is drawn by the game |
| A renderer that only collects vertices, for headless drawing tests | testing `mesh3_draw` | the engine's `tests/test_render3d.c` fills a `Renderer` by hand, which depends on the struct's insides |
| 3D projection and depth-sorted drawing | the whole game | done: engine 0.8, `render3d/` |
| A campaign: missions, story between them, progress across sessions | DESIGN.md, later | not started |
| The mouse wheel: a bindable input (notches up and down, per tick) | choosing weapons | an SDL event watch turns notches into F13 / F14 presses (`game/wheel.c`, TD-011) |
| A Mesh3 drawn with a full orientation (its own right, up and forward axes), not only a yaw | the leaning craft | the craft's points are turned into the world each frame and drawn unturned (`game/craft_shape.c`) |
