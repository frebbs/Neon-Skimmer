/* =============================================================================
 * game/campaign_draw.c: what the campaign shows (see campaign.h)
 *
 *   the BRIEFING   over the chosen mission's land, slowly turning: the list
 *                  of missions on the left (won ones with their best score,
 *                  locked ones dim), the chosen one's name, world, goal and
 *                  story on the right, and its map with the target marked;
 *   in flight      the mission and how its goal stands, under the HUD's top
 *                  strip, and the target's ring on the map;
 *   in the middle  the mission's name as it starts, MISSION COMPLETE, and
 *                  why it failed (or CAMPAIGN COMPLETE).
 * Drawing only reads the World (const): see game/world_draw.c.
 * ============================================================================= */

#include "game/world.h"
#include "game/campaign.h"

#include <stdio.h>   /* snprintf */
#include <SDL3/SDL.h>
#include "core/config.h"
#include "core/tuning.h"
#include "game/minimap.h"
#include "game/realms.h"
#include "render/font.h"
#include "render/neon.h"

static const Color HEAD   = { 1.0f, 0.3f, 0.85f, 1.0f };
static const Color TEXT   = { 0.3f, 0.9f, 1.0f, 1.0f };
static const Color DIM    = { 0.3f, 0.6f, 0.8f, 0.8f };
static const Color LOCKED = { 0.3f, 0.45f, 0.6f, 0.45f };
static const Color GOAL   = { 1.0f, 0.72f, 0.2f, 1.0f };
static const Color WARN   = { 1.0f, 0.3f, 0.25f, 1.0f };
static const Color DONE   = { 0.5f, 1.0f, 0.7f, 1.0f };

/* m:ss for a number of seconds ('out' is the caller's array of 'size' bytes). */
static void clock_text(char *out, size_t size, float seconds)
{
    const int s = (int)SDL_ceilf(SDL_max(0.0f, seconds));
    snprintf(out, size, "%d:%02d", s / 60, s % 60);
}

/* The target's ring on the map at the top right (the same place and scale
 * as game/minimap.c draws it): a square of the mission's radius. */
static void draw_ring_on_map(const World *w, Renderer *r, float right, float top)
{
    const MissionDef *d = mission_def(w->campaign.mission);
    const float size = tune.hud_map_size, tile = size / (float)LAND_CELLS, left = right - size;
    const Vec2 at = vec2(left + (float)w->campaign.target_i * tile, top + size - (float)w->campaign.target_j * tile);
    const bool ringed = d->goal == GOAL_AREA || d->goal == GOAL_BURN || d->goal == GOAL_HOLD;
    if (!ringed && d->goal != GOAL_REACH) return;
    const float half = ringed ? ((float)d->radius + 0.5f) * tile : (float)(tune.land_pad_radius + 3) * tile;
    const Vec2 square[4] = { { -half, -half }, { half, -half }, { half, half }, { -half, half } };
    neon_poly(r, square, 4, at, 2.0f, GOAL);
}

/* One row of the list: number and name, the world, and won / open / locked. */
static void draw_list_row(const World *w, Renderer *r, int m, float y)
{
    const Campaign *c = &w->campaign;
    const MissionDef *d = mission_def(m);
    const bool open = campaign_open(&c->progress, m), chosen = m == c->mission;
    const float x = tune.campaign_list_x, size = tune.campaign_list_size;
    const Color col = !open ? LOCKED : chosen ? GOAL : c->progress.done[m] ? DONE : TEXT;
    char text[64];
    if (chosen) font_draw_text(r, ">", vec2(x - size * 1.6f, y), size, FONT_ALIGN_LEFT, GOAL);
    snprintf(text, sizeof text, "%02d  %s", m + 1, d->title);
    font_draw_text(r, text, vec2(x, y), size, FONT_ALIGN_LEFT, col);
    font_draw_text(r, realm_name(realm_of_sector(d->sector)), vec2(x + size * 20.5f, y), size * 0.75f, FONT_ALIGN_LEFT, open ? DIM : LOCKED);
    if (c->progress.done[m]) snprintf(text, sizeof text, "%07d", c->progress.best[m]);
    else snprintf(text, sizeof text, "%s", open ? "OPEN" : "LOCKED");
    font_draw_text(r, text, vec2(x + size * 33.5f, y), size * 0.8f, FONT_ALIGN_RIGHT, c->progress.done[m] ? DONE : open ? TEXT : LOCKED);
}

