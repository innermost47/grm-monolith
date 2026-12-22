// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "HeldDrawings.h"
#include <cmath>

namespace
{
	using Sketch = MusicianSketch;

	Sketch::Hands hands(const ui::MusicianPose &) { return {{168.0f, 262.0f}, {196.0f, 218.0f}, {112.0f, 306.0f}, {312.0f, 292.0f}}; }

	void draw(Sketch::Brush &brush, const ui::MusicianPose &)
	{
		// From the lips down to the ground, a little wider at its end.
		juce::Path tube;
		tube.startNewSubPath(211.0f, 147.0f);
		tube.lineTo(232.0f, 155.0f);
		tube.lineTo(130.0f, 446.0f);
		tube.lineTo(84.0f, 428.0f);
		tube.closeSubPath();
		brush.shaded(tube, 0.72f, 0.5f);
		brush.stroke({{211.0f, 148.0f}, {152.0f, 280.0f}, {85.0f, 428.0f}}, 5.0f, 0.95f);
		brush.stroke({{232.0f, 156.0f}, {184.0f, 296.0f}, {131.0f, 446.0f}}, 5.0f, 0.25f);
		brush.stroke({{218.0f, 170.0f}, {168.0f, 290.0f}, {112.0f, 424.0f}}, 3.0f, 0.35f, 0.7f);
		juce::Path end;
		end.addEllipse(juce::Rectangle<float>(50.0f, 24.0f).withCentre({107.0f, 437.0f}));
		end.applyTransform(juce::AffineTransform::rotation(0.36f, 107.0f, 437.0f));
		brush.shape(end, 0.04f);
		brush.stroke({{84.0f, 428.0f}, {96.0f, 446.0f}, {130.0f, 446.0f}}, 4.0f, 0.95f);
	}
}

const held::Drawing held::longTube{ui::HeldInstrument::LongTube, hands, draw, false};
