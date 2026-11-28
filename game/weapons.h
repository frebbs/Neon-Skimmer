/* =============================================================================
 * game/weapons.h: firing the five weapons, their shots, and crates
 *
 * The World's use of game/arsenal.h and game/pickups.h (game/weapons.c).
 * ============================================================================= */
#pragma once

#include "game/world.h"

/* The weapon keys, NEXT / PREVIOUS and the wheel: the one in hand. */
void weapons_choose(World *w, const Input *in);

/* FIRE held and the guns ready: one pull of the trigger of the weapon in hand. */
void weapons_fire(World *w, const Input *in, float dt);

/* The shots in flight: seekers steer, hits on enemies, the ground and trees. */
void weapons_update_shots(World *w, float dt);

/* An enemy brought down: its explosion, points, event and the crate it may leave. */
void weapons_enemy_down(World *w, int index);

/* A new sector's supply crates over the outposts. */
void weapons_sector_start(World *w);

/* The crates: they float and expire; the craft collects the one it touches. */
void weapons_update_pickups(World *w, float dt);

/* A weapon's colour (its crates, its slot on the rack, its effects). */
Color weapon_color(WeaponId weapon);
