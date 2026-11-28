#!/usr/bin/env python3
"""
tools/build_atlas.py: builds assets/sprites/atlas.png, the game's one picture

Run with ComfyUI's Python (it has numpy, Pillow and the BiRefNet loader):
    ~/ai/ComfyUI/.venv/bin/python -I tools/build_atlas.py ~/projects/neon_skimmer/out assets/sprites/atlas.png

The atlas is 4096 x 4096: a 4 x 4 grid of 1024-pixel CELLS (the layout is in
game/art_atlas.h, which must agree with LANDS and CELLS below):
    row 0: land VERDANT  land DUNES  land REEF  land CRAGS
    row 1: blight        pad         WHITE      land FROST
    row 2: tree_spire tree_orb tree_spire_blight tree_orb_blight   (cut out, standing on the cell's bottom edge)
Each world's LAND cell holds four 512-pixel textures in its quarters: lowland
(top left), midland (top right), highland (bottom left), sea (bottom right).
The pad is one picture for a whole pad. The WHITE cell is solid white: the
engine's atlas mode draws flat shapes from it (render/renderer.h,
renderer_set_atlas).

Textures are made SEAMLESS (make_tileable, below): no mirroring, so no
kaleidoscope. Trees: BiRefNet's foreground mask (on the CPU: no GPU kernel on
this ROCm build), checked, trimmed, scaled to 1000 pixels tall and stood
bottom-centred in the cell. The width of each tree as a share of its cell is
printed: game/art_atlas.h keeps those numbers.

To check the textures by eye: --tiles <folder> also writes each texture tiled
3 x 3 into that folder.

Every source is listed in assets/SOURCES.md with its prompt and seed.
"""
import glob
import os
import subprocess
import sys
import numpy as np
from PIL import Image

COMFYUI_DIR = os.environ.get("COMFYUI_DIR", os.path.expanduser("~/ai/ComfyUI"))
BIREFNET = os.path.join(COMFYUI_DIR, "models/background_removal/birefnet.safetensors")
CELL = 1024
ATLAS = 4 * CELL

HALF = CELL // 2

# Each world's land cell (column, row) and its four textures, as artkit keys
# (the candidates chosen by eye), in the quarters' order: low, mid, high, sea.
# The worlds are in the order of game/realms.def.
LANDS = [
    ((0, 0), ["land_low_b", "land_mid_a", "verdant_high_c", "sea_c"]),               # VERDANT
    ((1, 0), ["dunes_low_c", "dunes_mid_b", "dunes_high_c", "dunes_sea_a"]),          # DUNES
    ((2, 0), ["reef_low_c", "reef_mid_a", "reef_high_a", "reef_sea_a"]),              # REEF
    ((3, 0), ["crags_low_a", "crags_mid_b", "crags_high_b", "crags_sea_b"]),          # CRAGS
    ((3, 1), ["frost_low_a", "frost_mid_b", "frost_high_a", "frost_sea_c"]),          # FROST
]

# Whole cells: (artkit key, column, row, kind).
CELLS = [
    ("blight_b", 0, 1, "texture"),
    ("pad_c", 1, 1, "picture"),
    ("tree_spire_c", 0, 2, "tree"),
    ("tree_orb_b", 1, 2, "tree"),
    ("tree_spire_blight_b", 2, 2, "tree"),
    ("tree_orb_blight_b", 3, 2, "tree"),
]
WHITE = (2, 1)


def source(out_dir, key):
    found = sorted(glob.glob(os.path.join(out_dir, key + "_*.png")))
    if not found:
        sys.exit(f"no generated image for {key} in {out_dir}")
    return found[0]


def load_rgb(path):
    return np.asarray(Image.open(path).convert("RGB"), dtype=np.float32) / 255.0


# --- Seamless tiling: overlap and a cut along the least visible path ---------
# The method of image quilting (Efros and Freeman, 2001), turned on itself: the
# patch is cut out a little bigger than the tile; the strip that runs past the
# right edge is what should come next after it, so it is laid over the tile's
# left edge, and the two meet along the path through the strip where their
# fine detail differs least (found by dynamic programming), with a few pixels
# of feather; their broad light is cross-faded across the strip.
# Then the same top to bottom. The path is made to start and end on the same
# row, so the seam also closes across the wrap. Last, the light is evened out
# (a periodic blur, done with the FFT): a generated swatch is often brighter on
# one side, which shows as a grid when it repeats.
TILE_EDGE = 32      # pixels dropped round a generated image (its weakest part)
TILE_OVERLAP = 224  # the width of the strip the seam is cut through
TILE_SPLIT = 6.0    # the blur (sigma, pixels) that splits fine detail from broad light
TILE_FEATHER = 4.0  # the seam's softness, pixels (a Gaussian's sigma)
TILE_EVEN = 0.85    # how much of the slow change in brightness is taken out
TILE_EVEN_SIGMA = 0.12  # what counts as slow: the blur's sigma, a share of the tile
TILE_MAX_MEAN = 0.22    # the brightest a texture may be on average (snow and sand are dimmed to the night)


