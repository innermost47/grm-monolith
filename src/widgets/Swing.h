// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cmath>
#include <JuceHeader.h>

// How much something is seen to move: as much as it sounds, then calming down. 0 still, 1 a strong stroke.
class Swing
{
public:
	static float follow(float before, float peak, double elapsedSeconds)
	{
		const float heard = juce::jlimit(0.0f, 1.0f, 1.0f - juce::Decibels::gainToDecibels(peak, FLOOR_DB) / FLOOR_DB);
		const float now = juce::jmax(heard, before * std::exp(-SETTLES * static_cast<float>(elapsedSeconds)));
		return now < STILL ? 0.0f : now;
	}

private:
	static constexpr float FLOOR_DB = -54.0f, SETTLES = 5.0f; // 1/s, how fast it calms down
	static constexpr float STILL = 0.004f;
};
