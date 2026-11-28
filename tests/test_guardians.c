/* =============================================================================
 * tests/test_guardians.c: each world's guardian (game/guardians.h)
 *
 * Which sectors have one, when it comes in, that the sector waits for it,
 * how each of the five moves and attacks, what strikes it (and what cannot
 * reach the serpent under the waves), the lock, the crash of a craft that
 * touches it, and what bringing it down gives. All headless, in a World.
 * 'static World': a World is big (the land, the particle pools), so it lives
 * in the program's static memory, not on the stack.
 * ============================================================================= */

#include "skimmer_test.h"
#include "game/realms.h"
#include "game/demo_bot.h"

/* A game at the last sector of world 'realm' (sector 3, 6, ...), playing. */
static void to_guardian_sector(World *w, Input *in, RealmId realm, Difficulty d)
{
    start_game(w, 77, d);
    for (int s = 1; s < ((int)realm + 1) * realm_sector_count(); s++) world_cheat_skip_wave(w);
    to_playing(w, in);
}

/* Cleans the land and downs the seeders, as a pilot would, without the cheat's beating of the guardian. */
static void clean_land(World *w)
{
    blight_clean(&w->blight, 0.0f, 0.0f, LAND_CELLS);
    for (int i = 0; i < ENEMY_MAX; i++) {
        if (w->enemies.items[i].kind == ENEMY_SEEDER) w->enemies.items[i].active = false;
    }
    for (int n = 0; n < w->trees.count; n++) {
        if (w->trees.items[n].blighted) w->trees.items[n].active = false;
    }
}

/* Runs ticks until the guardian has come in (cleaning the land makes it come at once). */
static Enemy *bring_in(World *w, Input *in)
{
    clean_land(w);
    run_ticks(w, in, 1);
    return w->guardian.state == GUARDIAN_FIGHTING ? &w->enemies.items[w->guardian.slot] : NULL;
}

/* Sectors 3, 6, 9, 12 and 15 have a guardian (each its world's), the others none; the words fit the font. */
static void test_which_sectors(void)
{
    static Guardian g;
    for (int s = 1; s <= 2 * REALM_COUNT * realm_sector_count(); s++) {
        guardian_sector_start(&g, s);
        CHECK((g.state == GUARDIAN_WAITING) == realm_last_sector(s));
        CHECK(g.realm == realm_of_sector(s));
        CHECK(guardian_allows_end(&g) == !realm_last_sector(s));
    }
    for (int r = 0; r < REALM_COUNT; r++) {
        CHECK(drawable(guardian_name((RealmId)r)) && drawable(guardian_line((RealmId)r)));
        const int sector = (r + 1) * realm_sector_count();
        CHECK(guardian_hit_points((RealmId)r, DIFFICULTY_EASY, sector) < guardian_hit_points((RealmId)r, DIFFICULTY_NORMAL, sector));
        CHECK(guardian_hit_points((RealmId)r, DIFFICULTY_NORMAL, sector) < guardian_hit_points((RealmId)r, DIFFICULTY_INSANE, sector));
        /* Round again: more hit points. */
        CHECK(guardian_hit_points((RealmId)r, DIFFICULTY_NORMAL, sector + REALM_COUNT * realm_sector_count()) > guardian_hit_points((RealmId)r, DIFFICULTY_NORMAL, sector));
    }
}

/* A sector with no guardian ends as soon as the land is clean. With one, the
 * clean land brings it in instead, the sector waits until it is down, and
 * bringing it down scores and says so. */
static void test_sector_waits(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 77, DIFFICULTY_NORMAL);
    to_playing(&w, &in);
    clean_land(&w);
    run_ticks(&w, &in, 1);
    CHECK(w.phase == PHASE_WAVE_CLEAR && w.guardian.state == GUARDIAN_NONE);

    to_guardian_sector(&w, &in, REALM_VERDANT, DIFFICULTY_NORMAL);
    CHECK(w.wave == realm_sector_count() && w.guardian.state == GUARDIAN_WAITING);
    clean_land(&w);
    run_ticks(&w, &in, 1);
    CHECK(saw_event(&w, EVT_GUARDIAN_IN, REALM_VERDANT));
    CHECK(w.phase == PHASE_PLAYING && w.guardian.state == GUARDIAN_FIGHTING);
    CHECK(enemies_alive(&w.enemies, ENEMY_GUARDIAN) == 1 && w.guardian.hp == guardian_hit_points(REALM_VERDANT, DIFFICULTY_NORMAL, w.wave));
    world_cheat_set_immortal(&w, true);
    for (int t = 0; t < GAME_TICK_RATE * 5; t++) {
        clean_land(&w);
        run_ticks(&w, &in, 1);
        CHECK(w.phase == PHASE_PLAYING);   /* the land is clean, but the guardian is not down */
    }
    /* Strikes take its hit points; the last brings it down. */
    const int hp = w.guardian.hp, score = w.score;
    CHECK(guardian_struck(&w, w.guardian.slot, WEAPON_PULSE) && w.guardian.hp == hp - tune.guardian_damage[WEAPON_PULSE]);
    CHECK(!guardian_struck(&w, (w.guardian.slot + 1) % ENEMY_MAX, WEAPON_PULSE));   /* not the guardian */
    bool down = false;
    for (int k = 0; k < 1000 && !down; k++) {
        events_clear(&w.events);
        guardian_struck(&w, w.guardian.slot, WEAPON_LANCE);
        down = saw_event(&w, EVT_GUARDIAN_DOWN, REALM_VERDANT);
    }
    CHECK(down && w.guardian.state == GUARDIAN_BEATEN && w.score > score);
    CHECK(enemies_alive(&w.enemies, ENEMY_GUARDIAN) == 0);
    int crates = 0;
    for (int i = 0; i < PICKUP_MAX; i++) crates += w.pickups.items[i].active && w.pickups.items[i].kind == PICKUP_UPGRADE;
    CHECK(crates >= tune.guardian_drops);
    clean_land(&w);
    run_ticks(&w, &in, 1);
    CHECK(w.phase == PHASE_WAVE_CLEAR);
}

