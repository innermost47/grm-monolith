// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "HeldDrawings.h"
#include <cmath>

namespace
{
	using Sketch = MusicianSketch;

	Sketch::Hands hands(const ui::MusicianPose &pose) { return {{178.0f, 340.0f - 22.0f * (1.0f - pose.energy)}, {262.0f, 342.0f - 8.0f * pose.energy}, {116.0f, 296.0f}, {324.0f, 296.0f}}; }

	void draw(Sketch::Brush &brush, const ui::MusicianPose &pose)
	{
		juce::Path shell;
		shell.startNewSubPath(134.0f, 362.0f);
		shell.cubicTo(140.0f, 408.0f, 186.0f, 412.0f, 188.0f, 448.0f);
		shell.lineTo(252.0f, 448.0f);
		shell.cubicTo(254.0f, 412.0f, 300.0f, 408.0f, 306.0f, 362.0f);
		shell.closeSubPath();
		brush.shaded(shell, 0.5f, 0.22f);
		brush.stroke({{135.0f, 368.0f}, {152.0f, 404.0f}, {184.0f, 424.0f}, {188.0f, 448.0f}}, 5.0f, 0.9f);
		brush.stroke({{305.0f, 368.0f}, {288.0f, 404.0f}, {256.0f, 424.0f}, {252.0f, 448.0f}}, 5.0f, 0.4f);
		for (int i = 0; i < 6; ++i)
		{
			const float x = 150.0f + 28.0f * static_cast<float>(i);
			brush.stroke({{x, 386.0f}, {x + 13.0f, 402.0f}, {x + 26.0f, 388.0f}}, 2.2f, 0.75f);
		}
		juce::Path head;
		head.addEllipse(juce::Rectangle<float>(176.0f, 48.0f).withCentre({220.0f, 362.0f}));
		brush.shaded(head, 0.92f, 0.74f);
		brush.ring(juce::Rectangle<float>(176.0f, 48.0f).withCentre({220.0f, 362.0f}), 3.5f, 0.98f);
		for (int i = 1; i <= 2 && pose.energy > 0.02f; ++i)
			brush.ring(juce::Rectangle<float>(56.0f * static_cast<float>(i), 15.0f * static_cast<float>(i)).withCentre({220.0f, 362.0f + 3.0f * pose.energy}), 1.8f, 0.4f, pose.energy);
	}
}

const held::Drawing held::drum{ui::HeldInstrument::Drum, hands, draw, false};
