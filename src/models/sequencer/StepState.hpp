// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <atomic>
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	// One step of a track. A slide ties the step to the next one: the note is not released, the next one glides in
	// without a new attack (only meaningful on a gated step).
	struct StepState
	{
		std::atomic<bool> gate{false};
		std::atomic<bool> hold{false};
		std::atomic<bool> slide{false};
		std::atomic<float> velocity{SEQ_DEFAULT_VELOCITY};
		std::atomic<int> note{60};
		std::atomic<float> strikeZone{SEQ_ARTICULATION_INHERIT}; // the travel of the Strike Point, a drum goes SEQ_ZONE_BEYOND; inherit module control
		std::atomic<float> hardness{SEQ_ARTICULATION_INHERIT}; // fraction of module Hardness maximum; inherit velocity response
		std::array<std::atomic<float>, SEQ_CURVES> curves{SEQ_CURVE_DEFAULT, SEQ_CURVE_DEFAULT, SEQ_CURVE_DEFAULT}; // shares of the track's curve knobs
	};
}
