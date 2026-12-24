# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
"""Icons of the ways a module is played: how many notes at once, and what its player does of their breath. Written to
assets/icons.

Usage: python tools/icons/play_modes.py
"""
import math
import os

from svg_shapes import Icon

OUT_DIR = os.path.join(os.path.dirname(__file__), "..", "..", "assets", "icons")
LINE = 20


def arc(icon, cx, cy, rx, ry, start, end, width=LINE, steps=28):
    """Part of an ellipse, in degrees: 0 at the right, 90 at the foot."""
    turn = [math.radians(start + (end - start) * i / steps) for i in range(steps + 1)]
    return icon.polyline([(cx + rx * math.cos(a), cy + ry * math.sin(a)) for a in turn], width)


def head(icon, x, y, size=1.0):
    """Of a note: an ellipse that leans."""
    lean, points = math.radians(-22), []
    for i in range(24):
        a = 2 * math.pi * i / 24
        px, py = 44 * size * math.cos(a), 32 * size * math.sin(a)
        points.append((x + px * math.cos(lean) - py * math.sin(lean), y + px * math.sin(lean) + py * math.cos(lean)))
    return icon.polygon(points)


def one_note():
    return head(Icon().line(160, 34, 160, 186, LINE), 122, 196, 1.15)


def legato():
    """Two notes under one slur."""
    icon = Icon()
    for x in (56, 172):
        head(icon.line(x + 34, 98, x + 34, 196, LINE), x, 204, 0.95)
    return arc(icon, 148, 76, 90, 44, 200, 340, 22)


def chord():
    """Three notes on one stem."""
    icon = Icon().line(166, 24, 166, 204, LINE)
    for y in (68, 138, 208):
        head(icon, 126, y, 1.0)
    return icon


def by_string():
    """The top of a neck: three strings, a finger on each."""
    icon = Icon().line(36, 34, 220, 34, 26)
    for x, y in ((48, 96), (128, 190), (208, 134)):
        icon.line(x, 34, x, 232, 14).circle(x, y, 30, 20)
    return icon


def string_legato():
    """A finger that slides from one note to the next without leaving its string."""
    icon = Icon().line(18, 178, 238, 178, 16).circle(66, 178, 34, 20).circle(190, 178, 34, 20)
    return arc(icon, 128, 118, 84, 58, 200, 340, 22)


def endless():
    """The air that never ends."""
    points = []
    for i in range(65):
        a = 2 * math.pi * i / 64
        d = 1 + math.sin(a) ** 2
        points.append((128 + 104 * math.cos(a) / d, 128 + 150 * math.sin(a) * math.cos(a) / d))
    return Icon().polyline(points, 24)


def runs_out():
    """The comma that singers write where they breathe."""
    icon = Icon().circle(134, 92, 44, 24)
    for i in range(24):
        a = i / 23
        icon.circle(158 - 74 * a * a, 104 + 112 * a, 20 - 13 * a)
    return icon


def circular():
    """Round and round, in by the nose and out by the lips."""
    icon = Icon()
    for start in (200, 20):
        arc(icon, 128, 128, 84, 84, start, start + 128, 22)
        a = math.radians(start + 134)
        x, y = 128 + 84 * math.cos(a), 128 + 84 * math.sin(a)
        for way in (-1, 1):  # the head of the arrow
            b = a + math.pi / 2 + math.radians(180 + way * 42)
            icon.line(x, y, x + 50 * math.cos(b), y + 50 * math.sin(b), 22)
    return icon


ICONS = {"play-one": one_note, "play-legato": legato, "play-chord": chord, "play-by-string": by_string, "play-string-legato": string_legato,
         "breath-endless": endless, "breath-runs-out": runs_out, "breath-circular": circular}


if __name__ == "__main__":
    for name, draw in ICONS.items():
        with open(os.path.join(OUT_DIR, name + ".svg"), "w", encoding="utf-8") as f:
            f.write(draw().svg())
    print(f"{len(ICONS)} icons written")
