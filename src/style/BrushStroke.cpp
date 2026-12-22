// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "BrushStroke.h"
#include <cmath>

namespace
{
	constexpr float NIB_ANGLE = -0.7f;	  // rad, the way the nib is held (up to the right): a line along it is a hairline
	constexpr float HAIRLINE = 0.22f;	  // of the width of a full stroke
	constexpr float POINTED_OVER = 0.12f; // share of the line over which it lands, and leaves
	constexpr int SMOOTHED = 2;			  // neighbours on each side: a pen never changes its width at once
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
		raw[static_cast<std::size_t>(i)] = HAIRLINE + (1.0f - HAIRLINE) * std::abs(std::sin(std::atan2(way.y, way.x) - NIB_ANGLE));
	}
	for (int i = 0; i < count; ++i)
	{
		float sum = 0.0f;
		for (int k = -SMOOTHED; k <= SMOOTHED; ++k)
			sum += raw[static_cast<std::size_t>(juce::jlimit(0, count - 1, i + k))];
		const float along = static_cast<float>(i) / static_cast<float>(count - 1);
		const float ends = juce::jmin(1.0f, juce::jmin(along, 1.0f - along) / POINTED_OVER);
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
