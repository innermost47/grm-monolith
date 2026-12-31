# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
"""Writes a factory preset. A parameter it leaves out takes its default when the preset is loaded."""
import os
import re

ROOT = os.path.join(os.path.dirname(__file__), "..", "..")
OUT_DIR = os.path.join(ROOT, "assets", "presets")
MODULES = 4
# A hand or a breath that plays softly is not sure of itself (src/core/player/HesitationConstants.hpp). A bag holds its pressure by itself, an organ too.
HESITATION = 40.0
SURE = {"Highland Bagpipe", "Uilleann Pipes", "Voice Organ"}
# The large reverberant hall the melodic presets play in: the widest room, its hardest surfaces, nothing in it.
HALL = {"coup_room": 50.0, "coup_walls": 0, "coup_floor": 0, "coup_ceiling": 0, "coup_furnish": 0.0}


def roll_of(module):
    """The roll the track of a module opens in: strokes on steps, one breath without end on a line, the fingers and the breath
    of a flute, notes on keys."""
    def says(suffix, default):
        return float(module.get(suffix, default))
    played = says("keyboard", 1) or says("sequencer", 1)
    if not says("geom", 0) or not played or says("tanpura_auto", 0):
        return None
    if not says("keytrack", 1):
        return "steps"
    if says("exciter", 0) == 5 and says("voice_style", 0) == 4:  # it sings words
        return "voice"
    if says("exciter", 0) == 7 or (says("exciter", 0) == 5 and says("voice_throat", 0)):  # lips on a tube, throat singing
        return "drone"
    if says("exciter", 0) == 3 and says("flute", 0) > 0:
        return "flute"
    return "piano"


def write(name, modules, room):
    values = dict(room)
    rolls = [(i + 1, roll_of(module)) for i, module in enumerate(modules[:MODULES])]
    head = "".join(f' m{i}_roll="{roll}"' for i, roll in rolls if roll)
    for i in range(MODULES):
        module = modules[i] if i < len(modules) else {"geom": 0}
        if float(module.get("geom", 1)) and name not in SURE:
            module = {"hesitation": HESITATION, **module}
        for suffix, value in module.items():
            values[f"m{i + 1}_{suffix}"] = value
    lines = [f'  <PARAM id="{key}" value="{float(value)}"/>' for key, value in sorted(values.items())]
    with open(os.path.join(OUT_DIR, name + ".grmpreset"), "w", encoding="utf-8", newline="\n") as f:
        f.write('<?xml version="1.0" encoding="UTF-8"?>\n\n<PARAMS' + head + '>\n' + "\n".join(lines) + "\n</PARAMS>\n")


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
