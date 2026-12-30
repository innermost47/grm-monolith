// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "style/bodies/TableVeins.h"
#include <algorithm>
#include <cmath>

using namespace sketch;

namespace
{
	constexpr float ASIDE = 0.09f;				// of half the table, where it stands the highest
	constexpr float STEP = 4.0f;				// px between two points of a line
	constexpr float WITHIN = 0.93f;				// of the table: up to the inlay along its rim
	constexpr float FINE = 0.3f, BROAD = 0.85f; // px, of half a vein
	constexpr float POINTED = 0.4f;				// of its breadth where it ends
	constexpr float UNEVEN = 0.7f;				// of the space between two veins, at most
	constexpr int RINGS = 7, SIDES = 72;
	constexpr float SCALE = 0.115f, LONGER = 1.5f; // of half the table: a scale is a lozenge, this much longer than it is wide
}

TableVeins::TableVeins(const InstrumentPlan &plan, float half, float stretch, const instrument::TableRelief &seen)
	: relief(seen), unit(half), free(InstrumentPlan::FREE * half * plan.length * stretch)
{
	auto shape = plan.outline(unit * WITHIN);
	shape.applyTransform(juce::AffineTransform::scale(1.0f, stretch));
	for (juce::PathFlatteningIterator i(shape); i.next();)
		edge.push_back({i.x2, i.y2});
}

float TableVeins::pushed(Spot at) const { return ASIDE * unit * relief.at(at.x / (InstrumentPlan::FREE * unit), at.y / free); }

std::vector<TableVeins::Span> TableVeins::inside(float across) const
{
	std::vector<float> met;
	for (std::size_t i = 0; i < edge.size(); ++i)
	{
		const auto a = edge[i], b = edge[(i + 1) % edge.size()];
		if ((a.x > across) != (b.x > across))
			met.push_back(a.y + (b.y - a.y) * (across - a.x) / (b.x - a.x));
	}
	std::sort(met.begin(), met.end());
	std::vector<Span> spans;
	for (std::size_t i = 0; i + 1 < met.size(); i += 2)
		spans.push_back({met[i], met[i + 1]});
	return spans;
}

Path TableVeins::wood(int count, float wander) const
{
	juce::Random tree(count);
	Path all;
	for (int v = 0; v < count; ++v)
	{
		const float place = -1.0f + 2.0f * (static_cast<float>(v) + 0.5f + UNEVEN * (tree.nextFloat() - 0.5f)) / static_cast<float>(count);
		const float breadth = tree.nextFloat(), half = FINE + (BROAD - FINE) * breadth * breadth;
		for (const auto &span : inside(place * unit))
		{
			const int steps = juce::jmax(2, juce::roundToInt((span.to - span.from) / STEP));
			std::vector<Spot> left, right;
			for (int i = 0; i <= steps; ++i)
			{
				const float u = static_cast<float>(i) / static_cast<float>(steps), y = span.from + (span.to - span.from) * u;
				// Two neighbours stray together: they never meet.
				const float strays = std::sin(2.3f * y / unit + 2.6f * place) + 0.5f * std::sin(4.9f * y / unit - 1.9f * place);
				const float x = place * unit + wander * unit * strays;
				const float wide = half * (POINTED + (1.0f - POINTED) * std::sin(HALF_TURN * u)), middle = x + pushed({x, y});
				left.push_back({middle - wide, y});
				right.push_back({middle + wide, y});
			}
			left.insert(left.end(), right.rbegin(), right.rend());
			all.addPath(poly(left, true));
		}
	}
	return all;
}

Path TableVeins::skin() const
{
	Path all;
	for (int ring = 1; ring <= RINGS; ++ring)
	{
		const float r = static_cast<float>(ring) / (RINGS + 0.6f);
		Path line;
		for (const float side : {-0.5f * FINE - 0.2f, 0.5f * FINE + 0.2f})
		{
			std::vector<Spot> points;
			for (int i = 0; i < SIDES; ++i)
			{
				const float a = TURN * static_cast<float>(i) / SIDES;
				const Spot way(std::cos(a), std::sin(a) * free / (InstrumentPlan::FREE * unit)), at = way * (r * InstrumentPlan::FREE * unit);
				const float length = way.getDistanceFromOrigin();
				points.push_back(at + way * ((pushed(at) + side) / length));
			}
			if (side > 0.0f)
				std::reverse(points.begin(), points.end());
			line.addPath(poly(points, true));
		}
		all.addPath(line);
	}
	return all;
}

Path TableVeins::ribbon(const std::function<Spot(float)> &at, float from, float to) const
{
	const int steps = juce::jmax(2, juce::roundToInt((to - from) / STEP));
	std::vector<Spot> left, right;
	for (int i = 0; i <= steps; ++i)
	{
		const float y = from + (to - from) * static_cast<float>(i) / static_cast<float>(steps);
		const auto still = at(y);
		const float middle = still.x + pushed(still);
		left.push_back({middle - 0.5f * FINE - 0.15f, still.y});
		right.push_back({middle + 0.5f * FINE + 0.15f, still.y});
	}
	left.insert(left.end(), right.rbegin(), right.rend());
	return poly(left, true);
}

Path TableVeins::scales() const
{
	Path all;
	const float wide = SCALE * unit, tall = free / unit * 2.0f * unit, slope = 1.0f / LONGER;
	for (const float lean : {-slope, slope})
		for (float start = -unit - tall; start < unit + tall; start += wide)
		{
			const auto line = [start, lean](float y) { return Spot(start + lean * y, y); };
			// The part of that line that lies on the table.
			bool within = false;
			float from = 0.0f;
			for (float y = -2.2f * unit; y <= 2.2f * unit; y += 0.5f * STEP)
			{
				const float x = line(y).x;
				const auto spans = std::abs(x) < unit ? inside(x) : std::vector<Span>{};
				const bool here = std::any_of(spans.begin(), spans.end(), [y](const Span &span) { return y > span.from && y < span.to; });
				if (here && !within)
					from = y;
				if (!here && within)
					all.addPath(ribbon(line, from, y));
				within = here;
			}
		}
	return all;
}
