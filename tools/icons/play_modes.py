# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
"""Icons of the ways a module is played: how many notes at once, what its keys are, and what its player does of their breath. Written to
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


def find():
    """That comma, being written."""
    icon = Icon().circle(98, 96, 40, 24)
    for i in range(24):
        a = i / 23
        icon.circle(120 - 66 * a * a, 107 + 100 * a, 18 - 12 * a)
    return icon.line(190, 40, 190, 112, 20).line(154, 76, 226, 76, 20)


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


def key_notes():
    """The bars of a xylophone, each at its pitch."""
    icon = Icon()
    for x, half in ((44, 92), (100, 74), (156, 56), (212, 38)):
        icon.line(x, 128 - half, x, 128 + half, 34)
    return icon


def key_pads():
    """Four pads."""
    icon = Icon()
    for x in (40, 140):
        for y in (40, 140):
            icon.rect(x, y, 76, 76)
    return icon


def key_holes():
    """A flute across, and its holes."""
    icon = Icon().line(20, 72, 236, 72, 20).line(20, 184, 236, 184, 20).line(20, 72, 20, 184, 20)
    for x in (76, 138, 200):
        icon.circle(x, 128, 24)
    return icon


def key_pipes():
    """A panpipe."""
    icon = Icon().line(40, 88, 216, 88, 16)
    for x, foot in ((56, 220), (104, 188), (152, 156), (200, 124)):
        icon.line(x, 44, x, foot, 28)
    return icon


def key_harmonics():
    """A long pipe, and the air that swings in it, three times."""
    icon = Icon().line(20, 44, 236, 44, 20).line(20, 212, 236, 212, 20)
    return icon.wave(24, 232, 128, 48, 1.5, 18).wave(24, 232, 128, -48, 1.5, 18)


def key_mouth():
    """Two lips that open."""
    icon = arc(arc(Icon(), 84, 118, 60, 56, 190, 330), 172, 118, 60, 56, 210, 350)
    return arc(arc(icon, 128, 112, 104, 96, 8, 172), 128, 112, 70, 34, 0, 360, 16)


def key_words():
    """What is said, in a bubble."""
    icon = Icon().line(28, 40, 228, 40, 20).line(228, 40, 228, 172, 20).line(228, 172, 128, 172, 20).line(128, 172, 76, 222, 20)
    icon.line(76, 222, 76, 172, 20).line(76, 172, 28, 172, 20).line(28, 172, 28, 40, 20)
    return icon.line(72, 88, 112, 88, 20).line(148, 88, 184, 88, 20).line(72, 128, 144, 128, 20)


ICONS = {"play-one": one_note, "play-legato": legato, "play-chord": chord, "play-by-string": by_string, "play-string-legato": string_legato,
         "breath-endless": endless, "breath-runs-out": runs_out, "breath-circular": circular, "breath-find": find,
         "keys-notes": key_notes, "keys-pads": key_pads, "keys-holes": key_holes, "keys-pipes": key_pipes, "keys-harmonics": key_harmonics,
         "keys-mouth": key_mouth, "keys-words": key_words}


if __name__ == "__main__":
    for name, draw in ICONS.items():
        with open(os.path.join(OUT_DIR, name + ".svg"), "w", encoding="utf-8") as f:
            f.write(draw().svg())
    print(f"{len(ICONS)} icons written")
