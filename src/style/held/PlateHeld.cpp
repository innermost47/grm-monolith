// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "HeldDrawings.h"
#include <cmath>

namespace
{
	using Sketch = MusicianSketch;

	Sketch::Hands hands(const ui::MusicianPose &pose) { return {{146.0f + 16.0f * pose.energy, 314.0f}, {296.0f, 268.0f}, {98.0f, 306.0f}, {340.0f, 306.0f}}; }

	// A plate hung from the hand, struck with a mallet.
	void draw(Sketch::Brush &brush, const ui::MusicianPose &pose)
	{
		const float swing = 0.05f * pose.energy;
		const auto turn = juce::AffineTransform::rotation(swing, 240.0f, 262.0f);
		juce::Path sheet;
		sheet.addRoundedRectangle(182.0f, 286.0f, 116.0f, 126.0f, 6.0f);
		sheet.applyTransform(turn);
		brush.stroke({{202.0f, 290.0f}, {238.0f, 262.0f}, {278.0f, 290.0f}}, 3.0f, 0.9f);
		brush.shaded(sheet, 0.9f, 0.5f);
		brush.stroke({{184.0f, 290.0f}, {183.0f, 350.0f}, {184.0f, 408.0f}}, 4.0f, 1.0f);
		brush.stroke({{204.0f, 398.0f}, {230.0f, 350.0f}, {282.0f, 306.0f}}, 4.0f, 1.0f, 0.5f);
		const float x = 16.0f * pose.energy;
		brush.stroke({{132.0f + x, 300.0f}, {152.0f + x, 324.0f}, {174.0f + x, 344.0f}}, 5.0f, 0.95f);
		juce::Path mallet;
		mallet.addEllipse(juce::Rectangle<float>(22.0f, 22.0f).withCentre({174.0f + x, 346.0f}));
		brush.shape(mallet, 0.25f);
	}
}

const held::Drawing held::plate{ui::HeldInstrument::Plate, hands, draw, false};
