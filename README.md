# Neon Skimmer (working name)

A new arcade game built on Neon Kit, an engine for arcade games written in code (C17 + SDL3). The design is not settled; what
runs today is a starter: a ship that moves and shoots.

## Build and run
Needs the Neon Kit engine beside this folder (`../neon-kit`), and what the engine needs: CMake 3.25+, Ninja, a C17 compiler,
SDL3, Python 3, and the Vulkan shader tools.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/kit/neon_skimmer/neon_skimmer
ctest --test-dir build --output-on-failure
```

The engine somewhere else: add `-DNEON_KIT_DIR=/path/to/neon-kit` to the first line.
