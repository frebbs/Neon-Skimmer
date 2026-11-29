<h1 align="center">N E O N &nbsp; S K I M M E R</h1>

<p align="center"><b>Skim low. Stop the blight.</b><br>
A 3D thrust-craft shooter in neon vectors, and the proving ground of the <a href="https://github.com/frebbs/Neon-Kit">Neon Kit</a> engine.</p>

<p align="center">
  <img src="https://raw.githubusercontent.com/frebbs/Neon-Skimmer/media/gameplay.webp" alt="The craft shoots the crimson blight off a valley in VERDANT" width="760">
</p>

<p align="center"><sub>C17 &middot; SDL3 &middot; SDL_GPU on Vulkan &middot; a deterministic World &middot; Linux</sub></p>

---

A heavy craft hangs on one engine over a landscape that wraps at its edges. Something crimson is spreading across
the ground, tile by tile, into the trees, and the blight's own craft are planting more of it. Lean, thrust, aim,
land on the amber pads to refuel, and clean the land before it is lost. Five worlds, each ending with a guardian; three
craft, five weapons, a sky and a ground that fight back; a campaign of ten missions; all drawn in glowing vector lines,
under dark ambient music of its own.

## ▸ The first game on Neon Kit, and its test

Neon Kit is a small engine for arcade games written in code: it owns the window, the renderer, sound, menus,
settings, save files, controls and the test runner, and a game supplies its rules, its drawing and a few lists.
Before Neon Skimmer, every game on it was flat: a fixed shooter, a side view, top-down rooms.

**Neon Skimmer is the first game written on Neon Kit from the start, and it was chosen to be hard for it:** a 3D game in
perspective on an engine with no depth buffer. The rule it is built by: whenever the game needs something another
game could use, that goes into the engine, not into the game. It is first written in the game as a candidate (its own
folder, engine-style, with tests), then moved. What the game has given the engine so far:

| The game needed | Neon Kit gained | Version |
|---|---|---|
| a landscape in perspective, drawn far to near | `render3d/`: a 3D camera, depth-sorted drawing, 3D vector shapes | 0.8 |
| generated pictures on the land and the trees; aiming with the mouse | textured triangles, an atlas mode, billboards, mouse-look | 0.9 |
| its own controls in its own words | game-defined actions and axes, bindable mouse buttons, a controls screen built from the list (and the fix for a screen nobody could leave) | 0.10 |
| a piloting option and mouse settings; thrust on a trigger; exhaust and explosions; a spreading blight | game-defined settings, analog triggers, 3D particles, a spreading grid | 0.11 |
| twelve actions on one controls screen | menus that fit any number of rows | 0.11.1 |
| choosing weapons with the mouse wheel; a target lock for falling shots; a weapon rack | the wheel as bindings, `physics/aim3d.h`, `systems/rack.h` | 0.14 |
| a campaign of missions with its own score tables and saved progress | a fourth mode, records, the `GAME_READ_STATS` hook | 0.17 |
| one score table for every piloting option, with helped runs marked | a mark on a high-score entry | 0.18 |
| lands of 256 x 256 tiles | a spreading grid of up to 256 x 256 | 0.19 |

It also uses what other work on the engine brought: craft opened by an achievement (the Hauler), 3D shapes turned
any way round (the craft lean and bank), a test renderer. **Next in line** for the engine: the wrapping landscape and
its drawing, the small map, props scattered over a height map. [ENGINE_CANDIDATES.md](ENGINE_CANDIDATES.md) keeps the
list, and the gaps still found.

## ▸ Five worlds

Every sector is a new land of 256 x 256 tiles that wraps, made from the seed; every three sectors, a new world with its
own ground, sea, colours, trees, wind, blight and music. Each world ends with a guardian: bring it down to finish the
world. After FROST the first world comes round again, harder.

<p align="center">
  <img src="https://raw.githubusercontent.com/frebbs/Neon-Skimmer/media/worlds.webp" alt="VERDANT, DUNES, REEF, CRAGS and FROST in turn" width="720">
</p>

| | | |
|---|---|---|
| ![VERDANT](docs/media/world-1.jpg) | ![DUNES](docs/media/world-4.jpg) | ![REEF](docs/media/world-7.jpg) |
| **VERDANT** green valleys by a quiet sea | **DUNES** no sea, no shelter, and a wind that pushes | **REEF** islands in a glowing sea |
| ![CRAGS](docs/media/world-10.jpg) | ![FROST](docs/media/world-13.jpg) | ![The landing pad](docs/media/craft.jpg) |
| **CRAGS** high peaks, narrow valleys, a crosswind | **FROST** ice fields, slow blight everywhere | **The craft**, engine pods lit by the thrust |

