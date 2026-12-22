# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
"""Factory presets of the hand drums, built from the heads of src/core/DrumConstants.hpp.

Usage: python tools/presets/drum_presets.py
A parameter a preset leaves out takes its default when the preset is loaded.
"""
import os
import re

ROOT = os.path.join(os.path.dirname(__file__), "..", "..")
OUT_DIR = os.path.join(ROOT, "assets", "presets")
MODULES = 4
MEMBRANE, PLATE = 3, 5
STRIKE, SHAKE = 0, 6
MATERIALS = {"MATERIAL_STEEL": 0, "MATERIAL_BRASS": 1, "MATERIAL_MYLAR": 8, "MATERIAL_GOATSKIN": 9}
DRUMS = {"Tabla": 2, "Bayan": 3, "Djembe": 4, "Darbouka": 5, "Daf": 6}  # DrumId
ROOM = {"coup_room": 6.0, "coup_walls": 6, "coup_floor": 4, "coup_ceiling": 4, "coup_furnish": 0.5}


def head(name):
    """The knobs of a drum, read from its row in HEADS."""
    with open(os.path.join(ROOT, "src", "core", "DrumConstants.hpp"), encoding="utf-8") as f:
        row = re.search(r'\{"%s", ([^}]*)\}' % name, f.read()).group(1)
    *_, size, thickness, tension, loss, tilt, force, material = [v.strip() for v in row.split(",")]
    return {"geom": MEMBRANE, "exciter": STRIKE, "drum": DRUMS[name], "keytrack": 0, "size": size, "thickness": thickness,
            "tension": tension, "loss": loss, "tilt": tilt, "force": force, "material": MATERIALS[material],
            "pos": 0.5, "pickup": 0.35, "hardness": 0.5, "release": 0, "key_spread": 0, "distance": 0.8, "out_mix": 1.0}


# The iron rings inside the frame, shaken by every stroke.
DAF_RINGS = {"geom": PLATE, "exciter": SHAKE, "material": 0, "keytrack": 0, "size": 0.025, "thickness": 0.0015, "loss": 0.004,
             "force": 2.0, "hardness": 0.35, "release": 0, "key_spread": 0, "distance": 0.8, "out_mix": 0.12, "pos": 0.4, "pickup": 0.8}

PRESETS = {
    "Tabla": [{**head("Tabla"), "pan": 0.18}, {**head("Bayan"), "pan": -0.18}],
    "Djembe": [head("Djembe")],
    "Darbouka": [head("Darbouka")],
    "Daf": [head("Daf"), DAF_RINGS],
}

LEVELS = {"Tabla": 6.0, "Djembe": 0.0, "Darbouka": 4.0, "Daf": 6.0}  # dB, so that they sound as loud as each other


def write(name, modules, room):
    values = dict(room)
    for i in range(MODULES):
        for suffix, value in (modules[i] if i < len(modules) else {"geom": 0}).items():
            values[f"m{i + 1}_{suffix}"] = value
    lines = [f'  <PARAM id="{key}" value="{float(value)}"/>' for key, value in sorted(values.items())]
    with open(os.path.join(OUT_DIR, name + ".grmpreset"), "w", encoding="utf-8", newline="\n") as f:
        f.write('<?xml version="1.0" encoding="UTF-8"?>\n\n<PARAMS>\n' + "\n".join(lines) + "\n</PARAMS>\n")


if __name__ == "__main__":
    for preset, bodies in PRESETS.items():
        write(preset, bodies, {**ROOM, "coup_level": LEVELS[preset]})
    print(f"{len(PRESETS)} presets written")
