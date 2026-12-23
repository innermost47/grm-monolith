# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
"""Icons of the body materials drawn after the first set, written to assets/icons/mat-*.svg.

Usage: python tools/icons/material_icons.py
"""
import math
import os

from svg_shapes import Icon

OUT_DIR = os.path.join(os.path.dirname(__file__), "..", "..", "assets", "icons")


def goatskin():
    """A skin laced on its hoop."""
    icon = Icon()
    ring = lambda r, n, turn=0.0: [(128 + r * math.cos(2 * math.pi * (i + turn) / n), 128 + r * math.sin(2 * math.pi * (i + turn) / n)) for i in range(n)]
    icon.polyline(ring(66, 36), closed=True)
    outer, inner = ring(104, 10), ring(66, 10, 0.5)
    for i in range(10):
        icon.line(*outer[i], *inner[i], 9)
        icon.line(*outer[(i + 1) % 10], *inner[i], 9)
    return icon


def coconut():
    """Half a shell, its thick wall and its fibres."""
    icon = Icon()
    arc = lambda r, n: [(128 + r * math.cos(math.pi * i / n), 100 + r * math.sin(math.pi * i / n)) for i in range(n + 1)]
    icon.polyline(arc(100, 30), closed=True)
    icon.polyline(arc(72, 24))
    for turn in (0.2, 0.35, 0.5, 0.65, 0.8):
        c, s = math.cos(math.pi * turn), math.sin(math.pi * turn)
        icon.line(128 + 100 * c, 100 + 100 * s, 128 + 122 * c, 100 + 122 * s, 9)
    return icon


ICONS = {"mat-goatskin": goatskin, "mat-coconut": coconut}


if __name__ == "__main__":
    for name, draw in ICONS.items():
        with open(os.path.join(OUT_DIR, name + ".svg"), "w", encoding="utf-8") as f:
            f.write(draw().svg())
    print(f"{len(ICONS)} icons written")
