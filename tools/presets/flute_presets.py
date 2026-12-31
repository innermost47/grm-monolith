# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
"""Factory presets of the flutes: those of src/core/winds/FluteConstants.hpp, each blown its own way, and a few that nobody has carved.

Usage: python tools/presets/flute_presets.py
Everything written here is a knob of the module, on its card or on its Blow page: what a preset does, the artist can do.
A parameter a preset leaves out takes its default when the preset is loaded.
"""
import math
import os
import re

from preset_file import HALL, ROOT, write

OPEN_TUBE, CLOSED_TUBE, BLOW, MONO, LEGATO = 6, 7, 3, 1, 2
SPEED_OF_SOUND, END_CORRECTION = 343.0, 0.6133
FLUTES = ["Organ pipe", "Concert flute", "Alto recorder", "Native American flute", "Bansuri", "Quena", "Shakuhachi", "Ney", "Xiao", "Pan flute", "Dizi"]  # FluteId
# JetDesign, in its order: the knob, and its unit over the one of the table (BreathKnobs).
JET = [("jet_length", 1e3), ("jet_height", 1e3), ("jet_offset", 1), ("jet_edge", 1), ("jet_noise", 1), ("jet_chiff", 1), ("jet_attack", 1e3), ("jet_film", 1e3)]


def pipe(lowest, bore, closed=False):
    """The pipe that plays this note with every hole closed."""
    frequency = 440.0 * 2.0 ** ((lowest - 69) / 12.0)
    length = SPEED_OF_SOUND / ((4 if closed else 2) * frequency) - (1 if closed else 2) * END_CORRECTION * bore
    return {"size": length, "thickness": bore}


def flute(name, **changes):
    """The knobs of a flute, read from its row in SPECS, as the menu sets them (InstrumentBuilder), then what the player does with it."""
    with open(os.path.join(ROOT, "src", "core", "winds", "FluteConstants.hpp"), encoding="utf-8") as f:
        row = re.search(r'\{"%s", (\w+), ([^{]+), \{([^}]*)\}\}' % name, f.read())
    lowest, bore = [float(v) for v in row.group(2).split(",")]
    jet = [v.strip() for v in row.group(3).split(",")]
    numbers = [float(v) for v in jet if v != "true"]
    closed = row.group(1) == "GEOM_CLOSED_TUBE"
    made = {knob: value * unit for (knob, unit), value in zip(JET, numbers + [0.0] * (len(JET) - len(numbers)))}
    return {"geom": CLOSED_TUBE if closed else OPEN_TUBE, "exciter": BLOW, "flute": FLUTES.index(name), "keytrack": 1, "voicing": MONO if name == "Pan flute" else LEGATO,
            **pipe(lowest, bore, closed), "shape": 0.5, "pos": 0.01, "pickup": 0.99 if closed else 0.01, "hardness": 0.5, "force": 12.0,
            "key_spread": 0, "distance": 1.5, "out_mix": 1.0, **made, "jet_pipes": int("true" in jet), "blow_wheel": 1, **changes}


def fingers(slide):
    """How long the fingers take between two tied notes, in ms: 10 on keys, longer when they roll off open holes (estimates)."""
    return {"blow_slide": slide}


def vibrato(depth, rate, delay):
    return {"blow_vibrato": depth, "blow_vibrato_rate": rate, "blow_vibrato_delay": delay}


if __name__ == "__main__":
    # Around 5 Hz and a tenth of the pressure on a concert flute (Fletcher, "Acoustical correlates of flute performance technique", 1975).
    # The others are estimates, by the habits of their players.
    presets = {
        "Bansuri": flute("Bansuri", **fingers(80), **vibrato(8, 4.6, 900)),
        "Shakuhachi": flute("Shakuhachi", blow_leap=20, **fingers(55), **vibrato(24, 3.6, 1100)),
        "Ney": flute("Ney", **fingers(45), **vibrato(12, 4.2, 800)),
        "Quena": flute("Quena", blow_leap=25, **fingers(18), **vibrato(20, 5.6, 350)),
        "Native American Flute": flute("Native American flute", **fingers(35), **vibrato(18, 4.8, 500)),
        "Xiao": flute("Xiao", blow_lips=0.42, **fingers(50), **vibrato(10, 3.8, 1000)),
        "Pan Flute": flute("Pan flute", blow_leap=12, **vibrato(14, 5.2, 400)),
        "Concert Flute": flute("Concert flute", **fingers(10), **vibrato(10, 5.0, 450)),
        "Alto Recorder": flute("Alto recorder", **fingers(12), **vibrato(4, 5.0, 700)),
        "Dizi": flute("Dizi", blow_leap=20, **fingers(25), **vibrato(8, 5.8, 500)),
        # A breath more than a note: half of the air misses the edge, and a hard key leaps.
        "Storm Flute": flute("Shakuhachi", blow_leap=20, shape=0.62, jet_offset=0.8, jet_noise=2.6, jet_chiff=3.6, jet_edge=1.9, blow_lips=0.6, **fingers(140), **vibrato(35, 2.8, 700)),
        # Two metres of bamboo, slow to wake.
        "Giant Bamboo": flute("Bansuri", **pipe(40, 0.021), jet_length=16.0, jet_height=2.4, jet_attack=140.0, jet_noise=1.2, jet_chiff=1.6, blow_lips=0.62, **fingers(220), **vibrato(16, 2.6, 1200)),
        # Hardly any wind, hardly any edge: almost one harmonic alone.
        "Ice Flute": flute("Concert flute", **pipe(67, 0.0065), shape=0.3, jet_noise=0.05, jet_edge=0.45, jet_offset=0.05, jet_chiff=0.2, jet_attack=90.0, **fingers(10), **vibrato(6, 6.4, 250)),
        # A bass with the film of a dizi, in the middle of its pipe.
        "Paper Flute": flute("Dizi", **pipe(52, 0.012), jet_film=500.0 * pipe(52, 0.012)["size"], jet_length=10.0, jet_edge=1.6, jet_attack=55.0, blow_lips=0.58, **fingers(60), **vibrato(15, 4.4, 600)),
        # One pipe without a hole, played on its harmonics alone. A fujara is some 55 times longer than it is wide (Flutopedia); in G, 1.7 m.
        "Fujara": flute("Native American flute", **pipe(43, 0.016), jet_natural=1, jet_length=7.0, jet_noise=0.5, jet_chiff=2.6, jet_attack=35.0, **fingers(30), **vibrato(10, 4.0, 800)),
        # The small one of the shepherds, in C.
        "Koncovka": flute("Alto recorder", **pipe(60, 0.0085), jet_natural=1, jet_noise=0.3, jet_chiff=2.2, **fingers(20), **vibrato(6, 5.0, 600)),
    }
    assert math.isclose(flute("Pan flute")["size"], 0.2148, rel_tol=0.02)
    for name, module in presets.items():
        write(name, [module], HALL)
    print(len(presets), "presets written")
