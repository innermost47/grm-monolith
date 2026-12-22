# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
"""Writes a factory preset. A parameter it leaves out takes its default when the preset is loaded."""
import os

ROOT = os.path.join(os.path.dirname(__file__), "..", "..")
OUT_DIR = os.path.join(ROOT, "assets", "presets")
MODULES = 4
# The large reverberant hall the melodic presets play in: the widest room, its hardest surfaces, nothing in it.
HALL = {"coup_room": 50.0, "coup_walls": 0, "coup_floor": 0, "coup_ceiling": 0, "coup_furnish": 0.0}


def write(name, modules, room):
    values = dict(room)
    for i in range(MODULES):
        for suffix, value in (modules[i] if i < len(modules) else {"geom": 0}).items():
            values[f"m{i + 1}_{suffix}"] = value
    lines = [f'  <PARAM id="{key}" value="{float(value)}"/>' for key, value in sorted(values.items())]
    with open(os.path.join(OUT_DIR, name + ".grmpreset"), "w", encoding="utf-8", newline="\n") as f:
        f.write('<?xml version="1.0" encoding="UTF-8"?>\n\n<PARAMS>\n' + "\n".join(lines) + "\n</PARAMS>\n")
