/* =============================================================================
 * tests/test_enemies.c: the enemies and the target lock
 *
 * game/enemies.h (seeders and hunters, and the hunters' bolts) and
 * game/lock.h (the lock and its lead sight), in a World run headless.
 * 'static World': a World is big (the particle pool, the event queue), so it
 * lives in the program's static memory, not on the stack.
 * ============================================================================= */

#include "skimmer_test.h"
#include "systems/save.h"   /* the game settings list: GAME_SETTING_* */

/* ---- game/enemies.h and game/lock.h ------------------------------------- */

/* The enemies (game/enemies.h): seeders plant blight, hunters fire bolts
 * that destroy a craft that stays put, and one shot brings either down. */
static void test_enemies(void)
{
    static Land land;
    static Blight blight;
    land_generate(&land, 61, 0);
    blight_init(&blight, &land);
    Rng rng;
    rng_seed(&rng, 5, 1);
    static Enemies e;
    enemies_clear(&e);
    CHECK(enemies_spawn_seeders(&e, &land, &rng, 3) == 3 && enemies_alive(&e, ENEMY_SEEDER) == 3);
    /* The seeders plant new blight now and then. */
    EnemyReport report;
    int seeded = 0;
    for (int t = 0; t < (int)(tune.seeder_seed_time * 3.0f * (float)GAME_TICK_RATE); t++) {
        enemies_step(&e, &land, &blight, &rng, vec3(0.0f, 5000.0f, 0.0f), false, GAME_TICK_DT, &report);
        seeded += report.seeded;
    }
    CHECK(seeded > 0 && blight.grid.count == seeded);
    /* Each stays over the ground, inside the world. */
    for (int i = 0; i < ENEMY_MAX; i++) {
        const Enemy *n = &e.items[i];
        if (!n->active) continue;
        CHECK(n->pos.x >= 0.0f && n->pos.x < land_world_size() && n->pos.z >= 0.0f && n->pos.z < land_world_size());
        CHECK(n->pos.y > land_height_at(&land, n->pos.x, n->pos.z));
    }
    /* A shot passing a seeder brings it down; one far off does not. */
    const Vec3 s = e.items[0].pos;
    CHECK(enemies_hit_by(&e, vec3(s.x - 50.0f, s.y + 10.0f, s.z), vec3(s.x + 50.0f, s.y + 10.0f, s.z)) == 0);
    CHECK(enemies_hit_by(&e, vec3(s.x - 50.0f, s.y + 2000.0f, s.z), vec3(s.x + 50.0f, s.y + 2000.0f, s.z)) != 0);
    /* A hunter comes in, closes, and its bolts reach a craft that stays put. */
    enemies_clear(&e);
    const float mid = land_world_size() * 0.5f;
    const Vec3 craft = vec3(mid, land_height_at(&land, mid, mid) + 600.0f, mid);
    CHECK(enemies_spawn_hunter(&e, &land, &rng, craft) && enemies_alive(&e, ENEMY_HUNTER) == 1);
    bool hit = false;
    int fired = 0;
    for (int t = 0; t < GAME_TICK_RATE * 30 && !hit; t++) {
        enemies_step(&e, &land, &blight, &rng, craft, true, GAME_TICK_DT, &report);
        fired += report.fired;
        hit = report.craft_hit;
    }
    CHECK(fired > 0 && hit);
    /* The sector's end takes the hunters and bolts away. */
    enemies_end_attack(&e);
    CHECK(enemies_alive(&e, ENEMY_HUNTER) == 0);
    /* In a game: a shot at a seeder scores and says so. */
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 31, DIFFICULTY_NORMAL);
    to_playing(&w, &in);
    CHECK(enemies_alive(&w.enemies, ENEMY_SEEDER) == world_seeders(1));
    const Enemy *n = &w.enemies.items[0];
    shots_fire(w.shots, vec3_add(n->pos, vec3(-30.0f, 0.0f, 0.0f)), vec3(600.0f, 0.0f, 0.0f));
    const int score = w.score;
    run_ticks(&w, &in, 1);
    CHECK(saw_event(&w, EVT_ENEMY_DOWN, ENEMY_SEEDER) && w.score > score);
    CHECK(enemies_alive(&w.enemies, ENEMY_SEEDER) == world_seeders(1) - 1);
}

