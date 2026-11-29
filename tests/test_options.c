/* =============================================================================
 * tests/test_options.c: the player's options: Steady piloting, the score's
 * mark, and the target lock for every weapon
 *
 * game/flight.h's third piloting option (it levels itself, and the gentle
 * thrust holds its height), the mark a helped run leaves on the high-score
 * table (game/options.c), and game/lock.h's solution for each weapon (the
 * mortar's slower shell, the scatter's pellets, the lance and the seekers
 * straight), all run headless. 'static World' and 'static Land': both are
 * big, so they live in the program's static memory, not on the stack.
 * ============================================================================= */

#include "skimmer_test.h"
#include "systems/save.h"   /* the game settings list: GAME_SETTING_* */

/* Steps the craft 'ticks' times with the same input; the last outcome. */
static FlightOutcome fly(Craft *c, const Land *land, FlightInput in, Piloting p, int ticks)
{
    FlightOutcome o = FLIGHT_FLYING;
    for (int t = 0; t < ticks; t++) o = flight_step(c, land, &in, p, false, GAME_TICK_DT);
    return o;
}

/* A craft high over the home pad, level, fuelled, drifting at 'drift' (x east, z north). */
static void drifting(Craft *c, const Land *land, Vec3 drift)
{
    flight_place(c, land, (float)land->map.pads_i[0] * tune.land_tile_size, (float)land->map.pads_j[0] * tune.land_tile_size);
    c->landed = false;
    c->pos.y = c->prev_pos.y = c->pos.y + 2500.0f;
    c->vel = drift;
}

static float drift_of(const Craft *c)
{
    return SDL_sqrtf(c->vel.x * c->vel.x + c->vel.z * c->vel.z);
}

/* ---- Steady piloting ------------------------------------------------------- */

/* Let go with the engine burning, Steady leans against its drift and stops;
 * Classic and Assisted keep drifting (the same code, a brake of 0). */
static void test_steady_levels(void)
{
    static Land land;
    land_generate(&land, 31, 0);
    const FlightInput hover = { { 0.0f, 0.0f }, tune.flight_gravity / tune.flight_thrust, false };
    Craft c;
    for (int p = 0; p < PILOTING_COUNT; p++) {
        drifting(&c, &land, vec3(220.0f, 0.0f, -120.0f));
        fly(&c, &land, hover, (Piloting)p, GAME_TICK_RATE * 4);
        if (p == PILOTING_STEADY) CHECK(drift_of(&c) < 15.0f);
        else CHECK(drift_of(&c) > 20.0f);
    }
    /* Its lean while braking stays inside the most it may take, and inside the landing limit. */
    drifting(&c, &land, vec3(600.0f, 0.0f, 0.0f));
    float most = 0.0f;
    for (int t = 0; t < GAME_TICK_RATE * 2; t++) {
        flight_step(&c, &land, &hover, PILOTING_STEADY, false, GAME_TICK_DT);
        most = SDL_max(most, vec2_length(c.attitude));
        CHECK(c.attitude.x <= 0.0f);   /* leant west, against the drift east */
    }
    CHECK(most <= tune.pilot_level_max_lean[PILOTING_STEADY] + 0.001f && most > 0.0f);
    CHECK(tune.pilot_level_max_lean[PILOTING_STEADY] * tune.flight_max_tilt_degrees <= tune.pilot_land_max_tilt[PILOTING_STEADY]);
    /* Engine off: no lean is asked for (a falling craft is not tipped over). */
    drifting(&c, &land, vec3(300.0f, 0.0f, 0.0f));
    const FlightInput nothing = { { 0.0f, 0.0f }, 0.0f, false };
    fly(&c, &land, nothing, PILOTING_STEADY, GAME_TICK_RATE);
    CHECK(vec2_length(c.attitude) < 0.0001f);
    /* A lean the pilot asks for wins over the levelling. */
    drifting(&c, &land, vec3(300.0f, 0.0f, 0.0f));
    const FlightInput east = { { 1.0f, 0.0f }, 1.0f, false };
    fly(&c, &land, east, PILOTING_STEADY, GAME_TICK_RATE);
    CHECK(c.attitude.x > 0.9f && c.vel.x > 300.0f);
}

