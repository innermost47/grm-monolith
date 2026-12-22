// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "CharacterDrawings.h"
#include <cmath>

// A circle written in one breath: its width is the air held, it closes on what sounds.
void character::drawEnso(MusicianSketch::Brush &brush, const ui::MusicianPose &pose)
{
	const float radius = 118.0f + 46.0f * juce::jlimit(0.0f, 1.0f, pose.air);
	const juce::Point<float> centre(220.0f, 428.0f - radius); // it rests on the ground
	const auto turn = [&](float width, float light, float alpha, float inset, float from, float length)
	{
		std::vector<juce::Point<float>> points;
		constexpr int COUNT = 22;
		for (int i = 0; i <= COUNT; ++i)
		{
			const float u = static_cast<float>(i) / COUNT, a = from + length * u;
			const float r = radius - inset + 5.0f * std::sin(2.0f * a + 0.6f);
			points.push_back(centre + juce::Point<float>(std::cos(a) * r, std::sin(a) * r));
		}
		brush.stroke(points, width, light, alpha);
	};
	const float closed = 5.0f + 1.15f * pose.energy;
	turn(46.0f, 0.5f, 1.0f, 0.0f, 1.9f, closed);
	turn(13.0f, 0.8f, 0.9f, -13.0f, 2.05f, closed * 0.9f);
	turn(7.0f, 0.2f, 0.8f, 11.0f, 2.2f, closed * 0.82f);
	for (int i = 1; i <= 3 && pose.energy > 0.02f; ++i)
		brush.ring(juce::Rectangle<float>(1.0f, 1.0f).withCentre(centre).expanded(radius * 0.24f * static_cast<float>(i) * (0.6f + 0.4f * pose.energy)), 2.0f, 0.8f, pose.energy * (0.9f - 0.2f * static_cast<float>(i)));
}
