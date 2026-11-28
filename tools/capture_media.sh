#!/usr/bin/env bash
# =============================================================================
# tools/capture_media.sh: records Neon Skimmer's clips and screenshots
#
# Uses the Debug build's own capture (NEON_SNAP, the engine's core/snap.c):
# the demo bot plays, the game's clock is fixed at 1/30 s a frame, so every
# run gives the same footage. Every scene runs on a THROWAWAY profile (a
# made-up save in a temporary folder): your real settings are never read or
# touched. The recordings run side by side (one game per job), then the
# clips are encoded.
#
#   tools/capture_media.sh [game binary] [output folder]
#   defaults:                build/kit/neon_skimmer/neon_skimmer  docs/media
#
# Needs a Debug build, ffmpeg and ImageMagick (magick). A 12 s recording is
# about 3 GB of raw frames while it is encoded: the temporary folder
# (CAPTURE_TMP, default ~/.cache/neon_skimmer_capture) must have room.
# =============================================================================
set -euo pipefail

GAME=$(realpath "${1:-build/kit/neon_skimmer/neon_skimmer}")
OUT=${2:-docs/media}
TMP=${CAPTURE_TMP:-$HOME/.cache/neon_skimmer_capture}
FPS=30                      # must match SNAP_REC_FPS in the engine's core/snap.h
ANIM_W=720                  # animation width in pixels
ANIM_FPS=15                 # the animations' frame rate (smaller files than the recording's 30)
CLIP=12                     # seconds in a clip
STILL_W=1280                # screenshot width
mkdir -p "$OUT" "$TMP"
OUT=$(realpath "$OUT")

# profile <name> [key=value ...]: a data folder with a made-up save.
profile() {
    local name=$1; shift
    local dir="$TMP/profile-$name/neonkit/neon_skimmer"
    rm -rf "$TMP/profile-$name"; mkdir -p "$dir"
    {
        echo "difficulty = 1"; echo "mode = 0"; echo "ship = 0"
        echo "sprites = 0"; echo "background = 1"; echo "bloom = 1"; echo "crt = 0"
        echo "fullscreen = 0"; echo "render_native = 0"
        for kv in "$@"; do echo "$kv"; done
    } > "$dir/save.cfg"
    echo "$TMP/profile-$name"
}

RAWIN=(-f rawvideo -pixel_format bgra -video_size 1920x1080 -framerate $FPS)
WEBP=(-c:v libwebp -lossless 0 -quality 45 -compression_level 6 -loop 0 -an)

# The game reads its data beside the executable: run it from there.
run() { (cd "$(dirname "$GAME")" && env "$@" "$GAME") > /dev/null 2>&1 || true; }

record() {   # record <name> <profile> <start,seconds> VAR=value...: raw frames to $TMP/<name>.raw
    local name=$1 prof=$2 rec=$3; shift 3
    run XDG_DATA_HOME="$prof" NEON_SNAP="$TMP/$name" NEON_SNAP_REC="$rec" NEON_NO_DEMO_LABEL=1 "$@"
}

shot() {     # shot <name> <profile> <seconds> VAR=value...
    local name=$1 prof=$2 at=$3; shift 3
    run XDG_DATA_HOME="$prof" NEON_SNAP="$TMP/$name" NEON_SNAP_AT="$at" NEON_NO_DEMO_LABEL=1 "$@"
    magick -size 1920x1080 -depth 8 "bgra:$TMP/${name}_$at.raw" -resize "${STILL_W}x" -quality 90 "$OUT/$name.jpg"
    rm -f "$TMP/${name}_$at.raw"
}

crop() {     # crop <name> <profile> <seconds> <WxH+X+Y> VAR=value...: a still of part of the screen, at full size
    local name=$1 prof=$2 at=$3 geometry=$4; shift 4
    run XDG_DATA_HOME="$prof" NEON_SNAP="$TMP/$name" NEON_SNAP_AT="$at" NEON_NO_DEMO_LABEL=1 "$@"
    magick -size 1920x1080 -depth 8 "bgra:$TMP/${name}_$at.raw" -crop "$geometry" +repage -quality 92 "$OUT/$name.jpg"
    rm -f "$TMP/${name}_$at.raw"
}

webp() {     # webp <out> <raw>: one recording as an animation
    ffmpeg -y -v error "${RAWIN[@]}" -i "$2" -vf "fps=$ANIM_FPS,scale=$ANIM_W:-1:flags=lanczos" "${WEBP[@]}" "$OUT/$1.webp"
}

VECTORS=$(profile vectors)
PICTURES=$(profile pictures sprites=1)
# Each world's own profile: the recordings run at once and must not share a save folder.
for w in 1 4 7 10 13; do profile "world$w" > /dev/null; done

