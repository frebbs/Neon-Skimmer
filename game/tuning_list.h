/* =============================================================================
 * game/tuning_list.h: the NAME, RANGE and MEANING of every gameplay number
 *
 * Part of the GAME MANIFEST (the lists a game supplies to the kit): the
 * game's OWN numbers. (The engine's numbers, the layout of its menus and
 * screens, are in core/tuning_kit_list.h with defaults; a game changes one
 * by giving it a value in data/tuning.cfg, without listing it here.)
 * The VALUES live in data/tuning.cfg: that file
 * is the one place to change them, for every build. At build time
 * tools/bake_tuning.py reads it and writes <build>/generated/tuning_values.h,
 * which is compiled into the game, so a Release build plays exactly what
 * the file says (and players can't change it afterwards). Debug builds can
 * also re-read the file while playing: F7.
 * The kit reads it as core/tuning.h.
 *
 * Each line here is one number:
 *     TF(name, min, max, "what it means")   a float (a decimal number)
 *     TI(name, min, max, "what it means")   an int  (a whole number)
 *     TFA(name, count, min, max, "what it means", "names of the columns")
 *     TIA(...)                               the same, ONE VALUE PER TYPE:
 *         a row of 'count' numbers, e.g. one per difficulty. In the file:
 *         difficulty_lives = 5 3 3 2   (the columns are named in the comment)
 *         The code reads tune.difficulty_lives[DIFFICULTY_HARD].
 * The code reads it as tune.name. Distances are in game units (the screen
 * is 1920 x 1080), times in seconds, speeds in units per second.
 * min and max are guard rails against typos in the file (the build stops
 * with a message), not design limits.
 *
 * Adding a number: a line here AND a "name = value" line in data/tuning.cfg
 * (the build tells you if one is missing).
 *
 * HOW IT WORKS (an "X-macro"): this file has no #pragma once on purpose. It
 * is #included several times, each time with TF and TI defined differently:
 * tuning.h turns every line into a struct field, tuning.c into a row of the
 * name/range table. One list, several uses.
 * ============================================================================= */

#ifndef TSECTION
#define TSECTION(title)
#endif
#ifndef TFA
#define TFA(name, count, lo, hi, doc, cols)
#endif
#ifndef TIA
#define TIA(name, count, lo, hi, doc, cols)
#endif

TSECTION("Game flow and scoring")
TF(wave_intro_time, 0.0f, 7.2f,
   "seconds of WAVE n / GET READY before the wave starts")
TI(combo_max, 1, 99,
   "highest combo multiplier (pod and head points are multiplied by it)")
TF(wave_clear_time, 0.0f, 10.0f,
   "seconds of WAVE CLEARED before the next wave")
TF(game_over_input_delay, 0.0f, 10.0f,
   "seconds of GAME OVER before FIRE plays again")

TSECTION("The player and its shots")
TF(player_speed, 0.0f, 3600.0f,
   "the ship's top speed, units per second")
TF(player_tilt_angle, 0.0f, 1.5f,
   "how far it leans at full sideways speed, radians")

TSECTION("The three craft (one column per craft)")
TFA(craft_thrust, 3, 0.1f, 4.0f, "x the engine's thrust, per craft", "skimmer kestrel hauler")
TFA(craft_fuel, 3, 0.1f, 4.0f, "x the tank (flight_fuel_max), per craft", "skimmer kestrel hauler")
TFA(craft_drag, 3, 0.1f, 4.0f, "x the air's drag (the pilot_drag row), per craft: below 1 it drifts further", "skimmer kestrel hauler")
TFA(craft_lean, 3, 0.1f, 4.0f, "x how quickly the lean follows the pilot (the pilot_attitude_ease row), per craft", "skimmer kestrel hauler")
TFA(craft_landing, 3, 0.1f, 4.0f, "x the landing limits (sink, drift, lean), per craft: above 1 more forgiving", "skimmer kestrel hauler")
TFA(craft_rack, 3, 0.1f, 4.0f, "x the most rounds each weapon holds (weapon_ammo_max), per craft", "skimmer kestrel hauler")
TFA(craft_draw_scale, 3, 0.1f, 4.0f, "x the drawn size, per craft", "skimmer kestrel hauler")
TIA(loadout_scatter, 3, 0, 999, "scatter rounds a new craft carries", "skimmer kestrel hauler")
TIA(loadout_lance, 3, 0, 999, "lance rounds a new craft carries", "skimmer kestrel hauler")
TIA(loadout_mortar, 3, 0, 999, "mortar rounds a new craft carries", "skimmer kestrel hauler")
TIA(loadout_seeker, 3, 0, 999, "seeker rounds a new craft carries", "skimmer kestrel hauler")
TI(ship_unlock_wave, 1, 999, "the sector whose start unlocks the Kestrel (its unlock text in game/ship.c names it too: the first of the DUNES)")

