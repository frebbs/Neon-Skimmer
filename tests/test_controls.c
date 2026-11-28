/* =============================================================================
 * tests/test_controls.c: the controls, the camera, the height hold and the aim
 *
 * game/world.h turns an Input (filled in by hand) into the craft's controls,
 * the camera and the aim; the game's settings change how. Run headless.
 * 'static World': a World is big (the particle pool, the event queue), so it
 * lives in the program's static memory, not on the stack.
 * ============================================================================= */

#include "skimmer_test.h"
#include "systems/save.h"   /* the game settings list: GAME_SETTING_* */
#include "render3d/view3d.h"

/* ---- game/world.h: controls, camera and aim ----------------------------- */

static void test_controls(void)
{
    static World w;
    start_game(&w, 4, DIFFICULTY_NORMAL);
    w.hold_on = false;   /* the keys work the engine directly */
    Input in;
    memset(&in, 0, sizeof in);
    /* W (move up): lean ahead, the way the camera faces (north at the start). */
    in.move_y = -1.0f;
    FlightInput f = world_controls(&w, &in);
    CHECK(SDL_fabsf(f.attitude.y - tune.flight_stick_lean) < 0.001f && SDL_fabsf(f.attitude.x) < 0.001f);
    /* Facing east, W leans east and D leans south. */
    w.cam_yaw = SDL_PI_F * 0.5f;
    f = world_controls(&w, &in);
    CHECK(SDL_fabsf(f.attitude.x - tune.flight_stick_lean) < 0.001f && SDL_fabsf(f.attitude.y) < 0.001f);
    in.move_y = 0.0f;
    in.move_x = 1.0f;
    f = world_controls(&w, &in);
    CHECK(SDL_fabsf(f.attitude.y + tune.flight_stick_lean) < 0.001f && SDL_fabsf(f.attitude.x) < 0.001f);
    /* Hold off: CLIMB (Space) full thrust, DESCEND (Shift) gentle. */
    memset(&in, 0, sizeof in);
    in.down[ACTION_CLIMB] = true;
    CHECK(world_controls(&w, &in).throttle == 1.0f);
    in.down[ACTION_CLIMB] = false;
    in.down[ACTION_DESCEND] = true;
    CHECK(world_controls(&w, &in).throttle == tune.flight_half_thrust);
    /* Mouse-look: sideways motion turns, up and down motion tips the aim, within its limits. */
    memset(&in, 0, sizeof in);
    w.cam_yaw = 0.0f;
    const float pitch = w.aim_pitch;
    in.mouse_dx = 100.0f;
    in.mouse_dy = -50.0f;
    world_look(&w, &in, GAME_TICK_DT);
    CHECK(SDL_fabsf(w.cam_yaw - 100.0f * tune.look_mouse_turn) < 0.0001f);
    CHECK(SDL_fabsf(w.aim_pitch - (pitch - 50.0f * tune.look_mouse_aim)) < 0.0001f);
    in.mouse_dy = 100000.0f;
    world_look(&w, &in, GAME_TICK_DT);
    CHECK(SDL_fabsf(w.aim_pitch - tune.aim_max_degrees * SDL_PI_F / 180.0f) < 0.0001f);
    /* The LOOK_X axis (the arrows, the right stick) turns too, at its own rate. */
    memset(&in, 0, sizeof in);
    const float yaw = w.cam_yaw;
    in.axis[AXIS_LOOK_X] = 1.0f;
    world_look(&w, &in, 1.0f);
    CHECK(SDL_fabsf(w.cam_yaw - (yaw + tune.look_stick_turn)) < 0.0001f);
}

/* The camera turns only when the player turns it (the follow rate is 0),
 * and it sits behind the craft, whichever way it faces. */
static void test_camera(void)
{
    static World w;
    start_game(&w, 6, DIFFICULTY_NORMAL);
    CHECK(w.cam_yaw == 0.0f);
    w.craft.landed = false;
    Input in;
    memset(&in, 0, sizeof in);
    for (int t = 0; t < GAME_TICK_RATE * 2; t++) {
        w.craft.vel = vec3(600.0f, 0.0f, 0.0f);
        w.craft.pos.y = w.craft.prev_pos.y = 3000.0f;
        run_ticks(&w, &in, 1);
    }
    CHECK(w.cam_yaw == 0.0f || tune.view_follow_rate > 0.0f);
    View3 v;
    world_view(&w, w.craft.pos, SDL_PI_F * 0.5f, &v);
    CHECK(v.eye.x < w.craft.pos.x && SDL_fabsf(v.eye.z - w.craft.pos.z) < 0.01f && v.eye.y > w.craft.pos.y);
}

/* Holds the given actions down for 'ticks' ticks (no pointer, no stick). */
static void hold_keys(World *w, Input *in, bool up, bool down, int ticks)
{
    for (int k = 0; k < ticks; k++) {
        for (int a = 0; a < ACTION_COUNT; a++) in->was_down[a] = in->down[a];
        in->down[ACTION_CLIMB] = up;
        in->down[ACTION_DESCEND] = down;
        for (int a = 0; a < ACTION_COUNT; a++) in->pressed[a] = in->down[a] && !in->was_down[a];
        world_update(w, in, GAME_TICK_DT);
    }
}

