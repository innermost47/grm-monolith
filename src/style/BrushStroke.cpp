// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "style/BrushStroke.h"
#include <cmath>

namespace
{
	constexpr float NIB_ANGLE = -0.7f;	  // rad, the way the nib is held (up to the right): a line along it is a hairline
	constexpr float HAIRLINE = 0.22f;	  // of the width of a full stroke
	constexpr float POINTED_OVER = 0.12f, POINTED_MOST = 26.0f; // over which it lands, and leaves: a share of the line, px at most
	constexpr int SMOOTHED = 2;			  // neighbours on each side: a pen never changes its width at once
	constexpr float SPACING = 4.0f;		  // px between two points of a curve
	constexpr float LANDING = 0.16f, LEAVING = 0.22f; // of the width of a straight stroke
	constexpr float ROUND_ENDS = 0.5f;	  // of the width: how long the ends of a straight stroke take to open
	constexpr float DROP_EDGE = 0.025f, DROP_LONG = 1.03f;

	float nib(juce::Point<float> way) { return HAIRLINE + (1.0f - HAIRLINE) * std::abs(std::sin(std::atan2(way.y, way.x) - NIB_ANGLE)); }

	std::vector<juce::Point<float>> spread(const juce::Path &curve)
	{
		std::vector<juce::Point<float>> points;
		float carried = 0.0f; // px walked since the last point
		juce::PathFlatteningIterator walk(curve);
		while (walk.next())
		{
			const juce::Point<float> from(walk.x1, walk.y1), to(walk.x2, walk.y2);
			const float length = from.getDistanceFrom(to);
			if (points.empty())
				points.push_back(from);
			if (length <= 0.0f)
				continue;
			float at = SPACING - carried;
			for (; at <= length; at += SPACING)
				points.push_back(from + (to - from) * (at / length));
			carried = length - (at - SPACING);
		}
		if (!points.empty() && carried > 0.5f * SPACING)
			points.push_back(curve.getCurrentPosition());
		return points;
	}

	void trace(juce::Path &path, const std::vector<juce::Point<float>> &points)
	{
		for (std::size_t i = 0; i < points.size(); ++i)
			i == 0 ? path.startNewSubPath(points[i]) : path.lineTo(points[i]);
		path.closeSubPath();
	}
}

juce::Path BrushStroke::along(const std::vector<juce::Point<float>> &points, float width)
{
	juce::Path path;
	const int count = static_cast<int>(points.size());
	if (count < 3)
		return path;
	std::vector<juce::Point<float>> normals(points.size());
	std::vector<float> raw(points.size()), half(points.size());
	for (int i = 0; i < count; ++i)
	{
		const auto way = points[static_cast<std::size_t>(juce::jmin(count - 1, i + 1))] - points[static_cast<std::size_t>(juce::jmax(0, i - 1))];
		const float length = juce::jmax(1e-4f, way.getDistanceFromOrigin());
		normals[static_cast<std::size_t>(i)] = {-way.y / length, way.x / length};
		raw[static_cast<std::size_t>(i)] = nib(way);
	}
	float length = 0.0f;
	for (std::size_t i = 1; i < points.size(); ++i)
		length += points[i].getDistanceFrom(points[i - 1]);
	const float pointed = juce::jmin(POINTED_OVER, POINTED_MOST / juce::jmax(1.0f, length));
	for (int i = 0; i < count; ++i)
	{
		float sum = 0.0f;
		for (int k = -SMOOTHED; k <= SMOOTHED; ++k)
			sum += raw[static_cast<std::size_t>(juce::jlimit(0, count - 1, i + k))];
		const float along = static_cast<float>(i) / static_cast<float>(count - 1);
		const float ends = juce::jmin(1.0f, juce::jmin(along, 1.0f - along) / pointed);
		half[static_cast<std::size_t>(i)] = 0.5f * width * sum / (2 * SMOOTHED + 1) * std::sin(0.5f * juce::MathConstants<float>::pi * ends);
	}
	for (int i = 0; i < count; ++i)
	{
		const auto p = points[static_cast<std::size_t>(i)] + normals[static_cast<std::size_t>(i)] * half[static_cast<std::size_t>(i)];
		i == 0 ? path.startNewSubPath(p) : path.lineTo(p);
	}
	for (int i = count - 1; i >= 0; --i)
		path.lineTo(points[static_cast<std::size_t>(i)] - normals[static_cast<std::size_t>(i)] * half[static_cast<std::size_t>(i)]);
	path.closeSubPath();
	return path;
}

