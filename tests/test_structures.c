/* =============================================================================
 * tests/test_structures.c: the things on the ground (game/structures.h,
 * game/ground.h)
 *
 * Growths rise out of thick blight, keep it, launch seeders and burn down;
 * sites are placed on clean dry land, worn by the blight and by bolts, and
 * cost points (and the game) when lost; turrets fire at a craft flying low
 * near them and not at one above their ceiling. The pool is tested on its
 * own, then inside a World run headless.
 * 'static': a Land, a Blight and a World are big, so they live in the
 * program's static memory, not on the stack.
 * ============================================================================= */

#include "skimmer_test.h"
#include "game/ground.h"
#include "game/demo_bot.h"

/* A land with blight thick on the square 'r' tiles round (i, j). */
static void thick_blight(Blight *b, int i, int j, int r)
{
    for (int dj = -r; dj <= r; dj++) {
        for (int di = -r; di <= r; di++) spread_take(&b->grid, land_wrap(i + di), land_wrap(j + dj));
    }
}

/* A dry tile well away from the pads, its square 'r' round open to the blight. */
static bool open_tile(const Land *land, const Blight *b, int r, int *ti, int *tj)
{
    for (int j = 0; j < LAND_CELLS; j += 3) {
        for (int i = 0; i < LAND_CELLS; i += 3) {
            bool ok = !land_near_pad(land, i, j, tune.blight_pad_margin + r + 2);
            for (int dj = -r; dj <= r && ok; dj++) {
                for (int di = -r; di <= r && ok; di++) ok = !b->grid.blocked[land_wrap(j + dj)][land_wrap(i + di)];
            }
            if (!ok) continue;
            *ti = i;
            *tj = j;
            return true;
        }
    }
    return false;
}

/* The context of a step with the craft at 'craft' (still), in sector 'wave'. */
static StructureContext context(const Land *land, Blight *b, Vec3 craft, int wave)
{
    return (StructureContext){ .land = land, .blight = b, .craft = craft, .craft_alive = true, .wave = wave,
                               .growth_max = 2, .flak_max = 2, .may_launch = true };
}

/* Growths: rise out of thick blight only, grow, keep their tile, launch
 * seeders once grown, are hit by a shot through them and burn down. */
static void test_growths(void)
{
    static Land land;
    static Blight b;
    static Structures s;
    land_generate(&land, 77, 0);
    blight_init(&b, &land);
    structures_clear(&s, 5);
    int i = 0, j = 0;
    CHECK(open_tile(&land, &b, 3, &i, &j));
    const Vec3 far = vec3(0.0f, 5000.0f, 0.0f);
    StructureContext ctx = context(&land, &b, far, 2);
    StructureReport rep;
    /* Thin blight: nothing rises. */
    spread_take(&b.grid, i, j);
    for (int t = 0; t < (int)(tune.structure_check_time * 3.0f * (float)GAME_TICK_RATE); t++) structures_step(&s, &ctx, GAME_TICK_DT, &rep);
    CHECK(structures_alive(&s, STRUCTURE_GROWTH) == 0);
    /* Thick blight: one rises (not in sector 1, though: tested in a World below). */
    thick_blight(&b, i, j, 3);
    CHECK(structures_patch(&b, i, j) >= tune.growth_patch_tiles);
    int risen = 0;
    for (int t = 0; t < (int)(tune.structure_check_time * 40.0f * (float)GAME_TICK_RATE) && risen == 0; t++) {
        structures_step(&s, &ctx, GAME_TICK_DT, &rep);
        risen += rep.risen[STRUCTURE_GROWTH];
    }
    CHECK(risen == 1 && structures_alive(&s, STRUCTURE_GROWTH) == 1);
    int g = -1;
    for (int n = 0; n < STRUCTURE_MAX; n++) g = (s.items[n].active && s.items[n].kind == STRUCTURE_GROWTH) ? n : g;
    CHECK(g >= 0);
    const Structure *st = &s.items[g];
    CHECK(SDL_abs(land_delta(i, st->tile_i)) <= 3 && SDL_abs(land_delta(j, st->tile_j)) <= 3);
    /* It keeps its tile blighted, and grows to its full height, then launches seeders. */
    spread_clear_area(&b.grid, st->tile_i, st->tile_j, 0);
    structures_step(&s, &ctx, GAME_TICK_DT, &rep);
    CHECK(spread_taken(&b.grid, st->tile_i, st->tile_j));
    int launched = 0;
    for (int t = 0; t < (int)((tune.growth_grow_time + tune.growth_launch_time + 1.0f) * (float)GAME_TICK_RATE); t++) {
        structures_step(&s, &ctx, GAME_TICK_DT, &rep);
        launched += rep.launched;
    }
    CHECK(st->grown >= 1.0f && launched >= 1);
    /* No room for seeders: none launched. */
    ctx.may_launch = false;
    launched = 0;
    for (int t = 0; t < (int)((tune.growth_launch_time + 1.0f) * (float)GAME_TICK_RATE); t++) {
        structures_step(&s, &ctx, GAME_TICK_DT, &rep);
        launched += rep.launched;
    }
    CHECK(launched == 0);
    /* A shot through its middle hits it; one high over it does not. */
    const Vec3 mid = vec3_add(st->base, vec3(0.0f, structure_height(st) * 0.5f, 0.0f));
    CHECK(structures_hit_by(&s, vec3_add(mid, vec3(-60.0f, 0.0f, 0.0f)), vec3_add(mid, vec3(60.0f, 0.0f, 0.0f))) == g);
    CHECK(structures_hit_by(&s, vec3_add(mid, vec3(-60.0f, 2000.0f, 0.0f)), vec3_add(mid, vec3(60.0f, 2000.0f, 0.0f))) < 0);
    CHECK(structures_solid_at(&s, mid) == g);
    /* It takes tune.growth_hits hits. */
    int hits = 0;
    while (!structures_damage(&s, g, 1.0f) && hits < 100) hits++;
    CHECK(hits + 1 == (int)SDL_ceilf(tune.growth_hits) && structures_alive(&s, STRUCTURE_GROWTH) == 0);
}

