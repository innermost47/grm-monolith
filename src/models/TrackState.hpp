// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <atomic>
#include "core/CoreConstants.hpp"
#include "models/StepState.hpp"

namespace instrument
{
	// One sequencer track: it plays its module, with that module's exciter.
	struct TrackState
	{
		std::array<StepState, SEQ_STEPS> steps;
		std::atomic<bool> mute{false};
		std::atomic<bool> solo{false}; // while any track is soloed, only soloed tracks play
	};
}
