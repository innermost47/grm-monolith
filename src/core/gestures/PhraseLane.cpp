// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/gestures/PhraseLane.h"
#include "core/modules/ParameterRegistry.h"
#include "core/winds/BreathKnobs.hpp"

namespace instrument
{
	std::string PhraseLane::id(int lane)
	{
		return !hasCurve(lane) ? "" : lane == BREATH_LANE ? BREATH : lane == LIPS_LANE ? flutes::LIPS_ID : ParameterRegistry::lfoTargetSuffix(lane);
	}
}