/* The chosen mission: its name, world, goal and story, and its map. */
static void draw_story(const World *w, Renderer *r)
{
    const Campaign *c = &w->campaign;
    const MissionDef *d = mission_def(c->mission);
    const RealmId realm = realm_of_sector(d->sector);
    const float x = tune.campaign_story_x, size = tune.campaign_story_size, line = size * 1.9f;
    float y = tune.campaign_list_y;
    char text[96];
    snprintf(text, sizeof text, "MISSION %d", c->mission + 1);
    font_draw_text(r, text, vec2(x, y), size * 0.8f, FONT_ALIGN_LEFT, DIM);
    y += line;
    font_draw_text(r, d->title, vec2(x, y + size * 0.6f), size * 2.2f, FONT_ALIGN_LEFT, realm_look(realm)->high);
    y += line * 1.9f;
    snprintf(text, sizeof text, "%s   SECTOR %d OF %d", realm_name(realm), realm_sector_in(d->sector), realm_sector_count());
    font_draw_text(r, text, vec2(x, y), size * 0.8f, FONT_ALIGN_LEFT, DIM);
    y += line * 1.5f;
    for (int k = 0; k < 3; k++, y += line) font_draw_text(r, d->brief[k], vec2(x, y), size * 0.75f, FONT_ALIGN_LEFT, TEXT);
    y += line * 0.6f;
    font_draw_text(r, "GOAL", vec2(x, y), size * 0.7f, FONT_ALIGN_LEFT, DIM);
    y += line * 0.8f;
    font_draw_text(r, d->goal_text, vec2(x, y), size * 0.85f, FONT_ALIGN_LEFT, GOAL);
    y += line * 1.2f;
    if (c->progress.done[c->mission]) {
        snprintf(text, sizeof text, "WON. BEST %07d", c->progress.best[c->mission]);
        font_draw_text(r, text, vec2(x, y), size * 0.8f, FONT_ALIGN_LEFT, DONE);
    }
    /* Its map, the target marked, under the story. */
    const float right = x + tune.hud_map_size, top = y + line;
    minimap_draw(w, r, right, top);
    draw_ring_on_map(w, r, right, top);
}

static void draw_briefing(const World *w, Renderer *r)
{
    const Campaign *c = &w->campaign;
    const float cx = (float)GAME_WIDTH * 0.5f;
    renderer_rect(r, vec2(cx, (float)GAME_HEIGHT * 0.5f), (float)GAME_WIDTH, (float)GAME_HEIGHT, (Color){ 0.0f, 0.0f, 0.03f, 0.62f });
    const float big = tune.hud_message_size;
    font_draw_text(r, "CAMPAIGN", vec2(cx, big * 1.2f), big * 0.9f, FONT_ALIGN_CENTER, HEAD);
    char text[64];
    snprintf(text, sizeof text, "THE WARDEN RELAY   %d OF %d MISSIONS WON", campaign_done_count(&c->progress), (int)MISSION_COUNT);
    font_draw_text(r, text, vec2(cx, big * 2.15f), big * 0.3f, FONT_ALIGN_CENTER, DIM);
    for (int m = 0; m < MISSION_COUNT; m++) draw_list_row(w, r, m, tune.campaign_list_y + (float)m * tune.campaign_list_step);
    draw_story(w, r);
    const bool ready = c->brief_time >= tune.campaign_brief_delay;
    font_draw_text(r, "UP / DOWN: CHOOSE A MISSION   FIRE: FLY IT   ESC: PAUSE", vec2(cx, (float)GAME_HEIGHT - big * 0.9f), big * 0.3f,
                   FONT_ALIGN_CENTER, ready ? TEXT : DIM);
}

/* Under the goal line: an arrow the way the target pad lies from where
 * the camera faces (up: straight ahead), and how many tiles off it is. */
static void draw_target_arrow(const World *w, Renderer *r, float y)
{
    const MissionDef *d = mission_def(w->campaign.mission);
    if (d->goal == GOAL_CLEAN || d->goal == GOAL_HUNT || !w->alive) return;
    const float tile = tune.land_tile_size;
    const float dx = (float)land_delta((int)SDL_floorf(w->craft.pos.x / tile), w->campaign.target_i);
    const float dz = (float)land_delta((int)SDL_floorf(w->craft.pos.z / tile), w->campaign.target_j);
    const float a = SDL_atan2f(dx, dz) - w->cam_yaw;   /* 0: ahead; a quarter turn: to the right */
    const float s = tune.hud_text_size * 0.5f, cx = (float)GAME_WIDTH * 0.5f;
    const Vec2 tip = vec2(SDL_sinf(a) * s, -SDL_cosf(a) * s), side = vec2(-tip.y * 0.6f, tip.x * 0.6f);
    const Vec2 arrow[3] = { tip, vec2(-tip.x * 0.6f + side.x, -tip.y * 0.6f + side.y), vec2(-tip.x * 0.6f - side.x, -tip.y * 0.6f - side.y) };
    neon_poly(r, arrow, 3, vec2(cx - s * 2.5f, y), 2.0f, GOAL);
    char text[32];
    snprintf(text, sizeof text, "PAD %d", (int)SDL_sqrtf(dx * dx + dz * dz));
    font_draw_text(r, text, vec2(cx - s, y), s * 1.3f, FONT_ALIGN_LEFT, GOAL);
}

