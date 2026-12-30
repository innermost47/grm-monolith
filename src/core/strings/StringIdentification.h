// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <optional>
#include <vector>
#include "models/bodies/PartialMeasurement.hpp"
#include "models/strings/StringEstimate.hpp"

namespace instrument
{
	class StringIdentification
	{
	public:
		// Solver thread only. No material or winding prior is implied by a pitch.
		static std::optional<StringEstimate> identify(const std::vector<PartialMeasurement> &partials);
	};
}
