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


def gut():
    """A coil of twisted gut, tied in its middle."""
    icon = Icon()
    for r in (92, 70, 48):
        icon.polyline([(128 + r * math.cos(2 * math.pi * i / 40), 128 + 0.62 * r * math.sin(2 * math.pi * i / 40)) for i in range(40)], closed=True)
    icon.line(128, 60, 128, 196, 18)
    return icon


def silk():
    """A cocoon and the thread drawn from it."""
    icon = Icon()
    oval = lambda k: [(112 + k * 66 * math.cos(2 * math.pi * i / 40), 112 + k * 46 * math.sin(2 * math.pi * i / 40)) for i in range(40)]
    icon.polyline(oval(1.0), closed=True)
    for turn in (-0.45, 0.0, 0.45):
        half = 46 * math.sqrt(1 - turn * turn)
        icon.polyline([(112 + 66 * turn - 10 * math.sin(math.pi * i / 12), 112 - half + 2 * half * i / 12) for i in range(13)], 9)
    icon.polyline([(170 + 58 * i / 20, 134 + 66 * i / 20 + 14 * math.sin(2 * math.pi * i / 20)) for i in range(21)])
    return icon


def snakeskin():
    """Scales, one row between two others."""
    icon = Icon()
    for row in range(3):
        for column in range(3 if row % 2 == 0 else 2):
            x, y = 60 + 68 * column + (34 if row % 2 else 0), 72 + 56 * row
            icon.polyline([(x, y - 50), (x + 30, y), (x, y + 50), (x - 30, y)], closed=True)
    return icon


ICONS = {"mat-goatskin": goatskin, "mat-coconut": coconut, "mat-gut": gut, "mat-silk": silk, "mat-snakeskin": snakeskin}


if __name__ == "__main__":
    for name, draw in ICONS.items():
        with open(os.path.join(OUT_DIR, name + ".svg"), "w", encoding="utf-8") as f:
            f.write(draw().svg())
    print(f"{len(ICONS)} icons written")
