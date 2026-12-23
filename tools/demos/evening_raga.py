# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
"""Sitar, tanpura and tabla in the raga Yaman: a slow opening without beat, a composition in the slow teental of the Masit Khan
school (its strokes "dir da dir da ra, da da ra", from the twelfth beat, are what makes one), its second part, runs, and a cadence.

The scale, its ways up and down and its phrases (N R G; M D N S; P M G R S) are those of https://ragajunglism.org/ragas/yaman/ .
The melody was written for this demo inside those rules: it is no one's composition.
Usage: python tools/demos/evening_raga.py
"""
from song_file import HALL, Track, write
from tala import play, strike, theka

SA = 60
SA_WIRE, HIGH_SA_WIRE = 40, 41  # the keys that strike the two rhythm strings
JHALA, LAST = 160.0, 192.0  # first beats
DEGREES = {"S": 0, "R": 2, "G": 4, "M": 6, "P": 7, "D": 9, "N": 11}  # M is sharp in Yaman


def key(name):
    """A comma below, an apostrophe above: N, is the seventh under Sa."""
    return SA + DEGREES[name[0]] + 12 * (name.count("'") - name.count(","))


sitar, right, left = Track(), Track(), Track()

# The opening: each sentence dwells on a note and comes back. (start, length, note, force, pulled from)
OPENING = [(2.0, 2.5, "N,", 0.55, None), (4.5, 1.0, "R", 0.5, None), (5.5, 4.5, "G", 0.62, -2), (10.0, 0.75, "R", 0.45, None), (10.75, 3.25, "S", 0.55, -1),
           (15.0, 1.0, "N,", 0.5, None), (16.0, 1.0, "R", 0.55, None), (17.0, 1.5, "G", 0.6, None), (18.5, 3.0, "M", 0.68, -2), (21.5, 0.75, "G", 0.5, None),
           (22.25, 2.75, "P", 0.7, -1), (25.0, 0.5, "M", 0.5, None), (25.5, 0.5, "G", 0.5, None), (26.0, 1.5, "R", 0.55, 2), (27.5, 3.5, "S", 0.6, None)]
for start, held, name, force, pulled in OPENING:
    sitar.note(start, held, key(name), force)
    if pulled is not None:
        sitar.pull(start, min(0.55, 0.4 * held), pulled)
# The held third trembles, as a finger does that will not leave it.
sitar.tune([(7.2, 0.0), (7.5, 0.35), (7.8, 0.0), (8.1, 0.35), (8.4, 0.0), (8.7, 0.25), (9.0, 0.0)])

# One cycle from its twelfth beat. (beats, notes): two notes are "dir", one down and one up.
FIRST = [(1, "N, N,"), (1, "D,"), (1, "N, R"), (1, "N,"), (1, "R"), (1, "G"), (1, "G"), (1, "R"), (1, "G M"), (1, "P"), (1, "M G"), (1, "R"), (1, "G"), (1, "N,"), (1, "R"), (1, "S")]
SECOND = [(1, "G G"), (1, "M"), (1, "D D"), (1, "N"), (1, "D"), (1, "S'"), (1, "S'"), (1, "N"), (1, "N R'"), (1, "G'"), (1, "R' S'"), (1, "N"), (1, "D"), (1, "P"), (1, "M"), (1, "G")]


def composition(start, cycle, force=0.7):
    at = start
    for i, (beats, names) in enumerate(cycle):
        names = names.split()
        step = beats / len(names)
        for k, name in enumerate(names):
            strong = 1.18 if i == 5 else 1.0 if k == 0 else 0.78
            sitar.note(at + k * step, step * 0.97, key(name), force * strong)
        # Arriving on the first beat and on the long notes, the string is pulled.
        if i in (5, 9) and len(names) == 1:
            sitar.pull(at, 0.22, -2 if i == 5 else -1)
        at += beats
    return at


def run(start, names, step, force=0.62):
    names = names.split()
    for i, name in enumerate(names):
        if name != "-":
            sitar.note(start + i * step, step * 1.02, key(name), force * (1.15 if i % 4 == 0 else 0.86) * (0.9 + 0.25 * i / len(names)))
    return start + len(names) * step