/* The height hold: on by default, climbs and sinks with the thrust keys,
 * follows the land, lands by itself at 0, and is switched by USE. */
static void test_hold(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 31, DIFFICULTY_NORMAL);
    CHECK(w.hold_on == (tune.hold_default != 0) && w.hold_height == 0.0f);
    w.hold_on = true;
    /* Resting at height 0: it stays. Thrust raises the held height and the craft climbs to it. */
    hold_keys(&w, &in, false, false, GAME_TICK_RATE);
    CHECK(w.craft.landed);
    hold_keys(&w, &in, true, false, GAME_TICK_RATE);
    CHECK(SDL_fabsf(w.hold_height - tune.hold_change_rate) < 5.0f && !w.craft.landed);
    hold_keys(&w, &in, false, false, GAME_TICK_RATE * 4);
    const float above = w.craft.pos.y - flight_rest_height(land_height_at(&w.land, w.craft.pos.x, w.craft.pos.z));
    CHECK(SDL_fabsf(above - w.hold_height) < 15.0f && SDL_fabsf(w.craft.vel.y) < 10.0f);
    /* Flying over the land with the stick held: no crash, still at about its height. */
    for (int k = 0; k < GAME_TICK_RATE * 20; k++) {
        fake_input(&in, false, 0.6f);
        in.move_y = -0.6f;
        world_update(&w, &in, GAME_TICK_DT);
    }
    CHECK(w.alive && !w.craft.landed);
    /* Let go, and lower the hold to 0: it comes down slowly and lands (here, or on whatever is below). */
    memset(&in, 0, sizeof in);
    hold_keys(&w, &in, false, false, GAME_TICK_RATE * 6);   /* drift dies away */
    hold_keys(&w, &in, false, true, GAME_TICK_RATE * 3);
    CHECK(w.hold_height == 0.0f);
    bool landed = false;
    for (int k = 0; k < GAME_TICK_RATE * 20 && !landed && w.alive; k++) {
        hold_keys(&w, &in, false, false, 1);
        landed = w.craft.landed;
    }
    CHECK(landed || !w.alive);   /* a gentle landing (or the blight below: never a hard one) */
    CHECK(w.craft.vel.y == 0.0f);

    /* USE switches it off (held, it does not switch back), and on again at the height the craft is at. */
    start_game(&w, 33, DIFFICULTY_NORMAL);
    w.hold_on = true;
    memset(&in, 0, sizeof in);
    in.down[ACTION_HOLD] = true;
    in.pressed[ACTION_HOLD] = true;
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(!w.hold_on);
    in.was_down[ACTION_HOLD] = true;
    in.pressed[ACTION_HOLD] = false;
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(!w.hold_on);
    w.craft.landed = false;
    w.craft.pos.y = w.craft.prev_pos.y = w.craft.pos.y + 200.0f;
    in.down[ACTION_HOLD] = in.pressed[ACTION_HOLD] = true;
    in.was_down[ACTION_HOLD] = false;
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(w.hold_on && SDL_fabsf(w.hold_height - 200.0f) < 5.0f);
}

/* The guns point below the nose: a level craft's shots land on the ground
 * ahead, where world_aim says. */
static void test_aim(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 32, DIFFICULTY_NORMAL);
    to_playing(&w, &in);
    const float p = tune.shot_pitch_degrees * SDL_PI_F / 180.0f;
    CHECK(SDL_fabsf(w.aim_pitch - p) < 0.0001f);
    const Vec3 gun = world_gun_direction(0.0f, p);
    CHECK(SDL_fabsf(gun.y + SDL_sinf(p)) < 0.001f && SDL_fabsf(gun.z - SDL_cosf(p)) < 0.001f && SDL_fabsf(gun.x) < 0.001f);
    const Vec3 east = world_gun_direction(SDL_PI_F * 0.5f, p);
    CHECK(east.x > 0.5f && SDL_fabsf(east.z) < 0.001f);
    /* Hovering level 300 over the pad: the aim is ahead (north), on the ground. */
    w.craft.landed = false;
    w.craft.pos.y += 300.0f;
    w.craft.vel = vec3(0.0f, 0.0f, 0.0f);
    Vec3 impact;
    CHECK(world_aim(&w, &impact));
    CHECK(impact.z > w.craft.pos.z && SDL_fabsf(impact.x - w.craft.pos.x) < 1.0f);
    CHECK(SDL_fabsf(impact.y - land_height_at(&w.land, impact.x, impact.z)) < 0.01f);
    /* A shot fired now lands where it said (within a tick's travel). */
    for (int i = 0; i < SHOT_MAX; i++) w.shots[i].active = false;
    const Vec3 g2 = world_gun_direction(w.cam_yaw, w.aim_pitch);
    shots_fire(w.shots, vec3_add(w.craft.pos, vec3_scale(g2, tune.shot_muzzle)), vec3_add(w.craft.vel, vec3_scale(g2, tune.shot_speed)));
    ShotHit hits[SHOT_HITS_MAX];
    int n = 0;
    for (int k = 0; k < GAME_TICK_RATE * 4 && n == 0; k++) n = shots_step(w.shots, &w.land, &w.trees, GAME_TICK_DT, hits);
    CHECK(n == 1);
    if (n == 1) CHECK(vec3_length(vec3_sub(hits[0].at, impact)) < tune.shot_speed * GAME_TICK_DT * 2.0f || hits[0].kind == SHOT_HIT_TREE);
}

