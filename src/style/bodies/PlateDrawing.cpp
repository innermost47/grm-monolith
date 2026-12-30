// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "style/bodies/BodyDrawings.h"

using namespace sketch;

void bodies::drawPlate(BodySketch &s)
{
	const float w = (56.0f + 54.0f * s.pose.size) * (1.0f + 0.3f * s.pose.shape), h = (28.0f + 20.0f * s.pose.size) * (1.0f - 0.35f * s.pose.shape) + 8.0f, back = 0.86f;
	const float thick = 3.0f + 9.0f * s.pose.thickness, swing = s.pose.energy * 5.0f * sway(s.pose, beat(s.pose));
	s.fill(box(CX - w, CY + h, CX + w, CY + h + thick), 0.9f, s.matter.darker(0.6f));
	const auto top = poly({{CX - w * back, CY - h}, {CX + w * back, CY - h}, {CX + w, CY + h}, {CX - w, CY + h}}, true);
	s.fill(top, s.family == BodySketch::Family::Glass ? 0.38f : 0.85f);
	s.grain([&](float v) { const float k = w * (back + (1.0f - back) * (v + 1.0f) / 2.0f); return segment({CX - k, CY + h * v}, {CX + k, CY + h * v}); });
	s.line(top, 2.2f, 1.0f);
	for (int j = 1; j <= 3; ++j)
		for (float half : {-1.0f, 1.0f})
			s.line(oval(CX + half * w * 0.45f, CY + swing * 0.4f, w * 0.13f * j, h * 0.26f * j, 0.2f * s.pose.energy * sway(s.pose, 2.0f, j + half) + 0.001f, 4, 0.8f), 1.2f, 0.65f);
	const float x = CX - w + 2.0f * w * s.pose.strike;
	s.line(segment({x, CY - 34.0f}, {x, CY - 5.0f}), 3.0f, 0.9f, BONE);
	s.ear(CX - w + 2.0f * w * s.pose.listen, 20.0f, CY - 12.0f, 2.0f * w);
	s.hold({CX + w, CY + h}, "size", 70.0f, "", 1.0f);
	s.hold({CX, CY + h + thick + 5.0f}, "", 1.0f, "thickness", 70.0f);
	s.hold({CX - w * back, CY - h}, "", 1.0f, "shape", -90.0f);
	s.hold({x, CY - 38.0f}, "pos", 2.0f * w, "", 1.0f);
	s.play({{CX - w, CY}, {CX + w, CY}});
}