TSECTION("HUD layout")
TF(hud_large_scale, 0.0f, 5.0f,
   "HUD text scale with the LARGE HUD setting")
TF(hud_strip_height, 0.0f, 200.0f,
   "height of the dark strip behind the top HUD line, units")
TF(hud_strip_alpha, 0.0f, 1.0f,
   "how dark the HUD strip is")
TF(hud_message_size, 4.0f, 200.0f,
   "size of WAVE n / GAME OVER, units")

TSECTION("Backdrop and the vector look")
TF(grid_line_width, 0.0f, 6.0f,
   "width of the lattice lines, units")
TF(backdrop_mote_speed, 0.0f, 200.0f,
   "how fast the backdrop motes rise, units per second (x 0.4..1.4)")
TF(backdrop_mote_sway, 0.0f, 200.0f,
   "how far the motes sway sideways, units")
TF(backdrop_mote_size, 0.0f, 100.0f,
   "mote size, units (x 0.5..1.5)")
TF(backdrop_mote_alpha, 0.0f, 2.0f,
   "mote brightness")
TF(backdrop_mote_margin, 0.0f, 400.0f,
   "motes start and end this far outside the screen, units")
TF(backdrop_field_strength, 0.0f, 1.0f,
   "the backdrop behind the play field, x the menus' (1 = the same)")
TF(sky_brightness, 0.0f, 4.0f,
   "the sky's tint at the horizon, x the world's sky colour (0: a black sky)")
TF(sky_top, 0.0f, 1.0f,
   "the sky's tint at the top of the screen, as a share of the horizon's")
TF(sky_below, 0.0f, 3000.0f,
   "how far under the horizon the sky's glow reaches (behind the farthest land), units")
TF(firefly_size, 0.0f, 100.0f,
   "a backdrop firefly's glow size, units")
TF(firefly_alpha, 0.0f, 3.0f,
   "a firefly's brightness at the peak of its blink")
TF(firefly_wander, 0.0f, 400.0f,
   "how far a firefly wanders from its home spot, units")
TF(firefly_wander_speed, 0.0f, 5.0f,
   "how fast fireflies wander (radians per second of their wander loops)")
TF(firefly_blink_rate, 0.0f, 5.0f,
   "firefly blinks per second, on average")
TF(spore_fall_speed, 0.0f, 300.0f,
   "how fast the streams of falling spores come down, units per second")
TF(spore_stream_width, 0.0f, 400.0f,
   "how wide a stream of falling spores is, units")
TF(spore_size, 0.0f, 100.0f,
   "a falling spore's size, units")
TF(spore_alpha, 0.0f, 2.0f,
   "a falling spore's brightness")
TF(vector_line_width, 0.5f, 20.0f,
   "line width of the vector shapes (GRAPHICS = VECTORS), units")

TSECTION("The worlds (game/realms.def): one column each")
TI(realm_sectors, 1, 20,
   "sectors in each world before the next world")
TF(realm_intro_time, 0.0f, 10.0f,
   "seconds of a new world's name and its line before its first sector starts (later sectors: wave_intro_time)")
TFA(realm_wind, 5, 0.0f, 2000.0f,
    "the wind's push on a flying craft, units per second per second (its direction changes each sector)", "verdant dunes reef crags frost")
TFA(realm_blight_speed, 5, 0.0f, 10.0f,
    "x how fast the blight spreads", "verdant dunes reef crags frost")
TIA(realm_extra_sources, 5, 0, 32,
    "blight sources each sector of this world adds to the usual count", "verdant dunes reef crags frost")

