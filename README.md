# Neon Skimmer

> **The first game built on [Neon Kit](https://github.com/frebbs/Neon-Kit) as its engine.** Neon Kit is a small C17
> engine, library and framework in one: it owns the window, the renderer, sound, menus, settings, save files, controls
> and the test runner, and a game supplies its rules, its drawing and a few lists. Neon Skimmer is the first game written
> on it from the start, and its test: everything it needed that another game could use went back into the engine
> (the 3D view and far-to-near drawing, pictures on 3D surfaces, mouse-look, game-defined controls and settings, analog
> triggers, 3D particles, the spreading grid). [ENGINE_CANDIDATES.md](ENGINE_CANDIDATES.md) lists what moved and what is
> still missing.

**Skim low. Stop the blight.** A late-1980s-style 3D flight game for Linux, written in C17 with SDL3 (SDL_GPU on
Vulkan). A heavy thrust craft skims a generated landscape that wraps at its edges, shooting a crimson blight off the
land before it takes too much of it, across five worlds drawn in neon vectors. The genre's reference is the classic
thrust-craft games of the Acorn Archimedes era; the code, the worlds and the look are its own.

<p align="center">
  <img src="https://raw.githubusercontent.com/frebbs/Neon-Skimmer/media/gameplay.webp" alt="The craft shoots the crimson blight off a valley in VERDANT" width="720"><br>
  <sub>Mouse-look and aim, the height hold, shots falling where the box on the ground says; the map shows the blight across the world.</sub>
</p>

## Five worlds
A game is a run of sectors, three to a world, each sector a new land made from the seed: **VERDANT** (green valleys by a
quiet sea), **DUNES** (no sea and no shelter; the wind pushes), **REEF** (islands in a glowing sea), **CRAGS** (high peaks
and narrow valleys, a crosswind) and **FROST** (ice fields; the blight is slow but everywhere). Each has its own land,
colours, trees, wind and blight. After FROST the first world comes round again, harder.

<p align="center">
  <img src="https://raw.githubusercontent.com/frebbs/Neon-Skimmer/media/worlds.webp" alt="VERDANT, DUNES, REEF, CRAGS and FROST in turn" width="720">
</p>

| | | |
|---|---|---|
| ![VERDANT](docs/media/world-1.jpg) | ![DUNES](docs/media/world-4.jpg) | ![REEF](docs/media/world-7.jpg) |
| **VERDANT** | **DUNES** | **REEF** |
| ![CRAGS](docs/media/world-10.jpg) | ![FROST](docs/media/world-13.jpg) | ![Generated pictures](docs/media/pictures-still.jpg) |
| **CRAGS** | **FROST** | **GRAPHICS: SPRITES** (generated pictures) |

## The craft and its five weapons
A delta-winged skimmer of the game's own design, its engine pods glowing with the thrust, carries five weapons on a rack:
the **PULSE** (never runs out), the **SCATTER** (a spread of pellets), the **LANCE** (a straight beam that strikes at
once), the **MORTAR** (a shell that bursts and cleans a wide circle) and the **SEEKER** (missiles that find the locked
target). Ammo and upgrades come in crates: from downed seeders and hunters, and over the outposts each sector. Fly over a
crate to collect it.

## Enemies and the target lock
The blight has craft of its own. **Seeders** drift low over the land planting new blight, and every one must be
brought down before a sector ends. **Hunters** come in from the second sector on, fire a burst of slow glowing bolts,
pull away and come again; keep moving to slip them. Shots fall, so the guns help: keep an enemy in the brackets until
they read **LOCK**, and a ring shows where to point for a shot to meet it. On AUTO a locked shot is turned onto the
target by a few degrees; the difficulty sets how much, and the TARGET LOCK setting can make it a sight only, or turn it
off.

<p align="center">
  <img src="https://raw.githubusercontent.com/frebbs/Neon-Skimmer/media/enemies.webp" alt="A hunter's attack run: bolts, the lock brackets and the lead sight" width="720">
</p>

| | |
|---|---|
| ![The lock brackets on a hunter](docs/media/lock.jpg) | ![How to play: enemies](docs/media/how-to-enemies.jpg) |
| **Target lock:** the brackets close in, the cross is where the guns point | **How to play:** seeders, hunters, the lock and the lead sight |

## Vectors or pictures
Everything has a neon vector shape first; generated pictures (land textures, the landing pad, the trees) are optional
and laid on the projected land. One setting switches between them, frame for frame:

<p align="center">
  <img src="https://raw.githubusercontent.com/frebbs/Neon-Skimmer/media/pictures-vs-vectors.webp" alt="The same moment with pictures and as neon vectors" width="720">
</p>

## Screenshots
| | |
|---|---|
| ![Title](docs/media/title.jpg) | ![Launch: mode, difficulty and craft](docs/media/launch.jpg) |
| **Title** | **Launch:** mode, difficulty and craft |
| ![Settings with the game's own rows](docs/media/settings.jpg) | ![Controls in the game's own words](docs/media/controls.jpg) |
| **Settings:** PILOTING, MOUSE SPEED and INVERT AIM are the game's own rows | **Controls:** every key, pad button and mouse button, in the game's words |
| ![How to play](docs/media/how-to-play.jpg) | ![Achievements](docs/media/achievements.jpg) |
| **How to play** | **Achievements** |

## Controls
| | Keyboard and mouse | Gamepad |
|---|---|---|
| Look round (and so the way to fly and fire) | move the mouse left / right (or the left / right arrows) | right stick |
| Aim nearer / farther | move the mouse down / up (or the down / up arrows) | right stick |
| Fire | left button (or Ctrl) | RT or X |
| Fly forward / back / left / right | W / S / A / D | left stick |
| Climb / descend | Space / Shift (or C) | A or LT (as far as it is pulled) / LB |
| Height hold on / off | E | Y |
| Choose a weapon | 1 to 5, the mouse wheel, Tab / R or the right button (next), ` (previous) | RB (next) |
| Pause | Esc | Start |

Every key, pad button and mouse button can be changed on the controls screen (Settings), where the actions are listed in
the game's own words (`game/actions.def`). The height hold (on at the start) keeps the craft over the ground: Space and
Shift change the height it holds, and at 0 it lands by itself. With it off, Space is full thrust and Shift gentle
thrust, as in the flight games of 1987. The box on the ground shows where the shots land. Shoot the crimson blight off
the land before it takes too much of it, and never touch down on it: the amber pads are always safe and refuel the craft.

Settings has the game's own rows: PILOTING (Classic, the 1987 feel, or Assisted), MOUSE SPEED, INVERT AIM and TARGET
LOCK (AUTO, SIGHT ONLY or OFF; how much it helps depends on the difficulty).

## Build and run
Needs the Neon Kit engine, version 0.11 or later, beside this folder (`../neon-kit`), and what the engine needs: CMake
3.25+, Ninja, a C17 compiler, SDL3, Python 3, and the Vulkan shader tools.

```sh
git clone https://github.com/frebbs/Neon-Kit.git neon-kit
git clone https://github.com/frebbs/Neon-Skimmer.git neon-skimmer
cd neon-skimmer
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/kit/neon_skimmer/neon_skimmer
ctest --test-dir build --output-on-failure
```

The engine somewhere else: add `-DNEON_KIT_DIR=/path/to/neon-kit` to the cmake line. A Debug build adds developer
shortcuts (F1 lists them) and scene variables for looking at the game (`NEON_SCENE=bot NEON_WAVE=4` starts the bot in
the DUNES); `tools/capture_media.sh` records the clips and screenshots above.

## How it is made
The rules live in the World (`game/world.c`), a pure function of the seed and the input, so the tests run it
headless: the land, the flight, the blight, the shots, the enemies, the target lock's firing solution, the worlds,
and the demo bot flying a minute in each world.
Every number a designer would tune is in `data/tuning.cfg` (one column per world where they differ), reloadable while
playing a Debug build. The design is in [DESIGN.md](DESIGN.md), the shortcuts taken knowingly in
[TECH_DEBT.md](TECH_DEBT.md).

Like Neon Kit and the games before it, Neon Skimmer is built by a human director and an AI coding agent working
together: every feature is proposed, built and tested by the agent, then played and approved by the director.

## Licence
The code is MIT ([LICENSE](LICENSE)); the art is CC BY-NC 4.0 ([assets/LICENSE](assets/LICENSE)), with every prompt, seed
and model in [assets/SOURCES.md](assets/SOURCES.md). It builds on Neon Kit, the engine, in its own repository.