/* If the land is not clean first, it comes in on its own after tune.guardian_arrive_time. */
static void test_arrives_in_time(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    to_guardian_sector(&w, &in, REALM_DUNES, DIFFICULTY_NORMAL);
    world_cheat_set_immortal(&w, true);
    run_ticks(&w, &in, (int)(tune.guardian_arrive_time * 0.5f * (float)GAME_TICK_RATE));
    CHECK(w.guardian.state == GUARDIAN_WAITING || w.phase != PHASE_PLAYING);
    run_ticks(&w, &in, (int)(tune.guardian_arrive_time * 0.5f * (float)GAME_TICK_RATE) + 2);
    CHECK(w.guardian.state == GUARDIAN_FIGHTING || w.phase != PHASE_PLAYING);
}

/* What one guardian did over a while of fighting. */
typedef struct Watch {
    int  bolts, seeded, hunters_in;
    bool hidden, shown, charged, perched, left_world;
} Watch;

static Watch watch(World *w, Input *in, int seconds)
{
    Watch s = { 0 };
    for (int t = 0; t < GAME_TICK_RATE * seconds && w->guardian.state == GUARDIAN_FIGHTING; t++) {
        run_ticks(w, in, 1);
        const Enemy *n = &w->enemies.items[w->guardian.slot];
        s.bolts += saw_event(w, EVT_BOLT_FIRED, -1);
        s.seeded += saw_event(w, EVT_BLIGHT_SEEDED, -1);
        s.hunters_in += saw_event(w, EVT_HUNTER_IN, -1);
        s.hidden |= n->hidden;
        s.shown |= !n->hidden;
        s.charged |= w->guardian.mode == GMODE_CHARGE;
        s.perched |= w->guardian.mode == GMODE_PERCH;
        s.left_world |= n->pos.x < 0.0f || n->pos.x >= land_world_size() || n->pos.z < 0.0f || n->pos.z >= land_world_size();
        if (w->guardian.realm != REALM_REEF) s.left_world |= n->pos.y < land_height_at(&w->land, n->pos.x, n->pos.z);
    }
    return s;
}

/* Each of the five moves and attacks its own way, inside the world, the same way every time from the same seed. */
static void test_each_guardian(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    for (int r = 0; r < REALM_COUNT; r++) {
        to_guardian_sector(&w, &in, (RealmId)r, DIFFICULTY_NORMAL);
        world_cheat_set_immortal(&w, true);
        const Enemy *n = bring_in(&w, &in);
        CHECK(n != NULL && w.guardian.realm == (RealmId)r);
        if (n == NULL) continue;
        const Watch s = watch(&w, &in, 40);
        CHECK(w.guardian.state == GUARDIAN_FIGHTING);
        CHECK(s.bolts > 0 && !s.left_world);
        if (r == REALM_VERDANT) CHECK(s.seeded > 0);
        if (r == REALM_DUNES) CHECK(s.charged);
        if (r == REALM_REEF) CHECK(s.hidden && s.shown);
        if (r != REALM_REEF) CHECK(!s.hidden);
        if (r == REALM_CRAGS) CHECK(s.perched);
        if (r == REALM_FROST) CHECK(s.hunters_in > 0);
        /* The same again from the same seed: the same place. */
        const Vec3 at = n->pos;
        static World again;
        to_guardian_sector(&again, &in, (RealmId)r, DIFFICULTY_NORMAL);
        world_cheat_set_immortal(&again, true);
        bring_in(&again, &in);
        watch(&again, &in, 40);
        CHECK(vec3_length(vec3_sub(again.enemies.items[again.guardian.slot].pos, at)) < 0.01f);
    }
}

/* Shots, the lance and the mortar strike it for their damage; nothing
 * reaches the serpent under the waves; the lock takes it, but not under. */
