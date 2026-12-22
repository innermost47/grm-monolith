# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
"""Factory presets of the singers in src/core/VocalConstants.hpp.

Usage: python tools/presets/voice_presets.py
A parameter a preset leaves out takes its default when the preset is loaded.
"""
import os
import re

from preset_file import HALL, ROOT, write

VOCAL_TRACT, VOICE, LEGATO = 9, 5, 2
CHOIR, SOLO, OVERTONE = 0, 1, 2
SQUEEZED, KARGYRAA = 1, 2
RUNS_OUT = 1  # Breathing
HARMONIC = 19  # LfoTarget
VOWELS = {"a": 0.0, "eh": 0.25, "i": 0.5, "o": 0.75, "u": 1.0}
SINGERS = ["Man", "Woman", "Child"]

with open(os.path.join(ROOT, "src", "core", "VocalConstants.hpp"), encoding="utf-8") as f:
    LENGTHS = [float(v) for v in re.search(r"TRACT_LENGTHS\[SINGER_COUNT\] = \{(.*?)\}", f.read()).group(1).split(",")]


def singer(who, vowel, style, **changes):
    index = SINGERS.index(who)
    return {"geom": VOCAL_TRACT, "exciter": VOICE, "voice_singer": index, "size": LENGTHS[index], "shape": VOWELS[vowel],
            "voice_style": style, "voice_air": 2, "hardness": 0.65, "force": 6.0, "distance": 1.5, "breathing": RUNS_OUT, "out_mix": 1.0, **changes}


ROOM = {**HALL, "coup_level": 12.0}

if __name__ == "__main__":
    write("Man Singer", [singer("Man", "eh", SOLO, voicing=LEGATO)], ROOM)
    write("Woman Singer", [singer("Woman", "eh", SOLO, distance=0.8, voicing=LEGATO)], ROOM)
    write("Children Choir", [singer("Child", "a", CHOIR, distance=0.8, pan=-0.3), singer("Child", "o", CHOIR, distance=0.8, pan=0.3)], {**ROOM, "coup_level": 8.0})
    # The tongue walks over the harmonics while the note holds.
    walk = {"lfo_target": HARMONIC, "lfo_rate": 0.12, "lfo_depth": 0.35}
    write("Mongolian Throat", [singer("Man", "eh", OVERTONE, voice_throat=SQUEEZED, hardness=0.8, voice_overtone=9.0, voicing=LEGATO, **walk)], ROOM)
    write("Kargyraa", [singer("Man", "eh", SOLO, voice_throat=KARGYRAA, hardness=0.8, voicing=LEGATO)], ROOM)
    print("5 presets written")
