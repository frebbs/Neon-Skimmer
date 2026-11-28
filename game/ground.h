/* =============================================================================
 * game/ground.h: the World's part of the things on the ground
 *
 * game/structures.h moves the growths, sites and turrets and reports what
 * happened; this file turns that into the game (as game/weapons.c does
 * for the arsenal): new seeders from the growths, a craft caught by a
 * burst or flying into a structure, the craft's shots, beams and mortar
 * bursts wearing structures down, points and events, sites lost and what
 * they cost, and what the ground adds to a sector's end.
 * Like world.c, a pure function of the World.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "game/world.h"

/* A sector's start (after its blight and seeders): the ground's pool
 * emptied, seeded for this sector, and its sites placed. */
void ground_sector_start(World *w);

/* One tick of the ground while the sector is played. True if the craft
 * was destroyed (a burst caught it, or it flew into a structure); the
 * World then crashes it. May end the game (every site lost, if
 * tune.site_all_lost_ends). */
bool ground_update(World *w, float dt);

/* The craft's shots in flight this tick that pass through a growth or a
 * turret wear it down (a mortar shell does not: it bursts beside it). */
void ground_shoot(World *w, float dt);

/* A mortar's burst at 'at': growths and turrets within tune.mortar_blast
 * take tune.mortar_structure_damage hits. */
void ground_burst(World *w, Vec3 at);

/* A beam from 'a' to 'b' (one step of a LANCE): true if it struck a
 * growth or a turret, wearing it down, with where in 'hit'. */
bool ground_beam(World *w, Vec3 a, Vec3 b, Vec3 *hit);

/* Takes 'damage' hits off structure 'n'; destroyed, it scores and bursts. */
void ground_damage(World *w, int n, float damage);

/* True while something on the ground keeps the sector from ending (a growth). */
bool ground_holds_sector(const World *w);

/* The sector's clear bonus 'bonus' as the sites leave it: a
 * tune.site_bonus_share less for each site lost, tune.score_site_saved
 * more for each one standing. */
int ground_sector_bonus(const World *w, int bonus);

/* The sector is over: the shells are gone. */
void ground_end_sector(World *w);

/* The dev cheat that clears a sector: the growths and turrets go too. */
void ground_cheat_clear(World *w);
