// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "HeldDrawings.h"
#include <cmath>

namespace
{
	using Sketch = MusicianSketch;

	Sketch::Hands hands(const ui::MusicianPose &pose) { return {{160.0f, 336.0f - 14.0f * (1.0f - pose.energy)}, {280.0f, 340.0f - 8.0f * pose.energy}, {108.0f, 296.0f}, {332.0f, 296.0f}}; }

	void draw(Sketch::Brush &brush, const ui::MusicianPose &pose)
	{
		constexpr int BARS = 9;
		for (int i = 0; i < BARS; ++i)
		{
			const float x = 60.0f + 36.0f * static_cast<float>(i), tall = 46.0f - 2.6f * static_cast<float>(i), shake = i == 3 || i == 6 ? 2.0f * pose.energy : 0.0f;
			juce::Path one;
			one.addRoundedRectangle(x, 398.0f - tall * 0.5f - shake, 31.0f, tall, 4.0f);
			brush.shaded(one, 0.92f, 0.55f);
			brush.stroke({{x + 2.0f, 398.0f + tall * 0.5f - shake}, {x + 15.0f, 399.5f + tall * 0.5f - shake}, {x + 29.0f, 398.0f + tall * 0.5f - shake}}, 3.0f, 0.2f);
		}
		brush.stroke({{52.0f, 384.0f}, {220.0f, 386.0f}, {388.0f, 388.0f}}, 2.5f, 0.25f);
		brush.stroke({{52.0f, 412.0f}, {220.0f, 410.0f}, {388.0f, 408.0f}}, 2.5f, 0.25f);
		for (const auto &[hand, head] : {std::pair<juce::Point<float>, juce::Point<float>>{{160.0f, 336.0f - 14.0f * (1.0f - pose.energy)}, {184.0f, 382.0f - 22.0f * (1.0f - pose.energy)}},
										 {{280.0f, 340.0f - 8.0f * pose.energy}, {290.0f, 376.0f - 12.0f * pose.energy}}})
		{
			brush.stroke({hand, (hand + head) * 0.5f, head}, 4.0f, 0.95f);
			juce::Path ball;
			ball.addEllipse(juce::Rectangle<float>(15.0f, 15.0f).withCentre(head));
			brush.shape(ball, 0.85f);
		}
	}
}

const held::Drawing held::bars{ui::HeldInstrument::Bars, hands, draw, false};
