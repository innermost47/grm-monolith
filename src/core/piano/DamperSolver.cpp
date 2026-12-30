// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/piano/DamperSolver.h"
#include <cmath>
#include <stdexcept>
#include "core/piano/DamperConstants.hpp"
#include "grm.hpp"

namespace instrument
{
	const DamperWeights &DamperSolver::reference()
	{
		static const auto weights = []
		{
			using namespace damper;
			grm::Network network;
			network.add_node("center", START / WIRE);
			network.add_node("width", (END - START) / WIRE);
			network.add_sum("leading edge", {{"center", WIRE}, {"width", -0.5 * WIRE}}, START, START * GRM_EXACT_SIGMA_DEX);
			network.add_sum("trailing edge", {{"center", WIRE}, {"width", 0.5 * WIRE}}, END, END * GRM_EXACT_SIGMA_DEX);
			const auto solved = network.solve();
			if (!solved.converged || !(solved.cost <= 1.0))
				throw std::domain_error("Unresolved damper footprint");
			DamperWeights result{};
			for (int k = 0; k < BANK_MODE_CAPACITY; ++k)
			{
				// Mean squared normalized sine mode over the entire felt pad.
				const double wave = (k + 1) * PI;
				const double span = wave * solved["width"];
				result[k] = 1.0 - std::cos(2.0 * wave * solved["center"]) * std::sin(span) / span;
			}
			return result;
		}();
		return weights;
	}
}
