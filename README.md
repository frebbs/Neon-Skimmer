# Neon Skimmer (working name)

A new arcade game built on Neon Kit, an engine for arcade games written in code (C17 + SDL3). The design is not settled; what
runs today is a starter: a ship that moves and shoots.

## Controls
- **Mouse:** move the pointer away from the middle of the screen to lean the craft that way. The left button is full
  thrust and the middle button is gentle thrust.
- **Gamepad:** the left stick leans, A is thrust and the left shoulder is gentle thrust.
- **Keyboard:** the arrows or WASD lean, Space is thrust and Shift is gentle thrust.
- Land slowly and level. Land on the amber pad to refuel. Esc pauses.

## Build and run
Needs the Neon Kit engine, version 0.8 or later, beside this folder (`../neon-kit`), and what the engine needs: CMake 3.25+, Ninja, a C17 compiler,
SDL3, Python 3, and the Vulkan shader tools.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/kit/neon_skimmer/neon_skimmer
ctest --test-dir build --output-on-failure
```

The engine somewhere else: add `-DNEON_KIT_DIR=/path/to/neon-kit` to the first line.
