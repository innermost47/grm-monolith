// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "CharacterDrawings.h"

// A paper lantern: the air fills it, what sounds lights it.
void character::drawLantern(MusicianSketch::Brush &brush, const ui::MusicianPose &pose)
{
	const float w = 96.0f + 44.0f * juce::jlimit(0.0f, 1.0f, pose.air), top = 128.0f, bottom = 396.0f, x = 220.0f;
	const auto oval = [&](float half) { return MusicianSketch::blob({{x - 0.4f * half, top}, {x + 0.4f * half, top}, {x + half, top + 88.0f}, {x + half, bottom - 88.0f}, {x + 0.4f * half, bottom}, {x - 0.4f * half, bottom}, {x - half, bottom - 88.0f}, {x - half, top + 88.0f}}); };
	for (int i = 3; i > 0 && pose.energy > 0.02f; --i)
		brush.shape(oval(w + 16.0f * static_cast<float>(i) * pose.energy), 0.75f, 0.1f * pose.energy);
	brush.stroke({{x, 40.0f}, {x + 2.0f, 80.0f}, {x, 118.0f}}, 5.0f, 0.6f);
	brush.shaded(oval(w), 0.36f + 0.5f * pose.energy, 0.18f + 0.6f * pose.energy);
	brush.shape(oval(w * 0.5f), 0.9f, 0.1f + 0.6f * pose.energy);
	for (int i = 1; i < 8; ++i) // its ribs
	{
		const float y = top + (bottom - top) * static_cast<float>(i) / 8.0f, u = 2.0f * static_cast<float>(i) / 8.0f - 1.0f;
		const float half = w * (1.03f - 0.42f * u * u * u * u);
		brush.stroke({{x - half, y - 4.0f}, {x, y + 9.0f}, {x + half, y - 4.0f}}, 4.0f, 0.75f, 0.8f);
	}
	for (const float y : {top - 4.0f, bottom})
	{
		juce::Path cap;
		cap.addRoundedRectangle(x - 0.42f * w, y - 5.0f, 0.84f * w, 15.0f, 5.0f);
		brush.shape(cap, 0.1f);
	}
	for (const float way : {-10.0f, 0.0f, 10.0f})
		brush.stroke({{x + 0.3f * way, bottom + 8.0f}, {x + 0.7f * way, bottom + 32.0f}, {x + way, bottom + 58.0f}}, 4.0f, 0.7f);
}
