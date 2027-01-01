# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
"""Icons of the window itself: the panels that open under a view, and a card that folds. Written to assets/icons.

Usage: python tools/icons/window_icons.py
"""
import math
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


def dice_join():
    """The die of the sequencer, tied to a track."""
    icon = Icon().frame(66, 18, 124, 124, 24)
    for x, y in ((104, 56), (152, 104)):
        icon.circle(x, y, 13)
    return icon.line(128, 142, 128, 190, 24).line(34, 214, 222, 214, 40)


def keep_strokes():
    """A stroke of Feel that comes down on the line of the score."""
    icon = Icon().line(128, 26, 128, 150, 24).line(34, 214, 222, 214, 40)
    return icon.polyline([(78, 104), (128, 154), (178, 104)], 24)


def feel():
    """The ornament that Feel wakes: petals round a mouth, and what is still asleep between them."""
    icon = Icon().circle(128, 128, 21)
    for k in range(6):
        angle = math.radians(60 * k - 90)
        along, side = (math.cos(angle), math.sin(angle)), (-math.sin(angle), math.cos(angle))
        petal = []
        for i in range(25):
            t = i / 12 if i <= 12 else (24 - i) / 12
            out, wide = 38 + 78 * t, 27 * math.sin(math.pi * t ** 1.35) * (1 if i <= 12 else -1)
            petal.append((128 + out * along[0] + wide * side[0], 128 + out * along[1] + wide * side[1]))
        icon.polygon(petal)
        between = angle + math.radians(30)
        icon.circle(128 + 104 * math.cos(between), 128 + 104 * math.sin(between), 11)
    return icon


def player():
    """Two rings that hold each other: one musician for several modules."""
    icon = Icon()
    for x in (90, 166):
        ring = [(x + 56 * math.cos(math.radians(a)), 128 + 56 * math.sin(math.radians(a))) for a in range(0, 360, 10)]
        icon.polyline(ring, 24, closed=True)
    return icon


def dice_rules():
    """A die whose face is its settings."""
    icon = Icon().frame(36, 36, 184, 184, 24)
    for y, x in ((100, 156), (156, 100)):
        icon.line(78, y, 178, y, 16).circle(x, y, 20)
    return icon


def mapping():
    """A knob of a controller, tied to what it moves."""
    icon = Icon()
    ring = [(84 + 52 * math.cos(math.radians(a)), 84 + 52 * math.sin(math.radians(a))) for a in range(0, 360, 10)]
    icon.polyline(ring, 22, closed=True).line(84, 84, 106, 62, 20)
    return icon.polyline([(84, 136), (84, 190), (158, 190)], 20).circle(192, 190, 32)


def one_track():
    """A track that has the room, the others thin above and below it."""
    return Icon().line(50, 36, 206, 36, 20).line(76, 128, 180, 128, 92).line(50, 220, 206, 220, 20)


ICONS = {"mapping": mapping, "one-track": one_track, "dock-sequencer": sequencer, "dock-mixer": mixer, "fold-card": fold, "fold-tracks": lambda: tracks(-1), "unfold-tracks": lambda: tracks(1),
         "record-overdub": overdub, "record-rewrite": rewrite, "dice-join": dice_join, "player": player, "keep-strokes": keep_strokes,
         "dice-rules": dice_rules, "feel": feel}


if __name__ == "__main__":
    for name, draw in ICONS.items():
        with open(os.path.join(OUT_DIR, name + ".svg"), "w", encoding="utf-8") as f:
            f.write(draw().svg())
    print(f"{len(ICONS)} icons written")
