// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <vector>
#include "models/sequencer/StepValues.hpp"

namespace instrument
{
	// Steps taken out of a track, with the knobs their curves were for.
	struct StepClip
	{
		std::vector<StepValues> steps;
		std::array<int, SEQ_CURVES> targets{};
		bool empty() const { return steps.empty(); }
	};
}
