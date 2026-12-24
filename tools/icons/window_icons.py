# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
"""Icons of the window itself: the panels that open under a view, and a card that folds. Written to assets/icons.

Usage: python tools/icons/window_icons.py
"""
import os

from svg_shapes import Icon

OUT_DIR = os.path.join(os.path.dirname(__file__), "..", "..", "assets", "icons")


def sequencer():
    """Three tracks, and where their notes stand."""
    icon = Icon()
    for y, x0, x1 in ((62, 50, 140), (128, 104, 206), (194, 50, 122)):
        icon.line(x0, y, x1, y, 44)
    return icon.line(196, 62, 206, 62, 44).line(184, 194, 206, 194, 44)


def mixer():
    """Three faders, at three levels."""
    icon = Icon()
    for x, y in ((58, 158), (128, 90), (198, 140)):
        icon.line(x, 34, x, 222, 18)
        icon.line(x - 18, y, x + 18, y, 40)
    return icon


def fold():
    """Two arrows that close on a line."""
    icon = Icon().line(128, 40, 128, 216, 16)
    for way in (-1, 1):
        tip = 128 + way * 34
        icon.line(128 + way * 104, 128, tip, 128, 16)
        icon.polyline([(tip + way * 34, 94), (tip, 128), (tip + way * 34, 162)], 16)
    return icon


def tracks(way):
    """Two arrows, over and under: towards each other they fold the tracks, away from each other they open them."""
    icon = Icon()
    for side in (-1, 1):
        tip = 128 + side * (30 if way < 0 else 92)
        foot = tip - side * way * 50
        icon.polyline([(70, foot), (128, tip), (186, foot)], 20)
    return icon


def overdub():
    """A layer of notes over another, and a plus."""
    icon = Icon()
    for y, x0, x1 in ((206, 40, 216), (150, 40, 216)):
        icon.line(x0, y, x1, y, 26)
    return icon.line(128, 30, 128, 106, 24).line(90, 68, 166, 68, 24)


def rewrite():
    """A bar that starts again: an arrow goes back to its line."""
    icon = Icon().line(44, 40, 44, 216, 24).line(92, 128, 214, 128, 24)
    return icon.polyline([(138, 78), (88, 128), (138, 178)], 24)


ICONS = {"dock-sequencer": sequencer, "dock-mixer": mixer, "fold-card": fold, "fold-tracks": lambda: tracks(-1), "unfold-tracks": lambda: tracks(1),
         "record-overdub": overdub, "record-rewrite": rewrite}


if __name__ == "__main__":
    for name, draw in ICONS.items():
        with open(os.path.join(OUT_DIR, name + ".svg"), "w", encoding="utf-8") as f:
            f.write(draw().svg())
    print(f"{len(ICONS)} icons written")
