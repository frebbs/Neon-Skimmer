/* =============================================================================
 * tests/test_arsenal.c: the weapons, their ammo and upgrades, and the crates
 *
 * game/arsenal.h (the rack's rules), game/pickups.h (the crates) and
 * game/weapons.c (firing them in a World), run headless like the rest.
 * 'static World': a World is big, so it lives in static memory.
 * ============================================================================= */

#include "test_common.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"
#include "game/weapons.h"

static void press(Input *in, Action a)
{
    in->down[a] = in->pressed[a] = true;
}

/* One tick with the input as set (run_ticks would clear it). */
static void tick(World *w, Input *in)
{
    world_update(w, in, GAME_TICK_DT);
}

static void release_all(Input *in)
{
    SDL_memset(in, 0, sizeof *in);
}

/* The rack's rules: ready only with ammo, cycling past empty ones, an empty weapon gives way to the pulse. */
static void test_rack(void)
{
    Arsenal a;
    arsenal_init(&a, SHIP_BALANCED);
    CHECK(a.selected == WEAPON_PULSE && arsenal_ready(&a, WEAPON_PULSE));
    for (int w = 1; w < WEAPON_COUNT; w++) CHECK(a.level[w] == 1 && a.ammo[w] == SDL_min(ship_def(SHIP_BALANCED)->loadout[w], arsenal_capacity(&a, (WeaponId)w)));
    a.ammo[WEAPON_LANCE] = 0;
    CHECK(!arsenal_select(&a, WEAPON_LANCE) && a.selected == WEAPON_PULSE);
    a.ammo[WEAPON_SCATTER] = 2;
    arsenal_cycle(&a, +1);
    CHECK(a.selected == WEAPON_SCATTER);                 /* the next READY one */
    a.ammo[WEAPON_MORTAR] = 0;
    a.ammo[WEAPON_SEEKER] = 0;
    arsenal_cycle(&a, +1);
    CHECK(a.selected == WEAPON_PULSE);                   /* past the empty three, round to the pulse */
    arsenal_cycle(&a, -1);
    CHECK(a.selected == WEAPON_SCATTER);
    CHECK(!arsenal_spend(&a) && a.ammo[WEAPON_SCATTER] == 1);
    CHECK(arsenal_spend(&a) && a.ammo[WEAPON_SCATTER] == 0 && a.selected == WEAPON_PULSE);   /* empty: the pulse again */
    CHECK(!arsenal_spend(&a));                           /* the pulse never runs out */
    CHECK(arsenal_add_ammo(&a, WEAPON_SCATTER, 100000) == arsenal_capacity(&a, WEAPON_SCATTER));
    CHECK(arsenal_add_ammo(&a, WEAPON_PULSE, 10) == 0);
    const float slow = arsenal_cooldown(&a, WEAPON_PULSE);
    CHECK(arsenal_upgrade(&a, WEAPON_PULSE) && arsenal_upgrade(&a, WEAPON_PULSE) && !arsenal_upgrade(&a, WEAPON_PULSE));
    CHECK(a.level[WEAPON_PULSE] == WEAPON_LEVEL_MAX && arsenal_cooldown(&a, WEAPON_PULSE) < slow);
    CHECK(SDL_strcmp(weapon_name(WEAPON_LANCE), "LANCE") == 0);
}

