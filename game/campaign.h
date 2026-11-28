/* =============================================================================
 * game/campaign.h: the CAMPAIGN, a chain of hand-made missions
 *
 * The fourth way to play (MODE_CAMPAIGN, engine 0.16; its words are in
 * game/modes.def). A campaign game opens on a BRIEFING: the list of the
 * missions (game/missions.def) with the ones already won and their best
 * scores, and the chosen one's story and goal, over its land. Up and down
 * (or the mouse wheel) choose among the open ones; FIRE flies it.
 *
 * A mission is a sector with its own land (a fixed seed), its own start
 * (the blight's sources, the seeders, extra blight near a target pad, the
 * fuel) and its own GOAL, judged every tick (campaign_update). Won: a bonus,
 * MISSION COMPLETE, then the briefing again with the next mission chosen,
 * the score carried on. After the last mission: CAMPAIGN COMPLETE, and the
 * run's score goes in the campaign's table. Failed (the goal cannot be met
 * any more, the land is lost, or no craft is left): game over.
 *
 * WHAT IS KEPT (CampaignProgress): which missions are won and the best score
 * of each. The rules never touch a file: a won mission is an event
 * (EVT_MISSION_DONE, value = mission score * CAMPAIGN_EVENT_STRIDE + its
 * number) that the engine's stats keep as one record a mission
 * (game/stats.def, saved in stats.cfg), and the engine hands those back to
 * the game at the start of every campaign game (the GAME_READ_STATS hook:
 * skimmer_read_stats). A cheated run's events are never counted, so a cheat
 * opens nothing.
 *
 * Everything here is part of the World (plain data, no pointers it owns).
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "input/input.h"        /* Input: the briefing's choosing */
#include "render/renderer.h"    /* Renderer: the briefing's drawing */

/* Declared, not defined, here: game/world.h includes this file for the
 * Campaign inside the World, so the World cannot be complete yet. A pointer
 * to a declared struct is all these functions need. */
typedef struct World World;
struct Stats;                   /* systems/stats.h */

/* What wins a mission (the goal column of game/missions.def). */
typedef enum MissionGoal {
    GOAL_CLEAN,   /* the whole land clean */
    GOAL_AREA,    /* the ring round the target pad clean: ground and trees */
    GOAL_BURN,    /* every blighted tree in the ring round the target pad burnt */
    GOAL_HOLD,    /* the ring kept (nearly: tune.campaign_hold_tolerance) free of blight for 'amount' seconds */
    GOAL_REACH,   /* landed on the target pad, on the fuel given */
    GOAL_HUNT,    /* 'amount' hunters brought down */
    GOAL_COUNT
} MissionGoal;

typedef enum MissionId {
#define GAME_MISSION(id, ...) MISSION_##id,
#include "game/missions.def"
#undef GAME_MISSION
    MISSION_COUNT
} MissionId;

/* The won-mission event's value: score * stride + the mission's number.
 * game/stats.def's records undo it (SKIMMER_MISSION_BEST); a test checks the two agree. */
enum { CAMPAIGN_EVENT_STRIDE = 16, CAMPAIGN_MISSIONS_MAX = CAMPAIGN_EVENT_STRIDE };
_Static_assert((int)MISSION_COUNT <= (int)CAMPAIGN_MISSIONS_MAX, "game/missions.def: more missions than the event value can carry");

/* One mission, as game/missions.def lists it. */
typedef struct MissionDef {
    int         sector;       /* the sector it is flown as: its world, its wind, the blight's pressure */
    Uint64      seed;         /* its land */
    MissionGoal goal;
    int         amount;       /* seconds (HOLD) or hunters (HUNT) */
    int         pad;          /* the target pad (-1: the outpost farthest from home) */
    int         radius;       /* tiles round the target that count */
    float       time_limit;   /* seconds to win it in; 0: none */
    float       fuel;         /* share of the tank at the start */
    int         sources;      /* blight sources (-1: the sector's usual) */
    int         seeders;      /* seeders (-1: the sector's usual) */
    int         near;         /* extra blight near the target */
    const char *title, *goal_text;
    const char *brief[3];
} MissionDef;

