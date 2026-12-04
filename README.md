> [!NOTE]
> **Deprecated and archived.** Neon Skimmer was built on Neon Kit, which now continues as the
> [PerDia Arcade Engine](https://github.com/frebbs/PerDia-Arcade-Engine) (and the lit 3D
> [PerDia Engine](https://github.com/frebbs/PerDia-Engine)). This game is no longer developed; the code and any
> releases stay here for reference.

<h1 align="center">N E O N &nbsp; S K I M M E R</h1>

<p align="center"><b>Skim low. Stop the blight.</b><br>
A 3D thrust-craft shooter in neon vectors: one engine, a landscape that wraps, and a crimson blight to burn off it.</p>

<p align="center">
  <img src="https://raw.githubusercontent.com/frebbs/Neon-Skimmer/media/skimmer-gameplay.webp" alt="The craft shoots the crimson blight off a valley in VERDANT, mortar shells bursting on it" width="800"><br>
  <sub>The demo bot at work in VERDANT: the blight in crimson, the aim marker on the ground, the map in the corner.</sub>
</p>

<p align="center"><sub>C17 &middot; SDL3 &middot; SDL_GPU on Vulkan &middot; Linux &middot; built on Neon Kit</sub></p>

---

A heavy thrust craft hangs on one engine over a glowing landscape that wraps at its edges, and a crimson blight is
spreading across the ground, tile by tile, into the trees. Lean, thrust and aim, land on the amber pads to refuel, and
clean the land before it is lost. Five worlds, each ending with a guardian; three craft, five weapons, seeders, hunters
and flak that fight back; a campaign of ten missions. All drawn in neon vector lines, with generated pictures as an
option, under music of its own.

The rules are a pure function of the seed and the input, so the same seed always flies over the same lands; and
everything the game built that another game could use has gone into the engine it runs on, Neon Kit.

## ▸ Download and play

Ready-made Linux builds are on the [Releases page](../../releases): download
`neon-skimmer-<version>-linux-x86_64.tar.gz`, unpack it and start `./neon-skimmer` in its folder. Nothing is built or
installed. It needs a 64-bit (x86_64) PC, a Vulkan driver and a distribution from 2022 or newer (glibc 2.35: Ubuntu
22.04, Debian 12, Fedora 36 and later). `./neon-skimmer --check` tests the computer without playing (exit code 0: it
runs here), and the README in the folder says what each distribution needs. The releases so far are alphas.

## ▸ Controls

**Controls:** the mouse turns and aims, the left button fires, W / A / S / D fly forward, back and sideways, Space /
Shift climb and descend, E switches the height hold, 1 to 5 or the mouse wheel pick a weapon, Esc pauses. A gamepad
works too, and every control can be rebound. Leave it at the title and its bot plays.

| Action | Keyboard and mouse | Gamepad |
|---|---|---|
| Look round (and so the way to fly and fire) | move the mouse left / right (or the left / right arrows; Q also turns left) | right stick |
| Aim nearer / farther | move the mouse down / up (or the down / up arrows) | right stick |
| Fire | left button (or left Ctrl) | RT or X |
| Fly forward / back | W / S | left stick or D-pad up / down |
| Slide left / right | A / D | left stick or D-pad left / right |
| Climb | Space | A, or LT (as far as it is pulled) |
| Descend | left Shift (or C) | LB |
| Height hold on / off | E | Y |
| Next weapon | Tab, R or the mouse wheel down | RB |
| Previous weapon | ` or the mouse wheel up | |
| A weapon by its number | 1 to 5 | |
| Pause | Esc | Start |
| Menus: choose, change, confirm, back | arrows, Enter, Esc | D-pad, A, B |

Every action but the number keys can be rebound, keys, mouse buttons and pad buttons alike, in Settings > Controls.
HOW TO PLAY, from the title, explains the rest in the game.

## ▸ The game

### The flight

One engine pushes along the craft's own "up": lean to move, thrust to climb, and gravity does the rest. The **height
hold** (on at the start) keeps the craft over the ground and lands it at 0; switch it off for the 1987 feel, with
Space as full thrust and Shift gentle. Land gently on the amber pads to refuel; the sea is never a landing. **Classic**
piloting is the faithful one; **Assisted** eases the lean and widens the landing limits; **Steady** also levels itself
when you let go, and the gentle thrust holds its height. Helped runs are marked on the high-score table.

### Five worlds

<p align="center">
  <img src="https://raw.githubusercontent.com/frebbs/Neon-Skimmer/media/skimmer-worlds.webp" alt="VERDANT, DUNES, REEF, CRAGS and FROST in turn, two seconds each" width="800"><br>
  <sub>The five worlds in turn: VERDANT, DUNES, REEF, CRAGS and FROST.</sub>
</p>

Every sector is a new land of 256 x 256 tiles that wraps, made from the seed; every three sectors, a new world with its
own ground, sea, colours, trees, wind, blight and music. Each world ends with a guardian: bring it down to finish the
world. After FROST the first world comes round again, harder.

<table>
  <tr>
    <td width="33%"><img src="docs/media/skimmer-world-1.jpg" alt="VERDANT: green valleys and forests of spires"><br><sub><b>VERDANT:</b> green valleys by a quiet sea.</sub></td>
    <td width="33%"><img src="docs/media/skimmer-world-4.jpg" alt="DUNES: a flat amber desert with cacti"><br><sub><b>DUNES:</b> no sea, no shelter, and a wind that pushes.</sub></td>
    <td width="33%"><img src="docs/media/skimmer-world-7.jpg" alt="REEF: islands in a glowing sea, with palms"><br><sub><b>REEF:</b> islands in a glowing sea.</sub></td>
  </tr>
  <tr>
    <td width="33%"><img src="docs/media/skimmer-world-10.jpg" alt="CRAGS: high violet peaks and narrow valleys"><br><sub><b>CRAGS:</b> high peaks, narrow valleys, a crosswind.</sub></td>
    <td width="33%"><img src="docs/media/skimmer-world-13.jpg" alt="FROST: grey ice fields with crystals"><br><sub><b>FROST:</b> ice fields, slow blight everywhere.</sub></td>
    <td width="33%"><img src="docs/media/skimmer-high-scores.jpg" alt="The high-score table, with the craft and the piloting marks"><br><sub><b>High scores:</b> each run's sector and craft, helped runs marked.</sub></td>
  </tr>
</table>

### Three craft

Each of the game's own design, with its own handling and starting loadout, turning on the launch screen:

<table>
  <tr>
    <td width="33%"><img src="docs/media/skimmer-craft-0.jpg" alt="The Skimmer, a delta wing, on the launch screen"><br><sub><b>SKIMMER:</b> the delta wing: balanced, a bit of everything.</sub></td>
    <td width="33%"><img src="docs/media/skimmer-craft-1.jpg" alt="The Kestrel, a light needle with forward-swept wings"><br><sub><b>KESTREL:</b> a light needle with forward-swept wings: quick, a small tank, lance-heavy (reach the DUNES).</sub></td>
    <td width="33%"><img src="docs/media/skimmer-craft-2.jpg" alt="The Hauler, a broad four-engined lifter"><br><sub><b>HAULER:</b> a broad four-engined lifter: sluggish, a big tank, mortar-heavy (bring down 8 hunters).</sub></td>
  </tr>
</table>

### The arsenal

Five weapons on a rack, chosen with the number keys, the mouse wheel, Tab, or RB on a pad.

| Weapon | What it does | Level up |
|---|---|---|
| **PULSE** | the standard shot, and it never runs out | faster, then twin |
| **SCATTER** | a spray of pellets: a patch of blight at a time | more pellets |
| **LANCE** | a straight beam that strikes at once: the answer to a hunter | a wider strike |
| **MORTAR** | a shell whose burst cleans a wide circle and catches anything near it | a bigger burst |
| **SEEKER** | missiles that chase the locked target | a bigger salvo |

Ammo and upgrades come in crates: downed seeders often drop ammo, downed hunters drop upgrades, and every outpost
holds a supply crate each sector. Fly over one to draw it in.

<table>
  <tr>
    <td width="50%"><img src="docs/media/skimmer-rack.jpg" alt="The weapon rack: five slots with their signs, keys, rounds and levels"><br><sub><b>The rack:</b> each weapon's sign, key, rounds and level.</sub></td>
    <td width="50%"><img src="docs/media/skimmer-mortar.jpg" alt="A ring of mortar bursts over a blighted slope"><br><sub><b>A mortar's burst</b> over the blight.</sub></td>
  </tr>
</table>

### The enemy, and the lock

<p align="center">
  <img src="https://raw.githubusercontent.com/frebbs/Neon-Skimmer/media/skimmer-guardian.webp" alt="The BROODHIVE arrives over VERDANT: its name, the lock's brackets and its bolts" width="800"><br>
  <sub>VERDANT's guardian, the BROODHIVE, comes in: the lock closes on it as its bolts fly.</sub>
</p>

**Seeders** drift low over the land planting new blight, and every one must fall before a sector can end. **Hunters**
make attack runs from the second sector on: in, a burst of slow glowing bolts, away, and back again. Keep moving.

**On the ground:** blight growths launch seeders until burnt down; sites must be defended (lose them all and the game
ends); from DUNES on, flak turrets fire at a craft flying low near them. **Guardians:** the BROODHIVE, the DUNE RAM, the
TIDE SERPENT, the CRAG BASTION and the SHARD MOTHER, one at the end of each world, each with its own way of fighting.

Shots fall, so the guns help: hold an enemy in the brackets until they read **LOCK**, and a ring shows where to aim for
a shot to meet it. On AUTO a locked shot bends onto the target by a few degrees; the difficulty decides how many (none
on Insane), and the TARGET LOCK setting can make it a sight only, or switch it off.

<table>
  <tr>
    <td width="50%"><img src="docs/media/skimmer-lock.jpg" alt="The lock on a seeder in DUNES: red brackets, LOCK and the lead ring"><br><sub><b>Target lock:</b> the brackets closed and LOCK; the ring is where to aim, the cross where the guns point.</sub></td>
    <td width="50%"><img src="docs/media/skimmer-how-to-enemies.jpg" alt="HOW TO PLAY: the enemies page"><br><sub><b>How to play:</b> seeders, hunters, the lock, the lead sight and the guardians.</sub></td>
  </tr>
</table>

### Vectors or pictures

<p align="center">
  <img src="https://raw.githubusercontent.com/frebbs/Neon-Skimmer/media/skimmer-pictures-vs-vectors.webp" alt="The same moment with the generated pictures on the left and as neon vectors on the right" width="800"><br>
  <sub>The same moment twice: generated pictures on the left, neon vectors on the right.</sub>
</p>

Everything is a neon vector shape first. Generated pictures (land textures, the pads, the trees) are an option laid
on top, and one setting (GRAPHICS) switches between them, frame for frame.

### The campaign

CAMPAIGN on the launch screen: ten hand-made missions across the five worlds, each with a briefing (clean a valley,
burn an orchard, reach a far pad on half a tank, hold a lighthouse, hunt the hunters...). Up / Down choose an open
mission, FIRE flies it. Winning one opens the next and keeps your best score.

## ▸ Features

| Topic | What it has |
|---|---|
| **Play** | A thrust craft over generated lands of 256 x 256 tiles that wrap; a spreading blight in the land and its trees; safe pads to land and refuel on; seeders, hunters, growths, sites, flak and five guardians |
| **Modes** | ENDLESS (new lands every game), CLASSIC (the same lands every game), DAILY (the same lands for everyone that day), CAMPAIGN (ten missions); four difficulties |
| **Craft and weapons** | Three craft, each with its handling and loadout (two opened as you play); five weapons with ammo and levels; crates; a target lock with a lead sight |
| **Graphics** | Neon vectors, or generated pictures over them; glow, an optional CRT effect, a background; 3D drawn far to near, fog at the edge of sight |
| **Sound** | Music of its own for the title and each world, calmer or fuller with the blight and the hunters; sound effects of its own, designed as data |
| **Settings** | PILOTING (Classic, Assisted, Steady), MOUSE SPEED, INVERT AIM, TARGET LOCK; every control rebindable; keyboard and mouse or a gamepad |
| **Accessibility** | The engine's: a larger HUD, reduced flashing, a colour aid, slower game speeds (a slowed run's score is not kept) |
| **Progress** | 26 achievements and stats; high scores per mode and difficulty, with the craft flown and helped runs marked |

## ▸ Screens

<table>
  <tr>
    <td width="33%"><img src="docs/media/skimmer-title.jpg" alt="The title screen: NEON SKIMMER over drifting lights"><br><sub><b>Title:</b> the menu over drifting lights.</sub></td>
    <td width="33%"><img src="docs/media/skimmer-launch.jpg" alt="The launch screen: mode, difficulty and craft"><br><sub><b>Launch:</b> mode, difficulty and craft.</sub></td>
    <td width="33%"><img src="docs/media/skimmer-achievements.jpg" alt="The achievements list"><br><sub><b>Achievements:</b> 26, and the stats beside them.</sub></td>
  </tr>
  <tr>
    <td width="33%"><img src="docs/media/skimmer-how-to-play.jpg" alt="HOW TO PLAY: the flying page"><br><sub><b>How to play:</b> flying.</sub></td>
    <td width="33%"><img src="docs/media/skimmer-how-to-weapons.jpg" alt="HOW TO PLAY: the weapons page"><br><sub><b>How to play:</b> the weapons and crates.</sub></td>
    <td width="33%"><img src="docs/media/skimmer-settings.jpg" alt="The settings screen with the game's own rows"><br><sub><b>Settings:</b> the game's own rows: PILOTING, MOUSE SPEED, INVERT AIM, TARGET LOCK.</sub></td>
  </tr>
  <tr>
    <td width="33%"><img src="docs/media/skimmer-controls.jpg" alt="The controls screen: every action with its keys and mouse buttons"><br><sub><b>Controls:</b> every key, pad and mouse button, rebindable, in the game's words.</sub></td>
    <td width="33%"></td>
    <td width="33%"></td>
  </tr>
</table>

## ▸ What's new

**0.2.0** (2026-11-29, alpha): built on Neon Kit 0.25. The game plays exactly as before; the pieces it shares with
the engine (the land, the trees, the map, the lock's sight, the HUD bars, the noise and the wrapping world) are now the
engine's, and this page follows the engine's README standard with freshly recorded pictures.

**0.1.0** (2026-11-29, alpha): the first Linux release: five worlds and their guardians, three craft, five weapons,
the campaign, the game's own music and sounds.

The whole list: [CHANGELOG.md](CHANGELOG.md).

## ▸ Build from source

Needs [Neon Kit](https://github.com/frebbs/Neon-Kit) 0.25 or later, in a folder `neon-kit` beside this one (or named
with `-DNEON_KIT_DIR=`), and Linux, CMake 3.25+, a C17 compiler, SDL3, Python 3, `glslc` or `glslangValidator`
and Ninja.

```sh
git clone https://github.com/frebbs/Neon-Kit.git neon-kit
git clone https://github.com/frebbs/Neon-Skimmer.git neon-skimmer
cd neon-skimmer
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/kit/neon_skimmer/neon_skimmer
```

The program lands in `build/kit/neon_skimmer/`, with its data and art beside it. A Debug build
(`-DCMAKE_BUILD_TYPE=Debug`) runs under ASan and UBSan (`-DNEON_SANITIZE=OFF` turns them off). The build folder
remembers where it found the engine, and each configure prints it (`Neon Kit 0.25 at ...`): after moving or
re-cloning Neon Kit, configure again with `-DNEON_KIT_DIR=/path/to/neon-kit`, or delete the build folder. CLion opens
the folder's `CMakeLists.txt` directly.

## ▸ For developers

**Tests:** `ctest --test-dir build --output-on-failure` runs the engine's tests with this game and the game's own:
the land, the flight, the blight, the shots, the five weapons, the crates, the enemies, the lock's firing solution,
the worlds, the things on the ground, the guardians, the missions, the sounds' designs and routing, and the demo bot
flying a minute in each world, clearing sectors and beating each guardian, all headless in seconds.
`cmake --build build --target tidy` runs clang-tidy. The code builds with zero warnings, and a test
(`neon_skimmer.sizes`) keeps every file under 800 lines and every function under 80.

**Tuning:** every number a designer tunes is in `data/tuning.cfg`, one column per world, weapon or difficulty where
they differ; F7 in a Debug build reloads it.

**Debug cheat keys** (Debug builds only; a run that uses one never counts):

| Key | What it does |
|---|---|
| F1 | the cheat keys on the screen |
| F4 | the next game speed |
| F6 | clears the sector (the land cleaned, every enemy gone) |
| F7 | reloads `data/tuning.cfg` |
| F8 | (launch screen) every craft open |
| F9 | the craft cannot be destroyed |
| F10 | skips to the next sector |

**Scene variables** (a Debug build, or a Release build made with `-DNEON_MEDIA=ON`): open the game straight into a
scene, and with `NEON_SNAP` save frames from it (the engine's `core/snap.h`).

| Variable | What it does |
|---|---|
| `NEON_SCENE=bot` / `play` | the demo bot flies / a game starts on the pad |
| `NEON_SCENE=launch`, `howto`, `achievements`, `scores`, `settings`, `controls` | that screen (`NEON_HOWTO_PAGE=N`: a HOW TO PLAY page) |
| `NEON_MODE=classic` / `endless` / `daily` / `campaign` | that mode |
| `NEON_WAVE=N` | start at sector N (4, 7, 10 and 13 begin DUNES, REEF, CRAGS and FROST) |
| `NEON_VECTORS=1`, `NEON_CRT=1`, `NEON_COLOUR_AID=1` | the picture with vectors, the CRT filter, the colour aid |
| `NEON_BLIGHT_STEPS=N` | the game's own: the blight has already spread N steps |
| `NEON_ARSENAL=1` | the game's own: every weapon at its top, with a full load |
| `NEON_GROUND=1` | the game's own: a growth, a flak turret and a site ahead of the home pad |
| `NEON_GUARDIAN=1` | the game's own: the world's guardian at once (with `NEON_WAVE=3`, 6, 9, 12 or 15) |
| `NEON_MISSION=N`, `NEON_MISSIONS_WON=K` | the game's own: (campaign) mission N at once; K missions already won |
| `NEON_CRASH=1` | the game's own: the craft starts high over its pad, falling fast |

**Media:** every picture and clip on this page is made by the engine's `tools/capture_media.py` from
[docs/media/shots.cfg](docs/media/shots.cfg), each run on a throwaway profile (`docs/media/profile/`) with a fixed
clock, so the same file gives the same pictures:

```sh
cmake -S . -B build-media -G Ninja -DCMAKE_BUILD_TYPE=Release -DNEON_MEDIA=ON && cmake --build build-media
../neon-kit/tools/capture_media.py docs/media/shots.cfg build-media/kit/neon_skimmer/neon_skimmer
```

**Sounds** are designed as data in `game/sfx.def`; the engine's `neon_sfx_dump` writes them as WAVs to listen to.

| Document | What it holds |
|---|---|
| [DESIGN.md](DESIGN.md) | what the game is: the worlds, the enemies, the weapons, the numbers |
| [ENGINE_CANDIDATES.md](ENGINE_CANDIDATES.md) | what the game gave the engine, what may follow, and the gaps found |
| [TECH_DEBT.md](TECH_DEBT.md) | the shortcuts taken knowingly |
| [CHANGELOG.md](CHANGELOG.md) | what each version changed |
| [CLAUDE.md](CLAUDE.md) | the working rules |

## ▸ How it is made

Like Neon Kit and the games before it, Neon Skimmer is made by a human director and an AI coding agent working
together: features are proposed, built and tested by the agent, then played and approved by the director. The genre's
reference is the thrust-craft games of the late 1980s; the code, the worlds and the look are the game's own.

**The first game written on Neon Kit from the start, and its test.** Neon Kit is a small engine for arcade games
written in code: it owns the window, the renderer, sound, menus, settings, save files, controls and the test runner,
and a game supplies its rules, its drawing and a few lists. Before Neon Skimmer, every game on it was flat. Neon
Skimmer was chosen to be hard for it: a 3D game in perspective on an engine with no depth buffer. The rule it is built
by: whenever the game needs something another game could use, that goes into the engine, not into the game. It is
first written in the game as a candidate (its own folder, engine-style, with tests), then moved:

| The game needed | Neon Kit gained | Version |
|---|---|---|
| a landscape in perspective, drawn far to near | `render3d/`: a 3D camera, depth-sorted drawing, 3D vector shapes | 0.8 |
| generated pictures on the land and the trees; aiming with the mouse | textured triangles, an atlas mode, billboards, mouse-look | 0.9 |
| its own controls in its own words | game-defined actions and axes, bindable mouse buttons, a controls screen built from the list | 0.10 |
| a piloting option and mouse settings; thrust on a trigger; exhaust and explosions; a spreading blight | game-defined settings, analog triggers, 3D particles, a spreading grid | 0.11 |
| choosing weapons with the mouse wheel; a target lock for falling shots; a weapon rack | the wheel as bindings, `physics/aim3d.h`, `systems/rack.h` | 0.14 |
| a campaign of missions with its own score tables and saved progress | a fourth mode, records, the `GAME_READ_STATS` hook | 0.17 |
| one score table for every piloting option, with helped runs marked | a mark on a high-score entry | 0.18 |
| lands of 256 x 256 tiles | a spreading grid of up to 256 x 256 | 0.19 |
| land noise, a wrapping world, HUD bars, menu lights, steering seekers | `core/noise.h`, `core/hash.h`, `physics/wrap.h`, `ui/hud.h`'s bars, `render/backdrop_lights.h`, `vec3_steer_set_speed` | 0.23, 0.24 |
| the wrapping landscape, its trees, its drawing, the map and the lock's sight | `physics/heightmap.h`, `physics/scatter.h`, `render3d/landdraw.h`, `render3d/fog3d.h`, `ui/minimap.h`, `ui/reticle.h` | 0.25 |

**Art and music.** The pictures (land textures, the pads, the trees) were generated with Z-Image-Turbo and cut out with
BiRefNet; the music with ACE-Step 1.5; all on a local ComfyUI. Every prompt, seed and model is in
[assets/SOURCES.md](assets/SOURCES.md), and the models' licences are pinned in [assets/licenses/](assets/licenses/).

## ▸ Licence and credits

The code is MIT ([LICENSE](LICENSE)). The art and music are CC BY-NC 4.0 ([assets/LICENSE](assets/LICENSE)), with
every prompt, seed and model in [assets/SOURCES.md](assets/SOURCES.md). Third-party code keeps its own licence: the
engine's [THIRD-PARTY-NOTICES.md](https://github.com/frebbs/Neon-Kit/blob/main/THIRD-PARTY-NOTICES.md), which a release
carries in its `licenses/` folder with SDL's. Built on [Neon Kit](https://github.com/frebbs/Neon-Kit).