TSECTION("Land (the columns: one per world)")
TF(land_tile_size, 10.0f, 2000.0f,
   "width of one land tile, units")
TFA(land_height_max, 5, 0.0f, 20000.0f,
    "height of the highest peak above 0, units", "verdant dunes reef crags frost")
TFA(land_sea_level, 5, 0.0f, 1.0f,
    "the sea: land below this share of land_height_max is flat sea, 0..1", "verdant dunes reef crags frost")
TIA(land_base_period, 5, 1, 128,
    "tiles between the coarsest noise points (the size of the hills); rounded down to a power of two", "verdant dunes reef crags frost")
TI(land_octaves, 1, 8,
   "how many layers of noise, from hills down to roughness")
TFA(land_roughness, 5, 0.0f, 1.0f,
    "how strong each finer layer of noise is, against the one before", "verdant dunes reef crags frost")
TFA(land_shape, 5, 0.1f, 5.0f,
    "above 1: wider valleys and sharper peaks; below 1: rounder hills", "verdant dunes reef crags frost")
TI(land_pad_radius, 1, 16,
   "half the width of the flat home pad, tiles")
TI(land_pad_ramp, 0, 16,
   "tiles round the pad over which the land eases to its height")
TF(land_pad_height, 0.0f, 5000.0f,
   "how high the pad sits above the sea, units")

TIA(land_outposts, 5, 0, 7,
    "how many outpost pads besides the home pad (safe places to land and refuel)", "verdant dunes reef crags frost")
TI(land_outpost_spacing, 4, 64,
   "tiles (each way) at least between two pads")

TSECTION("The view: camera and landscape drawing")
TF(view_follow_rate, 0.0f, 50.0f,
   "how fast the camera swings round behind the craft's travel, per second (0 = always faces north)")
TF(view_follow_min_speed, 0.0f, 10000.0f,
   "below this speed over the ground the camera does not turn, units per second")
TF(view_eye_back, 0.0f, 10000.0f,
   "how far behind (south of) the craft the camera is, units")
TF(view_eye_height, -5000.0f, 10000.0f,
   "how far above the craft the camera is, units")
TF(view_eye_clearance, 0.0f, 5000.0f,
   "the camera stays at least this high over the ground under it (it rises over hills behind the craft), units")
TF(view_pitch_degrees, -89.0f, 89.0f,
   "how far the camera looks down from level, degrees")
TF(view_fov_degrees, 10.0f, 170.0f,
   "the field of view across the screen, degrees")
TF(view_centre_y, 0.0f, 1.0f,
   "where the middle of the view is, as a share of the screen height from the top")
TF(view_near, 1.0f, 5000.0f,
   "points nearer than this along the view are not drawn, units")
TI(view_tiles_ahead, 1, 64,
   "tiles drawn round the camera each way (the reach of the view, with the fog)")
TF(view_fog_start, 0.0f, 2.0f,
   "where the fog begins, as a share of the distance drawn ahead")
TF(view_fog_end, 0.0f, 2.0f,
   "where the fog hides everything, as a share of the distance drawn ahead")
TF(land_line_width, 0.1f, 20.0f,
   "width of the tile outlines near the camera, units")
TF(land_line_brightness, 0.0f, 10.0f,
   "brightness of the tile outlines (above 1 glows)")
TF(land_fill_brightness, 0.0f, 1.0f,
   "brightness of the tile fills against their outlines")
TF(sea_line_brightness, 0.0f, 10.0f,
   "brightness of the sea outlines")
TF(sea_shimmer_speed, 0.0f, 20.0f,
   "speed of the light rolling across the sea, radians per second")

TSECTION("The blight, the shots and the score")
TF(blight_step_time, 0.05f, 10.0f,
   "seconds between two spreading steps of the blight")
TF(blight_spread_chance, 0.0f, 1.0f,
   "at a step, the chance a blighted tile passes it to a neighbour (wave 1, Normal)")
TF(blight_spread_gain, 0.0f, 10.0f,
   "x how much faster it spreads when the wave pressure is at its top (1 = twice)")
TI(blight_sources_base, 1, 64,
   "blight sources in wave 1")
