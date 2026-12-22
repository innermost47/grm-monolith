// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "HeldDrawings.h"
#include <cmath>

namespace
{
	using Sketch = MusicianSketch;

	Sketch::Hands hands(const ui::MusicianPose &pose) { return {{164.0f, 346.0f - 8.0f * (1.0f - pose.energy)}, {276.0f, 346.0f - 10.0f * pose.energy}, {112.0f, 296.0f}, {328.0f, 296.0f}}; }

	void draw(Sketch::Brush &brush, const ui::MusicianPose &pose)
	{
		juce::Path top, front;
		top.addQuadrilateral(92.0f, 350.0f, 348.0f, 350.0f, 394.0f, 416.0f, 46.0f, 416.0f);
		front.addQuadrilateral(46.0f, 416.0f, 394.0f, 416.0f, 390.0f, 444.0f, 50.0f, 444.0f);
		brush.shaded(front, 0.42f, 0.2f);
		brush.shaded(top, 0.62f, 0.8f);
		brush.stroke({{46.0f, 417.0f}, {220.0f, 418.5f}, {394.0f, 417.0f}}, 5.0f, 0.98f);
		brush.stroke({{92.0f, 351.0f}, {220.0f, 349.0f}, {348.0f, 351.0f}}, 3.0f, 0.95f);
		for (int i = 0; i < 9; ++i)
		{
			const float u = static_cast<float>(i) / 8.0f, y = 357.0f + 53.0f * u, side = 44.0f * u, shake = pose.energy * 2.5f * (i % 2 == 0 ? 1.0f : -1.0f);
			brush.stroke({{98.0f - side, y}, {220.0f, y + shake}, {342.0f + side, y}}, 1.7f, 1.0f, 0.9f);
			juce::Path bridge;
			const float x = 150.0f + 130.0f * u;
			bridge.addTriangle(x - 5.0f, y + 4.0f, x + 5.0f, y + 4.0f, x, y - 5.0f);
			brush.shape(bridge, 0.15f);
		}
	}
}

const held::Drawing held::zither{ui::HeldInstrument::Zither, hands, draw, false};
