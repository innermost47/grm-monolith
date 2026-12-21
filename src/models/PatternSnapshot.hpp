// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "models/PatternTiming.hpp"
#include <optional>
#include "core/CoreConstants.hpp"
#include "models/PatternSound.hpp"
#include "models/StepValues.hpp"

namespace instrument
{
	// A pattern copied out of the shared state, its steps and its sound: what the clipboard holds.
	struct PatternSnapshot
	{
		PatternTiming timing{};
		std::array<std::array<StepValues, SEQ_CAPACITY>, SEQ_TRACKS> tracks;
		std::optional<PatternSound> sound;
	};
}
