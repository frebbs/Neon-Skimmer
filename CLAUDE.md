# CLAUDE.md: Neon Skimmer

Guidance for Claude (and anyone else) working in this repository.
**Read HANDOVER.md (private, not in this repo) first** in every new session. It says where the work stands.

## Project
A new arcade game built on **Neon Kit**, an engine for arcade games written in code (C17 + SDL3 / SDL_GPU on Vulkan, CMake).
**Neon Skimmer**: a 3D-projected flight game in the style of the late 1980s (a thrust craft over a generated landscape,
fighting a spreading blight). The design is in [DESIGN.md](DESIGN.md). The code is still the engine's starter (a ship that
moves and shoots pods), which is replaced feature by feature.

This repository holds the GAME only: `game/` (its code and lists), `data/` (tuning, achievements), `tests/`, later `assets/`
and `tools/`. The engine (window, renderer, sound, menus, save files, the test runner) is its own repository, expected beside
this folder as `../neon-kit` (or named with `-DNEON_KIT_DIR=`).

## The engine: read before writing
- `../neon-kit/docs/MAKING_A_GAME.md`: **the guide.** The files a game has, and a recipe for every engine feature (gravity
  and land, generated worlds, a camera, tile maps and path-finding, objects from blocks, the mouse, inventory, speech, a HUD
  placed by anchors, sprites, streamed art, a game's own sounds and music).
- `../neon-kit/ARCHITECTURE.md`: the contract (what the engine calls in a game) and the optional lists and hooks.
- `../neon-kit/CHANGELOG.md`: what each engine version changed for a game. This game says which it needs in `game.cmake`.
- Worked examples: `../neon-kit/sample` (a fixed shooter), `../neon-kit/arena` (side view, gravity, scrolling generated land,
  mouse aiming), `../neon-kit/rooms` (top-down, generated maps, click-to-walk, inventory), and `../neon-thicket` (Neon
  Thicket: a full game with art, its own sounds, music and hooks).

## Working rules
- **The game's code stays in this repository; the engine is not edited from here.** When the game needs something another
  game could use, it is added to the engine IN `../neon-kit`, on a branch there, under that repository's own rules
  (its CLAUDE.md: a test, the docs, a CHANGELOG entry, the example games and Neon Thicket still passing). Then this game
  raises `NEON_GAME_NEEDS_KIT`. Ask before starting engine work.
- **Nothing pins the engine version yet:** the game builds against whatever `../neon-kit` has checked out. Keep it on its
  `main`.
- **This game is a test of the engine.** Decided 2026-11-28: what the game builds that another game could use (the 3D
  perspective, depth-sorted drawing, 3D shapes, props on a height map...) is meant to move into Neon Kit. Such code is
  written as an ENGINE CANDIDATE: in its own folder under `game/`, named as it would be in the engine, with no game
  includes, caller-owned fixed-size state, engine-style comments and its own tests, so it can be moved without
  rewriting. Each candidate and each engine gap is listed in `ENGINE_CANDIDATES.md`. The first ones (`render3d/`) are
  in the engine since 0.8.
- **The game always builds and its tests pass.** Rules live in the World (`game/world.c`), a pure function of seed and input:
  no drawing, no sound, no clock in it, so the tests run it headless. Events go out; the engine turns them into sounds,
  stats and achievements through the lists in `game/`.
- **No number a designer would tune in the code:** it goes in `game/tuning_list.h` and `data/tuning.cfg`, read as `tune.name`.
- **No malloc in the game loop**; fixed pools with `active` flags.
- **Everything drawn has a vector shape first;** a picture is an optional line in `game/art.def`.
- **Comment for a learner:** every file starts with a block saying its job; explain ownership, lifetimes, `const`,
  `sizeof`, arrays vs pointers.
- Size limits (a test enforces them): a file at most 800 lines, a test file 1200, a function 80.
- A change is **done** only when: zero warnings, the tests pass, clang-tidy is clean, it runs under ASan, the docs are
  updated.
- The save folder is named in `game/game_info.h` (`neonkit/neon_skimmer`). Never change it once anyone has saves worth
  keeping.

## Build and run
```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
./build/kit/neon_skimmer/neon_skimmer         # Esc quits; Debug builds use ASan + UBSan
ctest --test-dir build --output-on-failure    # the engine's tests with this game, and the game's own
cmake --build build --target tidy             # clang-tidy, must print no warnings
cd build/kit/neon_skimmer && NEON_SCENE=bot NEON_SNAP=/tmp/shot NEON_SNAP_AT=4,12 ./neon_skimmer   # Debug: the bot plays, two frames saved
```
The game's own Debug variables (`game/dev.c`): `NEON_BLIGHT_STEPS=N` (a land already blighted), `NEON_ARSENAL=1` (every
weapon at its top), `NEON_CRASH=1` (the craft crashes as the sector begins). Builds and tests use the machine's threads:
`cmake --build build -j 30`, `ctest --test-dir build -j 30` (the tidy target runs 30 at a time by itself).
A snapshot run reads no input and writes no player files; a frame is raw BGRA 1920 x 1080
(`magick -size 1920x1080 -depth 8 bgra:shot_4.raw shot_4.png`). Wayland gives no way to inject keyboard input: use the
`NEON_SCENE` and snapshot variables to look at the game (`../neon-kit/src/core/app_dev.c`, `core/snap.h`).
The IDE is CLion: it opens this folder's `CMakeLists.txt` directly.

## Assets and sound
Not started. Art is generated with a local ComfyUI; every prompt, seed and model licence is recorded with the asset. Files go
in `assets/sprites`, `assets/backgrounds`, `assets/music` (the engine copies them beside the program) and are listed in
`game/art.def`, `game/sfx.def`, `game/music.def`. A missing file is never an error: the vector shape is drawn.

## What goes in the repository
Everything tracked is written to be read by the public: code, comments and documents are **impersonal**. No records of
conversations between people or with an AI agent, no "who asked for what". State decisions and their reasons as facts
("Decided 2026-11-28: ..."). Session memory that cannot be public goes in `NOTES.local.md` (gitignored): read it at the start
of a session, add to it at the end.

## The maintainer's review
Everything that is merged was viewed, played, heard or read by the maintainer and approved. In any document, never describe
approved work as untried or waiting for a look. Work not yet shown is described as awaiting review in chat only.

## Git workflow
- **Never work on `main` directly** (after the first commit). Each feature gets its own branch.
- Commit when the maintainer approves; merging to `main` needs a go-ahead. After a merge, delete the branch.
- Commit messages end with the Co-Authored-By attribution line.
- Remote: `origin`, a private GitLab. The public GitHub copy is made from a filtered clone by a publish script outside
  this repository: never add a GitHub remote here. Don't push anywhere unless asked.

## Documentation
Keep current as part of each change: `HANDOVER.md` (end of every session: state, branch, next steps, open questions),
`README.md` (what a player or builder needs), and, once there is a design, `DESIGN.md` (what the game is) and
`TECH_DEBT.md` (shortcuts taken knowingly).
