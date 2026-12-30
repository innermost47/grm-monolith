// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "style/SketchShapes.h"
#include <cmath>

namespace sketch
{
	Path poly(const std::vector<Spot> &points, bool closed)
	{
		Path p;
		for (std::size_t i = 0; i < points.size(); ++i)
			i == 0 ? p.startNewSubPath(points[i]) : p.lineTo(points[i]);
		if (closed)
			p.closeSubPath();
		return p;
	}

	Path oval(float cx, float cy, float rx, float ry, float bend, int lobes, float shift)
	{
		Path p;
		if (bend == 0.0f)
		{
			p.addEllipse(cx - rx, cy - ry, 2.0f * rx, 2.0f * ry);
			return p;
		}
		std::vector<Spot> points;
		constexpr int SIDES = 48;
		for (int i = 0; i < SIDES; ++i)
		{
			const float a = TURN * i / SIDES, k = 1.0f + bend * std::cos(lobes * a + shift);
			points.push_back({cx + std::cos(a) * rx * k, cy + std::sin(a) * ry * k});
		}
		return poly(points, true);
	}

	Path segment(Spot a, Spot b) { return poly({a, b}); }
	Path box(float x0, float y0, float x1, float y1) { Path p; p.addRectangle(juce::Rectangle<float>::leftTopRightBottom(x0, y0, x1, y1)); return p; }

	float beat(const ui::BodyPose &p) { return 3.0f + 4.0f * p.tension + 2.0f * (1.0f - p.size); }
	float sway(const ui::BodyPose &p, float speed, float shift) { return std::cos(static_cast<float>(std::fmod(p.time * speed, juce::MathConstants<double>::twoPi)) + shift); }
}
