// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "style/bodies/BodyDrawings.h"

using namespace sketch;

void bodies::drawBell(BodySketch &s)
{
	const float r = 36.0f + 52.0f * s.pose.size, h = 48.0f + 24.0f * s.pose.size, foot = CY + 34.0f, swing = s.pose.energy * 6.0f * sway(s.pose, beat(s.pose) * 1.3f);
	// From a flat disc to a bell, as Shape says.
	const float tall = h * (0.25f + 0.75f * s.pose.shape);
	const auto side = [&](float v)
	{
		const float k = v * (r + swing);
		return std::vector<Spot>{{CX + k * 0.34f, foot - tall}, {CX + k * 0.48f, foot - tall * 0.8f}, {CX + k * 0.56f, foot - tall * 0.45f},
								  {CX + k * 0.72f, foot - tall * 0.16f}, {CX + k, foot}};
	};
	const auto left = side(-1.0f), right = side(1.0f);
	Path body;
	body.startNewSubPath(left.front());
	body.quadraticTo(CX, foot - tall - 18.0f, right.front().x, right.front().y);
	for (const auto &p : right)
		body.lineTo(p);
	body.quadraticTo(CX, foot + 16.0f, left.back().x, left.back().y);
	for (auto p = left.rbegin(); p != left.rend(); ++p)
		body.lineTo(*p);
	body.closeSubPath();
	s.fill(body, s.family == BodySketch::Family::Glass ? 0.38f : 0.85f);
	s.grain([&](float v) { return poly(side(v)); });
	s.line(body, 1.5f + 4.5f * s.pose.thickness, 1.0f);
	s.line(oval(CX, foot, r + swing, 7.0f), 1.5f, 0.5f);
	s.ear(CX - r + 2.0f * r * s.pose.listen, 26.0f, foot - tall - 12.0f, 2.0f * r);
	s.hold({CX + r, foot}, "size", 58.0f, "", 1.0f);
	s.hold({CX, foot - tall - 14.0f}, "", 1.0f, "shape", -60.0f);
	s.hold({CX - r, foot}, "", 1.0f, "thickness", -60.0f);
	s.hold({CX - r + 2.0f * r * s.pose.strike, foot + 18.0f}, "pos", 2.0f * r, "", 1.0f);
	s.play({{CX - r, foot}, {CX + r, foot}});
}