/* The gentle thrust held: on Steady the engine holds the height; on Classic it is a fixed share. */
static void test_steady_hovers(void)
{
    static Land land;
    land_generate(&land, 31, 0);
    const FlightInput gentle = { { 0.0f, 0.0f }, tune.flight_half_thrust, true };
    Craft c;
    drifting(&c, &land, vec3(0.0f, -150.0f, 0.0f));   /* sinking */
    fly(&c, &land, gentle, PILOTING_STEADY, GAME_TICK_RATE * 2);
    CHECK(SDL_fabsf(c.vel.y) < 5.0f);
    const float y = c.pos.y;
    fly(&c, &land, gentle, PILOTING_STEADY, GAME_TICK_RATE * 3);
    CHECK(SDL_fabsf(c.pos.y - y) < 10.0f);
    /* The same climbing: it stops the climb too. */
    drifting(&c, &land, vec3(0.0f, 150.0f, 0.0f));
    fly(&c, &land, gentle, PILOTING_STEADY, GAME_TICK_RATE * 2);
    CHECK(SDL_fabsf(c.vel.y) < 5.0f);
    /* Classic: the gentle thrust is its fixed share, whatever the height does. */
    drifting(&c, &land, vec3(0.0f, 0.0f, 0.0f));
    flight_step(&c, &land, &gentle, PILOTING_CLASSIC, false, GAME_TICK_DT);
    CHECK(SDL_fabsf(c.throttle - tune.flight_half_thrust) < 0.0001f);
    /* Landed, the hover keeps it down: CLIMB lifts it off. */
    flight_place(&c, &land, (float)land.map.pads_i[0] * tune.land_tile_size, (float)land.map.pads_j[0] * tune.land_tile_size);
    fly(&c, &land, gentle, PILOTING_STEADY, GAME_TICK_RATE);
    CHECK(c.landed);
    const FlightInput full = { { 0.0f, 0.0f }, 1.0f, false };
    CHECK(flight_step(&c, &land, &full, PILOTING_STEADY, false, GAME_TICK_DT) == FLIGHT_TOOK_OFF);
}

/* The setting has a word per option; DESCEND with the hold off is the gentle thrust. */
static void test_steady_setting(void)
{
    CHECK(save_game_setting_count(GAME_SETTING_PILOTING) == PILOTING_COUNT);
    for (int p = 0; p < PILOTING_COUNT; p++) CHECK(drawable(flight_piloting_name((Piloting)p)));
    CHECK(SDL_strcmp(flight_piloting_name(PILOTING_STEADY), "STEADY") == 0);
    CHECK(SDL_strcmp(flight_piloting_name((Piloting)99), "CLASSIC") == 0);
    static World w;
    start_game(&w, 5, DIFFICULTY_NORMAL);
    int v[GAME_SETTING_COUNT] = { 0 };
    v[GAME_SETTING_MOUSE_SPEED] = save_game_setting_default(GAME_SETTING_MOUSE_SPEED);
    v[GAME_SETTING_PILOTING] = PILOTING_STEADY;
    skimmer_apply_settings(&w, v);
    CHECK(w.piloting == PILOTING_STEADY && w.setup.piloting == PILOTING_STEADY);
    Input in;
    SDL_memset(&in, 0, sizeof in);
    w.hold_on = false;
    in.down[ACTION_DESCEND] = true;
    FlightInput f = world_controls(&w, &in);
    CHECK(f.gentle && SDL_fabsf(f.throttle - tune.flight_half_thrust) < 0.001f);
    in.down[ACTION_CLIMB] = true;   /* CLIMB with it: full thrust, no hover */
    f = world_controls(&w, &in);
    CHECK(!f.gentle && f.throttle == 1.0f);
    w.hold_on = true;               /* the hold works the engine itself */
    CHECK(!world_controls(&w, &in).gentle);
}

