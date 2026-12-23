# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
"""The icon of the application: a standing stone, and the string that sounds across it. Two drawings, written to assets/app:
icon.png for the folder and the dock, icon-small.png, bolder, for the task bar and the title of a window.

Usage: python tools/icons/app_icon.py [folder]   (needs Pillow and numpy)
"""
import os
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

SIDE, OVER = 1024, 2  # px, and how many times finer it is drawn
OBSIDIAN, PANEL = (0x15, 0x11, 0x0D), (0x3A, 0x2E, 0x24)
LIT, SHADE = (0xE3, 0x9A, 0x7C), (0x8F, 0x4C, 0x35)  # the stone, in the terracotta of the first module
GOLD = (0xF0, 0xD0, 0x8A)
STRING = {False: (0.13, 0.05, 0.095), True: (0.15, 0.10, 0.17)}  # of the side: how far it swings, its width, that of the shade around it


def slope(low, high, size, way):
    """A picture that goes from one colour to the other along `way` (x, y)."""
    y, x = np.mgrid[0:size, 0:size] / (size - 1.0)
    t = np.clip((x * way[0] + y * way[1]) / (abs(way[0]) + abs(way[1])), 0, 1)[..., None]
    return Image.fromarray((np.array(low) * (1 - t) + np.array(high) * t).astype(np.uint8), "RGB")


def mask(size, draw):
    picture = Image.new("L", (size, size), 0)
    draw(ImageDraw.Draw(picture))
    return picture


def wave(size, height, thick, swings):
    """One stroke of the brush, still at both ends, full where it swings."""
    x = np.linspace(0.09, 0.91, 400)
    along = (x - x[0]) / (x[-1] - x[0])
    swell = np.sin(np.pi * along)
    y = 0.56 - height * swell * np.sin(2 * np.pi * swings * along)
    half = 0.5 * thick * (0.25 + 0.75 * swell) * np.sqrt(np.clip(np.minimum(along, 1 - along) / 0.03, 0, 1))
    slant = np.gradient(y, x)
    nx, ny = -slant / np.hypot(1, slant), 1 / np.hypot(1, slant)
    there = [(size * a, size * b) for a, b in zip(x + nx * half, y + ny * half)]
    back = [(size * a, size * b) for a, b in zip(x - nx * half, y - ny * half)]
    return there + back[::-1]


def stone(size, width):
    """A standing slab, a little wider at its foot, its top aslant, its corners worn round."""
    left, right, foot, top = 0.5 - width / 2, 0.5 + width / 2, 0.87, 0.12
    corners = [(left + 0.035, top + 0.05), (right - 0.03, top), (right + 0.005, foot), (left - 0.005, foot)]
    sharp = mask(size, lambda d: d.polygon([(size * x, size * y) for x, y in corners], fill=255))
    return sharp.filter(ImageFilter.GaussianBlur(size * 0.03)).point(lambda v: max(0, min(255, (v - 118) * 13)))


def draw(small):
    size = SIDE * OVER
    ground = slope(PANEL, OBSIDIAN, size, (0.3, 1))
    body = stone(size, 0.40 if small else 0.34)
    picture = ground.copy()
    if not small:
        glow = body.point(lambda v: v * 150 // 255).filter(ImageFilter.GaussianBlur(size * 0.07))
        picture.paste(Image.new("RGB", (size, size), SHADE), (0, 0), glow)
    picture.paste(slope(LIT, SHADE, size, (0.7, 0.6)), (0, 0), body)
    line = wave(size, *STRING[small][:2], 1)
    # The string is in front of the stone: a line of shade parts them.
    gap = wave(size, STRING[small][0], STRING[small][2], 1)
    shade = Image.composite(mask(size, lambda d: d.polygon(gap, fill=255)), Image.new("L", (size, size), 0), body)
    picture.paste(ground, (0, 0), shade)
    picture.paste(Image.new("RGB", (size, size), GOLD), (0, 0), mask(size, lambda d: d.polygon(line, fill=255)))
    margin = 0 if small else size * 0.03
    frame = mask(size, lambda d: d.rounded_rectangle((margin, margin, size - 1 - margin, size - 1 - margin), radius=size * 0.22, fill=255))
    picture.putalpha(frame)
    return picture.resize((SIDE, SIDE), Image.LANCZOS)


if __name__ == "__main__":
    folder = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), "..", "..", "assets", "app")
    os.makedirs(folder, exist_ok=True)
    draw(False).save(os.path.join(folder, "icon.png"), optimize=True)
    draw(True).resize((256, 256), Image.LANCZOS).save(os.path.join(folder, "icon-small.png"), optimize=True)