def periodic_blur(img, sigma):
    """A Gaussian blur of a periodic image (H x W x C), by the FFT."""
    h, w = img.shape[:2]
    fy = np.fft.fftfreq(h)[:, None]
    fx = np.fft.fftfreq(w)[None, :]
    g = np.exp(-2.0 * (np.pi * sigma) ** 2 * (fx * fx + fy * fy))
    out = np.empty_like(img)
    for k in range(img.shape[2]):
        out[..., k] = np.real(np.fft.ifft2(np.fft.fft2(img[..., k]) * g))
    return out


def min_cut_columns(cost, start):
    """The path down a strip (rows x cols cost) with the lowest total cost,
    stepping at most one column per row, starting and ending in column
    'start'. Returns the column for each row."""
    rows, cols = cost.shape
    big = 1e30
    acc = np.full(cols, big)
    acc[start] = cost[0, start]
    back = np.zeros((rows, cols), np.int64)
    idx = np.arange(cols)
    for y in range(1, rows):
        left = np.concatenate([[big], acc[:-1]])
        right = np.concatenate([acc[1:], [big]])
        stack = np.stack([left, acc, right])
        choice = np.argmin(stack, axis=0)
        acc = stack[choice, idx] + cost[y]
        back[y] = idx + choice - 1
    path = np.zeros(rows, np.int64)
    path[-1] = start
    for y in range(rows - 1, 0, -1):
        path[y - 1] = back[y, path[y]]
    return path, acc[start]


def blur1(mask, sigma):
    """A Gaussian blur along both axes of a 2-D mask (edges held)."""
    r = int(sigma * 3) + 1
    k = np.exp(-0.5 * (np.arange(-r, r + 1) / sigma) ** 2)
    k /= k.sum()
    pad = np.pad(mask, r, mode="edge")
    pad = np.apply_along_axis(lambda v: np.convolve(v, k, mode="same"), 1, pad)
    pad = np.apply_along_axis(lambda v: np.convolve(v, k, mode="same"), 0, pad)
    return pad[r:-r, r:-r]


