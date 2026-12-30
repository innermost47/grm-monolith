// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/gestures/StepCurves.h"
#include "core/gestures/GestureTargets.h"
#include "core/modules/ParameterRegistry.h"

namespace instrument
{
	bool StepCurves::offers(int target)
	{
		return target > LfoNone && target < TARGET_COUNT && target != LfoPosition && target != LfoHardness;
	}

	std::string StepCurves::suffix(int target)
	{
		return target == DAMPER ? "release" : ParameterRegistry::lfoTargetSuffix(target);
	}

	int StepCurves::fromSuffix(const std::string &name)
	{
		for (int t = LfoNone + 1; t < TARGET_COUNT; ++t)
			if (offers(t) && suffix(t) == name)
				return t;
		return LfoNone;
	}

	void StepCurves::apply(const StepTouch &touch, BodyModuleParams &params)
	{
		for (const auto &knob : touch.knobs)
		{
			if (knob.share >= SEQ_CURVE_DEFAULT || !offers(knob.target))
				continue;
			if (knob.target == DAMPER)
				params.release *= knob.share;
			else
				GestureTargets::scale(knob.target, knob.share, params);
		}
	}
}
