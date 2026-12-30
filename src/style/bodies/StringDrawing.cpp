// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "style/bodies/BodyDrawings.h"

using namespace sketch;

void bodies::drawString(BodySketch &s)
{
	const float w = 90.0f + 150.0f * s.pose.size, x0 = CX - w / 2.0f, swing = s.pose.energy * (7.0f - 4.0f * s.pose.tension);
	const float first = sway(s.pose, beat(s.pose) * 0.8f), third = sway(s.pose, beat(s.pose) * 1.3f);
	const auto shape = [&](float k) { return [=](float u) { return Spot(x0 + w * u, CY + swing * k * (std::sin(HALF_TURN * u) * first + 0.3f * std::sin(3.0f * HALF_TURN * u) * third)); }; };
	s.fill(box(x0 - 8.0f, CY - 16.0f, x0, CY + 16.0f), 0.9f, POST);
	s.fill(box(x0 + w, CY - 16.0f, x0 + w + 8.0f, CY + 16.0f), 0.9f, POST);
	for (float k : {-1.0f, -0.5f, 0.5f})
		s.line(Ribbon(shape(k), [](float) { return 1.0f; }).inner(0.0f), 1.2f, 0.4f);
	const float half = 1.2f + 5.0f * s.pose.thickness;
	const Ribbon wire(shape(1.0f), [half](float) { return half; });
	s.fill(wire.outline(), 1.0f);
	s.grain([&](float v) { return wire.inner(v); });
	s.line(wire.inner(0.0f), 1.4f, 0.8f);
	const auto touch = shape(1.0f)(s.pose.strike);
	s.line(segment({touch.x, CY - 34.0f}, {touch.x, touch.y - 8.0f}), 3.0f, 0.9f, BONE);
	s.ear(x0 + w * s.pose.listen, 58.0f, CY - 6.0f, w);
	// The wire cut through, as thick as it is.
	const float round = 5.0f + 11.0f * s.pose.thickness;
	const Spot cut(245.0f, 34.0f);
	s.line(segment({x0 + w * 0.92f, CY - 6.0f}, {cut.x - round * 0.5f, cut.y + round * 0.85f}), 1.0f, 0.35f, BONE);
	s.fill(oval(cut.x, cut.y, round, round), 1.0f);
	s.line(oval(cut.x - round * 0.3f, cut.y - round * 0.3f, round * 0.3f, round * 0.22f), 1.3f, 0.5f, juce::Colours::white);
	s.line(oval(cut.x, cut.y, round, round), 1.5f, 1.0f);
	s.hold({cut.x - round - 3.0f, cut.y}, "", 1.0f, "thickness", -90.0f);
	s.hold({x0 + w + 4.0f, CY}, "size", 75.0f, "", 1.0f);
	s.hold({touch.x, CY - 38.0f}, "pos", w, "", 1.0f);
	s.play({{x0, CY}, {x0 + w, CY}});
	s.hold({CX, CY + 34.0f}, "", 1.0f, "tension", 120.0f);
}
