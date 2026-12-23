# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
"""Icons of the knobs whose meaning follows the module's body or exciter (ModuleControls), written to
assets/icons/target-*.svg: the knob's label and its LFO target always show the same name and the same icon.

Usage: python tools/icons/control_targets.py
"""
import math
import os

from svg_shapes import Icon

OUT_DIR = os.path.join(os.path.dirname(__file__), "..", "..", "assets", "icons")
THIN = 9.0


def arrow_head(icon, x, y, direction, size=22):
    """A filled triangle pointing along direction (radians), its tip at (x, y)."""
    back = direction + math.pi
    left, right = back - 0.5, back + 0.5
    return icon.polygon([(x, y), (x + size * math.cos(left), y + size * math.sin(left)),
                         (x + size * math.cos(right), y + size * math.sin(right))])


def arrow(icon, x0, y0, x1, y1, width=THIN):
    direction = math.atan2(y1 - y0, x1 - x0)
    icon.line(x0, y0, x1 - 14 * math.cos(direction), y1 - 14 * math.sin(direction), width)
    return arrow_head(icon, x1, y1, direction)


def bow(icon, x0, x1, y):
    """A bow seen from the side: the stick, the hair below it, the frog and the tip joining them."""
    icon.line(x0, y, x1, y)
    icon.line(x0 + 8, y + 22, x1 - 8, y + 22, THIN)
    icon.line(x0, y, x0 + 8, y + 22, THIN)
    return icon.line(x1, y, x1 - 8, y + 22, THIN)


def ellipse(cx, cy, rx, ry, steps=32):
    return [(cx + rx * math.cos(2 * math.pi * i / steps), cy + ry * math.sin(2 * math.pi * i / steps)) for i in range(steps)]


# ---- Force, as each exciter feels it --------------------------------------------------------------------


def pressure():
    """The bow pressed down onto the string."""
    icon = bow(Icon(), 40, 216, 132)
    icon.line(28, 196, 228, 196)
    return arrow(icon, 128, 36, 128, 116)


def breath():
    """A stream of air: three flowing lines."""
    icon = Icon()
    for y, x0, x1 in [(84, 36, 196), (128, 60, 220), (172, 36, 196)]:
        icon.wave(x0, x1, y, 10, 1.5)
    return icon


def shake():
    """An egg shaker between the strokes of the hand."""
    icon = Icon().polyline(ellipse(128, 128, 52, 72), closed=True)
    for side in (-1, 1):
        x = 128 + side * 86
        icon.line(x, 92, x, 164, THIN)
        icon.line(x + side * 24, 108, x + side * 24, 148, THIN)
    return icon


# ---- Hardness, as each exciter feels it -----------------------------------------------------------------


def bow_speed():
    """The bow drawn along its length."""
    icon = bow(Icon(), 52, 204, 76)
    arrow(icon, 120, 170, 224, 170)
    return arrow(icon, 136, 170, 32, 170)


def overblow():
    """The fundamental below, its octave above."""
    icon = Icon()
    icon.wave(36, 220, 184, 22, 1)
    icon.wave(36, 220, 80, 22, 2)
    return arrow(icon, 128, 150, 128, 116)


def embouchure():
    """A mouthpiece and its reed, the lips pressing on it."""
    icon = Icon().polyline([(36, 112), (196, 112), (220, 128), (196, 144), (36, 144)], closed=True)
    icon.line(60, 160, 200, 152, THIN)
    arrow(icon, 132, 36, 132, 96)
    return arrow(icon, 132, 228, 132, 172)


def pressed():
    """The vocal folds pressed together."""
    icon = Icon()
    for side in (-1, 1):
        icon.polyline([(128 + side * 96, 56), (128 + side * 20, 128), (128 + side * 96, 200)])
        arrow(icon, 128 + side * 104, 128, 128 + side * 56, 128)
    return icon


def grains():
    """Grains in a shell."""
    icon = Icon()
    for x, y in [(84, 92), (128, 80), (172, 92), (64, 132), (108, 128), (152, 132), (196, 128), (88, 172), (132, 176), (176, 168)]:
        icon.circle(x, y, 14)
    return icon


# ---- Where the exciter drives the body ------------------------------------------------------------------


def string_line(icon):
    return icon.line(28, 168, 228, 168)


def pluck_point():
    """A plectrum lifting the string at one point."""
    icon = string_line(Icon())
    return icon.polygon([(92, 136), (124, 64), (156, 136)])


def bow_point():
    """The bow crossing the string at one point."""
    icon = string_line(Icon())
    icon.line(96, 36, 96, 228)
    return icon.line(120, 44, 120, 220, THIN)


def drive_point():
    """Air entering the body at one point."""
    icon = Icon().polyline([(28, 128), (228, 128)], width=THIN)
    icon.line(28, 176, 228, 176)
    return arrow(icon, 96, 40, 96, 152)


def hit_point():
    """Grains hitting the shell at one point."""
    icon = string_line(Icon())
    for x, y in [(104, 64), (132, 48), (120, 100), (148, 88)]:
        icon.circle(x, y, 12)
    return arrow(icon, 128, 112, 128, 150)


# ---- What a body's dimensions are called ----------------------------------------------------------------


def diameter():
    """A string's cross-section and its diameter."""
    icon = Icon().polyline(ellipse(128, 128, 76, 76), closed=True)
    return icon.line(52, 128, 204, 128, THIN)


def bore_radius():
    """A tube's bore and its radius."""
    icon = Icon().polyline(ellipse(128, 128, 84, 84), closed=True)
    icon.circle(128, 128, 12)
    return arrow(icon, 128, 128, 200, 128)


