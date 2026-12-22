// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "BodyDrawings.h"
#include <cmath>
#include "../../models/ModuleGeom.hpp"

using namespace sketch;

void bodies::drawTube(BodySketch &s)
{
	const bool cone = s.pose.geom == instrument::GEOM_CONE, closed = s.pose.geom == instrument::GEOM_CLOSED_TUBE;
	const float w = 90.0f + 140.0f * s.pose.size, x0 = CX - w / 2.0f, bore = 7.0f + 20.0f * s.pose.thickness, flare = 0.35f + 0.65f * s.pose.shape;
	const auto half = [&](float u) { return cone ? bore * (0.35f + 1.7f * flare * u) : bore; };
	const Ribbon wall([&](float u) { return Spot(x0 + w * u, CY); }, half);
	s.fill(wall.outline(), s.family == BodySketch::Family::Glass ? 0.25f : 0.5f);
	s.grain([&](float v) { return wall.inner(v); });
	// The air inside: each slice moves as the lowest resonance moves it.
	for (int j = 0; j < 9; ++j)
	{
		const float u = (j + 0.5f) / 9.0f, moving = closed ? std::sin(HALF_TURN * u * 0.5f) : std::cos(HALF_TURN * u);
		const float x = x0 + w * u + s.pose.energy * 9.0f * moving * sway(s.pose, beat(s.pose) * 0.8f), y = half(u) * 0.88f;
		Path slice;
		slice.startNewSubPath(x, CY - y);
		slice.quadraticTo(x + 7.0f, CY, x, CY + y);
		s.line(slice, 1.2f + 2.2f * s.pose.energy * std::abs(moving), 0.7f);
	}
	s.line(wall.inner(-1.0f), 2.6f, 1.0f);
	s.line(wall.inner(1.0f), 2.6f, 1.0f);
	s.line(closed ? segment({x0, CY - half(0.0f)}, {x0, CY + half(0.0f)}) : oval(x0, CY, half(0.0f) * 0.28f, half(0.0f)), 2.6f, 1.0f);
	s.line(oval(x0 + w, CY, half(1.0f) * 0.28f, half(1.0f)), 2.2f, 1.0f);
	const float x = x0 + w * s.pose.strike;
	s.ear(x0 + w * s.pose.listen, CY - half(s.pose.listen) - 24.0f, CY - half(s.pose.listen) + 2.0f, w);
	s.hold({x0 + w + 8.0f, CY}, "size", 75.0f, "", 1.0f);
	s.hold({CX, CY - half(0.5f) - 6.0f}, "", 1.0f, "thickness", -60.0f);
	s.hold({x, CY + half(s.pose.strike) + 14.0f}, "pos", w, "", 1.0f);
	if (cone)
		s.hold({x0 + w, CY + half(1.0f) + 6.0f}, "", 1.0f, "shape", 60.0f);
}