/* ---- the score's mark --------------------------------------------------------- */

static void test_score_mark(void)
{
    static World w;
    Input in;
    SDL_memset(&in, 0, sizeof in);
    int v[GAME_SETTING_COUNT] = { 0 };
    v[GAME_SETTING_MOUSE_SPEED] = save_game_setting_default(GAME_SETTING_MOUSE_SPEED);
    /* Classic all the way: no mark, no word. */
    start_game(&w, 7, DIFFICULTY_NORMAL);
    skimmer_apply_settings(&w, v);
    run_ticks(&w, &in, 10);
    CHECK(skimmer_score_mark(&w) == 0 && skimmer_score_mark_word(skimmer_score_mark(&w)) == NULL);
    /* Assisted for a while: marked ASSISTED. */
    v[GAME_SETTING_PILOTING] = PILOTING_ASSISTED;
    skimmer_apply_settings(&w, v);
    run_ticks(&w, &in, 10);
    CHECK(skimmer_score_mark(&w) == PILOTING_ASSISTED && SDL_strcmp(skimmer_score_mark_word(PILOTING_ASSISTED), "ASSISTED") == 0);
    /* Steady, then back to Classic: the most helpful option flown stays. */
    v[GAME_SETTING_PILOTING] = PILOTING_STEADY;
    skimmer_apply_settings(&w, v);
    run_ticks(&w, &in, 10);
    v[GAME_SETTING_PILOTING] = PILOTING_CLASSIC;
    skimmer_apply_settings(&w, v);
    run_ticks(&w, &in, 10);
    CHECK(skimmer_score_mark(&w) == PILOTING_STEADY && SDL_strcmp(skimmer_score_mark_word(PILOTING_STEADY), "STEADY") == 0);
    /* A new game starts unmarked (the setting chosen before any tick does not count). */
    GameSetup again = w.setup;
    again.piloting = PILOTING_STEADY;
    world_start(&w, &again);
    skimmer_apply_settings(&w, v);   /* Classic again before the first tick */
    run_ticks(&w, &in, 10);
    CHECK(skimmer_score_mark(&w) == 0);
    /* Numbers no option has (a hand-edited score file) show no word. */
    CHECK(skimmer_score_mark_word(-1) == NULL && skimmer_score_mark_word(PILOTING_COUNT) == NULL);
    for (int p = 1; p < PILOTING_COUNT; p++) CHECK(drawable(skimmer_score_mark_word(p)));
}

/* ---- the lock for every weapon ------------------------------------------------- */

/* The closest a falling shot fired from 'from' at 'vel' comes to a target
 * starting at 'target' moving at 'tv', within 'life' seconds. */
static float closest_pass(Vec3 from, Vec3 vel, Vec3 target, Vec3 tv, float life)
{
    Vec3 p = from, v = vel, q = target;
    float closest = 1.0e9f;
    for (int t = 0; t < (int)(life * (float)GAME_TICK_RATE); t++) {
        v.y -= tune.shot_gravity * GAME_TICK_DT;
        p = vec3_add(p, vec3_scale(v, GAME_TICK_DT));
        q = vec3_add(q, vec3_scale(tv, GAME_TICK_DT));
        closest = SDL_min(closest, vec3_length(vec3_sub(p, q)));
    }
    return closest;
}

