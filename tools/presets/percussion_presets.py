# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
"""Factory presets of the percussion: hand drums from src/core/DrumConstants.hpp, bells from JingleConstants.hpp.

Usage: python tools/presets/percussion_presets.py
A parameter a preset leaves out takes its default when the preset is loaded.
"""
import os
import re

ROOT = os.path.join(os.path.dirname(__file__), "..", "..")
OUT_DIR = os.path.join(ROOT, "assets", "presets")
MODULES = 4
MEMBRANE, BELL = 3, 4
STRIKE, SHAKE = 0, 6
MATERIALS = {"MATERIAL_STEEL": 0, "MATERIAL_BRASS": 1, "MATERIAL_BELL_BRONZE": 2, "MATERIAL_MYLAR": 8, "MATERIAL_GOATSKIN": 9}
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


JINGLES = {"Sleigh bells": 1, "Ghungroo": 2, "Tambourine jingles": 3, "Frame drum rings": 4}  # JingleId


def jingles(name, **changes):
    """The knobs of a set of bells, read from its row in SETS."""
    with open(os.path.join(ROOT, "src", "core", "JingleConstants.hpp"), encoding="utf-8") as f:
        row = re.search(r'\{"%s", (.*)\},' % name, f.read()).group(1)
    material, size, thickness, loss, force, grains = [v.strip() for v in row.split(",")][-6:]
    return {"geom": BELL, "exciter": SHAKE, "jingles": JINGLES[name], "keytrack": 0, "material": MATERIALS[material], "size": size,
            "thickness": thickness, "loss": loss, "tilt": 0, "force": force, "hardness": grains, "release": 0, "key_spread": 0,
            "distance": 0.8, "out_mix": 1.0, **changes}


def cymbal(**changes):
    """One of a pair of manjira: 6 cm of bell bronze, 3 mm at the boss (usual sizes, estimates)."""
    return {"geom": BELL, "exciter": STRIKE, "material": MATERIALS["MATERIAL_BELL_BRONZE"], "keytrack": 0, "size": 0.06, "thickness": 0.003,
            "loss": 0.00025, "tilt": -0.3, "detune": 6, "shape": 0.0, "force": 12.0, "hardness": 1.0, "pos": 0.99, "pickup": 0.99, "release": 0.9,
            "key_spread": 0, "distance": 0.8, "out_mix": 0.7, **changes}


PRESETS = {
    "Tabla": [{**head("Tabla"), "pan": 0.18}, {**head("Bayan"), "pan": -0.18}],
    "Djembe": [head("Djembe")],
    "Darbouka": [head("Darbouka")],
    "Daf": [head("Daf"), jingles("Frame drum rings", out_mix=0.35)],
    "Sleigh Bells": [jingles("Sleigh bells")],
    "Ghungroo": [jingles("Ghungroo", pan=-0.25), jingles("Ghungroo", pan=0.25, pitch=1.2)],
    "Tambourine": [jingles("Tambourine jingles", force=20.0), {**head("Daf"), "size": 0.25, "tension": 2500, "force": 6.0, "drum": 1, "shape": 0.5, "out_mix": 0.2}],
    "Manjira": [cymbal(), cymbal(pitch=0.03, pan=0.1)],
}

LEVELS = {"Tabla": 6.0, "Djembe": 0.0, "Darbouka": 4.0, "Daf": 6.0, "Sleigh Bells": 6.0, "Ghungroo": 6.0, "Tambourine": 12.0, "Manjira": 0.0}  # dB, so that they sound as loud as each other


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
