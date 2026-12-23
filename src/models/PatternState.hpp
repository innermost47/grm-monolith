// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "models/PatternTiming.hpp"
#include "core/CoreConstants.hpp"
#include "models/StepState.hpp"

namespace instrument
{
	// One pattern: the steps of the four tracks, bar after bar.
	struct PatternState
	{
		std::atomic<PatternTiming> timing{};
		std::atomic<int> bars{1};
		using TrackSteps = std::array<StepState, SEQ_CAPACITY>;
		std::array<TrackSteps, SEQ_TRACKS> tracks;
		std::array<std::array<std::atomic<int>, SEQ_CURVES>, SEQ_TRACKS> curveTargets{}; // see StepCurves
	};
}
