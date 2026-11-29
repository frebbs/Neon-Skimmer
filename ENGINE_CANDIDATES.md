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

- **Engine 0.12, 0.13, 0.14** (2026-11-28): craft opened by achievements (`GAME_SHIP_ACHIEVEMENT`, used for the Hauler);
  3D shapes drawn in any orientation (`mesh3_draw_oriented`, used for the craft); the mouse wheel as bindings,
  `physics/aim3d.h` (the target lock and the falling shot's firing solution, from `game/lock.c`) and
  `systems/rack.h` (the weapon rack, from `game/arsenal.c`).

- **Engine 0.17, 0.18, 0.19** (2026-11-28; on the engine's `feature/integration` branch with this game's): a campaign
  mode (`MODE_CAMPAIGN`, offered by `game/modes.def`), records kept in the stats file but not shown, and the
  `GAME_READ_STATS` hook, for the ten missions; a mark on a high-score entry (`GAME_SCORE_MARK`,
  `GAME_SCORE_MARK_WORD`), for runs flown on ASSISTED or STEADY; a spreading grid of up to 256 x 256 cells
  (`physics/spread.h`), for the bigger lands.

- **Engine 0.21, 0.23, 0.24, 0.25** (2026-11-29): pieces several games repeated, now the engine's, and the game's copies
  gone: `systems/run.h` (points with the difficulty's multiplier, the game speed, the cheats) and `input_autofire`;
  the land's value noise and hash (`core/noise.h`, `core/hash.h`'s `hash_lattice01`, written here first), the
  wrapping world (`physics/wrap.h`), the menu lights (`render/backdrop_lights.h`, written here and in Neon
  Thicket first), `neon_ring`, `hud_size` and `hud_bar` (the fuel gauge and the health bars on the ground),
  `color_lerp`; and the seekers' turn (`vec3_steer_set_speed`). Each is the game's own arithmetic, so the game
  plays exactly as before. Kept: `segment_distance` in `game/enemies.c` (`physics/collide3d.h`'s
  `segment3_point_distance` differs in the last bit). Engine 0.25 took the 3D world pieces written here: the wrapping
  height map (`physics/heightmap.h`, from `game/land.c`), props scattered over it and hit as upright cylinders
  (`physics/scatter.h`, from `game/trees.c`), drawing it through a view (`render3d/landdraw.h`, with the shadow
  and the aim marker on the ground, from `game/land_draw.c` and `game/world_draw.c`), the fog
  (`render3d/fog3d.h`), the map in a HUD corner (`ui/minimap.h`, `ui/blip.h`, from `game/minimap.c`) and the
  lock's brackets and lead ring (`ui/reticle.h`). The game keeps the looks: the tiles' colours and pictures, the
  trees' kinds, the map's marks.

## Next candidates (game code now, generic in idea)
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
| A renderer that only collects vertices, for headless drawing tests | testing `mesh3_draw` | done: engine 0.13 (`renderer_begin_collect`) |
| 3D projection and depth-sorted drawing | the whole game | done: engine 0.8, `render3d/` |
| A campaign: missions, story between them, progress across sessions | the campaign | done: engine 0.17 (`MODE_CAMPAIGN`, records, `GAME_READ_STATS`); the missions and their briefing are the game's |
| A score table that tells apart runs played with help | the piloting options | done: engine 0.18 (`GAME_SCORE_MARK`) |
| A spreading grid larger than 128 x 128 | the lands of 256 x 256 | done: engine 0.19 |
| `make_calm.py` crashes writing Vorbis on loops over about 42 s | the music's calm layers | `tools/make_calm_ffmpeg.py` does the same filtering and encodes through ffmpeg, as `make_loop.py` does |
| `tests/test_achievements.c` requires `EVT_PLAYER_HIT` and `EVT_WAVE_STARTED` to keep the engine's sounds when a game hooks event sounds | the game's own crash sound | the engine's explosion stays and the game's rumble plays under it (`EVT_CRAFT_LOST`) |
| A newly added `game/sfx.def` or `game/music.def` does not rebuild the engine library | adding the game's sounds | a clean build after adding one |
| The engine's crash explosion (`player_explode`) clips at full scale | levelling the mix | the game's sounds sit under it |
| No looping effect | the engine hum | repeated one-shots (`cue_hum_period`) |
| The mouse wheel: a bindable input (notches up and down, per tick) | choosing weapons | done: engine 0.14 |
| A Mesh3 drawn with a full orientation | the leaning craft | done: engine 0.13 (`mesh3_draw_oriented`) |
| A lifetime count to open a craft | the Hauler | done: engine 0.12 (`GAME_SHIP_ACHIEVEMENT`) |