/* The crates: they settle at their height, the craft collects the near one, a dropped one expires. */
static void test_crates(void)
{
    static Land land;
    land_generate(&land, 9, 0);
    static Pickups p;
    pickups_clear(&p);
    const Vec3 at = vec3(3000.0f, land_height_at(&land, 3000.0f, 3000.0f) + 600.0f, 3000.0f);
    CHECK(pickups_drop(&p, PICKUP_AMMO, WEAPON_MORTAR, at, false));
    CHECK(pickups_drop(&p, PICKUP_UPGRADE, WEAPON_LANCE, vec3(5000.0f, 900.0f, 5000.0f), true));
    for (int t = 0; t < GAME_TICK_RATE * 5; t++) pickups_step(&p, &land, GAME_TICK_DT);
    CHECK(SDL_fabsf(p.items[0].pos.y - (land_height_at(&land, 3000.0f, 3000.0f) + tune.pickup_height)) < 5.0f);
    CHECK(pickups_touching(&p, p.items[0].pos) == 0);
    CHECK(pickups_touching(&p, vec3_add(p.items[0].pos, vec3(tune.pickup_radius * 2.0f, 0.0f, 0.0f))) < 0);
    for (int t = 0; t < (int)(tune.pickup_life * (float)GAME_TICK_RATE); t++) pickups_step(&p, &land, GAME_TICK_DT);
    CHECK(!p.items[0].active && p.items[1].active);      /* a dropped crate expires; a supply crate lasts */
}

/* In a game: choosing, firing each weapon and what it does. */
static void test_firing(void)
{
    static World w;
    Input in;
    release_all(&in);
    start_game(&w, 41, DIFFICULTY_NORMAL);
    run_ticks(&w, &in, (int)(world_intro_time(&w) * (float)GAME_TICK_RATE) + 2);
    w.lock_mode = LOCK_OFF;
    w.craft.pos.y += 600.0f;   /* up in the air, the guns level: nothing lands at once */
    w.craft.landed = false;
    w.aim_pitch = 0.0f;
    w.hold_on = false;
    /* The number keys choose (only weapons with ammo). */
    w.arsenal.ammo[WEAPON_SCATTER] = 5;
    press(&in, ACTION_WEAPON_2);
    tick(&w, &in);
    CHECK(w.arsenal.selected == WEAPON_SCATTER && saw_event(&w, EVT_WEAPON_SWITCH, WEAPON_SCATTER));
    /* NEXT / PREVIOUS (the wheel's notches are bound to them) step through them. */
    release_all(&in);
    press(&in, ACTION_PREV_WEAPON);
    tick(&w, &in);
    CHECK(w.arsenal.selected == WEAPON_PULSE);
    release_all(&in);
    press(&in, ACTION_NEXT_WEAPON);
    tick(&w, &in);
    CHECK(w.arsenal.selected == WEAPON_SCATTER);
    CHECK(input_default_mouse(ACTION_NEXT_WEAPON) == INPUT_MOUSE_WHEEL_DOWN && input_default_mouse(ACTION_PREV_WEAPON) == INPUT_MOUSE_WHEEL_UP);
    /* SCATTER: one round, a burst of pellets. */
    release_all(&in);
    press(&in, ACTION_FIRE);
    const int before = shots_flying(w.shots);
    tick(&w, &in);
    CHECK(w.arsenal.ammo[WEAPON_SCATTER] == 4 && shots_flying(w.shots) - before >= tune.scatter_pellets);
    CHECK(saw_event(&w, EVT_SHOT_FIRED, WEAPON_SCATTER));
    /* The last round: the pulse takes over, and says so. */
    w.arsenal.ammo[WEAPON_SCATTER] = 1;
    w.fire_cooldown = 0.0f;
    tick(&w, &in);
    CHECK(w.arsenal.selected == WEAPON_PULSE && saw_event(&w, EVT_WEAPON_EMPTY, WEAPON_SCATTER));
    /* LANCE: a hunter straight ahead on the guns' line goes down at once. */
    release_all(&in);
    enemies_clear(&w.enemies);
    const Vec3 gun = world_gun_direction(w.cam_yaw, w.aim_pitch);
    enemies_spawn(&w.enemies, ENEMY_HUNTER, vec3_add(w.craft.pos, vec3_scale(gun, 900.0f)), 0.0f);
    w.enemies.items[0].rest = 100.0f;   /* holding still enough for the test: pulling away, well off */
    w.arsenal.ammo[WEAPON_LANCE] = 3;
    arsenal_select(&w.arsenal, WEAPON_LANCE);
    w.fire_cooldown = 0.0f;
    press(&in, ACTION_FIRE);
    tick(&w, &in);
    CHECK(saw_event(&w, EVT_ENEMY_DOWN, ENEMY_HUNTER) && w.beam_time > 0.0f && w.arsenal.ammo[WEAPON_LANCE] == 2);
}

