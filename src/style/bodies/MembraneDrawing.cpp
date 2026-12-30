// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "style/bodies/BodyDrawings.h"

using namespace sketch;

void bodies::drawMembrane(BodySketch &s)
{
	const float rx = 46.0f + 72.0f * s.pose.size, ry = rx * 0.4f, top = CY - 18.0f, swing = s.pose.energy * 14.0f, depth = 44.0f;
	Path shell;
	shell.startNewSubPath(CX - rx, top);
	shell.lineTo(CX - rx * 0.72f, top + depth);
	shell.quadraticTo(CX, top + depth + ry * 0.9f, CX + rx * 0.72f, top + depth);
	shell.lineTo(CX + rx, top);
	shell.closeSubPath();
	s.fill(shell, 0.9f, juce::Colour(0xff5A3A26));
	Path hoop;
	hoop.startNewSubPath(CX - rx, top + 15.0f);
	hoop.quadraticTo(CX, top + 15.0f + ry * 1.95f, CX + rx, top + 15.0f);
	s.line(hoop, 2.0f, 0.5f);
	s.fill(oval(CX, top, rx, ry), s.family == BodySketch::Family::Glass ? 0.38f : 0.85f);
	const float move = sway(s.pose, beat(s.pose));
	for (int j = 1; j <= 5; ++j)
	{
		const float u = j / 5.6f;
		s.line(oval(CX, top + (1.0f - u * u) * swing * move, rx * u, ry * u, 0.06f * s.pose.energy * sway(s.pose, 4.0f, static_cast<float>(j)) * (1.0f - u), 2),
			1.1f + 1.1f * s.pose.thickness, 0.5f);
	}
	s.line(oval(CX, top, rx, ry), 2.0f + 3.0f * s.pose.thickness, 1.0f);
	// Both points are a distance from the centre: the stick is on one side, the ear on the other.
	const float x = CX + rx * s.pose.strike;
	s.line(segment({x + 14.0f, top - 38.0f}, {x, top - 5.0f}), 3.0f, 0.9f, BONE);
	s.ear(CX - rx * s.pose.listen, 24.0f, top - 4.0f, -rx);
	s.hold({CX + rx, top}, "size", 72.0f, "", 1.0f);
	s.hold({CX, top + ry + 5.0f}, "", 1.0f, "tension", -80.0f);
	s.hold({x + 14.0f, top - 41.0f}, "pos", rx, "", 1.0f);
	s.play({{CX, top}, {CX + rx, top}, ui::TouchLine::On::Body, 0, ry / rx});
}