def wrap_columns(img, n, m):
    """img is H x (n + m): returns H x n, periodic left to right.
    Two bands: the fine detail meets along the cut; the broad light and
    colour (a blur of each) are cross-faded over the whole strip, so a
    difference in brightness between the two sides leaves no step."""
    soft = blur1_rgb(img, TILE_SPLIT)
    a = img[:, n:n + m]          # what follows the tile's right edge
    b = img[:, 0:m]              # the tile's own left edge
    a_soft, b_soft = soft[:, n:n + m], soft[:, 0:m]
    diff = (((a - a_soft) - (b - b_soft)) ** 2).sum(axis=-1)
    cost = blur1(diff, 2.0)
    best = None
    for start in range(m // 4, m - m // 4, max(1, m // 16)):
        path, total = min_cut_columns(cost, start)
        if best is None or total < best[1]:
            best = (path, total)
    path = best[0]
    cols = np.arange(m)[None, :]
    take_a = (cols < path[:, None]).astype(np.float32)   # left of the path: the strip that wraps round
    w = np.clip(blur1(take_a, TILE_FEATHER), 0.0, 1.0)[..., None]
    ramp = np.linspace(1.0, 0.0, m, dtype=np.float32)[None, :, None]   # all of a at the left, all of b at the right
    out = img[:, 0:n].copy()
    out[:, 0:m] = (a - a_soft) * w + (b - b_soft) * (1.0 - w) + a_soft * ramp + b_soft * (1.0 - ramp)
    return out


def blur1_rgb(img, sigma):
    return np.stack([blur1(img[..., k], sigma) for k in range(img.shape[2])], axis=-1)


def flatten(img, sigma, amount):
    """Takes 'amount' of the slow change in brightness out of a picture that
    is not periodic (a generated image is often darker at its edges): the
    picture is padded with its own mirror image so the blur has no edge."""
    p = int(sigma * 3)
    padded = np.pad(img, ((p, p), (p, p), (0, 0)), mode="reflect")
    slow = periodic_blur(padded, sigma)[p:-p, p:-p]
    mean = img.reshape(-1, img.shape[2]).mean(axis=0)
    return img - amount * (slow - mean)


def make_tileable(img, n):
    """A seamless n x n tile from the middle of img (at least n + TILE_OVERLAP + 2 * TILE_EDGE square)."""
    m = TILE_OVERLAP
    h, w = img.shape[:2]
    s = n + m
    y0, x0 = (h - s) // 2, (w - s) // 2
    patch = flatten(img[y0:y0 + s, x0:x0 + s], TILE_EVEN_SIGMA * n, TILE_EVEN)   # the strips to be joined then match in light
    cols = wrap_columns(patch, n, m)                                   # (n + m) x n
    rows = wrap_columns(cols.transpose(1, 0, 2), n, m).transpose(1, 0, 2)  # n x n
    slow = periodic_blur(rows, TILE_EVEN_SIGMA * n)
    mean = rows.reshape(-1, rows.shape[2]).mean(axis=0)
    even = rows - TILE_EVEN * (slow - mean)
    # The night look: a texture brighter than TILE_MAX_MEAN on average is dimmed to it.
    luma = float((even * np.array([0.299, 0.587, 0.114], np.float32)).sum(axis=-1).mean())
    if luma > TILE_MAX_MEAN:
        even = even * (TILE_MAX_MEAN / luma)
    return np.clip(even, 0.0, 1.0)


TILE_CHECKS = []    # (key, seamless RGB) for --tiles


def trim_frame(img):
    """Cuts off a plain light frame round the picture (the model sometimes
    draws the swatch on a white card): rows and columns at the edges that are
    bright and nearly even are dropped, with a few pixels more."""
    luma = (img * np.array([0.299, 0.587, 0.114], np.float32)).sum(axis=-1)
    h, w = luma.shape
    middle = float(luma[h // 4:3 * h // 4, w // 4:3 * w // 4].mean())
    most = 128                       # a frame is never wider than this

    def plain(line):
        return line.mean() > max(0.8, middle + 0.2) and line.std() < 0.06

    top, bottom, left, right = 0, h, 0, w
    while top < most and plain(luma[top, left:right]):
        top += 1
    while h - bottom < most and plain(luma[bottom - 1, left:right]):
        bottom -= 1
    while left < most and plain(luma[top:bottom, left]):
        left += 1
    while w - right < most and plain(luma[top:bottom, right - 1]):
        right -= 1
    if (top, bottom, left, right) != (0, luma.shape[0], 0, luma.shape[1]):
        k = 8
        print(f"  trimmed a frame: rows {top}..{bottom}, columns {left}..{right}")
        return img[top + k:bottom - k, left + k:right - k]
    return img


def texture(path, size=CELL):
    img = trim_frame(load_rgb(path))
    n = min(img.shape[:2]) - TILE_OVERLAP - 2 * TILE_EDGE
    tile = make_tileable(img, n)
    TILE_CHECKS.append((os.path.basename(path).rsplit("_", 1)[0], tile))
    rgba = np.concatenate([tile, np.ones(tile.shape[:2] + (1,), np.float32)], axis=-1)
    return resize_periodic(rgba, size)


def resize_periodic(rgba, size):
    """Scales a seamless tile, keeping it seamless: it is scaled with a
    margin of its own wrapped edges, which is then cut off."""
    n = rgba.shape[0]
    m = n // 8
    wrapped = np.pad(rgba, ((m, m), (m, m), (0, 0)), mode="wrap")
    big = resize(wrapped, round((n + 2 * m) * size / n), round((n + 2 * m) * size / n))
    k = (big.shape[0] - size) // 2
    return big[k:k + size, k:k + size]


def picture(path):
    img = load_rgb(path)
    rgba = np.concatenate([img, np.ones(img.shape[:2] + (1,), np.float32)], axis=-1)
    return resize(rgba, CELL, CELL)


def resize(rgba, w, h):
    chans = [np.asarray(Image.fromarray(rgba[..., k].astype(np.float32), mode="F").resize((w, h), Image.LANCZOS)) for k in range(4)]
    return np.clip(np.stack(chans, axis=-1), 0.0, 1.0)


def birefnet_mask(rgb):
    sys.path.insert(0, COMFYUI_DIR)
    import comfy.cli_args
    comfy.cli_args.args.cpu = True          # before anything else from comfy
    import torch
    import comfy.bg_removal_model
    model = comfy.bg_removal_model.load(BIREFNET)
    t = torch.from_numpy(np.ascontiguousarray(rgb))[None]
    with torch.no_grad():
        m = model.encode_image(t)[0]
    m = m.float().cpu().numpy()
    while m.ndim > 2:
        m = m[..., 0] if m.shape[-1] in (1, 3) else m[0]
    h, w = m.shape
    if m[h // 2 - 8:h // 2 + 8, w // 2 - 8:w // 2 + 8].mean() < m[:16, :16].mean():
        m = 1.0 - m                          # the tree (the middle) must be the foreground
    m = np.clip(m, 0.0, 1.0)
    if m.shape != rgb.shape[:2]:
        m = np.asarray(Image.fromarray(m.astype(np.float32), mode="F").resize((rgb.shape[1], rgb.shape[0]), Image.BILINEAR))
    return m


def tree(path):
    rgb = load_rgb(path)
    mask = birefnet_mask(rgb)
    cover = float((mask > 0.5).mean())
    corners = float(max(mask[:32, :32].mean(), mask[:32, -32:].mean()))
    print(f"  mask covers {cover * 100:.1f}%, top corners {corners:.3f}")
    if not (0.02 < cover < 0.95) or corners > 0.1:
        sys.exit(f"mask looks wrong for {path}: refusing")
    ys, xs = np.where(mask > 0.05)
    y0, y1, x0, x1 = ys.min(), ys.max() + 1, xs.min(), xs.max() + 1
    rgba = np.concatenate([rgb[y0:y1, x0:x1], mask[y0:y1, x0:x1, None]], axis=-1)
    # Edges of a cut-out keep a little of the white background: darken colour where alpha is partial.
    rgba[..., :3] *= np.clip(rgba[..., 3:4] * 1.2, 0.0, 1.0)
    th = 1000
    tw = max(1, round((x1 - x0) * th / (y1 - y0)))
    if tw > CELL:
        tw, th = CELL, round((y1 - y0) * CELL / (x1 - x0))
    small = resize(rgba, tw, th)
    cell = np.zeros((CELL, CELL, 4), np.float32)
    cx = (CELL - tw) // 2
    cell[CELL - th:, cx:cx + tw] = small
    print(f"  stands {th} px tall, {tw} px wide: width share {tw / CELL:.4f}, height share {th / CELL:.4f}")
    return cell


def write_tile_checks(folder):
    os.makedirs(folder, exist_ok=True)
    for key, tile in TILE_CHECKS:
        three = np.tile(tile, (3, 3, 1))
        Image.fromarray((three * 255.0 + 0.5).astype(np.uint8), mode="RGB").save(os.path.join(folder, key + "_3x3.png"))


def main():
    args = sys.argv[1:]
    tiles = None
    if len(args) == 4 and args[0] == "--tiles":
        tiles, args = args[1], args[2:]
    if len(args) != 2:
        sys.exit("usage: build_atlas.py [--tiles <folder>] <artkit out folder> <atlas.png>")
    out_dir, target = args
    atlas = np.zeros((ATLAS, ATLAS, 4), np.float32)
    for (col, row), keys in LANDS:
        for q, key in enumerate(keys):
            path = source(out_dir, key)
            print(f"{key} -> cell ({col}, {row}) quarter {q}: {os.path.basename(path)}")
            y, x = row * CELL + (q // 2) * HALF, col * CELL + (q % 2) * HALF
            atlas[y:y + HALF, x:x + HALF] = texture(path, HALF)
    for key, col, row, kind in CELLS:
        path = source(out_dir, key)
        print(f"{key} -> cell ({col}, {row}) as {kind}: {os.path.basename(path)}")
        cell = {"texture": texture, "picture": picture, "tree": tree}[kind](path)
        atlas[row * CELL:(row + 1) * CELL, col * CELL:(col + 1) * CELL] = cell
    wc, wr = WHITE
    atlas[wr * CELL:(wr + 1) * CELL, wc * CELL:(wc + 1) * CELL] = 1.0
    if tiles:
        write_tile_checks(tiles)
    os.makedirs(os.path.dirname(target) or ".", exist_ok=True)
    Image.fromarray((atlas * 255.0 + 0.5).astype(np.uint8), mode="RGBA").save(target, optimize=True)
    print(f"{target}: {ATLAS} x {ATLAS}")


if __name__ == "__main__":
    main()
