// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "CharacterDrawings.h"

// Pebbles one on the other: the air lifts them, what sounds sets them apart.
void character::drawStones(MusicianSketch::Brush &brush, const ui::MusicianPose &pose)
{
	struct Stone { float x, wide, tall, light; };
	constexpr Stone STONES[] = {{216.0f, 250.0f, 84.0f, 0.4f}, {232.0f, 190.0f, 72.0f, 0.6f}, {208.0f, 140.0f, 60.0f, 0.36f}, {226.0f, 94.0f, 50.0f, 0.72f}, {216.0f, 56.0f, 36.0f, 0.5f}};
	const float lift = 3.0f + 12.0f * juce::jlimit(0.0f, 1.0f, pose.air);
	float ground = 452.0f;
	int i = 0;
	for (const auto &s : STONES)
	{
		const float push = (i % 2 == 0 ? -1.0f : 1.0f) * 16.0f * pose.energy * static_cast<float>(i) / 4.0f;
		const float x = s.x + push, y = ground - 0.5f * s.tall, w = 0.5f * s.wide, h = 0.5f * s.tall;
		brush.shaded(MusicianSketch::blob({{x - w, y + 0.12f * h}, {x - 0.72f * w, y - 0.72f * h}, {x + 0.06f * w, y - h}, {x + 0.76f * w, y - 0.62f * h}, {x + w, y + 0.1f * h}, {x + 0.62f * w, y + 0.84f * h}, {x - 0.1f * w, y + h}, {x - 0.74f * w, y + 0.78f * h}}),
					 s.light + 0.25f, s.light - 0.3f);
		brush.stroke({{x - 0.76f * w, y - 0.3f * h}, {x - 0.2f * w, y - 0.68f * h}, {x + 0.5f * w, y - 0.5f * h}}, 5.0f, 0.95f, 0.7f);
		ground -= s.tall + lift;
		++i;
	}
}
