# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
"""The syllables of the tabla as the two drums play them (keys of src/core/drums/DrumConstants.hpp, on the octave of C1)."""
C = 36
RIGHT = {"Na": 2, "Tin": 4, "Tun": 5, "Te": 6, "Ti": 7, "Tak": 8, "Dha": 9, "Dhin": 10, "Dhun": 11, "Ta": 2}
LEFT = {"Ge": 0, "Ge+": 1, "Ke": 3, "Ge-": 8, "Dha": 9, "Dhin": 10, "Dhun": 11}
FORCE = {"Dha": 0.82, "Dhin": 0.7, "Tin": 0.62, "Ta": 0.72, "Na": 0.7, "Ti": 0.5, "Te": 0.56, "Ge": 0.62, "Ge+": 0.72, "Ge-": 0.7, "Ke": 0.55, "Tun": 0.7}
THEKA = "Dha Dhin Dhin Dha Dha Dhin Dhin Dha Dha Tin Tin Ta Ta Dhin Dhin Dha".split()


def strike(right, left, start, length, bol, force=1.0):
    """One syllable; two joined by + are struck together."""
    for one in bol.split("+") if bol not in FORCE else [bol]:
        velocity = FORCE[one] * force
        if one in RIGHT:
            right.note(start, 0.9 * length, C + RIGHT[one], velocity)
        if one in LEFT:
            left.note(start, 0.9 * length, C + LEFT[one], velocity)


def play(right, left, start, step, bols, force=1.0, accent=None):
    """Syllables evenly spread; "-" is a silence. `accent`: what each is multiplied by, turning."""
    for i, bol in enumerate(bols.split() if isinstance(bols, str) else bols):
        if bol != "-":
            strike(right, left, start + i * step, step, bol, force * (accent[i % len(accent)] if accent else 1.0))
    return start + (i + 1) * step


def theka(right, left, start, cycles=1, force=0.8, step=1.0):
    """Teental, with the light strokes a hand cannot help between the beats."""
    for cycle in range(cycles):
        at = start + 16 * step * cycle
        for beat, bol in enumerate(THEKA):
            strike(right, left, at + beat * step, step, bol, force * (1.15 if beat == 0 else 1.05 if beat % 4 == 0 else 0.92))
            if beat in (3, 7, 15):
                strike(right, left, at + (beat + 0.5) * step, 0.5 * step, "Ge", 0.5 * force)
            if beat in (11, 13):
                strike(right, left, at + (beat + 0.5) * step, 0.25 * step, "Ti", 0.55 * force)
                strike(right, left, at + (beat + 0.75) * step, 0.25 * step, "Te", 0.5 * force)
    return start + 16 * step * cycles