/* Turrets: fire at a craft low and near, not at one above the ceiling or
 * out of range; a still craft is caught by a burst. */
static void test_flak(void)
{
    static Land land;
    static Blight b;
    static Structures s;
    land_generate(&land, 78, 0);
    blight_init(&b, &land);
    structures_clear(&s, 6);
    int i = 0, j = 0;
    CHECK(open_tile(&land, &b, 2, &i, &j));
    const int f = structures_spawn(&s, &land, STRUCTURE_FLAK, i, j);
    CHECK(f >= 0 && structures_alive(&s, STRUCTURE_FLAK) == 1);
    const Vec3 base = s.items[f].base;
    StructureReport rep;
    /* Above its ceiling: never a shell. */
    StructureContext ctx = context(&land, &b, vec3_add(base, vec3(500.0f, tune.flak_ceiling + 200.0f, 0.0f)), tune.flak_first_sector);
    int fired = 0;
    for (int t = 0; t < (int)(tune.flak_fire_time * 4.0f * (float)GAME_TICK_RATE); t++) {
        structures_step(&s, &ctx, GAME_TICK_DT, &rep);
        fired += rep.fired;
    }
    CHECK(fired == 0);
    /* Out of its range: none either. */
    ctx.craft = vec3_add(base, vec3(tune.flak_range + 300.0f, 200.0f, 0.0f));
    for (int t = 0; t < (int)(tune.flak_fire_time * 4.0f * (float)GAME_TICK_RATE); t++) {
        structures_step(&s, &ctx, GAME_TICK_DT, &rep);
        fired += rep.fired;
    }
    CHECK(fired == 0);
    /* Low and near, staying put: shells, and a burst catches it. */
    ctx.craft = vec3_add(base, vec3(600.0f, 250.0f, 300.0f));
    bool hit = false;
    for (int t = 0; t < GAME_TICK_RATE * 20 && !hit; t++) {
        structures_step(&s, &ctx, GAME_TICK_DT, &rep);
        fired += rep.fired;
        hit = rep.craft_hit;
    }
    CHECK(fired > 0 && hit);
    /* Its hits destroy it; the sector's end takes the shells. */
    structures_end_attack(&s);
    for (int k = 0; k < FLAK_SHELL_MAX; k++) CHECK(!s.shells[k].active);
    int hits = 0;
    while (!structures_damage(&s, f, 1.0f) && hits < 100) hits++;
    CHECK(hits + 1 == (int)SDL_ceilf(tune.flak_hits) && structures_alive(&s, STRUCTURE_FLAK) == 0);
}

/* The first site of a World (its index), or -1. */
static int first_site(const World *w)
{
    for (int n = 0; n < STRUCTURE_MAX; n++) {
        if (w->structures.items[n].active && w->structures.items[n].kind == STRUCTURE_SITE) return n;
    }
    return -1;
}

