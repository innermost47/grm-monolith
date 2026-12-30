# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
"""Solves the walls of a man's mouth and the gestures behind his vowels (src/core/player/MouthAnatomy.hpp).

The five measured airways in VocalAnatomy.hpp (Story 2008) belong to one man: same palate, same throat, same tongue. What
differs is the place of the jaw, the tongue, the lips and the larynx. The fit finds the walls they share and the gesture
of each vowel, under three laws: the jaw turns on a hinge, the tongue keeps its volume, the lower lip rides on the jaw.

Usage: python tools/voice/mouth_fit.py
"""
import os
import re

import numpy as np
from scipy.linalg import eigh_tridiagonal
from scipy.optimize import least_squares

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
N = 44
VOWELS = ["father", "bet", "beet", "bought", "boot"]
LENGTH = 17.2  # cm, glottis to lips, larynx at rest
LARYNX_TUBE, LIPS = 6.0, 41.0  # sections: where the tongue starts, where the lips do
PHARYNX = 22.0  # sections, the part that a sinking larynx stretches
SECTION = LENGTH / N
FLOOR, CORNER = 0.12, 0.02  # cm, cm^2: a tongue pressed on the palate leaves a groove
RHO, C, WALL_MASS = 1.14, 350.0, 15.0


def measured():
    with open(os.path.join(ROOT, "src", "core", "player", "voice", "VocalAnatomy.hpp"), encoding="utf-8") as f:
        text = f.read()
    block = text[text.index("MAN[VOWELS]"):text.index("// A woman's against")]
    steps = [float(x) for x in re.findall(r"\{(0\.00\d+),", block)]
    areas = [np.array([float(v) for v in m.split(",")]) for m in re.findall(r"\{((?:\s*[\d.]+,\s*){43}[\d.]+)\}", block)]
    return steps, areas


def resonances(area, step, count=4):
    """The same air as AirwayAcoustics.cpp."""
    a = area * 1e-4
    compliance = a * step / (RHO * C * C)
    k = 2.0 * np.sqrt(np.pi * a) * step / WALL_MASS
    inertance = 0.5 * RHO * step * (1 / a[:-1] + 1 / a[1:])
    k[:-1] += 1 / inertance
    k[1:] += 1 / inertance
    k[-1] += a[-1] / (RHO * (0.5 * step + 8 * np.sqrt(a[-1] / np.pi) / (3 * np.pi)))
    s = np.sqrt(compliance)
    w = eigh_tridiagonal(k / compliance, -1 / inertance / (s[:-1] * s[1:]), select="i", select_range=(0, count - 1), eigvals_only=True)
    return np.sqrt(np.maximum(w, 0.0)) / (2 * np.pi)


def tongue(place, back, front):
    u = np.arange(N) + 0.5
    x = u - place
    hump = np.exp(-np.where(x < 0, x / back, x / front) ** 2)
    held = np.clip((u - LARYNX_TUBE) / 3, 0, 1) * np.clip((LIPS - u) / 2, 0, 1)
    hump = hump * held
    return hump - held * hump.sum() / held.sum()  # what rises here is taken elsewhere


def widths(walls, common, gesture):
    hinge, back, front = common
    jaw, place, height, lips, _ = gesture
    u = np.arange(N) + 0.5
    d = walls + jaw * np.clip((u - hinge) / (LIPS - hinge), 0, None) - height * tongue(place, back, front)
    t = np.clip((u - LIPS + 1.5) / 2.5, 0, 1)
    d = d * (1 - t) + t * (lips + jaw)
    return FLOOR + 0.5 * ((d - FLOOR) + np.sqrt((d - FLOOR) ** 2 + CORNER))


def airway(walls, common, gesture):
    """Forty-four equal tubes, the pharynx longer by what the larynx has sunk."""
    d = widths(walls, common, gesture)
    sunk = gesture[4]
    step = (LENGTH + sunk) / N
    x = (np.arange(N) + 0.5) * step
    throat = PHARYNX * SECTION
    place = np.where(x < throat + sunk, x / (throat + sunk) * PHARYNX, (x - sunk) / SECTION) - 0.5
    d = np.interp(place, np.arange(N), d)
    return np.pi / 4 * d * d, step * 0.01


def main():
    steps, areas = measured()
    targets = [resonances(a, s) for a, s in zip(areas, steps)]
    sunk = [100 * s * N - LENGTH for s in steps]  # the measured lengths, not a guess
    first = np.array([[1.2, 18, 2, 1.2], [0.4, 30, 0.4, 1.0], [0.4, 35, 2.4, 0.5], [0.8, 19, 2.4, 0.4], [0.6, 28, 2.4, -0.1]])

    def split(p):
        g = p[N + 3:].reshape(5, 4)
        return p[:N], p[N:N + 3], [np.append(g[i], sunk[i]) for i in range(5)]

    def error(p):
        walls, common, gestures = split(p)
        parts = [np.diff(walls, 2), 0.05 * (p[N + 3:] - first.ravel()) / np.tile([0.3, 10, 1, 1], 5)]
        for i in range(5):
            area, step = airway(walls, common, gestures[i])
            parts += [0.6 * np.log(area / areas[i]), 12 * np.array([1, 1, 0.6, 0.3]) * np.log(resonances(area, step) / targets[i])]
        return np.concatenate(parts)

    start = np.concatenate([np.mean([2 * np.sqrt(a / np.pi) for a in areas], 0), [12, 9, 7], first.ravel()])
    low = np.concatenate([np.full(N, 0.2), [6, 2, 2], np.tile([-0.3, 8, -0.5, -1.5], 5)])
    high = np.concatenate([np.full(N, 5.0), [28, 16, 16], np.tile([3.5, 40, 4, 3], 5)])
    walls, common, gestures = split(least_squares(error, start, bounds=(low, high), max_nfev=200).x)
    print("WALLS", ", ".join(f"{w:.2f}" for w in walls))
    print("hinge, tongue back, front", np.round(common, 2))
    for name, gesture, target, area in zip(VOWELS, gestures, targets, areas):
        shape, step = airway(walls, common, gesture)
        print(f"{name:7s} jaw {gesture[0]:.2f} place {gesture[1]:.1f} height {gesture[2]:.2f} lips {gesture[3]:.2f} sunk {gesture[4]:.2f}  "
              f"{np.round(resonances(shape, step))} measured {np.round(target)}  log area rms {np.sqrt(np.mean(np.log(shape / area) ** 2)):.2f}")
    np.save(os.environ["MOUTH_SAVE"], np.concatenate([walls, common, np.ravel(gestures)])) if "MOUTH_SAVE" in os.environ else None
    for jaw in (1.2, 2, 3, 4):
        for lips in (1.2, 2.0):
            shape, step = airway(walls, common, [jaw, gestures[0][1], gestures[0][2], lips, -2.0])
            print(f"singing high: jaw {jaw} lips {lips} larynx up: {np.round(resonances(shape, step))}")


if __name__ == "__main__":
    main()
