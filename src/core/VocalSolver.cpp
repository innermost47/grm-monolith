// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/VocalSolver.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include "core/CoreConstants.hpp"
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
		air = std::clamp(air, 0, vocal::AIR_COUNT - 1);
		if (air)
		{
			// The derivative is taken with respect to normalized cycle phase.
			// Its integrated square is (pi^2/8) * (1/open + 1/close).
			// The turbulence is U[-1,1] times the undifferentiated opening.
			network.add_node("pulse", 1.0);
			network.add_node("noise", 1.0);
			network.add_log("Rosenberg derivative", {{"pulse", 1.0}}, std::log10(PI * PI / 8.0), GRM_EXACT_SIGMA_DEX);
			network.add_log("source HNR", {{"pulse", 1.0}, {"noise", -2.0}},
				vocal::AIR_DB[air] / 10.0 - std::log10(3.0), GRM_EXACT_SIGMA_DEX);
		}
		if (plan.style == vocal::Overtone)
		{
			// F2 = h * F0 is set by the harmonic knob at the control rate, so a
			// glide or an LFO never waits for the solver. The ratio of the two
			// focused formants and their damping are homogeneous in f0 and h.
			network.add_node("F3/F2", 1.0);
			network.add_node("sigma", 1.0);
			network.add_log("formant focus", {{"F3/F2", 1.0}}, 0.0, GRM_EXACT_SIGMA_DEX);
			network.add_log("focused damping", {{"sigma", 1.0}}, std::log10(PI * vocal::FOCUS_WIDTH_HZ), GRM_EXACT_SIGMA_DEX);
		}
		const auto result = network.solve();
		if (!result.converged || !(result.cost <= 1.0))
			throw std::domain_error("Unresolved vocal source");
		plan.weight = result["weight"];
		if (air)
			plan.noise = result["noise"];
		if (plan.style == vocal::Overtone)
		{
			plan.formantSpacing = result["F3/F2"];
			plan.focusDecay = result["sigma"];
		}
		return plan;
	}

	double VocalSolver::aspiration(const VocalPlan &plan, double closing)
	{
		if (plan.noise == 0.0)
			return 0.0;
		const double gatePower = 3.0 * GLOTTAL_OPENING / 8.0 + closing / 2.0;
		return plan.noise * std::sqrt((1.0 / GLOTTAL_OPENING + 1.0 / closing) / gatePower);
	}
}