## ▸ Three craft

Each of the game's own design, with its own handling and starting loadout, turning on the launch screen:

| | | |
|---|---|---|
| ![The Skimmer](docs/media/craft-0.jpg) | ![The Kestrel](docs/media/craft-1.jpg) | ![The Hauler](docs/media/craft-2.jpg) |
| **SKIMMER** the delta wing: balanced, a bit of everything | **KESTREL** a light needle with forward-swept wings: quick, a small tank, lance-heavy (reach the DUNES) | **HAULER** a broad four-engined lifter: sluggish, a big tank, mortar-heavy (bring down 8 hunters) |

## ▸ The arsenal

<p align="center">
  <img src="https://raw.githubusercontent.com/frebbs/Neon-Skimmer/media/arsenal.webp" alt="Mortar shells burst over a blighted valley; a crate is collected" width="720">
</p>

Five weapons on a rack, chosen with the number keys, the mouse wheel, Tab, or RB on a pad.

| | | Level up |
|---|---|---|
| **PULSE** | the standard shot, and it never runs out | faster, then twin |
| **SCATTER** | a spray of pellets: a patch of blight at a time | more pellets |
| **LANCE** | a straight beam that strikes at once: the answer to a hunter | a wider strike |
| **MORTAR** | a shell whose burst cleans a wide circle and catches anything near it | a bigger burst |
| **SEEKER** | missiles that chase the locked target | a bigger salvo |

Ammo and upgrades come in crates: downed seeders often drop ammo, downed hunters drop upgrades, and every outpost
holds a supply crate each sector. Fly over one to draw it in.