TI(blight_sources_per_wave, 0, 16,
   "more sources each wave after the first")
TI(blight_sources_max, 1, 64,
   "the most sources a wave starts with")
TI(blight_source_distance, 0, 64,
   "tiles (each way) at least between the home pad and a source")
TI(blight_pad_margin, 0, 8,
   "tiles round every pad that the blight never takes")
TF(blight_lose_share, 0.01f, 1.0f,
   "the game is lost when the blight covers this share of the land")
TF(shot_speed, 0.0f, 10000.0f,
   "speed of a shot leaving the nose (the craft's own is added), units per second")
TF(shot_gravity, 0.0f, 10000.0f,
   "how hard gravity pulls a shot down, units per second per second")
TF(shot_life, 0.1f, 20.0f,
   "seconds a shot lasts if it hits nothing")
TF(shot_cooldown, 0.0f, 5.0f,
   "seconds between two shots with FIRE held")
TF(shot_muzzle, 0.0f, 1000.0f,
   "how far ahead of the craft's middle a shot starts, units")
TI(shot_clean_radius, 0, 8,
   "tiles (each way) round where a shot lands that it cleans")
TI(score_blight_tile, 0, 100000,
   "points for each blighted tile cleaned")
TI(score_tree_burned, 0, 100000,
   "points for a blighted tree burnt")
TI(wave_clear_bonus, 0, 1000000,
   "points for clearing a wave, times the wave number")

TSECTION("Pictures (assets/sprites/atlas.png)")
TF(land_texture_brightness, 0.0f, 4.0f,
   "brightness of the land's pictures (when the atlas is there)")
TF(land_line_textured, 0.0f, 4.0f,
   "the tile outlines' brightness over the pictures, as a share of the plain one (0: no grid)")
TF(tree_picture_scale, 0.1f, 5.0f,
   "a tree picture's height, times the tree's (the picture has its trunk and roots)")
TF(tree_picture_brightness, 0.0f, 4.0f,
   "brightness of the tree pictures")

TSECTION("Trees")
TF(tree_height, 1.0f, 5000.0f,
   "height of a tree of scale 1, units")
TFA(tree_kind_height, 6, 0.1f, 5.0f,
    "each kind's height, times tree_height", "spire orb cactus palm needle crystal")
TFA(tree_hit_radius, 6, 0.0f, 1000.0f,
    "how wide a tree is solid (to each side of its trunk) at scale 1, units", "spire orb cactus palm needle crystal")
TFA(tree_density, 5, 0.0f, 1.0f,
    "in the heart of a forest, the chance that a tile holds a tree", "verdant dunes reef crags frost")
TI(tree_forest_period, 1, 128,
   "tiles between the noise points that place the forests (their size)")
TF(tree_forest_edge, 0.0f, 1.0f,
   "forest noise below this is open ground, 0..1 (higher: fewer, smaller forests)")
TF(tree_max_slope, 0.0f, 10.0f,
   "no tree on a tile steeper than this (height change per unit across it)")
TF(tree_line_brightness, 0.0f, 10.0f,
   "brightness of the trees (above 1 glows)")
TFA(tree_other_share, 5, 0.0f, 1.0f,
    "the share of a world's trees of its other kind (orbs, dry spires, orbs, spires, frosted spires)", "verdant dunes reef crags frost")

TSECTION("The map")
TF(hud_map_size, 50.0f, 600.0f,
   "width and height of the map in the top right corner, units")
TF(hud_map_alpha, 0.0f, 1.0f,
   "how dark the map's background is, 0..1")

TSECTION("Flight")
TF(flight_gravity, 0.0f, 10000.0f,
   "how hard gravity pulls the craft down, units per second per second")
TF(flight_thrust, 0.0f, 20000.0f,
   "the full thrust of the engine, units per second per second (above gravity: it climbs)")
TF(flight_max_tilt_degrees, 0.0f, 89.0f,
   "the furthest the craft can lean, degrees")
TF(flight_clearance, 0.0f, 1000.0f,
   "height of the craft's middle above the ground when it rests on it, units")
TF(flight_ceiling, 0.0f, 100000.0f,
   "no flying higher than this height, units")