/* The MORTAR's burst cleans a wide circle; the SEEKER turns after its target. */
static void test_heavy(void)
{
    static World w;
    Input in;
    release_all(&in);
    start_game(&w, 43, DIFFICULTY_NORMAL);
    run_ticks(&w, &in, (int)(world_intro_time(&w) * (float)GAME_TICK_RATE) + 2);
    enemies_clear(&w.enemies);
    /* A mortar shell dropped onto a patch of blight. */
    const float tile = tune.land_tile_size;
    const int ci = w.land.map.pads_i[0] + 20, cj = w.land.map.pads_j[0] + 20;
    int planted = 0;
    for (int dj = -1; dj <= 1; dj++) {
        for (int di = -1; di <= 1; di++) planted += spread_take(&w.blight.grid, land_wrap(ci + di), land_wrap(cj + dj));
    }
    const float x = ((float)ci + 0.5f) * tile, z = ((float)cj + 0.5f) * tile;
    shots_fire_weapon(w.shots, vec3(x, land_height_at(&w.land, x, z) + 30.0f, z), vec3(0.0f, -400.0f, 0.0f), WEAPON_MORTAR, 2.0f, -1);
    bool burst = false;
    for (int t = 0; t < 30 && !burst; t++) {
        run_ticks(&w, &in, 1);
        burst = saw_event(&w, EVT_MORTAR_BURST, -1);
    }
    CHECK(burst);
    int left = 0;
    for (int dj = -1; dj <= 1; dj++) {
        for (int di = -1; di <= 1; di++) left += spread_taken(&w.blight.grid, land_wrap(ci + di), land_wrap(cj + dj));
    }
    CHECK(planted > 0 && left == 0);
    /* A seeker fired away from a hunter turns and finds it. */
    const Vec3 from = vec3_add(w.craft.pos, vec3(0.0f, 300.0f, 0.0f));
    enemies_spawn(&w.enemies, ENEMY_HUNTER, vec3_add(from, vec3(800.0f, 0.0f, 0.0f)), 0.0f);
    w.enemies.items[0].rest = 100.0f;
    shots_fire_weapon(w.shots, from, vec3(0.0f, 0.0f, tune.seeker_speed), WEAPON_SEEKER, tune.seeker_life, 0);
    bool down = false;
    for (int t = 0; t < (int)(tune.seeker_life * (float)GAME_TICK_RATE) && !down; t++) {
        run_ticks(&w, &in, 1);
        down = saw_event(&w, EVT_ENEMY_DOWN, ENEMY_HUNTER);
    }
    CHECK(down);
}

