# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
"""Factory presets of the plucked strings of the world (string sets of src/core/StringSetConstants.hpp).

Usage: python tools/presets/string_presets.py
"""
from preset_file import write

STRING, PLUCK, STEEL = 1, 1, 0
GUZHENG = 6                  # StringSet
PER_STRING = 3               # Voicing
PLATE_AND_AIR = 2            # StringBridge
NYLON_PICK = 4               # the hard plastic nails of the right hand
ROOM = {"coup_room": 7.0, "coup_walls": 6, "coup_floor": 4, "coup_ceiling": 4, "coup_furnish": 0.4}

PRESETS = {
    # Plucked at a seventh of the string (Zhang et al., arXiv:1910.05447). Losses are set by ear.
    "Guzheng": ([{"geom": STRING, "exciter": PLUCK, "string_set": GUZHENG, "voicing": PER_STRING, "string_bridge": PLATE_AND_AIR,
                  "keytrack": 1, "material": STEEL, "pluck_tool": NYLON_PICK, "pos": 0.143, "pickup": 0.22, "loss": 0.0003, "tilt": 0.15, "pluck_span": 0,
                  "force": 6.0, "hardness": 1.0, "release": 0.0, "detune": 0.0, "key_spread": 0.25, "distance": 0.7, "out_mix": 1.0}],
                {**ROOM, "coup_level": 3.0}),
}


if __name__ == "__main__":
    for name, (modules, room) in PRESETS.items():
        write(name, modules, room)
    print(f"{len(PRESETS)} presets written")