TF(flight_fuel_max, 1.0f, 100000.0f,
   "a full tank")
TF(flight_fuel_burn, 0.0f, 1000.0f,
   "fuel burnt per second at full thrust")
TF(flight_refuel_rate, 0.0f, 10000.0f,
   "fuel gained per second while resting on the home pad")
TF(flight_stick_lean, 0.0f, 1.0f,
   "the lean the move keys (W A S D) or the left stick held all the way give, as a share of the furthest")
TF(flight_half_thrust, 0.0f, 1.0f,
   "the gentle thrust (middle button, or DASH), as a share of the full")
TF(craft_respawn_time, 0.0f, 30.0f,
   "seconds after a crash before the next craft waits on the pad")
TF(craft_draw_size, 1.0f, 1000.0f,
   "drawn size of the craft, units of the world")

TSECTION("Enemies (game/enemies.h)")
TI(seeders_base, 0, 16, "seeders in the first sector")
TF(seeders_per_sector, 0.0f, 4.0f, "more seeders each sector after the first (rounded down)")
TI(seeders_max, 0, 12, "the most seeders a sector starts with")
TF(seeder_speed, 0.0f, 2000.0f, "how fast a seeder drifts, units per second")
TF(seeder_height, 0.0f, 2000.0f, "how high a seeder floats over the ground, units")
TF(seeder_wander, 0.0f, 20.0f, "how much a seeder's heading wanders, radians per second at most")
TF(seeder_seed_time, 0.1f, 60.0f, "seconds between a seeder's plantings of new blight")
TF(seeder_hit_radius, 1.0f, 1000.0f, "how near a shot must pass a seeder to bring it down, units")
TF(seeder_size, 1.0f, 1000.0f, "drawn size of a seeder, units")
TI(hunter_first_sector, 1, 99, "the first sector hunters come in")
TF(hunter_spawn_time, 0.5f, 300.0f, "seconds between hunters coming in (while fewer than the world allows)")
TF(hunter_spawn_distance, 100.0f, 10000.0f, "how far from the craft a hunter comes in, units")
TF(hunter_spawn_height, 0.0f, 3000.0f, "how far above the craft a hunter comes in, units")
TF(hunter_speed, 0.0f, 3000.0f, "a hunter's top speed, units per second")
TF(hunter_agility, 0.0f, 20.0f, "how quickly a hunter changes its velocity, per second")
TF(hunter_range, 0.0f, 5000.0f, "how far from the craft a hunter holds off, units")
TF(hunter_above, -1000.0f, 2000.0f, "how far above the craft a hunter holds, units")
TF(hunter_fire_range, 0.0f, 10000.0f, "a hunter fires when the craft is this near, units")
TF(hunter_fire_time, 0.1f, 60.0f, "seconds between a hunter's bolts in an attack run")
TI(hunter_burst, 1, 20, "bolts in a hunter's attack run")
TF(hunter_rest, 0.0f, 120.0f, "seconds a hunter pulls away between attack runs")
TF(hunter_hit_radius, 1.0f, 1000.0f, "how near a shot must pass a hunter to bring it down, units")
TF(hunter_size, 1.0f, 1000.0f, "drawn size of a hunter, units")
TF(bolt_speed, 1.0f, 10000.0f, "a hunter's bolt speed, units per second (slow enough to slip)")
TF(bolt_life, 0.1f, 30.0f, "seconds a bolt flies")
TF(bolt_hit_radius, 1.0f, 1000.0f, "how near a bolt must pass the craft to destroy it, units")
TI(score_seeder, 0, 100000, "points for a seeder brought down")
TI(score_hunter, 0, 100000, "points for a hunter brought down")
TF(lock_range, 0.0f, 20000.0f, "how far off an enemy can be targeted, units")
TFA(lock_cone_degrees, 4, 0.0f, 90.0f, "an enemy within this many degrees of where the guns point becomes the target (0: no lock)", "easy normal hard insane")
TFA(lock_time, 4, 0.0f, 10.0f, "seconds the target must stay in the cone to be locked", "easy normal hard insane")
TFA(lock_assist_degrees, 4, 0.0f, 45.0f, "with TARGET LOCK on AUTO, a locked shot is turned onto the target by up to this many degrees (0: never)", "easy normal hard insane")
TIA(realm_seeders, 5, 0, 16, "seeders this world adds to each sector's count", "verdant dunes reef crags frost")
TIA(realm_hunters, 5, 0, 8, "the most hunters at once in this world (from hunter_first_sector)", "verdant dunes reef crags frost")

