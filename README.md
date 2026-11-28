# Neon Skimmer (working name)

A new arcade game built on Neon Kit, an engine for arcade games written in code (C17 + SDL3). The design is not settled; what
runs today is a starter: a ship that moves and shoots.

## Controls
| | Keyboard and mouse | Gamepad |
|---|---|---|
| Look round (and so the way to fly and fire) | move the mouse left / right | right stick |
| Aim nearer / farther | move the mouse down / up | right stick |
| Fire | left button (or Ctrl) | X |
| Fly forward / back / left / right | W / S / A / D | left stick |
| Climb / descend | Space / Shift | A / left shoulder |
| Height hold on / off | E | Y |
| Pause | Esc | Start |

The height hold (on at the start) keeps the craft over the ground: Space and Shift change the height it holds, and at 0
it lands by itself. With it off, Space is full thrust and Shift gentle thrust, as in the flight games of 1987. The box
on the ground shows where the shots land. Shoot the crimson blight off the land before it takes too much of it, and
never touch down on it: the amber pads are always safe and refuel the craft.

## Build and run
Needs the Neon Kit engine, version 0.9 or later, beside this folder (`../neon-kit`), and what the engine needs: CMake 3.25+, Ninja, a C17 compiler,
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