/* The target lock (game/lock.h): a solved shot meets a moving target; the
 * lock takes its time; the turn is limited; the setting turns it off. */
static void test_lock(void)
{
    /* A shot along the solution, falling as shots do, passes the target where it has moved to. */
    const Vec3 from = vec3(1000.0f, 800.0f, 1000.0f), carry = vec3(120.0f, 0.0f, 0.0f);
    const Vec3 target = vec3(1500.0f, 700.0f, 1900.0f), tv = vec3(-150.0f, 0.0f, 60.0f);
    Vec3 dir;
    CHECK(lock_solution(from, carry, target, tv, &dir));
    Vec3 p = from, v = vec3_add(carry, vec3_scale(dir, tune.shot_speed)), q = target;
    float closest = 1.0e9f;
    for (int t = 0; t < (int)(tune.shot_life * (float)GAME_TICK_RATE); t++) {
        v.y -= tune.shot_gravity * GAME_TICK_DT;
        p = vec3_add(p, vec3_scale(v, GAME_TICK_DT));
        q = vec3_add(q, vec3_scale(tv, GAME_TICK_DT));
        closest = SDL_min(closest, vec3_length(vec3_sub(p, q)));
    }
    CHECK(closest < tune.hunter_hit_radius * 0.5f);
    CHECK(!lock_solution(from, carry, vec3(1000.0f + tune.shot_speed * tune.shot_life * 2.0f, 800.0f, 1000.0f), tv, &dir));   /* out of reach */
    /* The lock: a hunter straight ahead becomes the target, locks after the time, and the shot turns onto it. */
    static Enemies e;
    enemies_clear(&e);
    enemies_spawn(&e, ENEMY_HUNTER, vec3(1000.0f, 800.0f, 2000.0f), 0.0f);
    Lock lock = { .target = -1 };
    const Vec3 gun = vec3_normalise(vec3(0.05f, 0.0f, 1.0f), vec3(0.0f, 0.0f, 1.0f));
    const float cone = 10.0f * SDL_PI_F / 180.0f, need = 0.5f;
    lock_update(&lock, &e, from, vec3(0.0f, 0.0f, 0.0f), gun, cone, need, GAME_TICK_DT);
    CHECK(lock.target == 0 && !lock.locked && lock.solved);
    CHECK(vec3_dot(lock_fire_direction(&lock, gun, 1.0f), gun) > 0.9999f);   /* not locked yet: the guns' own way */
    for (int t = 0; t < GAME_TICK_RATE; t++) lock_update(&lock, &e, from, vec3(0.0f, 0.0f, 0.0f), gun, cone, need, GAME_TICK_DT);
    CHECK(lock.locked);
    CHECK(vec3_dot(lock_fire_direction(&lock, gun, 0.3f), lock.aim) > 0.9999f);   /* locked: onto the target */
    CHECK(vec3_dot(lock_fire_direction(&lock, gun, 0.0f), gun) > 0.9999f);        /* no turn allowed (Insane) */
    /* Pointing away: no target, and the lock starts again. */
    lock_update(&lock, &e, from, vec3(0.0f, 0.0f, 0.0f), vec3(0.0f, 0.0f, -1.0f), cone, need, GAME_TICK_DT);
    CHECK(lock.target < 0 && !lock.locked);
    /* The setting: TARGET LOCK off leaves no target in a game. */
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 31, DIFFICULTY_NORMAL);
    int v2[GAME_SETTING_COUNT] = { 0 };
    v2[GAME_SETTING_MOUSE_SPEED] = save_game_setting_default(GAME_SETTING_MOUSE_SPEED);
    v2[GAME_SETTING_LOCK] = LOCK_OFF;
    skimmer_apply_settings(&w, v2);
    to_playing(&w, &in);
    for (int t = 0; t < GAME_TICK_RATE; t++) {
        w.cam_yaw = SDL_atan2f(w.enemies.items[0].pos.x - w.craft.pos.x, w.enemies.items[0].pos.z - w.craft.pos.z);
        run_ticks(&w, &in, 1);
    }
    CHECK(w.lock_mode == LOCK_OFF && w.lock.target < 0);
}

int main(void)
{
    printf("test_enemies\n");
    test_enemies();
    test_lock();
    return test_finish();
}
