# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
"""Factory presets of the plucked strings of the world (string sets of src/core/StringSetConstants.hpp).

Usage: python tools/presets/string_presets.py
"""
from preset_file import write

STRING, PLUCK, STEEL = 1, 1, 0
GUZHENG, SAROD = 6, 7        # StringSet
MEMBRANE, STRIKE, GOATSKIN = 3, 0, 9
PER_STRING, SLIDING = 3, 4   # Voicing
PLATE_AND_AIR = 2            # StringBridge
NYLON_PICK = 4               # the hard plastic nails of the right hand
ROOM = {"coup_room": 7.0, "coup_walls": 6, "coup_floor": 4, "coup_ceiling": 4, "coup_furnish": 0.4}

PRESETS = {
    # Plucked at a seventh of the string (Zhang et al., arXiv:1910.05447). Losses are set by ear.
    "Guzheng": ([{"geom": STRING, "exciter": PLUCK, "string_set": GUZHENG, "voicing": PER_STRING, "string_bridge": PLATE_AND_AIR,
                  "keytrack": 1, "material": STEEL, "pluck_tool": NYLON_PICK, "pos": 0.143, "pickup": 0.22, "loss": 0.0003, "tilt": 0.15, "pluck_span": 0,
                  "force": 6.0, "hardness": 1.0, "release": 0.0, "detune": 0.0, "key_spread": 0.25, "distance": 0.7, "out_mix": 1.0}],
                {**ROOM, "coup_level": 3.0}),
    # The strings of the melody slide under the nail when keys overlap. The second module is the skin their bridge
    # stands on: a goatskin of 28 cm (estimate) which only the strings drive. Losses are set by ear.
    "Sarod": ([{"geom": STRING, "exciter": PLUCK, "string_set": SAROD, "voicing": SLIDING, "keytrack": 1, "material": STEEL,
                "pluck_tool": NYLON_PICK, "pluck_span": 0, "pos": 0.12, "pickup": 0.1, "loss": 0.0006, "tilt": 0.2, "force": 7.0, "hardness": 1.0,
                "release": 0.0, "detune": 0.0, "key_spread": 0.0, "distance": 0.6, "out_mix": 0.8, "tarab_enabled": 1, "tarab_tonic": 60,
                "tarab_level": 0.0, "chikari_enabled": 1},
               {"geom": MEMBRANE, "exciter": STRIKE, "keyboard": 0, "sequencer": 0, "keytrack": 0, "material": GOATSKIN, "shape": 0.5, "size": 0.28,
                "thickness": 0.0005, "tension": 3000.0, "loss": 0.05, "tilt": 0.0, "pos": 0.25, "pickup": 0.25, "distance": 0.6, "out_mix": 0.8}],
              {**ROOM, "coup_1_2": 0.6, "coup_level": 3.0}),
}


if __name__ == "__main__":
    for name, (modules, room) in PRESETS.items():
        write(name, modules, room)
    print(f"{len(PRESETS)} presets written")
