# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
"""Icons of the tools a hand works with: those of the phrase editor, and the hand that plays a drawing. Written to assets/icons.

Usage: python tools/icons/phrase_tools.py
"""
import math
import os

from svg_shapes import Icon

OUT_DIR = os.path.join(os.path.dirname(__file__), "..", "..", "assets", "icons")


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


def hand():
    """A finger that taps."""
    icon = Icon()
    for x0, y0, x1, y1 in ((120, 14, 120, 34), (62, 40, 76, 54), (178, 40, 164, 54)):
        icon.line(x0, y0, x1, y1, 16)  # what it wakes
    icon.line(120, 78, 120, 170, 36)
    for x, top in ((160, 142), (196, 152)):
        icon.line(x, top, x, 176, 36)
    icon.line(66, 160, 104, 204, 32)  # the thumb
    return icon.polygon([(102, 150), (214, 150), (214, 196), (194, 242), (122, 242), (92, 206)])


def chord():
    """Three notes of a roll, held together."""
    icon = Icon()
    for y, x0, x1 in ((66, 58, 214), (128, 58, 178), (190, 58, 214)):
        icon.line(x0, y, x1, y, 34)
    return icon


def slide():
    """One note of a roll that slides into the next."""
    icon = Icon()
    icon.line(36, 190, 104, 190, 34)
    icon.line(152, 66, 220, 66, 34)
    return icon.line(112, 178, 144, 78, 14)


def quantize():
    """The lines of a grid, and a note that starts on one of them."""
    icon = Icon()
    for x in (48, 128, 208):
        icon.line(x, 30, x, 226, 12)
    return icon.line(145, 128, 226, 128, 46).line(38, 128, 92, 128, 14)


ICONS = {"phrase-quantize": quantize, "roll-chord": chord, "roll-slide": slide, "phrase-pencil": pencil, "phrase-record": record, "play-hand": hand}


if __name__ == "__main__":
    for name, draw in ICONS.items():
        with open(os.path.join(OUT_DIR, name + ".svg"), "w", encoding="utf-8") as f:
            f.write(draw().svg())
    print(f"{len(ICONS)} icons written")
