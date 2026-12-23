# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
"""Chopin's prelude in E minor, opus 28 no. 4 (1839, in the public domain): a melody that sighs over chords whose voices come
down one at a time. Four pianos of one string each: the melody, and the three voices of the left hand.

The notes were checked against the edition encoded at https://github.com/craigsapp/chopin-preludes . Where the score has more
than four notes at once (bars 17, 24 and 25), the doubled ones are left out. The time, the forces and the pedal are ours.
The melody comes a little before the chords it is written with, as pianists play it: 30 ms on average, W. Goebl, "Melody lead
in piano performance: Expressive device or artifact?", J. Acoust. Soc. Am. 110 (2001).
Usage: python tools/demos/prelude.py
"""
import random
from bisect import bisect_right

from song_file import HALL, Track, write

random.seed(28)  # a hand is never quite the same, and this one is the same at each writing
STEPS = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}
BAR, EIGHTH = 4.0, 0.5
BPM = 60
LEAD = 0.025  # quarters, which are seconds here: the melody before its chord


def key(name):
    """C4 is the middle of the keyboard."""
    return 12 * (int(name[-1]) + 1) + STEPS[name[0]] + name.count("#") - name.count("b")


# The left hand, bar by bar: how many eighths each chord is repeated, and its notes from the bass up ("-" for none).
LEFT = {
    1: [(8, "G3 B3 E4")],
    2: [(4, "F#3 A3 E4"), (4, "F#3 A3 Eb4")],
    3: [(4, "F3 A3 Eb4"), (2, "F3 A3 D4"), (2, "F3 G#3 D4")],
    4: [(4, "E3 G#3 D4"), (2, "E3 G3 D4"), (2, "E3 G3 C#4")],
    5: [(4, "E3 G3 C4"), (4, "E3 F#3 C4")],
    6: [(4, "E3 F#3 C4"), (4, "D#3 F#3 C4")],
    7: [(8, "D3 F#3 C4")],
    8: [(4, "D3 F3 C4"), (4, "D3 F3 B3")],
    9: [(2, "C3 E3 B3"), (6, "C3 E3 A3")],
    10: [(2, "B2 E3 A3"), (2, "B2 D#3 A3"), (4, "C3 E3 A3")],
    11: [(4, "B2 D#3 A3"), (4, "C3 E3 A3")],
    13: [(8, "G3 B3 E4")],
    14: [(4, "F#3 A3 E4"), (4, "F3 A3 Eb4")],
    15: [(2, "F3 Ab3 Eb4"), (2, "F3 Ab3 D4"), (4, "E3 G#3 D4")],
    16: [(2, "E3 G3 D4"), (2, "E3 G3 C#4"), (2, "C#3 E3 A#3"), (2, "C3 E3 A3")],
    19: [(4, "B2 E3 B3"), (4, "C3 E3 A3")],
    20: [(4, "B2 E3 B3"), (2, "B2 D#3 B3"), (2, "B2 D#3 A3")],
    21: [(4, "C3 G3 -"), (2, "C3 Bb3 -"), (2, "C3 E3 A3")],
    22: [(2, "B2 E3 A3"), (2, "B2 E3 G#3"), (4, "B2 E3 G3")],
}
# What is not repeated chords: (bar, beat, length, voice from the bass, note).
APART = [(12, 0.0, 1.7, 0, "B2"), (12, 0.0, 1.7, 1, "D#3"), (12, 0.0, 1.7, 2, "A3"),
         (17, 0.0, 4.0, 0, "B1"), (17, 0.5, 0.5, 1, "A3"), (17, 0.5, 0.5, 2, "C4"), (17, 1.0, 0.5, 1, "A3"), (17, 1.0, 0.5, 2, "C4"), (17, 1.5, 0.5, 1, "A3"),
         (17, 1.5, 0.5, 2, "C4"), (17, 2.0, 0.5, 1, "G3"), (17, 2.0, 0.5, 2, "D#4"), (17, 2.5, 0.5, 1, "G3"), (17, 2.5, 0.5, 2, "E4"), (17, 3.0, 0.5, 1, "G3"),
         (17, 3.0, 0.5, 2, "E4"), (17, 3.5, 0.5, 1, "G3"), (17, 3.5, 0.5, 2, "E4"),
         (18, 0.0, 0.5, 0, "A3"), (18, 0.0, 0.5, 1, "C4"), (18, 0.0, 0.5, 2, "E4"), (18, 0.5, 0.5, 0, "A3"), (18, 0.5, 0.5, 1, "C4"), (18, 0.5, 0.5, 2, "E4"),
         (18, 1.0, 0.5, 0, "A2"), (18, 1.5, 0.5, 0, "E3"), (18, 1.5, 0.5, 1, "F#3"), (18, 1.5, 0.5, 2, "C4"),
         (18, 2.0, 0.5, 0, "B2"), (18, 2.0, 0.5, 1, "E3"), (18, 2.0, 0.5, 2, "B3"), (18, 2.5, 0.5, 0, "B2"), (18, 2.5, 0.5, 1, "E3"), (18, 2.5, 0.5, 2, "B3"),
         (18, 3.0, 0.5, 0, "C3"), (18, 3.0, 0.5, 1, "E3"), (18, 3.0, 0.5, 2, "A3"), (18, 3.5, 0.5, 0, "C3"), (18, 3.5, 0.5, 1, "E3"), (18, 3.5, 0.5, 2, "A3"),
         (23, 0.0, 2.0, 0, "Bb2"), (23, 0.0, 2.0, 1, "C3"), (23, 0.0, 2.0, 2, "G3"),
         (24, 0.0, 2.0, 0, "B1"), (24, 0.0, 2.0, 1, "F#3"), (24, 0.0, 2.0, 2, "B3"), (24, 2.0, 2.0, 0, "B1"), (24, 2.0, 2.0, 1, "F#3"), (24, 2.0, 2.0, 2, "B3"),
         (25, 0.0, 5.0, 0, "E1"), (25, 0.0, 5.0, 1, "G3"), (25, 0.0, 5.0, 2, "B3")]
