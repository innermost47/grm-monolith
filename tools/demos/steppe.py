# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
"""One throat, two voices: a held C and the melody its own harmonics make, over a lower throat, a bowed string and the trot of a horse.

What is traditional is the way to do it: a melody on the harmonics 6, 8, 9, 10, 12 of a held note, the seventh and the eleventh
skipped (https://en.wikipedia.org/wiki/Overtone_singing), sentences as long as a breath. No transcription of a song in the public
domain was found; this melody was written for this demo.
Usage: python tools/demos/steppe.py
"""
from song_file import HALL, Track, write

C3, FIRST, LAST = 48, 4.0, 16.0  # MIDI key of the held note, range of the Harmonic knob
voice, deep, fiddle, drum = Track(drone=True), Track(drone=True), Track(), Track()
# (length in quarters, harmonic); 0: a breath is taken.
SENTENCES = [
    [(3, 8), (1, 9), (4, 10), (1, 9), (3, 8), (2, 0)],
    [(2, 8), (1, 9), (1, 10), (4, 12), (1, 10), (1, 9), (3, 8), (1, 0)],
    [(1, 12), (1, 10), (2, 12), (1, 10), (1, 9), (2, 10), (1, 9), (1, 8), (3, 6), (1, 0)],
    [(1, 6), (1, 8), (2, 9), (1, 10), (1, 9), (4, 8), (2, 6), (3, 8), (3, 0)],
]
KEYS = {6: 67, 8: 72, 9: 74, 10: 76, 12: 79}  # what the bow plays, two octaves above the harmonic's own place in the row
travel = lambda harmonic: (harmonic - FIRST) / (LAST - FIRST)


def sentence(at, line, sung, bowed, tremble):
    start, last = at, None
    for length, harmonic in line:
        if harmonic == 0:
            if sung and at > start:
                voice.note(start, at - start, C3, 0.8)
            at += length
            continue
        if sung:
            place = travel(harmonic)
            voice.curve("voice_overtone", [(at + (0.12 if last else 0.0), place), (at + length - 0.02, place)])
            if tremble and length >= 3:  # the tongue flutters between two neighbours, as a bird does
                step = 0.125
                for k in range(int(1.5 / step)):
                    voice.curve("voice_overtone", [(at + length - 1.6 + k * step, place + (0.055 if k % 2 else 0.0))])
        if bowed:
            low = KEYS[harmonic] - 12
            if last and length >= 1:  # a grace from the note before
                fiddle.note(at, 0.16, KEYS[last] - 12, 0.5)
                fiddle.note(at + 0.14, length - 0.12, low, 0.62)
            else:
                fiddle.note(at, length + 0.04, low, 0.62)
        last = harmonic
        at += length
    return at


# The bow alone, then the throat, then both; the deep throat holds the ground.
at = sentence(2.0, SENTENCES[0], False, True, False)
sung_from = at
for turn in range(2):
    for i, line in enumerate(SENTENCES):
        at = sentence(at, line, True, turn == 1, turn == 1 or i == 3)
voice.note(at, 9.0, C3, 0.8)
voice.curve("voice_overtone", [(at, travel(8)), (at + 2, travel(8)), (at + 2.2, travel(12)), (at + 4, travel(12)), (at + 4.2, travel(10)), (at + 5.5, travel(9)), (at + 6, travel(8)), (at + 9, travel(8))])
fiddle.note(at, 8.0, 60, 0.6)
end = at + 9.0
length = end + 4.0
voice.curve("breath", [(sung_from, 0.70), (sung_from + 2, 0.78), (end - 3, 0.80), (end, 0.70)])

# The deep throat breathes elsewhere than the other, so that the ground never stops.
t = sung_from + 28.0
while t < end - 4.0:
    held = min(11.0, end - t)
    deep.note(t, held, C3, 0.62)  # these folds sound an octave lower
    t += held + 1.0
deep.tune([(sung_from + 28.0, -0.5), (sung_from + 28.6, 0.0), (length, 0.0)])

# A trot: long, short, long, short; the hands grow and leave.
t = sung_from
k = 0
while t < end - 1.0:
    grow = min(1.0, 0.45 + 0.012 * (t - sung_from))
    for beat, stroke, force in ((0.0, 0, 0.75), (0.667, 3, 0.4), (1.0, 2, 0.5), (1.667, 6, 0.38)):
        drum.note(t + beat, 0.2, 36 + stroke, force * grow * (1.08 if k % 4 == 0 else 1.0))
    t += 2.0
    k += 1
drum.note(end - 1.0, 1.0, 36, 0.7)

# The bow swells inside each sentence and leans before it lets go.
fiddle.curve("force", [(0.0, 0.55), (4.0, 0.66), (14.0, 0.58), (sung_from + 60.0, 0.58), (sung_from + 70.0, 0.68), (end - 4.0, 0.70), (end, 0.5)])
BOW = {"geom": 1, "exciter": 2, "keytrack": 1, "voicing": 2, "material": 7, "size": 0.6, "loss": 0.004, "tilt": 0.1, "pos": 0.12, "pickup": 0.2, "force": 3.0, "hardness": 0.5,
       "distance": 1.2, "pan": -0.35, "gain": 17.0}
write(5, "Steppe", "Throat singing, a bow and a trotting drum", "The Harmonic curve of Alpha, under its line: the held note never moves, the melody is the tongue walking over its harmonics.",
      "The technique is traditional (harmonics 6, 8, 9, 10 and 12 of a held note); the melody was written for this demo.", 84, length,
      [("Mongolian Throat", 0, {"lfo_depth": 0.0, "pan": 0.0, "gain": 12.0}, voice), ("Kargyraa", 0, {"pan": 0.25, "gain": 12.0}, deep), ("", 0, BOW, fiddle), ("Daf", 0, {"distance": 2.5, "pan": 0.1, "gain": -8.0}, drum)],
      {**HALL, "coup_room": 25.0, "coup_furnish": 0.1, "coup_level": 7.0})
