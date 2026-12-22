# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
"""Icons of the phrase editor's tools, written to assets/icons/phrase-*.svg.

Usage: python tools/icons/phrase_tools.py
"""
import math
import os

from svg_shapes import Icon

OUT_DIR = os.path.join(os.path.dirname(__file__), "..", "..", "assets", "icons")


def curve():
    """A gesture curve with its points."""
    points = [(28 + 200 * i / 40, 128 - 70 * math.sin(2 * math.pi * i / 40)) for i in range(41)]
    icon = Icon().polyline(points)
    for i in (0, 10, 30, 40):
        icon.circle(*points[i], 19)
    return icon


def pencil():
    """A pencil, its point down on the left."""
    icon = Icon()
    a, b = (64, 192), (192, 64)
    n = 24 / math.sqrt(2)
    icon.polyline([(a[0] - n, a[1] - n), (b[0] - n, b[1] - n), (b[0] + n, b[1] + n), (a[0] + n, a[1] + n)], 16, closed=True)
    return icon.polygon([(a[0] - n, a[1] - n), (a[0] + n, a[1] + n), (30, 226)])


def record():
    """A solid disc."""
    return Icon().circle(128, 128, 78, 48)


ICONS = {"phrase-curve": curve, "phrase-pencil": pencil, "phrase-record": record}


if __name__ == "__main__":
    for name, draw in ICONS.items():
        with open(os.path.join(OUT_DIR, name + ".svg"), "w", encoding="utf-8") as f:
            f.write(draw().svg())
    print(f"{len(ICONS)} icons written")