static void test_weapon_solutions(void)
{
    const Vec3 from = vec3(1000.0f, 800.0f, 1000.0f), carry = vec3(120.0f, 0.0f, 0.0f);
    const Vec3 target = vec3(1500.0f, 700.0f, 2200.0f), tv = vec3(-150.0f, 0.0f, 60.0f);
    Vec3 pulse, mortar, scatter, lance, seeker;
    CHECK(lock_weapon_solution(WEAPON_PULSE, from, carry, target, tv, &pulse));
    CHECK(lock_weapon_solution(WEAPON_MORTAR, from, carry, target, tv, &mortar));
    CHECK(lock_weapon_solution(WEAPON_SCATTER, from, carry, target, tv, &scatter));
    /* Each meets the target at its own speed: the mortar's slower shell is aimed higher, and further ahead. */
    CHECK(closest_pass(from, vec3_add(carry, vec3_scale(mortar, tune.mortar_speed)), target, tv, tune.mortar_life) < tune.hunter_hit_radius * 0.5f);
    CHECK(closest_pass(from, vec3_add(carry, vec3_scale(pulse, tune.shot_speed)), target, tv, tune.shot_life) < tune.hunter_hit_radius * 0.5f);
    CHECK(closest_pass(from, vec3_add(carry, vec3_scale(mortar, tune.shot_speed)), target, tv, tune.shot_life) > tune.hunter_hit_radius);
    CHECK(mortar.y > pulse.y);
    CHECK(vec3_dot(scatter, pulse) > 0.9999f);   /* the same speed: the same way (near enough to live) */
    /* The lance and the seeker: straight at it, as far as they reach. */
    CHECK(lock_weapon_solution(WEAPON_LANCE, from, carry, target, tv, &lance));
    CHECK(lock_weapon_solution(WEAPON_SEEKER, from, carry, target, tv, &seeker));
    const Vec3 straight = vec3_normalise(vec3_sub(target, from), vec3(0.0f, 0.0f, 1.0f));
    CHECK(vec3_dot(lance, straight) > 0.9999f && vec3_dot(seeker, straight) > 0.9999f);
    CHECK(!lock_weapon_solution(WEAPON_LANCE, from, carry, vec3_add(from, vec3(0.0f, 0.0f, tune.lance_range * 1.1f)), tv, &lance));
    /* The scatter's pellets live less long: a far target the pulse reaches is out of their reach. */
    const float t_far = (tune.scatter_life + tune.shot_life) * 0.5f;   /* a flight between the two lives */
    const Vec3 far = vec3_add(from, vec3(0.0f, -0.5f * tune.shot_gravity * t_far * t_far, tune.shot_speed * t_far * 0.95f));
    CHECK(tune.scatter_life < tune.shot_life);
    CHECK(lock_weapon_solution(WEAPON_PULSE, from, vec3(0.0f, 0.0f, 0.0f), far, vec3(0.0f, 0.0f, 0.0f), &pulse));
    CHECK(!lock_weapon_solution(WEAPON_SCATTER, from, vec3(0.0f, 0.0f, 0.0f), far, vec3(0.0f, 0.0f, 0.0f), &scatter));
    /* The turn allowed: the difficulty's times the weapon's share; none on Insane. */
    for (int d = 0; d < DIFFICULTY_COUNT; d++) {
        for (int k = 0; k < WEAPON_COUNT; k++) {
            const float want = tune.lock_assist_degrees[d] * tune.lock_weapon_assist[k] * SDL_PI_F / 180.0f;
            CHECK(SDL_fabsf(lock_assist_radians((Difficulty)d, (WeaponId)k) - want) < 0.0001f);
        }
    }
    CHECK(lock_assist_radians(DIFFICULTY_INSANE, WEAPON_MORTAR) == 0.0f);
}

/* Holds a still hunter on the guns' line (straight ahead, north, level). */
static void hold_hunter(World *w, int k, Vec3 at)
{
    w->enemies.items[k].pos = at;
    w->enemies.items[k].vel = vec3(0.0f, 0.0f, 0.0f);
    w->cam_yaw = 0.0f;
    w->aim_pitch = 0.0f;
}

/* In a game: the lead sight shows the solution for the weapon in hand, and
 * a mortar fired while locked turns onto its own solution. */