T = 1.0 / 3.0
# The melody: (bar, [(length, note)]); a length below 0.1 is a grace note, taken from the note after it.
RIGHT = [(0, [(0.75, "B3"), (0.25, "B4")]), (1, [(3, "B4"), (1, "C5")]), (2, [(3, "B4"), (1, "C5")]), (3, [(3, "B4"), (1, "C5")]), (4, [(3, "B4"), (1, "Bb4")]),
         (5, [(3, "A4"), (1, "B4")]), (6, [(3, "A4"), (1, "B4")]), (7, [(3, "A4"), (0.75, "B4"), (0.25, "A4")]), (8, [(3, "A4"), (2, "G#4")]),
         (9, [(0, None), (0.5, "A4"), (0.5, "B4"), (0.5, "D5"), (0.5, "C5"), (0.5, "E4"), (0.5, "A4")]), (10, [(3, "F#4"), (1, "A4")]),
         (11, [(3, "F#4"), (0.09, "B4"), (0.91, "A4")]), (12, [(0.5, "G4"), (0.5, "F#4"), (0.5, "C4"), (0.5, "B3"), (0.5, "D#4"), (0.5, "F#4"), (T, "D5"), (T, "C5"), (T, "B4")]),
         (13, [(3, "B4"), (1, "C5")]), (14, [(3, "B4"), (1, "C5")]), (15, [(3, "B4"), (1, "C5")]),
         (16, [(0.75, "B4"), (0.25, "A#4"), (0.4, "A#4"), (0.15, "B4"), (0.15, "A#4"), (0.15, "G##4"), (0.15, "A#4"), (1, "G5"), (0.75, "F#5"), (0.25, "E5")]),
         (17, [(0.5, "E5"), (0.5, "D#5"), (0.5, "C6"), (0.5, "D#5"), (0.5, "D#5"), (0.5, "E5"), (0.5, "G5"), (0.5, "B4")]),
         (18, [(0.5, "D5"), (0.5, "C5"), (T, "E5"), (T, "E4"), (T, "A4"), (1.5, "F#4"), (0.5, "A4")]), (19, [(3, "F#4"), (0.09, "B4"), (0.91, "A4")]),
         (20, [(3.75, "F#4"), (0.25, "E4")]), (21, [(3, "E4"), (1, "F#4")]), (22, [(3, "E4"), (1, "F#4")]), (23, [(2, "E4")]),
         (24, [(2, "E4"), (2, "D#4")]), (25, [(5, "E4")])]