| | |
|---|---|
| ![The weapon rack](docs/media/rack.jpg) | ![A mortar's burst](docs/media/mortar.jpg) |
| **The rack:** each weapon's sign, key, rounds and level | **A mortar's burst** over the blight |

## ▸ The enemy, and the lock

**Seeders** drift low over the land planting new blight, and every one must fall before a sector can end. **Hunters**
make attack runs from the second sector on: in, a burst of slow glowing bolts, away, and back again. Keep moving.

**On the ground:** blight growths launch seeders until burnt down; sites must be defended (lose them all and the game
ends); from DUNES on, flak turrets fire at a craft flying low near them. **Guardians:** the BROODHIVE, the DUNE RAM, the
TIDE SERPENT, the CRAG BASTION and the SHARD MOTHER, one at the end of each world, each with its own way of fighting.

Shots fall, so the guns help: hold an enemy in the brackets until they read **LOCK**, and a ring shows where to aim for
a shot to meet it. On AUTO a locked shot bends onto the target by a few degrees; the difficulty decides how many (none
on Insane), and the TARGET LOCK setting can make it a sight only, or switch it off.

<p align="center">
  <img src="https://raw.githubusercontent.com/frebbs/Neon-Skimmer/media/enemies.webp" alt="A hunter's attack run: bolts, the lock brackets and the lead sight" width="720">
</p>

| | |
|---|---|
| ![The lock on a hunter](docs/media/lock.jpg) | ![How to play: weapons](docs/media/how-to-weapons.jpg) |
| **Target lock:** the brackets close, the cross shows where the guns point | **How to play:** five pages, in the game |

## ▸ Vectors or pictures

Everything is a neon vector shape first. Generated pictures (land textures, the pads, the trees) are an option laid
on top, and one setting switches between them, frame for frame:

<p align="center">
  <img src="https://raw.githubusercontent.com/frebbs/Neon-Skimmer/media/pictures-vs-vectors.webp" alt="The same moment with pictures and as neon vectors" width="720">
</p>

## ▸ Screens

| | | |
|---|---|---|
| ![Title](docs/media/title.jpg) | ![Launch](docs/media/launch.jpg) | ![Achievements](docs/media/achievements.jpg) |
| **Title** | **Launch:** mode, difficulty, craft | **Achievements** |
| ![How to play: flying](docs/media/how-to-play.jpg) | ![How to play: enemies](docs/media/how-to-enemies.jpg) | ![Generated pictures](docs/media/pictures-still.jpg) |
| **How to play:** flying | **How to play:** the enemy | **GRAPHICS: SPRITES** |

## ▸ The flight

One engine pushes along the craft's own "up": lean to move, thrust to climb, and gravity does the rest. The **height
hold** (on at the start) keeps the craft over the ground and lands it at 0; switch it off for the 1987 feel, with
Space as full thrust and Shift gentle. Land gently on the amber pads to refuel; the sea is never a landing. **Classic**
piloting is the faithful one; **Assisted** eases the lean and widens the landing limits; **Steady** also levels itself
when you let go, and the gentle thrust holds its height. Helped runs are marked on the high-score table.

| | |
|---|---|
| ![Settings](docs/media/settings.jpg) | ![Controls](docs/media/controls.jpg) |
| **Settings:** the game's own rows: PILOTING, MOUSE SPEED, INVERT AIM, TARGET LOCK | **Controls:** every key, pad and mouse button, rebindable, in the game's words |

| | Keyboard and mouse | Gamepad |
|---|---|---|
| Look round (and so the way to fly and fire) | move the mouse left / right (or the left / right arrows) | right stick |
| Aim nearer / farther | move the mouse down / up (or the down / up arrows) | right stick |
| Fire | left button (or Ctrl) | RT or X |
| Fly forward / back / left / right | W / S / A / D | left stick |
| Climb / descend | Space / Shift (or C) | A or LT (as far as it is pulled) / LB |
| Height hold on / off | E | Y |
| Choose a weapon | 1 to 5, the mouse wheel, Tab / R (next), ` (previous) | RB (next) |
| Pause | Esc | Start |

## ▸ The campaign

CAMPAIGN on the launch screen: ten hand-made missions across the five worlds, each with a briefing (clean a valley,
burn an orchard, reach a far pad on half a tank, hold a lighthouse, hunt the hunters...). Up / Down choose an open
mission, FIRE flies it. Winning one opens the next and keeps your best score.

## ▸ Download and play

Ready-made Linux builds are on the [Releases page](../../releases): unpack the tarball and start `./neon-skimmer`
in its folder. Nothing to build or install. It needs a 64-bit (x86_64) Linux from 2022 or newer (glibc 2.35: Ubuntu
22.04, Debian 12, Fedora 36 and newer) and a Vulkan driver. `./neon-skimmer --check` tests the computer without
playing, and the README in the folder says what each distribution needs. The releases so far are alphas.

## ▸ Fly it (from the source)

Needs [Neon Kit](https://github.com/frebbs/Neon-Kit) 0.20.3 or later beside this folder, CMake 3.25+, Ninja, a C17
compiler, SDL3, Python 3 and the Vulkan shader tools.

```sh
git clone https://github.com/frebbs/Neon-Kit.git neon-kit
git clone https://github.com/frebbs/Neon-Skimmer.git neon-skimmer
cd neon-skimmer
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/kit/neon_skimmer/neon_skimmer
```

The build folder remembers where it found the engine, and each configure prints it (`Neon Kit 0.20.3 at ...`).
After moving or re-cloning Neon Kit elsewhere, configure again with `-DNEON_KIT_DIR=/path/to/neon-kit`, or delete
the build folder.

## ▸ Under the hood

- **The rules are a pure function of the seed and the input** (`game/world.c` and its neighbours): no drawing, no
  sound, no clock. The tests play whole games headless in milliseconds: the land, the flight, the blight, the shots,
  the five weapons, the crates, the enemies, the lock's firing solution, the worlds, the things on the ground, the
  guardians, the missions, the sounds' designs and routing, and the demo bot flying a minute in each world, clearing
  sectors and beating each guardian (`ctest --test-dir build`).
- **Music** is in `assets/music/` (ACE-Step 1.5, see `assets/SOURCES.md`). **Sounds** are designed as data in
  `game/sfx.def`; `neon_sfx_dump` writes them as WAVs to listen to.
- **Every number a designer tunes** is in `data/tuning.cfg`, one column per world, weapon or difficulty where they
  differ, and reloads with F7 in a Debug build.
- **Zero warnings, clang-tidy clean, runs under ASan and UBSan**, every file under 800 lines and every function under
  80, checked by the build.
- **The media on this page is recorded by the game itself:** `tools/capture_media.sh` runs about twenty copies of a
  Debug build side by side, each with its own throwaway profile and a fixed clock, and encodes the clips (about 45 s).
- **Look inside** with `NEON_SCENE=bot NEON_WAVE=10` (the demo in CRAGS) or `NEON_SCENE=play NEON_ARSENAL=1`
  (every weapon at its top) in a Debug build.

The design is in [DESIGN.md](DESIGN.md), the shortcuts taken knowingly in [TECH_DEBT.md](TECH_DEBT.md).

## ▸ How it is made

Like Neon Kit and the games before it, Neon Skimmer is made by a human director and an AI coding agent working
together: features are proposed, built and tested by the agent, then played and approved by the director. The
genre's reference is the thrust-craft games of the Acorn Archimedes era; the code, the worlds and the look are the
game's own.

## ▸ Licence

The code is MIT ([LICENSE](LICENSE)); the art is CC BY-NC 4.0 ([assets/LICENSE](assets/LICENSE)), with every prompt,
seed and model in [assets/SOURCES.md](assets/SOURCES.md).
