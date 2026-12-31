# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
"""Factory presets of the singers in src/core/winds/VocalConstants.hpp.

Usage: python tools/presets/voice_presets.py
A parameter a preset leaves out takes its default when the preset is loaded.
"""
import os
import re

from preset_file import HALL, ROOT, write

VOCAL_TRACT, VOICE, LEGATO = 9, 5, 2
CHOIR, SOLO, OVERTONE, WORDS = 0, 1, 2, 4
SQUEEZED, KARGYRAA = 1, 2
IN_TIME = 2  # Breathing
HARMONIC = 19  # LfoTarget
ORGANS = ["jaw", "tongue", "height", "lips", "larynx", "velum"]
REST = [0.367, 0.212, 0.346, 0.799, 0.584, 0.0]  # MouthGesture.hpp
SINGERS = ["Man", "Woman", "Child"]

with open(os.path.join(ROOT, "src", "core", "winds", "VocalConstants.hpp"), encoding="utf-8") as f:
    LENGTHS = [float(v) for v in re.search(r"TRACT_LENGTHS\[SINGER_COUNT\] = \{(.*?)\}", f.read()).group(1).split(",")]


with open(os.path.join(ROOT, "src", "core", "player", "MouthAnatomy.hpp"), encoding="utf-8") as f:
    rows = re.search(r"VOWEL_GESTURES\[VOWELS\] = \{(.*?)\}\};", f.read(), re.S).group(1)
GESTURES = [[float(v) for v in row.split(",")] for row in re.findall(r"\{([\d., ]+)\}?", rows)]
VOWELS = dict(zip(["a", "eh", "i", "o", "u"], [REST] + GESTURES))


def singer(who, vowel, style, **changes):
    index = SINGERS.index(who)
    return {"geom": VOCAL_TRACT, "exciter": VOICE, "voice_singer": index, "size": LENGTHS[index], **{"mouth_" + organ: place for organ, place in zip(ORGANS, VOWELS[vowel])},
            "voice_style": style, "voice_air": 2, "hardness": 0.65, "force": 6.0, "distance": 1.5, "breathing": IN_TIME, "out_mix": 1.0, **changes}


ROOM = {**HALL, "coup_level": 12.0}

if __name__ == "__main__":
    write("Man Singer", [singer("Man", "eh", SOLO, voicing=LEGATO, voice_ring=40.0, voice_fade=350.0, voice_belly=35.0, voice_wheel=1)], ROOM)
    write("Woman Singer", [singer("Woman", "eh", SOLO, distance=0.8, voicing=LEGATO, voice_ring=25.0, voice_fade=350.0, voice_belly=35.0, voice_wheel=1)], ROOM)
    write("Children Choir", [singer("Child", "a", CHOIR, distance=0.8, pan=-0.3, voice_fade=600.0), singer("Child", "o", CHOIR, distance=0.8, pan=0.3, voice_fade=600.0)], {**ROOM, "coup_level": 8.0})
    # The piano is the mouth: from C1 its consonants, from C2 its vowels, from C3 the melody, sung an octave lower. A small room lets the words through.
    write("Speaking Voice", [singer("Man", "a", WORDS, voice_mouth_keys=1, key_octave=3, voice_fade=60.0, breathing=IN_TIME)], {"coup_room": 5.0, "coup_furnish": 1.0, "coup_level": 0.0})
    # For the Voice roll: words written on its notes. The room is short enough to follow them.
    write("Singer with Words", [singer("Woman", "a", WORDS, voicing=LEGATO, voice_ring=25.0, voice_fade=120.0, voice_belly=35.0, voice_wheel=1)], {"coup_room": 5.0, "coup_furnish": 1.0, "coup_level": 0.0})
    # The tongue walks over the harmonics while the note holds.
    walk = {"lfo_target": HARMONIC, "lfo_rate": 0.12, "lfo_depth": 0.35}
    write("Mongolian Throat", [singer("Man", "eh", OVERTONE, voice_throat=SQUEEZED, hardness=0.8, voice_overtone=9.0, voicing=LEGATO, **walk)], ROOM)
    write("Kargyraa", [singer("Man", "eh", SOLO, voice_throat=KARGYRAA, hardness=0.8, voicing=LEGATO)], ROOM)
    print("7 presets written")
