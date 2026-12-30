// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <cmath>
#include "core/feel/FeelConstants.hpp"

namespace instrument
{
	// Input calibration belongs to the microphone, upstream of the players.
	// The graph and the ear use the same transfer. A unity curve preserves dynamics.
	struct FeelInput
	{
		static float amplitude(float db) { return std::pow(10.0f, db / 20.0f); }

		float gain = 1.0f, threshold = amplitude(feel::THRESHOLD_DB), curve = 1.0f, tone = feel::TONE_SHARE;

		// Faithful to soft and medium playing, then it leans under the ceiling: an accent always has somewhere to go.
		// Colour moves the odds of the effort, so it neither wakes a silence nor flattens the top.
		float effort(float peak, float colour = 0.0f) const
		{
			if (peak <= threshold)
				return 0.0f;
			const float x = gain * (peak - threshold) / (1.0f - threshold);
			const float bent = x / std::pow(1.0f + std::pow(x, feel::SHOULDER), 1.0f / feel::SHOULDER);
			const float level = curve == 1.0f ? bent : std::pow(bent, curve);
			const float odds = std::exp(tone * colour * feel::COLOUR_DEPTH);
			return level * odds / (1.0f - level + level * odds);
		}
	};
}
