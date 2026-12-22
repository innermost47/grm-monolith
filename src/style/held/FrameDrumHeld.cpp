// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "HeldDrawings.h"
#include <cmath>

namespace
{
	using Sketch = MusicianSketch;

	Sketch::Hands hands(const ui::MusicianPose &pose) { return {{158.0f, 372.0f}, {288.0f + 12.0f * (1.0f - pose.energy), 300.0f}, {108.0f, 316.0f}, {342.0f, 312.0f}}; }

	void draw(Sketch::Brush &brush, const ui::MusicianPose &pose)
	{
		const auto disc = juce::Rectangle<float>(166.0f, 172.0f).withCentre({222.0f, 312.0f});
		juce::Path rim, head;
		rim.addEllipse(disc.translated(7.0f, 5.0f));
		head.addEllipse(disc);
		brush.shape(rim, 0.2f);
		brush.shaded(head, 0.92f, 0.62f);
		brush.ring(disc, 5.0f, 0.4f);
		brush.ring(disc.reduced(34.0f - 6.0f * pose.energy), 2.0f, 0.5f, 0.3f + 0.7f * pose.energy);
		for (int i = 0; i < 10; ++i) // its rings, hung inside the frame
		{
			const float a = juce::MathConstants<float>::twoPi * static_cast<float>(i) / 10.0f;
			brush.ring(juce::Rectangle<float>(8.0f, 8.0f).withCentre(disc.getCentre() + juce::Point<float>(std::cos(a) * 77.0f, std::sin(a) * 80.0f)), 1.8f, 0.15f);
		}
	}
}

const held::Drawing held::frameDrum{ui::HeldInstrument::FrameDrum, hands, draw, false};
