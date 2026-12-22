// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "HeldDrawings.h"
#include <cmath>

namespace
{
	using Sketch = MusicianSketch;

	float lift(const ui::MusicianPose &pose) { return 16.0f * pose.energy; }
	Sketch::Hands hands(const ui::MusicianPose &pose) { return {{112.0f, 372.0f}, {316.0f, 238.0f - lift(pose)}, {112.0f, 300.0f}, {344.0f, 300.0f}}; }

	void draw(Sketch::Brush &brush, const ui::MusicianPose &pose)
	{
		const juce::Point<float> centre(322.0f, 196.0f - lift(pose));
		brush.ring(juce::Rectangle<float>(84.0f, 84.0f).withCentre(centre), 8.0f, 0.62f);
		for (int i = 0; i < 9; ++i)
		{
			const float a = juce::MathConstants<float>::twoPi * (static_cast<float>(i) + 0.4f * pose.energy) / 9.0f;
			juce::Path one;
			one.addEllipse(juce::Rectangle<float>(15.0f, 15.0f).withCentre(centre + juce::Point<float>(std::cos(a), std::sin(a)) * 42.0f));
			brush.shape(one, 0.95f);
		}
	}
}

const held::Drawing held::shaker{ui::HeldInstrument::Shaker, hands, draw, false};