# How fast it goes, against the metronome, from one place (bar, beat) to the next.
PACE = [(0, 3.0, 0.72), (1, 0.0, 0.88), (2, 0.0, 0.98), (4, 0.0, 1.0), (4, 3.5, 0.92), (6, 0.0, 1.0), (8, 0.0, 0.98), (8, 3.5, 0.84), (9, 1.0, 0.86), (9, 3.5, 1.0), (10, 1.0, 0.96),
        (11, 2.0, 0.94), (11, 3.9, 0.74), (12, 0.0, 0.7), (12, 1.0, 0.82), (12, 2.4, 0.78), (12, 3.0, 0.62), (12, 3.95, 0.5), (13, 0.0, 0.84), (14, 0.0, 1.0), (15, 0.0, 1.04),
        (16, 0.0, 1.12), (16, 2.0, 1.16), (17, 0.0, 1.22), (17, 1.0, 0.98), (17, 2.0, 1.16), (18, 0.0, 1.04), (18, 1.9, 0.82), (19, 0.0, 0.88), (20, 0.0, 0.9), (20, 3.6, 0.72),
        (21, 0.0, 0.82), (22, 0.0, 0.8), (22, 3.5, 0.54), (23, 0.0, 0.62), (23, 1.9, 0.62), (23, 2.1, 1.1), (23, 3.9, 0.95), (24, 0.0, 0.56), (25, 0.0, 0.6), (27, 0.0, 0.6)]
# How loud the melody is there: the travel of the hand. The chords stay under it.
FORCE = [(0, 3.0, 0.34), (1, 0.0, 0.42), (4, 0.0, 0.46), (4, 3.0, 0.42), (7, 0.0, 0.42), (8, 3.0, 0.5), (9, 1.5, 0.62), (10, 0.0, 0.48), (11, 3.0, 0.46), (12, 0.0, 0.5), (12, 2.0, 0.44),
         (12, 3.0, 0.52), (12, 3.7, 0.36), (13, 0.0, 0.4), (14, 0.0, 0.46), (15, 0.0, 0.52), (16, 0.0, 0.62), (16, 2.0, 0.84), (17, 0.0, 0.84), (17, 1.0, 1.0), (17, 2.0, 0.86),
         (17, 3.0, 0.88), (18, 0.0, 0.7), (18, 2.0, 0.48), (19, 0.0, 0.4), (20, 0.0, 0.34), (21, 0.0, 0.3), (22, 3.0, 0.26), (23, 0.0, 0.26), (24, 0.0, 0.24), (25, 0.0, 0.2), (27, 0.0, 0.2)]
UNDER = 0.36  # of the melody's force, for a voice of the chords


def score(bar, beat=0.0):
    """Quarters of the score, the upbeat being the last beat of bar 0."""
    return BAR * bar + beat - (BAR - 1.0)


def along(places, at):
    """What a list of (bar, beat, value) says there."""
    times = [score(bar, beat) for bar, beat, _ in places]
    i = min(max(bisect_right(times, at) - 1, 0), len(places) - 2)
    share = min(max((at - times[i]) / (times[i + 1] - times[i]), 0.0), 1.0)
    return places[i][2] + share * (places[i + 1][2] - places[i][2])