TSECTION("Guardians (game/guardians.h): one column per world unless named")
TIA(guardian_hp, 5, 1, 9999, "a guardian's hit points on Normal", "verdant dunes reef crags frost")
TFA(guardian_hp_scale, 4, 0.1f, 10.0f, "x its hit points on each difficulty", "easy normal hard insane")
TF(guardian_round_gain, 0.0f, 10.0f, "x more hit points (as a share) each time round the five worlds")
TIA(guardian_damage, 5, 0, 999, "hit points one strike of each weapon takes (each scatter pellet, each seeker)", "pulse scatter lance mortar seeker")
TFA(guardian_size, 5, 1.0f, 3000.0f, "a guardian's drawn size, units", "verdant dunes reef crags frost")
TFA(guardian_hit_radius, 5, 1.0f, 3000.0f, "how near a shot must pass a guardian to strike it, units", "verdant dunes reef crags frost")
TFA(guardian_speed, 5, 0.0f, 5000.0f, "its top speed, units per second", "verdant dunes reef crags frost")
TFA(guardian_height, 5, -1000.0f, 5000.0f, "how high it keeps over the ground, units (the serpent: unused)", "verdant dunes reef crags frost")
TFA(guardian_range, 5, 0.0f, 10000.0f, "how far from the craft it keeps (the serpent: how far off it leaps from; the bastion: its nearest perch)", "verdant dunes reef crags frost")
TFA(guardian_fire_time, 5, 0.1f, 60.0f, "seconds between its attacks (the ram: unused, it fires after each charge)", "verdant dunes reef crags frost")
TIA(guardian_bolts, 5, 1, 32, "bolts in one of its attacks", "verdant dunes reef crags frost")
TFA(guardian_bolt_speed, 5, 1.0f, 10000.0f, "its bolts' speed, units per second", "verdant dunes reef crags frost")
TIA(guardian_score, 5, 0, 1000000, "points for bringing it down", "verdant dunes reef crags frost")
TF(guardian_arrive_time, 0.0f, 600.0f, "seconds into its sector it comes in, if the land is not clean before")
TF(guardian_intro_time, 0.0f, 20.0f, "seconds its name shows when it comes in")
TF(guardian_spawn_distance, 0.0f, 10000.0f, "how far from the craft it comes in, units")
TF(guardian_spawn_height, 0.0f, 5000.0f, "how far above the craft it comes in, units")
TF(guardian_contact, 0.0f, 2.0f, "the craft this near (x its hit radius) touches it: a crash")
TF(guardian_fan_degrees, 0.0f, 90.0f, "degrees between the bolts of a fan")
TF(guardian_fire_range, 0.0f, 20000.0f, "it attacks only with the craft this near, units")
TF(guardian_flash_time, 0.0f, 2.0f, "seconds it flashes white when struck")
TI(guardian_drops, 0, 8, "upgrade crates it leaves when it goes down")
TF(guardian_blast_size, 0.1f, 20.0f, "its explosion's size, x fx_explosion_size")
TF(guardian_orbit_rate, 0.0f, 10.0f, "how fast the hive, the ram and the mother go round the craft, radians per second")
TF(hive_grove_time, 0.1f, 120.0f, "seconds between the hive's groves (blight planted under it)")
TI(hive_grove_radius, 0, 8, "tiles round the hive a grove takes")
TF(hive_brood_time, 0.1f, 120.0f, "seconds between the hive's seeders")
TI(hive_brood_max, 0, 8, "the hive sends no more seeders while this many are alive")
TF(ram_circle_time, 0.0f, 60.0f, "seconds the ram wheels round the craft between charges")
TF(ram_rear_time, 0.0f, 10.0f, "seconds it rears (slows and turns: the warning) before a charge")
TF(ram_charge_speed, 0.0f, 10000.0f, "its charge's speed, units per second")
TF(ram_charge_time, 0.1f, 20.0f, "the longest a charge lasts, seconds")
TF(serpent_leap_time, 0.1f, 20.0f, "seconds the serpent's leap over the waves lasts")
TF(serpent_under_time, 0.1f, 20.0f, "seconds it stays under between leaps")
TF(serpent_peak, -1000.0f, 5000.0f, "how far above the craft the top of its leap is, units")
TF(serpent_offset, 0.0f, 5000.0f, "how far to the side of the craft its leap passes, units")
TF(serpent_depth, 0.0f, 3000.0f, "how deep under the ground or the sea it swims, units")
TF(serpent_segment_time, 0.01f, 2.0f, "seconds between its body's segments")
TF(serpent_body_radius, 0.0f, 1000.0f, "a body segment's reach to the craft (a crash) and its drawn size, units")
TF(bastion_perch_time, 0.1f, 60.0f, "seconds the bastion stays on a peak")
TF(bastion_far, 0.0f, 10000.0f, "its farthest perch from the craft, units")
TF(mother_brood_time, 0.1f, 120.0f, "seconds between the mother's shards (hunters)")
TI(mother_brood_max, 0, 8, "she sends no more shards while this many hunters are alive")

