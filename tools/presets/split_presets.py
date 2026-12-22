# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
"""Factory presets that share the keyboard between two instruments, built from the presets of each.

Usage: python tools/presets/split_presets.py
"""
import os
import re

from percussion_presets import head
from preset_file import OUT_DIR, write

SPLIT = 48  # C3, the lowest open string of the sitar
SITAR_LEVEL, LIFT = 0.35, 9.0  # by ear and meter


def read(name):
    """The modules of a preset, and what does not belong to one."""
    with open(os.path.join(OUT_DIR, name + ".grmpreset"), encoding="utf-8") as f:
        values = re.findall(r'id="([^"]*)" value="([^"]*)"', f.read())
    modules, shared = [{}, {}, {}, {}], {}
    for key, value in values:
        module = re.match(r"m(\d)_(.*)", key)
        if module:
            modules[int(module[1]) - 1][module[2]] = value
        else:
            shared[key] = value
    return modules, shared


if __name__ == "__main__":
    modules, shared = read("Sitar")
    hands = {"key_low": 0, "key_high": SPLIT - 1, "sequencer": 1}
    modules[0]["key_low"] = SPLIT
    for module in modules[:2]:  # the sitar steps back to the level of the drums
        module["out_mix"] = float(module["out_mix"]) * SITAR_LEVEL
    shared["coup_level"] = float(shared["coup_level"]) + LIFT
    modules[2] = {**head("Tabla"), **hands, "pan": 0.25, "force": 4.5}
    modules[3] = {**head("Bayan"), **hands, "pan": -0.25, "force": 1.5}
    for bridge in ("coup_1_3", "coup_1_4", "coup_2_3", "coup_2_4", "coup_3_4"):
        shared[bridge] = 0
    write("Sitar and Tabla", modules, shared)
    print("1 preset written")
