# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
"""A didgeridoo alone with a pair of sticks: one breath in D that is given an accent, a vowel, a toot, a howl.

An original piece. The songs of the clans of Arnhem Land belong to them and are not to be rewritten: none is quoted here.
Usage: python tools/demos/drone_and_sticks.py
"""
from song_file import HALL, Track, write

D, LOW, HIGH = 38, 0.90, 1.0
didj, sticks = Track(drone=True), Track()
BAR, STEP = 4.0, 0.25
# Sixteen steps a bar: how hard the belly pushes, and which vowel the tongue shapes (o: back and low, e, i: high and in front).
GROOVES = {
    "open": ("9..7..8.9..7.68.", "o..e..i.o..e.io."),
    "walk": ("9.6.8.7.9.68..7.", "o.e.i.o.e.io..e."),
    "talk": ("96.79.6896.7986.", "oe.io.eioi.eoie."),
}
VOWELS = {"o": (0.58, 0.55, 0.30), "e": (0.62, 0.78, 0.22), "i": (0.48, 0.94, 0.12)}  # tongue, its height, jaw


def groove(bar, name, push=0.0):
    accents, vowels = GROOVES[name]
    at = bar * BAR
    force = lambda digit: LOW + (HIGH - LOW) * (int(digit) - 5) / 4 + push
    for i, (accent, vowel) in enumerate(zip(accents, vowels)):
        t = at + i * STEP
        if accent != ".":
            didj.curve("breath", [(t, LOW - 0.03), (t + 0.05, force(accent)), (t + 0.22, LOW + 0.02)])
        if vowel != ".":
            for knob, place in zip(("mouth_tongue", "mouth_height", "mouth_jaw"), VOWELS[vowel]):
                didj.curve(knob, [(t + 0.02, place), (t + 0.18, place)])


def toot(bar, beat, length=0.5):
    didj.switch("lip_toot", bar * BAR + beat, length)


def call(bar, beat, length, high=0.9):
    t = bar * BAR + beat
    didj.curve("lip_call", [(t, 0.0), (t + 0.25 * length, high), (t + 0.6 * length, 0.8 * high), (t + length, 0.0)])


FORM = ["open"] * 4 + ["walk"] * 4 + ["talk"] * 4 + ["walk"] * 2 + ["open"] * 2 + ["talk"] * 6 + ["walk", "open"]
didj.note(0.0, len(FORM) * BAR + 6.0, D, 0.85)
for bar, name in enumerate(FORM):
    groove(bar, name, 0.012 if 16 <= bar < 22 else 0.0)
for bar, beat in ((3, 3.5), (7, 3.5), (11, 1.5), (11, 3.5), (15, 3.0), (19, 3.5), (21, 1.5), (21, 2.5), (21, 3.5)):
    toot(bar, beat)
for bar, beat, length, high in ((5, 2.0, 1.5, 0.6), (9, 1.0, 2.0, 0.8), (13, 0.0, 3.0, 0.95), (17, 2.0, 2.0, 0.9), (20, 0.0, 3.5, 1.0)):
    call(bar, beat, length, high)
for bar in (6, 10, 14, 18):  # a P before the bar turns
    didj.switch("lip_shut", bar * BAR + 3.75, 0.1)
# The lips slacken and tighten a little: the line of the drone.
didj.tune([(0.0, 0.0), (12.0, 0.0), (12.6, -0.6), (13.4, 0.0), (32.0, 0.0), (33.0, 0.5), (34.0, 0.0), (52.0, 0.0), (53.5, 1.0), (55.0, 0.8), (56.0, 0.0),
           (80.0, 0.0), (82.0, 1.2), (83.6, 0.0), (92.0, 0.0), (96.0, -0.5), (102.0, -1.0)])
end = len(FORM) * BAR
didj.curve("breath", [(end, 0.97), (end + 3.0, 0.94), (end + 5.8, 0.86)])
length = end + 8.0

for bar in range(2, len(FORM)):
    pattern = [(0.0, 0.8), (1.0, 0.55), (1.5, 0.45), (2.0, 0.7), (3.0, 0.6)] if FORM[bar] != "talk" else [(0.0, 0.85), (0.75, 0.5), (1.5, 0.7), (2.0, 0.6), (2.75, 0.5), (3.5, 0.7)]
    for beat, force in pattern:
        sticks.note(bar * BAR + beat, 0.2, 86, force)
sticks.note(end, 0.2, 86, 0.9)

STILL = {f"{slot}lfo_depth": 0.0 for slot in ("", "2_", "3_", "4_", "5_")}  # his gestures are written here
# Two sticks of hard wood, held in the hand: struck bars of 20 cm that ring for a few hundredths of a second.
STICKS = {"geom": 2, "exciter": 0, "material": 5, "keytrack": 1, "size": 0.2, "loss": 0.02, "pos": 0.5, "pickup": 0.4, "hardness": 0.85, "force": 20.0,
          "distance": 1.4, "pan": 0.3, "gain": 7.0}
write(4, "Drone and sticks", "A didgeridoo and a pair of sticks", "The drone roll of Alpha: one line for a whole breath. Under it, what the breath, the tongue and the jaw do on each step.",
      "An original piece: the songs of the clans belong to them, none is quoted.", 104, length,
      [("Didgeridoo", 0, {**STILL, "gain": -7.0}, didj), ("", 0, STICKS, sticks), None, None], {**HALL, "coup_room": 8.0})
