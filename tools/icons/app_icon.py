# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
"""The icon of the application: a ring of Feel, inlaid where a plate held by its middle moves one way or the other, and the bar that
turns round it. Two drawings, written to assets/app: icon.png for the folder and the dock, icon-small.png, bolder, for the task bar
and the title of a window.

Usage: python tools/icons/app_icon.py [folder]   (needs Pillow and numpy)
"""
import os
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

SIDE, OVER = 1024, 2  # px, and how many times finer it is drawn
OBSIDIAN, PANEL, WHITE = (0x15, 0x11, 0x0D), (0x3A, 0x2E, 0x24), (0xED, 0xE8, 0xE0)
GOLD, PALE = (0xD9, 0xA5, 0x4E), (0xF0, 0xD0, 0x8A)
DARK, DEEP, GROUND = (0x9C, 0x77, 0x38), (0x7A, 0x5A, 0x28), (0x2B, 0x21, 0x18)  # the other pieces of the inlay, and what shows between them


class Look:
    """What differs from one drawing to the other. Lengths are in halves of the side."""

    def __init__(self, mouth, edge, petals, parting, bar, line, now, margin, glow):
        self.mouth, self.edge, self.petals, self.parting = mouth, edge, petals, parting
        self.bar, self.line, self.now, self.margin, self.glow = bar, line, now, margin, glow


LARGE = Look(mouth=0.31, edge=0.70, petals=8, parting=0.18, bar=0.79, line=0.022, now=0.055, margin=0.03, glow=True)
SMALL = Look(mouth=0.27, edge=0.70, petals=8, parting=0.10, bar=0.84, line=0.050, now=0.0, margin=0.0, glow=False)


class Plate:
    """A square picture that colours are laid on, each through how much of every point it covers."""

    def __init__(self, size):
        self.size, self.dot = size, 2.0 / size
        self.y, self.x = (np.mgrid[0:size, 0:size].astype(np.float32) + 0.5) * self.dot - 1
        self.r, self.angle = np.hypot(self.x, self.y), np.arctan2(self.y, self.x)
        self.colours = self.slope(PANEL, OBSIDIAN, 0.3, 1.0)

    def slope(self, low, high, across, down):
        """From one colour to the other, lit from the upper left."""
        t = np.clip(0.5 + 0.5 * (self.x * across + self.y * down) / (across + down), 0, 1)[..., None]
        return np.array(low, np.float32) * (1 - t) + np.array(high, np.float32) * t

    def within(self, distance):
        return np.clip(0.5 - distance / (1.5 * self.dot), 0, 1)

    def lay(self, colour, cover):
        cover = cover[..., None]
        self.colours = self.colours * (1 - cover) + np.asarray(colour, np.float32) * cover

    def circle(self, radius, half, colour):
        self.lay(colour, self.within(np.abs(self.r - radius) - half))

    def halo(self, colour, cover, reach, strength):
        small = Image.fromarray((cover * 255).astype(np.uint8)).resize((256, 256)).filter(ImageFilter.GaussianBlur(reach * 128))
        self.lay(colour, np.asarray(small.resize((self.size, self.size), Image.BICUBIC), np.float32) / 255 * strength)

    def picture(self, margin):
        size = self.size
        frame = Image.new("L", (size, size), 0)
        ImageDraw.Draw(frame).rounded_rectangle((size * margin, size * margin, size * (1 - margin) - 1, size * (1 - margin) - 1), radius=size * 0.22, fill=255)
        picture = Image.fromarray(np.clip(self.colours, 0, 255).astype(np.uint8), "RGB").convert("RGBA")
        picture.putalpha(frame)
        return picture.resize((SIDE, SIDE), Image.LANCZOS)


def inlay(plate, look):
    """The pieces that go up, and those that go down, parted by where the plate stays still."""
    along = np.clip((plate.r - look.mouth) / (look.edge - look.mouth), 0, 1)
    moves = np.cos(look.petals * plate.angle) * np.sin(2 * np.pi * along) + 0.55 * np.cos(2 * look.petals * plate.angle) * np.sin(3 * np.pi * along)
    steep = np.hypot(*np.gradient(moves, plate.dot)) + 1e-3
    ring = np.minimum(plate.within(plate.r - look.edge), plate.within(look.mouth - plate.r))
    return ring, [plate.within((look.parting - way * moves) / steep) * ring for way in (1, -1)]


def draw(look):
    plate = Plate(SIDE * OVER)
    ring, (up, down) = inlay(plate, look)
    if look.glow:
        plate.halo(GOLD, ring, 0.10, 0.5)
    plate.lay(GROUND, ring)
    plate.lay(plate.slope(PALE, GOLD, 0.6, 0.8), up)
    plate.lay(plate.slope(DARK, DEEP, 0.6, 0.8), down)
    plate.circle(look.bar, look.line, plate.slope(PALE, GOLD, 0.6, 0.8))
    plate.circle(look.mouth, 0.55 * look.line, GOLD)
    plate.lay(WHITE, plate.within(np.hypot(plate.x, plate.y + look.bar) - look.now) * (look.now > 0))
    return plate.picture(look.margin)


if __name__ == "__main__":
    folder = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), "..", "..", "assets", "app")
    os.makedirs(folder, exist_ok=True)
    draw(LARGE).save(os.path.join(folder, "icon.png"), optimize=True)
    draw(SMALL).resize((256, 256), Image.LANCZOS).save(os.path.join(folder, "icon-small.png"), optimize=True)
