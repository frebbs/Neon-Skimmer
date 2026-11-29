# Changelog

What each version of Neon Skimmer changes, for a player and for a developer. The versions are the game's own
(`project(... VERSION ...)` in `CMakeLists.txt`); the engine it needs is `NEON_GAME_NEEDS_KIT` in `game.cmake`.
Releases so far are alphas.

## 0.2.0 (2026-11-29, alpha): built on Neon Kit 0.25
**For a player:** the game plays exactly as 0.1.0 did: the same lands from the same seeds, the same flight, enemies and
scores. The README follows the engine's README standard: one clip on top, the worlds, the craft, the weapons and the
screens in captioned tables, the controls and the download first, freshly recorded pictures and clips. The music's
model licence (ACE-Step 1.5, MIT) is pinned in `assets/licenses/` beside the others and travels with a release.

**For a developer:**
- Needs Neon Kit 0.25 or later (`NEON_GAME_NEEDS_KIT`).
- The game's copies of what the engine now has are gone, each replaced by the engine's piece with the same arithmetic
  (a headless fingerprint of ten bot games is unchanged): `systems/run.h` and `input_autofire` (engine 0.21); the
  land's noise and hash (`core/noise.h`, `core/hash.h`), the wrapping world (`physics/wrap.h`), the menu lights
  (`render/backdrop_lights.h`), `neon_ring`, `hud_size`, `hud_bar` and `color_lerp` (0.23); the seekers' turn,
  `vec3_steer_set_speed` (0.24); and the 3D world pieces this game wrote first (0.25): the land is a
  `physics/heightmap.h` `HeightMap` (`Land.map`: `land->map.height`, `.sea_level`, `.pads_i[0]` for the home pad),
  the trees are planted and hit through `physics/scatter.h`, the tiles queued and drawn through
  `render3d/landdraw.h` (the game gives their look), the fog is `render3d/fog3d.h`, the map `ui/minimap.h`, the
  shadow and aim marker `landdraw_ground_quad` / `_marker`, the lock's brackets and lead ring `ui/reticle.h`.
  `land_noise` and `land_hash01` are gone: call `noise_wrap` and `hash_lattice01`.
- The README's media comes from the engine's `tools/capture_media.py` and `docs/media/shots.cfg` (with a made-up
  profile in `docs/media/profile/`), recorded from a `-DNEON_MEDIA=ON` Release build; `tools/capture_media.sh` is
  gone. The build has a new test, `neon_skimmer.shots`, that reads the shots file.
- This file is new: the README's "What's new" reads it.

## 0.1.0 (2026-11-29, alpha): the first Linux release
The first release: a tarball for 64-bit Linux (`neon-skimmer-0.1.0-linux-x86_64.tar.gz`, from the engine's release
tools, published by the game's release workflow for the tag `v0.1.0-alpha`), on Neon Kit 0.20.3. Five worlds on lands
of 256 x 256 tiles, each ending with a guardian; three craft and five weapons; seeders, hunters, growths, sites and
flak; the target lock; Classic, Assisted and Steady piloting; ENDLESS, CLASSIC, DAILY and a campaign of ten missions;
the game's own music and sounds; generated pictures as an option over the vectors.
