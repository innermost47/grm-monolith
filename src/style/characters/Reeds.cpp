// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "CharacterDrawings.h"

// Reeds in the wind of the player: the air stands them up, what sounds bends them.
void character::drawReeds(MusicianSketch::Brush &brush, const ui::MusicianPose &pose)
{
	constexpr int REEDS = 13;
	const float tall = 210.0f + 150.0f * juce::jlimit(0.0f, 1.0f, pose.air);
	for (int i = 0; i < REEDS; ++i)
	{
		const float u = static_cast<float>(i) / (REEDS - 1), away = 2.0f * u - 1.0f;
		const float height = tall * (0.62f + 0.38f * static_cast<float>((i * 7) % REEDS) / REEDS), lean = 34.0f * away + (60.0f + 60.0f * u) * pose.energy;
		const juce::Point<float> root(220.0f + 74.0f * away, 452.0f), tip(root.x + lean, 452.0f - height + 0.22f * lean);
		const juce::Point<float> middle(root.x + 0.28f * lean, 452.0f - 0.55f * height);
		const float light = 0.3f + 0.5f * static_cast<float>((i * 5) % REEDS) / REEDS;
		brush.stroke({root, middle, tip}, 9.0f, light);
		if (i % 3 == 1) // some carry an ear
			brush.stroke({tip + juce::Point<float>(-3.0f, 34.0f), tip + juce::Point<float>(2.0f, 14.0f), tip}, 19.0f, 0.85f);
	}
	brush.stroke({{120.0f, 454.0f}, {220.0f, 460.0f}, {322.0f, 453.0f}}, 8.0f, 0.35f);
}
