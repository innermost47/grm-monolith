# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
"""Icons of the room's surface materials (SurfaceMaterialLibrary), written to assets/icons/surf-*.svg.

Usage: python tools/icons/room_surfaces.py
"""
import math
import os
import random

from svg_shapes import Icon

OUT_DIR = os.path.join(os.path.dirname(__file__), "..", "..", "assets", "icons")
THIN = 9.0


def concrete():
    """A cast block, its aggregate showing."""
    icon = Icon().frame(40, 48, 176, 160)
    rng = random.Random(7)
    for x, y in [(80, 88), (132, 80), (176, 100), (100, 132), (152, 140), (72, 172), (124, 176), (180, 172)]:
        icon.circle(x + rng.uniform(-4, 4), y + rng.uniform(-4, 4), rng.choice([7, 9, 11]))
    return icon


def brick():
    """Running bond: courses offset by half a brick."""
    icon = Icon()
    top, course, left, right = 44, 42, 32, 224
    for row in range(4):
        y = top + row * course
        icon.rect(left, y, right - left, 10)
        offset = 0 if row % 2 == 0 else 48
        for x in range(left + offset, right + 1, 96):
            icon.rect(x - 5, y, 10, course)
    icon.rect(left, top + 4 * course, right - left, 10)
    return icon


def limestone():
    """Dressed stones of uneven sizes, laid dry."""
    icon = Icon()
    for points in [[(36, 52), (124, 46), (120, 112), (40, 116)], [(140, 46), (220, 54), (216, 108), (136, 112)],
                   [(36, 132), (92, 128), (96, 210), (40, 206)], [(108, 128), (220, 126), (218, 208), (112, 212)]]:
        icon.polyline(points, closed=True)
    return icon


def tiles():
    """A 3 x 3 grid of square tiles."""
    icon = Icon()
    size, gap, start = 52, 10, 37
    for row in range(3):
        for col in range(3):
            icon.rect(start + col * (size + gap), start + row * (size + gap), size, size)
    return icon


def marble():
    """A polished slab and its veins."""
    icon = Icon().frame(40, 40, 176, 176)
    icon.polyline([(56, 92), (96, 108), (128, 96), (168, 132), (200, 124)], THIN)
    icon.polyline([(56, 168), (100, 148), (140, 172), (200, 156)], THIN)
    icon.polyline([(128, 96), (140, 72)], THIN)
    return icon


def plaster():
    """A plasterer's trowel."""
    icon = Icon()
    icon.polygon([(28, 140), (212, 140), (230, 160), (230, 192), (46, 192), (28, 172)])
    icon.line(128, 140, 128, 100, 16)
    icon.line(128, 100, 180, 100, 16)
    icon.line(180, 100, 204, 56, 28)
    return icon


def plasterboard():
    """Boards screwed to their studs."""
    icon = Icon()
    for x in (40, 132):
        icon.frame(x, 40, 84, 176)
        for sx in (x + 14, x + 70):
            for sy in (64, 128, 192):
                icon.circle(sx, sy, 6)
    return icon


def wood_lining():
    """Vertical boards and their grain."""
    icon = Icon()
    for x in (40, 100, 160):
        icon.frame(x, 36, 56, 184, 12)
        icon.polyline([(x + 28 + 8 * math.sin(i / 6.0 * math.pi), 60 + i * 136 / 12) for i in range(13)], 7)
    return icon


def wood_floor():
    """Floor boards seen in perspective, running away to the horizon."""
    icon = Icon().polyline([(84, 60), (172, 60), (228, 208), (28, 208)], closed=True)
    for k in range(1, 5):
        t = k / 5
        icon.line(84 + 88 * t, 60, 28 + 200 * t, 208, 10)
    icon.line(66, 108, 190, 108, 8)
    icon.line(46, 160, 210, 160, 8)
    return icon


def linoleum():
    """A sheet unrolled from its roll."""
    roll_x, roll_y, roll_r = 72, 92, 36
    icon = Icon().polyline([(roll_x + roll_r * math.cos(2 * math.pi * i / 24), roll_y + roll_r * math.sin(2 * math.pi * i / 24))
                            for i in range(24)], closed=True)
    icon.circle(roll_x, roll_y, 10)
    return icon.polyline([(roll_x, roll_y - roll_r), (216, roll_y - roll_r), (216, 212), (36, 212), (36, roll_y)])


def glass():
    """A window: frame, glazing bars, a reflection."""
    icon = Icon().frame(44, 40, 168, 176)
    icon.line(128, 40, 128, 216)
    icon.line(44, 128, 212, 128)
    icon.line(68, 104, 100, 64, THIN)
    icon.line(152, 192, 188, 148, THIN)
    return icon


def carpet():
    """A rug and its fringes."""
    icon = Icon().frame(60, 48, 136, 160)
    icon.frame(84, 72, 88, 112, THIN)
    for x in range(68, 196, 16):
        icon.line(x, 48, x, 28, 6)
        icon.line(x, 208, x, 228, 6)
    return icon


def curtains():
    """Two drapes on their rod."""
    icon = Icon().line(32, 40, 224, 40)
    for x0, sign in ((44, 1), (212, -1)):
        for k in range(3):
            x = x0 + sign * k * 22
            icon.polyline([(x, 52), (x + sign * 6, 120), (x + sign * (20 - 4 * k), 212)], 12)
    return icon


def absorber_panels():
    """Wedge foam seen from the side, against its wall."""
    icon = Icon().line(48, 32, 48, 224)
    teeth = 5
    pts = []
    for i in range(teeth + 1):
        y = 32 + i * 192 / teeth
        pts.append((56, y))
        if i < teeth:
            pts.append((208, y + 96 / teeth))
    return icon.polyline(pts, 12)


def acoustic_tiles():
    """Suspended ceiling tiles, fissured."""
    icon = Icon()
    for x in (40, 132):
        for y in (40, 132):
            icon.frame(x, y, 84, 84, 10)
            rng = random.Random(x * 7 + y)
            for _ in range(5):
                cx, cy = x + rng.uniform(22, 62), y + rng.uniform(22, 62)
                a = rng.uniform(0, math.pi)
                icon.line(cx - 8 * math.cos(a), cy - 8 * math.sin(a), cx + 8 * math.cos(a), cy + 8 * math.sin(a), 6)
    return icon


def ceiling_absorber():
    """Perforated metal over its cavity: a dense field of holes."""
    icon = Icon().frame(40, 40, 176, 176)
    for row in range(6):
        for col in range(6):
            icon.circle(66 + col * 25, 66 + row * 25, 6)
    return icon


ICONS = {
    "surf-concrete.svg": concrete,
    "surf-brick.svg": brick,
    "surf-limestone.svg": limestone,
    "surf-tiles.svg": tiles,
    "surf-marble.svg": marble,
    "surf-plaster.svg": plaster,
    "surf-plasterboard.svg": plasterboard,
    "surf-wood-lining.svg": wood_lining,
    "surf-wood-floor.svg": wood_floor,
    "surf-linoleum.svg": linoleum,
    "surf-glass.svg": glass,
    "surf-carpet.svg": carpet,
    "surf-curtains.svg": curtains,
    "surf-absorber-panels.svg": absorber_panels,
    "surf-acoustic-tiles.svg": acoustic_tiles,
    "surf-ceiling-absorber.svg": ceiling_absorber,
}

if __name__ == "__main__":
    for name, build in ICONS.items():
        with open(os.path.join(OUT_DIR, name), "w", encoding="utf-8", newline="\n") as f:
            f.write(build().svg())
    print(f"{len(ICONS)} icons written to {os.path.normpath(OUT_DIR)}")
