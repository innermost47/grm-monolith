// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/strings/WireLossSolver.h"
#include <cmath>
#include <stdexcept>
#include "core/engine/CoreConstants.hpp"
#include "core/strings/WireConstants.hpp"
#include "grm.hpp"

namespace instrument
{
	// 1/Q = R / (2 pi mu f) + 4 pi^2 mu E I a f^2 / T^2 + 1/Q0, with R = 2 pi h + 2 pi d sqrt(pi h rho f) the friction of the
	// air of viscosity h, and an amplitude that falls at pi f / Q: one relation for each power of the frequency.
	WireLoss WireLossSolver::solve(double diameter, const MaterialProperties &matter, double tension)
	{
		return solve({diameter, diameter}, PI * diameter * diameter / 4.0 * matter.density, matter, tension);
	}

	WireLoss WireLossSolver::solve(const WireGauge &gauge, double mass, const MaterialProperties &matter, double tension)
	{
		const double stiffness = matter.young * PI * std::pow(gauge.core, 4.0) / 64.0;
		grm::Network network;
		network.add_node("mu", mass);
		network.add_node("T", tension);
		for (const char *loss : {"still", "stirred", "inner", "bending"})
			network.add_node(loss, 1e-3);
		network.add_log("wire", {{"mu", 1.0}}, std::log10(mass), GRM_EXACT_SIGMA_DEX);
		network.add_log("peg", {{"T", 1.0}}, std::log10(tension), GRM_EXACT_SIGMA_DEX);
		network.add_log("air that clings", {{"still", 1.0}, {"mu", 1.0}}, std::log10(PI * wires::AIR_VISCOSITY), GRM_EXACT_SIGMA_DEX);
		network.add_log("air it stirs", {{"stirred", 1.0}, {"mu", 1.0}},
			std::log10(PI * gauge.whole * std::sqrt(PI * wires::AIR_VISCOSITY * AIR_DENSITY)), GRM_EXACT_SIGMA_DEX);
		network.add_log("matter", {{"inner", 1.0}}, std::log10(PI * matter.innerLoss), GRM_EXACT_SIGMA_DEX);
		network.add_log("bending", {{"bending", 1.0}, {"mu", -1.0}, {"T", 2.0}},
			std::log10(4.0 * PI * PI * PI * stiffness * matter.bendingLoss), GRM_EXACT_SIGMA_DEX);
		const auto solved = network.solve();
		if (!solved.converged || !(solved.cost <= 1.0))
			throw std::domain_error("Unresolved wire loss");
		return {solved["still"], solved["stirred"], solved["inner"], solved["bending"]};
	}
}
