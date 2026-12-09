// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/CoreConstants.hpp"
#include "models/StepValues.hpp"

namespace instrument
{
	// A pattern's steps copied out of the shared state: what the clipboard holds.
	struct PatternSnapshot
	{
		std::array<std::array<StepValues, SEQ_STEPS>, SEQ_TRACKS> tracks;
	};
}