# The bot over a land the blight has already spread across (game/dev.c), the first world.
BLIGHTED=(NEON_SCENE=bot NEON_WAVE=3 NEON_BLIGHT_STEPS=160)
WORLD_SECONDS=$((CLIP * 10 / 5))   # tenths: five worlds share one clip

echo "== recording (side by side)" >&2
record gameplay "$VECTORS"  3,$CLIP "${BLIGHTED[@]}" &
record pictures "$PICTURES" 3,$CLIP "${BLIGHTED[@]}" &
record vectors  "$(profile vectors2)" 3,$CLIP "${BLIGHTED[@]}" &
# A hunter's attack run in sector 2, and the target lock on it.
record enemies "$(profile enemies)" 28,$CLIP NEON_SCENE=bot NEON_WAVE=2 &
shot lock "$(profile s9)" 34 NEON_SCENE=bot NEON_WAVE=2 &
shot how-to-enemies "$(profile s8)" 1 NEON_SCENE=howto NEON_HOWTO_PAGE=3 &
shot how-to-weapons "$(profile s10)" 1 NEON_SCENE=howto NEON_HOWTO_PAGE=2 &
# The arsenal: every weapon at its top (NEON_ARSENAL, game/dev.c), the bot at work on a blighted land.
ARMED=(NEON_SCENE=bot NEON_WAVE=3 NEON_BLIGHT_STEPS=120 NEON_ARSENAL=1)
record arsenal "$(profile arsenal)" 16,$CLIP "${ARMED[@]}" &
for s in 0 1 2; do   # each craft on the launch screen, turning (all three open)
    crop "craft-$s" "$(profile "c$s" "ship = $s" "ship_fast_unlocked = 1" "ship_heavy_unlocked = 1")" 2 560x400+1330+140 NEON_SCENE=launch &
done
crop craft "$(profile s11)" 9 900x480+510+310 NEON_SCENE=bot NEON_WAVE=2 &   # (the demo: a played game pauses when its window is not in front)
crop rack "$(profile s12)" 20 560x220+1340+840 "${ARMED[@]}" &
shot mortar "$(profile s13)" 20 "${ARMED[@]}" &
for w in 1 4 7 10 13; do
    record "world$w" "$TMP/profile-world$w" 4,3 NEON_SCENE=bot NEON_WAVE=$w NEON_BLIGHT_STEPS=20 &
done
shot title        "$(profile s1)" 3 &
shot launch       "$(profile s2)" 1 NEON_SCENE=launch &
shot settings     "$(profile s3)" 1 NEON_SCENE=settings &
shot controls     "$(profile s4)" 1 NEON_SCENE=controls &
shot how-to-play  "$(profile s5)" 1 NEON_SCENE=howto &
shot achievements "$(profile s6)" 1 NEON_SCENE=achievements &
for w in 1 4 7 10 13; do
    shot "world-$w" "$(profile "sw$w")" 9 NEON_SCENE=bot NEON_WAVE=$w NEON_BLIGHT_STEPS=20 &
done
shot pictures-still "$(profile s7 sprites=1)" 6 "${BLIGHTED[@]}" &
wait

echo "== encoding" >&2
webp gameplay "$TMP/gameplay.raw" &
webp enemies "$TMP/enemies.raw" &
webp arsenal "$TMP/arsenal.raw" &
# The same moment with pictures and as vectors, side by side.
half=$((ANIM_W * 5 / 8))
ffmpeg -y -v error "${RAWIN[@]}" -i "$TMP/pictures.raw" "${RAWIN[@]}" -i "$TMP/vectors.raw" \
    -filter_complex "[0]fps=$ANIM_FPS,scale=$half:-1:flags=lanczos[p];[1]fps=$ANIM_FPS,scale=$half:-1:flags=lanczos[v];[p][v]hstack" \
    "${WEBP[@]}" "$OUT/pictures-vs-vectors.webp" &
# The five worlds, one after another.
ffmpeg -y -v error \
    "${RAWIN[@]}" -i "$TMP/world1.raw" "${RAWIN[@]}" -i "$TMP/world4.raw" "${RAWIN[@]}" -i "$TMP/world7.raw" \
    "${RAWIN[@]}" -i "$TMP/world10.raw" "${RAWIN[@]}" -i "$TMP/world13.raw" \
    -filter_complex "[0][1][2][3][4]concat=n=5:v=1:a=0,fps=$ANIM_FPS,scale=$ANIM_W:-1:flags=lanczos" \
    "${WEBP[@]}" "$OUT/worlds.webp" &
wait
rm -f "$TMP"/*.raw
echo "done: $(du -sh "$OUT" | cut -f1) in $OUT" >&2
