# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
"""Optional offline host check. Requires pedalboard, mido and numpy."""
import argparse
from pathlib import Path

import numpy as np
from mido import Message
from pedalboard import load_plugin


def check(path: Path) -> None:
    binary = path / "Contents" / "x86_64-win" / path.name
    plugin = load_plugin(str((binary if binary.is_file() else path).resolve()))
    if not plugin.is_instrument:
        raise ValueError("Expected an instrument")
    notes = [
        Message("note_on", note=60, velocity=87, time=0.020),
        Message("note_on", note=67, velocity=74, time=0.185),
        Message("note_off", note=60, time=0.420),
        Message("note_off", note=67, time=0.560),
    ]
    for rate, block in ((48000, 256), (44100, 128), (96000, 512)):
        signal = plugin(notes, duration=1.0, sample_rate=rate, num_channels=2, buffer_size=block)
        if signal.shape != (2, rate) or not np.isfinite(signal).all():
            raise ValueError("Invalid host output")
        if np.max(np.abs(signal[:, :int(notes[0].time * rate) - 1])) > 1e-6:
            raise ValueError("Unexpected sound before the first MIDI note")
        peak = np.max(np.abs(signal), axis=1)
        if np.min(peak) < 1e-6 or np.max(peak) > 1.01:
            raise ValueError(f"Silent or overloaded channel at {rate} Hz, peak {peak}")
        print(f"{plugin.name} {rate} Hz, block {block}, peak {peak}, RMS {np.mean(signal ** 2) ** 0.5:.6f}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("vst3", type=Path)
    check(parser.parse_args().vst3)