juce::Path BrushStroke::along(const juce::Path &curve, float width) { return along(spread(curve), width); }

juce::Path BrushStroke::around(const juce::Path &shape, float width)
{
	const auto points = spread(shape);
	juce::Path ring;
	const std::size_t count = points.size();
	if (count < 3)
		return ring;
	std::vector<juce::Point<float>> outer, inner;
	for (std::size_t i = 0; i < count; ++i)
	{
		const auto way = points[(i + SMOOTHED) % count] - points[(i + count - SMOOTHED) % count];
		const auto side = juce::Point<float>(-way.y, way.x) * (0.5f * width * nib(way) / juce::jmax(1e-4f, way.getDistanceFromOrigin()));
		outer.push_back(points[i] + side);
		inner.push_back(points[i] - side);
	}
	ring.setUsingNonZeroWinding(false);
	trace(ring, outer);
	trace(ring, inner);
	return ring;
}

juce::Path BrushStroke::line(juce::Point<float> from, juce::Point<float> to, float width) { return ribbon({from, to}, {width, width}); }

juce::Path BrushStroke::ribbon(const std::vector<juce::Point<float>> &centres, const std::vector<float> &widths)
{
	juce::Path path;
	const auto last = centres.size() - 1;
	float length = 0.0f;
	for (std::size_t i = 1; i <= last; ++i)
		length += centres[i].getDistanceFrom(centres[i - 1]);
	const float first = widths.front(), end = widths.back();
	if (length <= 0.0f || (first <= 0.0f && end <= 0.0f))
		return path;
	const float landing = juce::jmin(0.5f * length, ROUND_ENDS * first), leaving = juce::jmin(0.5f * length, ROUND_ENDS * end);
	std::vector<juce::Point<float>> there, back;
	const auto put = [&](float at)
	{
		const float along = at / length, place = along * static_cast<float>(last);
		const auto i = juce::jmin(last - 1, static_cast<std::size_t>(place));
		const float share = place - static_cast<float>(i);
		const auto way = centres[i + 1] - centres[i];
		const auto normal = juce::Point<float>(-way.y, way.x) / juce::jmax(1e-4f, way.getDistanceFromOrigin());
		const float width = widths[i] + share * (widths[i + 1] - widths[i]);
		const float open = juce::jmin(1.0f, juce::jmin(at / juce::jmax(1e-4f, landing), (length - at) / juce::jmax(1e-4f, leaving)));
		const float pressed = 1.0f + LANDING * std::exp(-at / (2.0f * juce::jmax(1e-4f, first))) - LEAVING * along * along;
		const float half = 0.5f * width / (1.0f + LANDING) * pressed * std::sqrt(open * (2.0f - open));
		there.push_back(centres[i] + way * share + normal * half);
		back.push_back(centres[i] + way * share - normal * half);
	};
	constexpr int ROUND = 4; // points of an end
	for (int i = 0; i < ROUND; ++i)
		put(landing * static_cast<float>(i * i) / (ROUND * ROUND));
	const int steps = juce::jmax(1, static_cast<int>(std::ceil((length - landing - leaving) / (2.0f * SPACING))));
	for (int i = 0; i <= steps; ++i)
		put(landing + (length - landing - leaving) * static_cast<float>(i) / static_cast<float>(steps));
	for (int i = ROUND - 1; i >= 0; --i)
		put(length - leaving * static_cast<float>(i * i) / (ROUND * ROUND));
	there.insert(there.end(), back.rbegin(), back.rend());
	trace(path, there);
	return path;
}

juce::Path BrushStroke::drop(juce::Point<float> centre, float radius, int seed)
{
	constexpr int POINTS = 28;
	const float lean = 0.9f * static_cast<float>(seed) - NIB_ANGLE;
	std::vector<juce::Point<float>> points;
	for (int i = 0; i < POINTS; ++i)
	{
		const float turn = static_cast<float>(i) / POINTS, angle = juce::MathConstants<float>::twoPi * turn;
		// Whole waves around it, so that it closes.
		const float hand = 0.6f * std::sin(2.0f * angle + static_cast<float>(seed)) + 0.4f * std::sin(3.0f * angle + 2.3f * static_cast<float>(seed));
		const float r = radius * (1.0f + DROP_EDGE * hand);
		points.push_back(juce::Point<float>(r * DROP_LONG * std::cos(angle), r / DROP_LONG * std::sin(angle)).rotatedAboutOrigin(lean) + centre);
	}
	juce::Path path;
	trace(path, points);
	return path;
}
