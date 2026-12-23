# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
"""Two an dro, the chain dance of the Vannes country, played as at a night feast: a first flute says each phrase, a second
answers alone while the first breathes (the way of the kan ha diskan and of the pairs of pipers), over a guitar and a drum.

The tunes are traditional, as they are written on https://thesession.org/tunes/9164 and https://thesession.org/tunes/9144 (moved
here from D to A). The accompaniment was written for this demo.
Usage: python tools/demos/an_dro.py
"""
import random
import re

from song_file import HALL, Track, write

random.seed(9164)  # a hand is never quite the same, and this one is the same at each writing
SCALE = {"C": 60, "D": 62, "E": 64, "F": 65, "G": 67, "A": 69, "B": 71}
FIRST = ["ABcA B2e2|d2dc B2cB|ABcA B2e2|d2dc B4", "efed c2e2|dcBA E4|A2cA d2dc|B2c2 A4"]
SECOND = ["GAGF D2A2|G2F2 D2A2|GAGF D2AG|F2D2 A4", "D2EF E2A2|G2FE FGFE|D2EF E2A2|GFEF D4"]


def notes(abc, sharps="", moved=0):
    """(length in quarters, key) of a tune written in ABC, an eighth for the unit."""
    for letter, eighths in re.findall(r"([A-Ga-g])(\d?)", abc):
        yield 0.5 * int(eighths or 1), SCALE[letter.upper()] + (12 if letter.islower() else 0) + (1 if letter.upper() in sharps else 0) + moved


def sing(track, start, abc, force, sharps="", moved=0):
    """Short notes are parted by the tongue on the beat and tied after it; the long ones swell in their curve, and some are cut above."""
    at = start
    for length, key in notes(abc, sharps, moved):
        strong = at % 2.0 == 0.0
        begun = at + random.uniform(0.0, 0.012)
        if strong and length >= 1.0 and key >= 69:  # the cut: a short note above
            track.note(begun, 0.09, key + 2, 0.75 * force)
            begun += 0.085
        track.note(begun, at + length - begun + (0.012 if not strong and length < 1.0 else -0.05), key, force * (1.1 if strong else 0.9) * random.uniform(0.96, 1.04))
        at += length
    return at


def breathe(track, start, end, low, high):
    """Each phrase of two bars swells and falls."""
    at = start
    while at < end:
        track.curve("breath", [(at, low), (at + 3.0, high), (at + 6.0, high - 0.02), (min(at + 7.8, end), low)])
        at += 8.0


flute, answer, guitar, drum = Track(), Track(), Track(), Track()
INTRO = 16.0
at = INTRO
PASSES = [(FIRST, "", 0)] * 2 + [(SECOND, "FC", 7)] * 2 + [(FIRST, "", 0)]
for turn, (tune, sharps, moved) in enumerate(PASSES):
    for phrase in tune:
        last = turn == len(PASSES) - 1
        sing(flute, at, phrase, 0.78 + 0.03 * turn, sharps, moved)
        if turn >= 2 or last:
            sing(answer, at, phrase, 0.55, sharps, moved - 12 if moved else 0)
        sing(answer, at + 16.0, phrase, 0.78, sharps, moved)
        if last:
            sing(flute, at + 16.0, phrase, 0.86, sharps, moved)
        at += 32.0
end = at
breathe(flute, INTRO, end, 0.87, 0.92)
breathe(answer, INTRO, end, 0.87, 0.915)

# The guitar, tuned openly in A: a bass on 1 and 3, the open fifth pushed before the beat. Its chords change with the phrase.
MINOR = [[45, 52, 57, 60], [43, 50, 55, 59], [45, 52, 57, 60], [43, 50, 55, 59]]
MINOR_B = [[45, 52, 57, 60], [40, 52, 56, 59], [50, 53, 57, 62], [45, 52, 57, 64]]
MAJOR = [[45, 52, 57, 61], [50, 54, 57, 62], [45, 52, 57, 61], [40, 52, 56, 59]]
MAJOR_B = [[45, 52, 57, 61], [50, 54, 57, 62], [45, 52, 57, 61], [45, 52, 57, 64]]


def bar(start, chord, force):
    """One string after another, as a track has one voice: the bass on 1 and 3, the chord between, pushed at the end of the bar."""
    line = [(0.0, 0, 1.0), (0.5, 2, 0.6), (1.0, 1, 0.72), (1.5, 3, 0.66), (2.0, 0, 0.92), (2.5, 2, 0.6), (3.0, 1, 0.7), (3.25, 2, 0.55), (3.5, 3, 0.74), (4.0, 0, 0)]
    for (t, string, strong), (after, *_) in zip(line, line[1:]):
        begun = start + t + random.uniform(0.0, 0.01)
        guitar.note(begun, start + after - begun - 0.01, chord[string], force * strong * random.uniform(0.93, 1.05))


C = 36  # keys of the frame drum: DrumConstants.hpp, Daf
DOUM, TEK, TEK_LIGHT, KA, KA_LIGHT, RINGS = 0, 2, 3, 4, 6, 7


def beat(start, force, full):
    line = [(0.0, DOUM, 1.0), (1.0, TEK, 0.62), (1.5, KA_LIGHT, 0.45), (2.0, DOUM, 0.8), (2.5, DOUM, 0.5), (3.0, TEK, 0.72), (3.5, KA_LIGHT, 0.5)]
    if full:
        line += [(0.5, TEK_LIGHT, 0.35), (0.75, KA_LIGHT, 0.3), (2.75, KA_LIGHT, 0.32), (3.25, TEK_LIGHT, 0.35), (3.75, TEK_LIGHT, 0.4)]
    for t, stroke, strong in line:
        drum.note(start + t + random.uniform(0.0, 0.012), 0.22, C + stroke, force * strong * random.uniform(0.92, 1.06))


for i in range(4):
    bar(4.0 * i, MINOR[i], 0.62 + 0.04 * i)
    if i >= 2:
        beat(4.0 * i, 0.55, False)
at = INTRO
for turn, (tune, _, moved) in enumerate(PASSES):
    for chords in ((MAJOR, MAJOR_B) if moved else (MINOR, MINOR_B)):
        for i in range(8):
            bar(at, chords[i % 4], 0.66 + 0.035 * turn)
            beat(at, 0.6 + 0.05 * turn, turn > 0)
            at += 4.0
for i, key in enumerate((45, 52, 57, 61, 64)):  # one last chord, rolled
    guitar.note(end + 0.12 * i, 0.11 if i < 4 else 6.0, key, 0.72)
flute.note(end, 3.0, 69, 0.8)
answer.note(end, 3.0, 57 + 12, 0.7)
drum.note(end, 1.0, C + DOUM, 0.9)
length = end + 8.0
flute.curve("breath", [(end, 0.89), (end + 1.5, 0.91), (end + 3.0, 0.84)])
write(3, "An dro", "Two flutes, guitar and frame drum", "The breath of the two flutes, a curve under their notes: one speaks while the other breathes.",
      "Two traditional tunes from Brittany (thesession.org, 9164 and 9144). Accompaniment written for this demo.", 132, length,
      [("Concert Flute", 0, {"pan": -0.3}, flute), ("Alto Recorder", 0, {"pan": 0.3}, answer),
       ("strings:1", 0, {"distance": 0.8, "gain": -5.0}, guitar), ("Daf", 0, {"pan": 0.1, "distance": 1.6}, drum)], {**HALL, "coup_level": 5.0})
