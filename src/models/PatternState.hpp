// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "models/PatternTiming.hpp"
#include "core/CoreConstants.hpp"
#include "models/StepState.hpp"

namespace instrument
{
	// One pattern: the steps of each track, bar after bar, over as many bars as the track has.
	struct PatternState
	{
		PatternState()
		{
			for (auto &each : bars)
				each.store(1);
		}
		std::atomic<PatternTiming> timing{};
		using TrackSteps = std::array<StepState, SEQ_CAPACITY>;
		std::array<TrackSteps, SEQ_TRACKS> tracks;
		std::array<std::atomic<int>, SEQ_TRACKS> bars;
		std::array<std::array<std::atomic<int>, SEQ_CURVES>, SEQ_TRACKS> curveTargets{}; // see StepCurves
	};
}