def tract_length():
    """The vocal tract from the glottis to the lips."""
    icon = Icon().polyline([(68, 220), (68, 116), (92, 72), (140, 56), (220, 56)])
    icon.circle(68, 220, 12)
    return arrow(icon, 116, 156, 204, 100)


def undercut():
    """A marimba bar arched underneath."""
    return Icon().polyline([(28, 92), (228, 92), (228, 156), (196, 156), (168, 128), (88, 128), (60, 156), (28, 156)], closed=True)


def kettle():
    """A head on a kettle."""
    icon = Icon().line(32, 88, 224, 88)
    points = [(128 + 88 * math.cos(math.pi * i / 16), 88 + 116 * math.sin(math.pi * i / 16)) for i in range(17)]
    return icon.polyline(points)


def bell():
    """A bell's flared profile."""
    return Icon().polyline([(104, 44), (152, 44), (164, 100), (176, 168), (212, 204), (44, 204), (80, 168), (92, 100)], closed=True)


def aspect():
    """A plate's width against its length."""
    icon = Icon().frame(56, 76, 144, 104)
    arrow(icon, 128, 52, 204, 52)
    arrow(icon, 128, 52, 52, 52)
    arrow(icon, 224, 128, 224, 196)
    return arrow(icon, 224, 128, 224, 60)


def taper():
    """A cone opening from its tip to its mouth."""
    return Icon().polyline([(36, 116), (220, 52), (220, 204), (36, 140)], closed=True)


def vowel():
    """Open lips shaping a vowel."""
    icon = Icon().polyline(ellipse(128, 128, 92, 56), closed=True)
    return icon.polyline(ellipse(128, 128, 48, 20), closed=True, width=THIN)


def mouth():
    """The cavity of the mouth, squeezed from above and below."""
    icon = Icon().polyline(ellipse(128, 128, 92, 34), closed=True)
    arrow(icon, 128, 22, 128, 82)
    return arrow(icon, 128, 234, 128, 174)


def jaw():
    """The chin line of a jaw that drops."""
    icon = Icon().polyline([(44, 60), (60, 128), (128, 164), (212, 164)])
    icon.line(76, 52, 212, 52, THIN)
    return arrow(icon, 164, 78, 164, 138)


def tongue_place(dx, dy):
    """A tongue under the palate, and the way it goes."""
    icon = Icon().polyline([(36, 116), (60, 60), (128, 40), (200, 60), (224, 104)], width=THIN)
    icon.polyline([(44, 208), (60, 152), (112, 124), (172, 140), (212, 188)])
    if dx:
        arrow(icon, 128, 180, 188, 180)
        return arrow(icon, 128, 180, 72, 180)
    return arrow(icon, 124, 216, 124, 148)


def lips():
    """Two lips, seen from the front, closing on their corners."""
    icon = Icon().polyline(ellipse(128, 128, 52, 44), closed=True)
    arrow(icon, 20, 128, 64, 128)
    return arrow(icon, 236, 128, 192, 128)


def burst():
    """The lips let go: a puff of air leaves them."""
    icon = Icon().polyline([(44, 60), (96, 116), (44, 128), (96, 140), (44, 196)])
    icon.line(124, 104, 176, 72, THIN).line(124, 152, 176, 184, THIN)
    return arrow(icon, 124, 128, 216, 128)


def larynx():
    """The throat, its box sliding up and down."""
    icon = Icon().line(72, 32, 72, 224, THIN).line(184, 32, 184, 224, THIN)
    icon.frame(92, 100, 72, 56)
    arrow(icon, 128, 84, 128, 36)
    return arrow(icon, 128, 172, 128, 220)


def velum():
    """The soft palate hanging between the nose and the mouth."""
    icon = Icon().line(36, 104, 132, 104).polyline([(132, 104), (172, 120), (184, 160)])
    icon.polyline([(36, 48), (188, 48), (224, 92), (224, 220)], width=THIN)
    return arrow(icon, 200, 100, 120, 72)


def velocity():
    """Three strokes, each harder than the last."""
    icon = Icon()
    for x, height in [(64, 56), (128, 104)]:
        icon.line(x, 204, x, 204 - height)
    return icon.line(192, 204, 192, 52)


def harmonic():
    """The harmonics of a held note, one of them brought forward."""
    icon = Icon()
    for x, height in [(48, 64), (80, 52), (112, 44), (176, 36), (208, 30)]:
        icon.line(x, 212, x, 212 - height, THIN)
    return icon.line(144, 212, 144, 44)


ICONS = {
    "target-pressure": pressure, "target-breath": breath, "target-shake": shake,
    "target-bow-speed": bow_speed, "target-overblow": overblow, "target-embouchure": embouchure,
    "target-pressed": pressed, "target-grains": grains,
    "target-pluck-point": pluck_point, "target-bow-point": bow_point, "target-drive-point": drive_point,
    "target-hit-point": hit_point,
    "target-diameter": diameter, "target-bore-radius": bore_radius, "target-tract-length": tract_length,
    "target-undercut": undercut, "target-kettle": kettle, "target-bell": bell, "target-aspect": aspect,
    "target-taper": taper, "target-vowel": vowel, "target-mouth": mouth, "target-jaw": jaw,
    "target-tongue": lambda: tongue_place(1, 0), "target-tongue-height": lambda: tongue_place(0, 1), "target-lips": lips, "target-burst": burst,
    "target-larynx": larynx, "target-velum": velum, "target-harmonic": harmonic, "target-velocity": velocity,
}


if __name__ == "__main__":
    for name, draw in ICONS.items():
        with open(os.path.join(OUT_DIR, name + ".svg"), "w", encoding="utf-8") as f:
            f.write(draw().svg())
    print(f"{len(ICONS)} icons written")
