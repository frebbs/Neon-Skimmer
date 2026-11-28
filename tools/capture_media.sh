#!/usr/bin/env bash
# =============================================================================
# tools/capture_media.sh: records Neon Skimmer's clips and screenshots
#
# Uses the Debug build's own capture (NEON_SNAP, the engine's core/snap.c):
# the demo bot plays, the game's clock is fixed at 1/30 s a frame, so every
# run gives the same footage. Every scene runs on a THROWAWAY profile (a
# made-up save in a temporary folder): your real settings are never read or
# touched, so pictures are on whatever your own GRAPHICS setting is.
#
#   tools/capture_media.sh [game binary] [output folder]
#   defaults:                build/kit/neon_skimmer/neon_skimmer  media
#
# Needs a Debug build, ffmpeg and ImageMagick (magick).
# =============================================================================
set -euo pipefail

GAME=$(realpath "${1:-build/kit/neon_skimmer/neon_skimmer}")
OUT=${2:-media}
TMP=${CAPTURE_TMP:-$HOME/.cache/neon_skimmer_capture}
FPS=30                      # must match SNAP_REC_FPS in the engine's core/snap.h
ANIM_W=800                  # animation width in pixels
ANIM_FPS=20                 # the animations' frame rate (smaller files than the recording's 30)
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
        echo "sprites = 1"; echo "background = 1"; echo "bloom = 1"; echo "crt = 0"
        echo "fullscreen = 0"; echo "render_native = 0"
        for kv in "$@"; do echo "$kv"; done
    } > "$dir/save.cfg"
    echo "$TMP/profile-$name"
}

RAWIN=(-f rawvideo -pixel_format bgra -video_size 1920x1080 -framerate $FPS)
WEBP=(-c:v libwebp -lossless 0 -quality 60 -compression_level 6 -loop 0 -an)

# The game reads its data beside the executable: run it from there.
run() { (cd "$(dirname "$GAME")" && env "$@" "$GAME") 2>&1 | grep -E 'Snap:' >&2 || true; }

# The scene: the bot plays wave 3 with the blight already spread over the land (game/dev.c).
SCENE=(NEON_SCENE=bot NEON_NO_DEMO_LABEL=1 NEON_WAVE=3 NEON_BLIGHT_STEPS=45)

record() {   # record <profile> <raw> <start,seconds>
    echo "== recording $3" >&2
    run XDG_DATA_HOME="$1" NEON_SNAP="${2%.raw}" NEON_SNAP_REC="$3" "${SCENE[@]}"
}

clip() {     # clip <name> <profile> <start,seconds>
    record "$2" "$TMP/$1.raw" "$3"
    ffmpeg -y -v error "${RAWIN[@]}" -i "$TMP/$1.raw" -vf "fps=$ANIM_FPS,scale=$ANIM_W:-1:flags=lanczos" "${WEBP[@]}" "$OUT/$1.webp"
    rm -f "$TMP/$1.raw"
}

shot() {     # shot <name> <profile> <seconds> [VAR=value ...]: the extra variables replace the scene's
    local name=$1 prof=$2 at=$3; shift 3
    local scene=("${SCENE[@]}")
    [ $# -gt 0 ] && scene=("$@")
    echo "== shot $name" >&2
    run XDG_DATA_HOME="$prof" NEON_SNAP="$TMP/$name" NEON_SNAP_AT="$at" "${scene[@]}"
    magick -size 1920x1080 -depth 8 "bgra:$TMP/${name}_$at.raw" -resize "${STILL_W}x" -quality 90 "$OUT/$name.jpg"
    rm -f "$TMP/${name}_$at.raw"
}

compare() {  # compare <name> <start,seconds>: pictures | vectors, side by side (the same game, frame for frame)
    record "$PICTURES" "$TMP/$1-p.raw" "$2"
    record "$VECTORS" "$TMP/$1-v.raw" "$2"
    local half=$((ANIM_W * 5 / 8))
    ffmpeg -y -v error "${RAWIN[@]}" -i "$TMP/$1-p.raw" "${RAWIN[@]}" -i "$TMP/$1-v.raw" \
        -filter_complex "[0]fps=$ANIM_FPS,scale=$half:-1:flags=lanczos[p];[1]fps=$ANIM_FPS,scale=$half:-1:flags=lanczos[v];[p][v]hstack" "${WEBP[@]}" "$OUT/$1.webp"
    rm -f "$TMP/$1-p.raw" "$TMP/$1-v.raw"
}

PICTURES=$(profile pictures)
VECTORS=$(profile vectors sprites=0)

clip    skimmer-clip                "$PICTURES" 3,9
compare skimmer-pictures-vs-vectors 9,5
shot    skimmer-blight              "$PICTURES" 4
shot    skimmer-hill                "$PICTURES" 10
shot    skimmer-vectors             "$VECTORS"  4
shot    skimmer-pad                 "$PICTURES" 58 NEON_SCENE=bot NEON_NO_DEMO_LABEL=1

echo "done: $(du -sh "$OUT" | cut -f1) in $OUT" >&2
