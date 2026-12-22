# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
"""Factory presets of the singers in src/core/VocalConstants.hpp.

Usage: python tools/presets/voice_presets.py
A parameter a preset leaves out takes its default when the preset is loaded.
"""
import os
import re

from preset_file import ROOT, write

VOCAL_TRACT, VOICE, LEGATO = 9, 5, 2
CHOIR, SOLO = 0, 1
VOWELS = {"a": 0.0, "eh": 0.25, "i": 0.5, "o": 0.75, "u": 1.0}
SINGERS = ["Man", "Woman", "Child"]

with open(os.path.join(ROOT, "src", "core", "VocalConstants.hpp"), encoding="utf-8") as f:
    LENGTHS = [float(v) for v in re.search(r"TRACT_LENGTHS\[SINGER_COUNT\] = \{(.*?)\}", f.read()).group(1).split(",")]


def singer(who, vowel, style, **changes):
    index = SINGERS.index(who)
    return {"geom": VOCAL_TRACT, "exciter": VOICE, "voice_singer": index, "size": LENGTHS[index], "shape": VOWELS[vowel],
            "voice_style": style, "voice_air": 1, "hardness": 0.5, "force": 6.0, "distance": 1.0, "out_mix": 1.0, **changes}


ROOM = {"coup_room": 10.0, "coup_level": 10.0}

if __name__ == "__main__":
    write("Man Singer", [singer("Man", "eh", SOLO, voicing=LEGATO)], ROOM)
    write("Woman Singer", [singer("Woman", "eh", SOLO, voicing=LEGATO)], ROOM)
    write("Children Choir", [singer("Child", "a", CHOIR, pan=-0.3), singer("Child", "o", CHOIR, pan=0.3)], ROOM)
    print("3 presets written")