/* Sites: placed each sector on clean dry land off the pads and apart;
 * worn by the blight round them and by bolts; a lost one costs points;
 * every one lost ends the game (as tuned). */
static void test_sites(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 41, DIFFICULTY_NORMAL);
    const Structures *s = &w.structures;
    CHECK(s->sites_placed == tune.site_count && structures_alive(s, STRUCTURE_SITE) == tune.site_count);
    for (int n = 0; n < STRUCTURE_MAX; n++) {
        const Structure *a = &s->items[n];
        if (!a->active) continue;
        CHECK(!land_tile_is_sea(&w.land, a->tile_i, a->tile_j) && !land_near_pad(&w.land, a->tile_i, a->tile_j, tune.blight_pad_margin));
        CHECK(!blight_at(&w.blight, a->base.x, a->base.z));
        for (int m = n + 1; m < STRUCTURE_MAX; m++) {
            const Structure *c = &s->items[m];
            if (!c->active) continue;
            CHECK(SDL_max(SDL_abs(land_delta(a->tile_i, c->tile_i)), SDL_abs(land_delta(a->tile_j, c->tile_j))) >= tune.site_spacing);
        }
    }
    to_playing(&w, &in);
    w.cheat_immortal = true;   /* (the craft is not what is tested) */
    const int n = first_site(&w);
    CHECK(n >= 0);
    Structure *site = &w.structures.items[n];
    /* A bolt that reaches it strikes it, and ends there. */
    w.enemies.bolts[0] = (Bolt){ .pos = vec3_add(site->base, vec3(0.0f, 60.0f, 0.0f)), .vel = vec3(10.0f, 0.0f, 0.0f), .life = 2.0f, .active = true };
    run_ticks(&w, &in, 1);
    CHECK(site->health < 1.0f && !w.enemies.bolts[0].active && saw_event(&w, EVT_SITE_HIT, -1));
    /* The blight round it wears it down until it is lost: points, and an event. */
    const float before = site->health;
    thick_blight(&w.blight, site->tile_i, site->tile_j, tune.site_wear_radius);
    run_ticks(&w, &in, GAME_TICK_RATE);
    CHECK(site->health < before);
    w.score = 100000;
    bool lost = false;
    for (int t = 0; t < GAME_TICK_RATE * 120 && !lost; t++) {
        thick_blight(&w.blight, site->tile_i, site->tile_j, tune.site_wear_radius);
        run_ticks(&w, &in, 1);
        lost = saw_event(&w, EVT_SITE_LOST, tune.site_count - 1);
    }
    CHECK(lost && w.score < 100000 && structures_alive(&w.structures, STRUCTURE_SITE) == tune.site_count - 1);
    CHECK(w.structures.sites_lost == 1 && site->active && site->health <= 0.0f);   /* a ruin stays */
    /* What the sector's bonus keeps: a share less for the lost one, more for each standing. */
    const int left = tune.site_count - 1;
    CHECK(ground_sector_bonus(&w, 1000) == (int)(1000.0f * (1.0f - tune.site_bonus_share)) + tune.score_site_saved * left);
    /* Every site lost: the game is over (as tuned). */
    for (int k = 0; k < STRUCTURE_MAX; k++) {
        Structure *other = &w.structures.items[k];
        if (other->active && other->kind == STRUCTURE_SITE && other->health > 0.0f) other->health = 0.001f;
        if (other->active && other->kind == STRUCTURE_SITE) thick_blight(&w.blight, other->tile_i, other->tile_j, tune.site_wear_radius);
    }
    bool over = false;
    for (int t = 0; t < GAME_TICK_RATE && !over; t++) {
        run_ticks(&w, &in, 1);
        over = saw_event(&w, EVT_GAME_OVER, 2);
    }
    CHECK(tune.site_all_lost_ends == 0 || (over && w.phase == PHASE_GAME_OVER));
}

/* In a World: a growth holds the sector open until it is burnt down by
 * shots (each one a hit) or a mortar's burst; then the sector ends. */
