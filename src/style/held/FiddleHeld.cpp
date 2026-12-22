// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "HeldDrawings.h"
#include <cmath>

namespace
{
	using Sketch = MusicianSketch;

	Sketch::Hands hands(const ui::MusicianPose &pose) { return {{124.0f - 14.0f * pose.energy, 300.0f}, {262.0f, 232.0f}, {96.0f, 330.0f}, {334.0f, 296.0f}}; }

	// Upright on the lap, as a sarangi or a kamancheh.
	void draw(Sketch::Brush &brush, const ui::MusicianPose &pose)
	{
		juce::Path neck;
		neck.addRoundedRectangle(236.0f, 196.0f, 16.0f, 130.0f, 6.0f);
		brush.shaded(neck, 0.72f, 0.5f);
		brush.shaded(Sketch::blob({{244.0f, 298.0f}, {276.0f, 312.0f}, {272.0f, 344.0f}, {284.0f, 376.0f}, {244.0f, 398.0f}, {204.0f, 376.0f}, {216.0f, 344.0f}, {212.0f, 312.0f}}), 0.8f, 0.4f);
		for (const float x : {240.0f, 244.0f, 248.0f})
			brush.stroke({{x, 206.0f}, {x + 1.5f * pose.energy, 290.0f}, {x, 372.0f}}, 1.7f, 1.0f);
		const float slide = -14.0f * pose.energy;
		brush.stroke({{110.0f + slide, 296.0f}, {210.0f + slide, 306.0f}, {330.0f + slide, 330.0f}}, 4.5f, 1.0f);
		brush.stroke({{112.0f + slide, 302.0f}, {210.0f + slide, 315.0f}, {328.0f + slide, 334.0f}}, 2.0f, 0.75f);
	}
}

const held::Drawing held::fiddle{ui::HeldInstrument::Fiddle, hands, draw, false};
