# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
"""Factory presets that share the keyboard between two instruments, built from the presets of each.

Usage: python tools/presets/split_presets.py
"""
from percussion_presets import head
from preset_file import read, write

SPLIT = 48  # C3, the lowest open string of the sitar
SITAR_LEVEL, LIFT = 0.35, 9.0  # by ear and meter


if __name__ == "__main__":
    (sitar, _, tanpura, _), shared = read("Sitar")
    hands = {"key_low": 0, "key_high": SPLIT - 1, "sequencer": 1}
    sitar["key_low"] = SPLIT
    for module in (sitar, tanpura):  # they step back to the level of the drums
        module["out_mix"] = float(module["out_mix"]) * SITAR_LEVEL
    shared["coup_level"] = float(shared["coup_level"]) + LIFT
    dayan = {**head("Tabla"), **hands, "pan": 0.25, "force": 4.5}
    bayan = {**head("Bayan"), **hands, "pan": -0.25, "force": 1.5}
    for bridge in ("coup_1_2", "coup_1_3", "coup_1_4", "coup_2_3", "coup_2_4", "coup_3_4"):  # four instruments, side by side
        shared[bridge] = 0
    write("Sitar and Tabla", [sitar, tanpura, dayan, bayan], shared)
    print("1 preset written")
