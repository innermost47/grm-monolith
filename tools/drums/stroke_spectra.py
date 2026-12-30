# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
"""Octave spectra of recorded drum strokes, to compare the hand drums with.

Finds the strokes of each recording and prints the energy of its first 300 ms in each band, in dB of the whole.
tests/support/reference/DrumReference.hpp holds the medians it gave, hand::GRAIN in src/core/drums/HandConstants.hpp was fitted to them.

Recordings used (measured only, none is in this repository):
  Wikimedia Commons: Djembe bass, tone, tonpalo, slap.ogg (CC BY-SA 3.0); Ceramic Djembe.wav (CC0); Darbuka.ogg (CC BY-SA 4.0)
  Freesound previews: 507878, 203350, 659911, 21902 (djembe); 691753, 268706 (darbuka); 56148, 418377, 130428, 171905,
  56152, 171911, 56146 (tabla); 17885 (daf); 381444 (bendir)

Usage: python tools/drums/stroke_spectra.py <recording>...
Requires ffmpeg on the PATH and numpy.
"""
import os
import subprocess
import sys

import numpy as np

RATE = 48000
EDGES = [0, 150, 300, 600, 1200, 2400, 4800, 9600, 16000]
STROKE_SECONDS, SHORTEST_SECONDS, APART_SECONDS = 0.3, 0.05, 0.12
FRAME, LOOK_BACK = 240, 6
RISE_DB, QUIETEST_DB = 9.0, 22.0  # over the frames before it, and under the loudest one
FFT_SIZE = 1 << 15


def decode(path):
    command = ["ffmpeg", "-v", "quiet", "-i", path, "-ac", "1", "-ar", str(RATE), "-f", "f32le", "-"]
    return np.frombuffer(subprocess.run(command, capture_output=True, check=True).stdout, np.float32).astype(float)


def strokes(samples):
    frames = samples[: len(samples) // FRAME * FRAME].reshape(-1, FRAME)
    level = 10 * np.log10((frames**2).sum(1) + 1e-12)
    found = []
    for i in range(1, len(level)):
        rises = level[i] - level[max(0, i - LOOK_BACK) : i].min() > RISE_DB
        if rises and level[i] > level.max() - QUIETEST_DB and (not found or (i - 1) * FRAME - found[-1] > APART_SECONDS * RATE):
            found.append((i - 1) * FRAME)
    return found or [0]


def bands(stroke):
    power = np.abs(np.fft.rfft(stroke, FFT_SIZE)) ** 2
    hertz = np.fft.rfftfreq(FFT_SIZE, 1 / RATE)
    return [10 * np.log10(power[(hertz >= low) & (hertz < high)].sum() / power.sum() + 1e-9) for low, high in zip(EDGES, EDGES[1:])]


if __name__ == "__main__":
    print(" " * 40, *(f"{edge:6d}" for edge in EDGES[1:]))
    for path in sys.argv[1:]:
        samples = decode(path)
        starts = strokes(samples)
        for start, following in zip(starts, starts[1:] + [len(samples)]):
            stroke = samples[start : min(following, start + int(STROKE_SECONDS * RATE))]
            if len(stroke) > SHORTEST_SECONDS * RATE:
                print(f"{os.path.basename(path)[:32]:32s} {start / RATE:7.2f}", *(f"{level:6.1f}" for level in bands(stroke)))