TSECTION("Weapons (game/arsenal.h): one column each")
TFA(weapon_cooldown, 5, 0.01f, 10.0f, "seconds between trigger pulls at level 1", "pulse scatter lance mortar seeker")
TIA(weapon_ammo_max, 5, 0, 999, "the most rounds carried", "pulse scatter lance mortar seeker")
TIA(weapon_crate_ammo, 5, 0, 999, "rounds in an ammo crate", "pulse scatter lance mortar seeker")
TF(weapon_level_rate, 0.1f, 1.0f, "x the time between trigger pulls for each level above the first")
TF(pulse_twin_gap, 0.0f, 200.0f, "how far apart the pulse's two shots leave at level 3, units")
TI(scatter_pellets, 1, 24, "pellets in a scatter burst at level 1 (two more each level)")
TF(scatter_spread_degrees, 0.0f, 45.0f, "how far the scatter's pellets spread from the aim, degrees")
TF(scatter_life, 0.1f, 10.0f, "seconds a scatter pellet flies")
TF(lance_range, 100.0f, 20000.0f, "how far the lance's beam reaches, units")
TF(lance_show_time, 0.01f, 2.0f, "seconds the beam stays on the screen")
TF(mortar_speed, 10.0f, 5000.0f, "a mortar shell's speed leaving the guns, units per second")
TI(mortar_radius, 0, 16, "tiles round the burst a mortar cleans at level 1 (one more each level)")
TF(mortar_blast, 0.0f, 3000.0f, "enemies this near a mortar's burst are caught, units")
TF(seeker_speed, 10.0f, 5000.0f, "a seeker's speed, units per second")
TF(seeker_turn, 0.0f, 20.0f, "how fast a seeker turns after its target, radians per second")
TF(seeker_life, 0.1f, 20.0f, "seconds a seeker flies")

TF(rack_slot, 10.0f, 200.0f, "a weapon slot's side on the HUD rack, units")
TF(rack_margin_y, 0.0f, 500.0f, "how far above the bottom edge the HUD rack sits, units")

TSECTION("Crates (game/pickups.h)")
TF(drop_seeder_chance, 0.0f, 1.0f, "the chance a downed seeder leaves an ammo crate")
TI(supply_per_outpost, 0, 4, "supply crates over each outpost pad at a sector's start")
TF(pickup_height, 0.0f, 2000.0f, "how high a crate floats over the ground, units")
TF(pickup_radius, 1.0f, 2000.0f, "how near the craft must come to collect a crate, units")
TF(pickup_reach_above, 0.0f, 5000.0f, "a crate is collected by a craft up to this far over it, units")
TF(pickup_life, 1.0f, 600.0f, "seconds a dropped crate lasts")
TF(pickup_size, 1.0f, 1000.0f, "drawn size of a crate, units")

TSECTION("3D effects (render3d/particle3d.h): looks only, never the rules")
TF(fx_explosion_size, 1.0f, 1000.0f,
   "an explosion's size (the craft, a burning tree: a little smaller), world units")
