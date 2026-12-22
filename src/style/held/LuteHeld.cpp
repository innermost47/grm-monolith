// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "HeldDrawings.h"
#include <cmath>

namespace
{
	using Sketch = MusicianSketch;

	Sketch::Hands hands(const ui::MusicianPose &pose) { return {{180.0f, 322.0f + 10.0f * pose.energy}, {330.0f, 232.0f}, {104.0f, 306.0f}, {350.0f, 300.0f}}; }

	void draw(Sketch::Brush &brush, const ui::MusicianPose &pose)
	{
		const auto turn = juce::AffineTransform::rotation(-0.5f, 176.0f, 326.0f);
		const auto turned = [&turn](std::vector<juce::Point<float>> points) { for (auto &p : points) p = p.transformedBy(turn); return points; };
		juce::Path neck;
		neck.addRoundedRectangle(210.0f, 317.0f, 212.0f, 18.0f, 4.0f);
		neck.addRoundedRectangle(404.0f, 311.0f, 34.0f, 30.0f, 8.0f);
		neck.applyTransform(turn);
		brush.shaded(neck, 0.66f, 0.45f);
		auto body = Sketch::blob({{102.0f, 326.0f}, {116.0f, 284.0f}, {164.0f, 270.0f}, {212.0f, 296.0f}, {232.0f, 326.0f}, {212.0f, 356.0f}, {164.0f, 382.0f}, {116.0f, 368.0f}});
		body.applyTransform(turn);
		brush.shaded(body, 0.78f, 0.42f);
		brush.stroke(turned({{104.0f, 340.0f}, {116.0f, 284.0f}, {164.0f, 270.0f}, {214.0f, 298.0f}, {230.0f, 318.0f}}), 5.0f, 0.95f);
		for (int i = 0; i < 4; ++i)
		{
			const float y = 320.0f + 4.0f * static_cast<float>(i), shake = pose.energy * 3.0f * (i % 2 == 0 ? 1.0f : -1.0f);
			brush.stroke(turned({{128.0f, y}, {240.0f, y + shake}, {420.0f, y}}), 1.8f, 1.0f);
		}
		for (int i = 0; i < 9; ++i)
			brush.stroke(turned({{246.0f + 17.0f * static_cast<float>(i), 317.0f}, {246.5f + 17.0f * static_cast<float>(i), 326.0f}, {246.0f + 17.0f * static_cast<float>(i), 335.0f}}), 1.8f, 0.2f);
	}
}

const held::Drawing held::lute{ui::HeldInstrument::Lute, hands, draw, false};
