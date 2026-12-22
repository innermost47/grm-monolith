// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "HeldDrawings.h"
#include <cmath>

namespace
{
	using Sketch = MusicianSketch;

	Sketch::Hands hands(const ui::MusicianPose &pose) { return {{162.0f + 12.0f * pose.energy, 336.0f}, {262.0f, 360.0f}, {106.0f, 304.0f}, {326.0f, 306.0f}}; }

	// A bowl resting on the lap, struck with a mallet.
	void draw(Sketch::Brush &brush, const ui::MusicianPose &pose)
	{
		juce::Path bowl;
		bowl.startNewSubPath(172.0f, 352.0f);
		bowl.cubicTo(174.0f, 418.0f, 206.0f, 428.0f, 238.0f, 428.0f);
		bowl.cubicTo(270.0f, 428.0f, 302.0f, 418.0f, 304.0f, 352.0f);
		bowl.closeSubPath();
		brush.shaded(bowl, 0.86f, 0.36f);
		const auto lip = juce::Rectangle<float>(132.0f + 4.0f * pose.energy, 30.0f).withCentre({238.0f, 352.0f});
		juce::Path inside;
		inside.addEllipse(lip);
		brush.shape(inside, 0.12f);
		brush.ring(lip, 4.0f, 1.0f);
		brush.stroke({{186.0f, 376.0f}, {196.0f, 406.0f}, {216.0f, 420.0f}}, 5.0f, 1.0f, 0.8f);
		const float x = 12.0f * pose.energy;
		brush.stroke({{112.0f + x, 318.0f}, {140.0f + x, 330.0f}, {168.0f + x, 344.0f}}, 5.0f, 0.95f);
		juce::Path mallet;
		mallet.addEllipse(juce::Rectangle<float>(18.0f, 18.0f).withCentre({168.0f + x, 346.0f}));
		brush.shape(mallet, 0.3f);
	}
}

const held::Drawing held::bell{ui::HeldInstrument::Bell, hands, draw, false};
