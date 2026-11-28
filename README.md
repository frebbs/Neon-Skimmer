# Neon Skimmer (working name)

A new arcade game built on Neon Kit, an engine for arcade games written in code (C17 + SDL3). The design is not settled; what
runs today is a starter: a ship that moves and shoots.

## Controls
| | Keyboard and mouse | Gamepad |
|---|---|---|
| Look round (and so the way to fly and fire) | move the mouse left / right (or the left / right arrows) | right stick |
| Aim nearer / farther | move the mouse down / up (or the down / up arrows) | right stick |
| Fire | left button (or Ctrl) | RT or X |
| Fly forward / back / left / right | W / S / A / D | left stick |
| Climb / descend | Space / Shift (or C) | A or LT (as far as it is pulled) / LB |
| Height hold on / off | E | Y |
| Pause | Esc | Start |

Every key, pad button and mouse button can be changed on the controls screen (Settings), where the actions are listed in
the game's own words (`game/actions.def`). The height hold (on at the start) keeps the craft over the ground: Space and Shift change the height it holds, and at 0
it lands by itself. With it off, Space is full thrust and Shift gentle thrust, as in the flight games of 1987. The box
on the ground shows where the shots land. Shoot the crimson blight off the land before it takes too much of it, and
never touch down on it: the amber pads are always safe and refuel the craft.

Settings has the game's own rows: PILOTING (Classic, the 1987 feel, or Assisted), MOUSE SPEED and INVERT AIM.

## The worlds
A game is a run of sectors, three to a world, each sector a new land: **VERDANT** (green valleys by a quiet sea),
**DUNES** (no sea and no shelter; the wind pushes), **REEF** (islands in a glowing sea), **CRAGS** (high peaks and narrow
valleys, a crosswind) and **FROST** (ice fields; the blight is slow but everywhere). After FROST the first world comes
round again, harder. Each has its own land, colours, trees, wind and blight (`game/realms.def`, the realm_* and
land_* rows of `data/tuning.cfg`).

## Build and run
Needs the Neon Kit engine, version 0.11 or later, beside this folder (`../neon-kit`), and what the engine needs: CMake 3.25+, Ninja, a C17 compiler,
SDL3, Python 3, and the Vulkan shader tools.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/kit/neon_skimmer/neon_skimmer
ctest --test-dir build --output-on-failure
```

The engine somewhere else: add `-DNEON_KIT_DIR=/path/to/neon-kit` to the first line.

## Licence
The code is MIT ([LICENSE](LICENSE)); the art is CC BY-NC 4.0 ([assets/LICENSE](assets/LICENSE)), with every prompt, seed and model
in [assets/SOURCES.md](assets/SOURCES.md). It builds on Neon Kit, the engine, in its own repository.