static void test_strikes_and_lock(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    to_guardian_sector(&w, &in, REALM_CRAGS, DIFFICULTY_NORMAL);
    world_cheat_set_immortal(&w, true);
    Enemy *n = bring_in(&w, &in);
    CHECK(n != NULL);
    if (n == NULL) return;
    /* A pulse shot through it. */
    int hp = w.guardian.hp;
    shots_fire(w.shots, vec3_add(n->pos, vec3(-40.0f, 0.0f, 0.0f)), vec3(600.0f, 0.0f, 0.0f));
    run_ticks(&w, &in, 1);
    CHECK(w.guardian.hp == hp - tune.guardian_damage[WEAPON_PULSE] && w.guardian.state == GUARDIAN_FIGHTING);
    CHECK(saw_event(&w, EVT_GUARDIAN_HIT, w.guardian.hp));
    /* The lock: guns pointed at it from the craft make it the target. */
    Lock lock = { .target = -1 };
    const Vec3 from = vec3_add(n->pos, vec3(0.0f, 0.0f, -1200.0f));
    for (int t = 0; t < GAME_TICK_RATE; t++) lock_update(&lock, &w.enemies, from, vec3(0.0f, 0.0f, 0.0f), vec3(0.0f, 0.0f, 1.0f), 0.2f, 0.3f, GAME_TICK_DT);
    CHECK(lock.target == w.guardian.slot && lock.locked);
    /* Hidden: no lock, no shot, no damage. */
    n->hidden = true;
    lock_update(&lock, &w.enemies, from, vec3(0.0f, 0.0f, 0.0f), vec3(0.0f, 0.0f, 1.0f), 0.2f, 0.3f, GAME_TICK_DT);
    CHECK(lock.target != w.guardian.slot);
    CHECK(enemies_hit_by(&w.enemies, vec3_add(n->pos, vec3(-40.0f, 0.0f, 0.0f)), vec3_add(n->pos, vec3(40.0f, 0.0f, 0.0f))) != w.guardian.slot);
    hp = w.guardian.hp;
    CHECK(guardian_struck(&w, w.guardian.slot, WEAPON_MORTAR) && w.guardian.hp == hp);
    n->hidden = false;
    CHECK(guardian_struck(&w, w.guardian.slot, WEAPON_MORTAR) && w.guardian.hp == hp - tune.guardian_damage[WEAPON_MORTAR]);
    /* Its hit reach is its own, bigger than a hunter's. */
    const float off = tune.guardian_hit_radius[REALM_CRAGS] * 0.9f;
    CHECK(off > tune.hunter_hit_radius);
    CHECK(enemies_hit_by(&w.enemies, vec3_add(n->pos, vec3(-40.0f, off, 0.0f)), vec3_add(n->pos, vec3(40.0f, off, 0.0f))) == w.guardian.slot);
}

/* Flying into it is a crash (the ram, which comes down to the ground). */
static void test_contact(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    to_guardian_sector(&w, &in, REALM_DUNES, DIFFICULTY_NORMAL);
    Enemy *n = bring_in(&w, &in);
    CHECK(n != NULL);
    if (n == NULL) return;
    const int lives = w.lives;
    bool hit = false;
    for (int t = 0; t < 3 && !hit; t++) {
        n->pos = n->prev_pos = w.craft.pos;
        run_ticks(&w, &in, 1);
        hit = saw_event(&w, EVT_PLAYER_HIT, -1);
    }
    if (!hit) fprintf(stderr, "contact: alive %d phase %d dist %f state %d hidden %d\n", w.alive, w.phase, vec3_length(vec3_sub(n->pos, w.craft.pos)), w.guardian.state, n->hidden);
    CHECK(hit && w.lives == lives - 1);
}

/* The demo bot (game/demo_bot.c) fights each guardian like a hunter and
 * slips its charges: on Normal it brings each of the five down, losing few
 * craft (a probe of three seeds: 8 to 170 seconds, 0 to 2 craft). */
static void test_bot_beats_them(void)
{
    static World w;
    Input in;
    for (int r = 0; r < REALM_COUNT; r++) {
        GameSetup setup = { .mode = MODE_ENDLESS, .difficulty = DIFFICULTY_NORMAL, .seed = 31, .demo = true, .infinite_lives = true };
        world_start(&w, &setup);
        for (int s = 1; s < (r + 1) * realm_sector_count(); s++) world_cheat_skip_wave(&w);
        memset(&in, 0, sizeof in);
        int crashes = 0;
        bool down = false;
        for (int t = 0; t < GAME_TICK_RATE * 220 && !down; t++) {
            if (w.phase == PHASE_PLAYING && w.guardian.state == GUARDIAN_WAITING) clean_land(&w);   /* straight to the fight */
            demo_bot_input(&w, &in, (Uint64)t);
            world_update(&w, &in, GAME_TICK_DT);
            crashes += saw_event(&w, EVT_PLAYER_HIT, -1);
            down = saw_event(&w, EVT_GUARDIAN_DOWN, r);
        }
        if (!down || crashes > 3) fprintf(stderr, "bot against %s: down %d, %d craft lost\n", guardian_name((RealmId)r), down, crashes);
        CHECK(down && crashes <= 3);
    }
}

int main(void)
{
    printf("test_guardians\n");
    test_which_sectors();
    test_sector_waits();
    test_arrives_in_time();
    test_each_guardian();
    test_strikes_and_lock();
    test_contact();
    test_bot_beats_them();
    return test_finish();
}
