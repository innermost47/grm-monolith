// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/SitarWireSolver.h"
#include <cmath>
#include <stdexcept>
#include "core/MaterialLibrary.h"
#include "core/StringSetConstants.hpp"
#include "core/Tuning.h"
#include "core/WireLossSolver.h"
#include "core/topologies/StringTopology.h"
#include "grm.hpp"

namespace instrument
{
	SteelWire SitarWireSolver::solve(int note, double gaugeMm, int sizeAt)
	{
		const auto &steel = MaterialLibrary::get(MATERIAL_STEEL);
		const double diameter = gaugeMm * courses::MM;
		const double area = PI * diameter * diameter / 4.0;
		const double f = Tuning::noteFrequency(note);
		const double reference = Tuning::noteFrequency(courses::SITAR_KEYS[courses::SITAR_COUNT - 1]);
		const double length = courses::SITAR_LENGTH;
		grm::Network network;
		network.add_node("mu", area * steel.density);
		network.add_node("T", DEFAULT_BODY_TENSION);
		network.add_node("L", length);
		network.add_node("B", 1.0);
		network.add_node("port", 1.0);
		network.add_node("mass", area * steel.density * length);
		network.add_log("moving mass", {{"mass", 1.0}, {"mu", -1.0}, {"L", -1.0}}, 0.0, GRM_EXACT_SIGMA_DEX);
		network.add_log("steel gauge", {{"mu", 1.0}}, std::log10(area * steel.density), GRM_EXACT_SIGMA_DEX);
		// A design constraint, not a measurement of peg positions.
		// Equal stress at nominal tuning, fixed pin positions during retuning.
		const double nominal = sizeAt == FULL_SCALE ? reference : Tuning::noteFrequency(sizeAt);
		if (nominal > reference)
			network.add_log("equal stress", {{"T", 1.0}, {"mu", -1.0}},
				2.0 * std::log10(2.0 * length * reference * (f / nominal)), GRM_EXACT_SIGMA_DEX);
		else
			network.add_log("full scale", {{"L", 1.0}}, std::log10(length), GRM_EXACT_SIGMA_DEX);
		network.add_log("tuning", {{"T", 1.0}, {"mu", -1.0}, {"L", -2.0}},
			2.0 * std::log10(2.0 * f), GRM_EXACT_SIGMA_DEX);
		network.add_log("stiffness", {{"B", 1.0}, {"T", 1.0}, {"L", 2.0}},
			std::log10(StringTopology::bendingForce(steel.young, diameter, 1.0)), GRM_EXACT_SIGMA_DEX);
		network.add_log("end reaction", {{"port", 2.0}, {"L", 1.0}, {"T", -1.0}},
			std::log10(2.0), GRM_EXACT_SIGMA_DEX);
		const auto result = network.solve();
		if (!result.converged || !(result.cost <= 1.0))
			throw std::domain_error("Unresolved open sitar wire");
		return {f, result["L"], result["T"], result["B"], result["port"], result["mass"],
				WireLossSolver::solve(diameter, steel.density, steel.young, result["T"])};
	}
}
