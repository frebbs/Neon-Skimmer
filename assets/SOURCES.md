# Sources of the game's art

Every picture in `sprites/atlas.png` was generated with **Z-Image-Turbo** (text to image, 1024 x 1024, cfg 1, 8 steps,
16-bit) through the local ComfyUI, art project `neon_skimmer` (base seed 1987; each key's seed below), and processed by
`tools/build_atlas.py`. Three candidates were made for each picture and the one named here was chosen by eye. The pad,
the blight and the trees were generated on 2026-11-28 (first pass); the land textures of the five worlds were generated or
re-processed on 2026-11-28 (second pass, TD-008). Licences: [licenses/README.md](licenses/README.md).

## Layout

The atlas is a 4 x 4 grid of 1024-pixel cells (`game/art_atlas.h`). Each world has one LAND cell split in four 512-pixel
quarters: lowland (top left), midland (top right), highland (bottom left), sea (bottom right). DUNES has no sea: its
"sea" quarter is a dry hollow (a cracked salt flat).

## Processing (tools/build_atlas.py)

Ground textures are made **seamless without mirroring**:
1. A plain light frame round the picture (the model sometimes draws the swatch on a white card) is cut off.
2. The middle of the picture is taken (32 pixels dropped round the edge), with a 224-pixel strip to spare on the right and
   at the bottom; its slow changes in brightness (a vignette, a gradient) are evened out first.
3. The strip that runs past the right edge is laid over the tile's left edge, and the two meet along the path through the
   strip where their fine detail differs least (image quilting, found by dynamic programming; the path starts and ends on
   the same row, so the seam also closes across the wrap). The broad light of the two is cross-faded over the whole strip,
   so there is no step in brightness. Then the same top to bottom.
4. The slow changes in brightness of the result are evened out again (a periodic blur by the FFT), so the repeat does not
   show as a grid of lighter and darker squares; a texture brighter on average than 0.22 is dimmed to it (the night look).
5. It is scaled to its cell or quarter with a margin of its own wrapped edges, so the scaling keeps it seamless.

`build_atlas.py --tiles <folder>` writes each texture tiled 3 x 3 for checking by eye. The pad picture is the whole image
scaled to 1024 x 1024; trees are cut out with BiRefNet (on the CPU), trimmed, scaled to 1000 px tall and stood
bottom-centred in their 1024 x 1024 cell. The white cell is made by the tool.

Land prompts of the second pass start with: "flat seamless tileable texture swatch, viewed straight down from directly
above, orthographic top-down, even soft lighting, no shadows, no horizon, no objects, no text, fills the whole frame edge
to edge, high detail, small evenly spread detail at one uniform scale, no large features," (written out in full below).
VERDANT's lowland, midland and sea are first-pass pictures (keys `land_low_b`, `land_mid_a`, `sea_c`), now made
seamless by the new processing.

| Atlas cell | Key | Seed | Prompt |
|---|---|---|---|
| (0,0) VERDANT lowland | `land_low_b` | 707202001256307380 | flat seamless tileable texture swatch, viewed straight down from directly above, orthographic top-down, even soft lighting, no shadows, no horizon, no objects, no text, fills the whole frame edge to edge, high detail, dark teal alien moss and short grass ground at night, tiny glowing cyan bioluminescent specks scattered through it, deep blue-green tones |
| (0,0) VERDANT midland | `land_mid_a` | 4169886904578116370 | flat seamless tileable texture swatch, viewed straight down from directly above, orthographic top-down, even soft lighting, no shadows, no horizon, no objects, no text, fills the whole frame edge to edge, high detail, dark violet alien heather and lichen ground at night, faint glowing purple filaments, deep indigo and violet tones |
| (0,0) VERDANT highland | `verdant_high_c` | 3730579198608872006 | flat seamless tileable texture swatch, viewed straight down from directly above, orthographic top-down, even soft lighting, no shadows, no horizon, no objects, no text, fills the whole frame edge to edge, high detail, small evenly spread detail at one uniform scale, no large features, dark slate rocky alien ground at night, small broken stones and fine cracks with thin glowing magenta crystal veins, deep charcoal and magenta tones |
| (0,0) VERDANT sea | `sea_c` | 1554024395391435573 | flat seamless tileable texture swatch, viewed straight down from directly above, orthographic top-down, even soft lighting, no shadows, no horizon, no objects, no text, fills the whole frame edge to edge, high detail, dark deep blue night ocean water surface, gentle small ripples catching faint electric blue light, deep navy tones |
| (1,0) DUNES lowland | `dunes_low_c` | 8847148071444587806 | flat seamless tileable texture swatch, viewed straight down from directly above, orthographic top-down, even soft lighting, no shadows, no horizon, no objects, no text, fills the whole frame edge to edge, high detail, small evenly spread detail at one uniform scale, no large features, dark desert sand at night, fine wind ripples in the sand, faint warm orange glow on the ripple crests, deep amber and burnt orange tones |
| (1,0) DUNES midland | `dunes_mid_b` | 9207302048164111244 | flat seamless tileable texture swatch, viewed straight down from directly above, orthographic top-down, even soft lighting, no shadows, no horizon, no objects, no text, fills the whole frame edge to edge, high detail, small evenly spread detail at one uniform scale, no large features, dark wind-packed golden sand at night with scattered small pebbles and fine ripples, faint gold glints, deep gold and ochre tones |
| (1,0) DUNES highland | `dunes_high_c` | 5390325375439525399 | flat seamless tileable texture swatch, viewed straight down from directly above, orthographic top-down, even soft lighting, no shadows, no horizon, no objects, no text, fills the whole frame edge to edge, high detail, small evenly spread detail at one uniform scale, no large features, dark sun-baked sandstone rock at night, worn layered stone with fine cracks and grains of sand, faint pale gold glow in the cracks, deep brown and pale gold tones |
| (1,0) DUNES sea | `dunes_sea_a` | 6853351914773766112 | flat seamless tileable texture swatch, viewed straight down from directly above, orthographic top-down, even soft lighting, no shadows, no horizon, no objects, no text, fills the whole frame edge to edge, high detail, small evenly spread detail at one uniform scale, no large features, dark dry cracked salt flat at night, a desert hollow of dried mud polygons with pale salt crust in the cracks, deep rust brown tones |
| (2,0) REEF lowland | `reef_low_c` | 2416584299370877825 | flat seamless tileable texture swatch, viewed straight down from directly above, orthographic top-down, even soft lighting, no shadows, no horizon, no objects, no text, fills the whole frame edge to edge, high detail, small evenly spread detail at one uniform scale, no large features, dark beach sand at night, pale coral sand with tiny broken shells, faint glowing lime green specks, deep olive and lime tones |
| (2,0) REEF midland | `reef_mid_a` | 441006265644633400 | flat seamless tileable texture swatch, viewed straight down from directly above, orthographic top-down, even soft lighting, no shadows, no horizon, no objects, no text, fills the whole frame edge to edge, high detail, small evenly spread detail at one uniform scale, no large features, dark tropical island ground at night, dense low green ground cover and small fern leaves, faint glowing green specks, deep emerald green tones |
| (2,0) REEF highland | `reef_high_a` | 6533894162425854036 | flat seamless tileable texture swatch, viewed straight down from directly above, orthographic top-down, even soft lighting, no shadows, no horizon, no objects, no text, fills the whole frame edge to edge, high detail, small evenly spread detail at one uniform scale, no large features, dark volcanic rock at night covered in teal moss and lichen, porous black stone, faint glowing aqua specks, deep teal and charcoal tones |
| (2,0) REEF sea | `reef_sea_a` | 8773929475830624094 | flat seamless tileable texture swatch, viewed straight down from directly above, orthographic top-down, even soft lighting, no shadows, no horizon, no objects, no text, fills the whole frame edge to edge, high detail, small evenly spread detail at one uniform scale, no large features, shallow tropical lagoon water at night, clear water over pale sand and coral, gentle small ripples, glowing bright cyan light caustics, deep cyan and turquoise tones |
| (3,0) CRAGS lowland | `crags_low_a` | 5831698803922754520 | flat seamless tileable texture swatch, viewed straight down from directly above, orthographic top-down, even soft lighting, no shadows, no horizon, no objects, no text, fills the whole frame edge to edge, high detail, small evenly spread detail at one uniform scale, no large features, dark mountain scree at night, small broken violet grey stones and gravel, deep violet and indigo tones |
| (3,0) CRAGS midland | `crags_mid_b` | 4299762466508263887 | flat seamless tileable texture swatch, viewed straight down from directly above, orthographic top-down, even soft lighting, no shadows, no horizon, no objects, no text, fills the whole frame edge to edge, high detail, small evenly spread detail at one uniform scale, no large features, dark blue granite rock at night, rough weathered stone with fine cracks and specks of mica, deep steel blue tones |
| (3,0) CRAGS highland | `crags_high_b` | 374068677125134179 | flat seamless tileable texture swatch, viewed straight down from directly above, orthographic top-down, even soft lighting, no shadows, no horizon, no objects, no text, fills the whole frame edge to edge, high detail, small evenly spread detail at one uniform scale, no large features, dark mountain rock covered in thin snow at night, white snow in fine cracks between grey blue stones, cold white and blue grey tones |
| (3,0) CRAGS sea | `crags_sea_b` | 5354237035787319517 | flat seamless tileable texture swatch, viewed straight down from directly above, orthographic top-down, even soft lighting, no shadows, no horizon, no objects, no text, fills the whole frame edge to edge, high detail, small evenly spread detail at one uniform scale, no large features, dark still mountain lake water at night, tiny ripples catching faint violet light, deep indigo and violet tones |
| (3,1) FROST lowland | `frost_low_a` | 4950868130071383619 | flat seamless tileable texture swatch, viewed straight down from directly above, orthographic top-down, even soft lighting, no shadows, no horizon, no objects, no text, fills the whole frame edge to edge, high detail, small evenly spread detail at one uniform scale, no large features, packed snow at night, fine wind-blown snow crust with tiny sparkling ice crystals, pale blue and grey blue tones |
| (3,1) FROST midland | `frost_mid_b` | 2019459570019311012 | flat seamless tileable texture swatch, viewed straight down from directly above, orthographic top-down, even soft lighting, no shadows, no horizon, no objects, no text, fills the whole frame edge to edge, high detail, small evenly spread detail at one uniform scale, no large features, white snow field at night, soft fresh snow with fine wind ripples and glittering frost, cold white and pale blue tones |
| (3,1) FROST highland | `frost_high_a` | 1140642083231193123 | flat seamless tileable texture swatch, viewed straight down from directly above, orthographic top-down, even soft lighting, no shadows, no horizon, no objects, no text, fills the whole frame edge to edge, high detail, small evenly spread detail at one uniform scale, no large features, glacier ice at night seen from above, cracked blue ice with fine white fractures and frost, cold blue and white tones |
| (3,1) FROST sea | `frost_sea_c` | 2448107793745048570 | flat seamless tileable texture swatch, viewed straight down from directly above, orthographic top-down, even soft lighting, no shadows, no horizon, no objects, no text, fills the whole frame edge to edge, high detail, small evenly spread detail at one uniform scale, no large features, dark frozen sea at night, black icy water with thin cracked plates of ice floating, faint blue light, deep navy and pale blue tones |
| (0,1) blight | `blight_b` | 1433361027173528699 | flat seamless tileable texture swatch, viewed straight down from directly above, orthographic top-down, even soft lighting, no shadows, no horizon, no objects, no text, fills the whole frame edge to edge, high detail, crimson alien infection covering the ground, a mass of glowing red and magenta veins, pustules and spore clusters, organic and menacing, dark blood red tones |
| (1,1) pad | `pad_c` | 8439257902900160856 | a square futuristic landing pad seen straight down from directly above, orthographic top-down, dark gunmetal deck plates with fine panel lines, a bright amber glowing border of lights around the edge, amber chevron markings at the corners, centred, fills the frame edge to edge, no text, no letters, high detail |
| (0,2) spire tree | `tree_spire_c` | 1144517697525770983 | single stylized alien tree, full tree from roots to top, centred, side view, isolated on a plain flat white background, nothing else in the image, glowing neon synthwave game art, crisp clean shapes, high detail, a tall pointed conifer-like spire tree made of stacked glowing lime green crystal tiers, short dark amber trunk |
| (1,2) orb tree | `tree_orb_b` | 2935179147276481806 | single stylized alien tree, full tree from roots to top, centred, side view, isolated on a plain flat white background, nothing else in the image, glowing neon synthwave game art, crisp clean shapes, high detail, a tree with a round faceted gem-like canopy of glowing sea green crystal, slim dark amber trunk |
| (2,2) blighted spire | `tree_spire_blight_b` | 7416748430992543378 | single stylized alien tree, full tree from roots to top, centred, side view, isolated on a plain flat white background, nothing else in the image, glowing neon synthwave game art, crisp clean shapes, high detail, a tall pointed conifer-like spire tree made of stacked tiers, infected and dying, glowing crimson and magenta diseased crystal tiers with dark veins, withered grey trunk |
| (3,2) blighted orb | `tree_orb_blight_b` | 5507731886352837675 | single stylized alien tree, full tree from roots to top, centred, side view, isolated on a plain flat white background, nothing else in the image, glowing neon synthwave game art, crisp clean shapes, high detail, a tree with a round faceted gem-like canopy, infected and dying, glowing crimson and magenta diseased crystal canopy with dark veins, withered grey trunk |

# Sources of the game's music and sounds

## Music (`music/`)

Generated on 2026-11-28 with **ACE-Step 1.5** turbo (`acestep_v1.5_turbo`, text encoders `qwen_0.6b_ace15` +
`qwen_4b_ace15`, VAE `ace_1.5_vae`; 8 steps, euler/simple, cfg 1) through the local ComfyUI, with the engine's
`tools/gen_music.py NAME --bpm BPM --bars 32 --seed SEED --key KEY --tags TAGS` (instrumental, 4/4, 32 bars). Two seeds
per track; the one in bold was chosen by measurement (level over each bar, quiet stretches, the step at the loop's seam),
not yet by ear. The mood (decided): dark ambient and tense. Source FLACs:
`~/ai/ComfyUI/output/audio/neon_skimmer_<track>_<seed>_00001.flac`.

| File | Plays in | Seeds | BPM | Key | Loop |
|---|---|---|---|---|---|
| `menu.ogg` | title and menus (MUSIC_MENU) | 1101, **1102** | 80 | D minor | 48.00 s |
| `verdant.ogg` | VERDANT | **1201**, 1202 | 88 | E minor | 43.64 s |
| `dunes.ogg` | DUNES | 1301, **1302** | 84 | F# minor | 45.71 s |
| `reef.ogg` | REEF | **1401**, 1402 | 80 | G minor | 48.00 s |
| `crags.ogg` | CRAGS | **1501**, 1502 | 96 | C minor | 40.00 s |
| `frost.ogg` | FROST | **1601**, 1602 | 80 | B minor | 48.00 s |

Why each: menu 1102: more movement (bar levels -14 to -23 dB) than 1101, which is one steady wall from bar 8; verdant 1201: steady level (4.7 dB spread), clean seam; 1202 much the same; dunes 1302: sparse, with room in it (20 dB spread, short quiet gaps); 1301 is one unbroken drone; reef 1401: a regular four-bar swell; 1402 was 2 dB quieter and flatter; crags 1501: builds and holds, smallest step at the seam; 1502 jumps at the seam; frost 1601: a regular two-bar breath (loud bar, quiet bar); 1602 has a near-silent hole at bars 14-15.

**Tags.** Every track's tags are its own mood, then the same ending:

> dark ambient, tense and ominous, sparse and atmospheric, slow evolving analog synth pads, a low pulsing synth heartbeat, minimal soft electronic percussion, retro 1980s sci-fi computer game soundtrack, instrumental, seamless loop

| Track | Mood (the start of its tags) |
|---|---|
| menu | vast empty alien landscape at night under a dark sky, distant deep drones, faint high shimmer, a lonely slow synth melody |
| verdant | bioluminescent alien forest at night, soft glowing arpeggio that repeats and drifts, warm deep pads, eerie organic textures |
| dunes | dry desolate desert night, hollow wind textures, slow low bass pulse, sparse plucked metallic notes, heat haze, empty and hostile |
| reef | deep underwater reef in the dark, submerged muffled pads, slow sonar pings, watery echoes, slow swelling drones, pressure and depth |
| crags | jagged black mountains and cold stone, deep throbbing sub bass, heavy low drones, distant rumbling toms, menacing and grim |
| frost | frozen glacial wasteland, icy crystalline bell tones, thin high glassy pads, cold slow arpeggio, brittle and lonely |

**Processing.** The loop and its level: the engine's
`~/ai/ComfyUI/.venv/bin/python -I tools/level_music.py <flac> assets/music/<name>.ogg --ref <frost loop> --bpm <bpm> --start-bar 8 --bars 16`
(bars 8-24 cut by `make_loop.py`: a one-beat equal-power crossfade of the following beat into the loop's start, Vorbis
q5, 48 kHz stereo), every track turned down to the FROST loop's loudness, -20.1 LUFS (the quietest pick; the tool only
turns down). Peaks after levelling: -2.9 to -8.4 dBFS. In the game `music_gain` (data/tuning.cfg) is 1.4 for all six.

**Calm layers** (`<world>_calm.ogg`, the five worlds; the menus always play in full, so `menu.ogg` has none): the loop
through a 4th-order zero-phase Butterworth low-pass at **380 Hz**, gain **0.7**, with this game's
`~/ai/ComfyUI/.venv/bin/python -I tools/make_calm_ffmpeg.py assets/music/<world>.ogg assets/music/<world>_calm.ogg --cutoff 380 --gain 0.7`
(the engine's `make_calm.py`'s processing, written through ffmpeg: `make_calm.py` crashes in libsndfile's Vorbis
writer on loops over about 42 s). About 3.5 dB quieter than the full loop (-23.3 to -23.6 LUFS), and muffled: the
pads and pulses stay, the top falls away. The game blends the two by `world_music_intensity` (game/sound_cues.c).

## Sound effects (`game/sfx.def`)

Synthesised by the engine's synth from the designs in `game/sfx.def` (no files). `cmake --build build --target
neon_sfx_dump && ./build/kit/neon_sfx_dump <folder>` writes each as a WAV to listen to. Every one peaks between -1.1
and -15 dBFS and none clips; a 90 s mix of the bot's play (effects and music, at the engine's default volumes) peaks
at -2 dBFS with no clipped sample.
