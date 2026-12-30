# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
"""The player of the factory didgeridoo: a mouth whose organs move, on the tube the preset already holds.

Usage: python tools/presets/didgeridoo_preset.py
"""
from preset_file import read, write

NAME = "Didgeridoo"
# LFO targets, as numbered in src/models/gestures/LfoTarget.hpp.
CALL_PITCH, JAW, TONGUE, TONGUE_HEIGHT, FIRST_LFO_RATE = 15, 21, 22, 23, 27

PLAYER = {
    "out_mix": 0.9,
    # A trunk hollowed by termites wears the sound out more than a smooth pipe, by the same law of its walls (root of the
    # frequency): its first resonance rings some fifteen times (estimate).
    "loss": 0.03, "tilt": -0.5,
    # A tongue held high, neither at the back nor at the front, so that it opens and shuts the highs as it travels.
    "mouth_jaw": 0.2, "mouth_tongue": 0.6, "mouth_height": 0.8, "mouth_lips": 0.8, "mouth_larynx": 0.58, "mouth_velum": 0.0,
    "lfo_target": TONGUE_HEIGHT, "lfo_depth": 0.4,
    "2_lfo_target": TONGUE, "2_lfo_depth": 0.6,
    "3_lfo_target": FIRST_LFO_RATE,
    # Raise the Call knob: a voice that howls around 440 Hz, slowly up and down.
    "lip_interval": 33.0, "4_lfo_target": CALL_PITCH, "4_lfo_depth": 0.4,
    "5_lfo_target": JAW, "5_lfo_depth": 0.3,
    # The modulation wheel takes the tongue forward, the pitch wheel tightens the lips.
    "lip_wheel": 1, "lip_bend": 1,
}
# Knobs the organs replace. lip_mouth stays: without it the LFO targets would be read as those of 0.6.2 (PresetState).
GONE = ("lip_vowel", "lip_amount", "lip_didj", "lip_phonation")

modules, room = read(NAME)
modules[0].update(PLAYER)
for knob in GONE:
    modules[0].pop(knob, None)
write(NAME, modules, room)
