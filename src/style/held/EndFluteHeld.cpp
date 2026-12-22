// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "HeldDrawings.h"
#include <cmath>

namespace
{
	using Sketch = MusicianSketch;

	Sketch::Hands hands(const ui::MusicianPose &pose) { const float finger = 2.0f * pose.energy; return {{206.0f, 226.0f + finger}, {240.0f, 272.0f - finger}, {118.0f, 304.0f}, {322.0f, 312.0f}}; }

	void draw(Sketch::Brush &brush, const ui::MusicianPose &)
	{
		juce::Path tube;
		tube.startNewSubPath(217.0f, 150.0f);
		tube.lineTo(230.0f, 150.0f);
		tube.lineTo(238.0f, 344.0f);
		tube.lineTo(216.0f, 344.0f);
		tube.closeSubPath();
		brush.shaded(tube, 0.95f, 0.6f);
		brush.stroke({{217.0f, 152.0f}, {216.0f, 250.0f}, {216.0f, 344.0f}}, 3.0f, 0.3f);
		for (int i = 0; i < 6; ++i)
		{
			juce::Path dot;
			dot.addEllipse(juce::Rectangle<float>(5.0f, 5.0f).withCentre({225.0f, 214.0f + 18.0f * static_cast<float>(i)}));
			brush.shape(dot, 0.05f);
		}
		brush.ring(juce::Rectangle<float>(22.0f, 8.0f).withCentre({227.0f, 344.0f}), 2.0f, 0.2f);
	}
}

const held::Drawing held::endFlute{ui::HeldInstrument::EndFlute, hands, draw, false};
