// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/winds/VocalSolver.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include "core/engine/CoreConstants.hpp"
#include "grm.hpp"

namespace instrument
{
	VocalPlan VocalSolver::solve(int style, int air, int throat)
	{
		VocalPlan plan;
		plan.style = static_cast<vocal::Style>(std::clamp(style, 0, vocal::StyleCount - 1));
		if (plan.style == vocal::Legacy)
			return plan;
		plan.throat = static_cast<vocal::Throat>(std::clamp(throat, 0, vocal::ThroatCount - 1));
		const int singers = plan.style == vocal::Choir ? CHOIR_VOICES : 1;
		grm::Network network;
		network.add_node("weight", 1.0);
		network.add_log("section power", {{"weight", 2.0}}, -std::log10(singers), GRM_EXACT_SIGMA_DEX);
		const auto result = network.solve();
		if (!result.converged || !(result.cost <= 1.0))
			throw std::domain_error("Unresolved vocal source");
		plan.weight = result["weight"];
		plan.leak = vocal::AIR_LEAK[std::clamp(air, 0, vocal::AIR_COUNT - 1)];
		return plan;
	}
}
