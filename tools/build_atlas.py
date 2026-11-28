#!/usr/bin/env python3
"""
tools/build_atlas.py: builds assets/sprites/atlas.png, the game's one picture

Run with ComfyUI's Python (it has numpy, Pillow and the BiRefNet loader):
    ~/ai/ComfyUI/.venv/bin/python -I tools/build_atlas.py ~/projects/neon_skimmer/out assets/sprites/atlas.png

The atlas is 4096 x 4096: a 4 x 4 grid of 1024-pixel CELLS (the layout is in
game/art_atlas.h, which must agree with CELLS below):
    row 0: land_low  land_mid  land_high  sea        (tileable textures)
    row 1: blight    pad       WHITE      -          (the pad is one picture for a whole pad)
    row 2: tree_spire tree_orb tree_spire_blight tree_orb_blight   (cut out, standing on the cell's bottom edge)
The WHITE cell is solid white: the engine's atlas mode draws flat shapes from
it (render/renderer.h, renderer_set_atlas).

Textures: the middle 768 pixels are cropped (the edges of a generated image are
its weakest part), mirror-tiled 2 x 2 so that every edge meets itself (diffusion
never tiles on its own), and scaled to the cell. Trees: BiRefNet's foreground
mask (on the CPU: no GPU kernel on this ROCm build), checked, trimmed, scaled to
1000 pixels tall and stood bottom-centred in the cell. The width of each tree as
a share of its cell is printed: game/art_atlas.h keeps those numbers.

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

# (artkit key, column, row, kind). The keys are the candidates chosen by eye.
CELLS = [
    ("land_low_b", 0, 0, "texture"),
    ("land_mid_a", 1, 0, "texture"),
    ("land_high_b", 2, 0, "texture"),
    ("sea_c", 3, 0, "texture"),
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


def texture(path):
    img = load_rgb(path)
    h, w = img.shape[:2]
    c = 768
    y0, x0 = (h - c) // 2, (w - c) // 2
    patch = img[y0:y0 + c, x0:x0 + c]
    top = np.concatenate([patch, patch[:, ::-1]], axis=1)          # itself, then mirrored left-right
    tiled = np.concatenate([top, top[::-1]], axis=0)               # that, then mirrored top-bottom
    rgba = np.concatenate([tiled, np.ones(tiled.shape[:2] + (1,), np.float32)], axis=-1)
    return resize(rgba, CELL, CELL)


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


def main():
    if len(sys.argv) != 3:
        sys.exit("usage: build_atlas.py <artkit out folder> <atlas.png>")
    out_dir, target = sys.argv[1], sys.argv[2]
    atlas = np.zeros((ATLAS, ATLAS, 4), np.float32)
    for key, col, row, kind in CELLS:
        path = source(out_dir, key)
        print(f"{key} -> cell ({col}, {row}) as {kind}: {os.path.basename(path)}")
        cell = {"texture": texture, "picture": picture, "tree": tree}[kind](path)
        atlas[row * CELL:(row + 1) * CELL, col * CELL:(col + 1) * CELL] = cell
    wc, wr = WHITE
    atlas[wr * CELL:(wr + 1) * CELL, wc * CELL:(wc + 1) * CELL] = 1.0
    os.makedirs(os.path.dirname(target) or ".", exist_ok=True)
    Image.fromarray((atlas * 255.0 + 0.5).astype(np.uint8), mode="RGBA").save(target, optimize=True)
    print(f"{target}: {ATLAS} x {ATLAS}")


if __name__ == "__main__":
    main()
