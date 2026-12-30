// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/piano/HammerSolver.h"
#include <cmath>
#include <stdexcept>
#include <string>
#include "grm.hpp"
#include "core/engine/CoreConstants.hpp"
#include "core/piano/HammerConstants.hpp"
#include "core/piano/PianoConstants.hpp"

namespace instrument
{
	HammerSpec HammerSolver::solve(int key, double length)
	{
		using namespace hammer;
		grm::Network network;
		const double n = key + 1;
		network.add_node("key", n, false, true);
		network.add_node("square", n * n);
		network.add_log("key squared", {{"square", 1.0}, {"key", -2.0}}, 0.0, GRM_EXACT_SIGMA_DEX);
		auto fit = [&](const std::string &name, double constant, double linear, double quadratic)
		{
			network.add_node(name, constant);
			network.add_sum(name, {{name, 1.0}, {"key", -linear}, {"square", -quadratic}},
							constant, constant * GRM_EXACT_SIGMA_DEX);
		};
		fit("massG", MASS_G, MASS_LINEAR, MASS_QUADRATIC);
		fit("exponent", POWER, POWER_LINEAR, 0.0);
		fit("memory", MEMORY, MEMORY_LINEAR, 0.0);
		fit("relaxUs", RELAX_US, RELAX_LINEAR, RELAX_QUADRATIC);
		network.add_node("stiffness", STIFFNESS);
		network.add_log("felt scale", {{"stiffness", 1.0}}, std::log10(STIFFNESS) + n * LOG_SLOPE / std::log(10.0), GRM_EXACT_SIGMA_DEX);
		network.add_node("length", length, false, true);
		network.add_node("width", CONTACT_WIDTH / length);
		network.add_log("contact patch", {{"width", 1.0}, {"length", 1.0}}, std::log10(CONTACT_WIDTH), GRM_EXACT_SIGMA_DEX);
		const auto result = network.solve();
		if (!result.converged || !(result.cost <= 1.0) || !(result["memory"] < 1.0))
			throw std::domain_error("Unresolved hammer on key " + std::to_string(key + 1));
		return {result["massG"] * piano::MILLI, result["exponent"], result["memory"],
				result["relaxUs"] * MICRO, result["stiffness"], result["width"]};
	}
}
