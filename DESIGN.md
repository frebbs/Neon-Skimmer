# Neon Skimmer: design

Neon Skimmer is a 3D flight game in the style of the late 1980s. A heavy thrust craft skims low over a glowing landscape to
stop a blight that spreads across the land. It is built on Neon Kit, and it is also the engine's first 3D-projected game,
which tests how far the engine can stretch.

## Inspiration, and what is our own
The game belongs to the family of 1987-era home-computer flight games, with *Lander* on the Acorn Archimedes as its
nearest relative: one craft, gravity and inertia, steered by the mouse over a landscape seen from behind. Mark Moxon's
annotated source of that game is read to understand the techniques of the period (projecting a landscape, drawing it
from back to front, a simple flight model). No code, data, constants, layouts, art or sound are taken from it. The name, the
world, the look, the threat, the story and the missions belong to Neon Skimmer.

Decided 2026-11-28: the name is **Neon Skimmer**. The goal is a **spreading threat**, and the controls are **mouse-first**
with **full gamepad support**. The default handling keeps the **faithful feel** of the period (heavy, momentum-driven, hard
to master), and **piloting options** give a more forgiving flight. Piloting is chosen separately from the difficulty.

## Pillars
1. **The flight is the game.** Gravity, thrust and inertia, with nothing to dampen them. Flying well is the skill, and a
   crash comes from the player's own mistake, never from the camera or the controls.
2. **Low is dangerous and rewarding.** The blight lives on the ground: it has to be fought close to the land, where one
   slip ends a life.