/* What the player has done: kept between games (see above). */
typedef struct CampaignProgress {
    bool done[MISSION_COUNT];   /* won at least once */
    int  best[MISSION_COUNT];   /* the best score it was won with */
} CampaignProgress;

/* How the last mission ended, for the words on the screen. */
typedef enum CampaignResult {
    CAMPAIGN_FLYING,       /* not over (or over the usual way: no craft left) */
    CAMPAIGN_WON,          /* this mission won */
    CAMPAIGN_ALL_DONE,     /* the last mission won: the campaign is complete */
    CAMPAIGN_FAIL_TIME,    /* the time ran out */
    CAMPAIGN_FAIL_SITE,    /* the blight reached the ring it had to be kept from */
    CAMPAIGN_FAIL_FUEL,    /* down and dry away from the target pad */
    CAMPAIGN_FAIL_LAND,    /* the blight took too much of the land */
} CampaignResult;

/* The campaign's part of the World. */
typedef struct Campaign {
    CampaignProgress progress;
    int   mission;          /* the mission chosen (on the briefing) or being flown */
    bool  briefing;         /* the briefing screen is up: nothing flies */
    float brief_time;       /* seconds the briefing has been up */
    float time;             /* seconds of the mission's PLAYING phase */
    int   start_score;      /* the score when it began: its own score is the gain since */
    int   last_score;       /* what the mission just won scored (for MISSION COMPLETE) */
    int   hunters;          /* hunters brought down in it */
    int   target_pad;       /* the pad it is about (an index into the land's pads) */
    int   target_i, target_j;   /* that pad's middle corner */
    float fuel_cap;         /* REACH: the fuel can only go down (no pad refuels); < 0: no cap */
    CampaignResult result;
} Campaign;

/* ---- the missions -------------------------------------------------------- */

const MissionDef *mission_def(int mission);   /* NULL out of range */
const char       *mission_goal_name(MissionGoal goal);   /* "CLEAN", "HOLD"...: for the briefing */

/* True if 'mission' may be flown: the first, and any after one won. */
bool campaign_open(const CampaignProgress *p, int mission);

/* How many missions are won. */
int campaign_done_count(const CampaignProgress *p);

/* The progress the engine's stats hold (the mission records of game/stats.def). */
void campaign_read_progress(CampaignProgress *p, const struct Stats *stats);

/* ---- the rules (game/world.c calls these in MODE_CAMPAIGN) --------------- */

/* World_start's campaign: the briefing, with the first open mission not yet won chosen. */
void campaign_begin(World *w);

/* Puts 'p' in the World and chooses afresh (the engine's hook, play again). */
void campaign_set_progress(World *w, const CampaignProgress *p);

/* The GAME_READ_STATS hook (game/game_info.h): the engine's records of the
 * missions, at the start of every played game. Only a campaign reads them. */
void skimmer_read_stats(World *w, const struct Stats *stats);

/* While the briefing is up: choosing, and FIRE to fly. True while it is
 * still up (the World does nothing else this tick). */
bool campaign_update_briefing(World *w, const Input *in, float dt);

/* Starts mission 'mission' (it need not be open: the tests fly any). */
void campaign_launch(World *w, int mission);

/* Once a tick after the World's own update (not during the briefing):
 * the fuel cap, the goal and the end of a mission. */
void campaign_update(World *w, float dt);

/* ---- what the screen shows ----------------------------------------------- */

/* Tiles of blight, and blighted trees, within 'radius' tiles of the target. */
int campaign_blight_near(const World *w, int radius);
int campaign_trees_near(const World *w, int radius);

/* Seconds left to win the mission (HOLD: until it is won); < 0: no limit. */
float campaign_time_left(const World *w);

/* The briefing, the goal line under the HUD's top strip, and the words in
 * the middle (the mission's name, MISSION COMPLETE, why it failed):
 * game/campaign_draw.c, called by world_draw in MODE_CAMPAIGN. */
void campaign_draw(const World *w, Renderer *r);
