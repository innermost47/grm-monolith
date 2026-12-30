// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include "core/engine/CoreConstants.hpp"
#include "models/feel/RhythmFigure.hpp"

namespace instrument
{
	// The figure of another musician, seen from the steps of a pattern.
	struct RhythmLean
	{
		RhythmFigure figure;
		double weight = 0.0;						// of the whole figure, 0 to 1
		long long first = 0;						// the cell of the step 0
		double cellsOfAStep = 3.0;
		std::array<double, NUM_MODULES> shares{}; // how open each module is, 1 as a natural musician

		bool any() const { return figure.cells > 0 && weight > 0.0 && std::any_of(shares.begin(), shares.end(), [](double one) { return one > 0.0; }); }
		double share(int module) const { return weight * shares[static_cast<std::size_t>(module)]; }
		float at(double step) const { return figure.at(first + std::llround(step * cellsOfAStep)); }
	};
}