3. **A world worth crossing.** A large landscape that wraps at its edges, with places on it that matter (home pads, sites
   to protect, the blight's sources). Story, missions and places to visit are built on this later.
4. **Neon vectors.** A dark world drawn in glowing lines and fills, with hot colour where the action is.

## The craft and its flight
- The **mouse sets the craft's attitude**: moving the pointer away from the centre tips the craft in that direction.
  Distance from the centre gives the tilt, direction gives the heading. Steering never changes speed directly: thrust does.
- **Left button: main thrust** along the craft's axis. Pointing it away from straight down turns lift into sideways speed.
  **Middle button: a gentler thrust** (a share of the full, just above what holds a level craft up) for fine hovering.
  **Right button: fire** (not built yet).
- Constant **gravity**, a little **air drag**, and **momentum** that carries on after thrust stops.
- **Fuel** burns while thrusting and is refilled on a home pad. Running dry means falling.
- **Landing**: touching the ground slowly and nearly level is a landing, and anything else is a crash. Crash speed and
  angle limits are tuning values.
- All of these numbers live in `data/tuning.cfg` and are found by playing, not copied.

### The height hold (decided 2026-11-28)
Aiming by leaning forward fights the flying (the lean also speeds the craft up and costs height near the ground), so
the craft has a **height hold**, on by default (`hold_default`):
- an autopilot works the engine to keep the craft a set height over the ground, looking ahead along its travel so it
  climbs before a hill;
- with it on, the thrust buttons change the held height (left button / Space / pad A up; middle button / Shift / left
  shoulder down); lowered to 0 it brings the craft down gently and lands it;
- E (pad Y) switches it off for the full 1987 feel, and on again at the height the craft is at.
- The **guns point below the nose** (`shot_pitch_degrees`, 30), so a level craft hits the ground ahead, and an **aim
  marker** on the ground (the square a shot cleans) shows where the shots will land, from their real arc.

### Piloting options (separate from the difficulty)
The difficulty sets what the world does: the speed of the spread, the enemies, the fuel. Piloting sets how the craft
responds to its pilot. Any piloting option can go with any difficulty.
- **Classic:** the faithful feel. Direct attitude control, no assistance, strict landing limits.
- **Assisted:** the attitude eases towards where the pilot points instead of snapping there. There is a little more drag,
  so the craft drifts less, and the landing limits are wider.
- **Steady** (decided 2026-11-28): as Assisted, and it levels itself. Let go with the engine burning, it leans against
  its drift (`pilot_level_brake`, at most `pilot_level_max_lean` of the full lean, inside the landing tilt) and comes
  to a stop. With the hold off, the gentle thrust holds the height (`pilot_hover`). Classic and Assisted have 0 in
  those rows.
- Each option is a set of tuning values, not separate code paths, so all three run the same rules.
- **One score table for all options** (decided 2026-11-28). A run flown on Assisted or Steady at any moment carries that
  word beside its craft (the most helpful option flown; engine 0.17's `GAME_SCORE_MARK`, `game/options.c`).
- Chosen on the settings screen (PILOTING, engine 0.11's game settings), beside MOUSE SPEED and INVERT AIM.

### Controls (decided 2026-11-28: mouse-look)
Leaning with the pointer and aiming by leaning proved too hard, so the game uses **mouse-look**, the layout of modern
flight and shooting games: the mouse turns the camera (the facing, the way to fly and to fire) and tips the aim nearer
or farther; the left button fires; W A S D lean the craft relative to the view; Space and Shift climb and descend (the
height hold's height, or thrust with the hold off); E switches the hold. The engine captures the pointer while playing
(`GAME_MOUSE_LOOK`, engine 0.9). Gamepad: left stick flies, right stick looks and aims. The guns follow the aim, not
the craft's lean. The camera no longer swings by itself (`view_follow_rate` 0).

The game lists its own actions in `game/actions.def` (engine 0.10): FIRE, FLY FORWARD / BACK, SLIDE LEFT / RIGHT, CLIMB,
DESCEND, HEIGHT HOLD, TURN LEFT / RIGHT, AIM FARTHER / NEARER, with default keys, pad buttons and the left mouse button on
FIRE, and four axes (MOVE_X, MOVE_Y, LOOK_X, LOOK_Y). The arrow keys turn and aim, so it can be flown without a mouse.
The controls screen shows these words and rebinds every key, pad button and mouse button. The left trigger is CLIMB's
second binding and gives thrust as far as it is pulled (engine 0.11's `input_amount`).

### Controls (earlier, replaced by mouse-look)
- **Mouse (the default):** as above. The pointer is captured and its movement per tick steers the craft.
- **Gamepad:** the left stick sets the attitude (its deflection gives the tilt, the same mapping as the mouse's distance
  from the centre). A is full thrust and the left shoulder is the gentle thrust. Once the engine reads analog triggers,
  the right trigger becomes analog thrust.
- **Keyboard (fallback):** the arrows or WASD lean the craft. Space is full thrust and Shift is the gentle thrust.
  Assisted piloting is recommended with it.
- Whichever device moved last steers, so the mouse and a pad can be swapped at any moment.

## The world
- A **height-map landscape** made from the seed: a square grid that wraps, so flying off one edge brings the craft back on
  the opposite edge. There are hills, valleys, flat ground and sea (sea level clamps the land).
- **The chase camera** (decided 2026-11-28) sits behind and above the craft. It swings round to face the way the craft
  travels over the ground, faster the faster it goes, and holds still when the craft is nearly still. The controls
  follow it: the pointer pushed up the screen leans the craft away from the camera, whichever way that is. A follow rate
  of 0 (`view_follow_rate`) gives the period's fixed view that always faces north.
- The land is drawn as **tiles projected to the screen**, all of the scene (tiles, trees, the craft and its shadow)
  sorted by depth and drawn from farthest to nearest, within a reach that fades into fog.
- **Trees** grow in forests placed by a slow noise over the land, never in the sea, on the pad or on steep ground. There
  are two kinds, neon spires and orbs. They are solid, so flying into one is a crash. They are what the blight will
  spread into.
- **Objects on the land** are low-poly vector shapes, also projected and depth-sorted: home pads, structures, growths of the
  blight and enemy craft.

## Worlds and sectors (decided 2026-11-28)
The waves became **sectors**: each is a new land, and every `realm_sectors` (3) sectors the craft moves on to a new
**world** (`game/realms.def`; "realm" in the code, as `World` is the game's state). After the last world the first
comes round again, with the blight's pressure still rising by sector number.

| World | Land | Its own rule |
|---|---|---|
| VERDANT | green valleys, a little sea, forests | none: the teaching world |
| DUNES | low rolling sand, no sea, few trees, two outposts | a strong wind (a new direction each sector); the blight a little faster |
| REEF | half sea: islands, six outposts, dense trees | one more blight source; slower spread; land on the islands |
| CRAGS | tall sharp peaks, narrow valleys | a crosswind; the fastest spread; one more source |
| FROST | gentle ice fields, wide | a breeze; slow spread, three more sources |

What a world changes is tuning (a column per world of the land_*, tree_density and realm_* rows) and its vector
colours (`game/realms.c`: land outline by height, sea, trees). The intro names the world and, on its first sector,
says what it is like; the last sector ends with "<WORLD> IS CLEAN". The camera rises over high ground behind the craft.

## Enemies (decided 2026-11-28)
The blight has craft of its own (`game/enemies.h`), vector shapes like everything else:
- **Seeders** drift low over the land, wandering, and every `seeder_seed_time` seconds plant a new blighted tile under
  themselves. A sector cannot end while one is left: they are the blight's source, so they come first. Each sector
  starts with more (`seeders_base`, `seeders_per_sector`), and a world may add some (`realm_seeders`). The HUD
  counts them under the blight's share; the map shows them.
- **Hunters**, from sector `hunter_first_sector` on, make **attack runs**: in to `hunter_range` of the craft, a
  little below it, a burst of `hunter_burst` slow glowing bolts at where the craft is, then away for `hunter_rest`
  seconds. A bolt that reaches the craft destroys it; a craft that keeps moving slips them. A world allows a number at
  once (`realm_hunters`: two in CRAGS and FROST).
- One shot brings either down (`seeder_hit_radius`, `hunter_hit_radius`), for points and an explosion.
- Seeders start within `seeder_spawn_reach` tiles of the home pad (and at least `blight_source_distance` away), so the
  first fight is near home; the blight's sources fall anywhere on the land.

## On the ground (decided 2026-11-28)
Three kinds of thing stand on the land (`game/structures.h`, `game/ground.h`), each a vector shape, solid (flying into
one is a crash), with a health bar and a mark on the map:
- **Growths:** a thorn spire rises where the blight is thick, from sector 2 on: 17 of the 25 tiles round a tile, looked
  for every 4 s. At most 1/2/3/4 stand at once, by difficulty. It takes 12 s to grow and keeps its own tile blighted;
  after that it launches a seeder every 35 s, but not while 6 or more seeders are about. It takes 4 hits and scores
  600; burning it cleans the tiles round its root. **A sector cannot end while a growth stands.**
- **Sites:** 3 a sector, on clean dry land, away from pads, trees and the blight, at least 16 tiles apart. With every
  tile round a site blighted it loses 3% of its health a second; a hunter's bolt that reaches it takes 20% and stops
  there. A lost site costs 1,500 points (times the difficulty) and 25% of the sector's clear bonus, and stays as a grey
  ruin. Each site still standing at a sector's end is worth 300. **Losing every site ends the game** ("EVERY SITE IS
  LOST"; `site_all_lost_ends = 0` turns that off).
- **Flak:** turrets rise on thick blight from sector 4 (DUNES) on, at most 1/2/3/4 at once. A turret fires a slow shell
  every 3.5 s at a craft within 1,500 units that is less than 650 above it, aimed half the craft's travel ahead; a
  burst within 110 units destroys the craft. Above the ceiling the craft is safe, and turrets hold fire at a craft on a
  pad. One takes 3 hits and scores 450. Flak does not block a sector's end; its shells are cleared when the sector ends.
- What hurts them: every shot is 1 hit, a scatter pellet 0.4; the lance strikes one on its line; a mortar burst does
  2 hits to anything in its blast (the shell passes through and bursts beside it).
- The look for thick blight tries `structure_check_tries` random tiles of the land (192 on 256 x 256 tiles, the same
  share of the land as 48 on 128 x 128).

## Guardians (decided 2026-11-28)
The last sector of each world (3, 6, 9, 12, 15, then round again) ends with that world's guardian
(`game/guardians.h`). It comes in when the land is first clean, or 45 s into the sector, and the sector cannot end
until it is down.

| World | Guardian | How it fights | Its line |
|---|---|---|---|
| VERDANT | THE BROODHIVE | drifts round the craft, plants groves of blight under itself, drops seeders, fires fans of bolts | IT SOWS THE BLIGHT WHERE IT FLIES |
| DUNES | THE DUNE RAM | circles low over the sand, rears as a warning, then charges; touching it is a crash | WHEN IT REARS IT CHARGES. GET OUT OF ITS WAY |
| REEF | THE TIDE SERPENT | leaps out of the sea past the craft and spits bolts at the top; under the waves no shot or lock reaches it | UNDER THE WAVES NO SHOT CAN REACH IT |
| CRAGS | THE CRAG BASTION | hops from peak to peak; while perched it fires bursts that lead the craft | IT LEADS ITS SHOTS. NEVER FLY STRAIGHT |
| FROST | THE SHARD MOTHER | hovers round the craft, sends out shards (hunters) and fires rings of bolts | HER SHARDS HUNT YOU. BRING HER DOWN |

Hit points on Normal are 40/45/32/45/50, times 0.7/1/1.3/1.6 by difficulty, and +50% each time round the five worlds.
Damage per strike: pulse 1, scatter 1 a pellet, lance 4, mortar 6, seeker 3. Points 3,000 to 7,000; it leaves 3
upgrade crates and an explosion three times the normal size; each has an achievement (HIVE BREAKER, RAM TAMER,
SERPENT SLAYER, PEAK CLEARED, SHATTERED). It lives in the enemy pool, so every weapon and the lock find it.

## The craft and its arsenal (decided 2026-11-28)
**Three craft**, each of the game's own design (`game/craft_shape.c`) with its own handling and loadout (the craft_* and
loadout_* rows):

| | Shape | Handling | Loadout | Opens |
|---|---|---|---|---|
| THE SKIMMER | a delta wing: pointed fuselage, glass canopy, swept wings with turned-down tips, two engine pods, a fin | as tuned | a bit of everything | always |
| THE KESTREL | a needle: forward-swept wings, canards, a V tail, one big engine | more thrust, a quick lean, less drag; a small tank, tight landings | lance-heavy | reaching the DUNES |
| THE HAULER | a broad lifting body, four engine pods, a chin turret | sluggish, more drag; a big tank, forgiving landings, a bigger rack | mortar-heavy | the achievement HUNTER ACE (8 hunters over any games) |

Each draws its engines' glow and flame with the thrust, wingtip lights blinking in turn and the guns' flash, and leans
with the craft (the engine's `mesh3_draw_oriented`). The launch screen shows the chosen one as a turning 3D model. The
shadow is the craft's outline, fading as it settles.

**Five weapons** (`game/arsenal.h`), on a rack at the bottom right of the HUD (slots placed by the engine's
`ui/inventory.h`): each shows its sign, its number key, its rounds and its level as pips.

| | Does | Each level |
|---|---|---|
| PULSE | the standard shot; never runs out | faster; at 3, two at once |
| SCATTER | a spread of pellets: a patch of blight at a time | two more pellets |
| LANCE | a straight beam that strikes at once: the answer to a hunter | a wider spot cleaned where it strikes |
| MORTAR | a heavy shell that bursts: a wide circle cleaned, blighted trees and enemies near it caught | a tile wider |
| SEEKER | missiles that turn after the locked target | one more in a salvo |

A trigger pull spends one round (not the PULSE's); an empty weapon gives way to the PULSE. Choosing: the number keys,
NEXT / PREVIOUS (Tab or R / `), pad RB, and the mouse wheel. **Crates** float over the land: a
downed seeder often leaves ammo, a downed hunter an upgrade (or a double load of ammo for a weapon at the top), and every
outpost holds a supply crate each sector. A crate is collected by flying over it, up to `pickup_reach_above` high, so
the craft need not skim the trees. Every number is a column of the weapon_* rows.

**The mouse wheel** (engine 0.14) is bound to NEXT and PREVIOUS WEAPON, a notch down and up.

## Target lock (decided 2026-11-28)
Shots fall, and the aim box shows only where they land, so hitting a flying enemy by eye is hard. The guns help,
by as much as the difficulty and the **TARGET LOCK** setting allow (`game/lock.h`):
- The **target** is the enemy, flying or low, nearest the line the guns point along, within `lock_cone_degrees` and
  `lock_range`. Corner brackets close on it as the lock builds; held `lock_time` seconds, it is **locked** (red, LOCK).
- The **lead sight** is a ring where the guns must point for a shot (falling, and carrying the craft's speed) to meet
  the target where it will be; a small cross shows where they point now. Put the cross in the ring.
- On **AUTO**, a shot fired while locked is turned onto the lead, if that is within `lock_assist_degrees` of the guns.
  The player still has to point near the target and keep it there.
- The difficulty sets the cone, the lock's time and the turn: generous on Easy, none on Insane (the sight only).
  The setting has three values: AUTO, SIGHT ONLY, OFF. The demo flies with AUTO.
- **Every weapon** (decided 2026-11-28) has its own solution: the PULSE and the SCATTER's centre at the shot's speed
  (pellets for `scatter_life`), the MORTAR's slower shell at `mortar_speed` for `mortar_life`, and the LANCE and
  SEEKER straight at the target. The lead sight shows the solution for the weapon in hand, in that weapon's colour.
  The turn is `lock_assist_degrees` (per difficulty) x `lock_weapon_assist` (per weapon: the mortar 1.5). A seeker
  salvo launches towards a locked target.
- A **guardian** is a target like any enemy, except the TIDE SERPENT under the waves. Growths and flak turrets on the
  ground are not: they stand still, so the aim box already shows where a shot lands (TECH_DEBT TD-013).
- The guns can now point a little above level (`aim_min_degrees` -12), so a hunter can be hit without the lock.

## Each world's pictures (sprite mode, 2026-11-28)
In GRAPHICS: SPRITES each world's land has its own pictures (VERDANT moss, heather, rock and a night sea; DUNES rippled
sand, packed sand, sandstone and a dry cracked hollow; REEF beach, green cover, mossy volcanic rock and a glowing lagoon;
CRAGS scree, blue granite, pale rock and a mountain lake; FROST snow crust, snow field, glacier ice and a dark frozen
sea), dimmed to the night look and tiling without seams.

## Each world's props (decided 2026-11-28)
Each world grows its own props, a main kind and a few of another: VERDANT spires and orbs; DUNES cacti among dry
spires; REEF palms among orbs; CRAGS rock needles among hardy spires; FROST ice crystals among frosted spires. All are
trees to the rules: solid, taken by the blight, burnt once blighted; each kind has its own height and solid width
(tune.tree_kind_height, tree_hit_radius). The sky behind the land takes the world's tint, brightest at the horizon:
warm over DUNES, cold over FROST.

## Safe landing spots
Decided 2026-11-28: the land has **safe pads**. The home pad is in the middle of the world, and `land_outposts` outpost
pads (8 in VERDANT, 4 DUNES, 12 REEF, 6 CRAGS, 8 FROST) sit on dry ground, at least `land_outpost_spacing` tiles from each other. Every pad is flat, refuels a
craft resting on it, and is **never taken by the blight** (nor is the ground just round it). Anywhere else, touching
down on the blight, or the blight spreading under a landed craft, destroys the craft.

## The threat: the blight
- Each sector the blight starts from a few **sources** (more each sector, and a world may add some), on land and at least `blight_source_distance`
  tiles from the home pad. Through the wave intro it waits; then it **spreads from tile to tile** at seeded steps,
  faster in later waves and on harder levels. It never takes the sea or the pads.
- **It gets into the trees.** A tree on blighted ground is blighted for good (crimson and magenta), and takes its tile
  back at every step until it is shot down.
- **Shooting:** FIRE sends shots from the guns, below the nose, with the craft's own speed, falling under gravity. The
  aim marker shows where they land. A shot on the ground cleans the tiles round where it lands; a shot into a blighted
  tree burns it; a healthy tree only stops it.
- **A sector ends** when no tile and no tree is blighted, no seeder is left, no growth stands and the world's guardian
  (in its last sector) is down (a bonus by sector number). **The game is lost** when the blight
  covers `blight_lose_share` of the land, or with the last craft.
- **The map** in the top right corner shows the blight, the pads and the craft (north up); under it, the share of the
  land the blight holds.
- Enemy craft that seed new blight and attack: see "Enemies" above.

## How it maps to the engine's fixed shape
- **Modes:** Classic (the same lands every game), Endless (new lands every game), Daily (the lands of the day). Each
  sector's land comes from the game's seed and the sector's number. The **campaign** is the fourth (engine 0.16's
  `MODE_CAMPAIGN`; see "The campaign" below).
- **Difficulties:** the engine's four scale gravity forgiveness, fuel, spread speed and enemy aggression.
- **Three craft:** heavier, balanced and lighter handling (thrust, fuel, mass). This fits the engine as it is.
- **Events, stats, achievements:** blight cleared, landing made, pads reached, waves cleared and so on, through the lists in
  `game/`.

## The look with pictures (decided 2026-11-28)
Generated art (Z-Image-Turbo on the local ComfyUI, `assets/SOURCES.md`) packed in one atlas (`tools/build_atlas.py`,
`game/art_atlas.h`): textured ground (moss lowland, violet heath, cracked rock with magenta veins on the peaks, a dark
sea, the crimson blight, an amber pad plate) and pictures of the trees, healthy and blighted, standing as billboards.
With pictures on there is **no grid** (`land_line_textured` = 0); with GRAPHICS set to VECTOR, or no atlas file, the game
is the neon wireframe it was. The craft, shots, aim marker and HUD stay neon vectors either way.

## The technical approach
- **The rules stay 2D-free and pure.** The World holds the craft's 3D position, velocity and attitude, the height map and
  the blight grid. It is updated from seed and input alone, so the tests can fly whole games headless.
- **3D in the game, at first.** The engine's renderer batches 2D triangles and has no depth buffer. The game projects its
  own points through a simple perspective camera and sorts tiles and objects from back to front (the painter's algorithm,
  as machines of the period did). Then it sends 2D triangles and lines to the renderer. This needs no engine change to
  start.
- **What moves to the engine** once it proves itself (each under the engine's own rules, on a branch there, and only
  with approval):
  1. **Relative mouse input** (a captured pointer and its movement per tick). Today the engine gives only the pointer's
     place in game units, which is enough for a first prototype but not for the faithful feel.
  2. **Analog gamepad input:** both axes of both sticks and analog triggers, each with a dead zone. Today the engine gives
     buttons, the triggers as buttons, and one sideways axis.
  3. **A game's own settings:** a setting the game defines (here, the piloting option) shown on the engine's settings
     screens and stored in its save file, and a score table that can tell piloting options apart.
  4. **A 3D-projection helper** (a camera, perspective projection, clipping to the near plane, depth sorting of a batch),
     shared by any game that projects a world.
  5. **A campaign mode**: missions with goals, a story told between them, progress saved across sessions, places
     unlocked. The engine's three modes and one score table per mode do not cover it yet.
  6. **Story screens or dialogue** beyond the engine's speech bubbles, if missions need them.

## The campaign (decided 2026-11-28)
Control's relay links the five worlds. A crimson blight has woken under the ice of Frost and is spreading out through
the valleys. The player flies for the WARDEN RELAY: clean the first valley, save the orchard, reach the silent
outposts on what fuel the craft carries, hold the lighthouse and the last relay station while they call for help, hunt
the hunters in the Crags, and finally go down into THE HEART, where it began.

Ten missions, two a world (`game/missions.def`): FIRST LIGHT, THE ORCHARD, LONG HAUL, SANDSTORM, THE LIGHTHOUSE, TIDE
POOLS, HUNTER PASS, THE HIGH ROAD, WHITE SILENCE, THE HEART. Six kinds of goal: CLEAN, AREA, BURN, HOLD, REACH, HUNT.
Each mission has a fixed land and a briefing, opens when the one before it is won, and keeps its best score (records
in the stats file, engine 0.16, so a cheated run never opens a mission). A failed mission is game over, and FIRE
returns to the briefing; finishing all ten ends the game and puts the run in the campaign's score table. REACH
missions give no refuelling on the way.
- A mission's own goal decides when it ends; the usual "land clean, next sector" end is off in the campaign.
- Decided 2026-11-29: a mission has **no guardian and no sites to defend** (its goal is the only way it ends, and
  losing every site cannot end it). Growths and flak rise in it as anywhere.
- Decided 2026-11-29: on the lands of 256 x 256 a mission's far pad (pad -1) is the outpost farthest from home within
  `campaign_target_reach` tiles (64: as far as a pad could be on the lands the missions were made on), or the nearest
  one if none is that near. THE ORCHARD (seed 4208) and LONG HAUL (seed 4313) have new lands: on the bigger land their
  old seeds had no tree by the far pad and no outpost within reach.

## Sound (decided 2026-11-28)
Dark ambient and tense. One loop per world plus the title (`assets/music/`, `game/music.def`), each with a muffled
calm layer; the intensity rises with the blight's share of the land, every hunter and bolt, and the last craft, and
falls to calm between sectors (the `music_*` rows). Effects are synthesised from `game/sfx.def`: low sines, muffled
saws, minor and diminished intervals. Sound-only cues (`game/sound_cues.c`): the engine hum, low fuel, lock on, the
blight spreading. The things on the ground, the guardians and the missions have sounds of their own in the same mood
(2026-11-29).

## Build order
1. **The landscape prototype:** a seeded height map, projected and drawn in neon, with the camera following a point.
   Built: `game/land.c`, `game/view3d.c`, `game/land_draw.c`.
2. **The flight:** the craft with mouse attitude, thrust, gravity, fuel, landing and crashing. Tests for each rule.
   Built: `game/flight.c`, with Classic and Assisted piloting as columns of the `pilot_*` tuning rows.
2c. **Safe pads, the blight and shooting.** Built: `game/blight.c`, `game/shots.c`, `game/minimap.c`, outposts in
   `game/land.c`, and the spreading grid as an engine candidate, `game/physics/spread.c`.
2b. **The chase camera and trees.** Built: `game/render3d/` (engine candidates: see ENGINE_CANDIDATES.md),
   `game/trees.c`, `game/tree_shapes.c`.
3. **The blight:** spreading, drawing, clearing by shooting. Sectors, five worlds and the end of a game. Built.
4. **Enemies and objects:** seeders, hunters and the target lock built; growths, sites and flak built; a guardian at the
   end of each world built.
5. **Sound and art direction.** The game's own music and effects built (`game/sfx.def`, `game/music.def`).
6. **The engine work** the game has proved it needs (above), then story and missions: the campaign built on engine 0.16.

## Open questions
- What does the blight look like and what is it? (The story will answer this.)
- What do the three craft look like?
- What is the art direction of the land: wire contours, filled tiles, or both?
- What is the half-thrust control on the mouse: the middle button, the mouse wheel, or a key?
- How large is the world, and how far ahead can the player see? Decided 2026-11-28: 256 x 256 tiles (the hills keep
  their size), 28 rows drawn ahead.
- Can the craft land anywhere gentle enough (as now), or only on flat ground or on pads?
