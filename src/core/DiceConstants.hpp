// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/CoreConstants.hpp"

// How intense the notes drawn at random are, and the wave that takes the tracks up and down.
namespace instrument::dice
{
	constexpr const char *INTENSITY_ID = "dice_intensity"; // of each module
	constexpr const char *FLOOR_ID = "dice_floor";		   // of each module: how low the wave takes it
	constexpr float USUAL_FLOOR = 0.15f;
	constexpr const char *WAVE_ID = "dice_wave";		   // throws of a wave
	constexpr float LEAST_WAVE = 2.0f, MOST_WAVE = 32.0f, USUAL_WAVE = 8.0f;

	// A wave rises slowly, comes down faster, and rests. Three of them go higher and higher, then it starts again.
	constexpr double CREST = 0.65, REST = 0.90; // of the wave
	constexpr double PEAKS[]{0.75, 0.90, 1.0};

	// Dice that throw by themselves, in bars.
	constexpr int EVERY[]{2, 4, 8, 16}, USUAL_EVERY = 4;
}