/* Under the top strip: the mission and how its goal stands. */
static void draw_goal_line(const World *w, Renderer *r)
{
    const Campaign *c = &w->campaign;
    const MissionDef *d = mission_def(c->mission);
    const float size = tune.hud_text_size * 0.7f, y = tune.hud_strip_height + size * 1.4f;
    char state[48] = "", clock[16], text[128];
    const float left = campaign_time_left(w);
    clock_text(clock, sizeof clock, left);
    switch (d->goal) {
    case GOAL_CLEAN: snprintf(state, sizeof state, "CLEAN THE LAND  %s", left >= 0.0f ? clock : ""); break;
    case GOAL_AREA:  snprintf(state, sizeof state, "RING %d TILES %d TREES  %s", campaign_blight_near(w, d->radius), campaign_trees_near(w, d->radius), left >= 0.0f ? clock : ""); break;
    case GOAL_BURN:  snprintf(state, sizeof state, "%d BLIGHTED TREES IN THE RING", campaign_trees_near(w, d->radius)); break;
    case GOAL_HOLD:  snprintf(state, sizeof state, "HOLD %s  RING %d/%d", clock, campaign_blight_near(w, d->radius), tune.campaign_hold_tolerance); break;
    case GOAL_REACH: snprintf(state, sizeof state, "LAND ON THE FAR PAD   NO PAD REFUELS"); break;
    case GOAL_HUNT:  snprintf(state, sizeof state, "HUNTERS %d/%d", c->hunters, d->amount); break;
    case GOAL_COUNT: break;
    }
    snprintf(text, sizeof text, "%s   %s", d->title, state);
    const bool late = left >= 0.0f && left < 20.0f && d->goal != GOAL_HOLD;
    font_draw_text(r, text, vec2((float)GAME_WIDTH * 0.5f, y), size, FONT_ALIGN_CENTER, late ? WARN : GOAL);
    draw_target_arrow(w, r, y + size * 2.2f);
}

/* Why the game ended, in words. */
static const char *end_words(const World *w)
{
    switch (w->campaign.result) {
    case CAMPAIGN_FAIL_TIME: return "THE TIME RAN OUT";
    case CAMPAIGN_FAIL_SITE: return "THE BLIGHT REACHED THE RING";
    case CAMPAIGN_FAIL_FUEL: return "DOWN AND DRY AWAY FROM THE PAD";
    case CAMPAIGN_FAIL_LAND: return "THE BLIGHT HAS TAKEN THE LAND";
    case CAMPAIGN_ALL_DONE:  return "THE FIVE WORLDS ARE FREE";
    case CAMPAIGN_WON:
    case CAMPAIGN_FLYING:    break;
    }
    return "NO CRAFT LEFT";
}

/* The words in the middle. */
static void draw_middle(const World *w, Renderer *r)
{
    const Campaign *c = &w->campaign;
    const MissionDef *d = mission_def(c->mission);
    const float cx = (float)GAME_WIDTH * 0.5f, cy = (float)GAME_HEIGHT * 0.3f, big = tune.hud_message_size;
    char text[64];
    if (w->phase == PHASE_WAVE_INTRO) {
        const RealmId realm = realm_of_sector(d->sector);
        font_draw_text(r, d->title, vec2(cx, cy - big), big, FONT_ALIGN_CENTER, realm_look(realm)->high);
        font_draw_text(r, d->goal_text, vec2(cx, cy + big * 0.4f), big * 0.4f, FONT_ALIGN_CENTER, GOAL);
        font_draw_text(r, realm_name(realm), vec2(cx, cy + big * 1.0f), big * 0.3f, FONT_ALIGN_CENTER, DIM);
    } else if (w->phase == PHASE_WAVE_CLEAR) {
        font_draw_text(r, "MISSION COMPLETE", vec2(cx, cy - big * 0.5f), big * 0.8f, FONT_ALIGN_CENTER, DONE);
        snprintf(text, sizeof text, "%s   +%d", d->title, c->last_score);
        font_draw_text(r, text, vec2(cx, cy + big * 0.5f), big * 0.35f, FONT_ALIGN_CENTER, TEXT);
    } else if (w->phase == PHASE_GAME_OVER) {
        const bool won = c->result == CAMPAIGN_ALL_DONE;
        font_draw_text(r, won ? "CAMPAIGN COMPLETE" : "MISSION FAILED", vec2(cx, cy - big * 0.5f), big * (won ? 0.9f : 1.0f), FONT_ALIGN_CENTER, won ? DONE : HEAD);
        font_draw_text(r, end_words(w), vec2(cx, cy + big * 0.35f), big * 0.35f, FONT_ALIGN_CENTER, won ? TEXT : WARN);
        if (w->phase_time >= tune.game_over_input_delay) {
            font_draw_text(r, "FIRE: TO THE BRIEFING   ESC: TITLE", vec2(cx, cy + big * 0.9f), big * 0.35f, FONT_ALIGN_CENTER, DIM);
        }
    }
}

void campaign_draw(const World *w, Renderer *r)
{
    if (w->campaign.briefing) {
        draw_briefing(w, r);
        return;
    }
    if (w->phase != PHASE_GAME_OVER) draw_goal_line(w, r);
    draw_ring_on_map(w, r, (float)GAME_WIDTH - tune.hud_margin, tune.hud_strip_height + tune.hud_margin);
    draw_middle(w, r);
}