# Beat 12 of the cycle before the tabla enters is at 43: its first beat at 48.
at = composition(43.0, FIRST)
at = composition(at, FIRST, 0.74)
at = composition(at, SECOND, 0.78)
at = composition(at, FIRST, 0.74)
at = composition(at, FIRST[:9], 0.76)
at = run(at, "N, R G M D N S' N D P M G R G M P M G R S N, R G R S - - -", 0.25)
assert at == 123.0  # the twelfth beat of a cycle
at = composition(at, SECOND, 0.8)
at = composition(at, FIRST[:6], 0.8)
at = run(at, "G M D N S' R' G' R' S' N D P M P D N S' N D P M G R G M P M G R S N, R G R N, R S - - -", 0.25, 0.68)
at = composition(at, FIRST[:5], 0.8)
assert at == JHALA

# The end: the pulse on the melody string, the rhythm strings between, then the cadence three times.
for i, name in enumerate("G G M P D P M G R G M G R R S S".split()):
    sitar.note(JHALA + i, 1.0, key(name), 0.82 + 0.012 * i)  # it goes on under the strokes
    for k, (wire, force) in enumerate(((SA_WIRE, 0.42), (HIGH_SA_WIRE, 0.5), (SA_WIRE, 0.42))):
        sitar.note(JHALA + i + 0.25 * (k + 1), 0.25, wire, force + 0.012 * i)
CADENCE = "N, R G M D N S' - - -"
SPAN = 0.25 * 10
BEGIN = LAST - 2 * SPAN - 0.25 * 6  # its third Sa falls on the first beat
for name, t, held in (("S", 0, 1), ("N,", 1, 1), ("R", 2, 1), ("G", 3, 2), ("M", 5, 1), ("G", 6, 1), ("R", 7, 1), ("S", 8, 1.4)):
    sitar.note(JHALA + 16 + t, held, key(name), 0.66)
sitar.pull(JHALA + 19, 0.4, -2)
for i in range(3):
    run(BEGIN + i * SPAN, CADENCE, 0.25, 0.76 + 0.07 * i)
length = LAST + 8.0
sitar.note(LAST + 0.5, 7.0, key("S"), 0.8)

# The tabla waits for the first beat, and answers the runs.
at = play(right, left, 47.0, 0.25, "Ge Ti Te Ge", 0.6)
at = theka(right, left, 48.0, 4, 0.66)
at = theka(right, left, at, 1, 0.72)
at = theka(right, left, at, 2, 0.76)
at = theka(right, left, at, 1, 0.8)
at = play(right, left, JHALA + 16, 1.0, "Dha Dhin Dhin Dha Dha Dhin Dhin Dha", 0.74)
for i in range(3):
    play(right, left, BEGIN + i * SPAN, 0.25, "Dha Ti Te Dha Ge Ti Dha - - -", 0.85 + 0.07 * i)
strike(right, left, LAST, 2.0, "Dhin", 1.05)
strike(right, left, LAST + 2, 2.0, "Dha", 0.5)

# The hand is gentle in the opening, nearer the bridge and firmer at the end.
sitar.curve("force", [(0.0, 0.62), (30.0, 0.7), (48.0, 0.74), (107.0, 0.74), (150.0, 0.8), (JHALA, 0.84), (LAST, 0.86), (length, 0.62)])
sitar.curve("pos", [(0.0, 0.25), (43.0, 0.2), (150.0, 0.17), (JHALA, 0.13), (JHALA + 16, 0.15), (length, 0.25)])
write(1, "Evening raga", "Sitar, tanpura and tabla in Yaman", "The line of the sitar on its piano roll: each bend is a string pulled aside. Then the strings of the tanpura, on their own roll.",
      "The raga, the tala and the strokes of the composition are traditional; the melody was written for this demo by their rules.", 72, length,
      [("Sitar and Tabla", 0, {}, sitar), ("Sitar and Tabla", 1, {}, None), ("Sitar and Tabla", 2, {}, right), ("Sitar and Tabla", 3, {}, left)],
      {**HALL, "coup_room": 14.0})
