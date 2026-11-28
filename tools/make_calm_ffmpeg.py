#!/usr/bin/env python3
"""
tools/make_calm_ffmpeg.py: the CALM layer of a music loop, as the engine's
tools/make_calm.py makes it, written through ffmpeg.

    ~/ai/ComfyUI/.venv/bin/python -I tools/make_calm_ffmpeg.py assets/music/verdant.ogg assets/music/verdant_calm.ogg --cutoff 500

Why this copy: the engine's make_calm.py writes Ogg Vorbis with libsndfile,
which crashes (a segmentation fault) on loops longer than about 42 seconds,
and this game's loops are 40 to 48 s. The signal processing is the same,
number for number: the loop laid end to end three times, a zero-phase
Butterworth LOW-PASS (forwards and backwards, so no delay and the calm
layer stays in sync with the full one), the middle copy kept, times the
gain, the peak held under 0.98. Only the writing differs: a float WAV,
encoded by ffmpeg's libvorbis at quality 5, as tools/make_loop.py does.
(An engine gap: make_calm.py could write this way itself.)
"""
import argparse
import os
import subprocess
import tempfile

import numpy as np
import soundfile as sf
from scipy.signal import butter, sosfiltfilt


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("src")
    ap.add_argument("dst")
    ap.add_argument("--cutoff", type=float, default=650.0, help="low-pass cutoff, Hz")
    ap.add_argument("--order", type=int, default=4)
    ap.add_argument("--gain", type=float, default=0.85, help="level of the calm layer against the full one")
    a = ap.parse_args()

    audio, rate = sf.read(a.src, dtype="float32", always_2d=True)   # (frames, channels)
    n = audio.shape[0]
    tiled = np.concatenate([audio, audio, audio], axis=0)
    sos = butter(a.order, a.cutoff, btype="low", fs=rate, output="sos")
    calm = (sosfiltfilt(sos, tiled, axis=0)[n:2 * n] * a.gain).astype(np.float32)
    peak = float(np.max(np.abs(calm)))
    if peak > 0.98:
        calm *= 0.98 / peak
    with tempfile.TemporaryDirectory() as tmp:
        wav = os.path.join(tmp, "calm.wav")
        sf.write(wav, calm, rate, subtype="FLOAT")
        subprocess.run(["ffmpeg", "-y", "-v", "error", "-i", wav, "-c:a", "libvorbis", "-q:a", "5", a.dst], check=True)
    print(f"{a.dst}: {n / rate:.2f} s, low-pass {a.cutoff:.0f} Hz, peak {20 * np.log10(max(peak, 1e-9)):.1f} dBFS")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