static void test_growth_in_world(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 43, DIFFICULTY_NORMAL);
    to_playing(&w, &in);
    w.cheat_immortal = true;
    /* Clean land, no seeders, no blighted trees: only the growth. */
    for (int k = 0; k < ENEMY_MAX; k++) w.enemies.items[k].active = false;
    for (int k = 0; k < w.trees.count; k++) w.trees.items[k].blighted = false;
    blight_clean(&w.blight, 0.0f, 0.0f, LAND_CELLS);
    int i = 0, j = 0;
    CHECK(open_tile(&w.land, &w.blight, 1, &i, &j));
    const int g = structures_spawn(&w.structures, &w.land, STRUCTURE_GROWTH, i, j);
    CHECK(g >= 0);
    w.structures.items[g].grown = 1.0f;
    w.structures.items[g].timer = 1.0e6f;   /* no seeders from it in this test */
    run_ticks(&w, &in, GAME_TICK_RATE * 2);
    CHECK(w.phase == PHASE_PLAYING && ground_holds_sector(&w));
    /* A shot through it: a hit, then a mortar's burst beside it: two more. */
    const Structure *st = &w.structures.items[g];
    const Vec3 mid = vec3_add(st->base, vec3(-40.0f, structure_height(st) * 0.5f, 0.0f));
    CHECK(shots_fire(w.shots, mid, vec3(900.0f, 0.0f, 0.0f)));
    run_ticks(&w, &in, 1);
    CHECK(saw_event(&w, EVT_STRUCTURE_HIT, STRUCTURE_GROWTH) && st->health == tune.growth_hits - 1.0f);
    ground_burst(&w, vec3_add(st->base, vec3(100.0f, 0.0f, 0.0f)));
    CHECK(st->health == tune.growth_hits - 1.0f - tune.mortar_structure_damage || !st->active);
    const int score = w.score;
    while (st->active) ground_damage(&w, g, 1.0f);
    CHECK(w.score > score && !ground_holds_sector(&w));
    /* Nothing left: the sector ends. */
    bool cleared = false;
    for (int t = 0; t < GAME_TICK_RATE * 3 && !cleared; t++) {
        run_ticks(&w, &in, 1);
        cleared = saw_event(&w, EVT_WAVE_CLEARED, -1);
    }
    CHECK(cleared);
}

/* In a World: flying into a structure is a crash, as a tree is. */
static void test_solid(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 44, DIFFICULTY_NORMAL);
    to_playing(&w, &in);
    const int n = first_site(&w);
    CHECK(n >= 0);
    const Structure *site = &w.structures.items[n];
    w.craft.landed = w.craft.on_pad = false;
    w.craft.pos = w.craft.prev_pos = vec3_add(site->base, vec3(0.0f, tune.site_height * 0.5f + tune.flight_clearance, 0.0f));
    w.craft.vel = vec3(0.0f, 0.0f, 0.0f);
    const int lives = w.lives;
    run_ticks(&w, &in, 1);
    CHECK(!w.alive && w.lives == lives - 1);
}

/* The demo bot in a sector with flak beside the blight it goes for: it
 * keeps its craft, and takes the turret down. */
static void test_bot_and_flak(void)
{
    static World w;
    int down = 0, lost = 0;
    for (int seed = 0; seed < 3; seed++) {
        GameSetup setup = { .mode = MODE_ENDLESS, .difficulty = DIFFICULTY_NORMAL, .seed = 300u + (Uint64)seed, .demo = true };
        world_start(&w, &setup);
        while (w.wave < tune.flak_first_sector) world_cheat_skip_wave(&w);
        Input in;
        memset(&in, 0, sizeof in);
        /* A turret on blight ahead of the pad, near enough to fire at once. */
        const float tile = tune.land_tile_size;
        const int ci = (int)SDL_floorf(w.craft.pos.x / tile), cj = (int)SDL_floorf(w.craft.pos.z / tile);
        int i = ci, j = cj + 12;
        while (land_near_pad(&w.land, i, j, tune.blight_pad_margin + 1) || land_tile_is_sea(&w.land, i, j)) j++;
        thick_blight(&w.blight, i, j, 2);
        CHECK(structures_spawn(&w.structures, &w.land, STRUCTURE_FLAK, i, j) >= 0);
        const int lives = w.lives;
        for (int t = 0; t < GAME_TICK_RATE * 60 && w.phase != PHASE_GAME_OVER; t++) {
            demo_bot_input(&w, &in, (Uint64)t);
            world_update(&w, &in, GAME_TICK_DT);
            for (int e = 0; e < w.events.count; e++) down += w.events.items[e].type == EVT_STRUCTURE_DOWN && w.events.items[e].value == STRUCTURE_FLAK;
        }
        lost += lives - w.lives;
    }
    printf("  the bot against flak: %d craft lost, %d turrets down (3 games)\n", lost, down);
    CHECK(lost == 0);
    CHECK(down >= 2);
}

int main(void)
{
    printf("test_structures\n");
    test_growths();
    test_flak();
    test_sites();
    test_growth_in_world();
    test_solid();
    test_bot_and_flak();
    return test_finish();
}
