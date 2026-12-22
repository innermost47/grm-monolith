# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
"""Cuts the SemiBold weight of the Quicksand variable font into assets/fonts/title.ttf.

Usage: python tools/make_title_font.py <Quicksand[wght].ttf from github.com/google/fonts>
Its licence (assets/fonts/title-OFL.txt) reserves the name "Quicksand", so the modified font takes another one.
"""
import os
import sys

from fontTools.ttLib import TTFont
from fontTools.varLib.instancer import instantiateVariableFont

NAME, WEIGHT = "Monolith Title", 600
FAMILY, STYLE, UNIQUE, FULL, POSTSCRIPT = 1, 2, 3, 4, 6
KEPT = (0, 13, 14)  # copyright and licence

font = instantiateVariableFont(TTFont(sys.argv[1]), {"wght": WEIGHT})
names = font["name"]
names.names = [n for n in names.names if n.nameID in KEPT]
for name_id, text in {FAMILY: NAME, STYLE: "Regular", UNIQUE: NAME, FULL: NAME, POSTSCRIPT: NAME.replace(" ", "")}.items():
    names.setName(text, name_id, 3, 1, 0x409)
font.save(os.path.join(os.path.dirname(__file__), "..", "assets", "fonts", "title.ttf"))
