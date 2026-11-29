# =============================================================================
# game.cmake: what this game adds to the engine's build
#
# The game is built ON Neon Kit (the engine, its own repository): the engine's
# CMakeLists.txt includes this file because this folder is named in
# NEON_GAMES (CMakeLists.txt here does that). This file says what the game is
# called and which source files it has; the engine does the rest.
# What else may be set here (generated files, more asset folders, tools,
# definitions): the engine's docs/MAKING_A_GAME.md.
# =============================================================================

# A short id (letters, digits, _): the game's folder in the build tree
# (<build>/kit/neon_skimmer/) and the prefix of its test names (neon_skimmer.systems...).
set(NEON_GAME_ID neon_skimmer)

# The executable's name.
set(NEON_GAME_EXE neon_skimmer)

# The oldest engine version this game builds with. The build stops with a
# clear message on an older engine; the engine's CHANGELOG.md says what each
# version changed for a game.
set(NEON_GAME_NEEDS_KIT 0.19)   # 0.17: the campaign mode; 0.18: marked scores; 0.19: a spreading grid of 256 x 256 (the lands' size)

# The game's own files at the top of its release folder (the engine's
# tools/release/package.sh): the code's licence. The art's licence, where it
# came from and the licences of the tools that made it go in an assets/ folder
# there, as in this repository (a release file keeps only its name, and
# assets/LICENSE would meet LICENSE).
set(NEON_GAME_RELEASE_FILES LICENSE)
install(FILES ${NEON_GAME_DIR}/assets/LICENSE ${NEON_GAME_DIR}/assets/SOURCES.md DESTINATION assets COMPONENT ${NEON_GAME_ID})
install(DIRECTORY ${NEON_GAME_DIR}/assets/licenses DESTINATION assets COMPONENT ${NEON_GAME_ID})

# The game's own code, relative to this folder. New .c files go in this list.
set(NEON_GAME_SOURCES
        game/world.c
        game/world_draw.c
        game/flight.c
        game/land.c
        game/realms.c
        game/enemies.c
        game/structures.c
        game/ground.c
        game/structure_shapes.c
        game/structures_draw.c
        game/guardians.c
        game/guardian_moves.c
        game/guardian_shapes.c
        game/guardian_draw.c
        game/lock.c
        game/arsenal.c
        game/pickups.c
        game/weapons.c
        game/craft_shape.c
        game/arsenal_draw.c
        game/enemy_shapes.c
        game/land_draw.c
        game/trees.c
        game/blight.c
        game/shots.c
        game/minimap.c
        game/tree_shapes.c
        game/demo_bot.c
        game/dev.c
        game/backdrop.c
        game/ship.c
        game/howto_pages.c
        game/sound_cues.c
        game/soundtrack.c
        game/options.c
        game/campaign.c
        game/campaign_draw.c
)

# The game's own tests (tests/test_<name>.c in this folder).
set(NEON_GAME_TESTS neon_skimmer land flight controls blight enemies arsenal props demo_bot sound options big_world structures guardians campaign)
