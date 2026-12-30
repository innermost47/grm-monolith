# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
"""Factory presets of the flutes in src/core/winds/FluteConstants.hpp.

Usage: python tools/presets/flute_presets.py
A parameter a preset leaves out takes its default when the preset is loaded.
"""
import math
import os
import re

from preset_file import HALL, ROOT, write

OPEN_TUBE, CLOSED_TUBE, BLOW, MONO, LEGATO = 6, 7, 3, 1, 2
SPEED_OF_SOUND, END_CORRECTION = 343.0, 0.6133
FLUTES = ["Organ pipe", "Concert flute", "Alto recorder", "Native American flute", "Bansuri", "Quena", "Shakuhachi", "Ney", "Xiao", "Pan flute", "Dizi"]  # FluteId


def flute(name, **changes):
    """The knobs of a flute, read from its row in SPECS, as FluteMenu sets them."""
    with open(os.path.join(ROOT, "src", "core", "winds", "FluteConstants.hpp"), encoding="utf-8") as f:
        geom, lowest, bore = [v.strip() for v in re.search(r'\{"%s", (.*)\},' % name, f.read()).group(1).split(",")][:3]
    lowest, bore, closed = int(lowest), float(bore), geom == "GEOM_CLOSED_TUBE"
    frequency = 440.0 * 2.0 ** ((lowest - 69) / 12.0)
    length = SPEED_OF_SOUND / ((4 if closed else 2) * frequency) - (1 if closed else 2) * END_CORRECTION * bore
    return {"geom": CLOSED_TUBE if closed else OPEN_TUBE, "exciter": BLOW, "flute": FLUTES.index(name), "keytrack": 1, "voicing": MONO if name == "Pan flute" else LEGATO,
            "size": length, "thickness": bore, "shape": 0.5, "pos": 0.01, "pickup": 0.99 if closed else 0.01, "hardness": 0.5, "force": 12.0,
            "key_spread": 0, "distance": 1.5, "out_mix": 1.0, **changes}


if __name__ == "__main__":
    names = ["Bansuri", "Shakuhachi", "Ney", "Quena", "Native American flute", "Xiao", "Pan flute", "Concert flute", "Alto recorder", "Dizi"]
    assert math.isclose(flute("Pan flute")["size"], 0.2148, rel_tol=0.02)
    for name in names:
        write(name.title(), [flute(name)], HALL)
    print(len(names), "presets written")