/* The left trigger: thrust as far as it is pulled (engine 0.11's input_amount). */
static void test_analog_thrust(void)
{
    World w;
    GameSetup s = { .mode = MODE_ENDLESS, .seed = 5 };
    world_start(&w, &s);
    w.hold_on = false;   /* the pilot works the engine, not the height hold */
    Input in;
    SDL_memset(&in, 0, sizeof in);
    CHECK(world_controls(&w, &in).throttle == 0.0f);
    in.amount[ACTION_CLIMB] = 0.3f;   /* pulled a little: not "down", still some thrust */
    CHECK(SDL_fabsf(world_controls(&w, &in).throttle - 0.3f) < 0.001f);
    in.down[ACTION_DESCEND] = true;   /* the gentle thrust, if more */
    CHECK(SDL_fabsf(world_controls(&w, &in).throttle - SDL_max(0.3f, tune.flight_half_thrust)) < 0.001f);
    in.amount[ACTION_CLIMB] = 0.0f;
    in.down[ACTION_CLIMB] = true;     /* a key: full */
    CHECK(world_controls(&w, &in).throttle == 1.0f);
}

/* The game's own settings (game/settings.def): piloting, mouse speed, invert. */
static void test_settings(void)
{
    World w;
    GameSetup s = { .mode = MODE_ENDLESS, .seed = 5 };
    world_start(&w, &s);
    CHECK(w.piloting == PILOTING_CLASSIC && w.look_speed == 1.0f && !w.look_invert);
    int v[GAME_SETTING_COUNT] = { 0 };
    v[GAME_SETTING_PILOTING]     = 1;
    v[GAME_SETTING_MOUSE_SPEED]  = save_game_setting_default(GAME_SETTING_MOUSE_SPEED);
    v[GAME_SETTING_MOUSE_INVERT] = 1;
    skimmer_apply_settings(&w, v);
    CHECK(w.piloting == PILOTING_ASSISTED && w.setup.piloting == PILOTING_ASSISTED);   /* kept for "play again" */
    CHECK(SDL_fabsf(w.look_speed - 1.0f) < 0.001f);   /* the default step is as tuned */
    CHECK(w.look_invert);
    /* Inverted: the mouse moved up aims nearer (steeper). */
    Input in;
    SDL_memset(&in, 0, sizeof in);
    const float before = w.aim_pitch;
    in.mouse_dy = -10.0f;
    world_look(&w, &in, GAME_TICK_DT);
    CHECK(w.aim_pitch > before);
    /* The fastest step turns faster than the slowest. */
    v[GAME_SETTING_MOUSE_SPEED] = 0;
    skimmer_apply_settings(&w, v);
    const float slow = w.look_speed;
    v[GAME_SETTING_MOUSE_SPEED] = save_game_setting_count(GAME_SETTING_MOUSE_SPEED) - 1;
    skimmer_apply_settings(&w, v);
    CHECK(w.look_speed > slow && slow > 0.0f);
    /* The demo keeps Classic whatever the player chose. */
    GameSetup d = { .mode = MODE_ENDLESS, .seed = 5, .demo = true };
    world_start(&w, &d);
    v[GAME_SETTING_PILOTING] = 1;
    skimmer_apply_settings(&w, v);
    CHECK(w.piloting == PILOTING_CLASSIC);
    /* A fresh game with the setup kept: Assisted again. */
    s.piloting = PILOTING_ASSISTED;
    world_start(&w, &s);
    CHECK(w.piloting == PILOTING_ASSISTED);
}

/* The camera sits behind and above the craft, and the craft is on the screen. */
static void test_view(void)
{
    static World w;
    start_game(&w, 8, DIFFICULTY_NORMAL);
    View3 v;
    world_view(&w, w.craft.pos, 0.0f, &v);
    CHECK(v.eye.z < w.craft.pos.z && v.eye.y > w.craft.pos.y);
    Vec2 s;
    CHECK(view3_project(&v, w.craft.pos, &s, NULL));
    CHECK(s.x > 0.0f && s.x < (float)GAME_WIDTH && s.y > 0.0f && s.y < (float)GAME_HEIGHT);
}

int main(void)
{
    printf("test_controls\n");
    test_controls();
    test_camera();
    test_hold();
    test_aim();
    test_settings();
    test_analog_thrust();
    test_view();
    return test_finish();
}
