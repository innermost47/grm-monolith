// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <cstdint>
#include "core/FeelConstants.hpp"

namespace instrument
{
	// A slice through the common sheet, including the two fixed endpoints.
	struct FeelCurve
	{
		using Line = std::array<double, feel::SEGMENTS + 1>;
		Line position{}, speed{}, push{};
		double pressure = 0.0, slope = 0.0, curvature = 0.0, movement = 0.0;
		double inertia = 1.0;
		std::uint64_t crest = 0;
	};
}
