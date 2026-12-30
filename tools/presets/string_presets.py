# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
"""Factory presets of the plucked strings of the world: the string sets of src/core/strings/StringSetConstants.hpp, and the bodies of
src/core/bodies/BodyConstants.hpp.

Usage: python tools/presets/string_presets.py
"""
import os
import re

from preset_file import HALL, ROOT, write

STRING, PLUCK, STEEL = 1, 1, 0
SITAR, TANPURA, GUZHENG, SAROD = 4, 5, 6, 7  # StringSet
MEMBRANE, STRIKE, GOATSKIN = 3, 0, 9
ONE_WIRE, PER_STRING, SLIDING = 2, 3, 4      # Voicing
PLATE_AND_AIR = 2                            # StringBridge
FINGER_PAD, MIZRAB, NYLON_PICK, JAVA = 1, 3, 4, 8  # pluck::Tool; nylon stands for the hard plastic nails of the right hand
BODIES = ["No body", "Sitar body", "Tanpura body", "Sarod body", "Guitar body", "Guzheng body"]  # BodyKind
WOODS = ["Tun", "Teak", "Spruce", "RedCedar", "Paulownia", "Goatskin", "Snakeskin"]               # TableWoods
MUTED = -48.0  # dB, the pickup of the sympathetic strings: only the table is heard


def body(name):
    """The sizes a body usually has, read from its row in SHAPES, in the units of the knobs."""
    with open(os.path.join(ROOT, "src", "core", "bodies", "BodyConstants.hpp"), encoding="utf-8") as f:
        code = f.read()
    *_, bridge, wood, width, thickness, arch, tension, depth, hole = [v.strip() for v in re.search(r'\{"%s", ([^}]*)\}' % name, code).group(1).split(",")]
    number = lambda value: float(value if value[0].isdigit() else re.search(r"\b%s = ([\d.]+)" % value, code).group(1))
    plate = re.search(r'\{"%s bridge", ([^{]*), \{' % bridge.removeprefix("Bridge"), code).group(1).split(",")[-1]
    return {"body_kind": BODIES.index(name), "body_wood": WOODS.index(wood.split("::")[1]), "body_width": 100 * float(width),
            "body_thickness": 1000 * number(thickness), "body_arch": 1000 * float(arch), "body_tension": tension, "body_depth": 100 * float(depth),
            "body_hole": 100 * float(hole), "body_bridge": 1000 * float(plate)}


# The strings as they were measured: the three knobs that size them stay in the middle, and so do Loss and Brightness, where
# each wire loses what its metal and the air take (docs/STRING-BODIES.md).
WIRE = {"geom": STRING, "exciter": PLUCK, "keytrack": 1, "material": STEEL, "loss": 0.0005, "tilt": 0.0, "release": 0.0, "detune": 0.0,
        "key_spread": 0.0, "out_mix": 1.0}

PRESETS = {
    # Heard as its table sends it, no pickup anywhere: the sympathetic strings and the rhythm strings stand on the same bridge.
    # The tanpura has its own microphone and plays by itself, on a flatter bridge (estimate); only the air of the room ties it
    # to the sitar.
    "Sitar": ([{**WIRE, **body("Sitar body"), "string_set": SITAR, "voicing": ONE_WIRE, "pluck_tool": MIZRAB, "pos": 0.17, "force": 6.0, "hardness": 1.0,
                "distance": 0.5, "tarab_enabled": 1, "tarab_level": MUTED, "tarab_raga": 1, "tarab_tonic": 60, "tarab_play": 1, "tarab_sweep": 1,
                "tarab_auto": 0, "tarab_gap_ms": 40, "chikari_enabled": 1, "chikari_pa": 1, "sequencer": 0},
               {"geom": 0},
               {**WIRE, **body("Tanpura body"), "string_set": TANPURA, "pluck_tool": FINGER_PAD, "pos": 0.30, "force": 5.0, "jawari_curve": 0.5,
                "distance": 0.25, "pan": -0.3, "tanpura_auto": 1, "keyboard": 0, "sequencer": 0}],
              {**HALL, "coup_level": -10.0}),
    # Plucked at a seventh of the string (Zhang et al., arXiv:1910.05447). Losses are set by ear.
    "Guzheng": ([{"geom": STRING, "exciter": PLUCK, "string_set": GUZHENG, "voicing": PER_STRING, "string_bridge": PLATE_AND_AIR,
                  "keytrack": 1, "material": STEEL, "pluck_tool": NYLON_PICK, "pos": 0.143, "pickup": 0.22, "loss": 0.0003, "tilt": 0.15, "pluck_span": 0,
                  "force": 6.0, "hardness": 1.0, "release": 0.0, "detune": 0.0, "key_spread": 0.25, "distance": 0.7, "out_mix": 1.0}],
                {**HALL, "coup_level": 3.0}),
    # The strings of the melody slide under the nail when keys overlap. The second module is the skin their bridge
    # stands on: a goatskin of 28 cm (estimate) which only the strings drive. Losses are set by ear.
    "Sarod": ([{"geom": STRING, "exciter": PLUCK, "string_set": SAROD, "voicing": SLIDING, "keytrack": 1, "material": STEEL,
                "pluck_tool": JAVA, "pluck_span": 0, "pos": 0.12, "pickup": 0.1, "loss": 0.0006, "tilt": 0.2, "force": 7.0, "hardness": 1.0,
                "release": 0.0, "detune": 0.0, "key_spread": 0.0, "distance": 0.6, "out_mix": 0.8, "tarab_enabled": 1, "tarab_tonic": 60,
                "tarab_level": 0.0, "chikari_enabled": 1},
               {"geom": MEMBRANE, "exciter": STRIKE, "keyboard": 0, "sequencer": 0, "keytrack": 0, "material": GOATSKIN, "shape": 0.5, "size": 0.28,
                "thickness": 0.0005, "tension": 3000.0, "loss": 0.05, "tilt": 0.0, "pos": 0.25, "pickup": 0.25, "distance": 0.6, "out_mix": 0.8}],
              {**HALL, "coup_1_2": 0.6, "coup_level": 3.0}),
}


if __name__ == "__main__":
    for name, (modules, room) in PRESETS.items():
        write(name, modules, room)
    print(f"{len(PRESETS)} presets written")