GRAIN = 0.01  # quarters
PLAYED = [0.4]  # what the clock says at each grain of the score, after a breath
while len(PLAYED) * GRAIN < score(27) + GRAIN:
    PLAYED.append(PLAYED[-1] + GRAIN / along(PACE, (len(PLAYED) - 0.5) * GRAIN))


def clock(at):
    i = min(int(at / GRAIN), len(PLAYED) - 2)
    return PLAYED[i] + (at / GRAIN - i) * (PLAYED[i + 1] - PLAYED[i])


melody, voices = Track(), [Track() for _ in range(3)]
APART_GAP = 0.012  # the hammer of a string comes back before it strikes again


def strike(track, start, length, name, force, early=0.0):
    begun, end = clock(start) - early + random.uniform(-0.004, 0.004), clock(start + length) - early
    track.note(max(0.0, begun), end - begun - APART_GAP, key(name), force * random.uniform(0.97, 1.03))


def right_hand():
    for bar, notes in RIGHT:
        at = score(bar, 1.0 if bar == 9 else 3.0 if bar == 0 else 0.0)
        for length, name in notes:
            if name is None:
                continue
            force = along(FORCE, at)
            if length < 0.2:  # an ornament is light
                force *= 0.82
            elif length == 1 and bar in (1, 2, 3, 13, 14, 15):  # the sigh leans on its upper note
                force *= 1.08
            strike(melody, at, length, name, force, LEAD)
            at += length


def left_hand():
    before = [None] * 3
    for bar, chords in LEFT.items():
        at = score(bar)
        for count, names in chords:
            for i in range(count):
                beat = at + i * EIGHTH - score(bar)
                for voice, name in enumerate(names.split()):
                    if name == "-":
                        continue
                    moved = i == 0 and before[voice] not in (None, name)  # the voice that comes down is heard doing it
                    weight = (1.12 if moved else 1.0) * (1.06 if beat % 2.0 == 0.0 else 0.95 if beat % 1.0 else 1.0) * (1.05, 0.92, 1.0)[voice]
                    strike(voices[voice], at + i * EIGHTH, EIGHTH, name, UNDER * weight * along(FORCE, at + i * EIGHTH), -0.004 * voice)
                    before[voice] = name
            at += count * EIGHTH
    for bar, beat, length, voice, name in APART:
        deep = 1.25 if key(name) < 36 else 1.0
        strike(voices[voice], score(bar, beat), length, name, UNDER * deep * along(FORCE, score(bar, beat)), -0.004 * voice)


if __name__ == "__main__":
    right_hand()
    left_hand()
    length = float(int(clock(score(26, 1.0))) + 2)
    # The soft pedal from bar 19: the hammers strike with a part of their felt that is softer.
    for track in (melody, *voices):
        track.curve("hardness", [(0.0, 0.84), (clock(score(15)), 0.84), (clock(score(17, 0.5)), 0.92), (clock(score(18, 2.0)), 0.8), (clock(score(19)), 0.68), (clock(score(23)), 0.6), (length, 0.6)])
    PIANO = {"release": 0.3}  # the dampers fall when a key is let go; the pedal is in the lengths
    write(6, "Prelude in E minor", "Four pianos, one voice each", "The piano roll of Alpha: the time is that of a hand, its notes come before or after the bars.",
          "Frédéric Chopin, prelude opus 28 no. 4, 1839, in the public domain.", BPM, length,
          [("Piano", 0, {**PIANO, "pan": 0.08, "gain": 3.5}, melody)] + [("Piano", 0, {**PIANO, "pan": side, "gain": 3.5}, voice) for side, voice in zip((-0.12, -0.06, 0.0), voices)],
          {**HALL, "coup_room": 10.0})
