// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/CoreConstants.hpp"
#include "models/StepState.hpp"

namespace instrument
{
	// One pattern: a bar of steps for each of the four tracks.
	struct PatternState
	{
		using TrackSteps = std::array<StepState, SEQ_STEPS>;
		std::array<TrackSteps, SEQ_TRACKS> tracks;
	};
}
