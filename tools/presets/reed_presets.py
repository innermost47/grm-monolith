# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
"""Factory presets of the reed instruments: those of src/core/winds/ReedConstants.hpp, each blown its own way, and two that nobody has carved.

Usage: python tools/presets/reed_presets.py
Everything written here is a knob of the module, on its card or on its Reed page: what a preset does, the artist can do.
A parameter a preset leaves out takes its default when the preset is loaded.
"""
import math
import os
import re

from preset_file import HALL, ROOT, write

CLOSED_TUBE, CONE, REED, LEGATO = 7, 8, 4, 2
BREATH, BRIGHTNESS = 1, 2  # what the modulation wheel moves
SPEED_OF_SOUND, END_CORRECTION = 343.0, 0.6133
MIN_TAPER, MAX_TAPER = 0.05, 0.95  # ConeTopology
REEDS = ["Plain reed", "Clarinet", "Bass clarinet", "Duduk", "Crumhorn", "Tenor saxophone", "Oboe", "Bassoon", "Shehnai"]  # ReedId
# ReedDesign, in its order: the knob, and its unit over the one of the table (ReedKnobs).
KNOBS = [("reed_hz", 1), ("reed_ring", 1), ("reed_opening", 1), ("reed_air", 1), ("reed_attack", 1e3), ("reed_holes", 1)]


def pipe(lowest, bore, throat=0.0):
    """The pipe, or the cone whose reed sits where it is `throat` wide, that plays this note with every hole closed."""
    frequency = 440.0 * 2.0 ** ((lowest - 69) / 12.0)
    taper = throat / bore
    whole = (1.0 - taper) * SPEED_OF_SOUND / (2 * frequency) if throat else SPEED_OF_SOUND / (4 * frequency)
    return {"size": whole - END_CORRECTION * bore, "thickness": bore, "shape": (taper - MIN_TAPER) / (MAX_TAPER - MIN_TAPER) if throat else 0.0}


def reed(name, **changes):
    """The knobs of an instrument, read from its row in SPECS, as the menu sets them (InstrumentBuilder), then what the player does with it."""
    with open(os.path.join(ROOT, "src", "core", "winds", "ReedConstants.hpp"), encoding="utf-8") as f:
        row = re.search(r'\{"%s", (\w+), ([^{]+), \{([^}]*)\}\}' % name, f.read())
    lowest, bore, throat = [float(v) for v in row.group(2).split(",")]
    design = [float(v) for v in row.group(3).split(",")]
    assert len(design) == len(KNOBS)
    made = {knob: value * unit for (knob, unit), value in zip(KNOBS, design)}
    return {"geom": CONE if row.group(1) == "GEOM_CONE" else CLOSED_TUBE, "exciter": REED, "reed": REEDS.index(name), "keytrack": 1, "voicing": LEGATO,
            **pipe(lowest, bore, throat), "pos": 0.01, "pickup": 0.99, "hardness": 0.5, "force": 6.0, "key_spread": 0, "distance": 1.5, "out_mix": 1.0,
            "reed_wheel": BREATH, "blow_bend": 0, **made, **changes}


def fingers(slide):
    """How long the fingers take between two tied notes, in ms: 10 on keys, longer when they roll off open holes (estimates)."""
    return {"blow_slide": slide}


def vibrato(depth, rate, delay):
    return {"blow_vibrato": depth, "blow_vibrato_rate": rate, "blow_vibrato_delay": delay}


if __name__ == "__main__":
    # The vibratos and the fingers are estimates, by the habits of their players: a clarinet has none.
    presets = {
        "Clarinet": reed("Clarinet", **fingers(12)),
        "Bass Clarinet": reed("Bass clarinet", **fingers(14)),
        "Duduk": reed("Duduk", **fingers(90), **vibrato(12, 5.0, 700)),
        "Crumhorn": reed("Crumhorn", **fingers(12)),
        "Tenor Saxophone": reed("Tenor saxophone", reed_wheel=BRIGHTNESS, **fingers(14), **vibrato(12, 5.2, 550)),
        "Oboe": reed("Oboe", **fingers(12), **vibrato(9, 5.6, 450)),
        "Bassoon": reed("Bassoon", **fingers(16), **vibrato(7, 5.0, 600)),
        "Shehnai": reed("Shehnai", **fingers(130), **vibrato(14, 5.8, 350)),
        # The bass of the family, 64 cm of apricot wood in A, on a reed an octave lower: a voice at the back of a cave.
        "Cave Duduk": reed("Duduk", **pipe(41, 0.0095), reed_hz=240.0, reed_air=0.45, reed_attack=110.0, reed_holes=700.0, **fingers(240), **vibrato(18, 3.4, 1100)),
        # Two octaves under a clarinet, more breath than reed.
        "Midnight Clarinet": reed("Bass clarinet", **pipe(26, 0.0150), reed_hz=750.0, reed_opening=0.35, reed_air=0.9, reed_attack=70.0, reed_holes=650.0, **fingers(60), **vibrato(8, 3.0, 900)),
    }
    assert math.isclose(reed("Clarinet")["size"], 0.580, rel_tol=0.02)
    for name, module in presets.items():
        write(name, [module], HALL)
    print(len(presets), "presets written")