TI(fx_explosion_sparks, 0, 200,
   "sparks thrown out by an explosion")
TI(fx_crash_embers, 0, 100,
   "glowing embers that drift up from the craft's wreck")
TF(fx_crash_ember_size, 0.1f, 500.0f,
   "a wreck's ember's radius, world units (they rise the faster, the bigger)")
TI(fx_crash_smoke, 0, 40,
   "puffs of dark smoke that linger over the craft's wreck")
TF(fx_crash_smoke_life, 0.1f, 20.0f,
   "how long the wreck's longest smoke lasts, seconds")
TF(fx_exhaust_speed, 0.0f, 5000.0f,
   "how fast the exhaust leaves the engine, units per second")
TF(fx_exhaust_size, 0.1f, 500.0f,
   "an exhaust puff's radius at full thrust, world units")
TF(fx_mote_size, 0.1f, 500.0f,
   "a blight spore's radius when a shot cleans the blight, world units")
TI(fx_motes_max, 0, 100,
   "the most spores one shot's cleaning sends up")

TSECTION("Mouse-look and the aim")
TF(look_mouse_turn, 0.0f, 0.1f,
   "mouse-look: how far the camera turns per pixel the mouse moves sideways, radians")
TF(look_mouse_aim, 0.0f, 0.1f,
   "mouse-look: how far the aim tips per pixel the mouse moves up or down, radians")
TF(look_speed_slowest, 0.05f, 10.0f,
   "MOUSE SPEED at its lowest step, times the mouse-look rates above")
TF(look_speed_fastest, 0.05f, 10.0f,
   "MOUSE SPEED at its highest step, times the mouse-look rates above (the middle step should be 1)")
TF(look_stick_turn, 0.0f, 20.0f,
   "how fast the right stick turns the camera at full push, radians per second")
TF(look_stick_aim, 0.0f, 20.0f,
   "how fast the right stick tips the aim at full push, radians per second")
TF(aim_min_degrees, -45.0f, 89.0f,
   "the shallowest aim (the farthest), degrees below level")
TF(aim_max_degrees, -45.0f, 89.0f,
   "the steepest aim (the nearest), degrees below level")

TSECTION("The height hold and the guns' angle")
TI(hold_default, 0, 1,
   "1: every craft starts with the height hold on (E switches it); 0: off, the 1987 feel")
TF(hold_gain, 0.0f, 20.0f,
   "how strongly the hold steers towards its height: wanted climb per unit of height missing, per second")
TF(hold_response, 0.0f, 50.0f,
   "how quickly the hold reaches the climb it wants, per second")
TF(hold_max_climb, 0.0f, 5000.0f,
   "fastest climb the hold asks for, units per second")
TF(hold_max_sink, 0.0f, 5000.0f,
   "fastest sink the hold asks for, units per second")
TF(hold_land_sink, 0.0f, 1000.0f,
   "how fast the hold comes down to land at a height of 0, units per second (below the landing limits)")
TF(hold_change_rate, 0.0f, 5000.0f,
   "how fast the thrust buttons raise or lower the held height, units per second")
TF(hold_max_height, 0.0f, 10000.0f,
   "the highest height over the ground the hold keeps, units")
TF(shot_pitch_degrees, -45.0f, 89.0f,
   "the aim at the start of every flight, degrees below level")

TSECTION("Piloting options: one column each (game/flight.h)")
TFA(pilot_attitude_ease, 2, 0.0f, 100.0f,
    "how quickly the lean follows the pilot, per second (0 = at once)", "classic assisted")
TFA(pilot_drag, 2, 0.0f, 10.0f,
    "share of its speed the craft loses per second to the air", "classic assisted")
TFA(pilot_land_max_sink, 2, 0.0f, 10000.0f,
    "fastest descent that is still a landing, units per second", "classic assisted")
TFA(pilot_land_max_slide, 2, 0.0f, 10000.0f,
    "fastest speed across the ground that is still a landing, units per second", "classic assisted")
TFA(pilot_land_max_tilt, 2, 0.0f, 90.0f,
    "most lean that is still a landing, degrees", "classic assisted")
