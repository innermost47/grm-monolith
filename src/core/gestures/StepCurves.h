// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>
#include "models/bodies/BodyModuleParams.hpp"
#include "models/gestures/LfoTarget.hpp"
#include "models/sequencer/StepTouch.hpp"

namespace instrument
{
	// The knobs a step's curves can move: those of the LFOs, and the damper. A curve goes from 0 to 1 and the knob
	// sets what 1 means, so a curve left at its default changes nothing.
	class StepCurves
	{
	public:
		static constexpr int DAMPER = LfoRateBase;
		static constexpr int TARGET_COUNT = DAMPER + 1; // 0 is no target

		static constexpr int DEFAULTS[SEQ_CURVES] = {DAMPER, LfoNone, LfoNone};

		// Strike point and hardness already have their own lane in every step.
		static bool offers(int target);
		// The parameter's name without its module; what a session saves, the numbers may move.
		static std::string suffix(int target);
		static int fromSuffix(const std::string &suffix);
		static void apply(const StepTouch &touch, BodyModuleParams &params);
	};
}
