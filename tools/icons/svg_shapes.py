# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
"""Filled-outline SVG icons in the instrument's style: one path on a 256 x 256 view box.

The plugin reads each icon as an outline (juce::Drawable::getOutlineAsPath) and fills it: strokes would not show,
so every line is built as a filled capsule and every shape as a filled polygon. Sub-paths may overlap (non-zero
winding) but never cut holes: draw outlines, not shapes with holes.
"""
import math

VIEW_BOX = 256
STROKE = 14.0  # the width of the existing icons' lines
CIRCLE_STEPS = 16


class Icon:
    def __init__(self):
        self.paths = []

    def polygon(self, points):
        self.paths.append("M" + " L".join(f"{x:.1f},{y:.1f}" for x, y in points) + " Z")
        return self

    def rect(self, x, y, w, h):
        return self.polygon([(x, y), (x + w, y), (x + w, y + h), (x, y + h)])

    def circle(self, cx, cy, r, steps=CIRCLE_STEPS):
        return self.polygon([(cx + r * math.cos(2 * math.pi * i / steps), cy + r * math.sin(2 * math.pi * i / steps))
                             for i in range(steps)])

    def line(self, x0, y0, x1, y1, width=STROKE):
        """A segment with round caps, turning the same way as they do: where they overlap, two ways would cancel out."""
        dx, dy = x1 - x0, y1 - y0
        length = math.hypot(dx, dy)
        if length == 0.0:
            return self.circle(x0, y0, width / 2)
        nx, ny = -dy / length * width / 2, dx / length * width / 2
        self.polygon([(x0 - nx, y0 - ny), (x1 - nx, y1 - ny), (x1 + nx, y1 + ny), (x0 + nx, y0 + ny)])
        self.circle(x0, y0, width / 2)
        return self.circle(x1, y1, width / 2)

    def polyline(self, points, width=STROKE, closed=False):
        pts = list(points) + ([points[0]] if closed else [])
        for (x0, y0), (x1, y1) in zip(pts, pts[1:]):
            self.line(x0, y0, x1, y1, width)
        return self

    def frame(self, x, y, w, h, width=STROKE):
        return self.polyline([(x, y), (x + w, y), (x + w, y + h), (x, y + h)], width, closed=True)

    def wave(self, x0, x1, y, amplitude, periods, width=STROKE, steps=48):
        pts = [(x0 + (x1 - x0) * i / steps, y + amplitude * math.sin(2 * math.pi * periods * i / steps)) for i in range(steps + 1)]
        return self.polyline(pts, width)

    def svg(self):
        return f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {VIEW_BOX} {VIEW_BOX}"><path d="{" ".join(self.paths)}"/></svg>\n'
