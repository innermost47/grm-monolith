# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
"""A solo on the traditional theme of the Delhi school, as it is taught: theme, theme twice as fast, variations that only
move its own syllables, a cadence said three times.

Theme: "Delhi Kaida" in A Common Approach, Tabla Exercises (Music Mark, 2023). The variations are written here by the rules it
shows: the second half of each answers the first without the left hand (khali).
Usage: python tools/demos/delhi_kaida.py
"""
from song_file import HALL, Track, write
from tala import play, strike, theka

THEME = "Dha Ti Te Dha Ti Te Dha Dha Ti Te Dha Ge Tin Na Ke Na".split()
CLOSE = "Dha Ti Te Dha Ti Te Dha Dha Ti Te Dha Ge Dhin Na Ge Na".split()
MUTE = {"Dha": "Ta", "Ge": "Ke", "Dhin": "Tin"}
OPENINGS = ["Dha Ti Te Dha Ti Te Dha Dha Dha Ti Te Dha Ti Te Dha Dha",
            "Dha Dha Ti Te Dha Dha Ti Te Dha Ti Te Dha Ti Te Dha Dha",
            "Ti Te Dha Ti Te Dha Dha Dha Ti Te Dha Ti Te Dha Dha Dha",
            "Dha Ti Te Ti Te Dha Ti Te Ti Te Dha Dha Dha Ti Te Dha"]
SWING = [1.12, 0.84, 0.9, 1.05, 0.82, 0.9, 1.08, 0.95]


def closed(bols):
    return [MUTE.get(b, b) for b in bols]


right, left, claps = Track(), Track(), Track()
at = theka(right, left, 0.0, force=0.72)
at = play(right, left, at, 0.5, THEME, 0.85, SWING)
at = play(right, left, at, 0.5, closed(THEME[:8]) + CLOSE[8:], 0.85, SWING)
for force in (0.8, 0.95):
    at = play(right, left, at, 0.25, THEME + CLOSE, force, SWING)
    at = play(right, left, at, 0.25, closed(THEME) + CLOSE, force, SWING)
for i, opening in enumerate(OPENINGS):
    opening = opening.split()
    force = 0.85 + 0.06 * i
    at = play(right, left, at, 0.25, opening + THEME, force, SWING)
    at = play(right, left, at, 0.25, closed(opening) + CLOSE, force, SWING)
# Said three times, the last Dha of the third on the first beat of the cycle.
cadence = "Dha Ti Te Dha Ti Te Dha Dha Ti Te Dha Ge Dhin Na Ge Na Dha - - - - -".split()
length = 0.25 * len(cadence)
start = at + 16.0 - 3 * length + 0.25 * 6
play(right, left, at, 0.25, "Dha Ti Te Dha Ti Te Dha Dha Ti Te Dha Ge Dhin Na Ge Na".split()[:int((start - at) / 0.25)], 0.8, SWING)
for i in range(3):
    play(right, left, start + i * length, 0.25, cadence, 0.95 + 0.08 * i, SWING)
at = theka(right, left, at + 16.0, force=0.85)
strike(right, left, at, 1.0, "Dha", 1.1)
length = at + 4.0

# The hand that keeps the cycle: struck on 1, 5 and 13, silent on 9.
for cycle in range(int(at / 16) + 1):
    for beat, force in ((0, 0.6), (4, 0.42), (12, 0.42)):
        if cycle * 16 + beat < length:
            claps.note(cycle * 16 + beat, 1.0, 60, force)

# The heel of the left hand travels: the bass breathes with the sentence. The right hand opens as the solo grows.
left.curve("hardness", [(0.0, 0.4), (32.0, 0.45), (64.0, 0.6), (80.0, 0.45), (112.0, 0.6), (128.0, 0.7), (length, 0.4)])
right.curve("pos", [(0.0, 0.5), (48.0, 0.5), (56.0, 0.42), (64.0, 0.5), (96.0, 0.56), (112.0, 0.46), (128.0, 0.5), (length, 0.5)])
write(2, "Delhi kaida", "A tabla solo in teental", "Its strokes, on the piano roll of Alpha and Beta: the same syllables, never twice the same force.",
      "Traditional theme of the Delhi school (Music Mark, A Common Approach, 2023). Variations written for this demo.", 92, length,
      [("Tabla", 0, {"pan": 0.18}, right), ("Tabla", 1, {"pan": -0.18}, left),
       ("Sitar and Tabla", 1, {"pan": 0.0, "distance": 1.2, "gain": 2.0}, None), ("Manjira", 0, {"distance": 2.0, "gain": 0.0, "pan": 0.35}, claps)], {**HALL, "coup_level": 5.0})
