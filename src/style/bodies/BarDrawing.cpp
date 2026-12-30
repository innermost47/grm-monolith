// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "style/bodies/BodyDrawings.h"

using namespace sketch;

void bodies::drawBar(BodySketch &s)
{
	const float w = 80.0f + 150.0f * s.pose.size, x0 = CX - w / 2.0f, half = 5.0f + 17.0f * s.pose.thickness, swing = s.pose.energy * 7.0f * sway(s.pose, beat(s.pose) + 2.0f);
	const Ribbon bar([&](float u) { return Spot(x0 + w * u, CY - swing * std::cos(TURN * u)); }, [&](float) { return half; });
	s.fill(bar.outline(), s.family == BodySketch::Family::Glass ? 0.38f : 0.85f);
	s.grain([&](float v) { return bar.inner(v); });
	s.line(bar.outline(), 2.2f, 1.0f);
	for (float u : {0.224f, 0.776f}) // the still points of its first mode, where it is held
		s.line(bar.rung(u), 2.0f, 0.5f);
	const float x = x0 + w * s.pose.strike;
	s.line(segment({x, CY - half - 34.0f}, {x, CY - half - 6.0f}), 3.0f, 0.9f, BONE);
	s.ear(x0 + w * s.pose.listen, 38.0f, CY - half - 2.0f, w);
	s.hold({x0 + w, CY}, "size", 75.0f, "", 1.0f);
	s.hold({CX, CY + half + 7.0f}, "", 1.0f, "thickness", 60.0f);
	s.hold({x, CY - half - 38.0f}, "pos", w, "", 1.0f);
	s.play({{x0, CY}, {x0 + w, CY}});
}
