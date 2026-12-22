# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
"""Slope of recorded didgeridoo drones from 5 to 15 kHz, in dB per octave: didj::UPPER_SLOPE_DB is their mean.

Also prints the energy above 6.4 kHz, in dB of the whole. See docs/DIDJ-02.md for the recordings.

Usage: python tools/didj/upper_slope.py <recording>...
Requires ffmpeg on the PATH and numpy.
"""
import os
import sys

import numpy as np

from radiation_profiles import RATE, RadiationProfiler

WINDOW, LONGEST_SECONDS, QUIETEST = 16384, 40, 0.05
SLOPE_EDGES = 5000 * 2 ** (np.arange(10) / 6)  # sixth octaves up to 14.1 kHz
BANDS = [(6400, 9600), (9600, 12800), (12800, 16000)]


def spectrum(samples):
    frames = [np.abs(np.fft.rfft(samples[i : i + WINDOW] * np.hanning(WINDOW))) ** 2 for i in range(0, len(samples) - WINDOW, WINDOW // 2)]
    energy = np.array([frame.sum() for frame in frames])
    return np.mean([frame for frame, level in zip(frames, energy) if level > QUIETEST * energy.max()], axis=0)


def measure(path):
    power = spectrum(RadiationProfiler._decode(path)[: RATE * LONGEST_SECONDS])
    hertz = np.fft.rfftfreq(WINDOW, 1 / RATE)
    density = [10 * np.log10(power[(hertz >= low) & (hertz < high)].mean() + 1e-20) for low, high in zip(SLOPE_EDGES, SLOPE_EDGES[1:])]
    slope = np.polyfit(np.log2(np.sqrt(SLOPE_EDGES[1:] * SLOPE_EDGES[:-1])), density, 1)[0]
    return [slope] + [10 * np.log10(power[(hertz >= low) & (hertz < high)].sum() / power.sum() + 1e-12) for low, high in BANDS]


if __name__ == "__main__":
    rows = [measure(path) for path in sys.argv[1:]]
    for path, row in zip(sys.argv[1:] + ["mean"], rows + [np.mean(rows, axis=0)]):
        print(f"{os.path.basename(path)[:44]:44s}", *(f"{value:6.1f}" for value in row))
