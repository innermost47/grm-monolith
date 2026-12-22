// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "HeldDrawings.h"
#include <cmath>

namespace
{
	using Sketch = MusicianSketch;

	Sketch::Hands hands(const ui::MusicianPose &pose) { const float finger = 2.0f * pose.energy; return {{286.0f, 172.0f + finger}, {346.0f, 186.0f - finger}, {150.0f, 292.0f}, {344.0f, 290.0f}}; }

	void draw(Sketch::Brush &brush, const ui::MusicianPose &)
	{
		juce::Path tube;
		tube.addRoundedRectangle(196.0f, 150.0f, 214.0f, 13.0f, 6.0f);
		tube.applyTransform(juce::AffineTransform::rotation(0.15f, 206.0f, 156.0f));
		brush.shaded(tube, 0.95f, 0.55f);
		for (int i = 0; i < 6; ++i)
		{
			const juce::Point<float> hole(284.0f + 17.0f * static_cast<float>(i), 168.5f + 2.6f * static_cast<float>(i));
			juce::Path dot;
			dot.addEllipse(juce::Rectangle<float>(5.0f, 5.0f).withCentre(hole));
			brush.shape(dot, 0.05f);
		}
	}
}

const held::Drawing held::sideFlute{ui::HeldInstrument::SideFlute, hands, draw, false};
