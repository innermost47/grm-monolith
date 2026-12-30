// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include <JuceHeader.h>
#include "models/bodies/BodyPose.hpp"

// The shapes that the drawings of the bodies are made of, on the sheet of BodySketch.
namespace sketch
{
	using juce::Path;
	using Spot = juce::Point<float>;

	constexpr float TURN = juce::MathConstants<float>::twoPi, HALF_TURN = juce::MathConstants<float>::pi;
	constexpr float CX = 135.0f, CY = 88.0f; // the middle of the sheet
	const juce::Colour BONE(0xffEDE8E0), MAPLE(0xffD9B98A), SHADE(0xff2A1810), POST(0xff8A6A48);

	Path poly(const std::vector<Spot> &points, bool closed = false);
	// An oval that a mode can bend: `lobes` waves of `bend` around it.
	Path oval(float cx, float cy, float rx, float ry, float bend = 0.0f, int lobes = 0, float shift = 0.0f);
	Path segment(Spot a, Spot b);
	Path box(float x0, float y0, float x1, float y1);

	float beat(const ui::BodyPose &pose);								 // rad/s, slowed down for the eye
	float sway(const ui::BodyPose &pose, float speed, float shift = 0.0f); // -1 to 1, now

	// A band around a line, `half` wide on each side.
	struct Ribbon
	{
		std::vector<Spot> spine, normal;
		std::vector<float> half;

		template <class Curve, class Half>
		Ribbon(Curve curve, Half width)
		{
			constexpr int POINTS = 40;
			for (int i = 0; i <= POINTS; ++i)
			{
				const float u = static_cast<float>(i) / POINTS;
				const Spot p = curve(u), d = curve(juce::jmin(1.0f, u + 0.01f)) - curve(juce::jmax(0.0f, u - 0.01f));
				const float length = juce::jmax(1e-4f, d.getDistanceFromOrigin());
				spine.push_back(p);
				normal.push_back({-d.y / length, d.x / length});
				half.push_back(width(u));
			}
		}
		std::vector<Spot> at(float side) const
		{
			std::vector<Spot> out;
			for (std::size_t i = 0; i < spine.size(); ++i)
				out.push_back(spine[i] + normal[i] * half[i] * side);
			return out;
		}
		Path inner(float side) const { return poly(at(side)); }
		Path outline() const
		{
			auto points = at(-1.0f);
			const auto back = at(1.0f);
			points.insert(points.end(), back.rbegin(), back.rend());
			return poly(points, true);
		}
		Path rung(float u) const
		{
			const auto i = static_cast<std::size_t>(std::lround(u * (spine.size() - 1)));
			return poly({spine[i] - normal[i] * half[i], spine[i] + normal[i] * half[i]});
		}
	};
}