static void test_mortar_lock_in_game(void)
{
    static World w;
    Input in;
    SDL_memset(&in, 0, sizeof in);
    start_game(&w, 31, DIFFICULTY_EASY);
    to_playing(&w, &in);
    world_cheat_set_immortal(&w, true);
    enemies_clear(&w.enemies);
    const Vec3 at = vec3_add(w.craft.pos, vec3(0.0f, 0.0f, 700.0f));   /* near: the shell's lift is within Easy's turn */
    CHECK(enemies_spawn(&w.enemies, ENEMY_HUNTER, at, 0.0f));
    int k = 0;
    while (k < ENEMY_MAX && !w.enemies.items[k].active) k++;
    w.arsenal.ammo[WEAPON_MORTAR] = 5;
    CHECK(arsenal_select(&w.arsenal, WEAPON_MORTAR));
    for (int t = 0; t < GAME_TICK_RATE / 2; t++) {
        hold_hunter(&w, k, at);
        world_update(&w, &in, GAME_TICK_DT);
    }
    CHECK(w.lock.target == k && w.lock.locked && w.lock.solved);
    /* The sight: the mortar's solution, not the pulse's. */
    Vec3 pulse;
    CHECK(lock_solution(vec3_add(w.craft.pos, vec3_scale(world_gun_direction(0.0f, 0.0f), tune.shot_muzzle)), w.craft.vel, at,
                        vec3(0.0f, 0.0f, 0.0f), &pulse));
    CHECK(w.lock.aim.y > pulse.y + 0.01f);
    const Vec3 sight = w.lock.aim;
    /* Fire: the shell leaves along that solution (not along the guns). */
    hold_hunter(&w, k, at);
    in.down[ACTION_FIRE] = in.pressed[ACTION_FIRE] = true;
    world_update(&w, &in, GAME_TICK_DT);
    in.down[ACTION_FIRE] = in.pressed[ACTION_FIRE] = false;
    const Shot *shell = NULL;
    for (int i = 0; i < SHOT_MAX; i++) {
        if (w.shots[i].active && w.shots[i].weapon == WEAPON_MORTAR) shell = &w.shots[i];
    }
    CHECK(shell != NULL);
    if (shell == NULL) return;
    const Vec3 own = vec3_sub(vec3_add(shell->vel, vec3(0.0f, tune.shot_gravity * GAME_TICK_DT, 0.0f)), w.craft.vel);
    const Vec3 dir = vec3_normalise(own, vec3(0.0f, 0.0f, 1.0f));
    CHECK(vec3_dot(dir, sight) > 0.999f);
    CHECK(vec3_dot(dir, world_gun_direction(0.0f, 0.0f)) < 0.9999f);
    /* TARGET LOCK on SIGHT ONLY: the shell leaves along the guns. */
    w.lock_mode = LOCK_SIGHT;
    w.fire_cooldown = 0.0f;
    for (int i = 0; i < SHOT_MAX; i++) w.shots[i].active = false;
    hold_hunter(&w, k, at);
    in.down[ACTION_FIRE] = in.pressed[ACTION_FIRE] = true;
    world_update(&w, &in, GAME_TICK_DT);
    for (int i = 0; i < SHOT_MAX; i++) {
        if (!w.shots[i].active || w.shots[i].weapon != WEAPON_MORTAR) continue;
        const Vec3 o = vec3_sub(vec3_add(w.shots[i].vel, vec3(0.0f, tune.shot_gravity * GAME_TICK_DT, 0.0f)), w.craft.vel);
        CHECK(vec3_dot(vec3_normalise(o, vec3(0.0f, 0.0f, 1.0f)), world_gun_direction(0.0f, 0.0f)) > 0.9999f);
    }
}

int main(void)
{
    printf("test_options\n");
    test_steady_levels();
    test_steady_hovers();
    test_steady_setting();
    test_score_mark();
    test_weapon_solutions();
    test_mortar_lock_in_game();
    return test_finish();
}
