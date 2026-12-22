// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/CoreConstants.hpp"
#include "models/LfoTarget.hpp"
#include <algorithm>

namespace instrument
{
	struct LipGesture
	{
		double vowel = LIPS_VOWEL_DEFAULT;
		double vowelAmount = LIPS_AMOUNT_DEFAULT;
		double mouth = LIPS_MOUTH_DEFAULT; // 0 small, 1 large
		double call = 0.0;
		double interval = LIPS_CALL_INTERVAL;
		bool toot = false;
		bool nose = false;
		bool didgeridoo = false;
		bool phonation = false;

		void modulate(int target, double amount)
		{
			if (target == LfoVowel)
				vowel = std::clamp(vowel + LFO_UNIT_DEPTH * amount, 0.0, 1.0);
			else if (target == LfoVowelAmount)
				vowelAmount = std::clamp(vowelAmount + LFO_UNIT_DEPTH * amount, 0.0, 1.0);
			else if (target == LfoMouth)
				mouth = std::clamp(mouth + LFO_UNIT_DEPTH * amount, 0.0, 1.0);
			else if (target == LfoCall)
				call = std::clamp(call + LFO_UNIT_DEPTH * amount, 0.0, 1.0);
			else if (target == LfoCallPitch)
				interval = std::clamp(interval + LFO_PITCH_DEPTH_SEMITONES * amount, -LIPS_CALL_MAX, LIPS_CALL_MAX);
			else if (target == LfoToot)
				toot = static_cast<double>(toot) + amount >= 0.5;
			else if (target == LfoNose)
				nose = static_cast<double>(nose) + amount >= 0.5;
		}
	};
}
