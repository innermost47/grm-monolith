# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
"""Harmonic radiation profiles of a didgeridoo drone, printed as the LEVELS table of
src/core/DidjConstants.hpp. See docs/DIDJ-02.md for the procedure and its limits.

Each 250 ms Hann window gives the peak level of harmonics 1..76 relative to the fundamental.
Windows without a sustained drone are discarded. The remaining windows are sorted by the
power-weighted harmonic order of orders 4..76 and split into three equal groups. Each profile
is the mean power of its group, so level fluctuations count as they do for the ear.

Usage: python tools/didj/radiation_profiles.py <recording> [drone_hz]
Requires ffmpeg on the PATH and numpy.
"""
import subprocess
import sys

import numpy as np

RATE = 48000
WINDOW_SECONDS = 0.25
FFT_SIZE = 192000
FIRST, LAST = 4, 76
SEARCH_HZ = 4.0
PEAK_HZ = 8.0
# A window whose fundamental is this far below the loudest one is a breath or a gap.
DRONE_FLOOR_DB = 20.0
GROUPS = 3


class RadiationProfiler:
    def __init__(self, path, drone_hz):
        self.samples = self._decode(path)
        self.drone_hz = drone_hz
        self.frequencies = np.fft.rfftfreq(FFT_SIZE, 1.0 / RATE)

    @staticmethod
    def _decode(path):
        command = ["ffmpeg", "-v", "quiet", "-i", path, "-ac", "1", "-ar", str(RATE), "-f", "f32le", "-"]
        raw = subprocess.run(command, capture_output=True, check=True).stdout
        return np.frombuffer(raw, np.float32).astype(float)

    def _peak(self, spectrum, centre, width):
        band = (self.frequencies > centre - width) & (self.frequencies < centre + width)
        index = np.argmax(spectrum[band])
        return self.frequencies[band][index], spectrum[band][index]

    def windows(self):
        """Fundamental magnitude and harmonic powers relative to it, one row per window."""
        length = int(WINDOW_SECONDS * RATE)
        taper = np.hanning(length)
        fundamentals, rows = [], []
        for start in range(0, len(self.samples) - length + 1, length):
            spectrum = np.abs(np.fft.rfft(self.samples[start:start + length] * taper, FFT_SIZE))
            f0, magnitude = self._peak(spectrum, self.drone_hz, SEARCH_HZ)
            peaks = [self._peak(spectrum, n * f0, PEAK_HZ)[1] for n in range(1, LAST + 1)]
            fundamentals.append(magnitude)
            rows.append((np.array(peaks) / magnitude) ** 2)
        fundamentals = np.array(fundamentals)
        sustained = 20.0 * np.log10(fundamentals / fundamentals.max()) > -DRONE_FLOOR_DB
        return np.array(rows)[sustained]

    def profiles(self):
        rows = self.windows()
        orders = np.arange(FIRST, LAST + 1)
        upper = rows[:, FIRST - 1:]
        centroid = (upper * orders).sum(axis=1) / upper.sum(axis=1)
        groups = np.array_split(rows[np.argsort(centroid)], GROUPS)
        return [np.rint(10.0 * np.log10(g.mean(axis=0)[FIRST - 1:])).astype(int) for g in groups], len(rows)


def format_table(profiles):
    lines = []
    for profile in profiles:
        values = [str(v) for v in profile]
        chunks = [", ".join(values[i:i + 16]) for i in range(0, len(values), 16)]
        lines.append("\t\t{{" + ",\n\t\t  ".join(chunks) + "}}")
    return ",\n".join(lines)


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    drone_hz = float(sys.argv[2]) if len(sys.argv) > 2 else 65.0
    profiles, count = RadiationProfiler(sys.argv[1], drone_hz).profiles()
    print(f"// {count} sustained windows, {GROUPS} groups")
    print(format_table(profiles))


if __name__ == "__main__":
    main()
