// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/engine/CoreConstants.hpp"
#include "models/gestures/LfoTarget.hpp"
#include <algorithm>

namespace instrument
{
	// What someone who buzzes does besides holding a mouth (MouthGesture): the voice they sing into it, how far above the
	// drone (semitones), the lips jumping to the next resonance, a breath through the nose, the
	// lips shut on a P that bursts when they let go.
	struct LipGesture
	{
		double call = 0.0;
		double interval = LIPS_CALL_INTERVAL;
		bool toot = false;
		bool nose = false;
		bool shut = false;
		int wheel = 0;				// what the modulation wheel moves (lipwheels)
		bool wheelTightens = false; // the pitch wheel tightens or slackens them, instead of bending tube and lips together

		void modulate(int target, double amount)
		{
			if (target == LfoCall)
				call = std::clamp(call + LFO_UNIT_DEPTH * amount, 0.0, 1.0);
			else if (target == LfoCallPitch)
				interval = std::clamp(interval + LFO_PITCH_DEPTH_SEMITONES * amount, -LIPS_CALL_MAX, LIPS_CRY_MAX);
			else if (target == LfoToot)
				toot = static_cast<double>(toot) + amount >= 0.5;
			else if (target == LfoNose)
				nose = static_cast<double>(nose) + amount >= 0.5;
			else if (target == LfoShut)
				shut = static_cast<double>(shut) + amount >= 0.5;
		}
	};
}