/* Crates in a game: supply over the outposts; ammo and upgrades collected by flying through them. */
static void test_collect(void)
{
    static World w;
    Input in;
    release_all(&in);
    start_game(&w, 47, DIFFICULTY_NORMAL);
    int supply = 0;
    for (int i = 0; i < PICKUP_MAX; i++) supply += w.pickups.items[i].active;
    CHECK(supply == (w.land.map.pad_count - 1) * tune.supply_per_outpost);
    run_ticks(&w, &in, (int)(world_intro_time(&w) * (float)GAME_TICK_RATE) + 2);
    pickups_clear(&w.pickups);
    pickups_drop(&w.pickups, PICKUP_AMMO, WEAPON_SEEKER, w.craft.pos, false);
    const int ammo = w.arsenal.ammo[WEAPON_SEEKER];
    run_ticks(&w, &in, 1);
    CHECK(saw_event(&w, EVT_WEAPON_PICKUP, WEAPON_SEEKER));
    CHECK(w.arsenal.ammo[WEAPON_SEEKER] == SDL_min(ammo + tune.weapon_crate_ammo[WEAPON_SEEKER], arsenal_capacity(&w.arsenal, WEAPON_SEEKER)));
    pickups_drop(&w.pickups, PICKUP_UPGRADE, WEAPON_MORTAR, w.craft.pos, false);
    run_ticks(&w, &in, 1);
    CHECK(saw_event(&w, EVT_WEAPON_UPGRADE, WEAPON_MORTAR) && w.arsenal.level[WEAPON_MORTAR] == 2);
    /* A downed hunter leaves an upgrade crate. */
    pickups_clear(&w.pickups);
    enemies_spawn(&w.enemies, ENEMY_HUNTER, vec3_add(w.craft.pos, vec3(2000.0f, 0.0f, 0.0f)), 0.0f);
    int hunter = -1;
    for (int i = 0; i < ENEMY_MAX; i++) if (w.enemies.items[i].active && w.enemies.items[i].kind == ENEMY_HUNTER) hunter = i;
    weapons_enemy_down(&w, hunter);
    int upgrades = 0;
    for (int i = 0; i < PICKUP_MAX; i++) upgrades += w.pickups.items[i].active && w.pickups.items[i].kind == PICKUP_UPGRADE;
    CHECK(upgrades == 1);
}

/* Each craft its own loadout, rack and handling. */
static void test_craft(void)
{
    for (int s = 0; s < SHIP_COUNT; s++) {
        Arsenal a;
        arsenal_init(&a, (ShipType)s);
        const ShipDef *d = ship_def((ShipType)s);
        for (int w = 1; w < WEAPON_COUNT; w++) CHECK(a.ammo[w] == SDL_min(d->loadout[w], arsenal_capacity(&a, (WeaponId)w)));
        CHECK(arsenal_capacity(&a, WEAPON_MORTAR) == (int)((float)tune.weapon_ammo_max[WEAPON_MORTAR] * d->rack + 0.5f));
        static World w;
        GameSetup setup = { .mode = MODE_ENDLESS, .seed = 3, .ship = (ShipType)s };
        world_start(&w, &setup);
        CHECK(w.craft.thrust_k == d->thrust && w.craft.fuel == tune.flight_fuel_max * d->fuel && w.craft.landing_k == d->landing);
    }
    /* The light craft climbs faster than the heavy one on the same thrust. */
    static World light, heavy;
    GameSetup a = { .mode = MODE_ENDLESS, .seed = 3, .ship = SHIP_FAST }, b = { .mode = MODE_ENDLESS, .seed = 3, .ship = SHIP_HEAVY };
    world_start(&light, &a);
    world_start(&heavy, &b);
    const FlightInput up = { .attitude = { 0.0f, 0.0f }, .throttle = 1.0f };
    for (int t = 0; t < GAME_TICK_RATE; t++) {
        flight_step(&light.craft, &light.land, &up, PILOTING_CLASSIC, false, GAME_TICK_DT);
        flight_step(&heavy.craft, &heavy.land, &up, PILOTING_CLASSIC, false, GAME_TICK_DT);
    }
    CHECK(light.craft.pos.y > heavy.craft.pos.y);
    /* The Hauler: opened by an achievement (hunters over every game), never by one event. */
    const GameEvent down = { .type = EVT_ENEMY_DOWN, .value = ENEMY_HUNTER };
    CHECK(!ship_unlocked_by(SHIP_HEAVY, &down) && SDL_strcmp(skimmer_ship_achievement(SHIP_HEAVY), "hunter_ace") == 0);
    CHECK(skimmer_ship_achievement(SHIP_BALANCED) == NULL && skimmer_ship_achievement(SHIP_FAST) == NULL);
}

int main(void)
{
    printf("test_arsenal\n");
    test_rack();
    test_craft();
    test_crates();
    test_firing();
    test_heavy();
    test_collect();
    return test_finish();
}
